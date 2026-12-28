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

	/* Another open of the same file may change it, so nothing read from it
	   can be kept in the stream's buffer. */
	setvbuf(*fd, NULL, _IONBF, 0);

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


/* Return the sectors on track 0 if LSN0 describes an OS-9 disk with a short
   track 0, and set *spt to its sectors per track; return 0 if not.  Only OS-9
   disks have one, and a raw image has nowhere else to record it.  All of this
   must agree, so that the first sector of any other disk is very unlikely to
   be taken for it. */
static u_int short_track0(const lsn0_sect *lsn0, u_int *spt)
{
	int is_osk = memcmp(lsn0->dd_sync, "Cruz", 4) == 0;
	u_char *pd_sct = (u_char *)(is_osk ? lsn0->dd_opt.m68k.pd_sct : lsn0->dd_opt.m6809.pd_sct);
	u_char *pd_t0s = (u_char *)(is_osk ? lsn0->dd_opt.m68k.pd_t0s : lsn0->dd_opt.m6809.pd_t0s);
	u_int total = int3((u_char *)lsn0->dd_tot);
	u_int track0 = int2(pd_t0s);

	*spt = int2((u_char *)lsn0->dd_spt);
	if (is_osk && int2((u_char *)lsn0->dd_lsnsize) > 1)
	{
		return 0;
	}
	if (*spt == 0 || int2(pd_sct) != *spt)
	{
		return 0;
	}
	if (track0 == 0 || track0 >= *spt || total < track0 || (total - track0) % *spt != 0)
	{
		return 0;
	}

	return track0;
}


/* Return the sectors on track 0 if LSN0 describes a disk with a short track
   0 that the file can hold with the track's unused slots kept, or 0 if not. */
