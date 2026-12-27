/********************************************************************
 * libdiskimagehfe.c - HFE (HxC Floppy Emulator) images
 *
 * An HFE file is a 512 byte header, a table of where each cylinder's
 * track is, and the tracks.  A track is stored in 512 byte blocks, the
 * first 256 bytes of each for side 0 and the second 256 for side 1.  Its
 * bytes are bit cells, least significant bit first, at twice the header's
 * bit rate: each data bit of an MFM byte takes two cells, a clock and a
 * data cell.
 *
 * The whole file is read when the image is opened, and kept the same as
 * the file.  Each side of each track is decoded as MFM, and as FM with one
 * or two image cells to an FM cell, so a single density track 0 is found
 * whether it was recorded at the double density rate or not.  The
 * positions this records are cells along the side, not file offsets.
 *
 * A sector write encodes the data and CRC in place.  The first clock cell
 * of the data follows from the last bit of the address mark, and the clock
 * cell after the CRC is set from the CRC's last bit and the next one on the
 * track, so the cells either side of the write stay valid MFM.
 *
 * New images are made at 250 kbit/s.  Tracks are laid out as a DMK track
 * is, and the track table gives each the 6250 bytes of a 300 rpm
 * revolution, as hxcfe does.  Gap 4 carries on to the end of the last
 * 256 byte block, where no drive plays it.  A single
 * density track is FM at the same rate, each FM cell two image cells with
 * the pulse in the first.
 ********************************************************************/
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "libdiskimageint.h"

#define HFE_HEADER_SIZE		512
#define HFE_BLOCK_SIZE		512
#define HFE_CHUNK_SIZE		256	/* one side's share of a block */
#define HFE_LUT_ENTRY_SIZE	4
#define HFE_SIGNATURE		"HXCPICFE"
#define HFE_V3_SIGNATURE	"HXCHFEV3"
#define HFE_SIGNATURE_SIZE	8
#define HFE_REVISION_V1		0

/* Header fields */
#define HFE_REVISION		0x08
#define HFE_TRACKS		0x09
#define HFE_SIDES		0x0A
#define HFE_ENCODING		0x0B
#define HFE_BITRATE		0x0C
#define HFE_RPM			0x0E
#define HFE_INTERFACE		0x10
#define HFE_DNU			0x11
#define HFE_LUT_BLOCK		0x12
#define HFE_T0S0_ALT		0x16
#define HFE_T0S0_ENCODING	0x17
#define HFE_T0S1_ALT		0x18
#define HFE_T0S1_ENCODING	0x19

#define HFE_ENCODING_MFM	0x00
#define HFE_ENCODING_FM		0x02
#define HFE_INTERFACE_SHUGART_DD	0x07
#define HFE_CREATE_BITRATE	250
#define HFE_CREATE_RPM		300
#define HFE_ALT_ENCODING_ON	0x00
#define HFE_UNUSED		0xFF

#define CELLS_PER_BYTE		16	/* clock and data cells of 8 bits */
#define MFM_SYNC_A1		0x4489	/* $A1 with a missing clock */
#define MFM_SYNC_C2		0x5224	/* $C2 with a missing clock */
#define MFM_A1_MISSING_CLOCK	5	/* the bit, from the top, whose clock is left out */
#define MFM_C2_MISSING_CLOCK	4
#define FM_MARK_CLOCK		0xC7
#define FM_INDEX_CLOCK		0xD7
#define FM_DATA_CLOCK		0xFF
#define NO_MISSING_CLOCK	0xFF

/* How far the WD179x looks past an ID field for the data address mark,
   in bytes, with room for the sync bytes before the mark. */
#define DAM_WINDOW_DD		(43 + 4)
#define DAM_WINDOW_SD		(30 + 1)

/* Most IDs one side of a track can hold. */
#define HFE_MAX_IDS		DI_MAX_TRACK_IDS

struct di_hfe
{
	u_char *file;		/* the whole file */
	long long size;
	long long *track_offset;	/* file offset of each cylinder's blocks */
	u_int *side_length;	/* bytes of cells on each side of each cylinder */
};

/* One way of seeing a side's cells: as cells of stride image cells,
   starting phase cells in.  A cell of the view holds a pulse if any image
   cell it covers does. */
typedef struct
{
	const u_char *cells;
	long count;		/* cells in the view */
	u_int stride;
	u_int phase;
} cell_view;


static u_int le16(const u_char *p)
{
	return p[0] | (p[1] << 8);
}


static void put_le16(u_char *p, u_int value)
{
	p[0] = (u_char)value;
	p[1] = (u_char)(value >> 8);
}


int di_hfe_probe(const u_char *header, long long file_size)
{
	if (file_size < HFE_HEADER_SIZE)
	{
		return 0;
	}

	/* Version 3 is recognized, so it is not taken for a raw image, and
	   refused when opened. */
	return memcmp(header, HFE_SIGNATURE, HFE_SIGNATURE_SIZE) == 0 ||
	       memcmp(header, HFE_V3_SIGNATURE, HFE_SIGNATURE_SIZE) == 0;
}


