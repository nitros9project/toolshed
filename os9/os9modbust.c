/********************************************************************
 * os9modbust.c - OS-9 module buster utility
 *
 * $Id$
 ********************************************************************/
#include <util.h>
#include <cocotypes.h>
#include <cocopath.h>
#include <os9module.h>
#include <cococonv.h>
#include <toolshed.h>
#include <string.h>


static int do_modbust(char **argv, char *filename);

/* Help message */
static char const *const helpMessage[] = {
	"Syntax: modbust {[<opts>]} {<file> [<...>]} {[<opts>]}\n",
	"Usage:  Bust a single merged file of OS-9 modules into separate files.\n",
	"Options:\n",
	NULL
};



int os9modbust(int argc, char **argv)
{
	error_code ec = 0;
	int i;
	char *p = NULL;


	if (argv[1] == NULL)
	{
		show_help(helpMessage);

		return 0;
	}


	/* 1. Walk command line for options. */

	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			for (p = &argv[i][1]; *p != '\0'; p++)
			{
				switch (*p)
				{
				case '?':
				case 'h':
					show_help(helpMessage);

					return 0;

				default:
					fprintf(stderr,
						"%s: unknown option '%c'\n",
						argv[0], *p);

					return (EOS_IA);
				}
			}
		}
	}


	/* 2. Walk command line for pathnames. */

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

		ec = do_modbust(argv, p);

		if (ec != 0)
		{
			return ec;
		}
	}


	return 0;
}



/* A module must be at least as big as the header fields read from it:
   M$ID to M$Parity for OS-9/6809, M$ID to M$Name for OS-9/68K. */
#define OS9_HEADER	9
#define OSK_HEADER	16

/* The longest module name kept, which also bounds the host file name. */
#define NAME_MAX_LENGTH	255


/* Whether a module's name is safe to use as a host file name in the
   current directory: no directories, nothing a host could take as a path. */