static u_int raw_short_track0(const lsn0_sect *lsn0, long long slots)
{
	u_int spt;
	u_int track0 = short_track0(lsn0, &spt);
	u_int total = int3((u_char *)lsn0->dd_tot);

	if (track0 == 0 || spt != DI_RAW_SECTORS_PER_TRACK)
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


/* How a raw image of a disk with a short track 0 might be laid out: padded,
   keeping the track's unused slots, or packed, leaving them out. */
typedef struct
{
	diskimage_id disk;
	long long slots;	/* whole sectors in the file */
	u_int total;		/* DD.TOT */
	u_int spt;
	u_int t0s;
	int packed;		/* the layout being tried */
	u_int beyond;		/* checks made of sectors at or past T0S */
	u_int faults;		/* of those, the ones that failed */
} t0_layout;


/* Read LSN 'lsn' as the layout being tried would place it.  Return 0, or -1
   if the file does not hold it. */
static int layout_read(const t0_layout *layout, u_int lsn, u_char *sector)
{
	long long slot = lsn >= layout->t0s && !layout->packed ? (long long)lsn + layout->spt - layout->t0s : lsn;

	if (lsn >= layout->total || slot >= layout->slots)
	{
		return -1;
	}

	return di_read_at(layout->disk, slot * DI_RAW_SECTOR_SIZE, sector, DI_RAW_SECTOR_SIZE) == 0 ? 0 : -1;
}


/* Record a check of a sector at 'lsn'.  Only a sector at or past T0S tells
   the layouts apart, since the sectors before it are in the same slots in
   both. */
static void layout_check(t0_layout *layout, u_int lsn, int good)
{
	if (lsn >= layout->t0s)
	{
		layout->beyond++;
		layout->faults += !good;
	}
}


/* Return 1 if 'sector' could be a file descriptor: linked, with segments
   inside the disk and enough of them for the file's size. */
static int plausible_fd(const t0_layout *layout, const u_char *sector)
{
	const fd_stats *fd = (const fd_stats *)sector;
	unsigned long long allocated = 0;
	int i;

	if (fd->fd_lnk == 0)
	{
		return 0;
	}
	for (i = 0; i < NUM_SEGS; i++)
	{
		u_int lsn = int3((u_char *)fd->fd_seg[i].lsn);
		u_int count = int2((u_char *)fd->fd_seg[i].num);

		if (count == 0)
		{
			break;
		}
		if (lsn == 0 || (unsigned long long)lsn + count > layout->total)
		{
			return 0;
		}
		allocated += count;
	}

	return int4((u_char *)fd->fd_siz) <= allocated * DI_RAW_SECTOR_SIZE;
}


/* Check the directory whose file descriptor is at 'lsn', and whose parent's
   is at 'parent': its descriptor, its ".." and "." entries, and, while
   'depth' allows, the descriptors of the files it lists. */
static void layout_check_dir(t0_layout *layout, u_int lsn, u_int parent, int depth)
{
	u_char fd_sector[DI_RAW_SECTOR_SIZE], sector[DI_RAW_SECTOR_SIZE];
	const fd_stats *fd = (const fd_stats *)fd_sector;
	const os9_dir_entry *entry = (const os9_dir_entry *)sector;
	u_int entries = DI_RAW_SECTOR_SIZE / sizeof(os9_dir_entry);
	u_int checked = 0, sectors, used;
	int i;

	if (layout->faults != 0)
	{
		/* One fault settles this layout, so the rest need not be read. */
		return;
	}
	if (layout_read(layout, lsn, fd_sector) != 0 || !plausible_fd(layout, fd_sector) ||
	    (fd->fd_att & 0x80) == 0)
	{
		layout_check(layout, lsn, 0);
		return;
	}
	layout_check(layout, lsn, 1);

	/* Only the entries inside the directory's size are real; the rest of
	   its last sector and cluster can hold anything, such as format's
	   fill. */
	used = int4((u_char *)fd->fd_siz) / sizeof(os9_dir_entry);
	sectors = (used + entries - 1) / entries;
	if (sectors > 256)
	{
		sectors = 256;
	}
	for (i = 0; i < NUM_SEGS && checked < sectors; i++)
	{
		u_int data = int3((u_char *)fd->fd_seg[i].lsn);
		u_int count = int2((u_char *)fd->fd_seg[i].num);
		u_int n;

		if (count == 0)
		{
			break;
		}
		for (n = 0; n < count && checked < sectors; n++, data++)
		{
			u_int e;

			if (layout_read(layout, data, sector) != 0)
			{
				layout_check(layout, data, 0);
				return;
			}
			if (checked == 0)
			{
				/* A directory starts with "..", then ".". */
				int good = entry[0].name[0] == '.' && entry[0].name[1] == ('.' | 0x80) &&
					int3((u_char *)entry[0].lsn) == parent &&
					entry[1].name[0] == ('.' | 0x80) && int3((u_char *)entry[1].lsn) == lsn;

				layout_check(layout, data, good);
				if (!good || depth == 0)
				{
					/* Past the depth limit only the first
					   sector is checked. */
					return;
				}
			}
			for (e = checked == 0 ? 2 : 0; e < entries && checked * entries + e < used &&
			     layout->faults == 0; e++)
			{
				u_int file = int3((u_char *)entry[e].lsn);
				u_char file_fd[DI_RAW_SECTOR_SIZE];

				if (entry[e].name[0] == 0)
				{
					continue;
				}
				if (layout_read(layout, file, file_fd) != 0 || !plausible_fd(layout, file_fd))
				{
					layout_check(layout, file, 0);
				}
				else if (((const fd_stats *)file_fd)->fd_att & 0x80)
				{
					layout_check_dir(layout, file, lsn, depth - 1);
				}
				else
				{
					layout_check(layout, file, 1);
				}
			}
			checked++;
		}
	}
}


/* Return 1 if the allocation bitmap marks as used a cluster that lies wholly
   in the last spt - t0s LSNs.  A padded image as long as the file holds none
   of those LSNs, so the image can only be packed.  A cluster that also
   covers an LSN before them, or one past DD.TOT, does not count: a padded
   image's file can set its bit, and so can formatting, which marks a last
   cluster that runs past DD.TOT as used.  Only a bitmap on track 0 is read,
   as it is in the same slots in either layout. */
static int bitmap_uses_tail(const t0_layout *layout, const lsn0_sect *lsn0)
{
	int is_osk = memcmp(lsn0->dd_sync, "Cruz", 4) == 0;
	u_int map = is_osk && int4((u_char *)lsn0->dd_maplsn) != 0 ? int4((u_char *)lsn0->dd_maplsn) : 1;
	u_int spc = int2((u_char *)lsn0->dd_bit);
	u_int cluster;

	if (spc == 0)
	{
		return 0;
	}
	for (cluster = (layout->total - (layout->spt - layout->t0s) + spc - 1) / spc;
	     (unsigned long long)(cluster + 1) * spc <= layout->total; cluster++)
	{
		u_int byte = cluster / 8;
		u_char sector[DI_RAW_SECTOR_SIZE];

		if (byte >= int2((u_char *)lsn0->dd_map) || map + byte / DI_RAW_SECTOR_SIZE >= layout->t0s ||
		    layout_read(layout, map + byte / DI_RAW_SECTOR_SIZE, sector) != 0)
		{
			return 0;
		}
		if (sector[byte % DI_RAW_SECTOR_SIZE] & (0x80 >> (cluster % 8)))
		{
			return 1;
		}
	}

	return 0;
}


/* Return the sectors on track 0 if the file is a packed image of a disk with
   a short track 0, one that leaves out the track's unused slots so each LSN
   is at its own slot; return 0 if not.  It must hold exactly DD.TOT sectors,
   but a padded image that is still growing can be that long too.  It is
   packed if the file system reads true as packed and either the bitmap
   marks a sector a padded image that long would not hold, or the file
   system reads true only as packed.  Otherwise it is taken as padded. */
static u_int raw_packed_track0(diskimage_id disk, const lsn0_sect *lsn0, long long slots)
{
	t0_layout packed, padded;

	memset(&packed, 0, sizeof(packed));
	packed.disk = disk;
	packed.slots = slots;
	packed.total = int3((u_char *)lsn0->dd_tot);
	packed.t0s = short_track0(lsn0, &packed.spt);
	packed.packed = 1;
	if (packed.t0s == 0 || slots != (long long)packed.total)
	{
		return 0;
	}
	padded = packed;
	padded.packed = 0;

	/* A set bit means a cluster was allocated, not written, so the bitmap
	   counts only if the file system also reads true as packed. */
	layout_check_dir(&packed, int3((u_char *)lsn0->dd_dir), int3((u_char *)lsn0->dd_dir), 2);
	if (packed.faults != 0)
	{
		return 0;
	}
	if (bitmap_uses_tail(&padded, lsn0))
	{
		return packed.t0s;
	}
	if (packed.beyond == 0)
	{
		return 0;
	}
	layout_check_dir(&padded, int3((u_char *)lsn0->dd_dir), int3((u_char *)lsn0->dd_dir), 2);

	return padded.faults != 0 ? packed.t0s : 0;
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

		disk->raw_packed_t0s = raw_packed_track0(disk, (const lsn0_sect *)lsn0, slots);
		track0 = disk->raw_packed_t0s ? 0 : raw_short_track0((const lsn0_sect *)lsn0, slots);
		if (track0 != 0)
		{
			disk->raw_track0 = track0;
			disk->raw_missing = DI_RAW_SECTORS_PER_TRACK - track0;
		}
	}

	di_raw_set_slots(disk, slots);

	return 0;
}


