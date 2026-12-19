/********************************************************************
 * kill.c - Kill Disk BASIC file
 *
 * $Id$
 ********************************************************************/

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

#include "cocotypes.h"
#include "decbpath.h"
#include "cococonv.h"


/*
 * _decb_erase_entry()
 *
 * Erase the directory entry at index, which holds entry, and free its granules
 * in the path's FAT.  Closing the path writes the FAT to the disk.  Other paths
 * to the file are told it has been deleted, and this one is left as a path to it.
 */
error_code _decb_erase_entry(decb_path_id path, int index, const decb_dir_entry * entry)
{
	error_code ec;
	decb_dir_entry erased = *entry;
	int curr_granule = entry->first_granule;


	/* 1. Erase the entry by writing a nul as the first byte and write out sector. */

	erased.filename[0] = '\0';

	_decb_seekdir(path, index, SEEK_SET);

	ec = _decb_writedir(path, &erased);

	if (ec != 0)
	{
		return ec;
	}


	/* 2. Tell the other paths to the file.  A path creating a file hasn't said
	 * which one it has yet. */

	path->this_directory_entry_index = index;
	_decb_set_file(path);
	_diskimage_delete_file(path->disk);


	/* 3. Clear the granules in the FAT used by this entry. */

	while (path->FAT[curr_granule] < 0xC0)
	{
		int next_granule = path->FAT[curr_granule];

		path->FAT[curr_granule] = 0xFF;

		curr_granule = next_granule;
	}

	path->FAT[curr_granule] = 0xFF;


	return 0;
}


error_code _decb_kill(char *pathlist)
{
	error_code ec = 0;
	error_code close_ec;
	decb_path_id path;


	/* 1. Open a path. */

	ec = _decb_open(&path, pathlist, FAM_READ | FAM_WRITE);

	if (ec != 0)
	{
		return ec;
	}


	/* 2. A raw path names no file, and its entry is not one to erase. */

	if (path->israw == 1)
	{
		_decb_close(path);

		return EOS_BPNAM;
	}


	/* 3. The file's granules are found in the FAT. */

	if (path->fat_ec != 0)
	{
		ec = path->fat_ec;

		_decb_close(path);

		return ec;
	}


	/* 4. Erase the entry and free its granules. */

	ec = _decb_erase_entry(path, path->this_directory_entry_index, &path->dir_entry);


	/* 5. Close the path. */

	close_ec = _decb_close(path);

	return ec != 0 ? ec : close_ec;
}
