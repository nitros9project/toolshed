/********************************************************************
 * cecbscore.c - grade a WAV capture by how surely a CoCo would load it
 *
 * Each file on the recording is read by a model of Color BASIC's own
 * cassette read routines (libcecbrom.c), from several start points, as
 * loads on a real CoCo start at different places in a leader. The score
 * comes from how often it reads and how close its bits came to flipping.
 ********************************************************************/
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"
#include "cocotypes.h"
#include "cecbpath.h"
#include "cecbrom.h"

#define STARTS		16	/* start points, 5 ms apart in all */
#define MAX_FILES	256

/* The input comparator, by default: the levels that fit every load of
   real captures on a CoCo 1, each played as recorded through a Mac's
   headphone jack at volume -10.8 dB. A different playback chain or
   volume moves them; -T and -H change them. */
#define COMP_UP_DBFS	-23.0
#define COMP_DOWN_DBFS	-35.0
#define COMP_SPLIT_DB	12.0	/* the negative level below the positive */

static int verbose;
static int comp_off;
static int comp_given;
static double comp_up_dbfs = COMP_UP_DBFS, comp_down_dbfs = COMP_DOWN_DBFS;
static int comp_down_pos;	/* -T up,+down: low below +down, not -down */
static double headroom_db;	/* -H: 0 means use the absolute levels */
static double coupling_ms = 20;

/* -P: one of the machines measured, and the playback its levels belong to:
   files played through a Mac's headphone jack at this volume. */
static const char *preset_label;
static double preset_volume;
#define WINDOW_LO	-24	/* the playback window scan, dB from as recorded */
#define WINDOW_HI	12

static char const *const helpMessage[] = {
	"Syntax: score {[<opts>]} <wave file> {[<opts>]}\n",
	"Usage:  Grade a WAV capture by how surely a CoCo would load it.\n",
	"Options:\n",
	"     -T<up>,<down> = The CoCo's input switches high above +up dBFS and\n",
	"                     low below -down dBFS. Default: -23,-35\n",
	"     -T<up>,+<down> = The same, but low below +down dBFS: both levels\n",
	"                     on positive swings.\n",
	"     -Tnone        = Switch at every zero crossing.\n",
	"     -H<dB>        = Instead, put the positive level this far under\n",
	"                     each file's typical half cycle peak.\n",
	"     -C<ms>        = Input coupling time constant. Default: 20\n",
	"     -P<machine>   = coco1 or coco2: the input levels measured on one\n",
	"                     of each, and the levels at which each file reads.\n",
	"     -v            = List every block.\n",
	"\n",
	"     A value can also be the next argument, as in -T -23,-35.\n",
	NULL
};

typedef struct
{
	char name[9];
	int type;		/* file type from the header, -1 unknown */
	int good;		/* start points that read it whole */
	int any_block;		/* any block with a good checksum */
	long bits;
	double worst, worst1, worst0, p01;	/* bit margins, us */
	long near;
	double typical_db;	/* typical half cycle peak, dBFS */
	double up_db, down_db;	/* comparator levels used; 0: none */
	long clipped;
	double score;
	const char *why;
	/* With -P: the gains, dB from as recorded, at which it reads */
	int win_scanned, win_n;
	int win_lo[8], win_hi[8];
} file_score;

static int do_score(char *file);