/* Where a byte of cells is in the file. */
static long long cell_byte_offset(const di_hfe *hfe, u_int cylinder, u_int side, long n)
{
	return hfe->track_offset[cylinder] + (long long)(n / HFE_CHUNK_SIZE) * HFE_BLOCK_SIZE +
		side * HFE_CHUNK_SIZE + n % HFE_CHUNK_SIZE;
}


static int get_cell(const di_hfe *hfe, u_int cylinder, u_int side, long t)
{
	return (hfe->file[cell_byte_offset(hfe, cylinder, side, t >> 3)] >> (t & 7)) & 1;
}


static void set_cell(di_hfe *hfe, u_int cylinder, u_int side, long t, int value)
{
	u_char *byte = &hfe->file[cell_byte_offset(hfe, cylinder, side, t >> 3)];

	if (value)
	{
		*byte |= (u_char)(1 << (t & 7));
	}
	else
	{
		*byte &= (u_char)~(1 << (t & 7));
	}
}


/* Move a side's cell bytes first to last between memory and the file, a
   block's share at a time. */
static error_code transfer_cells(diskimage_id disk, u_int cylinder, u_int side, long first, long last, int write)
{
	di_hfe *hfe = disk->hfe;

	while (first <= last)
	{
		long end = (first / HFE_CHUNK_SIZE + 1) * HFE_CHUNK_SIZE;
		long long offset = cell_byte_offset(hfe, cylinder, side, first);
		error_code ec;

		if (end > last + 1)
		{
			end = last + 1;
		}
		ec = write ? di_write_at(disk, offset, &hfe->file[offset], (size_t)(end - first)) :
			     di_read_at(disk, offset, &hfe->file[offset], (size_t)(end - first));
		if (ec != 0)
		{
			return ec;
		}
		first = end;
	}

	return 0;
}


/* Read a sector's data and CRC cells again, with a byte of cells either
   side, as another open of the file may have changed them. */
static error_code refresh_sector(diskimage_id disk, const di_sector *sector)
{
	long first = sector->data_off / 8 - 1;
	long last = (sector->data_off + (long)(sector->size + 2) * sector->step) / 8 + 1;
	long length = (long)disk->hfe->side_length[sector->cylinder];

	return transfer_cells(disk, sector->cylinder, sector->side, first < 0 ? 0 : first,
			      last < length ? last : length - 1, 0);
}


static int view_cell(const cell_view *view, long i)
{
	long t = view->phase + i * (long)view->stride;
	int value = 0;
	u_int k;

	for (k = 0; k < view->stride; k++, t++)
	{
		value |= (view->cells[t >> 3] >> (t & 7)) & 1;
	}

	return value;
}


/* The data bits of the byte whose cells start at i. */
static u_char view_byte(const cell_view *view, long i)
{
	u_char byte = 0;
	int bit;

	for (bit = 0; bit < 8; bit++)
	{
		byte = (u_char)((byte << 1) | view_cell(view, i + bit * 2 + 1));
	}

	return byte;
}


static u_int view_pattern(const cell_view *view, long i)
{
	u_int pattern = 0;
	int k;

	for (k = 0; k < CELLS_PER_BYTE; k++)
	{
		pattern = (pattern << 1) | view_cell(view, i + k);
	}

	return pattern;
}


/* The cells of an FM byte with its clock bits. */
static u_int fm_pattern(u_char data, u_char clock)
{
	u_int pattern = 0;
	int bit;

	for (bit = 7; bit >= 0; bit--)
	{
		pattern = (pattern << 2) | (((clock >> bit) & 1) << 1) | ((data >> bit) & 1);
	}

	return pattern;
}


static int is_data_mark(u_char byte)
{
	return byte >= 0xF8 && byte <= 0xFB;
}


/* Find the next address mark whose cells end before limit, starting no
   earlier than from.  Returns where the mark byte's cells start, and the
   mark in *mark, or -1 if there is none.  An MFM mark follows one or more
   $A1 sync bytes; an FM mark is a byte with the clock $C7. */
static long find_mark(const cell_view *view, int double_density, long from, long limit, u_char *mark)
{
	u_int shift = 0;
	long i;

	if (limit > view->count)
	{
		limit = view->count;
	}

	for (i = from; i < limit; i++)
	{
		shift = ((shift << 1) | view_cell(view, i)) & 0xFFFF;
		if (i - from < CELLS_PER_BYTE - 1)
		{
			continue;
		}

		if (double_density)
		{
			long j = i + 1;

			if (shift != MFM_SYNC_A1)
			{
				continue;
			}
			while (j + CELLS_PER_BYTE <= view->count && view_pattern(view, j) == MFM_SYNC_A1)
			{
				j += CELLS_PER_BYTE;
			}
			if (j + CELLS_PER_BYTE > view->count)
			{
				return -1;
			}
			*mark = view_byte(view, j);
			return j;
		}
		else
		{
			static const u_char marks[] = { 0xFE, 0xFB, 0xF8, 0xF9, 0xFA };
			size_t k;

			for (k = 0; k < sizeof(marks); k++)
			{
				if (shift == fm_pattern(marks[k], FM_MARK_CLOCK))
				{
					*mark = marks[k];
					return i + 1 - CELLS_PER_BYTE;
				}
			}
		}
	}

	return -1;
}


