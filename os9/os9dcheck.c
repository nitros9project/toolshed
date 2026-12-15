/********************************************************************
 * os9dcheck.c - Disk file structure utility for OS-9
 *
 * $Id$
 ********************************************************************/
#include <util.h>
#include <cocotypes.h>
#include <cocopath.h>
#include <rbfutil.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static char *strcatdup(char *orig, char *cat1, char *cat2);
static error_code ParseFDSegList(fd_stats * fd, u_int dd_tot, char *path,
				 unsigned char *secondaryBitmap);
static error_code BuildSecondaryAllocationMap(os9_path_id os9_path,
					      int dir_lsn, char *path,
					      unsigned char *secondaryBitmap);
static error_code CompareAllocationMap(unsigned char *primaryAlloMap,
				       unsigned char *secondaryBitmap,
				       int dd_map, int cluster_size);
static void PathlistsForQuestionableClusters();
static void FreeQuestionableMemory();
static void AddQuestionableCluster(int cluster);
static void AddPathToBit(int lsn, char *path);
static int do_dcheck(char **argv, char *p);
static void ClaimBootAreas(os9_path_id os9_path, unsigned char *secondaryBitmap,
			   u_int dd_tot, int cluster_size);
static void PathlistsForQuestionableClusters(void);
static void FreeQuestionableMemory(void);


/* Help message */
static char const *const helpMessage[] = {
	"Syntax: dcheck {[<opts>]} {<disk> [<...>]} {[<opts>]}\n",
	"Usage:  Verify the file structure of a disk image.\n",
	"Options:\n",
	"     -s    check the number of directories and files and display\n",
	"            the results. This option causes dcheck to check only\n",
	"            the file descriptors for accuracy\n",
	"     -b    suppress listing of unused clusters (clusters allocated\n",
	"            but not in file structure)\n",
	"     -p    print pathlists of questionable clusters\n",
	NULL
};

int gFolderCount, gFileCount, gPreAllo,	/* Incremented when trying to allocated an already allocated cluster    */
  gFnotA,			/* Incremented when cluster is used and not in allocattion map                  */
  gAnotF,			/* Incremented when an allocated bit is not in the file structure               */
  gBadFD;			/* Incremented when a file descriptor has an out of range file segment  */

int sOption, bOption, pOption;	/* Flags for command line options */

typedef struct qCluster_t
{
	struct qCluster_t *next;
	int lsn;
} qCluster_t;

typedef struct qBitPath_t
{
	struct qBitPath_t *next;
	int lsn;
	char *path;
} qBitPath_t;

static qCluster_t *qCluster;	/* This is an array of clusters that are reported unusual */
static qBitPath_t *gBitPaths;	/* Every allocated bit has its path (sometimes more that one) */

int os9dcheck(int argc, char *argv[])
{
	error_code ec = 0;
	char *p = NULL;
	int i;

	sOption = bOption = pOption = 0;

	/* walk command line for options */
	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			for (p = &argv[i][1]; *p != '\0'; p++)
			{
				switch (*p)
				{
				case 's':
					sOption = 1;
					break;
				case 'b':
					bOption = 1;
					break;
				case 'p':
					pOption = 1;
					break;
				case '?':
				case 'h':
					show_help(helpMessage);
					return (0);

				default:
					fprintf(stderr,
						"%s: unknown option '%c'\n",
						argv[0], *p);
					return (EOS_IA);
				}
			}
		}
	}

	/* walk command line for pathnames */
	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			continue;
		}
		else
		{
			p = argv[i];
		}

		ec = do_dcheck(argv, p);

		if (ec != 0)
		{
			return (ec);
		}
	}

	if (argv[1] == NULL)
	{
		show_help(helpMessage);
		return (0);
	}

	return (0);
}



