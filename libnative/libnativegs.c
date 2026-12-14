/********************************************************************
 * gs.c - native GetStatus routines
 *
 * $Id$
 ********************************************************************/

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "cocotypes.h"
#include "nativepath.h"
#include "cococonv.h"



error_code _native_gs_attr(native_path_id path, int *perms)
{
	error_code ec = 0;
	struct stat statbuf;


	ec = _native_gs_fd(path, &statbuf);

	if (ec == 0)
	{
		*perms = statbuf.st_mode;
	}


	return ec;
}



error_code _native_gs_eof(native_path_id path)
{
	error_code ec = 0;
	unsigned char c;


	if (path->mode & FAM_DIR)
	{
		long offset;

		/* get offset */
		offset = telldir(path->dirhandle);

		/* read the next entry, if any... */
		if (readdir(path->dirhandle) == NULL)
		{
			ec = EOS_EOF;
		}
		else
		{
			/* restore the offset we had before we read the test entry */
			seekdir(path->dirhandle, offset);
		}

		return ec;
	}

	fread(&c, 1, 1, path->fd);

	if (feof(path->fd) != 0)
	{
		ec = EOS_EOF;
		return ec;
	}

	ungetc(c, path->fd);


	return ec;
}



error_code _native_gs_fd(native_path_id path, struct stat *statbuf)
{
	error_code ec = 0;
	int status;


	/* A path opened as a directory has no file to ask, so ask by name. */
	if (path->fd == NULL)
	{
		status = stat(path->pathlist, statbuf);
	}
	else
	{
		status = fstat(fileno(path->fd), statbuf);
	}

	if (status < 0)
	{
		ec = EOS_FNA;
	}


	return ec;
}



error_code _native_gs_fd_pathlist(char *pathlist, struct stat *statbuf)
{
	error_code ec = 0;
	native_path_id path;

	/* Open a path to the pathlist */

	ec = _native_open(&path, pathlist, FAM_READ);

	if (ec != 0)
	{
		ec = _native_open(&path, pathlist, FAM_READ | FAM_DIR);

		if (ec != 0)
		{
			return ec;
		}
	}


	ec = _native_gs_fd(path, statbuf);

	_native_close(path);


	return ec;
}



error_code _native_gs_size(native_path_id path, u_int * size)
{
	error_code ec;
	struct stat statbuf;


	ec = _native_gs_fd(path, &statbuf);

	if (ec == 0)
	{
		*size = statbuf.st_size;
	}


	return ec;
}



error_code _native_gs_size_pathlist(char *pathlist, u_int * size)
{
	error_code ec = 0;
	native_path_id path;

	/* Open a path to the pathlist */

	ec = _native_open(&path, pathlist, FAM_READ);

	if (ec != 0)
	{
		ec = _native_open(&path, pathlist, FAM_READ | FAM_DIR);

		if (ec != 0)
		{
			return ec;
		}
	}


	ec = _native_gs_size(path, size);

	_native_close(path);


	return ec;
}



error_code _native_gs_pos(native_path_id path, u_int * pos)
{
	long where;


	/* A directory has no position. */
	if (path->fd == NULL)
	{
		return EOS_BMODE;
	}

	where = ftell(path->fd);

	if (where < 0)
	{
		return EOS_SE;
	}

	*pos = (u_int) where;


	return 0;
}
