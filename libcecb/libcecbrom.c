/********************************************************************
 * libcecbrom.c - a model of Color BASIC's cassette read routines
 *
 * Ported from tapebench, where it was checked against a real CoCo 1
 * and against the ROM itself running in MAME.
 *
 * Timing (bas.asm, Color BASIC 1.2):
 *
 * The ROM measures a bit (LA755 -> LA75D) by clearing CPERTM and then
 * polling the input in a 28-cycle loop (BSR LA76C: INC CPERTM, LDB PIA1,
 * RORB, RTS; BCS/BCC) until it has seen a whole cycle: on lo-hi timing,
 * first until the input is low, then until it is high. The input is read
 * 18 cycles into each poll, and the two loops run back to back on the
 * same 28-cycle grid. The first read comes 33 cycles after the CLR
 * starts (CLR 6, TST 6, BNE 3, then 18). The bit is a 1 if CPERTM - 1 <
 * CMPMID, that is if the edge that ends the cycle was seen by poll
 * CMPMID (18) or earlier.
 *
 * Between the poll that ended one bit and the CLR of the next, the ROM
 * spends a fixed number of cycles that depends on where it is: 55 inside
 * a byte, 51 while hunting for $3C, and 64 to 103 at the start of a byte
 * (counted below). Those cycles shift where the next measurement starts,
 * so they are part of each bit's timing.
 *
 * Sync (CASON) times half cycles (LA7A7, LA7AD: CLR, then one wait loop,
 * first read 31 cycles after the CLR starts) and compares each count
 * with CMP0 and CMP1. Where its next CLR starts depends on the path: 22
 * cycles after the read that ended LA782's wait for a lo-hi edge, 45
 * after LA7AD's, 48 after LA7A7's; LA782's own wait starts reading 81
 * cycles after the last read. These matter: at a 1.25x tape speed a
 * 1200 Hz half cycle sits right at CMP1.
 *
 * The input comparator is a Schmitt trigger worked out on every sample:
 * high above +threshold, low below -threshold, unchanged in between, so
 * a half cycle too weak to switch it merges with its neighbours, as on a
 * real CoCo. With threshold 0 it switches at every zero crossing. Ahead
 * of it, the AC coupling is an RC high-pass (20 ms by default): a run of
 * weak half cycles of one polarity moves the signal's average, and how
 * fast the coupling follows sets how far that shifts the switching
 * points. Probing a real CoCo 1 put the time constant anywhere from 3 to
 * 100 ms, but not as short as a 20 ms moving average, which follows far
 * too closely.
 ********************************************************************/
#include "cecbrom.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define POLL       28
#define FIRST      33           /* CLR to the first read */
#define GAP_BIT    55           /* last read to the next CLR, in a byte */
#define GAP_HUNT   51           /* ... while hunting for $3C */
#define GAP_SYNC3C 64           /* ... after $3C, before the type byte */
#define GAP_TYPE   77           /* ... after the type byte */
#define GAP_LEN    96           /* ... after the length byte */
#define GAP_DATA   103          /* ... after a data byte */
#define GAP_WAIT   22           /* sync: LA782's wait to the next CLR */
#define GAP_AFTER_AD 45         /* ... after LA7AD (to hi-lo) */
#define GAP_AFTER_A7 48         /* ... after LA7A7 (to lo-hi) */
#define START_WAIT 81           /* ... the last read to LA782's first */
#define MOTOR_S    (65536.0 * 8 / CECB_ROM_CLOCK_HZ) /* LA7D1's delay */

struct model {
	float *y;                   /* the input, with its DC taken out */
	unsigned char *comp;        /* the comparator's output, per sample */
	size_t n;
	double rate, cyc;
	double t;                   /* time of the next read */
	int out;                    /* ran past the end of the audio */
	int cbtpha;
	signed char cpulwd;
	const cecb_rom_options *o;
	double thr_up, thr_down;    /* switching levels: +up, -down */
	double *margins;            /* microseconds */
	size_t nmargins, cap;
	double block_min;
	int counting;               /* record margins */
	double min1, min0;
};

