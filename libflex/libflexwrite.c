/********************************************************************
 * libflexwrite.c - Writing files and setting status
 *
 * New sectors of a file come from the start of the free chain, one at a
 * time, and are numbered with their record number, from 1, as FLEX numbers
 * those of a sequential file.  Sectors cut from a file go to the end of
 * the free chain.
 *
 * A random file being made starts with its two map sectors, numbered 0, as
 * FLEX makes them.  Its map is a list of runs of its data sectors, each a
 * track, sector and count, from offset 4 of the first map sector and on
 * into the second.
 ********************************************************************/
#include <string.h>

#include "libflexint.h"


error_code _fx_flush_buffer(flex_path_id path)
{
	error_code ec;

	if (!path->buffer_valid || !path->buffer_dirty)
	{
		return 0;
	}
	ec = _fx_write_sector(path, path->buffer_track, path->buffer_sector, path->buffer);
	if (ec == 0)
	{
		path->buffer_dirty = 0;
	}
	return ec;
}

/* Take in what other paths to the image have changed since this one last
   read or wrote.  They may have used the free chain, or have the same file.
   EOS_PNNF says the file has been deleted. */
error_code _fx_refresh(flex_path_id path)
{
	flex_dir_entry entry;
	error_code ec;

	if (path->israw)
	{
		return 0;
	}
	if (_diskimage_file_deleted(path->disk))
	{
		return EOS_PNNF;
	}

	if (!path->sir_dirty && (path->mode & FAM_WRITE))
	{
		u_char sir[FLEX_SECTOR_SIZE];

		ec = _fx_read_sector(path, 0, FLEX_SIR_SECTOR, sir);
		if (ec != 0)
		{
			return ec;
		}
		memcpy(path->sir, sir, sizeof(sir));
	}

	/* What could not be written before is still to be. */
	if (path->entry_dirty || path->buffer_dirty)
	{
		return 0;
	}

	ec = _fx_read_entry(path, path->entry_track, path->entry_sector, path->entry_slot, &entry);
	if (ec != 0)
	{
		return ec;
	}
	if (entry.filename[0] == FLEX_ENTRY_UNUSED || (entry.filename[0] & FLEX_ENTRY_DELETED))
	{
		return EOS_PNNF;
	}
	if (memcmp(&entry, &path->entry, sizeof(entry)) != 0)
	{
		path->entry = entry;
		return _fx_set_data_start(path);
	}
	if (path->buffer_valid)
	{
		/* Kept with a bad CRC, as _fx_load_data does. */
		ec = _fx_read_sector(path, path->buffer_track, path->buffer_sector, path->buffer);
		path->buffer_valid = ec == 0 || ec == EOS_CRC;
	}
	return 0;
}

/* Write all that has changed, for other paths to the image to see.  A sector
   kept until later could by then be another file's. */
error_code _fx_finish(flex_path_id path)
{
	error_code ec = _fx_flush(path);

	if (ec == 0)
	{
		ec = _fx_flush_buffer(path);
	}
	if (ec == 0 && path->entry_dirty)
	{
		ec = _fx_write_entry(path, path->entry_track, path->entry_sector, path->entry_slot, &path->entry);
		if (ec == 0)
		{
			path->entry_dirty = 0;
		}
	}
	return ec;
}

static error_code writable(flex_path_id path)
{
	if (path->israw || !(path->mode & FAM_WRITE))
	{
		return EOS_BMODE;
	}
	return path->read_only ? EOS_FNA : 0;
}

/* Point the file's last sector at a new one. */
static error_code link_last(flex_path_id path, u_int track, u_int sector)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	error_code ec;

	if (path->buffer_valid && path->buffer_index == path->data_sectors - 1)
	{
		path->buffer[0] = (u_char)track;
		path->buffer[1] = (u_char)sector;
		path->buffer_dirty = 1;
		return 0;
	}

	ec = _fx_read_sector(path, path->entry.end_track, path->entry.end_sector, buffer);
	if (ec == 0)
	{
		buffer[0] = (u_char)track;
		buffer[1] = (u_char)sector;
		ec = _fx_write_sector(path, path->entry.end_track, path->entry.end_sector, buffer);
	}
	return ec;
}

