/********************************************************************
 * delete.c - Delete file entry for OS-9 filesystems
 *
 * $Id$
 ********************************************************************/
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

#include "cocotypes.h"
#include "os9path.h"
#include "cococonv.h"
#include "util.h"


static error_code DecrementLinkCount(os9_path_id path, int fd_lsn, u_char *links);
static int _os9_freefile(os9_path_id path, int fd_lsn);


error_code _os9_delete_directory(char *pathlist)
{
	error_code ec;
	os9_path_id fold_path;
	fd_stats fdbuf;

	/* open a path to the device */
	ec = _os9_open(&fold_path, pathlist, FAM_READ | FAM_DIR);

	if (ec != 0)
	{
		return ec;
	}

	while (_os9_gs_eof(fold_path) == 0)
	{
		u_int i = 0;
		os9_dir_entry dentry;
		u_char name[D_NAMELEN + 1];
		char *dirpath;
		os9_path_id path2;

		ec = _os9_readdir(fold_path, &dentry);

		if (ec != 0)
		{
			_os9_close(fold_path);
			return ec;
		}

		_os9_ncpy_name(dentry, name, sizeof(name));

		/* Skip over dot directories and empty entries. */
		if (name[0] == '\0')
			continue;
		if (strcmp((char *) name, ".") == 0)
			continue;
		if (strcmp((char *) name, "..") == 0)
			continue;

		dirpath =
			malloc(strlen((char *) pathlist) +
			       strlen((char *) name) + 2);
		if (dirpath == NULL)
		{
			_os9_close(fold_path);
			return 1;
		}

		_os9_close(fold_path);

		strcpy(dirpath, pathlist);
		strcat(dirpath, "/");
		strcat(dirpath, (char *) name);

		/* Determine if file is really another directory */
		ec = _os9_open(&path2, dirpath, FAM_DIR | FAM_READ);
		if (ec == 0)
		{
			/* Yup it is a directory; this deletes it and its contents. */
			_os9_close(path2);
			ec = _os9_delete_directory(dirpath);
		}
		else
		{
			/* Delete file */
			ec = _os9_delete(dirpath);
		}
		free(dirpath);

		if (ec != 0)
		{
			return ec;
		}

		/* Open orginal directory.  On failure _os9_open has freed
		 * fold_path, so it must not be used again. */
		ec = _os9_open(&fold_path, pathlist, FAM_WRITE | FAM_DIR);
		if (ec != 0)
		{
			return ec;
		}
		_os9_seek(fold_path, i * sizeof(fd_stats), SEEK_SET);

		/* Incement directory entry count */
		i++;
	}

	_os9_close(fold_path);

	/* All directory entries have been deleted.
	   Turn off directory attribute, and delete directory file */

	/* Reopen in write mode */
	ec = _os9_open(&fold_path, pathlist, FAM_WRITE | FAM_DIR);

	if (ec != 0)
	{
		return ec;
	}

	ec = _os9_gs_fd(fold_path, sizeof(fd_stats), &fdbuf);
	if (ec != 0)
	{
		_os9_close(fold_path);
		return ec;
	}
	fdbuf.fd_att &= ~FAP_DIR;
	ec = _os9_ss_fd(fold_path, sizeof(fd_stats), &fdbuf);
	if (ec != 0)
	{
		_os9_close(fold_path);
		return ec;
	}

	ec = _os9_close(fold_path);
	if (ec != 0)
	{
		return ec;
	}

	ec = _os9_delete(pathlist);

	return ec;
}