/* Find the sector IDs on one side of a track in one view of its cells.
   Positions are recorded in image cells.  With valid_only, IDs with a bad
   CRC are passed over: a view that does not suit the track can find what
   only looks like a mark. */
static int decode_view(const cell_view *view, int double_density, u_int cylinder, u_int side,
		       di_track_id *ids, int count, int valid_only)
{
	unsigned short crc_init = double_density ? DI_CRC_INIT_DD : DI_CRC_INIT_SD;
	long cells_per_byte = CELLS_PER_BYTE;
	long step = CELLS_PER_BYTE * (long)view->stride;
	long i = 0;

	while (count < HFE_MAX_IDS)
	{
		di_track_id *entry = &ids[count];
		di_sector *sector = &entry->sector;
		u_char id[7], field[1 + DI_MAX_SECTOR_SIZE];
		u_char mark = 0, data_mark = 0;
		long position, id_end, data_mark_at, data;
		int k, size;
		int crc_ok;

		position = find_mark(view, double_density, i, view->count, &mark);
		if (position < 0)
		{
			break;
		}
		i = position + cells_per_byte;
		if (mark != 0xFE)
		{
			continue;
		}

		id_end = position + 7 * cells_per_byte;
		if (id_end > view->count)
		{
			break;
		}
		for (k = 0; k < 7; k++)
		{
			id[k] = view_byte(view, position + k * cells_per_byte);
		}
		crc_ok = di_crc16(crc_init, id, 5) == ((id[5] << 8) | id[6]);
		if (valid_only && !crc_ok)
		{
			continue;
		}
		i = id_end;

		memset(entry, 0, sizeof(*entry));
		entry->id_start = view->phase + position * (long)view->stride;
		entry->id_end = entry->id_start + 7 * step;
		sector->cylinder = (unsigned short)cylinder;
		sector->side = (u_char)side;
		sector->id = id[3];
		sector->step = (u_char)step;
		sector->size = (unsigned short)(128 << (id[4] & 3));
		count++;

		data_mark_at = find_mark(view, double_density, id_end, id_end +
					 (double_density ? DAM_WINDOW_DD : DAM_WINDOW_SD) * cells_per_byte,
					 &data_mark);
		if (data_mark_at < 0 || !is_data_mark(data_mark))
		{
			continue;
		}

		size = sector->size;
		data = data_mark_at + cells_per_byte;
		if (data + (long)(size + 2) * cells_per_byte > view->count)
		{
			continue;
		}

		field[0] = data_mark;
		for (k = 0; k < size; k++)
		{
			field[1 + k] = view_byte(view, data + k * cells_per_byte);
		}
		sector->data_off = view->phase + data * (long)view->stride;
		sector->mark = data_mark;
		if (double_density)
		{
			sector->flags |= DI_FLAG_DOUBLE_DENSITY;
		}
		if (data_mark == 0xF8 || data_mark == 0xF9)
		{
			sector->flags |= DISKIMAGE_SECTOR_DELETED;
		}
		if (di_crc16(crc_init, field, 1 + size) !=
		    ((view_byte(view, data + size * cells_per_byte) << 8) |
		     view_byte(view, data + (size + 1) * cells_per_byte)))
		{
			sector->flags |= DISKIMAGE_SECTOR_CRC_ERROR;
		}
		entry->valid = crc_ok && id[1] == cylinder;
		i = data + (long)(size + 2) * cells_per_byte;
	}

	return count;
}


static void make_view(cell_view *view, const u_char *cells, long bits, u_int stride, u_int phase)
{
	view->cells = cells;
	view->stride = stride;
	view->phase = phase;
	view->count = bits > (long)phase ? (bits - (long)phase) / (long)stride : 0;
}


/* Decode one side of a track, in the order its IDs are recorded. */
static error_code decode_side(diskimage_id disk, u_int cylinder, u_int side, u_char *cells, di_track_id *ids)
{
	di_hfe *hfe = disk->hfe;
	long length = hfe->side_length[cylinder];
	long bits = length * 8;
	cell_view view;
	int count, fm_count[2], i, j;
	long n;

	for (n = 0; n < length; n++)
	{
		cells[n] = hfe->file[cell_byte_offset(hfe, cylinder, side, n)];
	}

	/* MFM, and FM at the image's own rate */
	make_view(&view, cells, bits, 1, 0);
	count = decode_view(&view, 1, cylinder, side, ids, 0, 0);
	count = decode_view(&view, 0, cylinder, side, ids, count, 1);

	/* FM at half the image's rate, at whichever phase finds more */
	make_view(&view, cells, bits, 2, 0);
	fm_count[0] = decode_view(&view, 0, cylinder, side, ids, count, 1) - count;
	make_view(&view, cells, bits, 2, 1);
	fm_count[1] = decode_view(&view, 0, cylinder, side, ids, count, 1) - count;
	if (fm_count[0] >= fm_count[1])
	{
		make_view(&view, cells, bits, 2, 0);
		fm_count[0] = decode_view(&view, 0, cylinder, side, ids, count, 1) - count;
	}
	count += fm_count[0] >= fm_count[1] ? fm_count[0] : fm_count[1];

	/* The decoders each found theirs in order; merge them. */
	for (i = 1; i < count; i++)
	{
		di_track_id entry = ids[i];

		for (j = i; j > 0 && ids[j - 1].id_start > entry.id_start; j--)
		{
			ids[j] = ids[j - 1];
		}
		ids[j] = entry;
	}

	return di_table_add_track(disk, ids, count);
}