static diskimage_id open_disks;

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
	new_disk->pathname = strdup(pathname);
	if (new_disk->pathname == NULL)
	{
		free(new_disk);
		return UnixToCoCoError(ENOMEM);
	}

	ec = open_file(pathname, (mode & FAM_WRITE) ? "r+b" : "rb", &new_disk->fd, header, &file_size);
	if (ec != 0)
	{
		free(new_disk->pathname);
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

	new_disk->next = open_disks;
	open_disks = new_disk;
	*disk = new_disk;

	return 0;
}


void _diskimage_set_file(diskimage_id disk, long long file)
{
	disk->file = file;
	disk->file_set = 1;
	disk->file_deleted = 0;
}


void _diskimage_delete_file(diskimage_id disk)
{
	if (disk->file_set)
	{
		_diskimage_delete_file_at(disk, disk->file);
	}
}


void _diskimage_delete_file_at(diskimage_id disk, long long file)
{
	diskimage_id other;

	for (other = open_disks; other != NULL; other = other->next)
	{
		if (other != disk && other->file_set && other->file == file &&
		    strcmp(other->pathname, disk->pathname) == 0)
		{
			other->file_deleted = 1;
		}
	}
}


int _diskimage_file_deleted(diskimage_id disk)
{
	return disk->file_deleted;
}


error_code _diskimage_close(diskimage_id disk)
{
	error_code ec = 0;
	diskimage_id *link;

	if (disk == NULL)
	{
		return EOS_IA;
	}

	/* One that failed to open is not in the list. */
	for (link = &open_disks; *link != NULL; link = &(*link)->next)
	{
		if (*link == disk)
		{
			*link = disk->next;
			break;
		}
	}

	if (fclose(disk->fd) != 0)
	{
		ec = EOS_WRITE;
	}
	di_hfe_free(disk);
	free(disk->table);
	free(disk->ids);
	free(disk->pathname);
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
	geometry->packed_track0 = disk->raw_packed_t0s != 0;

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
		geometry->sectors_track0 = disk->raw_packed_t0s ? disk->raw_packed_t0s :
					   disk->sectors_per_track - disk->raw_missing;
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