static int do_dcheck(char **argv, char *p)
{
	error_code ec = 0;
	os9_path_id os9_path;
	int cluster_size;
	unsigned char *secondaryBitmap;
	char *newName;
	char os9pathlist[256];
	char volume[sizeof(((lsn0_sect *) 0)->dd_nam) + 1];
	u_int dd_tot, i;
	double size;

	if (strchr(p, ',') != 0)
	{
		fprintf(stderr,
			"Cannot disk check an OS-9 file, only OS-9 disks.\n");
		return EOS_BPNAM;
	}

	if (strlen(p) + 3 >= sizeof(os9pathlist))
	{
		fprintf(stderr, "%s: the name '%s' is too long\n", argv[0], p);
		return EOS_BPNAM;
	}

	gFolderCount = 0;
	gFileCount = 0;
	gPreAllo = 0;
	gFnotA = gAnotF = 0;
	gBadFD = 0;

	/* The disk's root, opened raw */
	strcpy(os9pathlist, p);
	strcat(os9pathlist, ",.@");

	/* open a path to the device */
	ec = _os9_open(&os9_path, os9pathlist, FAM_READ);

	if (ec == 0 && os9_path->bitmap_ec != 0)
	{
		ec = os9_path->bitmap_ec;

		_os9_close(os9_path);
	}
	if (ec != 0)
	{
		fprintf(stderr, "%s: error %d opening '%s'\n", argv[0], ec,
			os9pathlist);
		return (ec);
	}

	/* The name ends at a byte with bit 7 set, or at the end of its field. */
	for (i = 0; i < sizeof(os9_path->lsn0->dd_nam); i++)
	{
		u_char c = os9_path->lsn0->dd_nam[i];

		if (c == 0)
			break;
		volume[i] = (char) (c & 0x7F);
		if (c & 0x80)
		{
			i++;
			break;
		}
	}
	volume[i] = '\0';

	printf("Volume - '%s' in file: %s\n", volume, p);
	printf("$%4.4X bytes in allocation map\n",
	       int2(os9_path->lsn0->dd_map));

	cluster_size = int2(os9_path->lsn0->dd_bit);

	if (cluster_size == 0)
	{
		printf("Disk format error: Sectors per cluster cannot be zero.\n");
		_os9_close(os9_path);
		return EOS_IA;
	}

	if (cluster_size == 1)
		printf("%d sector per cluster\n", cluster_size);
	else
		printf("%d sectors per cluster\n", cluster_size);

	dd_tot = int3(os9_path->lsn0->dd_tot);
	printf("$%6.6X total sectors on media\n", dd_tot);
	printf("Sector $%6.6X is start of root directory file descriptor\n",
	       int3(os9_path->lsn0->dd_dir));

/* Secondary Allocation map is expanded to assume a cluster size of one.
   This allows us to track wether a partial cluster is (incorrectly) allocated.
   It also makes it easier to determine if sectors are allocated multiple times.
*/
	secondaryBitmap = (unsigned char *) calloc(1, (dd_tot + 7) / 8 + 1);

	if (secondaryBitmap == NULL)
	{
		printf("Failed to allocate memory for the secondary bitmap.\n");
		_os9_close(os9_path);
		return EOS_MF;
	}

	/* Allocate LSN0 in secondary bitmap */
	_os9_allbit(secondaryBitmap, 0, 1);

	/* Allocate primary bitmap sectors in secondary bitmap */

	size = (double) os9_path->bitmap_bytes / (double) os9_path->bps;

	_os9_allbit(secondaryBitmap, 1, ceil(size));

	/* Setup questionable cluster array */
	qCluster = NULL;
	gBitPaths = NULL;

	printf("Building secondary allocation map...\n");
	newName = strcatdup(p, ",.", "");
	if (newName == NULL)
	{
		free(secondaryBitmap);
		_os9_close(os9_path);
		return EOS_MF;
	}
	ec = BuildSecondaryAllocationMap(os9_path, int3(os9_path->lsn0->dd_dir),
					 newName, secondaryBitmap);
	free(newName);
	if (ec != 0)
	{
		fprintf(stderr, "%s: error %d checking '%s'\n", argv[0], ec, p);
		FreeQuestionableMemory();
		free(secondaryBitmap);
		_os9_close(os9_path);
		return ec;
	}

	ClaimBootAreas(os9_path, secondaryBitmap, dd_tot, cluster_size);

	printf("Comparing primary and secondary allocation maps...\n");
	CompareAllocationMap(os9_path->bitmap, secondaryBitmap,
			     dd_tot, cluster_size);

	if (pOption == 1)
	{
		if (qCluster != NULL)
		{
			printf("\nPathlists for questionable clusters\n");
			PathlistsForQuestionableClusters();
		}
		else
		{
			FreeQuestionableMemory();
		}
	}
	else
	{
		FreeQuestionableMemory();
	}

	free(secondaryBitmap);

	if (sOption == 0)
	{
		printf("\n%d previously allocated cluster found\n", gPreAllo);
		printf("%d clusters in file structure but not in allocation map\n", gFnotA);
		printf("%d clusters in allocation map but not in file structure\n", gAnotF);
		printf("%d bad file descriptor sector\n", gBadFD);

		if (gPreAllo > 0 || gFnotA > 0 || gBadFD > 0)
		{
			printf("\n'%s' file structure is NOT intact\n", volume);
		}
		else
		{
			printf("\n'%s' file structure is intact\n", volume);
		}
	}

	_os9_close(os9_path);

	if (gFolderCount == 1)
	{
		printf("1 directory\n");
	}
	else
	{
		printf("%d directories\n", gFolderCount);
	}

	printf("%d files\n", gFileCount);

	return (0);
}


