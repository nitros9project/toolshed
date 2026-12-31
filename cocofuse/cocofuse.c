/********************************************************************
 * cocofuse.c - FUSE compatible file system interface for RBF/Disk Basic
 *
 * $Id$
 ********************************************************************/
#include <stdio.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <cocopath.h>

#define _FILE_OFFSET_BITS 64
#define FUSE_USE_VERSION  26

#include <toolshed.h>

#ifdef __linux__
#include <unistd.h>
#include <sys/types.h>
#endif

#ifdef DEBUG
#include <syslog.h>
#define LOG_LEVEL LOG_ALERT
#endif

#ifdef __APPLE__
#include <unistd.h>
#include <fuse_t/fuse.h>
#else
#include <fuse.h>
#endif

static int coco_access(const char *path, int mode);
static int coco_statfs(const char *path, struct statvfs *stbuf);
static int coco_getattr(const char *path, struct stat *stbuf);
static int coco_chmod(const char *path, mode_t mode);
static int coco_truncate(const char *path, off_t size);
static int coco_open(const char *path, struct fuse_file_info *fi);

/* DSK image filename pointer */
static char *dsk = NULL;

/*
 * A file's path into the image stays open from open or create until release,
 * so its permissions are checked once, and an OS-9 file keeps the clusters
 * allocated ahead of it, without which small writes to several files leave
 * each in too many segments.  Every other request opens the path it needs and
 * closes it before it returns.  main() has FUSE run one request at a time.
 */
typedef struct open_file
{
	coco_path_id path;	/* NULL while a FLEX file is empty */
	int mode;
} open_file;

/* An error as FUSE wants it: a negative errno.  Read and write would report a
   positive number as a count of bytes. */
static int fuse_error(error_code ec)
{
	int unix_error = CoCoToUnixError(ec);

	return unix_error < 0 ? -EIO : -unix_error;
}


/*
 * dsk_path - makes the pathlist of a file in the image
 *
 * FUSE's paths start with a slash.  It is left out, as Dragon DOS and FLEX
 * would take it as part of a filename.
 */
char *dsk_path(const char *path)
{
	char *buff;

	if (path[0] == '/')
	{
		path++;
	}
	buff = malloc(strlen(dsk) + strlen(path) + 2);
	strcpy(buff, dsk);
	strcat(buff, ",");
	strcat(buff, path);
	return buff;
}

/*
 * Empty FLEX files
 *
 * A FLEX disk can't hold an empty file: one left with no sectors is deleted
 * when it is closed.  A file that is created, or cut to nothing, is kept in
 * this list instead until something is written to it.  One that is still empty
 * when the disk is unmounted is lost, as FLEX would lose it.
 */
typedef struct empty_file
{
	struct empty_file *next;
	time_t time;
	char *path;
} empty_file;

static empty_file *empty_files = NULL;

/* Find the link to an empty file's entry, or NULL.  Case doesn't matter in a
   FLEX filename. */
static empty_file **find_empty(const char *path)
{
	empty_file **link;

	for (link = &empty_files; *link != NULL; link = &(*link)->next)
	{
		if (strcasecmp((*link)->path, path) == 0)
		{
			return link;
		}
	}
	return NULL;
}

static int add_empty(const char *path)
{
	empty_file *file;

	if (find_empty(path) != NULL)
	{
		return 0;
	}
	file = malloc(sizeof(*file));
	if (file == NULL)
	{
		return -ENOMEM;
	}
	file->path = strdup(path);
	if (file->path == NULL)
	{
		free(file);
		return -ENOMEM;
	}
	file->time = time(NULL);
	file->next = empty_files;
	empty_files = file;
	return 0;
}

static void remove_empty(const char *path)
{
	empty_file **link = find_empty(path);

	if (link != NULL)
	{
		empty_file *file = *link;

		*link = file->next;
		free(file->path);
		free(file);
	}
}

