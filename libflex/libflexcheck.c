/********************************************************************
 * libflexcheck.c - Check a disk's chains against each other and the SIR
 *
 * Every sector is given to what uses it: the directory's chain first, then
 * each file's, then the free chain.  A sector given twice is shared.  A
 * chain that leads to its own sector again loops.  Sectors past track 0
 * that nothing has are lost.
 ********************************************************************/
#include <stdlib.h>
#include <string.h>

#include "libflexint.h"

#define FX_MAP_ENTRY_SIZE	3
#define FX_MAP_ENTRIES		((FLEX_SECTOR_SIZE - FLEX_DATA_OFFSET) / FX_MAP_ENTRY_SIZE)

/* A sector's user: 0 for nothing, FLEX_USE_DIRECTORY or FLEX_USE_FREE, or
   FX_OWNER_FILE and the file's number among those checked. */
#define FX_OWNER_FILE		16
#define FX_TRACKS		256
#define FX_SECTORS		256

typedef struct
{
	flex_path_id path;
	u_int *owner;			/* [track * FX_SECTORS + sector] */
	char (*names)[13];		/* of the files, by number */
	u_int files;
	u_int names_size;
	u_int *directory;		/* the directory's sectors in order, track * FX_SECTORS + sector */
	u_int directory_sectors;
	u_int directory_size;
	flex_check_report report;
	void *context;
	u_int problems;
} check_state;

static u_int *owner_of(check_state *state, u_int track, u_int sector)
{
	return &state->owner[track * FX_SECTORS + sector];
}

static void report(check_state *state, flex_check_problem *problem)
{
	state->problems++;
	if (state->report != NULL)
	{
		state->report(problem, state->context);
	}
}

static void start_problem(flex_check_problem *problem, flex_check_kind kind, u_int use, const char *name,
			  u_int track, u_int sector)
{
	memset(problem, 0, sizeof(*problem));
	problem->kind = kind;
	problem->use = use;
	if (name != NULL)
	{
		strcpy(problem->name, name);
	}
	problem->track = track;
	problem->sector = sector;
}

/* Give a sector to a user.  Returns 1 if it can be, or reports that the
   chain loops, or shares the sector with another user, and returns 0. */
static int claim(check_state *state, u_int owner, u_int use, const char *name, u_int track, u_int sector)
{
	u_int *have = owner_of(state, track, sector);
	flex_check_problem problem;

	if (*have == 0)
	{
		*have = owner;
		return 1;
	}

	if (*have == owner)
	{
		start_problem(&problem, FLEX_CHECK_LOOP, use, name, track, sector);
	}
	else
	{
		start_problem(&problem, FLEX_CHECK_SHARED, use, name, track, sector);
		if (*have >= FX_OWNER_FILE)
		{
			problem.other_use = FLEX_USE_FILE;
			strcpy(problem.other_name, state->names[*have - FX_OWNER_FILE]);
		}
		else
		{
			problem.other_use = *have;
		}
	}
	report(state, &problem);
	return 0;
}

/* Read a sector of a chain, or report where the chain went wrong. */
static int read_link(check_state *state, u_int use, const char *name, u_int track, u_int sector, u_char *buffer)
{
	flex_check_problem problem;
	error_code ec;

	if (!_fx_valid_address(state->path, track, sector))
	{
		start_problem(&problem, FLEX_CHECK_OFF_DISK, use, name, track, sector);
		report(state, &problem);
		return 0;
	}
	/* A sector with a CRC error still has its data, and the chain can be
	   followed on. */
	ec = _fx_read_sector(state->path, track, sector, buffer);
	if (ec != 0)
	{
		start_problem(&problem, FLEX_CHECK_UNREADABLE, use, name, track, sector);
		problem.error = ec;
		report(state, &problem);
	}
	return ec == 0 || ec == EOS_CRC;
}

static error_code check_directory(check_state *state)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	u_int track = 0, sector = FLEX_DIR_SECTOR;

	for (;;)
	{
		if (!read_link(state, FLEX_USE_DIRECTORY, NULL, track, sector, buffer) ||
		    !claim(state, FLEX_USE_DIRECTORY, FLEX_USE_DIRECTORY, NULL, track, sector))
		{
			return 0;
		}
		if (state->directory_sectors == state->directory_size)
		{
			u_int size = state->directory_size == 0 ? 16 : state->directory_size * 2;
			u_int *directory = realloc(state->directory, size * sizeof(*directory));

			if (directory == NULL)
			{
				return EOS_OM;
			}
			state->directory = directory;
			state->directory_size = size;
		}
		state->directory[state->directory_sectors++] = track * FX_SECTORS + sector;
		if (buffer[0] == 0 && buffer[1] == 0)
		{
			return 0;
		}
		track = buffer[0];
		sector = buffer[1];
	}
}