int cecbscore(int argc, char *argv[])
{
	error_code ec = 0;
	char *p, *value;
	int i, files = 0;

	if (argv[1] == NULL)
	{
		show_help(helpMessage);
		return 0;
	}

	/* walk command line for options */
	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] != '-')
			continue;
		for (p = &argv[i][1]; *p != '\0'; p++)
		{
			switch (*p)
			{
			case '?':
			case 'h':
				show_help(helpMessage);
				return 0;

			case 'v':
				verbose = 1;
				break;

			case 'T':
			case 'H':
			case 'C':
			case 'P':
				/* The value follows, or is the next argument. */
				value = p + 1;
				if (*value == '\0')
				{
					if (i + 1 >= argc)
					{
						fprintf(stderr, "%s: -%c needs a value\n", argv[0], *p);
						return EOS_IA;
					}
					value = argv[++i];
				}
				if (*p == 'T')
				{
					if (strcmp(value, "none") == 0)
						comp_off = 1;
					else
					{
						char *end;
						const char *d;

						comp_up_dbfs = strtod(value, &end);
						if (end == value || *end != ',')
						{
							fprintf(stderr, "%s: -T needs up,down in dBFS, or none\n", argv[0]);
							return EOS_IA;
						}
						d = end + 1;
						comp_down_pos = *d == '+';
						d += comp_down_pos;
						comp_down_dbfs = strtod(d, &end);
						if (end == d || *end != '\0')
						{
							fprintf(stderr, "%s: -T needs up,down in dBFS, or none\n", argv[0]);
							return EOS_IA;
						}
					}
					comp_given = 1;
				}
				else if (*p == 'H')
					headroom_db = strtod(value, NULL);
				else if (*p == 'P')
				{
					if (strcmp(value, "coco1") == 0)
					{
						preset_label = "CoCo 1";
						preset_volume = -10.8;
					}
					else if (strcmp(value, "coco2") == 0)
					{
						preset_label = "CoCo 2";
						preset_volume = -10.8;
					}
					else
					{
						fprintf(stderr, "%s: -P takes coco1 or coco2\n", argv[0]);
						return EOS_IA;
					}
				}
				else
					coupling_ms = strtod(value, NULL);
				p = value + strlen(value) - 1;	/* the value is used up */
				break;

			default:
				fprintf(stderr, "%s: unknown option '%c'\n", argv[0], *p);
				return EOS_IA;
			}
		}
	}

	/* A preset sets the levels that -T didn't. */
	if (preset_label != NULL && !comp_given && headroom_db <= 0)
	{
		if (strcmp(preset_label, "CoCo 2") == 0)
		{
			/* Its input goes high above a positive level and low again
			   below a lower positive level, so the high half cycles of
			   quiet audio shrink. */
			comp_up_dbfs = -26;
			comp_down_dbfs = -30;
			comp_down_pos = 1;
		}
		else
		{
			comp_up_dbfs = COMP_UP_DBFS;
			comp_down_dbfs = COMP_DOWN_DBFS;
		}
	}

	/* walk command line for files */
	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			/* skip an option's value given as the next argument */
			char last = argv[i][strlen(argv[i]) - 1];

			if ((last == 'T' || last == 'H' || last == 'C' || last == 'P') && i + 1 < argc)
				i++;
			continue;
		}
		ec = do_score(argv[i]);
		files++;
		if (ec != 0)
			return ec;
	}
	if (files == 0)
		show_help(helpMessage);

	return 0;
}

static int cmp_double(const void *a, const void *b)
{
	double x = *(const double *)a, y = *(const double *)b;

	return x < y ? -1 : x > y;
}

/* The typical half cycle peak: the median of the half cycles' peaks,
   leaving out ones under a twentieth of the loudest (silence, noise). */
static double typical_peak(const float *s, size_t frames)
{
	double *pk, *np, top = 0, cur = 0, med;
	size_t n = 0, i, cap = 4096, keep = 0;
	int sgn = 0, ns;

	pk = malloc(cap * sizeof *pk);
	if (pk == NULL)
		return 0;
	for (i = 0; i < frames; i++)
	{
		ns = s[i] >= 0 ? 1 : -1;
		if (ns != sgn && sgn != 0)
		{
			if (n == cap)
			{
				np = realloc(pk, (cap *= 2) * sizeof *pk);
				if (np == NULL)
					break;
				pk = np;
			}
			pk[n++] = cur;
			if (cur > top)
				top = cur;
			cur = 0;
		}
		sgn = ns;
		if (fabs(s[i]) > cur)
			cur = fabs(s[i]);
	}
	for (i = 0; i < n; i++)
		if (pk[i] >= top / 20)
			pk[keep++] = pk[i];
	if (keep == 0)
	{
		free(pk);
		return 0;
	}
	qsort(pk, keep, sizeof *pk, cmp_double);
	med = pk[keep / 2];
	free(pk);
	return med;
}

static double to_db(double v)
{
	return v > 0 ? 20 * log10(v) : -200;
}

/* Did the ROM read a whole file: a header, every checksum good, ending on
   an empty end block? */