void _cecb_rom_default_options(cecb_rom_options *o)
{
	o->cmpmid = 18;
	o->cmp0 = 24;
	o->cmp1 = 10;
	o->clock_hz = CECB_ROM_CLOCK_HZ;
	o->start_s = 0;
	o->all_files = 0;
	o->threshold_up = o->threshold_down = 0;
	o->coupling_s = 0.020;  /* tapebench probed 3-100 ms on a CoCo 1 */
}

double _cecb_rom_poll_us(const cecb_rom_options *o)
{
	return POLL / o->clock_hz * 1e6;
}

static int high(struct model *m, double t)
{
	double x = t * m->rate;
	size_t i;

	if (x < 0)
		return m->comp[0];
	i = (size_t)x;
	if (i + 1 >= m->n) {
		m->out = 1;
		return 0;
	}
	if (m->comp[i] == m->comp[i + 1])
		return m->comp[i];
	/* It switches between these samples: where the input crosses the
	   level it switched at. */
	{
		double lvl = m->comp[i + 1] ? m->thr_up : -m->thr_down;
		double y0 = m->y[i] - lvl, y1 = m->y[i + 1] - lvl;
		double f = y1 == y0 ? 1 : -y0 / (y1 - y0);

		return x - (double)i >= f ? m->comp[i + 1] : m->comp[i];
	}
}

/* The last time in (ta, tb] where the comparator switches to `to`,
   placed where the input crosses the level it switched at. */
static double crossing(struct model *m, double ta, double tb, int to)
{
	long a = (long)floor(ta * m->rate), b = (long)ceil(tb * m->rate), i;
	double best = tb, lvl = to ? m->thr_up : -m->thr_down, y0, y1, tc;

	if (a < 0)
		a = 0;
	if (b >= (long)m->n)
		b = (long)m->n - 1;
	for (i = a; i < b; i++) {
		if (m->comp[i] == m->comp[i + 1] || m->comp[i + 1] != to)
			continue;
		y0 = m->y[i] - lvl;
		y1 = m->y[i + 1] - lvl;
		tc = ((double)i + (y1 == y0 ? 1 : -y0 / (y1 - y0))) / m->rate;
		if (tc < (double)i / m->rate)
			tc = (double)i / m->rate;
		if (tc > ta && tc <= tb)
			best = tc;
	}
	return best;
}

/* Poll while the input is at `level`, counting reads into *cnt. On
   return m->t is the read that saw the change. */
static void poll_while(struct model *m, int level, int *cnt)
{
	for (;;) {
		(*cnt)++;
		if (high(m, m->t) != level || m->out)
			return;
		m->t += POLL * m->cyc;
	}
}

static void push_margin(struct model *m, double us)
{
	double *n;

	if (m->nmargins == m->cap) {
		m->cap = m->cap ? m->cap * 2 : 4096;
		n = realloc(m->margins, m->cap * sizeof *n);
		if (n == NULL)
			return;
		m->margins = n;
	}
	m->margins[m->nmargins++] = us;
	if (us < m->block_min)
		m->block_min = us;
}

/* LA755: read one bit. gap: cycles from the previous bit's last read to
   this bit's CLR. Returns the bit. */
static int read_bit(struct model *m, int gap)
{
	double tclr = m->t + gap * m->cyc, t18, te, prev, us;
	int cnt = 0, first = m->cbtpha ? 0 : 1, bit;

	m->t = tclr + FIRST * m->cyc;
	poll_while(m, first, &cnt);          /* LA763 / LA773 */
	m->t += POLL * m->cyc;
	poll_while(m, !first, &cnt);         /* LA767 / LA777 */
	bit = ((cnt - 1) & 0xFF) < m->o->cmpmid;
	if (m->counting && !m->out) {
		prev = m->t - POLL * m->cyc;
		te = crossing(m, prev, m->t, first);
		t18 = tclr + (FIRST + (m->o->cmpmid - 1) * POLL) * m->cyc;
		us = (bit ? t18 - te : te - t18) * 1e6;
		push_margin(m, us);
		if (bit && us < m->min1)
			m->min1 = us;
		if (!bit && us < m->min0)
			m->min0 = us;
	}
	return bit;
}