/* The sectors a random file's map says its data is in. */
static u_int map_sectors(const u_char *map)
{
	u_int total = 0, i;

	for (i = 0; i < FX_MAP_ENTRIES; i++)
	{
		const u_char *entry = &map[FLEX_DATA_OFFSET + i * FX_MAP_ENTRY_SIZE];

		if (entry[0] == 0 && entry[1] == 0)
		{
			break;
		}
		total += entry[2];
	}
	return total;
}

static void check_file(check_state *state, const flex_dir_entry *entry, u_int number)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	const char *name = state->names[number];
	u_int owner = FX_OWNER_FILE + number;
	u_int sectors = _flex_entry_sectors(entry);
	u_int track = entry->start_track, sector = entry->start_sector;
	u_int map_total = 0, i;
	int record_reported = 0;
	flex_check_problem problem;

	if (sectors == 0)
	{
		return;
	}

	for (i = 0; i < sectors; i++)
	{
		u_int record;

		if (i > 0 && track == 0 && sector == 0)
		{
			start_problem(&problem, FLEX_CHECK_SHORT, FLEX_USE_FILE, name, 0, 0);
			problem.expected = sectors;
			problem.found = i;
			report(state, &problem);
			return;
		}
		if (!read_link(state, FLEX_USE_FILE, name, track, sector, buffer) ||
		    !claim(state, owner, FLEX_USE_FILE, name, track, sector))
		{
			return;
		}

		/* Data sectors are numbered from 1.  A random file's map
		   sectors come first, and are not. */
		record = _fx_get2(&buffer[2]);
		if (entry->random && i < FLEX_RANDOM_MAP_SECTORS)
		{
			map_total += map_sectors(buffer);
		}
		else if (!record_reported)
		{
			u_int expected = entry->random ? i + 1 - FLEX_RANDOM_MAP_SECTORS : i + 1;

			if (record != expected)
			{
				start_problem(&problem, FLEX_CHECK_RECORD, FLEX_USE_FILE, name, track, sector);
				problem.expected = expected;
				problem.found = record;
				report(state, &problem);
				record_reported = 1;
			}
		}

		if (i + 1 == sectors)
		{
			if (track != entry->end_track || sector != entry->end_sector)
			{
				start_problem(&problem, FLEX_CHECK_END, FLEX_USE_FILE, name, track, sector);
				report(state, &problem);
			}
			if (buffer[0] != 0 || buffer[1] != 0)
			{
				start_problem(&problem, FLEX_CHECK_LONG, FLEX_USE_FILE, name, buffer[0], buffer[1]);
				problem.expected = sectors;
				report(state, &problem);
			}
		}
		track = buffer[0];
		sector = buffer[1];
	}

	if (entry->random)
	{
		u_int data = sectors > FLEX_RANDOM_MAP_SECTORS ? sectors - FLEX_RANDOM_MAP_SECTORS : 0;

		if (sectors < FLEX_RANDOM_MAP_SECTORS || map_total != data)
		{
			start_problem(&problem, FLEX_CHECK_MAP, FLEX_USE_FILE, name, 0, 0);
			problem.expected = data;
			problem.found = map_total;
			report(state, &problem);
		}
	}
}

static error_code add_name(check_state *state, const flex_dir_entry *entry)
{
	if (state->files == state->names_size)
	{
		u_int size = state->names_size == 0 ? 64 : state->names_size * 2;
		char (*names)[13] = realloc(state->names, size * sizeof(*names));

		if (names == NULL)
		{
			return EOS_OM;
		}
		state->names = names;
		state->names_size = size;
	}
	_flex_ncpy_name(entry, state->names[state->files], sizeof(state->names[0]));
	return 0;
}

/* The directory's sectors that could be read, as FLEX reads them: up to
   the first entry never used. */