static int read_whole(const cecb_rom_result *r)
{
	int i, header = 0, ended = 0;

	for (i = 0; i < r->nblocks; i++)
	{
		const cecb_rom_block *b = &r->blocks[i];

		if (b->err != 0)
			return 0;
		if (b->type == 0)
			header = 1;
		if (b->type == 0xFF && b->len == 0)
			ended = 1;
	}
	return header && ended;
}

/* The provisional score. Each factor gives a ceiling; the lowest wins:
   - reads: under STARTS of STARTS start points, at most 49, in proportion;
   - bit timing: the worst bit's margin m, in polls: 50 + 40 * m / 3, so a
     real CoCo 1 recorded directly (about 3 polls) scores about 90 and
     ideal audio (4.8 polls) 100;
   - clipping: at most 95 if any sample clips (it doesn't stop a CoCo, but
     it means the level was set too high). */
static void rate(file_score *f, double poll)
{
	double limit;

	f->score = 100;
	f->why = "nothing";
	if (f->good < STARTS)
	{
		limit = 49.0 * f->good / STARTS;
		if (limit < f->score)
		{
			f->score = limit;
			f->why = f->good ? "decoding: reads from only some starts"
					 : "decoding: it doesn't read";
		}
	}
	if (f->good > 0)
	{
		limit = 50 + 40 * (f->worst / poll) / 3;
		if (limit < f->score)
		{
			f->score = limit;
			f->why = f->worst1 < f->worst0
				 ? "bit timing: 1 bits near the split (slow)"
				 : "bit timing: 0 bits near the split (fast)";
		}
	}
	if (f->clipped > 0 && f->score > 95)
	{
		f->score = 95;
		f->why = "clipping";
	}
}

/* The model's options. typical_db is the audio's typical half cycle peak,
   for -H; off switches at every zero crossing. *up_db and *down_db get the
   comparator levels used (0: none). */
static void model_options(cecb_rom_options *o, double typical_db, int off,
			  double *up_db, double *down_db)
{
	_cecb_rom_default_options(o);
	o->coupling_s = coupling_ms / 1000;
	*up_db = *down_db = 0;
	if (off)
		return;
	if (headroom_db > 0 && !comp_given)
	{
		*up_db = typical_db - headroom_db;
		*down_db = *up_db - COMP_SPLIT_DB;
	}
	else
	{
		*up_db = comp_up_dbfs;
		*down_db = comp_down_dbfs;
	}
	o->threshold_up = pow(10, *up_db / 20);
	o->threshold_down = pow(10, *down_db / 20);
	if (comp_down_pos && !(headroom_db > 0 && !comp_given))
		o->threshold_down = -o->threshold_down;
}

/* The comparator's levels as text. */
static void levels_text(double up_db, double down_db, char *buf, size_t len)
{
	if (comp_down_pos && !(headroom_db > 0 && !comp_given))
		snprintf(buf, len, "high above %.1f dBFS and low below +(%.1f dBFS), both on positive swings",
			 up_db, down_db);
	else
		snprintf(buf, len, "at %.1f dBFS on positive swings and %.1f dBFS on negative ones",
			 up_db, down_db);
}

/* With -P: the gains, in dB from as recorded, at which the model reads
   the file, turning it down and up in 1 dB steps and reading from two
   start points at each. */
static void scan_window(const float *s, size_t frames, double rate_hz, int off,
			file_score *f, cecb_rom_result *r)
{
	static const double starts[] = { 0, 0.0023 };
	cecb_rom_options o;
	double gain, up, down;
	float *tmp;
	size_t i;
	int g, k, ok, in = 0;

	f->win_scanned = 1;
	f->win_n = 0;
	tmp = malloc((frames ? frames : 1) * sizeof *tmp);
	if (tmp == NULL)
		return;
	for (g = WINDOW_LO; g <= WINDOW_HI; g++)
	{
		gain = pow(10, g / 20.0);
		for (i = 0; i < frames; i++)
			tmp[i] = (float)(s[i] * gain);
		model_options(&o, f->typical_db + g, off, &up, &down);
		ok = 1;
		for (k = 0; ok && k < 2; k++)
		{
			o.start_s = starts[k];
			ok = _cecb_rom_decode(tmp, frames, rate_hz, &o, r) == 0 && read_whole(r);
		}
		if (ok && !in && f->win_n < 8)
		{
			f->win_lo[f->win_n] = f->win_hi[f->win_n] = g;
			f->win_n++;
			in = 1;
		}
		else if (ok && in)
			f->win_hi[f->win_n - 1] = g;
		else
			in = 0;
	}
	free(tmp);
}