static int usable_name(const char *name)
{
	const char *p;

	if (name[0] == '\0' || strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
	{
		return 0;
	}

	for (p = name; *p != '\0'; p++)
	{
		if (*p == '/' || *p == '\\' || *p == ':' || (u_char) *p < ' ' || (u_char) *p >= 0x7F)
		{
			return 0;
		}
	}

	return 1;
}


/* Copy one module, whose ID has been read, to a file named for it. offset
   is where the module starts in the merged file and remaining how many
   bytes of the file are left from there. */
static error_code bust_module(char *command, char *filename, coco_path_id path,
			      const u_char *id, u_int offset, u_int remaining, int is_osk,
			      u_int *module_size)
{
	error_code ec;
	u_int header = is_osk ? OSK_HEADER : OS9_HEADER;
	u_int size_bytes = is_osk ? 6 : 2;	/* M$SysRev and M$Size, or M$Size */
	u_char start[6];
	u_int size, rest, name_offset, i, length = 0;
	u_char *module;
	char name[NAME_MAX_LENGTH + 1];
	int ended = 0;
	coco_path_id out;
	coco_file_stat fstat;

	if (remaining < 2 + size_bytes)
	{
		fprintf(stderr, "%s: the module at offset %u of '%s' is cut short\n",
			command, offset, filename);
		return EOS_EOF;
	}
	size = size_bytes;
	ec = _coco_read(path, start, &size);
	if (ec != 0 || size != size_bytes)
	{
		fprintf(stderr, "%s: error %d reading the module at offset %u of '%s'\n",
			command, ec, offset, filename);
		return ec != 0 ? ec : EOS_EOF;
	}

	*module_size = is_osk ? (u_int) int4(start + 2) : (u_int) int2(start);
	if (*module_size < header)
	{
		fprintf(stderr, "%s: the module at offset %u of '%s' says it is %u bytes, smaller than its header\n",
			command, offset, filename, *module_size);
		return EOS_BMID;
	}
	if (*module_size > remaining)
	{
		fprintf(stderr, "%s: the module at offset %u of '%s' is cut short: it says it is %u bytes, but only %u are left\n",
			command, offset, filename, *module_size, remaining);
		return EOS_EOF;
	}

	module = (u_char *) malloc(*module_size);
	if (module == NULL)
	{
		fprintf(stderr, "%s: no memory for the module at offset %u of '%s'\n",
			command, offset, filename);
		return EOS_MF;
	}
	module[0] = id[0];
	module[1] = id[1];
	memcpy(module + 2, start, size_bytes);

	rest = *module_size - 2 - size_bytes;
	size = rest;
	ec = rest == 0 ? 0 : _coco_read(path, module + 2 + size_bytes, &size);
	if (ec != 0 || size != rest)
	{
		free(module);
		fprintf(stderr, "%s: the module at offset %u of '%s' is cut short\n",
			command, offset, filename);
		return ec != 0 && ec != EOS_EOF ? ec : EOS_EOF;
	}

	/* An OS-9/6809 name ends with a byte with bit 7 set, an OS-9/68K
	   one with a zero byte.  Either must end inside the module. */
	name_offset = is_osk ? (u_int) int4(module + 12) : (u_int) int2(module + 4);
	if (name_offset >= header && name_offset < *module_size)
	{
		for (i = name_offset; i < *module_size && length < NAME_MAX_LENGTH; i++)
		{
			if (is_osk)
			{
				if (module[i] == 0)
				{
					ended = 1;
					break;
				}
				name[length++] = (char) module[i];
			}
			else
			{
				name[length++] = (char) (module[i] & 0x7F);
				if (module[i] & 0x80)
				{
					ended = 1;
					break;
				}
			}
		}
	}
	name[length] = '\0';
	if (!ended)
	{
		free(module);
		fprintf(stderr, "%s: the module at offset %u of '%s' has no name inside it\n",
			command, offset, filename);
		return EOS_BMID;
	}
	if (!usable_name(name))
	{
		free(module);
		fprintf(stderr, "%s: the module at offset %u of '%s' is named '%s', which can't be a file name\n",
			command, offset, filename, name);
		return EOS_BPNAM;
	}

	printf("Busting module %s...\n", name);

	memset(&fstat, 0, sizeof(fstat));
	fstat.perms = FAP_READ | FAP_WRITE;
	ec = _coco_create(&out, name, FAM_WRITE, &fstat);
	if (ec != 0)
	{
		free(module);
		fprintf(stderr, "%s: error %d creating '%s'\n", command, ec, name);
		return ec;
	}

	size = *module_size;
	ec = _coco_write(out, module, &size);
	if (ec == 0 && size != *module_size)
	{
		ec = EOS_WRITE;
	}
	_coco_close(out);
	free(module);
	if (ec != 0)
	{
		fprintf(stderr, "%s: error %d writing '%s'\n", command, ec, name);
		return ec;
	}

	return 0;
}


static int do_modbust(char **argv, char *filename)
{
	error_code ec = 0;
	coco_path_id path;
	u_int file_size, offset = 0;

	ec = _coco_open(&path, filename, FAM_READ);
	if (ec != 0)
	{
		fprintf(stderr, "%s: error %d opening file %s\n", argv[0], ec, filename);
		return ec;
	}

	ec = _coco_gs_size(path, &file_size);
	if (ec != 0)
	{
		_coco_close(path);
		fprintf(stderr, "%s: error %d reading file %s\n", argv[0], ec, filename);
		return ec;
	}

	/* Modules are looked for two bytes at a time, as they always were. */
	while (offset + 2 <= file_size)
	{
		u_char id[2];
		u_int size = 2;
		u_int module_size = 0;
		int is_os9, is_osk;

		ec = _coco_read(path, id, &size);
		if (ec != 0 || size != 2)
		{
			fprintf(stderr, "%s: error %d reading file %s\n", argv[0], ec, filename);
			_coco_close(path);
			return ec != 0 ? ec : EOS_EOF;
		}

		is_os9 = id[0] == OS9_ID0 && id[1] == OS9_ID1;
		is_osk = id[0] == OSK_ID0 && id[1] == OSK_ID1;
		if (!is_os9 && !is_osk)
		{
			offset += 2;
			continue;
		}

		ec = bust_module(argv[0], filename, path, id, offset, file_size - offset, is_osk, &module_size);
		if (ec != 0)
		{
			_coco_close(path);
			return ec;
		}
		offset += module_size;
	}

	_coco_close(path);

	return 0;
}
