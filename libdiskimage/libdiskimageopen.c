/********************************************************************
 * libdiskimageopen.c - Identify, open, close and query disk images
 ********************************************************************/
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "libdiskimageint.h"


/* Open a file and read what is needed to tell its format.  A header
   shorter than DI_HEADER_PROBE is zero filled; the format checks that
   use the bytes also require a file long enough to hold them. */
static error_code open_file(const char *pathname, const char *fopen_mode, FILE **fd,
			    u_char *header, long long *file_size)
{
	struct stat st;
	size_t got;

	/* Set on every path, so a caller never sees them unset.  GCC 14 can't
	   tell that callers only use them after a success. */
	*fd = NULL;
	*file_size = 0;

	if (stat(pathname, &st) != 0)
	{
		return UnixToCoCoError(errno);
	}
	if (S_ISDIR(st.st_mode))
	{
		return EOS_FNA;
	}

	*fd = fopen(pathname, fopen_mode);
	if (*fd == NULL)
	{
		return UnixToCoCoError(errno);
	}

	memset(header, 0, DI_HEADER_PROBE);
	got = fread(header, 1, DI_HEADER_PROBE, *fd);
	if ((got < DI_HEADER_PROBE && ferror(*fd)) ||
	    fseeko(*fd, 0, SEEK_END) != 0 ||
	    (*file_size = (long long)ftello(*fd)) < 0)
	{
		fclose(*fd);
		*fd = NULL;
		return EOS_READ;
	}

	return 0;
}


/* HFE, SDF, DMK and VDK sizes also fit JVC and raw images, so they are tried
   first. */
static diskimage_format detect_format(const u_char *header, long long file_size, di_jvc_header *jvc)
{
	if (di_hfe_probe(header, file_size))
	{
		return DISKIMAGE_HFE;
	}
	if (di_sdf_probe(header, file_size))
	{
		return DISKIMAGE_SDF;
	}
	if (di_dmk_probe(header, file_size))
	{
		return DISKIMAGE_DMK;
	}
	if (di_vdk_probe(header, file_size))
	{
		return DISKIMAGE_VDK;
	}
	if (file_size % 256 == 0)
	{
		return DISKIMAGE_RAW;
	}
	if (di_jvc_parse(header, file_size, jvc))
	{
		return DISKIMAGE_JVC;
	}

	return DISKIMAGE_UNKNOWN;
}


diskimage_format _diskimage_format_named(const char *name)
{
	static const struct
	{
		const char *name;
		diskimage_format format;
	} names[] = {
		{"raw", DISKIMAGE_RAW},
		{"jvc", DISKIMAGE_JVC},
		{"vdk", DISKIMAGE_VDK},
		{"dmk", DISKIMAGE_DMK},
		{"sdf", DISKIMAGE_SDF},
		{"hfe", DISKIMAGE_HFE}
	};
	size_t i;

	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
	{
		if (strcasecmp(name, names[i].name) == 0)
		{
			return names[i].format;
		}
	}

	return DISKIMAGE_UNKNOWN;
}


diskimage_format _diskimage_format_of_extension(const char *pathname)
{
	const char *dot = strrchr(pathname, '.');

	return dot == NULL ? DISKIMAGE_UNKNOWN : _diskimage_format_named(dot + 1);
}


error_code _diskimage_identify(const char *pathname, diskimage_format *format)
{
	u_char header[DI_HEADER_PROBE];
	di_jvc_header jvc;
	long long file_size;
	FILE *fd;
	error_code ec;

	if (pathname == NULL || format == NULL)
	{
		return EOS_IA;
	}

	ec = open_file(pathname, "rb", &fd, header, &file_size);
	if (ec != 0)
	{
		return ec;
	}

	*format = detect_format(header, file_size, &jvc);
	fclose(fd);

	return 0;
}


/* Return the sectors on track 0 if LSN0 describes a disk with a short track
   0, or 0 if not.  Only OS-9 disks have one, and a raw image has nowhere else
   to record it.  All of this must agree, so that the first sector of any
   other disk is very unlikely to be taken for it. */
static u_int raw_short_track0(const lsn0_sect *lsn0, long long slots)
{
	int is_osk = memcmp(lsn0->dd_sync, "Cruz", 4) == 0;
	u_char *pd_sct = (u_char *)(is_osk ? lsn0->dd_opt.m68k.pd_sct : lsn0->dd_opt.m6809.pd_sct);
	u_char *pd_t0s = (u_char *)(is_osk ? lsn0->dd_opt.m68k.pd_t0s : lsn0->dd_opt.m6809.pd_t0s);
	u_int total = int3((u_char *)lsn0->dd_tot);
	u_int track0 = int2(pd_t0s);

	if (is_osk && int2((u_char *)lsn0->dd_lsnsize) > 1)
	{
		return 0;
	}
	if (int2((u_char *)lsn0->dd_spt) != DI_RAW_SECTORS_PER_TRACK || int2(pd_sct) != DI_RAW_SECTORS_PER_TRACK)
	{
		return 0;
	}
	if (track0 == 0 || track0 >= DI_RAW_SECTORS_PER_TRACK || total < track0 ||
	    (total - track0) % DI_RAW_SECTORS_PER_TRACK != 0)
	{
		return 0;
	}

	/* The file can be shorter than the disk, but no longer. */
	if (slots > (long long)total + (DI_RAW_SECTORS_PER_TRACK - track0))
	{
		return 0;
	}

	return track0;
}