/* A boot track that os9 gen wrote is allocated, but no file holds it, so it
   would be listed as allocated but not in the file structure. It is on
   track 34 for Disk BASIC's DOS command, where os9 gen puts it, or in LSN
   2-17 for DragonDOS's BOOT command. Both commands want "OS" at its start;
   an area without it is left to be reported, so lost clusters are not
   hidden, except the DragonDOS area of a disk laid out for one. Only
   allocated sectors no file holds are claimed. */
static void ClaimBootAreas(os9_path_id os9_path, unsigned char *secondaryBitmap,
			   u_int dd_tot, int cluster_size)
{
	struct personality coco = { 18 * 34 };
	struct
	{
		int start;
		int length;
		const char *name;
	} areas[2];
	int count = 0, i;

	if (os9_path->bps != 256)
	{
		return;
	}

	if (get_boottrack_lsn(*os9_path->lsn0, &coco, &areas[count].start, 0) == 0)
	{
		areas[count].length = 18;
		areas[count].name = "Disk BASIC";
		count++;
	}
	areas[count].start = 2;
	areas[count].length = 16;
	areas[count].name = "DragonDOS";
	count++;

	for (i = 0; i < count; i++)
	{
		u_int start = (u_int) areas[i].start;
		u_int end = start + (u_int) areas[i].length;
		u_int lsn, first = 0, last = 0, claimed = 0;
		char signature[2];
		u_int size = sizeof(signature);
		int booted, reserved;

		if (areas[i].start <= 0 || end > dd_tot)
		{
			continue;
		}
		if (!_os9_ckbit(os9_path->bitmap, start / cluster_size) ||
		    _os9_ckbit(secondaryBitmap, start))
		{
			continue;
		}
		booted = _os9_seek(os9_path, start * 256, SEEK_SET) == 0 &&
			 _os9_read(os9_path, signature, &size) == 0 &&
			 size == sizeof(signature) &&
			 signature[0] == 'O' && signature[1] == 'S';
		/* A disk laid out for DragonDOS keeps LSN 2-17 for its boot
		   track, with the root directory after it, before one is
		   written there. */
		reserved = !booted && start == 2 &&
			   int3(os9_path->lsn0->dd_dir) == end;
		if (!booted && !reserved)
		{
			continue;
		}

		/* The rest of the first and last clusters went with the track:
		   it needn't start on a cluster boundary. */
		start = start / cluster_size * cluster_size;
		end = (end + cluster_size - 1) / cluster_size * cluster_size;
		if (end > dd_tot)
		{
			end = dd_tot;
		}
		for (lsn = start; lsn < end; lsn++)
		{
			if (_os9_ckbit(os9_path->bitmap, lsn / cluster_size) &&
			    !_os9_ckbit(secondaryBitmap, lsn))
			{
				_os9_allbit(secondaryBitmap, lsn, 1);
				if (claimed == 0)
				{
					first = lsn;
				}
				last = lsn;
				claimed++;
			}
		}

		printf("Sectors %u ($%6.6X) to %u ($%6.6X) %s a %s boot track\n",
		       first, first, last, last,
		       booted ? "hold" : "are kept for", areas[i].name);
	}
}