#define FX_MAP_ENTRY_SIZE	3
#define FX_MAP_ENTRIES		((FLEX_SECTOR_SIZE - FLEX_DATA_OFFSET) / FX_MAP_ENTRY_SIZE)

/* Start a random file with its map sectors, before its first data sector. */
static error_code add_random_map(flex_path_id path)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	u_int previous_track = 0, previous_sector = 0;
	u_int i;
	error_code ec = 0;

	for (i = 0; i < FLEX_RANDOM_MAP_SECTORS && ec == 0; i++)
	{
		u_int track, sector;

		ec = _fx_allocate(path, &track, &sector);
		if (ec == 0)
		{
			memset(buffer, 0, sizeof(buffer));
			ec = _fx_write_sector(path, track, sector, buffer);
		}
		if (ec == 0 && i > 0)
		{
			ec = _fx_read_sector(path, previous_track, previous_sector, buffer);
			if (ec == 0)
			{
				buffer[0] = (u_char)track;
				buffer[1] = (u_char)sector;
				ec = _fx_write_sector(path, previous_track, previous_sector, buffer);
			}
		}
		if (ec != 0)
		{
			break;
		}
		if (i == 0)
		{
			path->entry.start_track = (u_char)track;
			path->entry.start_sector = (u_char)sector;
		}
		path->entry.end_track = (u_char)track;
		path->entry.end_sector = (u_char)sector;
		_fx_put2(path->entry.sectors, i + 1);
		path->entry_dirty = 1;
		previous_track = track;
		previous_sector = sector;
	}
	if (ec == 0)
	{
		path->entry.random = FLEX_RANDOM_MAP_SECTORS;
	}
	return ec;
}

error_code _fx_extend(flex_path_id path, u_int data_sectors)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	error_code ec = 0;

	if (data_sectors > path->data_sectors && path->entry.random && !path->making_random)
	{
		return EOS_FNA;
	}
	if (data_sectors > path->data_sectors && path->making_random && !path->entry.random)
	{
		ec = add_random_map(path);
		if (ec != 0)
		{
			return ec;
		}
	}

	while (path->data_sectors < data_sectors)
	{
		u_int track, sector;
		u_int sectors = _flex_entry_sectors(&path->entry);

		ec = _fx_allocate(path, &track, &sector);
		if (ec != 0)
		{
			break;
		}

		memset(buffer, 0, sizeof(buffer));
		_fx_put2(&buffer[2], path->data_sectors + 1);
		ec = _fx_write_sector(path, track, sector, buffer);
		if (ec == 0 && (path->data_sectors > 0 || path->entry.random))
		{
			ec = link_last(path, track, sector);
		}
		if (ec != 0)
		{
			break;
		}

		if (path->data_sectors == 0)
		{
			if (!path->entry.random)
			{
				path->entry.start_track = (u_char)track;
				path->entry.start_sector = (u_char)sector;
			}
			path->data_track = track;
			path->data_sector = sector;
		}
		path->entry.end_track = (u_char)track;
		path->entry.end_sector = (u_char)sector;
		_fx_put2(path->entry.sectors, sectors + 1);
		path->entry_dirty = 1;
		path->data_sectors++;
	}

	return ec;
}