void di_hfe_free(diskimage_id disk)
{
	if (disk->hfe != NULL)
	{
		free(disk->hfe->file);
		free(disk->hfe->track_offset);
		free(disk->hfe->side_length);
		free(disk->hfe);
		disk->hfe = NULL;
	}
}


/* Check the header and the track table, and note where the tracks are. */
static error_code read_layout(diskimage_id disk)
{
	di_hfe *hfe = disk->hfe;
	const u_char *file = hfe->file;
	long long lut;
	u_int cylinder;

	if (memcmp(file, HFE_SIGNATURE, HFE_SIGNATURE_SIZE) != 0 || file[HFE_REVISION] != HFE_REVISION_V1)
	{
		return EOS_WT;
	}

	disk->cylinders = file[HFE_TRACKS];
	disk->sides = file[HFE_SIDES];
	disk->write_protected = file[DI_HFE_WRITE_PROTECT_OFFSET] == 0x00;
	lut = (long long)le16(&file[HFE_LUT_BLOCK]) * HFE_BLOCK_SIZE;
	if (disk->cylinders == 0 || (disk->sides != 1 && disk->sides != 2) || lut < HFE_HEADER_SIZE ||
	    lut + (long long)disk->cylinders * HFE_LUT_ENTRY_SIZE > hfe->size)
	{
		return EOS_WT;
	}

	hfe->track_offset = calloc(disk->cylinders, sizeof(*hfe->track_offset));
	hfe->side_length = calloc(disk->cylinders, sizeof(*hfe->side_length));
	if (hfe->track_offset == NULL || hfe->side_length == NULL)
	{
		return UnixToCoCoError(ENOMEM);
	}

	disk->data_start = hfe->size;
	for (cylinder = 0; cylinder < disk->cylinders; cylinder++)
	{
		const u_char *entry = &file[lut + cylinder * HFE_LUT_ENTRY_SIZE];
		u_int length = le16(&entry[2]) / 2;

		hfe->track_offset[cylinder] = (long long)le16(entry) * HFE_BLOCK_SIZE;
		hfe->side_length[cylinder] = length;
		if (hfe->track_offset[cylinder] < lut + (long long)disk->cylinders * HFE_LUT_ENTRY_SIZE)
		{
			return EOS_WT;
		}
		if (length > 0 &&
		    cell_byte_offset(hfe, cylinder, disk->sides - 1, (long)length - 1) >= hfe->size)
		{
			return EOS_WT;
		}
		if (hfe->track_offset[cylinder] < disk->data_start)
		{
			disk->data_start = hfe->track_offset[cylinder];
		}
	}

	return 0;
}


error_code di_hfe_load(diskimage_id disk)
{
	di_track_id *ids;
	u_char *cells;
	u_int cylinder, side, longest = 0;
	error_code ec;

	disk->hfe = calloc(1, sizeof(*disk->hfe));
	if (disk->hfe == NULL)
	{
		return UnixToCoCoError(ENOMEM);
	}
	if (fseeko(disk->fd, 0, SEEK_END) != 0 || (disk->hfe->size = (long long)ftello(disk->fd)) < HFE_HEADER_SIZE)
	{
		return EOS_READ;
	}
	disk->hfe->file = malloc((size_t)disk->hfe->size);
	if (disk->hfe->file == NULL)
	{
		return UnixToCoCoError(ENOMEM);
	}
	ec = di_read_at(disk, 0, disk->hfe->file, (size_t)disk->hfe->size);
	if (ec == 0)
	{
		ec = read_layout(disk);
	}
	if (ec != 0)
	{
		return ec;
	}

	for (cylinder = 0; cylinder < disk->cylinders; cylinder++)
	{
		if (disk->hfe->side_length[cylinder] > longest)
		{
			longest = disk->hfe->side_length[cylinder];
		}
	}
	cells = malloc(longest + 1);
	ids = malloc(HFE_MAX_IDS * sizeof(*ids));
	if (cells == NULL || ids == NULL)
	{
		free(cells);
		free(ids);
		return UnixToCoCoError(ENOMEM);
	}

	for (cylinder = 0; cylinder < disk->cylinders && ec == 0; cylinder++)
	{
		for (side = 0; side < disk->sides && ec == 0; side++)
		{
			ec = decode_side(disk, cylinder, side, cells, ids);
		}
	}

	free(cells);
	free(ids);

	return ec;
}