/* This function will drill down into a directory file and fillout a secondary allocation bitmap.
   It is recursive, so whenever a directory is encoundered it will call itself. It will also compare
   the map it creates with the map suppilied that represents the map on disk. */

static error_code BuildSecondaryAllocationMap(os9_path_id os9_path,
					      int dir_lsn, char *path,
					      unsigned char *secondaryBitmap)
{
	error_code ec = 0;
	fd_stats *dir_fd = NULL, *file_fd = NULL;
	u_int dd_tot, fd_siz, count, i, j, k, n;
	os9_dir_entry *dEnt = NULL;	/* Each entry is 32 bytes long */
	Fd_seg theSeg;
	char *newPath;
	char name[D_NAMELEN + 1];
	int bps = os9_path->bps;

	dd_tot = int3(os9_path->lsn0->dd_tot);

	/* The sectors of a disk are 0 to dd_tot - 1. */
	if ((u_int) dir_lsn >= dd_tot)
	{
		printf("Directory %s has its file descriptor at $%6.6X, past the end of the disk\n",
		       path, dir_lsn);
		gBadFD++;
		return (0);
	}

	/* Check if this directory has already been drilled into */

	if (_os9_ckbit(secondaryBitmap, dir_lsn) != 0)
	{
		/* Whoops, it is already allocated! */
		printf("Directory %s has a circular reference. Skipping\n",
		       path);
		AddQuestionableCluster(dir_lsn);
		return (0);
	}

	/* Allocate directory file descriptor LSN in secondary allocation map */

	_os9_allbit(secondaryBitmap, dir_lsn, 1);
	AddPathToBit(dir_lsn, path);
	gFolderCount++;

	dir_fd = (fd_stats *) malloc(bps);
	dEnt = (os9_dir_entry *) malloc(bps);
	file_fd = (fd_stats *) malloc(bps);
	if (dir_fd == NULL || dEnt == NULL || file_fd == NULL)
	{
		ec = EOS_MF;
		goto done;
	}

	if (read_lsn(os9_path, dir_lsn, dir_fd) != bps)
	{
		printf("Directory %s: its file descriptor at $%6.6X can't be read\n", path, dir_lsn);
		gBadFD++;
		goto done;
	}

	/* Parse segment list of directory, report any problems */
	if (ParseFDSegList(dir_fd, dd_tot, path, secondaryBitmap) != 0)
	{
		printf("File descriptor for directory %s is bad. Will not open directory file.\n", path);
		goto done;
	}

	/* Now open directory file and parse contents */
	fd_siz = int4(dir_fd->fd_siz);
	count = 0;

	for (i = 0; i < NUM_SEGS && int3(dir_fd->fd_seg[i].lsn) != 0 && count < fd_siz; i++)
	{
		theSeg = &(dir_fd->fd_seg[i]);

		for (j = 0; j < int2(theSeg->num) && count < fd_siz; j++)
		{
			u_int lsn = int3(theSeg->lsn) + j;

			if (read_lsn(os9_path, lsn, dEnt) != bps)
			{
				printf("Directory %s: sector $%6.6X can't be read\n", path, lsn);
				gBadFD++;
				count += bps;
				continue;
			}

			for (k = 0; k < (bps / sizeof(os9_dir_entry)); k++)
			{
				u_int file_lsn;

				count += sizeof(os9_dir_entry);
				if (count > fd_siz)
				{
					break;
				}

				if (dEnt[k].name[0] == 0)
				{
					continue;
				}

				/* A name ends with bit 7 set, or fills its field. */
				for (n = 0; n < D_NAMELEN; n++)
				{
					name[n] = (char) (dEnt[k].name[n] & 0x7F);
					if (dEnt[k].name[n] & 0x80)
					{
						n++;
						break;
					}
				}
				name[n] = '\0';

				if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
				{
					continue;
				}

				newPath = strcatdup(path, "/", name);
				if (newPath == NULL)
				{
					ec = EOS_MF;
					goto done;
				}

				file_lsn = int3(dEnt[k].lsn);
				if (file_lsn >= dd_tot)
				{
					printf("File: %s, contains bad LSN\n", newPath);
					gBadFD++;
					free(newPath);
					continue;
				}

				if (read_lsn(os9_path, file_lsn, file_fd) != bps)
				{
					printf("File: %s, its file descriptor at $%6.6X can't be read\n",
					       newPath, file_lsn);
					gBadFD++;
					free(newPath);
					continue;
				}

				/* If actually a directory? */
				if ((file_fd->fd_att & FAP_DIR) == 0)
				{
					/* No, file is a file */
					AddPathToBit(file_lsn, newPath);
					if (_os9_ckbit(secondaryBitmap, file_lsn) != 0)
					{
						printf("Sector $%6.6X was previously allocated\n", file_lsn);
						AddQuestionableCluster(file_lsn);
						gPreAllo++;
					}
					else
					{
						_os9_allbit(secondaryBitmap, file_lsn, 1);
					}

					gFileCount++;
					ParseFDSegList(file_fd, dd_tot, newPath,
						       secondaryBitmap);
				}
				else
				{
					/* Yes, go do directory */
					ec = BuildSecondaryAllocationMap(os9_path, file_lsn, newPath, secondaryBitmap);
					if (ec != 0)
					{
						free(newPath);
						goto done;
					}
				}

				free(newPath);
			}
		}
	}

done:
	free(file_fd);
	free(dEnt);
	free(dir_fd);

	return (ec);
}

