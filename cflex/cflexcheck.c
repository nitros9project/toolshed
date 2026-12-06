/********************************************************************
 * cflexcheck.c - Check the chains of a FLEX disk
 ********************************************************************/
#include <util.h>
#include <flexpath.h>

#include "cflex.h"


/* Help message */
static char const *const helpMessage[] = {
	"Syntax: check {[<opts>]} {<disk> [<...>]} {[<opts>]}\n",
	"Usage:  Checks the directory, files and free chain of an image.\n",
	"        Each sector must be in one chain, files must have the sectors\n",
	"        and record numbers their entries say, and the free chain must\n",
	"        agree with the SIR.  Nothing is changed.  An error on one disk\n",
	"        doesn't stop the others being checked.  The exit status is the\n",
	"        first error's, or else 2 if a problem was found.\n",
	"Options:\n",
	NULL
};


static const char *use_name(u_int use, const char *name)
{
	switch (use)
	{
	case FLEX_USE_DIRECTORY:
		return "the directory";
	case FLEX_USE_FREE:
		return "the free chain";
	default:
		return name;
	}
}

static void print_problem(const flex_check_problem *problem, void *context)
{
	const char *who = use_name(problem->use, problem->name);
	u_int track = problem->track, sector = problem->sector;

	(void)context;
	switch (problem->kind)
	{
	case FLEX_CHECK_OFF_DISK:
		printf("%s leads to track %u sector %u, which is not on the disk.\n", who, track, sector);
		break;
	case FLEX_CHECK_UNREADABLE:
		printf("%s: track %u sector %u can't be read (error %d).\n", who, track, sector, problem->error);
		break;
	case FLEX_CHECK_LOOP:
		printf("%s loops back to track %u sector %u.\n", who, track, sector);
		break;
	case FLEX_CHECK_SHARED:
		printf("%s and %s both have track %u sector %u.\n", who,
		       use_name(problem->other_use, problem->other_name), track, sector);
		break;
	case FLEX_CHECK_SHORT:
		if (problem->use == FLEX_USE_FREE)
		{
			printf("The free chain ends at track %u sector %u after %u sectors, before the last free sector.\n",
			       track, sector, problem->found);
		}
		else
		{
			printf("%s has %u sectors, not %u.\n", who, problem->found, problem->expected);
		}
		break;
	case FLEX_CHECK_LONG:
		printf("%s: the last of its %u sectors links on to track %u sector %u.\n", who, problem->expected,
		       track, sector);
		break;
	case FLEX_CHECK_END:
		printf("%s ends at track %u sector %u, not where its entry says.\n", who, track, sector);
		break;
	case FLEX_CHECK_RECORD:
		printf("%s: track %u sector %u is record %u, not %u.\n", who, track, sector, problem->found,
		       problem->expected);
		break;
	case FLEX_CHECK_MAP:
		printf("%s: its map has %u data sectors, not %u.\n", who, problem->found, problem->expected);
		break;
	case FLEX_CHECK_FREE_COUNT:
		printf("The free chain has %u sectors, not %u as the SIR says.\n", problem->found, problem->expected);
		break;
	case FLEX_CHECK_LOST:
		printf("%u sector%s from track %u sector %u %s in no chain.\n", problem->found,
		       problem->found == 1 ? "" : "s", track, sector, problem->found == 1 ? "is" : "are");
		break;
	}
}

static error_code do_check(char *disk, u_int *problems)
{
	char pathlist[1024];
	error_code ec = cflex_disk_pathlist(disk, pathlist, sizeof(pathlist));

	if (ec == 0)
	{
		ec = _flex_check(pathlist, print_problem, NULL, problems);
	}
	if (ec == 0)
	{
		if (*problems == 0)
		{
			printf("%s: no problems found.\n", disk);
		}
		else
		{
			printf("%s: %u problem%s found.\n", disk, *problems, *problems == 1 ? "" : "s");
		}
	}
	return ec;
}


int cflexcheck(int argc, char *argv[])
{
	error_code ec = 0, first_error = 0;
	char *p = NULL;
	int found = 0;
	int i;

	/* walk command line for options */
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
					return (0);

				default:
					fprintf(stderr, "%s: unknown option '%c'\n", argv[0], *p);
					return (CFLEX_USAGE_ERROR);
				}
			}
		}
	}

	/* walk command line for pathnames */
	p = NULL;
	for (i = 1; i < argc; i++)
	{
		u_int problems = 0;

		if (argv[i][0] == '-')
		{
			continue;
		}

		p = argv[i];
		ec = do_check(p, &problems);
		if (ec != 0)
		{
			fprintf(stderr, "%s: error %d checking '%s'\n", argv[0], ec, p);
			if (first_error == 0)
			{
				first_error = ec;
			}
		}
		if (problems != 0)
		{
			found = 1;
		}
	}

	if (p == NULL)
	{
		show_help(helpMessage);
	}

	if (first_error != 0)
	{
		return (first_error);
	}
	return (found ? CFLEX_CHECK_PROBLEMS : 0);
}