error_code di_hfe_read(diskimage_id disk, const di_sector *sector, u_char *buffer)
{
	const di_hfe *hfe = disk->hfe;
	long stride = sector->step / CELLS_PER_BYTE;
	long t = sector->data_off;
	u_int i;
	int bit;
	error_code ec = refresh_sector(disk, sector);

	if (ec != 0)
	{
		return ec;
	}

	for (i = 0; i < sector->size; i++)
	{
		u_char byte = 0;

		for (bit = 0; bit < 8; bit++)
		{
			long cell = t + (bit * 2 + 1) * stride;
			int value = 0;
			long k;

			for (k = 0; k < stride; k++)
			{
				value |= get_cell(hfe, sector->cylinder, sector->side, cell + k);
			}
			byte = (u_char)((byte << 1) | value);
		}
		buffer[i] = byte;
		t += sector->step;
	}

	return (sector->flags & DISKIMAGE_SECTOR_CRC_ERROR) ? EOS_CRC : 0;
}


/* Record one FM cell, as stride image cells with the pulse, if any, in the
   one pulse picks. */
static void set_fm_cell(di_hfe *hfe, u_int cylinder, u_int side, long t, long stride, long pulse,
			int value)
{
	long k;

	for (k = 0; k < stride; k++)
	{
		set_cell(hfe, cylinder, side, t + k, value && k == pulse);
	}
}


/* Which of its stride image cells the FM cell at t has its pulse in.  Other
   tools put it in the second, so new cells must follow the track's own. */
static long fm_pulse(const di_hfe *hfe, u_int cylinder, u_int side, long t, long stride)
{
	long k;

	for (k = 0; k < stride; k++)
	{
		if (t + k >= 0 && get_cell(hfe, cylinder, side, t + k))
		{
			return k;
		}
	}

	return 0;
}


error_code di_hfe_write(diskimage_id disk, const di_sector *sector, const u_char *data)
{
	di_hfe *hfe = disk->hfe;
	int double_density = (sector->flags & DI_FLAG_DOUBLE_DENSITY) != 0;
	long stride = sector->step / CELLS_PER_BYTE;
	long bits = (long)hfe->side_length[sector->cylinder] * 8;
	long t = sector->data_off;
	long end;
	u_char field[1 + DI_MAX_SECTOR_SIZE + 2];
	unsigned short crc;
	u_int i, total = sector->size + 2;
	int bit, previous;
	long pulse = 0;
	error_code ec = refresh_sector(disk, sector);

	if (ec != 0)
	{
		return ec;
	}

	field[0] = sector->mark;
	memcpy(&field[1], data, sector->size);
	crc = di_crc16(double_density ? DI_CRC_INIT_DD : DI_CRC_INIT_SD, field, 1 + sector->size);
	field[1 + sector->size] = (u_char)(crc >> 8);
	field[2 + sector->size] = (u_char)crc;

	/* The data cell of the mark's last bit decides the first clock.  In FM
	   its clock cell is always a pulse, and shows where pulses fall. */
	previous = get_cell(hfe, sector->cylinder, sector->side, t - 1);
	if (!double_density)
	{
		pulse = fm_pulse(hfe, sector->cylinder, sector->side, t - 2 * stride, stride);
	}
	for (i = 0; i < total; i++)
	{
		u_char byte = field[1 + i];

		for (bit = 7; bit >= 0; bit--)
		{
			int value = (byte >> bit) & 1;

			if (double_density)
			{
				set_cell(hfe, sector->cylinder, sector->side, t, !previous && !value);
				set_cell(hfe, sector->cylinder, sector->side, t + 1, value);
				t += 2;
			}
			else
			{
				set_fm_cell(hfe, sector->cylinder, sector->side, t, stride, pulse, 1);
				set_fm_cell(hfe, sector->cylinder, sector->side, t + stride, stride, pulse, value);
				t += 2 * stride;
			}
			previous = value;
		}
	}

	/* The next clock cell depends on the CRC's last bit. */
	end = t;
	if (double_density && t + 1 < bits)
	{
		int next = get_cell(hfe, sector->cylinder, sector->side, t + 1);

		set_cell(hfe, sector->cylinder, sector->side, t, !previous && !next);
		end = t + 1;
	}

	return transfer_cells(disk, sector->cylinder, sector->side, sector->data_off / 8, (end - 1) / 8, 1);
}


/* A field of a sector, in cells along its side. */
typedef struct
{
	diskimage_byte_kind kind;
	long long start;
	long long end;
	u_int step;		/* cells per decoded byte */
} cell_field;


/* The cell bytes a field is said to hold: those with their middle cell in
   it, so that neighbouring fields do not share a byte. */
static void field_bytes(const cell_field *field, long long *first, long long *end)
{
	*first = (field->start + 3) / 8;
	*end = (field->end + 3) / 8;
}