/* Set how many sector slots a raw image's file has.  Slots in the unused part
   of a short track 0 are not sectors. */
void di_raw_set_slots(diskimage_id disk, long long slots)
{
	long long total = slots;

	if (disk->raw_missing != 0)
	{
		if (slots >= DI_RAW_SECTORS_PER_TRACK)
		{
			total = slots - disk->raw_missing;
		}
		else if (slots > disk->raw_track0)
		{
			total = disk->raw_track0;
		}
	}

	disk->raw_slots = slots;
	disk->total_sectors = (u_int)total;
}


static error_code load_raw(diskimage_id disk, long long file_size)
{
	long long slots = file_size / DI_RAW_SECTOR_SIZE;

	disk->linear = 1;
	disk->sides = 1;
	disk->sector_size = DI_RAW_SECTOR_SIZE;
	disk->sectors_per_track = DI_RAW_SECTORS_PER_TRACK;
	disk->first_sector[0] = 1;
	disk->first_sector[1] = 1;
	disk->raw_track0 = DI_RAW_SECTORS_PER_TRACK;

	if (slots > 0)
	{
		u_char lsn0[DI_RAW_SECTOR_SIZE];
		u_int track0;
		error_code ec = di_read_at(disk, 0, lsn0, sizeof(lsn0));

		if (ec != 0)
		{
			return ec;
		}

		track0 = raw_short_track0((const lsn0_sect *)lsn0, slots);
		if (track0 != 0)
		{
			disk->raw_track0 = track0;
			disk->raw_missing = DI_RAW_SECTORS_PER_TRACK - track0;
		}
	}

	di_raw_set_slots(disk, slots);

	return 0;
}


error_code _diskimage_open(diskimage_id *disk, const char *pathname, int mode)
{
	u_char header[DI_HEADER_PROBE];
	di_jvc_header jvc;
	long long file_size;
	diskimage_id new_disk;
	error_code ec;

	if (disk == NULL || pathname == NULL)
	{
		return EOS_IA;
	}
	if ((mode & (FAM_READ | FAM_WRITE)) == 0)
	{
		return EOS_BMODE;
	}

	new_disk = calloc(1, sizeof(*new_disk));
	if (new_disk == NULL)
	{
		return UnixToCoCoError(ENOMEM);
	}
	new_disk->mode = mode;

	ec = open_file(pathname, (mode & FAM_WRITE) ? "r+b" : "rb", &new_disk->fd, header, &file_size);
	if (ec != 0)
	{
		free(new_disk);
		return ec;
	}

	new_disk->format = detect_format(header, file_size, &jvc);
	switch (new_disk->format)
	{
	case DISKIMAGE_SDF:
		ec = di_sdf_load(new_disk, header);
		break;
	case DISKIMAGE_DMK:
		ec = di_dmk_load(new_disk, header);
		break;
	case DISKIMAGE_HFE:
		ec = di_hfe_load(new_disk);
		break;
	case DISKIMAGE_JVC:
		ec = di_jvc_load(new_disk, &jvc);
		break;
	case DISKIMAGE_VDK:
		di_vdk_load(new_disk, header, file_size);
		break;
	case DISKIMAGE_RAW:
		ec = load_raw(new_disk, file_size);
		break;
	default:
		ec = EOS_WT;
		break;
	}

	if (ec != 0)
	{
		_diskimage_close(new_disk);
		return ec;
	}

	*disk = new_disk;

	return 0;
}


error_code _diskimage_close(diskimage_id disk)
{
	error_code ec = 0;

	if (disk == NULL)
	{
		return EOS_IA;
	}

	if (fclose(disk->fd) != 0)
	{
		ec = EOS_WRITE;
	}
	di_hfe_free(disk);
	free(disk->table);
	free(disk->ids);
	free(disk);

	return ec;
}


error_code _diskimage_set_write_protect(const char *pathname, int write_protect)
{
	diskimage_id disk;
	long long offset;
	u_char flag = write_protect ? 0xFF : 0x00;
	error_code ec = _diskimage_open(&disk, pathname, FAM_READ | FAM_WRITE | DISKIMAGE_IGNORE_WRITE_PROTECT);

	if (ec != 0)
	{
		return ec;
	}

	switch (disk->format)
	{
	case DISKIMAGE_DMK:
		offset = DI_DMK_WRITE_PROTECT_OFFSET;
		break;
	case DISKIMAGE_SDF:
		offset = DI_SDF_WRITE_PROTECT_OFFSET;
		break;
	case DISKIMAGE_HFE:
		offset = DI_HFE_WRITE_PROTECT_OFFSET;
		flag = write_protect ? 0x00 : DI_HFE_WRITE_ALLOWED;
		break;
	case DISKIMAGE_VDK:
		offset = DI_VDK_FLAGS_OFFSET;
		ec = di_read_at(disk, offset, &flag, 1);
		flag = write_protect ? (flag | DI_VDK_FLAG_WRITE_PROTECT) : (flag & (u_char)~DI_VDK_FLAG_WRITE_PROTECT);
		break;
	default:
		_diskimage_close(disk);
		return EOS_IA;
	}

	if (ec == 0)
	{
		ec = di_write_at(disk, offset, &flag, 1);
	}
	if (ec != 0)
	{
		_diskimage_close(disk);
		return ec;
	}

	return _diskimage_close(disk);
}


