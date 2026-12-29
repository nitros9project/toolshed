/********************************************************************
 * gs.c - CoCo GetStatus routines
 *
 * $Id$
 ********************************************************************/
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "cocotypes.h"
#include "cococonv.h"
#include "cocopath.h"



/*
 * _coco_gs_pathtype()
 *
 * Determines if the passed <image,path> pathlist is native, OS-9 or Disk BASIC.
*/
error_code _coco_gs_pathtype(coco_path_id path, _path_type * disk_type)
{
	error_code ec = 0;

	*disk_type = path->type;


	return ec;
}



/* Dragon DOS has no permissions, but protecting a file makes it read only.
   A raw path is the root directory. */
static error_code dragondos_attributes(dragondos_path_id path, int *attributes)
{
	dragondos_file_stat stat;
	error_code ec;

	*attributes = FAP_READ | FAP_WRITE | FAP_PREAD;
	if (path->israw)
	{
		*attributes |= FAP_DIR;
		return 0;
	}

	ec = _dragondos_gs_fd(path, &stat);
	if (ec == 0 && stat.protected_file)
	{
		*attributes &= ~FAP_WRITE;
	}
	return ec;
}



/* FLEX's write and delete protection both make a file read only.  A raw
   path is the root directory. */
static error_code flex_attributes(flex_path_id path, int *attributes)
{
	flex_file_stat stat;
	error_code ec;

	*attributes = FAP_READ | FAP_WRITE | FAP_PREAD;
	if (path->israw)
	{
		*attributes |= FAP_DIR;
		return 0;
	}

	ec = _flex_gs_fd(path, &stat);
	if (ec == 0 && (stat.attributes & (FLEX_ATTR_WRITE | FLEX_ATTR_DELETE)))
	{
		*attributes &= ~FAP_WRITE;
	}
	return ec;
}


/* A FLEX date has only two digits of the year. */
static time_t flex_time(flex_path_id path)
{
	flex_file_stat stat;
	struct tm when;

	if (path->israw || _flex_gs_fd(path, &stat) != 0 || stat.month < 1 || stat.month > 12 || stat.day < 1)
	{
		return GetSafeTimestamp();
	}

	memset(&when, 0, sizeof(when));
	when.tm_year = stat.year < 70 ? (int)stat.year + 100 : (int)stat.year;
	when.tm_mon = (int)stat.month - 1;
	when.tm_mday = (int)stat.day;
	when.tm_hour = 12;
	when.tm_isdst = -1;
	return mktime(&when);
}


error_code _coco_gs_attr(coco_path_id path, int *perms)
{
	error_code ec = 0;


	/* 1. Call appropriate function. */

	switch (path->type)
	{
	case NATIVE:
		ec = _native_gs_attr(path->path.native, perms);
		break;

	case OS9:
		ec = _os9_gs_attr(path->path.os9, perms);
		break;

	case DECB:
		ec = EOS_BPNAM;
		break;

	case DRAGONDOS:
		ec = dragondos_attributes(path->path.dragondos, perms);
		break;

	case FLEX:
		ec = flex_attributes(path->path.flex, perms);
		break;

	case CECB:
		fprintf(stderr,
			"_coco_gs_attr not implemented in libcecb yet.\n");
		ec = -1;
		break;
	}


	return ec;
}



error_code _coco_gs_eof(coco_path_id path)
{
	error_code ec = 0;


	/* 1. Call appropriate function. */

	switch (path->type)
	{
	case NATIVE:
		ec = _native_gs_eof(path->path.native);
		break;

	case OS9:
		ec = _os9_gs_eof(path->path.os9);
		break;

	case DECB:
		ec = _decb_gs_eof(path->path.decb);
		break;

	case DRAGONDOS:
		ec = _dragondos_gs_eof(path->path.dragondos);
		break;

	case FLEX:
		ec = _flex_gs_eof(path->path.flex);
		break;

	case CECB:
		ec = _cecb_gs_eof(path->path.cecb);
		break;
	}


	return ec;
}