error_code _os9_delete(char *pathlist)
{
	error_code ec = 0;
	os9_path_id parent_path;
	char *filename = NULL;
	int deleted = 0;


	/* 1. Determine is path is a folder. */

	ec = _os9_open(&parent_path, pathlist, FAM_DIR | FAM_READ);

	if (ec == 0)
	{
		/* Cannot use this to delete directories */
		/* You must remove the contents of the directory and change
		 * the directory file into a regular file
		 */

		_os9_close(parent_path);

		return EOS_IC;
	}


	/* 2. Open parent directory. */

	ec = _os9_open_parent_directory(&parent_path, pathlist,
					FAM_DIR | FAM_WRITE, &filename);

	if (ec != 0)
	{
		if (filename != NULL)
			free(filename);
		return (ec);
	}


	/* 3. Return on illegal filename. */

	if (!strcasecmp(filename, "."))
	{
		free(filename);
		_os9_close(parent_path);

		return EOS_IA;
	}

	if (!strcasecmp(filename, ".."))
	{
		free(filename);
		_os9_close(parent_path);

		return EOS_IA;
	}


	/* 4. Start reading directory file and search for match. */

	while (_os9_gs_eof(parent_path) == 0)
	{
		os9_dir_entry dentry;
		char fname[32];


		ec = _os9_readdir(parent_path, &dentry);

		if (ec != 0)
		{
			break;
		}

		strncpy(fname, (char *) dentry.name, 29);

		OS9StringToCString((u_char *) fname);

		if (!strcasecmp(fname, filename))
		{
			u_char links;

			/* Clusters are released in the bitmap. */

			if (parent_path->bitmap_ec != 0)
			{
				ec = parent_path->bitmap_ec;
				break;
			}

			/* Decrement link count in file descriptor */

			ec = DecrementLinkCount(parent_path, int3(dentry.lsn), &links);

			if (ec != 0)
			{
				break;
			}

			if (links < 1)
			{
				/* Only deallocate file if link count is zero */

				/* Deallocate any bits used by the file */

				ec = _os9_freefile(parent_path, int3(dentry.lsn));

				if (ec != 0)
				{
					break;
				}

				/* Deallocate the bit used for the file descriptor */

				_os9_delbit(parent_path->bitmap,
					    int3(dentry.lsn) /
					    parent_path->spc, 1);

				_diskimage_delete_file_at(parent_path->disk, int3(dentry.lsn));
			}


			/* Back up file pointer in preparation of updating directory entry */

			_os9_seek(parent_path, -(int) sizeof(dentry),
				  SEEK_CUR);


			/* Putting a NULL in the first charcter position identifies the file
			   as deleted */

			dentry.name[0] = '\0';


			/* Write the directory entry back to the image */

			ec = _os9_writedir(parent_path, &dentry);


			/* Flag that the file has been deleted. */

			deleted = 1;

			break;
		}
	}

	free(filename);

	{
		error_code close_ec = _os9_close(parent_path);

		if (ec == 0)
		{
			ec = close_ec;
		}
	}

	if (ec == 0 && deleted == 0)
	{
		ec = EOS_PNNF;
	}


	return ec;
}



static error_code DecrementLinkCount(os9_path_id path, int fd_lsn, u_char *links)
{
	fd_stats fdbuf;
	error_code ec = _os9_lsn_get(path, fd_lsn, 0, &fdbuf, sizeof(fd_stats));

	if (ec != 0)
	{
		return ec;
	}

	*links = fdbuf.fd_lnk = fdbuf.fd_lnk - 1;

	return _os9_lsn_put(path, fd_lsn, 0, &fdbuf, sizeof(fd_stats));
}



static int _os9_freefile(os9_path_id path, int fd_lsn)
{
	fd_stats fdbuf;
	Fd_seg seg;
	int i;
	int ec = 0;


	/* Read through the parent path; the target may not be readable. */
	ec = _os9_lsn_get(path, fd_lsn, 0, &fdbuf, sizeof(fd_stats));

	if (ec != 0)
	{
		return ec;
	}

	seg = fdbuf.fd_seg;

	for (i = 0; i < NUM_SEGS; i++)
	{
		if (int3(seg[i].lsn) == 0)
		{
			break;
		}

		/* RBF starts a file's first segment in the file descriptor's
		   cluster, so a segment can start and end anywhere in a cluster. */
		ec = _os9_delbit(path->bitmap, int3(seg[i].lsn) / path->spc,
				 (int3(seg[i].lsn) + int2(seg[i].num) - 1) / path->spc -
				 int3(seg[i].lsn) / path->spc + 1);

		if (ec != 0)
		{
			return ec;
		}
	}


	return ec;
}