/* Describe a byte of a track's blocks. */
void di_hfe_query_byte(diskimage_id disk, long long offset, diskimage_byte_info *info)
{
	const di_hfe *hfe = disk->hfe;
	diskimage_byte_region *region = &info->region;
	long long chunk_first, chunk_end, n = 0, chunk_start = 0;
	long long next_track = info->file_size;
	u_int cylinder, side = 0, i;
	int found = 0;

	region->step = 0;
	for (cylinder = 0; cylinder < disk->cylinders; cylinder++)
	{
		long long start = hfe->track_offset[cylinder];
		long long blocks = ((long long)hfe->side_length[cylinder] + HFE_CHUNK_SIZE - 1) / HFE_CHUNK_SIZE;

		if (offset >= start && offset < start + blocks * HFE_BLOCK_SIZE)
		{
			long long relative = offset - start;

			side = (u_int)(relative % HFE_BLOCK_SIZE / HFE_CHUNK_SIZE);
			n = relative / HFE_BLOCK_SIZE * HFE_CHUNK_SIZE + relative % HFE_CHUNK_SIZE;
			chunk_start = start + relative / HFE_BLOCK_SIZE * HFE_BLOCK_SIZE + side * HFE_CHUNK_SIZE;
			found = 1;
			break;
		}
		if (start > offset && start < next_track)
		{
			next_track = start;
		}
	}

	/* Between tracks, or past the last */
	if (!found)
	{
		region->kind = DISKIMAGE_BYTE_UNUSED;
		region->start = offset;
		region->end = next_track;
		return;
	}

	region->sector.cylinder = cylinder;
	region->sector.side = side;
	chunk_first = n - n % HFE_CHUNK_SIZE;
	chunk_end = chunk_first + HFE_CHUNK_SIZE;
	if (chunk_end > hfe->side_length[cylinder])
	{
		chunk_end = hfe->side_length[cylinder];
	}

	/* A side the disk does not have, or the end of a block past the track */
	if (side >= disk->sides || n >= chunk_end)
	{
		region->kind = DISKIMAGE_BYTE_UNUSED;
		region->start = chunk_start + (n >= chunk_end ? chunk_end - chunk_first : 0);
		region->end = chunk_start + (n >= chunk_end ? HFE_CHUNK_SIZE : chunk_end - chunk_first);
		return;
	}

	region->kind = DISKIMAGE_BYTE_GAP;
	region->start = chunk_start;
	region->end = chunk_start + (chunk_end - chunk_first);

	for (i = 0; i < disk->id_count; i++)
	{
		const di_track_id *id = &disk->ids[i];
		const di_sector *sector = &id->sector;
		cell_field fields[4];
		int field_count = 1, f;
		diskimage_byte_region candidate;
		long long index;

		if (sector->cylinder != cylinder || sector->side != side)
		{
			continue;
		}

		memset(&candidate, 0, sizeof(candidate));
		memset(fields, 0, sizeof(fields));
		index = di_table_find(disk, sector->cylinder, sector->side, sector->id);
		candidate.sector.cylinder = sector->cylinder;
		candidate.sector.side = sector->side;
		candidate.sector.sector = sector->id;
		candidate.sector.size = sector->size;
		candidate.sector.flags = sector->flags & DI_FLAG_PUBLIC;
		candidate.logical = id->valid && index >= 0 && disk->table[index].data_off == sector->data_off;
		if (candidate.logical)
		{
			candidate.sector.flags = disk->table[index].flags & DI_FLAG_PUBLIC;
		}

		fields[0].kind = DISKIMAGE_BYTE_ID;
		fields[0].start = id->id_start;
		fields[0].end = id->id_end;
		fields[0].step = sector->step;
		if (sector->data_off != 0)
		{
			fields[1].kind = DISKIMAGE_BYTE_DATA_MARK;
			fields[1].start = sector->data_off - sector->step;
			fields[1].end = sector->data_off;
			fields[2].kind = DISKIMAGE_BYTE_DATA;
			fields[2].start = sector->data_off;
			fields[2].end = sector->data_off + (long long)sector->size * sector->step;
			fields[3].kind = DISKIMAGE_BYTE_CRC;
			fields[3].start = fields[2].end;
			fields[3].end = fields[3].start + 2LL * sector->step;
			fields[1].step = fields[2].step = fields[3].step = sector->step;
			field_count = 4;
		}

		for (f = 0; f < field_count; f++)
		{
			long long first, end;

			field_bytes(&fields[f], &first, &end);
			candidate.kind = fields[f].kind;
			if (n >= first && n < end)
			{
				if (region->kind == DISKIMAGE_BYTE_GAP || candidate.kind == DISKIMAGE_BYTE_ID)
				{
					long long from = first > chunk_first ? first : chunk_first;
					long long to = end < chunk_end ? end : chunk_end;
					long long middle = n * 8 + 4 - fields[f].start;

					candidate.start = chunk_start + (from - chunk_first);
					candidate.end = chunk_start + (to - chunk_first);
					candidate.index = middle > 0 ? (u_int)(middle / fields[f].step) : 0;
					*region = candidate;
				}
			}
			else if (end <= n && (!info->has_previous || end > info->previous.end))
			{
				/* Kept in cell bytes for now, put in file terms below */
				info->previous = candidate;
				info->previous.start = first;
				info->previous.end = end;
				info->has_previous = 1;
			}
			else if (first > n && (!info->has_next || first < info->next.start))
			{
				info->next = candidate;
				info->next.start = first;
				info->next.end = end;
				info->has_next = 1;
			}
		}
	}

	/* A gap ends at the fields either side, or at its block's share. */
	if (region->kind == DISKIMAGE_BYTE_GAP)
	{
		if (info->has_previous && info->previous.end > chunk_first)
		{
			region->start = chunk_start + (info->previous.end - chunk_first);
		}
		if (info->has_next && info->next.start < chunk_end)
		{
			region->end = chunk_start + (info->next.start - chunk_first);
		}
	}
	if (info->has_previous)
	{
		info->previous.start = cell_byte_offset(hfe, cylinder, side, (long)info->previous.start);
		info->previous.end = cell_byte_offset(hfe, cylinder, side, (long)info->previous.end - 1) + 1;
	}
	if (info->has_next)
	{
		info->next.start = cell_byte_offset(hfe, cylinder, side, (long)info->next.start);
		info->next.end = cell_byte_offset(hfe, cylinder, side, (long)info->next.end - 1) + 1;
	}
}


