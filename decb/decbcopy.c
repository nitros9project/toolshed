/********************************************************************
 * decbcopy.c - Copy utility for Disk BASIC
 *
 * $Id$
 ********************************************************************/
#include <util.h>
#include <string.h>
#include <cococonv.h>
#include <decbpath.h>
#include <sys/stat.h>


#define YES 1
#define NO 0

static error_code CopyDECBFile(char *srcfile, char *dstfile, int eolTranslate,
			       int tokTranslate, int binary_concat,
			       int rewrite, int file_type, int data_type);
static char *GetFilename(char *path);


/* Help message */
static char const *const helpMessage[] = {
	"Syntax: copy {[<opts>]} <srcfile> {[<...>]} <target> {[<opts>]}\n",
	"Usage:  Copy one or more files to a target directory.\n",
	"Options:\n",
	"     -[0-3]     file type (when copying to a Disk BASIC image)\n",
	"                  0 = BASIC program\n",
	"                  1 = BASIC data file\n",
	"                  2 = machine-language program\n",
	"                  3 = text editor source file\n",
	"     -[a|b]     data type (a = ASCII, b = binary)\n",
	"     -l         perform end of line translation\n",
	"     -r         rewrite if file exists\n",
	"     -t         perform BASIC token translation\n",
	"     -c         perform segment concatenation on machine language loadables\n",
	NULL
};