static error_code ParseFDSegList(fd_stats * fd, u_int dd_tot, char *path,
				 unsigned char *secondaryBitmap)
{
	error_code ec = 0;
	u_int i = 0, j, once;
	Fd_seg theSeg;
	u_int num, curLSN;

	while (i < NUM_SEGS && int3(fd->fd_seg[i].lsn) != 0)
	{
		u_int mapSector;

		theSeg = &(fd->fd_seg[i]);
		num = int2(theSeg->num);

		mapSector = int3(theSeg->lsn) / 2048;

		if ((int3(theSeg->lsn) + num) > dd_tot)
		{
			printf("*** Bad FD segment ($%6.6X-$%6.6X) for file: %s (Segement index: %d)\n", int3(theSeg->lsn), int3(theSeg->lsn) + num, path, i);
			gBadFD++;
			ec = 1;
			i++;
			continue;
		}

		for (j = 0; j < num; j++)
		{
			once = 0;
			curLSN = int3(theSeg->lsn) + j;

			if (curLSN / 2048 != mapSector)
			{
				printf("*** FD segment %u of path %s uses multiple allocation map sectors\n", i, path);
				mapSector = curLSN / 2048;
			}

			/* check for segment elements out of bounds */
			if (curLSN > dd_tot)
			{
				if (once == 0)
				{
					printf("*** Bad FD segment ($%6.6X-$%6.6X) for file: %s (Segement index: %d)\n", int3(theSeg->lsn), int3(theSeg->lsn) + num, path, i);
					gBadFD++;
					once = 1;
					ec = 1;
				}
			}
			else
			{
				/* Record path to this bit */
				AddPathToBit(curLSN, path);

				/* Check if bit is already allocated */
				if (_os9_ckbit(secondaryBitmap, curLSN) != 0)
				{
					/* Whoops, it is already allocated! */
					printf("Sector $%6.6X was previously allocated\n", curLSN);
					AddQuestionableCluster(curLSN);
					gPreAllo++;
				}
				else
				{
					/* Allocate bit and move on */
					_os9_allbit(secondaryBitmap, curLSN,
						    1);
				}
			}
		}

		i++;
	}

	return ec;
}

