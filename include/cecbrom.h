/********************************************************************
 * cecbrom.h - a model of Color BASIC's cassette read routines
 *
 * Decodes a WAV recording the way a CoCo's ROM would: the input goes
 * through the cassette port's AC coupling and comparator, is sampled on
 * the ROM's 28-cycle polling grid at the CoCo's clock, the poll counts are
 * compared with CMPMID, CMP0 and CMP1, and CASON, GETBLK and CLOADM's
 * order of calls are followed. Along the way it measures each bit's
 * timing margin: how far the edge that ended its measurement was from the
 * poll that separates a 1 from a 0.
 ********************************************************************/
#ifndef CECBROM_H
#define CECBROM_H

#include <stddef.h>

#define CECB_ROM_CLOCK_HZ	894886.25	/* CoCo 1 and 2 at normal speed */
#define CECB_ROM_MAX_BLOCKS	2048		/* blocks on a whole tape side */

/* How a read ended */
#define CECB_ROM_ENDED		0	/* an end block, or the block limit */
#define CECB_ROM_SILENCE	1	/* the audio ran out inside a block */
#define CECB_ROM_NOSYNC		2	/* never found a leader */

typedef struct
{
	unsigned char type, len, err;	/* err: 0 ok, 1 checksum */
	unsigned char data[255];
	double start_s;			/* where its $3C sync byte ended */
	double end_s;			/* where its checksum byte ended */
	double min_margin_us;		/* its worst bit */
} cecb_rom_block;

typedef struct
{
	int nblocks;
	cecb_rom_block blocks[CECB_ROM_MAX_BLOCKS];
	int status;
	/* Bit timing margins in microseconds, over every bit read inside a
	   block (the hunt for $3C is not counted). */
	long bits;
	double min_margin_us;
	double p01_margin_us;		/* 0.1st percentile */
	double p1_margin_us;		/* 1st percentile */
	double mean_margin_us;
	long near_bits;			/* bits within one poll of flipping */
	/* The worst 1 bit and the worst 0 bit. A small margin on 1s means
	   the 2400 Hz cycles are too long (the signal is too slow); on 0s,
	   that the 1200 Hz cycles are too short (too fast). */
	double min_margin1_us, min_margin0_us;
} cecb_rom_result;

typedef struct
{
	int cmpmid, cmp0, cmp1;		/* BASIC's defaults: 18, 24, 10 */
	double clock_hz;
	double start_s;			/* when the CoCo starts reading */
	int all_files;			/* after an end block, go on to the
					   next file until the audio ends */
	/* The input comparator's switching levels, as fractions of full
	   scale: it goes high above +threshold_up and low below
	   -threshold_down, and holds its state in between. Both 0 switch
	   at every zero crossing. A negative threshold_down puts the low
	   switching level on the positive side, at -threshold_down, as on
	   the CoCo 2 measured. */
	double threshold_up, threshold_down;
	/* The AC coupling ahead of the comparator, as an RC high-pass with
	   this time constant in seconds; 0 uses a centred 20 ms moving
	   average instead. */
	double coupling_s;
} cecb_rom_options;

void _cecb_rom_default_options(cecb_rom_options *o);

/* Decode mono samples. Returns 0, or -1 if out of memory. */
int _cecb_rom_decode(const float *samples, size_t frames, double rate,
		     const cecb_rom_options *o, cecb_rom_result *r);

/* One poll of the ROM's timing loop, in microseconds. */
double _cecb_rom_poll_us(const cecb_rom_options *o);

/* Read a mono WAV (8, 16, 24 or 32-bit integer PCM, or 32-bit float) as
   floats in -1..1. Returns a malloc'd buffer, or NULL with a message in
   err. */
float *_cecb_rom_read_wav(const char *path, size_t *frames, double *rate,
			  char *err, size_t errlen);

#endif