/* The window as text, like "-6..+3, +8..+12"; an end at the scan's limit
   is open. */
static void window_text(const file_score *f, char *buf, size_t len)
{
	size_t n = 0;
	int i;

	if (f->win_n == 0)
	{
		snprintf(buf, len, "none");
		return;
	}
	buf[0] = '\0';
	for (i = 0; i < f->win_n && n < len; i++)
	{
		char lo[8], hi[8];

		snprintf(lo, sizeof lo, f->win_lo[i] == WINDOW_LO ? "<=%+d" : "%+d", f->win_lo[i]);
		snprintf(hi, sizeof hi, f->win_hi[i] == WINDOW_HI ? ">=%+d" : "%+d", f->win_hi[i]);
		n += (size_t)snprintf(buf + n, len - n, "%s%s..%s", i ? ", " : "", lo, hi);
	}
}

static void print_window(const file_score *f)
{
	char wt[96];

	if (!f->win_scanned)
		return;
	if (f->win_n == 0)
	{
		printf("On the %s (played through a Mac's headphone jack at volume %.1f dB), it doesn't\n"
		       "read at any level scanned (%+d to %+d dB from as recorded).\n",
		       preset_label, preset_volume, WINDOW_LO, WINDOW_HI);
		return;
	}
	window_text(f, wt, sizeof wt);
	printf("On the %s (played through a Mac's headphone jack at volume %.1f dB), it reads\n"
	       "when played at %s dB from as recorded (scanned %+d to %+d dB).\n",
	       preset_label, preset_volume, wt, WINDOW_LO, WINDOW_HI);
}

/* Run the model on one file's stretch of audio from every start point.
   *shown gets the first start that failed, or else the first. */
static void score_file(const float *s, size_t frames, double rate_hz, int off,
		       file_score *f, cecb_rom_result *r, cecb_rom_result *shown,
		       int *shown_k)
{
	cecb_rom_options o;
	size_t i;
	int k, j, ok;

	memset(f, 0, sizeof *f);
	f->type = -1;
	f->worst = f->worst1 = f->worst0 = f->p01 = 1e9;
	f->typical_db = to_db(typical_peak(s, frames));
	model_options(&o, f->typical_db, off, &f->up_db, &f->down_db);
	for (i = 0; i < frames; i++)
		if (fabs(s[i]) >= 0.999)
			f->clipped++;

	*shown_k = -1;
	for (k = 0; k < STARTS; k++)
	{
		o.start_s = k * 0.005 / STARTS;
		if (_cecb_rom_decode(s, frames, rate_hz, &o, r) != 0)
			break;
		ok = read_whole(r);
		for (j = 0; j < r->nblocks; j++)
		{
			if (r->blocks[j].err == 0)
				f->any_block = 1;
			if (f->name[0] == '\0' && r->blocks[j].type == 0 &&
			    r->blocks[j].err == 0 && r->blocks[j].len == 15)
			{
				memcpy(f->name, r->blocks[j].data, 8);
				f->type = r->blocks[j].data[8];
			}
		}
		if (ok)
		{
			f->good++;
			if (r->min_margin_us < f->worst)
				f->worst = r->min_margin_us;
			if (r->min_margin1_us < f->worst1)
				f->worst1 = r->min_margin1_us;
			if (r->min_margin0_us < f->worst0)
				f->worst0 = r->min_margin0_us;
			if (r->p01_margin_us < f->p01)
				f->p01 = r->p01_margin_us;
			if (r->near_bits > f->near)
				f->near = r->near_bits;
			f->bits = r->bits;
		}
		if (*shown_k < 0 || (!ok && f->good == k))
		{
			memcpy(shown, r, sizeof *r);
			*shown_k = k;
		}
	}
	rate(f, _cecb_rom_poll_us(&o));
}

