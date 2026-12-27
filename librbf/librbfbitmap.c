/********************************************************************
 * bitmap.c - OS-9 Bitmap routines
 *
 * $Id$
 ********************************************************************/

#include <stdlib.h>
#include <string.h>

#include "cocotypes.h"
#include "cocopath.h"
#include "os9path.h"


/* The bytes of the bitmap in its sector that starts at this offset. */

static int bytes_in_sector(os9_path_id path, int offset)
{
	int size = path->bitmap_bytes - offset;

	return size > (int) path->bps ? (int) path->bps : size;
}


static error_code refresh_sector(os9_path_id path, int offset)
{
	u_char *disk;
	u_char *bitmap = path->bitmap + offset;
	u_char *saved = path->saved_bitmap + offset;
	int size = bytes_in_sector(path, offset);
	error_code ec;
	int i;

	disk = malloc(size);
	if (disk == NULL)
	{
		return EOS_MF;
	}

	ec = _os9_lsn_get(path, 1, offset, disk, size);
	for (i = 0; ec == 0 && i < size; i++)
	{
		u_char changed = bitmap[i] ^ saved[i];

		bitmap[i] = (disk[i] & ~changed) | (bitmap[i] & changed);
		saved[i] = disk[i];
	}
	free(disk);

	if (ec == 0)
	{
		path->bitmap_fresh[offset / path->bps] = 1;
	}

	return ec;
}


/* The sectors of the bitmap may have been changed since they were last read.
 * _os9_refresh_cluster reads each again when it is first needed, which saves
 * reading all of a large disk's bitmap to find one cluster.
 */

void _os9_stale_bitmap(os9_path_id path)
{
	memset(path->bitmap_fresh, 0, path->bitmap_bytes / path->bps + 1);
}


/* Refresh the sector of the bitmap with this cluster's bit. */

error_code _os9_refresh_cluster(os9_path_id path, u_int cluster)
{
	u_int sector = cluster / 8 / path->bps;

	if (path->bitmap_ec != 0 || path->bitmap_fresh[sector])
	{
		return 0;
	}

	return refresh_sector(path, sector * path->bps);
}


/* Take in what other paths to the image have changed in the bitmap since it
 * was read, keeping the bits this path has changed and not yet written.
 */

error_code _os9_refresh_bitmap(os9_path_id path)
{
	int offset;
	error_code ec = path->bitmap_ec;

	for (offset = 0; ec == 0 && offset < path->bitmap_bytes; offset += path->bps)
	{
		ec = refresh_sector(path, offset);
	}

	return ec;
}



/* Write the sectors of the bitmap this path has changed, so that other paths
 * to the image see what it has taken and freed.
 */

error_code _os9_flush_bitmap(os9_path_id path)
{
	error_code ec;
	int offset;

	if ((path->mode & FAM_WRITE) == 0 || path->bitmap_ec != 0 ||
	    memcmp(path->bitmap, path->saved_bitmap, path->bitmap_bytes) == 0)
	{
		return 0;
	}

	ec = 0;
	for (offset = 0; ec == 0 && offset < path->bitmap_bytes; offset += path->bps)
	{
		int size = bytes_in_sector(path, offset);

		if (memcmp(path->bitmap + offset, path->saved_bitmap + offset, size) != 0)
		{
			ec = refresh_sector(path, offset);
			if (ec == 0)
			{
				ec = _os9_lsn_put(path, 1, offset, path->bitmap + offset, size);
			}
			if (ec == 0)
			{
				memcpy(path->saved_bitmap + offset, path->bitmap + offset, size);
			}
		}
	}

	return ec;
}



/* Allocate a bit from the bitmap for numbits, starting at firstbit
 *
 * Note: range checking isn't done here; it is assumed that the caller
 * has checked the bounds before calling.
 */

int _os9_allbit(u_char * bitmap, int firstbit, int numbits)
{
	error_code ec = 0;
	int i, startbyte, startbit;


	startbyte = firstbit / 8;	/* compute start byte */
	startbit = firstbit % 8;	/* and start bit */

	for (i = 0; i < numbits; i++)
	{
		if (startbit > 7)
		{
			startbit = 0;	/* reset bit counter */
			startbyte++;	/* and increase byte counter */
		}

		bitmap[startbyte] |= (1 << (7 - startbit++));
	}

	return (ec);
}



/* Deallocate a bit from the bitmap for numbits, starting at firstbit
 *
 * Note: range checking isn't done here; it is assumed that the caller
 * has checked the bounds before calling.
 */