error_code _fx_truncate(flex_path_id path, u_int data_sectors)
{
	u_char buffer[FLEX_SECTOR_SIZE];
	u_int last_track = 0, last_sector = 0, cut_track, cut_sector;
	u_int cut = path->data_sectors - data_sectors;
	error_code ec;

	if (data_sectors >= path->data_sectors)
	{
		return 0;
	}
	if (path->entry.random)
	{
		return EOS_FNA;
	}

	ec = _fx_flush_buffer(path);
	if (ec != 0)
	{
		return ec;
	}
	path->buffer_valid = 0;

	if (data_sectors == 0)
	{
		ec = _fx_release(path, path->entry.start_track, path->entry.start_sector,
				 path->entry.end_track, path->entry.end_sector, _flex_entry_sectors(&path->entry));
		if (ec != 0)
		{
			return ec;
		}
		path->entry.start_track = path->entry.start_sector = 0;
		path->entry.end_track = path->entry.end_sector = 0;
		_fx_put2(path->entry.sectors, 0);
		path->entry_dirty = 1;
		path->data_track = path->data_sector = 0;
		path->data_sectors = 0;
		return 0;
	}

	ec = _fx_follow(path, path->data_track, path->data_sector, data_sectors - 1, &last_track, &last_sector);
	if (ec == 0)
	{
		ec = _fx_read_sector(path, last_track, last_sector, buffer);
	}
	if (ec != 0)
	{
		return ec;
	}
	cut_track = buffer[0];
	cut_sector = buffer[1];
	if (!_fx_valid_address(path, cut_track, cut_sector))
	{
		return EOS_SECT;
	}

	buffer[0] = 0;
	buffer[1] = 0;
	ec = _fx_write_sector(path, last_track, last_sector, buffer);
	if (ec == 0)
	{
		ec = _fx_release(path, cut_track, cut_sector, path->entry.end_track, path->entry.end_sector, cut);
	}
	if (ec != 0)
	{
		return ec;
	}

	path->entry.end_track = (u_char)last_track;
	path->entry.end_sector = (u_char)last_sector;
	_fx_put2(path->entry.sectors, _flex_entry_sectors(&path->entry) - cut);
	path->entry_dirty = 1;
	path->data_sectors = data_sectors;
	return 0;
}

error_code _flex_write(flex_path_id path, const void *buffer, u_int *size)
{
	const u_char *source = buffer;
	u_int wanted = *size;
	u_int done = 0;
	u_int needed;
	error_code ec = _fx_refresh(path);
	error_code finish_ec;

	if (ec == 0)
	{
		ec = writable(path);
	}
	*size = 0;
	if (ec != 0)
	{
		return ec;
	}
	if (wanted == 0)
	{
		return 0;
	}

	needed = (path->filepos + wanted + FLEX_DATA_SIZE - 1) / FLEX_DATA_SIZE;
	if (needed > path->data_sectors)
	{
		ec = _fx_extend(path, needed);
	}

	while (done < wanted && path->filepos < path->data_sectors * FLEX_DATA_SIZE)
	{
		u_int index = path->filepos / FLEX_DATA_SIZE;
		u_int offset = path->filepos % FLEX_DATA_SIZE;
		u_int count = FLEX_DATA_SIZE - offset;
		error_code load_ec = _fx_load_data(path, index);

		if (load_ec != 0 && load_ec != EOS_CRC)
		{
			ec = load_ec;
			break;
		}
		if (count > wanted - done)
		{
			count = wanted - done;
		}
		memcpy(&path->buffer[FLEX_DATA_OFFSET + offset], &source[done], count);
		path->buffer_dirty = 1;
		done += count;
		path->filepos += count;
	}

	finish_ec = _fx_finish(path);
	*size = done;
	return ec != 0 ? ec : finish_ec;
}

error_code _flex_ss_size(flex_path_id path, u_int size)
{
	u_int sectors = (size + FLEX_DATA_SIZE - 1) / FLEX_DATA_SIZE;
	error_code ec = _fx_refresh(path);
	error_code finish_ec;

	if (ec == 0)
	{
		ec = writable(path);
	}
	if (ec != 0)
	{
		return ec;
	}
	if (sectors > path->data_sectors)
	{
		ec = _fx_extend(path, sectors);
	}
	else
	{
		ec = _fx_truncate(path, sectors);
	}
	finish_ec = _fx_finish(path);
	return ec != 0 ? ec : finish_ec;
}