/* LA749: eight bits, low first. gap is for the first. */
static int read_byte(struct model *m, int gap)
{
	int i, a = 0;

	for (i = 0; i < 8; i++)
		a = (a >> 1) | (read_bit(m, i ? GAP_BIT : gap) << 7);
	return a;
}

/* LA7A7 / LA7AD: time half a cycle, ending on `to`. Returns 0 out of
   range (> CMP0), 1 for a 1200 Hz half (> CMP1), 2 for a 2400 Hz half
   (< CMP1), 3 for exactly CMP1. */
static int half(struct model *m, int to, int gap)
{
	double tclr = m->t + gap * m->cyc;
	int cnt = 0;

	m->t = tclr + 31 * m->cyc;         /* CLR 6, BSR 7, then 18 */
	poll_while(m, !to, &cnt);
	cnt &= 0xFF;
	if (cnt > m->o->cmp0) {
		m->cpulwd = 0;
		return 0;
	}
	if (cnt > m->o->cmp1)
		return 1;
	return cnt < m->o->cmp1 ? 2 : 3;
}

/* CASON: motor on, wait, then sync on 96 1-0 pulses in a row. Returns 0,
   or -1 if the audio ran out. */
static int cason(struct model *m)
{
	int r, cnt;

	m->t += MOTOR_S;
	m->cpulwd = 0;
	for (;;) {
		/* LA782: wait for a lo-hi transition */
		cnt = 0;
		m->t += START_WAIT * m->cyc;
		poll_while(m, 1, &cnt);
		m->t += POLL * m->cyc;
		poll_while(m, 0, &cnt);
		if (m->out)
			return -1;
		r = half(m, 0, GAP_WAIT);      /* LA784, LA7AD: to hi-lo */
		goto la784r;
la784:
		r = half(m, 0, GAP_AFTER_A7);
la784r:
		if (m->out)
			return -1;
		if (r == 1)
			goto la797;
la788:
		r = half(m, 1, GAP_AFTER_AD);  /* LA7A7: to lo-hi */
		if (m->out)
			return -1;
		if (r == 2)
			goto la79b;
		m->cpulwd--;
		if (m->cpulwd == -96) {
			m->cbtpha = (unsigned char)m->cpulwd;
			return 0;
		}
		continue;
la797:
		r = half(m, 1, GAP_AFTER_AD);
		if (m->out)
			return -1;
		if (r == 1)
			goto la784;
la79b:
		r = half(m, 0, GAP_AFTER_A7);
		if (m->out)
			return -1;
		if (r == 2)
			goto la788;
		m->cpulwd++;
		if (m->cpulwd == 96) {
			m->cbtpha = 0;
			return 0;
		}
	}
}

/* GETBLK. Returns 0, or -1 if the audio ran out. */
static int getblk(struct model *m, cecb_rom_block *b)
{
	int a = 0, i, sum, ck;

	m->counting = 0;
	m->block_min = 1e9;
	a = read_bit(m, 60) << 7;            /* GETBLK's first bit */
	for (;;) {
		if (a == 0x3C)
			break;
		a = (a >> 1) | (read_bit(m, GAP_HUNT) << 7);
		if (m->out)
			return -1;
	}
	b->start_s = m->t;
	m->counting = 1;
	b->type = (unsigned char)read_byte(m, GAP_SYNC3C);
	b->len = (unsigned char)read_byte(m, GAP_TYPE);
	sum = b->type + b->len;
	for (i = 0; i < b->len; i++) {
		b->data[i] = (unsigned char)read_byte(m, i ? GAP_DATA : GAP_LEN);
		sum += b->data[i];
	}
	ck = read_byte(m, b->len ? GAP_DATA : GAP_LEN);
	m->counting = 0;
	if (m->out)
		return -1;
	b->err = ((sum - ck) & 0xFF) == 0 ? 0 : 1;
	b->end_s = m->t;
	b->min_margin_us = m->block_min;
	return 0;
}

static int cmp_double(const void *a, const void *b)
{
	double x = *(const double *)a, y = *(const double *)b;

	return x < y ? -1 : x > y;
}