static void print_detail(const char *file, const file_score *f,
			 const cecb_rom_result *shown, int shown_k, double poll)
{
	int i, listed = 0;

	printf("%s, as a CoCo's ROM would read it (start %d of %d):\n", file,
	       shown_k + 1, STARTS);
	for (i = 0; i < shown->nblocks; i++)
	{
		const cecb_rom_block *b = &shown->blocks[i];
		const char *what = b->type == 0 ? "header" : b->type == 1 ? "data"
				   : b->type == 0xFF ? "end" : "?";

		if (b->err == 0 && !verbose && shown->nblocks > 20)
			continue;
		printf("  block %2d: %-6s type $%02X, %3u bytes, worst bit %6.1f us  %s\n",
		       i, what, b->type, b->len, b->min_margin_us,
		       b->err ? "checksum error" : "ok");
		listed++;
	}
	if (listed < shown->nblocks)
		printf("  (%d blocks; only those with errors are listed, -v lists all)\n",
		       shown->nblocks);
	if (f->name[0] != '\0')
		printf("  File: %.8s, type %d.\n", f->name, f->type);

	printf("\nRead correctly from %d of %d start points", f->good, STARTS);
	if (f->up_db != 0)
	{
		char lt[128];

		levels_text(f->up_db, f->down_db, lt, sizeof lt);
		printf(", with the input switching %s", lt);
	}
	printf(".\n");
	if (f->good > 0)
	{
		printf("Bit timing margin (how far each bit's edge was from the poll that splits\n"
		       "a 1 from a 0; one poll is %.1f us):\n", poll);
		printf("  %ld bits a read: worst %.1f us (%.2f polls), 0.1%% %.1f us; up to %ld within a poll of flipping.\n",
		       f->bits, f->worst, f->worst / poll, f->p01, f->near);
		printf("  worst 1 bit %.1f us, worst 0 bit %.1f us%s\n", f->worst1,
		       f->worst0, f->worst >= 3 * poll ? ""
		       : f->worst1 < f->worst0 ? " (the signal runs slow)"
					       : " (the signal runs fast)");
	}
	printf("Typical half cycle peak: %.1f dBFS", f->typical_db);
	if (f->clipped > 0)
		printf("; %ld samples clipped", f->clipped);
	printf(".\n");
	printf("\nScore: %.0f (provisional; limited by %s).\n", f->score, f->why);
}