error_code _flex_ss_fd(flex_path_id path, const flex_file_stat *stat)
{
	error_code ec;

	if (path->israw || !(path->mode & FAM_WRITE))
	{
		return EOS_BMODE;
	}
	ec = _fx_refresh(path);
	if (ec != 0)
	{
		return ec;
	}

	/* Bits FLEX doesn't define are kept as they were. */
	path->entry.attributes = (u_char)((path->entry.attributes & ~FX_ATTR_DEFINED) |
					  (stat->attributes & FX_ATTR_DEFINED));
	path->entry.month = (u_char)stat->month;
	path->entry.day = (u_char)stat->day;
	path->entry.year = (u_char)stat->year;
	ec = _fx_write_entry(path, path->entry_track, path->entry_sector, path->entry_slot, &path->entry);
	if (ec == 0)
	{
		path->entry_dirty = 0;
		path->read_only = (path->entry.attributes & FLEX_ATTR_WRITE) != 0;
	}
	return ec;
}

error_code _flex_ss_random(flex_path_id path)
{
	error_code ec = writable(path);

	if (ec != 0)
	{
		return ec;
	}
	if (_flex_entry_sectors(&path->entry) != 0 || path->entry.random)
	{
		return EOS_BMODE;
	}
	path->making_random = 1;
	return 0;
}

/* Record the runs of a random file's data sectors in its map. */
error_code _fx_write_random_map(flex_path_id path)
{
	u_char map[FLEX_RANDOM_MAP_SECTORS][FLEX_SECTOR_SIZE];
	u_char buffer[FLEX_SECTOR_SIZE];
	u_int map_track[FLEX_RANDOM_MAP_SECTORS] = {0}, map_sector[FLEX_RANDOM_MAP_SECTORS] = {0};
	u_int run_track = 0, run_sector = 0, run_count = 0, runs = 0;
	u_int track = path->data_track, sector = path->data_sector;
	u_int i;
	error_code ec = 0;

	map_track[0] = path->entry.start_track;
	map_sector[0] = path->entry.start_sector;
	for (i = 0; i < FLEX_RANDOM_MAP_SECTORS && ec == 0; i++)
	{
		ec = _fx_read_sector(path, map_track[i], map_sector[i], map[i]);
		memset(&map[i][2], 0, FLEX_SECTOR_SIZE - 2);
		if (i + 1 < FLEX_RANDOM_MAP_SECTORS)
		{
			map_track[i + 1] = map[i][0];
			map_sector[i + 1] = map[i][1];
		}
	}

	/* A run is of sectors one after another on a track, as many as a
	   count of one byte holds. */
	for (i = 0; i <= path->data_sectors && ec == 0; i++)
	{
		int continues = i < path->data_sectors && run_count > 0 && run_count < 255 &&
			track == run_track && sector == run_sector + run_count;

		if (i == path->data_sectors || !continues)
		{
			if (run_count > 0)
			{
				u_char *entry;

				if (runs >= FLEX_RANDOM_MAP_SECTORS * FX_MAP_ENTRIES)
				{
					return EOS_DF;
				}
				entry = &map[runs / FX_MAP_ENTRIES][FLEX_DATA_OFFSET + (runs % FX_MAP_ENTRIES) * FX_MAP_ENTRY_SIZE];
				entry[0] = (u_char)run_track;
				entry[1] = (u_char)run_sector;
				entry[2] = (u_char)run_count;
				runs++;
			}
			if (i == path->data_sectors)
			{
				break;
			}
			run_track = track;
			run_sector = sector;
			run_count = 0;
		}
		run_count++;

		ec = _fx_read_sector(path, track, sector, buffer);
		track = buffer[0];
		sector = buffer[1];
	}

	for (i = 0; i < FLEX_RANDOM_MAP_SECTORS && ec == 0; i++)
	{
		ec = _fx_write_sector(path, map_track[i], map_sector[i], map[i]);
	}
	return ec;
}

error_code _flex_ss_sector(flex_path_id path, u_int track, u_int sector, const void *buffer)
{
	if (!path->israw || !(path->mode & FAM_WRITE))
	{
		return EOS_BMODE;
	}
	return _fx_write_sector(path, track, sector, buffer);
}