int _cecb_rom_decode(const float *samples, size_t frames, double rate,
	       const cecb_rom_options *o, cecb_rom_result *r)
{
	struct model m;
	double *prefix;
	size_t i, half_win;
	long near = 0;

	memset(r, 0, sizeof *r);
	memset(&m, 0, sizeof m);
	m.o = o;
	m.n = frames;
	m.rate = rate;
	m.cyc = 1.0 / o->clock_hz;
	m.y = malloc((frames ? frames : 1) * sizeof *m.y);
	prefix = malloc((frames + 1) * sizeof *prefix);
	if (m.y == NULL || prefix == NULL) {
		free(m.y);
		free(prefix);
		return -1;
	}
	if (o->coupling_s > 0) {
		/* An RC high-pass, run forward like the real circuit. */
		double a = o->coupling_s / (o->coupling_s + 1.0 / rate);
		double prev_x = frames ? samples[0] : 0, prev_y = 0;

		for (i = 0; i < frames; i++) {
			double yv = a * (prev_y + samples[i] - prev_x);
			prev_x = samples[i];
			prev_y = yv;
			m.y[i] = (float)yv;
		}
		free(prefix);
		goto filtered;
	}
	/* Take out DC with a centred 20 ms moving average. */
	prefix[0] = 0;
	for (i = 0; i < frames; i++)
		prefix[i + 1] = prefix[i] + samples[i];
	half_win = (size_t)(rate * 0.01);
	for (i = 0; i < frames; i++) {
		size_t a = i > half_win ? i - half_win : 0;
		size_t b = i + half_win + 1 < frames ? i + half_win + 1 : frames;
		m.y[i] = (float)(samples[i] - (prefix[b] - prefix[a]) /
						      (double)(b - a));
	}
	free(prefix);
filtered:

	/* The comparator. */
	m.thr_up = o->threshold_up;
	m.thr_down = o->threshold_down;
	m.comp = malloc(frames ? frames : 1);
	if (m.comp == NULL) {
		free(m.y);
		return -1;
	}
	{
		unsigned char st = frames && m.y[0] >= 0;

		for (i = 0; i < frames; i++) {
			if (m.y[i] >= m.thr_up)
				st = 1;
			else if (m.y[i] < -m.thr_down)
				st = 0;
			m.comp[i] = st;
		}
	}

	/* CLOADM: sync, the header, motor off; sync, blocks to the end. */
	m.t = o->start_s;
	m.min1 = m.min0 = 1e9;
	r->status = CECB_ROM_ENDED;
	if (cason(&m) != 0) {
		r->status = CECB_ROM_NOSYNC;
		goto done;
	}
	while (r->nblocks < CECB_ROM_MAX_BLOCKS) {
		cecb_rom_block *b = &r->blocks[r->nblocks];

		if (getblk(&m, b) != 0) {
			r->status = CECB_ROM_SILENCE;
			break;
		}
		r->nblocks++;
		m.t += 200 * m.cyc;                /* between blocks */
		if (b->type & 0x80) {
			if (!o->all_files)
				break;
			/* The next file: sync on its leader. Running out of
			   audio here is the normal end of the tape. */
			if (cason(&m) != 0)
				break;
			continue;
		}
		if (b->type == 0) {
			if (cason(&m) != 0) {
				r->status = CECB_ROM_NOSYNC;
				break;
			}
		}
	}
done:
	r->bits = (long)m.nmargins;
	if (m.nmargins > 0) {
		double total = 0;

		qsort(m.margins, m.nmargins, sizeof *m.margins, cmp_double);
		r->min_margin_us = m.margins[0];
		r->p01_margin_us = m.margins[m.nmargins / 1000];
		r->p1_margin_us = m.margins[m.nmargins / 100];
		for (i = 0; i < m.nmargins; i++) {
			total += m.margins[i];
			if (m.margins[i] < _cecb_rom_poll_us(o))
				near++;
		}
		r->mean_margin_us = total / (double)m.nmargins;
		r->min_margin1_us = m.min1;
		r->min_margin0_us = m.min0;
		r->near_bits = near;
	}
	free(m.margins);
	free(m.comp);
	free(m.y);
	return 0;
}