int decbcopy(int argc, char *argv[])
{
	error_code ec = 0;
	error_code first_error = 0;
	char *p = NULL, *desttarget = NULL;
	int i, j;
	int targetDirectory = NO;
	int count = 0;
	int eolTranslate = 0, tokTranslate = 0, binary_concat = 0;
	int rewrite = 0;
	int file_type = -1, data_type = -1;
	char df[256];


	/* 1. Walk command line for options. */

	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			for (p = &argv[i][1]; *p != '\0'; p++)
			{
				switch (*p)
				{
				case '0':
					file_type = 0;
					break;

				case '1':
					file_type = 1;
					break;

				case '2':
					file_type = 2;
					break;

				case '3':
					file_type = 3;
					break;

				case 'a':
					data_type = 255;
					break;

				case 'b':
					data_type = 0;
					break;

				case 'l':
					eolTranslate = 1;
					break;

				case 'r':
					rewrite = 1;
					break;

				case 't':
					tokTranslate = 1;
					break;

				case 'c':
					binary_concat = 1;
					break;

				case 'h':
				case '?':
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

	/* 2. Count non option arguments. */

	for (i = 1, count = 0; i < argc; i++)
	{
		if (argv[i] == NULL)
		{
			continue;
		}

		if (argv[i][0] == '-')
		{
			continue;
		}

		count++;
	}

	if (count == 0)
	{
		show_help(helpMessage);

		return 0;
	}


	/* 3. Walk backwards and get the destination first. */

	for (i = argc - 1; i > 0; i--)
	{
		error_code ec;
		coco_path_id tmp_path;


		if (argv[i][0] != '-')
		{
			desttarget = argv[i];


			/* 1. Determine if dest is native */

			ec = _coco_open(&tmp_path, desttarget,
					FAM_DIR | FAM_READ);

//                      _coco_gs_pathtype(desttarget, &type);


			if (ec == 0)
			{
				targetDirectory = YES;

				_coco_close(tmp_path);
			}
			else
			{
				targetDirectory = NO;
			}

			break;
		}
	}

	if (targetDirectory == NO && count > 2)
	{
		fprintf(stderr, "%s: two or more sources requires target to be a directory\n",
			argv[0]);
		return (EOS_IA);
	}

	/* Now look for the source files  */
	for (j = 1; j < i; j++)
	{
		if (argv[j][0] == '-')
			continue;

		if (argv[j] == NULL)
			continue;

		{
			int length;

			if (targetDirectory == YES)
			{
				/* Add the filename to the end of the directory path */

				if ((p = strchr(desttarget, ',')) != NULL)
				{
					if (*(p + 1) == ':')
					{
						/* An HDB-DOS drive: image,NAME:drive */
						length = snprintf(df, sizeof(df), "%.*s%s%s",
								  (int) (p - desttarget + 1), desttarget,
								  GetFilename(argv[j]), p + 1);
					}
					else
					{
						length = snprintf(df, sizeof(df), "%s%s",
								  desttarget, GetFilename(argv[j]));
					}
				}
				else
				{
					length = snprintf(df, sizeof(df), "%s%s%s", desttarget,
							  desttarget[strlen(desttarget) - 1] == '/' ? "" : "/",
							  GetFilename(argv[j]));
				}
			}
			else
			{
				length = snprintf(df, sizeof(df), "%s", desttarget);
			}

			if (length < 0 || (size_t) length >= sizeof(df))
			{
				fprintf(stderr, "%s: the target for '%s' is too long\n",
					argv[0], argv[j]);
				return EOS_BPNAM;
			}
		}


		if (_coco_refuse_disk_image_target(argv[0], df))
		{
			return EOS_FAE;
		}

		ec = CopyDECBFile(argv[j], df, eolTranslate, tokTranslate,
				  binary_concat, rewrite, file_type,
				  data_type);

		if (ec != 0)
		{
			fprintf(stderr, "%s: error %d copying '%s' to '%s'\n",
				argv[0], ec, argv[j], df);
			if (first_error == 0)
			{
				first_error = ec;
			}
		}
	}


	return first_error;
}


static char *GetFilename(char *path)
{
	/* This works for both native file paths and os9 file paths */

	char *a, *b;

	a = strchr(path, ',');

	if (a == NULL)
	{
		/* Native file */
		a = strrchr(path, '/');

		if (a == NULL)
		{
			return path;
		}

		return a + 1;
	}

	b = strrchr(a, '/');

	if (b == NULL)
	{
		return a + 1;
	}

	return b + 1;
}



/* Read the whole of an open file. */
static error_code read_whole_file(coco_path_id path, unsigned char **buffer, u_int *size)
{
	const u_int CHUNK = 65536;
	u_int capacity = CHUNK, total = 0, chunk_read;
	error_code ec;

	*buffer = malloc(capacity);
	if (*buffer == NULL)
	{
		return EOS_MF;
	}

	while (1)
	{
		chunk_read = capacity - total;
		ec = _coco_read(path, *buffer + total, &chunk_read);
		total += chunk_read;

		if (ec != 0)	/* EOS_EOF or real error */
			break;

		/* Grow buffer if we filled it and haven't hit EOF yet */
		if (total == capacity)
		{
			unsigned char *tmp = realloc(*buffer, capacity * 2);

			if (tmp == NULL)
			{
				free(*buffer);
				*buffer = NULL;
				return EOS_MF;
			}
			*buffer = tmp;
			capacity *= 2;
		}
	}

	if (ec != EOS_EOF)
	{
		free(*buffer);
		*buffer = NULL;
		return ec;
	}

	*size = total;

	return 0;
}


/* Copy srcfile to dstfile.  Everything the copy does to the data is done
   before dstfile is made, so a file that can't be converted leaves nothing
   behind, and one that can't be written whole is deleted. */
static error_code CopyDECBFile(char *srcfile, char *dstfile, int eolTranslate,
			       int tokTranslate, int binary_concat,
			       int rewrite, int file_type, int data_type)
{
	error_code ec = 0;
	coco_path_id path;
	coco_path_id destpath;
	int mode = FAM_NOCREATE | FAM_WRITE;
	unsigned char *buffer = NULL;
	u_int buffer_size = 0;
	u_int written;
	_path_type src_type, dst_type;
	coco_file_stat fstat;


	/* 1. Set mode based on rewrite. */

	if (rewrite == 1)
	{
		mode &= ~FAM_NOCREATE;
	}


	/* 2. Read the srcfile, and see what the dstfile will be. */

	ec = _coco_open(&path, srcfile, FAM_READ);

	if (ec != 0)
	{
		return ec;
	}

	src_type = path->type;

	ec = read_whole_file(path, &buffer, &buffer_size);
	if (ec == 0)
	{
		ec = _coco_identify_image(dstfile, &dst_type);
	}
	if (ec != 0)
	{
		free(buffer);
		_coco_close(path);
		return ec;
	}


	/* 3. Convert the data. */

	if (buffer_size > 0 && binary_concat == 1)
	{
		u_char *binconcat_buffer;
		u_int binconcat_size;

		ec = _decb_binconcat(buffer, buffer_size, &binconcat_buffer,
				     &binconcat_size);
		if (ec == 0)
		{
			free(buffer);
			buffer = binconcat_buffer;
			buffer_size = binconcat_size;
		}
	}

	if (ec == 0 && buffer_size > 0 && tokTranslate == 1)
	{
		if (buffer[0] == 0xff)
		{
			u_char *detokenize_buffer = NULL;
			u_int detokenize_size;

			/* File is already a tokenized BASIC file, de-tokenize it */
			ec = _decb_detoken(buffer, buffer_size,
					   (char **) &detokenize_buffer,
					   &detokenize_size);

			if (ec == 0)
			{
				free(buffer);
				buffer = detokenize_buffer;
				buffer_size = detokenize_size;

				file_type = 0;
				data_type = 0xff;
			}
			else
			{
				free(detokenize_buffer);
			}
		}
		else
		{
			unsigned char *entokenize_buffer = NULL;
			u_int entokenize_size;

			ec = _decb_entoken(buffer, buffer_size,
					   &entokenize_buffer, &entokenize_size,
					   dst_type == DECB);

			if (ec == 0)
			{
				free(buffer);
				buffer = entokenize_buffer;
				buffer_size = entokenize_size;

				file_type = 0;
				data_type = 0;

				eolTranslate = 0;
			}
			else
			{
				free(entokenize_buffer);
			}
		}
	}

	/* Translate only when crossing between native and CoCo formats. */
	if (ec == 0 && buffer_size > 0 && eolTranslate == 1
	    && ((src_type == NATIVE) != (dst_type == NATIVE)))
	{
		char *translation_buffer;
		u_int new_translation_size;

		if (src_type == NATIVE)
		{
			NativeToDECB((char *) buffer, buffer_size,
				     &translation_buffer, &new_translation_size);
		}
		else
		{
			DECBToNative((char *) buffer, buffer_size,
				     &translation_buffer, &new_translation_size);
		}

		free(buffer);
		buffer = (unsigned char *) translation_buffer;
		buffer_size = new_translation_size;
	}

	if (ec != 0)
	{
		free(buffer);
		_coco_close(path);
		return ec;
	}


	/* 4. Attempt to create the destfile, and write it. */

	fstat.perms = FAP_READ | FAP_WRITE | FAP_PREAD;
	ec = _coco_create(&destpath, dstfile, mode, &fstat);

	if (ec != 0)
	{
		free(buffer);
		_coco_close(path);

		return ec;
	}

	if (buffer_size > 0)
	{
		written = buffer_size;
		ec = _coco_write(destpath, buffer, &written);
		if (ec == 0 && written != buffer_size)
		{
			ec = EOS_WRITE;
		}
	}

	free(buffer);

	if (ec != 0)
	{
		error_code delete_ec;

		/* Don't leave part of the file behind. */
		_coco_close(destpath);
		_coco_close(path);

		delete_ec = _coco_delete(dstfile);

		if (delete_ec != 0)
		{
			fprintf(stderr, "File write failed, then file delete failed.\n");
		}

		return ec;
	}


	/* Copy metadata even when the source file is empty. */

	{
		coco_file_stat fd;


		_coco_gs_fd(path, &fd);

		_coco_ss_fd(destpath, &fd);
	}


	/* Special -- if this is a DECB file we wrote to, set passed file type and data type. */

	{
		_path_type t;

		_coco_gs_pathtype(destpath, &t);

		if (t == DECB)
		{
			decb_file_stat f;


			_decb_gs_fd(destpath->path.decb, &f);

			if (file_type >= 0)
			{
				f.file_type = file_type;
			}

			if (data_type >= 0)
			{
				f.data_type = data_type;
			}

			_decb_ss_fd(destpath->path.decb, &f);
		}
	}

	_coco_close(path);
	_coco_close(destpath);

	return (0);
}
