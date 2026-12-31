/********************************************************************
 * decbfstat.c - File status utility for Disk BASIC
 *
 * $Id$
 ********************************************************************/
#include <util.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cocotypes.h>
#include <decbpath.h>


static int do_fstat(char **argv, char *p);
static void print_loadm(decb_path_id path, u_int size);

/* Help message */
static char const *const helpMessage[] = {
	"Syntax: fstat {[<opts>]} {<file> [<...>]} {[<opts>]}\n",
	"Usage:  Display detailed information about a file.\n",
	"Options:\n",
	NULL
};


int decbfstat(int argc, char *argv[])
{
	char *p = NULL;
	int i;
	error_code first_error = 0;


	/* 1. Walk command line for options. */

	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			for (p = &argv[i][1]; *p != '\0'; p++)
			{
				switch (*p)
				{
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

			error_code ec = do_fstat(argv, p);
			if (ec != 0 && first_error == 0)
			{
				first_error = ec;
			}
			printf("\n");
		}
	}

	if (p == NULL)
	{
		show_help(helpMessage);
		return (0);
	}


	return first_error;
}


static int do_fstat(char **argv, char *p)
{
	error_code ec = 0;
	decb_path_id path;
	decb_dir_entry dentry;
	u_int curr_granule, size, remaining_bytes = 0;
	int sectors_in_last_granule;


	/* 1. Open a path to the device. */

	ec = _decb_open(&path, p, FAM_READ);

	if (ec != 0)
	{
		fprintf(stderr, "%s: error %d opening '%s'\n",
			argv[0], ec, p);
		return ec;
	}

	if (path->fat_ec != 0)
	{
		ec = path->fat_ec;

		fprintf(stderr, "%s: error %d reading the FAT of '%s'\n",
			argv[0], ec, p);

		_decb_close(path);

		return ec;
	}


	/* 2. Read the directory entry. */

	ec = _decb_readdir(path, &dentry);
	if (ec == 0)
	{
		printf("File Information for %s\n", p);
		printf("  File type          : ");

		switch (dentry.file_type)
		{
		case 0:
			printf("BASIC Program\n");
			break;

		case 1:
			printf("Data\n");
			break;

		case 2:
			printf("M/L Program\n");
			break;

		case 3:
			printf("Text Editor Source\n");
			break;

		default:
			printf("???\n");
			break;
		}

		printf("  Data type          : ");

		switch (dentry.ascii_flag)
		{
		case 0:
			printf("Binary\n");
			break;

		case 255:
			printf("ASCII\n");
			break;

		default:
			printf("???\n");
			break;
		}

		ec = _decb_gs_size(path, &size);
		if (ec != 0)
		{
			fprintf(stderr, "%s: error %d reading the size of '%s'\n",
				argv[0], ec, p);
			_decb_close(path);
			return ec;
		}

		printf("  File size          : %d bytes\n", size);

		printf("  First granule      : %d\n",
		       path->dir_entry.first_granule);

		printf("  Last sector        : %d bytes\n",
		       int2(path->dir_entry.last_sector_size));

		printf("  FAT chain          : ");

		curr_granule = dentry.first_granule;

		while (path->FAT[curr_granule] < 0xC0)
		{
			printf("[%d:2304] ", curr_granule);

			curr_granule = path->FAT[curr_granule];
		}

		sectors_in_last_granule =
			(path->FAT[curr_granule] & 0x3f) - 1;
		sectors_in_last_granule =
			sectors_in_last_granule <
			0 ? 0 : sectors_in_last_granule;

		remaining_bytes =
			(sectors_in_last_granule) * 256 +
			int2(path->dir_entry.last_sector_size);

		printf("[%d:%d] ", curr_granule, remaining_bytes);

		if (dentry.file_type == 2 && dentry.ascii_flag == 0)
		{
			print_loadm(path, size);
		}
	}


	{
		error_code close_ec = _decb_close(path);
		return ec != 0 ? ec : close_ec;
	}
}


#define LOADM_HEADER	5
/* The first byte of a symbol entry, as EDTASM keeps it in memory. */
#define SYMBOL_LENGTH		0x07	/* the name's length, 1 to 6 */
#define SYMBOL_MACRO		0x08	/* a macro's name */
#define SYMBOL_FORWARD		0x10	/* used before it was defined */
#define SYMBOL_REDEFINABLE	0x20	/* may be given a new value, as NARG is */
#define SYMBOL_MULTIPLE		0x40	/* defined twice with different values */
#define SYMBOL_DEFINED		0x80

static u_int be16(const u_char *p)
{
	return ((u_int)p[0] << 8) | p[1];
}