static int do_score(char *file)
{
	cecb_rom_options o;
	cecb_rom_result *r, *shown;
	file_score *files, plain;
	double rate_hz, poll, seg_a[MAX_FILES], seg_b[MAX_FILES], prev_end = 0;
	float *s;
	size_t frames, a, b;
	char err[160];
	int i, nfiles = 0, shown_k, worst_i = -1, nfull = 0, in_file = 0;

	s = _cecb_rom_read_wav(file, &frames, &rate_hz, err, sizeof err);
	if (s == NULL)
	{
		fprintf(stderr, "cecb: %s: %s\n", file, err);
		return EOS_PNNF;
	}
	r = malloc(sizeof *r);
	shown = malloc(sizeof *shown);
	files = calloc(MAX_FILES, sizeof *files);
	if (r == NULL || shown == NULL || files == NULL)
	{
		free(s);
		free(r);
		free(shown);
		free(files);
		return EOS_OM;
	}
	_cecb_rom_default_options(&o);
	poll = _cecb_rom_poll_us(&o);

	/* Where are the files? Read through, as far as the audio goes. A
	   real header (15 bytes, type 0-3, ASCII flag 0 or $FF) starts one;
	   the first end block after it ends it. */
	o.all_files = 1;
	o.coupling_s = coupling_ms / 1000;
	if (_cecb_rom_decode(s, frames, rate_hz, &o, r) == 0)
	{
		for (i = 0; i < r->nblocks && nfiles < MAX_FILES; i++)
		{
			const cecb_rom_block *bk = &r->blocks[i];

			if (bk->type == 0 && bk->err == 0 && bk->len == 15 &&
			    bk->data[8] <= 3 && (bk->data[9] == 0 || bk->data[9] == 0xFF))
			{
				in_file = 1;
				continue;
			}
			if (in_file && (bk->type & 0x80))
			{
				seg_a[nfiles] = prev_end;
				seg_b[nfiles] = bk->end_s + 0.3;
				prev_end = bk->end_s;
				nfiles++;
				in_file = 0;
			}
		}
	}
	if (nfiles <= 1)
	{
		nfiles = 1;
		seg_a[0] = 0;
		seg_b[0] = (double)frames / rate_hz;
	}

	for (i = 0; i < nfiles; i++)
	{
		a = (size_t)(seg_a[i] * rate_hz);
		b = (size_t)(seg_b[i] * rate_hz);
		if (b > frames)
			b = frames;
		score_file(s + a, b - a, rate_hz, comp_off, &files[i], r, shown, &shown_k);
		if (preset_label != NULL)
			scan_window(s + a, b - a, rate_hz, comp_off, &files[i], r);
		if (files[i].good == STARTS)
			nfull++;
		if (worst_i < 0 || files[i].score < files[worst_i].score)
			worst_i = i;
		if (nfiles > 1)
			continue;

		/* One file. If nothing read, is there no CoCo data, or is it too
		   quiet to switch the input? */
		if (files[i].good == 0 && !files[i].any_block && !comp_off)
		{
			score_file(s + a, b - a, rate_hz, 1, &plain, r, shown, &shown_k);
			if (plain.any_block)
			{
				printf("%s: too quiet. Its half cycles mostly don't reach the input's\n"
				       "switching level of %.1f dBFS, so a CoCo reads nothing. Its typical\n"
				       "half cycle peaks at %.1f dBFS; played louder, %d of %d starts read it.\n",
				       file, files[i].up_db, files[i].typical_db, plain.good, STARTS);
				print_window(&files[i]);
				continue;
			}
		}
		if (files[i].good == 0 && !files[i].any_block)
			printf("%s: no CoCo file; the ROM never read a block with a good checksum.\n",
			       file);
		else
		{
			print_detail(file, &files[i], shown, shown_k, poll);
			print_window(&files[i]);
		}
	}

	if (nfiles > 1)
	{
		printf("%s: %d files.\n", file, nfiles);
		if (comp_off)
			printf("The input switches at every zero crossing.\n\n");
		else if (headroom_db > 0 && !comp_given)
			printf("The input switches %.0f dB under each file's typical peak (positive),\n"
			       "%.0f dB under it (negative).\n\n", headroom_db, headroom_db + COMP_SPLIT_DB);
		else
		{
			char lt[128];

			levels_text(comp_up_dbfs, comp_down_dbfs, lt, sizeof lt);
			printf("The input switches %s.\n\n", lt);
		}
		if (preset_label != NULL)
			printf("Model: the %s, played through a Mac's headphone jack at volume %.1f dB.\n"
			       "Window: the gains, in dB from as recorded (scanned %+d to %+d), at which it reads.\n\n",
			       preset_label, preset_volume, WINDOW_LO, WINDOW_HI);
		printf("      at     file      type  reads  worst bit       typ pk  score  %slimited by\n",
		       preset_label != NULL ? "window            " : "");
		for (i = 0; i < nfiles; i++)
		{
			const file_score *f = &files[i];

			printf("  %3d:%02d  %-8.8s  %2d    %2d/%d  ", (int)seg_a[i] / 60,
			       (int)seg_a[i] % 60, f->name[0] ? f->name : "?", f->type,
			       f->good, STARTS);
			if (f->good > 0)
				printf("%5.1f us %4.2fp ", f->worst, f->worst / poll);
			else
				printf("     -          ");
			printf("%6.1f  %4.0f  ", f->typical_db, f->score);
			if (preset_label != NULL)
			{
				char wt[96];

				window_text(f, wt, sizeof wt);
				printf("%-17s ", wt);
			}
			printf("%s\n", f->why);
		}
		printf("\nTape score: %.0f (its weakest file, %.8s at %d:%02d). %d of %d files read from every start.\n",
		       files[worst_i].score, files[worst_i].name,
		       (int)seg_a[worst_i] / 60, (int)seg_a[worst_i] % 60, nfull, nfiles);
	}

	free(s);
	free(r);
	free(shown);
	free(files);
	return 0;
}