/* Mark the bits of a byte whose clocks are left out, for an MFM encoding. */
static void mark_sync(u_char *missing, int position, u_char byte, u_char expected, u_char bit)
{
	if (position >= 0 && byte == expected)
	{
		missing[position] = bit;
	}
}


/* Encode a track of MFM bytes as cells. */
static void encode_mfm(const u_char *raw, const u_char *missing, int length, u_char *cells)
{
	long t = 0;
	int i, bit, previous = 0;

	for (i = 0; i < length; i++)
	{
		for (bit = 7; bit >= 0; bit--)
		{
			int value = (raw[i] >> bit) & 1;
			int clock = !previous && !value && missing[i] != 7 - bit;

			if (clock)
			{
				cells[t >> 3] |= (u_char)(1 << (t & 7));
			}
			t++;
			if (value)
			{
				cells[t >> 3] |= (u_char)(1 << (t & 7));
			}
			t++;
			previous = value;
		}
	}
}


/* Encode a track of FM bytes, each held twice in raw, as cells of half the
   image's rate. */
static void encode_fm(const u_char *raw, const u_char *clocks, int length, u_char *cells)
{
	long t = 0;
	int i, bit;

	for (i = 0; i < length; i += 2)
	{
		u_int pattern = fm_pattern(raw[i], clocks[i / 2]);

		for (bit = 15; bit >= 0; bit--)
		{
			if ((pattern >> bit) & 1)
			{
				cells[t >> 3] |= (u_char)(1 << (t & 7));
			}
			t += 2;
		}
	}
}


/* Format one side of a track and encode it as cells. */
static void make_side(const di_layout *layout, u_int cylinder, u_int side, u_char *raw, u_char *special,
		      u_char *cells, int *double_density)
{
	int id_pos[DI_MAX_TRACK_IDS], data_pos[DI_MAX_TRACK_IDS];
	int count, i;

	memset(cells, 0, DI_HFE_TRACK_SIZE * 2);
	count = di_format_track(layout, cylinder, side, raw, id_pos, data_pos, double_density);
	memset(&raw[DI_MFM_TRACK_SIZE], *double_density ? DI_MFM_GAP_BYTE : DI_FM_GAP_BYTE,
	       DI_HFE_TRACK_SIZE - DI_MFM_TRACK_SIZE);

	if (*double_density)
	{
		int first_id = count > 0 ? id_pos[0] : DI_MFM_TRACK_SIZE;

		memset(special, NO_MISSING_CLOCK, DI_HFE_TRACK_SIZE);
		for (i = 0; i < count; i++)
		{
			int k;

			for (k = 1; k <= 3; k++)
			{
				mark_sync(special, id_pos[i] - k, raw[id_pos[i] - k], 0xA1, MFM_A1_MISSING_CLOCK);
				mark_sync(special, data_pos[i] - 1 - k, raw[data_pos[i] - 1 - k], 0xA1, MFM_A1_MISSING_CLOCK);
			}
		}
		for (i = 3; layout->index_mark && i < first_id; i++)
		{
			if (raw[i] == 0xFC && raw[i - 1] == 0xC2 && raw[i - 2] == 0xC2 && raw[i - 3] == 0xC2)
			{
				int k;

				for (k = 1; k <= 3; k++)
				{
					special[i - k] = MFM_C2_MISSING_CLOCK;
				}
				break;
			}
		}
		encode_mfm(raw, special, DI_HFE_TRACK_SIZE, cells);
	}
	else
	{
		int first_id = count > 0 ? id_pos[0] : DI_MFM_TRACK_SIZE;

		memset(special, FM_DATA_CLOCK, DI_HFE_TRACK_SIZE / 2);
		for (i = 0; i < count; i++)
		{
			special[id_pos[i] / 2] = FM_MARK_CLOCK;
			special[data_pos[i] / 2 - 1] = FM_MARK_CLOCK;
		}
		for (i = 2; layout->index_mark && i < first_id; i += 2)
		{
			if (raw[i] == 0xFC && raw[i - 2] == 0x00)
			{
				special[i / 2] = FM_INDEX_CLOCK;
				break;
			}
		}
		encode_fm(raw, special, DI_HFE_TRACK_SIZE, cells);
	}
}