static void table_geometry(diskimage_id disk, diskimage_geometry *geometry)
{
	u_int track_count = 0;
	u_int i;
	int seen[2] = { 0, 0 };

	geometry->first_sector[0] = disk->total_sectors ? 255 : 0;
	geometry->first_sector[1] = geometry->first_sector[0];
	for (i = 0; i < disk->total_sectors; i++)
	{
		const di_sector *entry = &disk->table[i];

		if (i > 0 && (entry->cylinder != entry[-1].cylinder || entry->side != entry[-1].side))
		{
			track_count = 0;
		}
		track_count++;
		if (track_count > geometry->sectors_per_track)
		{
			geometry->sectors_per_track = track_count;
		}
		if (entry->size > geometry->sector_size)
		{
			geometry->sector_size = entry->size;
		}
		if (entry->side < 2 && (!seen[entry->side] || entry->id < geometry->first_sector[entry->side]))
		{
			geometry->first_sector[entry->side] = entry->id;
			seen[entry->side] = 1;
		}
		if (entry->cylinder == 0 && entry->side == 0)
		{
			geometry->sectors_track0++;
		}
	}

	geometry->uniform = disk->total_sectors > 0 &&
		disk->total_sectors == disk->cylinders * disk->sides * geometry->sectors_per_track;

	/* A side with no sectors of its own is numbered the way side 0 is. */
	if (!seen[1])
	{
		geometry->first_sector[1] = geometry->first_sector[0];
	}
	for (i = 0; i < disk->total_sectors && geometry->uniform; i++)
	{
		const di_sector *entry = &disk->table[i];
		const di_sector *model = &disk->table[i % geometry->sectors_per_track];

		geometry->uniform = entry->id == model->id && entry->size == model->size;
	}
}


error_code _diskimage_query_geometry(diskimage_id disk, diskimage_geometry *geometry)
{
	if (disk == NULL || geometry == NULL)
	{
		return EOS_IA;
	}

	memset(geometry, 0, sizeof(*geometry));
	geometry->format = disk->format;
	geometry->cylinders = disk->cylinders;
	geometry->sides = disk->sides;
	geometry->total_sectors = disk->total_sectors;
	geometry->write_protected = disk->write_protected;
	geometry->extendable = disk->format == DISKIMAGE_RAW;

	if (disk->format == DISKIMAGE_RAW)
	{
		long long slots = disk->total_sectors ? di_linear_slot(disk, disk->total_sectors - 1) + 1 : 0;

		geometry->cylinders = (u_int)((slots + DI_RAW_SECTORS_PER_TRACK - 1) / DI_RAW_SECTORS_PER_TRACK);
		geometry->uniform = disk->raw_missing == 0 && disk->total_sectors % DI_RAW_SECTORS_PER_TRACK == 0;
	}
	else if (disk->linear)
	{
		geometry->uniform = 1;
	}

	if (disk->linear)
	{
		geometry->sectors_per_track = disk->sectors_per_track;
		geometry->sector_size = disk->sector_size;
		geometry->first_sector[0] = disk->first_sector[0];
		geometry->first_sector[1] = disk->first_sector[1];
		geometry->sectors_track0 = disk->sectors_per_track - disk->raw_missing;
		if (geometry->sectors_track0 > disk->total_sectors)
		{
			geometry->sectors_track0 = disk->total_sectors;
		}
	}
	else
	{
		table_geometry(disk, geometry);
	}

	return 0;
}


error_code _diskimage_query_sector(diskimage_id disk, u_int index, diskimage_sector_info *info)
{
	if (disk == NULL || info == NULL)
	{
		return EOS_IA;
	}
	if (index >= disk->total_sectors)
	{
		return EOS_SECT;
	}

	if (disk->linear)
	{
		u_int spt = disk->sectors_per_track;
		long long slot = di_linear_slot(disk, index);
		u_int track = (u_int)(slot / spt);

		info->cylinder = track / disk->sides;
		info->side = track % disk->sides;
		info->sector = disk->first_sector[info->side] + (u_int)(slot % spt);
		info->size = disk->sector_size;
		info->flags = 0;
	}
	else
	{
		const di_sector *entry = &disk->table[index];

		info->cylinder = entry->cylinder;
		info->side = entry->side;
		info->sector = entry->id;
		info->size = entry->size;
		info->flags = entry->flags & DI_FLAG_PUBLIC;
	}

	return 0;
}