static error_code CompareAllocationMap(unsigned char *primaryAlloMap,
				       unsigned char *secondaryBitmap,
				       int dd_map, int cluster_size)
{
	error_code ec = 0;
	int i, j, LSN;

	for (i = 0; i < (dd_map / cluster_size); i++)
	{
		int p, s;

		p = _os9_ckbit(primaryAlloMap, i);

		for (j = 0; j < cluster_size; j++)
		{
			LSN = i * cluster_size + j;

			s = _os9_ckbit(secondaryBitmap, LSN);

			if (p != s)
			{
				if (p == 0)
				{
					printf("Logical sector %d ($%6.6X) of cluster %d ($%6.6X) in file structure but not in allocation map\n", LSN, LSN, i, i);
					AddQuestionableCluster(LSN);
					gFnotA++;
				}

				if (s == 0)
				{
					if (bOption == 0)
						printf("Logical sector %d ($%6.6X) of cluster %d ($%6.6X) in allocation map but not in file structure\n", LSN, LSN, i, i);

					gAnotF++;
				}
			}
		}
	}

	return (ec);
}

static void PathlistsForQuestionableClusters(void)
{
	qCluster_t *tmp;
	qBitPath_t *bitpath, *tmpBP;

	while (qCluster != NULL)
	{
		bitpath = gBitPaths;

		while (bitpath != NULL)
		{
			if (qCluster->lsn == bitpath->lsn)
				printf("Sector $%6.6X in path: %s\n",
				       qCluster->lsn, bitpath->path);

			bitpath = bitpath->next;
		}

		tmp = qCluster->next;
		free(qCluster);
		qCluster = tmp;
	}

	bitpath = gBitPaths;

	while (bitpath != NULL)
	{
		free(bitpath->path);
		tmpBP = bitpath->next;
		free(bitpath);
		bitpath = tmpBP;
	}
}

static void FreeQuestionableMemory(void)
{
	qCluster_t *tmp;
	qBitPath_t *tmpBP;

	while (qCluster != NULL)
	{
		tmp = qCluster->next;
		free(qCluster);
		qCluster = tmp;
	}

	while (gBitPaths != NULL)
	{
		free(gBitPaths->path);
		tmpBP = gBitPaths->next;
		free(gBitPaths);
		gBitPaths = tmpBP;
	}
}

static char *strcatdup(char *orig, char *cat1, char *cat2)
{
	char *result;

	if (cat2 == NULL)
		result = (char *) malloc(strlen(orig) + strlen(cat1) + 1);
	else
		result = (char *) malloc(strlen(orig) + strlen(cat1) +
					 strlen(cat2) + 1);

	if (result != NULL)
	{
		strcpy(result, orig);
		strcat(result, cat1);
		if (cat2 != NULL)
			strcat(result, cat2);
	}

	return result;
}

static void AddQuestionableCluster(int cluster)
{
	qCluster_t *curCluster;

	for (curCluster = qCluster; curCluster != NULL; curCluster = curCluster->next)
	{
		if (curCluster->lsn == cluster)
			return;
	}

	curCluster = (qCluster_t *) malloc(sizeof(qCluster_t));
	if (curCluster == NULL)
		return;

	curCluster->lsn = cluster;
	curCluster->next = qCluster;
	qCluster = curCluster;
}

static void AddPathToBit(int lsn, char *path)
{
	qBitPath_t *bitPath;

	bitPath = (qBitPath_t *) malloc(sizeof(qBitPath_t));
	if (bitPath == NULL)
		return;

	bitPath->lsn = lsn;
	bitPath->path = (char *) strdup(path);
	if (bitPath->path == NULL)
	{
		free(bitPath);
		return;
	}
	bitPath->next = gBitPaths;
	gBitPaths = bitPath;
}