/* Open a file to change it, making it if it is an empty one. */
static error_code open_to_change(coco_path_id *p, const char *path, char *buff, int mode)
{
	coco_file_stat fstat = { 0 };

	if (find_empty(path) == NULL)
	{
		return _coco_open(p, buff, mode);
	}
	fstat.perms = FAP_READ | FAP_WRITE;
	return _coco_create(p, buff, mode, &fstat);
}

static open_file *get_open_file(struct fuse_file_info *fi)
{
	return (open_file *) (uintptr_t) fi->fh;
}

static int new_open_file(struct fuse_file_info *fi, int mode)
{
	open_file *file = calloc(1, sizeof(*file));

	if (file == NULL)
	{
		return -ENOMEM;
	}
	file->mode = mode;
	fi->fh = (uintptr_t) file;
	return 0;
}

static error_code close_path(open_file *file)
{
	error_code ec = 0;

	if (file->path != NULL)
	{
		ec = _coco_close(file->path);
		file->path = NULL;
	}
	return ec;
}

static void free_open_file(struct fuse_file_info *fi)
{
	open_file *file = get_open_file(fi);

	close_path(file);
	free(file);
	fi->fh = 0;
}

/* Open an open file's path, if it isn't already. */
static error_code open_path(open_file *file, const char *path)
{
	error_code ec;
	char *buff;
	u_int size;

	if (file->path != NULL)
	{
		/* Cutting a FLEX file to nothing deletes it from the disk, and
		   writing to it again makes another. */
		if (file->path->type != FLEX || _coco_gs_size(file->path, &size) != EOS_PNNF)
		{
			return 0;
		}
		close_path(file);
	}

	buff = dsk_path(path);
	ec = open_to_change(&file->path, path, buff, file->mode);
	if (ec != 0)
	{
		file->path = NULL;
	}
	free(buff);
	return ec;
}

/* Close a path that may have changed a FLEX file's size, and list the file as
   empty only if it has no sectors.  Growing it may have failed part way. */
static error_code close_changed(coco_path_id p, const char *path)
{
	int is_flex = p->type == FLEX;
	u_int size = 0;
	error_code size_ec = is_flex ? _coco_gs_size(p, &size) : 0;
	error_code ec = fuse_error(_coco_close(p));

	if (is_flex && size_ec == 0)
	{
		if (size != 0)
		{
			remove_empty(path);
		}
		else if (ec == 0)
		{
			ec = add_empty(path);
		}
	}
	return ec;
}

/*
 *
 */
static int coco_access(const char *path, int mode)
{
	error_code ec = 0;

	struct stat stbuf;

	ec = coco_getattr(path, &stbuf);

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_access(%s, %d) = %d", path, mode, ec);
#endif
	return ec;
}

/*
 * coco_statfs - returns status of the file system
 */