static error_code check_files(check_state *state)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	u_int i, slot;

	for (i = 0; i < state->directory_sectors; i++)
	{
		error_code ec = _fx_read_sector(state->path, state->directory[i] / FX_SECTORS,
						state->directory[i] % FX_SECTORS, buffer);

		if (ec != 0 && ec != EOS_CRC)
		{
			return 0;
		}
		for (slot = 0; slot < FLEX_DIR_ENTRIES; slot++)
		{
			flex_dir_entry entry;

			memcpy(&entry, &buffer[FLEX_DIR_HEADER + slot * FX_ENTRY_SIZE], FX_ENTRY_SIZE);
			if (entry.filename[0] == FLEX_ENTRY_UNUSED)
			{
				return 0;
			}
			if (!_flex_entry_in_use(&entry))
			{
				continue;
			}
			ec = add_name(state, &entry);
			if (ec != 0)
			{
				return ec;
			}
			check_file(state, &entry, state->files);
			state->files++;
		}
	}
	return 0;
}

static void check_free_chain(check_state *state, const flex_sir *sir)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	u_int track = sir->free_track, sector = sir->free_sector;
	u_int count = 0;
	flex_check_problem problem;

	if (!(track == 0 && sector == 0))
	{
		for (;;)
		{
			if (!read_link(state, FLEX_USE_FREE, NULL, track, sector, buffer) ||
			    !claim(state, FLEX_USE_FREE, FLEX_USE_FREE, NULL, track, sector))
			{
				return;
			}
			count++;
			if (track == sir->last_free_track && sector == sir->last_free_sector)
			{
				break;
			}
			if (buffer[0] == 0 && buffer[1] == 0)
			{
				start_problem(&problem, FLEX_CHECK_SHORT, FLEX_USE_FREE, NULL, track, sector);
				problem.expected = sir->free_sectors;
				problem.found = count;
				report(state, &problem);
				return;
			}
			track = buffer[0];
			sector = buffer[1];
		}
	}

	if (count != sir->free_sectors)
	{
		start_problem(&problem, FLEX_CHECK_FREE_COUNT, FLEX_USE_FREE, NULL, 0, 0);
		problem.expected = sir->free_sectors;
		problem.found = count;
		report(state, &problem);
	}
}

/* Sectors past track 0 that nothing has, reported a run at a time. */
static void check_lost(check_state *state, const flex_sir *sir)
{
	flex_check_problem problem;
	u_int track, sector;
	int in_run = 0;

	for (track = 1; track <= sir->max_track; track++)
	{
		for (sector = 1; sector <= sir->max_sector; sector++)
		{
			if (*owner_of(state, track, sector) == 0)
			{
				if (!in_run)
				{
					start_problem(&problem, FLEX_CHECK_LOST, 0, NULL, track, sector);
					in_run = 1;
				}
				problem.found++;
			}
			else if (in_run)
			{
				report(state, &problem);
				in_run = 0;
			}
		}
	}
	if (in_run)
	{
		report(state, &problem);
	}
}

error_code _flex_check(const char *pathlist, flex_check_report report_problem, void *context, u_int *problems)
{
	check_state state;
	flex_sir sir;
	error_code ec;

	*problems = 0;
	memset(&state, 0, sizeof(state));
	state.report = report_problem;
	state.context = context;

	ec = _flex_open(&state.path, pathlist, FAM_READ);
	if (ec != 0)
	{
		return ec;
	}
	if (!state.path->israw)
	{
		_flex_close(state.path);
		return EOS_BPNAM;
	}
	/* A SIR that describes a bigger disk than the image, as an erased one
	   of all $FF does, isn't a FLEX disk to check. */
	if (!_fx_image_holds_geometry(state.path))
	{
		_flex_close(state.path);
		return EOS_WT;
	}

	state.owner = calloc(FX_TRACKS * FX_SECTORS, sizeof(*state.owner));
	if (state.owner == NULL)
	{
		_flex_close(state.path);
		return EOS_OM;
	}

	_flex_gs_sir(state.path, &sir);
	ec = check_directory(&state);
	if (ec == 0)
	{
		ec = check_files(&state);
	}
	if (ec == 0)
	{
		check_free_chain(&state, &sir);
		check_lost(&state, &sir);
	}

	*problems = state.problems;
	free(state.owner);
	free(state.names);
	free(state.directory);
	_flex_close(state.path);
	return ec;
}