error_code _coco_gs_fd(coco_path_id path, coco_file_stat * statbuf)
{
	error_code ec = 0;
	struct stat native_stat;
	fd_stats os9_stat;
	decb_file_stat decb_stat;
	cecb_file_stat cecb_stat;
	struct tm timepak;
	time_t tp;

	memset(statbuf, 0, sizeof(coco_file_stat));

	/* 1. Call appropriate function. */

	switch (path->type)
	{
	case NATIVE:
		ec = _native_gs_fd(path->path.native, &native_stat);
		statbuf->attributes = 0;
		if (native_stat.st_mode & S_IRUSR)
		{
			statbuf->attributes |= FAP_READ;
		}
		if (native_stat.st_mode & S_IWUSR)
		{
			statbuf->attributes |= FAP_WRITE;
		}
		if (native_stat.st_mode & S_IXUSR)
		{
			statbuf->attributes |= FAP_EXEC;
		}
#if !defined(WIN32)
		if (native_stat.st_mode & S_IROTH)
		{
			statbuf->attributes |= FAP_PREAD;
		}
		if (native_stat.st_mode & S_IWOTH)
		{
			statbuf->attributes |= FAP_PWRITE;
		}
		if (native_stat.st_mode & S_IXOTH)
		{
			statbuf->attributes |= FAP_PEXEC;
		}
#endif
		if (native_stat.st_mode & S_IFDIR)
		{
			statbuf->attributes |= FAP_DIR;
		}
		statbuf->user_id = native_stat.st_uid;
		statbuf->group_id = native_stat.st_gid;
#if !defined(WIN32)
#if defined __APPLE__
		statbuf->create_time = native_stat.st_ctimespec.tv_sec;
		statbuf->last_modified_time = native_stat.st_mtimespec.tv_sec;
#else
		statbuf->create_time = native_stat.st_ctim.tv_sec;
		statbuf->last_modified_time = native_stat.st_mtim.tv_sec;
#endif
#else
		statbuf->create_time = native_stat.st_ctime;
		statbuf->last_modified_time = native_stat.st_mtime;
#endif
		break;

	case OS9:
		ec = _os9_gs_fd(path->path.os9, sizeof(os9_stat), &os9_stat);
		statbuf->attributes = os9_stat.fd_att;
		statbuf->user_id = os9_stat.fd_own[1];
		statbuf->group_id = os9_stat.fd_own[0];

		/* Process Creation Time */
		memset(&timepak, 0, sizeof(timepak));
		/* Handle 2-digit OS-9 years: OS-9 year 0-99 maps to 1900-1999, >= 100 is 2000+ */
		timepak.tm_year = os9_stat.fd_creat[0];
		timepak.tm_mon = os9_stat.fd_creat[1] - 1;
		timepak.tm_mday = os9_stat.fd_creat[2];
		timepak.tm_isdst = -1; /* let mktime determine DST */
		
		tp = mktime(&timepak);
		statbuf->create_time = (tp == (time_t)-1) ? 0 : tp;

		/* Process Modification Time */
		memset(&timepak, 0, sizeof(timepak));
		timepak.tm_year = os9_stat.fd_dat[0];
		timepak.tm_mon = os9_stat.fd_dat[1] - 1;
		timepak.tm_mday = os9_stat.fd_dat[2];
		timepak.tm_hour = os9_stat.fd_dat[3];
		timepak.tm_min = os9_stat.fd_dat[4];
		timepak.tm_isdst = -1; /* let mktime determine DST */

		tp = mktime(&timepak);
		statbuf->last_modified_time = (tp == (time_t)-1) ? 0 : tp;
		break;

	case DECB:
		ec = _decb_gs_fd(path->path.decb, &decb_stat);
		statbuf->file_type = decb_stat.file_type;
		statbuf->data_type = decb_stat.data_type;

		/* Since Disk BASIC files have no permissions per se, we make our own. */
		statbuf->attributes = FAP_READ | FAP_WRITE | FAP_PREAD;
		if (path->path.decb->filename[0] == '\0')
		{
			statbuf->attributes |= FAP_DIR;
		}
		/* Use SOURCE_DATE_EPOCH if set, or system clock as fallback */
		tp = GetSafeTimestamp();
		statbuf->create_time = tp;
		statbuf->last_modified_time = tp;
		/* Nor does it have user/group IDs. */
		statbuf->user_id = 0;
		statbuf->group_id = 0;
		break;

	case DRAGONDOS:
		ec = dragondos_attributes(path->path.dragondos, &statbuf->attributes);
		/* Use SOURCE_DATE_EPOCH if set, or system clock as fallback */
		tp = GetSafeTimestamp();
		statbuf->create_time = tp;
		statbuf->last_modified_time = tp;
		break;

	case FLEX:
		ec = flex_attributes(path->path.flex, &statbuf->attributes);
		tp = flex_time(path->path.flex);
		statbuf->create_time = tp;
		statbuf->last_modified_time = tp;
		break;

	case CECB:
		ec = _cecb_gs_fd(path->path.cecb, &cecb_stat);
		statbuf->file_type = cecb_stat.file_type;
		statbuf->data_type = cecb_stat.data_type;
		statbuf->gap_flag = cecb_stat.gap_flag;
		statbuf->ml_load_address = cecb_stat.ml_load_address;
		statbuf->ml_exec_address = cecb_stat.ml_exec_address;

		/* Since Cassette BASIC files have no permissions per se, we make our own. */
		statbuf->attributes = FAP_READ | FAP_WRITE | FAP_PREAD;
		/* Use SOURCE_DATE_EPOCH if set, or system clock as fallback */
		tp = GetSafeTimestamp();
		statbuf->create_time = tp;
		statbuf->last_modified_time = tp;
		/* Nor does it have user/group IDs. */
		statbuf->user_id = 0;
		statbuf->group_id = 0;
		break;
	}

	return ec;
}