/* Print the extra bytes after the postamble as the symbol table EDTASM's /WS
   switch or ZBUG's PS command appends, if they are one.  EDTASM writes it as a block of type $01
   with the number of bytes after its header and an address of $0000, and the
   bytes are its symbol table as it has it in memory: each symbol as a byte of
   flags and the name's length, the name and its value, newest first, and a
   zero byte to end it.  Anything else, a name that isn't printable or a
   length that disagrees included, is only counted. */
static void print_symbol_table(const u_char *data, u_int count)
{
	u_int offset = LOADM_HEADER;
	int symbols = 0;

	if (count < LOADM_HEADER + 1 || data[0] != 0x01)
	{
		printf("\n  Extra bytes        : %u", count);
		return;
	}

	/* First check the whole table, so nothing is printed for one that isn't. */
	while (offset < count && data[offset] != 0)
	{
		u_int length = data[offset] & SYMBOL_LENGTH;
		u_int i;

		if (length == 0 || offset + 1 + length + 2 > count)
		{
			printf("\n  Extra bytes        : %u", count);
			return;
		}
		for (i = 0; i < length; i++)
		{
			if (!isprint(data[offset + 1 + i]))
			{
				printf("\n  Extra bytes        : %u", count);
				return;
			}
		}
		offset += 1 + length + 2;
		symbols++;
	}
	if (offset >= count || be16(&data[1]) != offset + 1 - LOADM_HEADER)
	{
		printf("\n  Extra bytes        : %u", count);
		return;
	}

	printf("\n  Symbol table       : %d symbol%s", symbols, symbols == 1 ? "" : "s");
	offset = LOADM_HEADER;
	while (data[offset] != 0)
	{
		u_char flags = data[offset];
		int length = flags & SYMBOL_LENGTH;
		u_int value = be16(&data[offset + 1 + length]);

		printf("\n    %-6.*s", length, (const char *)&data[offset + 1]);
		/* A macro's value is where EDTASM had its text in memory, which says
		   nothing about the program. */
		if (flags & SYMBOL_MACRO)
		{
			printf(" macro");
		}
		else
		{
			printf(" $%04X (%u)", value, value);
		}
		/* A forward reference is usual, and doesn't change what the value is. */
		if ((flags & SYMBOL_DEFINED) == 0)
		{
			printf(" undefined");
		}
		if (flags & SYMBOL_MULTIPLE)
		{
			printf(" multiply defined");
		}
		if (flags & SYMBOL_REDEFINABLE)
		{
			printf(" redefinable");
		}
		offset += 1 + length + 2;
	}
	offset++;
	if (offset < count)
	{
		printf("\n  Extra bytes        : %u", count - offset);
	}
}


/* Print the blocks of a LOADM file, its exec address and what follows it.
   Each line starts with its newline, as the FAT chain line has none. */
static void print_loadm(decb_path_id path, u_int size)
{
	u_char *data;
	u_int count = size;
	u_int offset = 0;
	int blocks = 0;

	if (size == 0)
	{
		return;
	}

	data = malloc(size);
	if (data == NULL)
	{
		return;
	}

	if (_decb_seek(path, 0, SEEK_SET) != 0 || _decb_read(path, data, &count) != 0 || count != size)
	{
		printf("\n  LOADM blocks       : Unreadable");
		free(data);
		return;
	}

	if (data[0] != 0x00)
	{
		printf("\n  LOADM blocks       : None");
		free(data);
		return;
	}

	printf("\n  LOADM blocks       :");
	for (;;)
	{
		u_int length, address;

		if (offset + LOADM_HEADER > count)
		{
			printf("\n  Truncated at       : $%04X (%u)", offset, offset);
			break;
		}

		length = be16(&data[offset + 1]);
		address = be16(&data[offset + 3]);

		if (data[offset] == 0x00)
		{
			blocks++;
			printf("\n    Block %-3d        : start $%04X (%u), length $%04X (%u)",
			       blocks, address, address, length, length);
			if (offset + LOADM_HEADER + length > count)
			{
				printf("\n  Truncated at       : $%04X (%u)", offset, offset);
				break;
			}
			offset += LOADM_HEADER + length;
		}
		else if (data[offset] == 0xFF)
		{
			printf("\n  Exec address       : $%04X (%u)", address, address);
			offset += LOADM_HEADER;
			if (offset < count)
			{
				print_symbol_table(&data[offset], count - offset);
			}
			break;
		}
		else
		{
			printf("\n  Unknown block type : $%02X at $%04X (%u)", data[offset], offset, offset);
			break;
		}
	}

	free(data);
}
