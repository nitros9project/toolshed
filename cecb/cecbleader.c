/********************************************************************
 * cecbleader.c - WAV leader anaylizer
 *
 * $Id$
 ********************************************************************/
#include <limits.h>
#include <math.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "util.h"
#include "cocotypes.h"
#include "cecbpath.h"

#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define MIN(a,b) ((a) < (b) ? (a) : (b))

/* Length of the windows the leader's RMS level is taken over */
#define LEVEL_WINDOW_SECONDS	0.02

static int do_leader(char **argv, char *p);
static void print_level(cecb_path_id path, long start_block, long end_block);
static void print_stats(cecb_path_id path, long start_block, long count, long high_sum, long low_sum, long high_max, long high_min, long low_max, long low_min);


/* Help Message */
static char const *const helpMessage[] = {
	"Syntax: leader <wave file>\n",
	"Usage:  Analyze and provide statistics on leaders found in WAV files,\n",
	"        including their frequencies and signal levels in dBFS.\n",
	"Options:\n",
	NULL
};

int cecbleader(int argc, char *argv[])
{
	error_code ec = 0;
	char *p = NULL;
	int i;


	if (argv[1] == NULL)
	{
		show_help(helpMessage);

		return 0;
	}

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

		ec = do_leader(argv, p);

		if (ec != 0)
		{
			fprintf(stderr, "%s: error %d opening '%s'\n",
				argv[0], ec, p);

			return ec;
		}
	}

	return 0;
}

static int do_leader(char **argv, char *p)
{
	error_code ec = 0;
	cecb_path_id path;
	long wave1, wave2;
	long low_sum, high_sum, count, start_block;
	long low_min, low_max, high_min, high_max;
	double ratio;

	ec = _cecb_open(&path, p, FAM_READ | FAM_RAW);

	if (ec == 0 && path->israw == 1)
	{
		low_sum = 0;
		high_sum = 0;
		count = 0;
		start_block = 0;
		low_max = 0;
		low_min = LONG_MAX;
		high_max = 0;
		high_min = LONG_MAX;

		printf( "\nLeader analysis of %s.\n", p);
		printf( "Find and report blocks of alternating frequencies.\n");
		printf( "Target ratio: %.3f (%.3f - %.3f)\n", cecb_ratio, path->wav_ratio_low, path->wav_ratio_high);
		printf( "Dead zone: %g\n\n", cecb_zero_adjust);
	
		if(path->tape_type == WAV)
		{
			/* preload 5 zero crossings */
			position_tape(path, path->play_at);
			path->wav_crossings[4] = next_zero_crossing(path);
			path->wav_crossings[3] = next_zero_crossing(path);
			path->wav_crossings[2] = next_zero_crossing(path);
			path->wav_crossings[1] = next_zero_crossing(path);
			path->wav_crossings[0] = next_zero_crossing(path);

			while(path->wav_current_sample < path->wav_total_samples)
			{
				wave1 = path->wav_crossings[2] - path->wav_crossings[4];
				wave2 = path->wav_crossings[0] - path->wav_crossings[2];
			
				ratio = (float)wave1 / wave2;
				
				if (ratio>path->wav_ratio_low && ratio<path->wav_ratio_high)
				{
					low_sum += wave1;
					low_max = MAX(wave1, low_max);
					low_min = MIN(wave1, low_min);
					high_sum += wave2;
					high_max = MAX(wave2, high_max);
					high_min = MIN(wave2, high_min);
					count += 1;

					path->wav_crossings[4] = path->wav_crossings[0];
					path->wav_crossings[3] = next_zero_crossing(path);
					path->wav_crossings[2] = next_zero_crossing(path);
					path->wav_crossings[1] = next_zero_crossing(path);
					path->wav_crossings[0] = next_zero_crossing(path);
				}
				else
				{
					if(count>20)
					{
						print_stats(path, start_block, count, high_sum, low_sum, high_max, high_min, low_max, low_min);
					}
					
					low_sum = 0;
					high_sum = 0;
					count = 0;
					low_max = 0;
					low_min = LONG_MAX;
					high_max = 0;
					high_min = LONG_MAX;
				
					path->wav_crossings[4] = path->wav_crossings[3];
					path->wav_crossings[3] = path->wav_crossings[2];
					path->wav_crossings[2] = path->wav_crossings[1];
					path->wav_crossings[1] = path->wav_crossings[0];
					path->wav_crossings[0] = next_zero_crossing(path);
					
					start_block = path->wav_crossings[4];
				}
			}
		}
		else
		{
			printf("File: %s, not a WAV file\n\n", p);
		}

		if(count>20)
		{
			print_stats(path, start_block, count, high_sum, low_sum, high_max, high_min, low_max, low_min);
		}

		ec = _cecb_close(path);
	}

	return ec;
}