error_code _coco_gs_fd_pathlist(char *pathlist, coco_file_stat * statbuf)
{
	error_code ec = 0;
	coco_path_id path;

	/* Open a path to the pathlist */

	ec = _coco_open(&path, pathlist, FAM_READ | FAM_ATTRIBUTES);

	if (ec != 0)
	{
		/* It may be a directory.  If not, the first error says what is wrong:
		   some filesystems refuse any name opened as a directory. */

		if (_coco_open(&path, pathlist, FAM_READ | FAM_DIR) != 0)
		{
			return ec;
		}
	}


	ec = _coco_gs_fd(path, statbuf);

	_coco_close(path);


	return ec;
}



error_code _coco_gs_size(coco_path_id path, u_int * size)
{
	error_code ec = 0;


	/* 1. Call appropriate function. */

	switch (path->type)
	{
	case NATIVE:
		ec = _native_gs_size(path->path.native, size);
		break;

	case OS9:
		ec = _os9_gs_size(path->path.os9, size);
		break;

	case DECB:
		ec = _decb_gs_size(path->path.decb, size);
		break;

	case DRAGONDOS:
		ec = _dragondos_gs_size(path->path.dragondos, size);
		break;

	case FLEX:
		ec = _flex_gs_size(path->path.flex, size);
		break;

	case CECB:
		size = 0;
		fprintf(stderr,
			"_coco_gs_size not implemented in libcecb yet.\n");
		ec = -1;
		break;
	}


	return ec;
}




error_code _coco_gs_size_pathlist(char *pathlist, u_int * size)
{
	error_code ec = 0;
	coco_path_id path;

	/* Open a path to the pathlist */

	ec = _coco_open(&path, pathlist, FAM_READ | FAM_ATTRIBUTES);

	if (ec != 0)
	{
		/* It may be a directory.  If not, the first error says what is wrong:
		   some filesystems refuse any name opened as a directory. */

		if (_coco_open(&path, pathlist, FAM_READ | FAM_DIR) != 0)
		{
			return ec;
		}
	}


	ec = _coco_gs_size(path, size);

	_coco_close(path);


	return ec;
}



error_code _coco_gs_pos(coco_path_id path, u_int * pos)
{
	error_code ec = 0;


	/* 1. Call appropriate function. */

	switch (path->type)
	{
	case NATIVE:
		ec = _native_gs_pos(path->path.native, pos);
		break;

	case OS9:
		ec = _os9_gs_pos(path->path.os9, pos);
		break;

	case DECB:
		ec = _decb_gs_pos(path->path.decb, pos);
		break;

	case DRAGONDOS:
		ec = _dragondos_gs_pos(path->path.dragondos, pos);
		break;

	case FLEX:
		ec = _flex_gs_pos(path->path.flex, pos);
		break;

	case CECB:
		ec = _cecb_gs_pos(path->path.cecb, pos);
		break;
	}


	return ec;
}