error_code di_hfe_create(FILE *fd, const di_layout *layout)
{
	u_char header[HFE_HEADER_SIZE];
	u_int side_bytes = DI_HFE_TRACK_SIZE * 2;
	u_int blocks = side_bytes / HFE_CHUNK_SIZE;
	u_int lut_blocks = (layout->cylinders * HFE_LUT_ENTRY_SIZE + HFE_BLOCK_SIZE - 1) / HFE_BLOCK_SIZE;
	u_char *lut = malloc((size_t)lut_blocks * HFE_BLOCK_SIZE);
	u_char *track = malloc((size_t)blocks * HFE_BLOCK_SIZE);
	u_char *raw = malloc(DI_HFE_TRACK_SIZE);
	u_char *special = malloc(DI_HFE_TRACK_SIZE);
	u_char *cells = malloc(side_bytes);
	u_char base = layout->fm_all ? HFE_ENCODING_FM : HFE_ENCODING_MFM;
	u_int cylinder, side;
	error_code ec = 0;

	if (lut == NULL || track == NULL || raw == NULL || special == NULL || cells == NULL)
	{
		ec = UnixToCoCoError(ENOMEM);
	}

	if (ec == 0)
	{
		memset(header, HFE_UNUSED, sizeof(header));
		memcpy(header, HFE_SIGNATURE, HFE_SIGNATURE_SIZE);
		header[HFE_REVISION] = HFE_REVISION_V1;
		header[HFE_TRACKS] = (u_char)layout->cylinders;
		header[HFE_SIDES] = (u_char)layout->sides;
		header[HFE_ENCODING] = base;
		put_le16(&header[HFE_BITRATE], HFE_CREATE_BITRATE);
		put_le16(&header[HFE_RPM], HFE_CREATE_RPM);
		header[HFE_INTERFACE] = HFE_INTERFACE_SHUGART_DD;
		header[HFE_DNU] = 0;
		put_le16(&header[HFE_LUT_BLOCK], 1);
		header[DI_HFE_WRITE_PROTECT_OFFSET] = DI_HFE_WRITE_ALLOWED;

		/* Track 0 can differ, side by side. */
		for (side = 0; side < layout->sides; side++)
		{
			int double_density;
			u_char encoding;

			make_side(layout, 0, side, raw, special, cells, &double_density);
			encoding = double_density ? HFE_ENCODING_MFM : HFE_ENCODING_FM;
			if (encoding != base)
			{
				header[side ? HFE_T0S1_ALT : HFE_T0S0_ALT] = HFE_ALT_ENCODING_ON;
				header[side ? HFE_T0S1_ENCODING : HFE_T0S0_ENCODING] = encoding;
			}
		}
		ec = di_file_write(fd, header, sizeof(header));
	}

	/* The track length counts only the cells of one revolution, as hxcfe
	   has it; the rest of the last block is padding no drive plays. */
	if (ec == 0)
	{
		memset(lut, HFE_UNUSED, (size_t)lut_blocks * HFE_BLOCK_SIZE);
	}
	for (cylinder = 0; cylinder < layout->cylinders && ec == 0; cylinder++)
	{
		u_char *entry = &lut[cylinder * HFE_LUT_ENTRY_SIZE];

		put_le16(entry, 1 + lut_blocks + cylinder * blocks);
		put_le16(&entry[2], DI_MFM_TRACK_SIZE * 2 * 2);
	}
	if (ec == 0)
	{
		ec = di_file_write(fd, lut, (size_t)lut_blocks * HFE_BLOCK_SIZE);
	}

	for (cylinder = 0; cylinder < layout->cylinders && ec == 0; cylinder++)
	{
		memset(track, 0, (size_t)blocks * HFE_BLOCK_SIZE);
		for (side = 0; side < layout->sides; side++)
		{
			int double_density;
			u_int block;

			make_side(layout, cylinder, side, raw, special, cells, &double_density);
			for (block = 0; block < blocks; block++)
			{
				memcpy(&track[block * HFE_BLOCK_SIZE + side * HFE_CHUNK_SIZE],
				       &cells[block * HFE_CHUNK_SIZE], HFE_CHUNK_SIZE);
			}
		}
		ec = di_file_write(fd, track, (size_t)blocks * HFE_BLOCK_SIZE);
	}

	free(lut);
	free(track);
	free(raw);
	free(special);
	free(cells);

	return ec;
}