/* Longer waves are lower frequencies, so a wave's max is its min frequency. */
static void print_stats(cecb_path_id path, long start_block, long count, long high_sum, long low_sum, long high_max, long high_min, long low_max, long low_min)
{
	long end_block = MIN(path->wav_crossings[0], path->wav_total_samples);

	double rate = path->wav_sample_rate;
	double high_average = (double) high_sum / count, low_average = (double) low_sum / count;

	/* One sample is 1/rate seconds, so four places (0.1 ms) is all a
	   block length can claim at the usual rates. */
	printf( "Block length %.4f seconds (%ld-%ld)\n", (end_block - start_block) / rate, start_block, end_block );
	printf( "Zero crossing count: %ld\n", count);
	printf( "Average ratio: %.3f\n", low_average / high_average);
	/* A single wave is a whole number of samples long, so its length in
	   samples shows how coarse its frequency is. */
	printf( "High frequency average: %.1f Hz, ", rate / high_average);
	printf( "max: %.1f Hz (%ld samples), min: %.1f Hz (%ld samples)\n", rate / high_min, high_min, rate / high_max, high_max);
	printf( "Low frequency average: %.1f Hz, ", rate / low_average);
	printf( "max: %.1f Hz (%ld samples), min: %.1f Hz (%ld samples)\n", rate / low_min, low_min, rate / low_max, low_max);
	print_level(path, start_block, end_block);
	printf( "\n");
}

/* Print a level in dB. Windows prints infinity its own way, so silence
   is spelled out. */
static void print_db(const char *before, double db, const char *after)
{
	if (isinf(db))
		printf("%s-inf dB%s", before, after);
	else if (db > -0.05 && db < 0.05)
		printf("%s0.0 dB%s", before, after);	/* not -0.0 */
	else
		printf("%s%.1f dB%s", before, db, after);
}

static void print_level(cecb_path_id path, long start_block, long end_block)
{
	cecb_wav_level level;
	double peak, peak_db, rms_db;

	if (_cecb_wav_level(path, start_block, end_block, LEVEL_WINDOW_SECONDS, &level) != 0)
	{
		printf( "Level: not measured\n");
		return;
	}

	peak = MAX(level.peak_positive, -level.peak_negative);
	peak_db = _cecb_level_db(peak);
	rms_db = _cecb_level_db(level.rms);

	print_db("Peak level: ", peak_db, "FS");
	print_db(" (positive ", _cecb_level_db(level.peak_positive), "FS");
	print_db(", negative ", _cecb_level_db(level.peak_negative), "FS)\n");
	print_db("RMS level: ", rms_db, "FS");
	if (isinf(rms_db) || isinf(peak_db))
		printf(", crest factor: none\n");
	else
		print_db(", crest factor: ", peak_db - rms_db, "\n");
	print_db("RMS range: ", _cecb_level_db(level.window_rms_min), "FS");
	print_db(" to ", _cecb_level_db(level.window_rms_max), "FS");
	printf(" over %ld window%s of %.0f ms\n", level.window_count,
	       level.window_count == 1 ? "" : "s", LEVEL_WINDOW_SECONDS * 1000);
	printf( "DC offset: %+.2f%% of full scale\n", level.dc_offset * 100.0);
	printf( "Clipped samples: %ld of %ld\n", level.clipped, level.sample_count);
}