/* The whole of a file. Returns a malloc'd buffer, or NULL. */
static unsigned char *read_file(const char *path, size_t *len)
{
	unsigned char *buf = NULL, *nb;
	size_t cap = 0, n = 0, r;
	FILE *f;

	f = fopen(path, "rb");
	if (f == NULL)
		return NULL;
	for (;;) {
		if (n == cap) {
			cap = cap ? cap * 2 : 65536;
			nb = realloc(buf, cap);
			if (nb == NULL) {
				free(buf);
				fclose(f);
				return NULL;
			}
			buf = nb;
		}
		r = fread(buf + n, 1, cap - n, f);
		n += r;
		if (r == 0)
			break;
	}
	if (ferror(f)) {
		free(buf);
		fclose(f);
		return NULL;
	}
	fclose(f);
	*len = n;
	return buf;
}

static unsigned long get32(const unsigned char *p)
{
	return (unsigned long)p[0] | (unsigned long)p[1] << 8 |
	       (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24;
}

static unsigned int get16(const unsigned char *p)
{
	return (unsigned int)p[0] | (unsigned int)p[1] << 8;
}

float *_cecb_rom_read_wav(const char *path, size_t *frames, double *rate,
			  char *err, size_t errlen)
{
	const unsigned char *fmt = NULL, *data = NULL, *p, *end;
	unsigned long size, datalen = 0;
	unsigned int format = 0, channels = 0, nbits = 0, bytes;
	unsigned char *file;
	size_t len, n, i;
	float *out;

	file = read_file(path, &len);
	if (file == NULL) {
		snprintf(err, errlen, "can't read it");
		return NULL;
	}
	if (len < 12 || memcmp(file, "RIFF", 4) != 0 ||
	    memcmp(file + 8, "WAVE", 4) != 0) {
		snprintf(err, errlen, "not a WAV file");
		free(file);
		return NULL;
	}
	p = file + 12;
	end = file + len;
	while (end - p >= 8) {
		size = get32(p + 4);
		if (size > (unsigned long)(end - p - 8))
			size = (unsigned long)(end - p - 8);
		if (memcmp(p, "fmt ", 4) == 0 && size >= 16)
			fmt = p + 8;
		else if (memcmp(p, "data", 4) == 0) {
			data = p + 8;
			datalen = size;
		}
		p += 8 + size + (size & 1);
	}
	if (fmt == NULL || data == NULL) {
		snprintf(err, errlen, "no fmt or data chunk");
		free(file);
		return NULL;
	}
	format = get16(fmt);
	channels = get16(fmt + 2);
	*rate = (double)get32(fmt + 4);
	nbits = get16(fmt + 14);
	if (channels != 1 ||
	    !((format == 1 && (nbits == 8 || nbits == 16 || nbits == 24 ||
			       nbits == 32)) ||
	      (format == 3 && nbits == 32))) {
		snprintf(err, errlen, "only mono PCM or float WAVs "
			 "(this is %u channel%s, format %u, %u bits)", channels,
			 channels == 1 ? "" : "s", format, nbits);
		free(file);
		return NULL;
	}
	bytes = nbits / 8;
	n = datalen / bytes;
	out = malloc((n ? n : 1) * sizeof *out);
	if (out == NULL) {
		snprintf(err, errlen, "out of memory");
		free(file);
		return NULL;
	}
	for (i = 0; i < n; i++) {
		const unsigned char *s = data + i * bytes;
		long v;

		switch (nbits) {
		case 8:
			out[i] = (float)((int)s[0] - 128) / 128.0f;
			break;
		case 16:
			v = (long)get16(s);
			if (v >= 32768)
				v -= 65536;
			out[i] = (float)v / 32768.0f;
			break;
		case 24:
			v = (long)s[0] | (long)s[1] << 8 | (long)s[2] << 16;
			if (v >= 8388608)
				v -= 16777216;
			out[i] = (float)v / 8388608.0f;
			break;
		default:
			if (format == 3) {
				unsigned long u = get32(s);
				float f;
				memcpy(&f, &u, sizeof f);
				out[i] = f;
			} else {
				unsigned long u = get32(s);
				double d = u >= 2147483648UL
					   ? (double)u - 4294967296.0
					   : (double)u;
				out[i] = (float)(d / 2147483648.0);
			}
			break;
		}
	}
	free(file);
	*frames = n;
	return out;
}