static int coco_statfs(const char *path, struct statvfs *stbuf)
{
	_path_type type;
	char *buff;
	char dname[32];
	u_int month, day, year, bps, total_sectors, bytes_free, free_sectors;
	u_int largest_free_block, sectors_per_cluster, largest_count,
		sector_count;

	buff = dsk_path(path);
	_coco_identify_image(buff, &type);

	/* Here we revert to RBF or Disk BASIC to get details about the disk */
	switch (type)
	{
	case OS9:
		if (TSRBFFree
		    (buff, dname, &month, &day, &year, &bps, &total_sectors,
		     &bytes_free, &free_sectors, &largest_free_block,
		     &sectors_per_cluster, &largest_count,
		     &sector_count) == 0)
		{
			stbuf->f_bsize = bps;	/* file system block size */
			stbuf->f_frsize = stbuf->f_bsize;	/* fragment size */
			stbuf->f_blocks = total_sectors;	/* size of fs in f_frsize units */
			stbuf->f_bfree = free_sectors;	/* # free blocks */
			stbuf->f_bavail = free_sectors;	/* # free blocks for unprivileged users */
			stbuf->f_files = 1000;	/* # inodes */
			stbuf->f_ffree = 1000;	/* # free inodes */
			stbuf->f_favail = 1000;	/* # free inodes for unprivileged users */
			stbuf->f_fsid = 6809;	/* file system ID */
			stbuf->f_flag = 0;	/* mount flags */
			stbuf->f_namemax = 28;	/* maximum filename length */
		}
		break;

	case DECB:
		{
			/* TODO: Put values here that make sense */
			stbuf->f_bsize = 256;	/* file system block size */
			stbuf->f_frsize = stbuf->f_bsize;	/* fragment size */
			stbuf->f_blocks = 612;	/* size of fs in f_frsize units */
			stbuf->f_bfree = 612;	/* # free blocks */
			stbuf->f_bavail = 612;	/* # free blocks for unprivileged users */
			stbuf->f_files = 1000;	/* # inodes */
			stbuf->f_ffree = 1000;	/* # free inodes */
			stbuf->f_favail = 1000;	/* # free inodes for unprivileged users */
			stbuf->f_fsid = 6809;	/* file system ID */
			stbuf->f_flag = 0;	/* mount flags */
			stbuf->f_namemax = 11;	/* maximum filename length */
		}
		break;

	case DRAGONDOS:
		{
			coco_path_id p;

			if (_coco_open(&p, buff, FAM_READ) == 0)
			{
				if (_dragondos_gs_free(p->path.dragondos, &free_sectors) == 0)
				{
					stbuf->f_bsize = 256;	/* file system block size */
					stbuf->f_frsize = stbuf->f_bsize;	/* fragment size */
					stbuf->f_blocks = p->path.dragondos->total_sectors;	/* size of fs in f_frsize units */
					stbuf->f_bfree = free_sectors;	/* # free blocks */
					stbuf->f_bavail = free_sectors;	/* # free blocks for unprivileged users */
					stbuf->f_files = DRAGONDOS_MAX_DIR_ENTRIES;	/* # inodes */
					stbuf->f_fsid = 6809;	/* file system ID */
					stbuf->f_flag = 0;	/* mount flags */
					stbuf->f_namemax = 11;	/* maximum filename length */
				}
				_coco_close(p);
			}
		}
		break;

	case FLEX:
		{
			coco_path_id p;

			if (_coco_open(&p, buff, FAM_READ) == 0)
			{
				if (_flex_gs_free(p->path.flex, &free_sectors) == 0)
				{
					stbuf->f_bsize = 256;	/* file system block size */
					stbuf->f_frsize = stbuf->f_bsize;	/* fragment size */
					stbuf->f_blocks = p->path.flex->max_track * p->path.flex->max_sector;	/* size of fs in f_frsize units */
					stbuf->f_bfree = free_sectors;	/* # free blocks */
					stbuf->f_bavail = free_sectors;	/* # free blocks for unprivileged users */
					stbuf->f_fsid = 6809;	/* file system ID */
					stbuf->f_flag = 0;	/* mount flags */
					stbuf->f_namemax = 12;	/* maximum filename length */
				}
				_coco_close(p);
			}
		}
		break;

	default:
		break;
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_statfs(%s) = %d", path, type);
#endif

	free(buff);
	return 0;
}

/*
 * coco_getattr - returns file attributes
 *
 * Notes: code in this routine coverts coco_file_stat values into
 * values appropriate for the struct stat native to FUSE.
 */
static int coco_getattr(const char *path, struct stat *stbuf)
{
	error_code ec = 0;
	coco_file_stat fdbuf;
	char *buff;

	empty_file **empty = find_empty(path);

	memset(stbuf, 0, sizeof(struct stat));

	if (empty != NULL)
	{
		stbuf->st_mode = CoCoToUnixPerms(FAP_READ | FAP_WRITE | FAP_PREAD);
		stbuf->st_nlink = 1;
#ifdef __linux__
		stbuf->st_ctime = (*empty)->time;
		stbuf->st_mtime = (*empty)->time;
#else
		stbuf->st_ctimespec.tv_sec = (*empty)->time;
		stbuf->st_mtimespec.tv_sec = (*empty)->time;
#endif
		stbuf->st_uid = getuid();
		stbuf->st_gid = getgid();
		return 0;
	}

	buff = dsk_path(path);

	ec = _coco_gs_fd_pathlist(buff, &fdbuf);
	if (ec == EOS_BPNAM)
	{
		/* No file can have a name the disk can't hold. */
		ec = EOS_PNNF;
	}
	if ((ec = fuse_error(ec)) == 0)
	{
		u_int filesize;

		stbuf->st_mode |= CoCoToUnixPerms(fdbuf.attributes);

		stbuf->st_nlink = 1;

		if (_coco_gs_size_pathlist(buff, &filesize) == 0)
		{
			stbuf->st_size = filesize;
		}

#ifdef __linux__
		stbuf->st_ctime = fdbuf.create_time;
		stbuf->st_mtime = fdbuf.last_modified_time;
#else
		stbuf->st_ctimespec.tv_sec = fdbuf.create_time;
		stbuf->st_mtimespec.tv_sec = fdbuf.last_modified_time;
#endif
		stbuf->st_uid = getuid();
		stbuf->st_gid = getgid();
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_getattr(%s) = %d", path, ec);
#endif

	free(buff);
	return ec;
}


/*
 * coco_mkdir - make a directory (OS-9 only)
 */
static int coco_mkdir(const char *path, mode_t mode)
{
	error_code ec;
	char *buff;

	buff = dsk_path(path);
	ec = fuse_error(_coco_makdir(buff));

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_makdir(%s) = %d", path, ec);
#endif

	free(buff);
	return ec;
}


/*
 * coco_unlink - removes the file specified in the path
 */
static int coco_unlink(const char *path)
{
	error_code ec;
	char *buff;

	if (find_empty(path) != NULL)
	{
		remove_empty(path);
		return 0;
	}

	buff = dsk_path(path);
	ec = fuse_error(_coco_delete(buff));

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_unlink(%s) = %d", path, ec);
#endif

	free(buff);
	return ec;
}


/*
 * coco_rmdir - removes the directory specified in the path
 */
static int coco_rmdir(const char *path)
{
	error_code ec = 0;
	char *buff;

	buff = dsk_path(path);
	ec = fuse_error(_coco_delete_directory(buff));
#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_rmdir(%s) = %d", path, ec);
#endif

	free(buff);
	return ec;
}


/* Rename an empty FLEX file.  Creating the new name, which is deleted again
   when it is closed, checks that the disk can hold it. */
static int rename_empty(const char *path, const char *newname)
{
	coco_file_stat fstat = { 0 };
	coco_path_id p;
	char *buff;
	int ec;

	if (strcasecmp(path, newname) != 0)
	{
		fstat.perms = FAP_READ | FAP_WRITE;
		buff = dsk_path(newname);
		ec = fuse_error(_coco_create(&p, buff, FAM_READ | FAM_WRITE | FAM_NOCREATE, &fstat));
		if (ec == 0)
		{
			ec = fuse_error(_coco_close(p));
		}
		free(buff);
		if (ec != 0)
		{
			return ec;
		}
	}

	remove_empty(path);
	remove_empty(newname);
	return add_empty(newname);
}


/*
 * coco_rename - renames a file on a path
 *
 * Note: both paths are full pathlists.  It is important to determine if
 * the rename is in the same directory, which is all the libraries can do.
 */
static int coco_rename(const char *path, const char *newname)
{
	error_code ec = 0;
	char *p1, *p2;
	char *buff;
	int renameonly = 0;

	/* 1. Determine if rename is in same dir.
	 *    - If so just rename.
	 *    - If not, refuse, and the caller copies and deletes instead.
	 */
	p1 = strrchr((char *)path, '/');
	p2 = strrchr((char *)newname, '/');

	if (p1 == NULL || p2 == NULL)
	{
		ec = -1;
#ifdef DEBUG
		syslog(LOG_LEVEL, "coco_rename(%s) = %d", path, ec);
#endif
		return ec;
	}

	*p1 = '\0';
	*p2 = '\0';

	if (strcmp(path, newname) == 0)
	{
		renameonly = 1;
	}

	if (renameonly == 1)
	{
		/* RENAME IN SAME FOLDER! */
		*p1 = '/';
		*p2 = '/';

		if (find_empty(path) != NULL)
		{
			ec = rename_empty(path, newname);
		}
		else
		{
			buff = dsk_path(path);
			ec = fuse_error(_coco_rename(buff, p2 + 1));
			free(buff);
			if (ec == 0)
			{
				remove_empty(newname);
			}
		}
	}
	else
	{
		/* As between filesystems, so that mv copies the file and deletes
		   the original. */
		*p1 = '/';
		*p2 = '/';

		ec = -EXDEV;
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_rename(%s) = %d", path, ec);
#endif

	return ec;
}


/*
 * coco_chmod - changes attributes of a file
 */
static int coco_chmod(const char *path, mode_t mode)
{
	error_code ec;
	char *buff;
	coco_path_id p;

	if (find_empty(path) != NULL)
	{
		return 0;
	}

	buff = dsk_path(path);
	if ((ec = fuse_error(_coco_open(&p, buff, FAM_WRITE | FAM_ATTRIBUTES))) == 0)
	{
		ec = fuse_error(_coco_ss_attr
				      (p, UnixToCoCoPerms(mode)));
		_coco_close(p);
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_chmod(%s, $%X) = %d", path, mode, ec);
#endif

	free(buff);
	return ec;
}


/*
 * coco_truncate - truncates a file to a specific size
 */
static int coco_truncate(const char *path, off_t size)
{
	error_code ec = 0;
	char *buff;
	coco_path_id p;

	if (size == 0 && find_empty(path) != NULL)
	{
		return 0;
	}

	buff = dsk_path(path);
	ec = fuse_error(open_to_change(&p, path, buff, FAM_WRITE));
	if (ec == 0)
	{
		error_code close_ec;

		ec = fuse_error(_coco_ss_size(p, size));
		close_ec = close_changed(p, path);
		if (ec == 0)
		{
			ec = close_ec;
		}
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_truncate(%s, %lld) = %d", path,
	       (long long) size, ec);
#endif

	free(buff);
	return ec;
}


static int coco_open(const char *path, struct fuse_file_info *fi)
{
	error_code ec;
	int mflags = FAM_READ;

	if ((fi->flags & O_ACCMODE) != O_RDONLY)
	{
		mflags |= FAM_WRITE;
	}
	ec = new_open_file(fi, mflags);
	if (ec == 0 && find_empty(path) == NULL)
	{
		ec = fuse_error(open_path(get_open_file(fi), path));
		if (ec != 0)
		{
			free_open_file(fi);
		}
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_open(%s) = %d", path, ec);
#endif

	return ec;
}


/*
 * coco_release - the last use of an open file has ended
 *
 * Note: the file may have been deleted, so there may be no path.
 */
static int coco_release(const char *path, struct fuse_file_info *fi)
{
#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_release(%s)", path);
#endif

	free_open_file(fi);
	return 0;
}


static int coco_read(const char *path, char *buf, size_t size, off_t offset,
		     struct fuse_file_info *fi)
{
	open_file *file = get_open_file(fi);
	error_code ec;
	u_int _size = size;
	int result;

	if (find_empty(path) != NULL)
	{
		return 0;
	}

	ec = open_path(file, path);
	if (ec == 0)
	{
		ec = _coco_seek(file->path, offset, SEEK_SET);
	}
	if (ec == 0)
	{
		ec = _coco_read(file->path, buf, &_size);
	}
	if (ec == EOS_EOF)
	{
		/* Reading at the end of the file isn't an error. */
		_size = 0;
		ec = 0;
	}
	result = ec == 0 ? (int) _size : fuse_error(ec);

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_read(%s, %lld, %lld) = %d", path,
	       (long long) size, (long long) offset, result);
#endif

	return result;
}


static int coco_write(const char *path, const char *buf, size_t size,
		      off_t offset, struct fuse_file_info *fi)
{
	open_file *file = get_open_file(fi);
	error_code ec;
	u_int _size = size;
	int result;

	ec = open_path(file, path);
	if (ec == 0)
	{
		ec = _coco_seek(file->path, offset, SEEK_SET);
		if (ec == 0)
		{
			ec = _coco_write(file->path, (char *) buf, &_size);
		}
		if (find_empty(path) != NULL)
		{
			u_int file_size;

			/* A write that fails may still have added sectors. */
			if (_coco_gs_size(file->path, &file_size) == 0 && file_size != 0)
			{
				remove_empty(path);
			}
			else
			{
				close_path(file);
			}
		}
	}
	result = ec == 0 ? (int) _size : fuse_error(ec);

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_write(%s, %lld, %lld) = %d", path,
	       (long long) size, (long long) offset, result);
#endif

	return result;
}


static int coco_create(const char *path, mode_t perms,
		       struct fuse_file_info *fi)
{
	error_code ec = 0;
	open_file *file;
	char *buff;
	coco_file_stat fstat = { 0 };

	int mflags = FAM_READ | FAM_WRITE;
	fstat.perms = FAP_READ | FAP_WRITE;

	ec = new_open_file(fi, mflags);
	if (ec != 0)
	{
		return ec;
	}
	file = get_open_file(fi);
	buff = dsk_path(path);

	ec = fuse_error(_coco_create(&file->path, buff, mflags, &fstat));
	if (ec != 0)
	{
		file->path = NULL;
	}
	else if (file->path->type == FLEX)
	{
		ec = close_changed(file->path, path);
		file->path = NULL;
	}
	if (ec != 0)
	{
		free_open_file(fi);
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_create(%s, $%X) = %d", path, perms, ec);
#endif

	free(buff);
	return ec;
}


static int coco_opendir(const char *path, struct fuse_file_info *fi)
{
	error_code ec;
	coco_path_id p;
	char *buff;
	int mflags = FAM_READ;

	buff = dsk_path(path);

	mflags |= FAM_DIR;

	if ((fi->flags & O_ACCMODE) != O_RDONLY)
	{
		mflags |= FAM_WRITE;
	}
	if ((ec = fuse_error(_coco_open(&p, buff, mflags))) == 0)
	{
		ec = fuse_error(_coco_close(p));
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_opendir(%s) = %d", path, ec);
#endif

	free(buff);
	return ec;
}


static int coco_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
			off_t offset, struct fuse_file_info *fi)
{
	error_code ec = 0;
	coco_path_id p;
	coco_dir_entry e;
	empty_file *empty;
	char *buff;

	buff = dsk_path(path);
	if (_coco_open(&p, buff, FAM_READ | FAM_DIR) != 0)
	{
		/* DECB doesn't use FAM_DIR */
		if (_coco_open(&p, buff, FAM_READ) != 0)
		{
			free(buff);
			return -ENOENT;
		}
	}

	while (_coco_readdir(p, &e) == 0)
	{
		switch (e.type)
		{
		case OS9:
			if (e.dentry.os9.name[0] != '\0')
			{
				/* entry is not empty, add it */
				u_char name[D_NAMELEN + 1];

				_os9_ncpy_name(e.dentry.os9, name, sizeof(name));
				filler(buf, (char *) name, NULL, 0);
			}
			break;

		case DECB:
			if (e.dentry.decb.filename[0] != 0
			    && e.dentry.decb.filename[0] != 255)
			{
				u_char cstring[24];

				DECBStringToCString(e.dentry.decb.filename,
						    e.dentry.decb.
						    file_extension, cstring);
				filler(buf, (char *) cstring, NULL, 0);
			}
			break;

		case DRAGONDOS:
		case FLEX:
			{
				u_char cstring[24];

				if (_coco_ncpy_name(&e, cstring, sizeof(cstring)) == 0)
				{
					filler(buf, (char *) cstring, NULL, 0);
				}
			}
			break;

		default:
			break;
		}
	}

	_coco_close(p);

	/* A FLEX disk has one directory, so it holds all the empty files. */
	for (empty = empty_files; empty != NULL; empty = empty->next)
	{
		filler(buf, empty->path + 1, NULL, 0);
	}

#ifdef DEBUG
	syslog(LOG_LEVEL, "coco_readdir(%s) = %d", path, ec);
#endif

	free(buff);
	return ec;
}


static int coco_utimens(const char *path, const struct timespec *tv)
{
	return 0;
}

#ifndef COCOFUSE_MAC
static struct fuse_operations coco_filesystem_operations = {
	.statfs = coco_statfs,
	.access = coco_access,
	.truncate = coco_truncate,
	.getattr = coco_getattr,
	.mkdir = coco_mkdir,
	.unlink = coco_unlink,
	.rmdir = coco_rmdir,
	.rename = coco_rename,
	.chmod = coco_chmod,
	.readdir = coco_readdir,
	.open = coco_open,
	.release = coco_release,
	.read = coco_read,
	.write = coco_write,
	.create = coco_create,
	.opendir = coco_opendir,
	.utimens = coco_utimens
};

void usage(const char *name)
{
	printf("cocofuse from Toolshed " TOOLSHED_VERSION "\n");
	printf("Usage: %s: dskimage mountpoint [FUSE options]\n", name);
}


char *make_absolute(const char *path)
{
	char *abs_path;

	if (path[0] == '/')
	{
		/* absolute path - use as-is */
		abs_path = strdup(path);
	}
	else
	{
		/* relative path */
		char *pwd = getcwd(NULL, 0);
		/* Allow one for terminating null and 1 for separator
		   slash */
		abs_path = malloc(strlen(pwd) + strlen(path) + 2);
		strcpy(abs_path, pwd);
		strcat(abs_path, "/");
		strcat(abs_path, path);
		free(pwd);
	}
	return abs_path;
}

int main(int argc, char **argv)
{
	int rc;
	int i;
	char **fuse_argv;

	if (argc < 3)
	{
		usage(argv[0]);
		return 1;
	}

	dsk = make_absolute(argv[1]);
	if (!dsk)
	{
		fprintf(stderr, "Disk image path too long\n");
		rc = 1;
	}
	else
	{
#ifdef DEBUG
		openlog("cocofuse", LOG_PID, LOG_DAEMON);
#endif
		/* Replace the image with -s, for one request at a time: the
		   libraries are not thread safe. */
		fuse_argv = malloc((argc + 1) * sizeof(char *));
		if (fuse_argv == NULL)
		{
			free(dsk);
			return 1;
		}
		fuse_argv[0] = argv[0];
		fuse_argv[1] = "-s";
		for (i = 2; i <= argc; i++)
		{
			fuse_argv[i] = argv[i];
		}
		rc = fuse_main(argc, fuse_argv,
			       &coco_filesystem_operations, NULL);
		free(fuse_argv);
#ifdef DEBUG
		closelog();
#endif
	}

	free(dsk);
	return rc;
}

#endif /* COCOFUSE_MAC */