int _os9_delbit(u_char * bitmap, int firstbit, int numbits)
{
	error_code ec = 0;
	int i, startbyte, startbit;


	startbyte = firstbit / 8;	/* compute start byte */
	startbit = firstbit % 8;	/* and start bit */

	for (i = 0; i < numbits; i++)
	{
		if (startbit > 7)
		{
			startbit = 0;	/* reset bit counter */
			startbyte++;	/* and increase byte counter */
		}

		bitmap[startbyte] &= ~(1 << (7 - startbit++));
	}


	return ec;
}



/* Return state of bit representing LSN
 *
 * Note: range checking isn't done here; it is assumed that the caller
 * has checked the bounds before calling.
 */

int _os9_ckbit(u_char * bitmap, int bitnumber)
{
	int startbyte, startbit;


	startbyte = bitnumber / 8;
	startbit = bitnumber % 8;


	return bitmap[startbyte] & (1 << (7 - startbit));
}



/* Number of clusters the allocation map describes: whole clusters on the
 * disk, and no more than dd_map bytes of bits.  Bits past these are not
 * part of the map, whatever the rest of its sector holds.
 */

u_int _os9_total_clusters(os9_path_id path)
{
	u_int clusters = int3(path->lsn0->dd_tot) / path->spc;
	u_int map_bits = (u_int) int2(path->lsn0->dd_map) * 8;

	return clusters < map_bits ? clusters : map_bits;
}



/* Return free bit */

int _os9_getfreebit(u_char * bitmap, int total_clusters)
{
	int i;


	for (i = 2; i < total_clusters; i++)
	{
		if (!_os9_ckbit(bitmap, i))
		{
			/* bit is clear, cluster is free */

			_os9_allbit(bitmap, i, 1);	/* allocate cluster */

			return i;	/* return offset */
		}
	}

	return -1;
}



/* Get segment of SAS sectors
 *
 * Note: if SAS is less than a multiple of cluster size, the multiple will
 * be returned.
 *
 * cluster = cluster starting number
 * size    = number of clusters allocated
 *
 * EOS_DF says there is no segment that long.
 */

error_code _os9_getSASSegment(os9_path_id path, int *cluster, int *size)
{
	int is_osk = (memcmp(path->lsn0->dd_sync, "Cruz", 4) == 0);

	unsigned int pd_sas = is_osk ? int2(path->lsn0->dd_opt.m68k.pd_sas)
				     : int1(path->lsn0->dd_opt.m6809.pd_sas);

	unsigned int pd_tot = int3(path->lsn0->dd_tot);
	u_int clusters = _os9_total_clusters(path);
	u_int i, count;
	u_int prev_free;
	error_code ec;

	/* Sanity check pd_sas */
	if (pd_sas < 1 || pd_sas > (pd_tot / 2))
	{
		pd_sas = 1;

		if (is_osk)
			_int2(pd_sas, path->lsn0->dd_opt.m68k.pd_sas);
		else
			_int1(pd_sas, path->lsn0->dd_opt.m6809.pd_sas);
	}

	/* Adjust pd_sas so that it is at least a multiple of the
	 * cluster size
	 */

	pd_sas = NextHighestMultiple(pd_sas, path->spc);


	/* Now go and find pd_sas number of contiguous clusters */

	prev_free = 0;		/* to reassure compiler */
	i = count = 0;

	while (count < (pd_sas / path->spc))
	{
		if (i == clusters)
		{
			return EOS_DF;	/* none found */
		}

		ec = _os9_refresh_cluster(path, i);
		if (ec != 0)
		{
			return ec;
		}

		/* Check if same allocation map sector (6x09 RBF limitation) */

		if (count != 0 && i / 2048 != prev_free / 2048)
		{
			/* Restart counting from here if free */
			count = 0;
		}

		if (!_os9_ckbit(path->bitmap, i))
		{
			/* Bit is clear */

			count += 1;
			prev_free = i;
		}
		else
		{
			count = 0;
		}
		i++;
	}

	*cluster = (i - count) * path->spc;
	*size = count * path->spc;

	_os9_allbit(path->bitmap, i - count, count);


	return 0;
}



/* Round up value to the next highest multiple of multiple */

unsigned int NextHighestMultiple(unsigned int value, unsigned int multiple)
{
	return (value / multiple + (value % multiple != 0)) * multiple;
}
