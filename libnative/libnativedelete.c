/********************************************************************
 * delete.c - Delete file entry for Native filesystems
 *
 * $Id$
 ********************************************************************/
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#ifdef WIN32
#include <io.h>
#include <fcntl.h>
#endif

#include "cocotypes.h"
#include "cococonv.h"
#include "nativepath.h"


error_code _native_delete(char *pathlist)
{
	error_code ec = 0;


	ec = unlink(pathlist);

	if (ec != 0)
	{
		ec = errno;
	}


	return ec;
}



error_code _native_delete_directory(char *pathlist)
{
	error_code ec = 0;


	ec = rmdir(pathlist);

	if (ec != 0)
	{
		ec = errno;
	}


	return ec;
}



error_code _native_truncate(char *pathlist, off_t length)
{
	error_code ec = 0;


#if defined(WIN32)
	/* Windows has no truncate, so change the size of an open file. */
	int fd = _open(pathlist, _O_RDWR | _O_BINARY);

	if (fd < 0)
	{
		return errno;
	}

	ec = _chsize_s(fd, (long long) length);
	_close(fd);
#else
	ec = truncate(pathlist, length);

	if (ec != 0)
	{
		ec = errno;
	}
#endif


	return ec;
}
