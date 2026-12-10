/********************************************************************
 * decb.c - Disk BASIC Tools Executive
 *
 * $Id$
 ********************************************************************/
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <toolshed.h>

#include "util.h"


static void show_decb_help(char const *const *helpMessage);
static int do_command(int argc, char **argv);

/* Help message */
static char const *const helpMessage[] = {
	"decb from Toolshed " TOOLSHED_VERSION "\n",
	"Syntax: decb {[<opts>]} <command> {[<opts>]}\n",
	"Usage:  Disk BASIC File Tools Executive\n",
	"Executive Options:\n",
	"   -g<num>  Granule count in FAT (used when writing)\n",
	"                  68: 35 track disk (default)\n",
	"                  78: 40 track disk\n",
	"                 156: 80 track disk\n",
	"             1 to 192 are accepted\n",
	NULL
};


struct cmdtbl
{
	int (*func)(int, char **);
	char *keyword;
	char *shortcode;
	char *synopsis;
};


static struct cmdtbl table[] = {
	{decbattr, "attr", "at", "Display or modify file attributes."},
	{decbbinbust, "binbust", "bb", "Strip headers and trailers from DECB binaries."},
	{decbcopy, "copy", "cp", "Copy files between images and native files."},
	{decbdir, "dir", "dr", "List the contents of a directory."},
	{decbdsave, "dsave", "ds", "Copy the contents of a directory or device."},
	{decbdskini, "dskini", "di", "Create and initialize a disk image."},
	{cocodump, "dump", "du", "Display a hexadecimal dump of a file."},
	{decbfree, "free", "fr", "Display free space on a disk image."},
	{decbfstat, "fstat", "fs", "Display detailed file information."},
	{decbhdbconv, "hdbconv", "hc", "Convert disk images for HDB-DOS."},
	{cocoinfo, "info", "in", "Report disk image format and track layout."},
	{decbkill, "kill", "ki", "Delete files."},
	{decblist, "list", "li", "Display text or a tokenized BASIC program."},
	{decbrename, "rename", "mv", "Rename a file."},
	{decbreveal, "reveal", "rv", "Explain what occupies a disk sector or byte."},
	{NULL, NULL, NULL, NULL}
};


int main(int argc, char *argv[])
{
	error_code ec = 0;
	int i;
	char *p, *command = NULL;

	/* walk command line for options */
	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			for (p = &argv[i][1]; *p != '\0'; p++)
			{
				switch (*p)
				{
				case 'g':
					/* A FAT entry from 0xC0 up marks a file's last
					   granule, so granules are numbered 0 to 191. */
					decb_granule_count = atoi(p + 1);
					if (decb_granule_count < 1 || decb_granule_count > 192)
					{
						fprintf(stderr, "decb: -g wants a granule count from 1 to 192\n");
						return (EOS_IA);
					}
					while (*(p + 1) != '\0') p++;
					break;
				
				case 'h':
				case '?':
					show_decb_help(helpMessage);
					return (0);

				default:
					fprintf(stderr, "decb: unknown option '%c'\n", *p);
					return (EOS_IA);
				}
			}
		}
		else
		{
			command = argv[i];
			break;
		}

	}

	if (command == NULL)
	{
		show_decb_help(helpMessage);
	}
	else
	{
		ec = do_command(argc - i, &argv[i]);
	}

	/* info reports its own errors; -s uses nonzero statuses for filesystems. */
	if (ec != 0 && strcmp(command, "info") != 0 && strcmp(command, "in") != 0)
	{
		fprintf(stderr, "Error: %d - %s\n", ec, TSReportError(ec));
	}

	/* An exit status keeps only the low 8 bits, so a code past 255, or
	   below 0, would turn into another code, or into 0 and success. */
	if (ec < 0 || ec > 255)
	{
		return (1);
	}

	return (ec);
}


static int do_command(int argc, char **argv)
{
	struct cmdtbl *x;

	for (x = table; x->func != NULL; x++)
	{
		if (strcmp(argv[0], x->keyword) == 0 || strcmp(argv[0], x->shortcode) == 0)
		{
			return (x->func(argc, argv));
		}
	}

	fprintf(stderr, "decb: unknown command '%s'\n", argv[0]);

	return (1);
}


static void show_decb_help(char const *const *helpMessage)
{
	char const *const *p = helpMessage;
	struct cmdtbl *ptr = table;

	while (*p)
	{
		fputs(*(p++), stderr);
	}

	printf("\nCommands:\n");

	while (ptr->keyword != NULL)
	{
		printf("     %-9s (%s)  %s\n", ptr->keyword, ptr->shortcode, ptr->synopsis);
		ptr++;
	}

	return;
}
