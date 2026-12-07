/*
 * ALWAYS BE TESTING!!!
 *
 * ALWAYS BE WRITING MORE TESTS!!!
 *
 * THIS WORK IS **NEVER** DONE!!!
 */

#include "tinytest.h"
#include <toolshed.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <limits.h>
#include <math.h>
#include <cecbrom.h>

static unsigned int int4le(const unsigned char *p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int) p[3] << 24;
}

#define TEST_STRING "Line1\nLine2\n"
#define TEST_PROGRAM "10 PRINT \"TEST \\xff\"\n20 GOTO 10\n"
char *test_string = TEST_STRING;
unsigned int test_string_size = sizeof TEST_STRING;
char *basic_program = TEST_PROGRAM;
unsigned int test_program_size = sizeof TEST_PROGRAM;

void test_cecb_bulkerase()
{
	error_code ec;

	// test creation of a non-existent wave file
	ec = _cecb_bulkerase("test8.wav", 44100, 8, 1.0);
	ASSERT_EQUALS(0, ec);

	// test creation of a non-existent wave file
	ec = _cecb_bulkerase("test16.wav", 44100, 16, 1.0);
	ASSERT_EQUALS(0, ec);

	// test creation of a non-existent wave file
	ec = _cecb_bulkerase("test24.wav", 44100, 24, 1.0);
	ASSERT_EQUALS(0, ec);

	// test creation of a non-existent wave file
	ec = _cecb_bulkerase("test32.wav", 44100, 32, 1.0);
	ASSERT_EQUALS(0, ec);

	// test creation of a non-existent cas file
	ec = _cecb_bulkerase("test.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);

	// test creation of a non-existent c10 file
	ec = _cecb_bulkerase("test.c10", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
}

void test_cecb_create()
{
	cecb_path_id p_wav8, p_wav16, p_wav24, p_wav32;
	cecb_path_id p_cas;
	cecb_path_id p_c10;
	error_code ec;
	unsigned int size;

	// Open file written in previous written
	ec = _cecb_create(&p_wav8, "test8.wav,FILE", FAM_READ | FAM_WRITE, 1,
			  255, 0, 0x55, 0x65);
	ASSERT_EQUALS(0, ec);

	// Open file written in previous written
	ec = _cecb_create(&p_wav16, "test16.wav,FILE", FAM_READ | FAM_WRITE, 1,
			  255, 0, 0x55, 0x65);
	ASSERT_EQUALS(0, ec);

	// Open file written in previous written
	ec = _cecb_create(&p_wav24, "test24.wav,FILE", FAM_READ | FAM_WRITE, 1,
			  255, 0, 0x55, 0x65);
	ASSERT_EQUALS(0, ec);

	// Open file written in previous written
	ec = _cecb_create(&p_wav32, "test32.wav,FILE", FAM_READ | FAM_WRITE, 1,
			  255, 0, 0x55, 0x65);
	ASSERT_EQUALS(0, ec);

	// Open file written in previous written
	ec = _cecb_create(&p_cas, "test.cas,FILE", FAM_READ | FAM_WRITE, 1,
			  255, 0, 0x55, 0x65);
	ASSERT_EQUALS(0, ec);

	// Open file written in previous written
	ec = _cecb_create(&p_c10, "test.c10,FILE", FAM_READ | FAM_WRITE, 1,
			  255, 0, 0x55, 0x65);
	ASSERT_EQUALS(0, ec);

	// Write data to file
	size = test_string_size;
	ec = _cecb_write(p_wav8, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);

	// Write data to file
	size = test_string_size;
	ec = _cecb_write(p_wav16, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);

	// Write data to file
	size = test_string_size;
	ec = _cecb_write(p_wav24, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);

	// Write data to file
	size = test_string_size;
	ec = _cecb_write(p_wav32, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);

	// Write data to file
	size = test_string_size;
	ec = _cecb_write(p_cas, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);

	// Write data to file
	size = test_string_size;
	ec = _cecb_write(p_c10, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);

	ec = _cecb_close(p_wav8);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_wav16);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_wav24);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_wav32);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_cas);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_c10);
	ASSERT_EQUALS(0, ec);
}

void test_cecb_read()
{
	cecb_path_id p_wav8, p_wav16, p_wav24, p_wav32;
	cecb_path_id p_cas;
	cecb_path_id p_c10;
	error_code ec;
	char buffer[512];
	unsigned int size;

	// Opening in write mode is not supported
	ec = _cecb_open(&p_wav8, "DoesNoteExit.wav,FILE",
			FAM_READ | FAM_WRITE);
	ASSERT_EQUALS(EOS_IC, ec);

	// Opening in write mode is not supported
	ec = _cecb_open(&p_wav8, "DoesNoteExit.wav,FILE", FAM_READ);
	ASSERT_EQUALS(EOS_BPNAM, ec);

	// Opening existing file
	ec = _cecb_open(&p_cas, "DoesNoteExit.cas,FILE", FAM_READ);
	ASSERT_EQUALS(EOS_BPNAM, ec);

	// Opening existing file
	ec = _cecb_open(&p_wav8, "test8.wav,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);

	// Opening existing file
	ec = _cecb_open(&p_wav16, "test16.wav,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);

	// Opening existing file
	ec = _cecb_open(&p_wav24, "test24.wav,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);

	// Opening existing file
	ec = _cecb_open(&p_wav32, "test32.wav,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);

	// Opening existing file
	ec = _cecb_open(&p_cas, "test.cas,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);

	// Opening existing file
	ec = _cecb_open(&p_c10, "test.c10,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);

	// Read file into buffer
	size = 512;
	ec = _cecb_read(p_wav8, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_STRING_EQUALS(test_string, buffer);

	// Read file into buffer
	size = 512;
	ec = _cecb_read(p_wav16, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_STRING_EQUALS(test_string, buffer);

	// Read file into buffer
	size = 512;
	ec = _cecb_read(p_wav24, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_STRING_EQUALS(test_string, buffer);

	// Read file into buffer
	size = 512;
	ec = _cecb_read(p_wav32, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_STRING_EQUALS(test_string, buffer);

	// Read file into buffer
	size = 512;
	buffer[0] = 0;
	ec = _cecb_read(p_cas, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_STRING_EQUALS(test_string, buffer);

	// Read file into buffer
	size = 512;
	buffer[0] = 0;
	ec = _cecb_read(p_c10, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_STRING_EQUALS(test_string, buffer);

	ec = _cecb_close(p_wav8);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_wav16);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_wav24);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_wav32);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_cas);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_close(p_c10);
	ASSERT_EQUALS(0, ec);
}

void test_cecb_readln()
{
	cecb_path_id path;
	error_code ec;
	char data[] = "First\rSecond\r";
	char buffer[32];
	unsigned int size;

	ec = _cecb_bulkerase("readln.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_create(&path, "readln.cas,LINES", FAM_WRITE, 1,
			  255, 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	size = sizeof(data) - 1;
	ec = _cecb_write(path, data, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(sizeof(data) - 1, size);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_open(&path, "readln.cas,LINES", FAM_READ);
	ASSERT_EQUALS(0, ec);

	/* Stop at the first CR even when the following buffer byte is zero. */
	memset(buffer, 0, sizeof(buffer));
	size = sizeof(buffer);
	ec = _cecb_readln(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(6, size);
	ASSERT_MEM_EQUALS("First\r", buffer, size);
	ASSERT_EQUALS(0, buffer[size]);

	/* Old CRs in the buffer must not cause an early stop. */
	memset(buffer, '\r', sizeof(buffer));
	size = sizeof(buffer);
	ec = _cecb_readln(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(7, size);
	ASSERT_MEM_EQUALS("Second\r", buffer, size);

	size = sizeof(buffer);
	ec = _cecb_readln(path, buffer, &size);
	ASSERT_EQUALS(EOS_EOF, ec);
	ASSERT_EQUALS(0, size);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
	remove("readln.cas");
}

void test_cecb_machine_language_addresses()
{
	cecb_path_id path;
	cecb_file_stat stat;
	error_code ec;

	ec = _cecb_bulkerase("addresses.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_create(&path, "addresses.cas,ML", FAM_WRITE, 2,
			  0, 0, 0x1234, 0xabcd);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);

	/* Read back the addresses stored in the cassette directory header. */
	ec = _cecb_open(&path, "addresses.cas,ML", FAM_READ);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_gs_fd(path, &stat);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
	remove("addresses.cas");

	ASSERT_EQUALS(0x1234, stat.ml_load_address);
	ASSERT_EQUALS(0xabcd, stat.ml_exec_address);
}

void test_cecb_rewind()
{
	char *files[] = { "test.cas,FILE", "test.c10,FILE",
			  "test8.wav,FILE", "test16.wav,FILE",
			  "test24.wav,FILE", "test32.wav,FILE" };
	cecb_path_id path;
	error_code ec;
	char buffer[512];
	unsigned int size, pos;
	unsigned int i;

	for (i = 0; i < sizeof(files) / sizeof(files[0]); i++)
	{
		ec = _cecb_open(&path, files[i], FAM_READ);
		ASSERT_EQUALS(0, ec);
		size = 4;
		ec = _cecb_read(path, buffer, &size);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(4, size);
		ASSERT_MEM_EQUALS(test_string, buffer, size);

		/* Rewinding must discard the partially consumed data block. */
		ec = _cecb_seek(path, 0, SEEK_SET);
		ASSERT_EQUALS(0, ec);
		ec = _cecb_gs_pos(path, &pos);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(0, pos);
		size = sizeof(buffer);
		ec = _cecb_read(path, buffer, &size);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(test_string_size, size);
		ASSERT_MEM_EQUALS(test_string, buffer, size);

		/* Rewinding after EOF must also make the whole file readable. */
		ASSERT_EQUALS(EOS_EOF, _cecb_gs_eof(path));
		ec = _cecb_seek(path, 0, SEEK_SET);
		ASSERT_EQUALS(0, ec);
		size = sizeof(buffer);
		ec = _cecb_read(path, buffer, &size);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(test_string_size, size);
		ASSERT_MEM_EQUALS(test_string, buffer, size);
		ec = _cecb_close(path);
		ASSERT_EQUALS(0, ec);
	}
}

void test_cecb_rejected_seek()
{
	cecb_path_id path;
	error_code ec;
	char buffer[512];
	unsigned int size, pos;

	ec = _cecb_open(&path, "test.cas,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = 4;
	ec = _cecb_read(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(4, size);

	/* An unsupported absolute seek must leave the stream unchanged. */
	ec = _cecb_seek(path, 2, SEEK_SET);
	ASSERT_NEQUALS(0, ec);
	ec = _cecb_gs_pos(path, &pos);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(4, pos);
	size = sizeof(buffer);
	ec = _cecb_read(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size - 4, size);
	ASSERT_MEM_EQUALS(test_string + 4, buffer, size);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
}

void test_cecb_wav_trailing_chunk()
{
	/* An even-sized RIFF chunk following the audio data. */
	const unsigned char chunk[] = {
		'J', 'U', 'N', 'K', 4, 0, 0, 0, 't', 'e', 's', 't'
	};
	unsigned char result[sizeof(chunk)];
	cecb_path_id path;
	error_code ec;
	FILE *file;
	long original_size, final_size, data_end;
	unsigned int riff_size, size;
	size_t count;

	ec = _cecb_bulkerase("trailing.wav", 44100, 8, 1.0);
	ASSERT_EQUALS(0, ec);
	file = fopen("trailing.wav", "rb+");
	ASSERT("open WAV for metadata", file != NULL);
	ec = fseek(file, 0, SEEK_END);
	ASSERT_EQUALS(0, ec);
	original_size = ftell(file);
	count = fwrite(chunk, 1, sizeof(chunk), file);
	ASSERT_EQUALS(sizeof(chunk), count);
	ec = fseek(file, 4, SEEK_SET);
	ASSERT_EQUALS(0, ec);
	fwrite_le_int(original_size + sizeof(chunk) - 8, file);
	ec = fclose(file);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_create(&path, "trailing.wav,FILE", FAM_WRITE,
			  1, 255, 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	size = test_string_size;
	ec = _cecb_write(path, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);

	/* Reopen to locate the new end of audio, then check exact metadata
	   and physical size: no heap bytes may be appended after the chunk. */
	ec = _cecb_open(&path, "trailing.wav,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);
	data_end = path->wav_data_start + path->wav_data_length;
	riff_size = path->wav_riff_size;
	ec = fseek(path->fd, data_end, SEEK_SET);
	ASSERT_EQUALS(0, ec);
	count = fread(result, 1, sizeof(result), path->fd);
	ec = fseek(path->fd, 0, SEEK_END);
	ASSERT_EQUALS(0, ec);
	final_size = ftell(path->fd);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
	remove("trailing.wav");
	ASSERT_EQUALS(sizeof(chunk), count);
	ASSERT_MEM_EQUALS(chunk, result, sizeof(chunk));
	ASSERT_EQUALS(data_end + (long) sizeof(chunk), final_size);
	ASSERT_EQUALS(final_size - 8, riff_size);
}

/* The header bulkerase writes must agree with the file it writes. */
void test_cecb_bulkerase_header()
{
	const int bits[] = {8, 16, 24, 32};
	unsigned char header[44];
	struct stat info;
	size_t count;
	FILE *file;
	int i, stat_ec;
	error_code ec;

	for (i = 0; i < 4; i++)
	{
		ec = _cecb_bulkerase("header.wav", 44100, bits[i], 0.25);
		ASSERT_EQUALS(0, ec);
		stat_ec = stat("header.wav", &info);
		ASSERT_EQUALS(0, stat_ec);
		file = fopen("header.wav", "rb");
		ASSERT("open WAV header", file != NULL);
		count = fread(header, 1, sizeof(header), file);
		fclose(file);
		remove("header.wav");

		ASSERT_EQUALS(sizeof(header), count);
		ASSERT_EQUALS((unsigned int) info.st_size - 8, int4le(header + 4));
		ASSERT_EQUALS(16, int4le(header + 16));
		ASSERT_EQUALS(bits[i] / 8, header[32] | header[33] << 8);
		ASSERT_EQUALS(bits[i], header[34] | header[35] << 8);
		ASSERT_EQUALS((unsigned int) info.st_size - 44, int4le(header + 40));
	}
}

static void put_le(FILE *file, unsigned long long value, int size)
{
	int i;

	for (i = 0; i < size; i++)
		fputc((int) ((value >> (8 * i)) & 0xff), file);
}

/* Write a tape holding test_string as 16-bit PCM, then copy its audio to
   'name' in another format: PCM or float (format 3), with the fmt chunk
   given 'fmt_size' bytes and, if 'extra' is set, an odd-sized LIST chunk
   placed between the fmt and data chunks. */
static void make_converted_tape(const char *name, int format, int bits,
				int fmt_size, int extra)
{
	unsigned char header[44];
	unsigned int data_length, samples, i, size;
	unsigned int out_length;
	cecb_path_id path;
	error_code ec;
	size_t count;
	FILE *in, *out;

	ec = _cecb_bulkerase("convert16.wav", 44100, 16, 0.5);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_create(&path, "convert16.wav,FILE", FAM_WRITE, 1, 255, 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	size = test_string_size;
	ec = _cecb_write(path, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);

	in = fopen("convert16.wav", "rb");
	ASSERT("open 16-bit tape", in != NULL);
	count = fread(header, 1, sizeof(header), in);
	ASSERT_EQUALS(sizeof(header), count);
	data_length = int4le(header + 40);
	samples = data_length / 2;
	out_length = samples * (bits / 8);

	out = fopen(name, "wb");
	ASSERT("create converted tape", out != NULL);
	fwrite("RIFF", 1, 4, out);
	put_le(out, 4 + 8 + fmt_size + (extra ? 8 + 6 : 0) + 8 + out_length, 4);
	fwrite("WAVEfmt ", 1, 8, out);
	put_le(out, fmt_size, 4);
	put_le(out, format, 2);
	put_le(out, 1, 2);
	put_le(out, 44100, 4);
	put_le(out, 44100 * (bits / 8), 4);
	put_le(out, bits / 8, 2);
	put_le(out, bits, 2);
	for (i = 16; i < (unsigned int) fmt_size; i++)
		fputc(0, out);
	if (extra)
	{
		/* Five bytes and a pad byte. */
		fwrite("LIST", 1, 4, out);
		put_le(out, 5, 4);
		fwrite("INFO!", 1, 5, out);
		fputc(0, out);
	}
	fwrite("data", 1, 4, out);
	put_le(out, out_length, 4);

	for (i = 0; i < samples; i++)
	{
		int lo = fgetc(in), hi = fgetc(in);
		short sample = (short) (lo | hi << 8);
		double value = sample / 32768.0;

		if (format == 1)
			put_le(out, (unsigned short) sample, 2);
		else if (bits == 32)
		{
			float f = (float) value;
			uint32_t u;

			memcpy(&u, &f, sizeof(u));
			put_le(out, u, 4);
		}
		else
		{
			uint64_t u;

			memcpy(&u, &value, sizeof(u));
			put_le(out, u, 8);
		}
	}

	fclose(in);
	fclose(out);
	remove("convert16.wav");
}

static void check_converted_tape(const char *name)
{
	char pathlist[64], buffer[64];
	cecb_path_id path;
	error_code ec, read_ec, close_ec;
	unsigned int size;
	int length;

	length = snprintf(pathlist, sizeof(pathlist), "%s,FILE", name);
	ASSERT("pathlist fits", length > 0 && (size_t) length < sizeof(pathlist));
	ec = _cecb_open(&path, pathlist, FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(buffer);
	read_ec = _cecb_read(path, buffer, &size);
	close_ec = _cecb_close(path);
	ASSERT_EQUALS(0, read_ec);
	ASSERT_EQUALS(0, close_ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_MEM_EQUALS(test_string, buffer, size);
}

/* Audio editors put chunks such as LIST between fmt and data. */
void test_cecb_wav_chunk_before_data()
{
	make_converted_tape("listchunk.wav", 1, 16, 16, 1);
	check_converted_tape("listchunk.wav");
	remove("listchunk.wav");
}

/* Float tapes are read, and writing to one is refused, not fatal. */
void test_cecb_wav_float()
{
	cecb_path_id path;
	error_code ec;

	make_converted_tape("float32.wav", 3, 32, 18, 0);
	check_converted_tape("float32.wav");
	ec = _cecb_create(&path, "float32.wav,NEW", FAM_WRITE, 1, 255, 0, 0, 0);
	ASSERT_EQUALS(EOS_WT, ec);
	remove("float32.wav");

	make_converted_tape("float64.wav", 3, 64, 16, 1);
	check_converted_tape("float64.wav");
	remove("float64.wav");
}

/* Write 'count' samples of 'value' as 16-bit PCM. */
static void put_samples(FILE *file, short value, int count)
{
	while (count-- > 0)
		put_le(file, (unsigned short) value, 2);
}

/* A recording often opens with a long motor-start gap held inside the
   zero band, so it has no crossings, and then a turn-on transient before
   the leader. The leader search must time the leader from its first
   crossing. Timing it from where the search began made the gap count as
   leader, and the first transient wave pair that fit the ratio set the
   bit timing on its own, so the header block was misread. */
void test_cecb_wav_silence_before_leader()
{
	unsigned char header[44];
	unsigned int data_length, samples, i, size;
	cecb_path_id path;
	error_code ec, read_ec, close_ec;
	char buffer[64];
	size_t count;
	FILE *in, *out;
	short *tape;
	unsigned int first, written;
	/* One 60-sample cycle then one of 32: a leader-like ratio (1.875),
	   but slow enough that a bit threshold taken from this pair alone
	   (46) is above the 40-sample 1200 Hz wave of a 0 bit. */
	const int halves[] = { 30, 30, 30, 16, 16 };
	/* One second of silence, then the transient and two zero samples,
	   so its last half ends in a crossing but no wave runs past 6 ms. */
	const unsigned int silence = 44100, gap = 2;

	ec = _cecb_bulkerase("leader16.wav", 44100, 16, 0.5);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_create(&path, "leader16.wav,FILE", FAM_WRITE, 1, 255, 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	size = test_string_size;
	ec = _cecb_write(path, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);

	in = fopen("leader16.wav", "rb");
	ASSERT("open 16-bit tape", in != NULL);
	count = fread(header, 1, sizeof(header), in);
	ASSERT_EQUALS(sizeof(header), count);
	data_length = int4le(header + 40);
	samples = data_length / 2;
	tape = malloc(samples * sizeof(short));
	ASSERT("tape buffer", tape != NULL);
	for (i = 0; i < samples; i++)
	{
		int lo = fgetc(in), hi = fgetc(in);

		tape[i] = (short) (lo | hi << 8);
	}
	fclose(in);
	remove("leader16.wav");

	/* Drop the written tape's own silence, so the transient runs
	   straight into the leader as it does on a real recording. */
	for (first = 0; first < samples && tape[first] == 0; first++)
		;
	ASSERT("tape has a leader", first < samples);

	written = silence + gap + (samples - first);
	for (i = 0; i < sizeof(halves) / sizeof(halves[0]); i++)
		written += halves[i];

	out = fopen("transient.wav", "wb");
	ASSERT("create transient tape", out != NULL);
	fwrite("RIFF", 1, 4, out);
	put_le(out, 36 + written * 2, 4);
	fwrite(header + 8, 1, 32, out);
	put_le(out, written * 2, 4);

	put_samples(out, 0, silence);
	for (i = 0; i < sizeof(halves) / sizeof(halves[0]); i++)
		put_samples(out, (i & 1) ? -8000 : 8000, halves[i]);
	put_samples(out, 0, gap);
	for (i = first; i < samples; i++)
		put_le(out, (unsigned short) tape[i], 2);

	fclose(out);
	free(tape);

	ec = _cecb_open(&path, "transient.wav,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(buffer);
	read_ec = _cecb_read(path, buffer, &size);
	close_ec = _cecb_close(path);
	ASSERT_EQUALS(0, read_ec);
	ASSERT_EQUALS(0, close_ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_MEM_EQUALS(test_string, buffer, size);
	remove("transient.wav");
}

void test_cecb_write_read_only()
{
	cecb_path_id path;
	error_code ec;
	char buffer[512];
	char data[] = "X";
	unsigned int size, pos;

	ec = _cecb_open(&path, "test.cas,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = 4;
	ec = _cecb_read(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(4, size);

	/* Reject the write without changing the buffered data or position. */
	size = sizeof(data) - 1;
	ec = _cecb_write(path, data, &size);
	ASSERT_EQUALS(EOS_BMODE, ec);
	ec = _cecb_gs_pos(path, &pos);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(4, pos);
	size = sizeof(buffer);
	ec = _cecb_read(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(test_string_size - 4, size);
	ASSERT_MEM_EQUALS(test_string + 4, buffer, size);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
}

void test_cecb_token()
{
	error_code ec;
	unsigned char *ent_outbuf;
	u_int ent_out_size;

	char *det_outbuf;
	u_int det_out_size;

	ec = _cecb_entoken((unsigned char *)basic_program, test_program_size, &ent_outbuf, &ent_out_size, 0);
	ASSERT_EQUALS(0, ec);

	ec = _cecb_detoken(ent_outbuf, ent_out_size, &det_outbuf, &det_out_size);
	ASSERT_EQUALS(0, ec);
	
	ASSERT_EQUALS(test_program_size, det_out_size-2);

	ec = memcmp(basic_program, det_outbuf, test_program_size-1);
	ASSERT_EQUALS(0, ec);

	free(ent_outbuf);
	free(det_outbuf);
}

/* Write one file holding 'data' to the end of a cassette image. */
static void append_cas_file(const char *pathlist, const char *data,
			    unsigned int length)
{
	cecb_path_id path;
	error_code ec;
	unsigned int size = length;

	ec = _cecb_create(&path, (char *) pathlist, FAM_WRITE, 1, 255, 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_write(path, (void *) data, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(length, size);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
}

static long file_size(const char *name)
{
	struct stat info;

	if (stat(name, &info) != 0)
		return -1;

	return (long) info.st_size;
}

/* A name has no extension, so none may be added, and a full
   eight character name must fit the caller's buffer. */
void test_cecb_ncpy_name()
{
	cecb_dir_entry entry;
	u_char name[32];
	error_code ec;

	memset(&entry, 0, sizeof(entry));
	memcpy(entry.filename, "FILE    ", 8);
	memset(name, 'x', sizeof(name));
	ec = _cecb_ncpy_name(entry, name, sizeof(name));
	ASSERT_EQUALS(0, ec);
	ASSERT_STRING_EQUALS("FILE", (char *) name);

	memcpy(entry.filename, "ABCDEFGH", 8);
	memset(name, 'x', sizeof(name));
	ec = _cecb_ncpy_name(entry, name, sizeof(name));
	ASSERT_EQUALS(0, ec);
	ASSERT_STRING_EQUALS("ABCDEFGH", (char *) name);
}

/* Every byte written to a cassette image reaches the file: a file
   written to an empty image ends with the whole of its trailing
   silence (0.58 seconds, 11 bytes), not one byte short. */
void test_cecb_cas_last_byte()
{
	/* 10 silence, 130 leader, 21 header block, 11 gap, 130 leader,
	   7 data block, 6 end block, 11 silence. */
	const long expected = 10 + 130 + 21 + 11 + 130 + 7 + 6 + 11;
	error_code ec;

	remove("lastbyte.cas");
	ec = _cecb_bulkerase("lastbyte.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	append_cas_file("lastbyte.cas,ONE", "X", 1);
	ASSERT_EQUALS(expected, file_size("lastbyte.cas"));
	remove("lastbyte.cas");
}

/* A file added to the end of a CAS image starts on a byte of its own,
   so it is laid out byte for byte as it would be by itself: the image
   is twice as long, and the second file's namefile block is whole bytes. */
void test_cecb_cas_append_byte_aligned()
{
	/* As test_cecb_cas_last_byte: silence, leader, header block, gap,
	   leader, data block, end block, silence. */
	const long one = 10 + 130 + 21 + 11 + 130 + 7 + 6 + 11;
	const unsigned char second[] = {0x55, 0x3c, 0x00, 0x0f, 'T', 'W', 'O', ' ', ' ', ' ', ' ', ' '};
	unsigned char image[1024];
	long sync;
	cecb_path_id path;
	error_code ec;
	char buffer[8];
	unsigned int size;
	size_t count;
	FILE *file;

	remove("aligned.cas");
	ec = _cecb_bulkerase("aligned.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	cecb_start_sample = LONG_MAX;
	append_cas_file("aligned.cas,ONE", "1", 1);
	append_cas_file("aligned.cas,TWO", "2", 1);
	cecb_start_sample = 0;
	ASSERT_EQUALS(2 * one, file_size("aligned.cas"));

	file = fopen("aligned.cas", "rb");
	ASSERT("open image", file != NULL);
	count = fread(image, 1, sizeof(image), file);
	fclose(file);
	ASSERT_EQUALS((size_t) (2 * one), count);
	/* The last leader byte, then the sync byte, at the same place in
	   the second file as in the first. */
	for (sync = 1; sync < one && image[sync] != 0x3c; sync++)
		;
	ASSERT("the first file's sync byte", sync < one && image[sync - 1] == 0x55);
	ASSERT_MEM_EQUALS(second, image + one + sync - 1, sizeof(second));

	ec = _cecb_open(&path, "aligned.cas,TWO", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(buffer);
	ec = _cecb_read(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(1, size);
	ASSERT_EQUALS('2', buffer[0]);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
	remove("aligned.cas");
}

/* Writing that starts part way through a byte of the image keeps the
   bits of that byte that come before it: appending to a tape that ends
   in a $55 trailer byte must not wipe that byte's low seven bits. */
void test_cecb_cas_append_keeps_bits()
{
	unsigned char byte = 0x55;
	error_code ec;
	FILE *file;
	size_t count;
	int c;

	remove("keepbits.cas");
	file = fopen("keepbits.cas", "wb");
	ASSERT("create image", file != NULL);
	count = fwrite(&byte, 1, 1, file);
	fclose(file);
	ASSERT_EQUALS(1, count);

	/* Append, as cecb copy does. The first bit written is silence. */
	cecb_start_sample = LONG_MAX;
	append_cas_file("keepbits.cas,FILE", "X", 1);
	cecb_start_sample = 0;

	file = fopen("keepbits.cas", "rb");
	ASSERT("open image", file != NULL);
	c = fgetc(file);
	fclose(file);
	ASSERT_EQUALS(0x55, c);

	/* And the file written after it can still be read. */
	{
		cecb_path_id path;
		char buffer[8];
		unsigned int size = sizeof(buffer);

		ec = _cecb_open(&path, "keepbits.cas,FILE", FAM_READ);
		ASSERT_EQUALS(0, ec);
		ec = _cecb_read(path, buffer, &size);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(1, size);
		ASSERT_EQUALS('X', buffer[0]);
		ec = _cecb_close(path);
		ASSERT_EQUALS(0, ec);
	}
	remove("keepbits.cas");
}

/* The global start position (cecb -s) names a bit in a CAS image;
   reading starts there, so a file before it is not seen. */
void test_cecb_cas_start_bit()
{
	cecb_path_id path;
	error_code ec;
	char buffer[64];
	unsigned int size;
	long first_end;

	remove("startbit.cas");
	ec = _cecb_bulkerase("startbit.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	cecb_start_sample = LONG_MAX;
	append_cas_file("startbit.cas,SAME", "first", 5);
	first_end = file_size("startbit.cas");
	ASSERT("first file written", first_end > 0);
	append_cas_file("startbit.cas,SAME", "second", 6);
	cecb_start_sample = 0;

	/* From the start, the first of the two files is found. */
	ec = _cecb_open(&path, "startbit.cas,SAME", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(buffer);
	ec = _cecb_read(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(5, size);
	ASSERT_MEM_EQUALS("first", buffer, size);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);

	/* Starting past the first file finds the second. */
	cecb_start_sample = first_end * 8;
	ec = _cecb_open(&path, "startbit.cas,SAME", FAM_READ);
	cecb_start_sample = 0;
	ASSERT_EQUALS(0, ec);
	size = sizeof(buffer);
	ec = _cecb_read(path, buffer, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(6, size);
	ASSERT_MEM_EQUALS("second", buffer, size);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);
	remove("startbit.cas");
}

/* Write a mono WAV at 44100 Hz holding values, which are fractions of
   full scale. format is 1 for PCM or 3 for float. */
static int write_level_wav(const char *name, int format, int bits,
			   const double *values, long count)
{
	long data_length = count * (bits / 8), i;
	FILE *out = fopen(name, "wb");

	if (out == NULL)
		return -1;

	fwrite("RIFF", 1, 4, out);
	put_le(out, 4 + 8 + 16 + 8 + data_length, 4);
	fwrite("WAVEfmt ", 1, 8, out);
	put_le(out, 16, 4);
	put_le(out, format, 2);
	put_le(out, 1, 2);
	put_le(out, 44100, 4);
	put_le(out, 44100 * (bits / 8), 4);
	put_le(out, bits / 8, 2);
	put_le(out, bits, 2);
	fwrite("data", 1, 4, out);
	put_le(out, data_length, 4);

	for (i = 0; i < count; i++)
	{
		double v = values[i];

		if (format == 3)
		{
			float f = (float) v;
			uint32_t u;

			memcpy(&u, &f, sizeof(u));
			put_le(out, u, 4);
		}
		else if (bits == 8)
		{
			long c = (long) floor(v * 128.0 + 128.5);

			fputc((int) (c > 255 ? 255 : c < 0 ? 0 : c), out);
		}
		else
		{
			double scale = bits == 16 ? 32768.0 : bits == 24 ? 8388608.0 : 2147483648.0;
			long long top = (long long) scale - 1;
			long long sample = (long long) floor(v * scale + 0.5);

			if (sample > top)
				sample = top;
			if (sample < -(long long) scale)
				sample = -(long long) scale;
			put_le(out, (unsigned long long) sample, bits / 8);
		}
	}

	return fclose(out);
}

#define LEVEL_SAMPLES	4410	/* 0.1 seconds, five 20 ms windows */

/* Fill values with a square wave of an 18 sample period, so a 20 ms
   window (882 samples) holds a whole number of periods. */
static void square_wave(double *values, long count, double amplitude, double offset)
{
	long i;

	for (i = 0; i < count; i++)
		values[i] = offset + ((i / 9) % 2 == 0 ? amplitude : -amplitude);
}

/* Measure samples start to end of name, checking the tape is left where it was. */
static error_code measure_level(const char *name, long start, long end,
				cecb_wav_level *level)
{
	cecb_path_id path;
	error_code ec;
	long sample, offset;

	ec = _cecb_open(&path, (char *) name, FAM_READ | FAM_RAW);
	if (ec != 0)
		return ec;

	sample = path->wav_current_sample;
	offset = ftell(path->fd);
	ec = _cecb_wav_level(path, start, end, 0.02, level);

	if (sample != path->wav_current_sample || offset != ftell(path->fd))
		ec = -1;

	_cecb_close(path);

	return ec;
}

/* A square wave's peak and RMS are its amplitude, and a steady one is
   the same in every window, in each sample format. */
void test_cecb_wav_level_square()
{
	static double values[LEVEL_SAMPLES];
	const int formats[] = {1, 1, 1, 1, 3};
	const int bits[] = {8, 16, 24, 32, 32};
	cecb_wav_level level;
	error_code ec;
	int i;

	square_wave(values, LEVEL_SAMPLES, 0.5, 0.0);

	for (i = 0; i < 5; i++)
	{
		ec = write_level_wav("level.wav", formats[i], bits[i], values, LEVEL_SAMPLES);
		ASSERT_EQUALS(0, ec);
		ec = measure_level("level.wav", 0, LEVEL_SAMPLES, &level);
		remove("level.wav");
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(LEVEL_SAMPLES, level.sample_count);
		ASSERT_NEAR(0.5, level.peak_positive, 1e-6);
		ASSERT_NEAR(-0.5, level.peak_negative, 1e-6);
		ASSERT_NEAR(0.0, level.dc_offset, 1e-6);
		ASSERT_NEAR(0.5, level.rms, 1e-6);
		ASSERT_EQUALS(5, level.window_count);
		ASSERT_NEAR(0.5, level.window_rms_min, 1e-6);
		ASSERT_NEAR(0.5, level.window_rms_max, 1e-6);
		ASSERT_EQUALS(0, level.clipped);
		ASSERT_NEAR(-6.0206, _cecb_level_db(level.rms), 1e-3);
	}
}

/* DC offset is reported on its own and left out of the RMS. */
void test_cecb_wav_level_dc_offset()
{
	static double values[LEVEL_SAMPLES];
	cecb_wav_level level;
	error_code ec;

	square_wave(values, LEVEL_SAMPLES, 0.25, 0.125);
	ec = write_level_wav("level.wav", 1, 16, values, LEVEL_SAMPLES);
	ASSERT_EQUALS(0, ec);
	ec = measure_level("level.wav", 0, LEVEL_SAMPLES, &level);
	remove("level.wav");
	ASSERT_EQUALS(0, ec);
	ASSERT_NEAR(0.125, level.dc_offset, 1e-4);
	ASSERT_NEAR(0.25, level.rms, 1e-4);
	ASSERT_NEAR(0.375, level.peak_positive, 1e-4);
	ASSERT_NEAR(-0.125, level.peak_negative, 1e-4);
}

/* A level that drops shows in the window range, and only the
   samples asked for are measured. */
void test_cecb_wav_level_fade()
{
	static double values[LEVEL_SAMPLES];
	cecb_wav_level level;
	error_code ec;

	square_wave(values, LEVEL_SAMPLES / 2, 0.5, 0.0);
	square_wave(values + LEVEL_SAMPLES / 2, LEVEL_SAMPLES / 2, 0.125, 0.0);
	ec = write_level_wav("level.wav", 1, 16, values, LEVEL_SAMPLES);
	ASSERT_EQUALS(0, ec);

	/* Four whole windows, the loud pair then the quiet pair. */
	ec = measure_level("level.wav", 441, 441 + 4 * 882, &level);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(4 * 882, level.sample_count);
	ASSERT_EQUALS(4, level.window_count);
	ASSERT_NEAR(0.125, level.window_rms_min, 1e-4);
	ASSERT_NEAR(0.5, level.window_rms_max, 1e-4);
	ASSERT_NEAR(-18.06, _cecb_level_db(level.window_rms_min), 0.01);

	/* Shorter than a window: the whole run is one window. */
	ec = measure_level("level.wav", LEVEL_SAMPLES - 90, LEVEL_SAMPLES, &level);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(90, level.sample_count);
	ASSERT_EQUALS(1, level.window_count);
	ASSERT_NEAR(0.125, level.window_rms_max, 1e-4);
	ASSERT_NEAR(0.125, level.peak_positive, 1e-4);

	/* An end past the tape stops at the tape's end. */
	ec = measure_level("level.wav", LEVEL_SAMPLES - 10, LONG_MAX, &level);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(10, level.sample_count);

	/* No samples to measure. */
	ec = measure_level("level.wav", 100, 100, &level);
	ASSERT_EQUALS(EOS_IA, ec);
	ec = measure_level("level.wav", LEVEL_SAMPLES, LONG_MAX, &level);
	ASSERT_EQUALS(EOS_IA, ec);
	remove("level.wav");
}

/* Samples at the ends of the format's range count as clipped. */
void test_cecb_wav_level_clipped()
{
	static double values[LEVEL_SAMPLES];
	const int bits[] = {8, 16, 24, 32};
	cecb_wav_level level;
	error_code ec;
	int i;

	for (i = 0; i < 4; i++)
	{
		square_wave(values, LEVEL_SAMPLES, 2.0, 0.0);
		values[0] = 0.0;
		ec = write_level_wav("level.wav", 1, bits[i], values, LEVEL_SAMPLES);
		ASSERT_EQUALS(0, ec);
		ec = measure_level("level.wav", 0, LEVEL_SAMPLES, &level);
		remove("level.wav");
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(LEVEL_SAMPLES - 1, level.clipped);
		ASSERT_NEAR(-1.0, level.peak_negative, 1e-9);
		ASSERT_NEAR(0.0, _cecb_level_db(level.peak_negative), 1e-9);
		ASSERT("positive peak just under full scale", level.peak_positive < 1.0 && level.peak_positive > 0.99);
	}
}

/* Silence has no level. */
void test_cecb_wav_level_silence()
{
	static double values[LEVEL_SAMPLES];
	cecb_wav_level level;
	error_code ec;

	memset(values, 0, sizeof(values));
	ec = write_level_wav("level.wav", 1, 16, values, LEVEL_SAMPLES);
	ASSERT_EQUALS(0, ec);
	ec = measure_level("level.wav", 0, LEVEL_SAMPLES, &level);
	remove("level.wav");
	ASSERT_EQUALS(0, ec);
	ASSERT_NEAR(0.0, level.rms, 0.0);
	ASSERT("silence is minus infinity", isinf(_cecb_level_db(level.rms)) && _cecb_level_db(level.rms) < 0);
}

/* Levels are only for WAV tapes. */
void test_cecb_wav_level_cas()
{
	cecb_wav_level level;
	cecb_path_id path;
	error_code ec, level_ec;

	ec = _cecb_bulkerase("level.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_open(&path, "level.cas", FAM_READ | FAM_RAW);
	ASSERT_EQUALS(0, ec);
	level_ec = _cecb_wav_level(path, 0, 10, 0.02, &level);
	_cecb_close(path);
	remove("level.cas");
	ASSERT_EQUALS(EOS_WT, level_ec);
}

/* Unsigned 8-bit silence is 128, both from bulkerase and the silence
   written after a file. */
void test_cecb_wav8_silence()
{
	unsigned char data[16];
	cecb_path_id path;
	error_code ec;
	unsigned int size;
	size_t count;
	FILE *file;
	int i;

	ec = _cecb_bulkerase("silence8.wav", 44100, 8, 0.25);
	ASSERT_EQUALS(0, ec);
	file = fopen("silence8.wav", "rb");
	ASSERT("open 8-bit tape", file != NULL);
	fseek(file, 44, SEEK_SET);
	count = fread(data, 1, sizeof(data), file);
	fclose(file);
	ASSERT_EQUALS(sizeof(data), count);
	for (i = 0; i < (int) sizeof(data); i++)
		ASSERT_EQUALS(128, data[i]);

	ec = _cecb_create(&path, "silence8.wav,FILE", FAM_WRITE, 1, 255, 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	size = test_string_size;
	ec = _cecb_write(path, test_string, &size);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_close(path);
	ASSERT_EQUALS(0, ec);

	file = fopen("silence8.wav", "rb");
	ASSERT("reopen 8-bit tape", file != NULL);
	fseek(file, -(long) sizeof(data), SEEK_END);
	count = fread(data, 1, sizeof(data), file);
	fclose(file);
	remove("silence8.wav");
	ASSERT_EQUALS(sizeof(data), count);
	for (i = 0; i < (int) sizeof(data); i++)
		ASSERT_EQUALS(128, data[i]);
}

/* State for writing the slow-tone tape below. */
struct slow_tape
{
	FILE *file;
	unsigned int samples;
	unsigned int zeros;	/* 0 bits written, to place the jitter */
	int stretch;		/* the next 1 bit follows a short 0 bit */
};

/* Write one square cycle of 'length' samples: half high, half low. */
static void slow_cycle(struct slow_tape *t, int length)
{
	int i;

	for (i = 0; i < length; i++)
		put_le(t->file, (unsigned short) (i < length / 2 ? 8000 : -8000), 2);
	t->samples += length;
}

/* Write a byte LSB first. A 1 bit is a 24-sample cycle (1837 Hz at
   44.1 kHz), a 0 bit a 38-sample one (1161 Hz): a ratio of 1.58, like a
   real capture whose tones ran at about 1810 and 1150 Hz. Every 16th 0
   bit is one sample short and the 1 bit after it two samples long, a
   37/26 pair of ratio 1.42, as the capture's tones wander. */
static void slow_byte(struct slow_tape *t, unsigned char byte)
{
	int bit;

	for (bit = 0; bit < 8; bit++)
	{
		if ((byte >> bit) & 1)
		{
			slow_cycle(t, t->stretch ? 26 : 24);
			t->stretch = 0;
		}
		else
		{
			t->stretch = (++t->zeros % 16) == 0;
			slow_cycle(t, t->stretch ? 37 : 38);
		}
	}
}

/* Write a quarter second of silence, a leader and a block. */
static void slow_block(struct slow_tape *t, unsigned char type,
		       const unsigned char *data, int length)
{
	unsigned char checksum = type + length;
	int i;

	for (i = 0; i < 11025; i++)
		put_le(t->file, 0, 2);
	t->samples += 11025;
	for (i = 0; i < 128; i++)
		slow_byte(t, 0x55);
	slow_byte(t, 0x3c);
	slow_byte(t, type);
	slow_byte(t, length);
	for (i = 0; i < length; i++)
	{
		slow_byte(t, data[i]);
		checksum += data[i];
	}
	slow_byte(t, checksum);
	slow_byte(t, 0x55);
}

/* A CoCo's ROM decides each bit by an absolute period limit (a 1 if the
   cycle is shorter than about 620 us), so it reads a tape whose tones
   run slow and close together. cecb finds a leader by the ratio of each
   long and short wave pair, and needs half a second of pairs inside the
   window around -r. With the window at 20% (1.48 to 2.22) the occasional
   1.42 pair split every leader into short pieces and nothing was found;
   at the documented 30% (1.30 to 2.41) the tape reads. */
void test_cecb_wav_slow_tones()
{
	const unsigned char header[15] = {
		'F', 'I', 'L', 'E', ' ', ' ', ' ', ' ', 1, 0xff, 0, 0, 0, 0, 0
	};
	struct slow_tape t = { NULL, 0, 0, 0 };
	cecb_path_id path;
	error_code ec, read_ec, close_ec;
	char buffer[64];
	unsigned int size;
	int i;

	t.file = fopen("slowtone.wav", "wb");
	ASSERT("create slow tone tape", t.file != NULL);
	fwrite("RIFF", 1, 4, t.file);
	put_le(t.file, 0, 4);
	fwrite("WAVEfmt ", 1, 8, t.file);
	put_le(t.file, 16, 4);
	put_le(t.file, 1, 2);
	put_le(t.file, 1, 2);
	put_le(t.file, 44100, 4);
	put_le(t.file, 44100 * 2, 4);
	put_le(t.file, 2, 2);
	put_le(t.file, 16, 2);
	fwrite("data", 1, 4, t.file);
	put_le(t.file, 0, 4);

	slow_block(&t, 0x00, header, sizeof(header));
	slow_block(&t, 0x01, (const unsigned char *) test_string,
		   test_string_size);
	slow_block(&t, 0xff, NULL, 0);
	for (i = 0; i < 11025; i++)
		put_le(t.file, 0, 2);
	t.samples += 11025;

	fseek(t.file, 4, SEEK_SET);
	put_le(t.file, 36 + t.samples * 2, 4);
	fseek(t.file, 40, SEEK_SET);
	put_le(t.file, t.samples * 2, 4);
	fclose(t.file);

	ec = _cecb_open(&path, "slowtone.wav,FILE", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(buffer);
	read_ec = _cecb_read(path, buffer, &size);
	close_ec = _cecb_close(path);
	ASSERT_EQUALS(0, read_ec);
	ASSERT_EQUALS(0, close_ec);
	ASSERT_EQUALS(test_string_size, size);
	ASSERT_MEM_EQUALS(test_string, buffer, size);
	remove("slowtone.wav");
}

/* Ideal cassette audio for the model of the ROM's read routines: one
   sine cycle a bit, 1 bits at 2100 Hz and 0 bits at 1100 Hz times speed,
   as a CoCo writes them; every weak_every'th cycle in a data block can
   have its positive (polarity 1) or negative (-1) half at weak_level. */
struct rom_tape
{
	float *s;
	size_t n, cap;
	double speed, weak_level;
	int weak_every, weak_polarity, in_data;
	long cycles;
};

static void rom_push(struct rom_tape *t, float v)
{
	if (t->n == t->cap)
	{
		t->cap = t->cap ? t->cap * 2 : 65536;
		t->s = realloc(t->s, t->cap * sizeof(*t->s));
	}
	t->s[t->n++] = v;
}

static void rom_cycle(struct rom_tape *t, double hz)
{
	size_t i, n = (size_t)(48000 / (hz * t->speed) + 0.5);
	double pos = 0.5, neg = 0.5, v;

	if (t->weak_every > 0 && t->in_data && ++t->cycles % t->weak_every == 0)
	{
		if (t->weak_polarity > 0)
			pos = t->weak_level;
		else
			neg = t->weak_level;
	}
	for (i = 0; i < n; i++)
	{
		v = sin(2 * 3.14159265358979323846 * (double)i / (double)n);
		rom_push(t, (float)((v >= 0 ? pos : neg) * v));
	}
}

static void rom_byte(struct rom_tape *t, int b)
{
	int i;

	for (i = 0; i < 8; i++, b >>= 1)
		rom_cycle(t, b & 1 ? 2100 : 1100);
}

static void rom_block(struct rom_tape *t, int type, const unsigned char *data, int len)
{
	int i, sum = type + len;

	rom_byte(t, 0x55);
	rom_byte(t, 0x3C);
	rom_byte(t, type);
	rom_byte(t, len);
	for (i = 0; i < len; i++)
	{
		rom_byte(t, data[i]);
		sum += data[i];
	}
	rom_byte(t, sum & 0xFF);
	rom_byte(t, 0x55);
}

/* A 255-byte machine-language file as CSAVEM writes it. */
static void rom_file(struct rom_tape *t)
{
	unsigned char header[15] = "TEST    \x02\x00\x00\x12\x00\x12\x00";
	unsigned char data[255];
	int i;

	for (i = 0; i < 255; i++)
		data[i] = (unsigned char)i;
	for (i = 0; i < 48000 * 0.6; i++)
		rom_push(t, 0);
	for (i = 0; i < 128; i++)
		rom_byte(t, 0x55);
	rom_block(t, 0, header, 15);
	for (i = 0; i < 48000 * 0.6; i++)
		rom_push(t, 0);
	for (i = 0; i < 128; i++)
		rom_byte(t, 0x55);
	t->in_data = 1;
	rom_block(t, 1, data, 255);
	t->in_data = 0;
	rom_block(t, 0xFF, NULL, 0);
	for (i = 0; i < 48000 * 0.3; i++)
		rom_push(t, 0);
}

/* Does the model read the whole file, every checksum good? */
static int rom_reads(struct rom_tape *t, double up_db, double down_db, double start)
{
	cecb_rom_options o;
	cecb_rom_result *r = malloc(sizeof(*r));
	int ok, i;

	_cecb_rom_default_options(&o);
	o.start_s = start;
	if (up_db != 0)
	{
		o.threshold_up = pow(10, up_db / 20);
		o.threshold_down = pow(10, down_db / 20);
	}
	ok = _cecb_rom_decode(t->s, t->n, 48000, &o, r) == 0 && r->nblocks == 3;
	for (i = 0; ok && i < 3; i++)
		ok = r->blocks[i].err == 0;
	ok = ok && r->blocks[2].type == 0xFF && r->blocks[1].data[200] == 200;
	free(r);
	return ok;
}

static int rom_reads_at(double speed, double start)
{
	struct rom_tape t = {0};
	int ok;

	t.speed = speed;
	rom_file(&t);
	ok = rom_reads(&t, 0, 0, start);
	free(t.s);
	return ok;
}

/* The model reads ideal audio where the real ROM does. In MAME, Color
   BASIC 1.2 read it at tape speeds of 0.75 and 1.25 and failed at 0.74
   and 1.27, whatever the start point. */
void test_cecb_rom_speed_limits()
{
	cecb_rom_options o;
	cecb_rom_result *r = malloc(sizeof(*r));
	struct rom_tape t = {0};
	int k;

	t.speed = 1.0;
	rom_file(&t);
	_cecb_rom_default_options(&o);
	ASSERT_EQUALS(0, _cecb_rom_decode(t.s, t.n, 48000, &o, r));
	ASSERT_EQUALS(3, r->nblocks);
	ASSERT_MEM_EQUALS("TEST    ", (char *) r->blocks[0].data, 8);
	ASSERT_EQUALS(8 * (15 + 255 + 3 * 3), r->bits);
	ASSERT("ideal audio has nearly five polls of margin", r->min_margin_us > 4.5 * _cecb_rom_poll_us(&o));
	free(t.s);
	free(r);

	for (k = 0; k < 4; k++)
	{
		ASSERT("reads at 0.75", rom_reads_at(0.75, k * 0.00125));
		ASSERT("reads at 1.25", rom_reads_at(1.25, k * 0.00125));
		ASSERT("fails at 0.74", !rom_reads_at(0.74, k * 0.00125));
		ASSERT("fails at 1.27", !rom_reads_at(1.27, k * 0.00125));
	}
}

static int rom_reads_weak(int polarity, double level_db)
{
	struct rom_tape t = {0};
	int ok;

	t.speed = 1.0;
	t.weak_every = 40;
	t.weak_polarity = polarity;
	t.weak_level = pow(10, level_db / 20);
	rom_file(&t);
	ok = rom_reads(&t, -21, -33, 0);
	free(t.s);
	return ok;
}

/* The comparator, at the levels probed on a real CoCo 1 for single weak
   half cycles: positive halves must reach -21 dBFS, negative -33. */
void test_cecb_rom_comparator()
{
	struct rom_tape t = {0};

	ASSERT("weak positive halves at -20", rom_reads_weak(1, -20));
	ASSERT("too weak at -22", !rom_reads_weak(1, -22));
	ASSERT("weak negative halves at -32", rom_reads_weak(-1, -32));
	ASSERT("too weak at -34", !rom_reads_weak(-1, -34));

	/* With no comparator, weak halves don't matter. */
	t.speed = 1.0;
	t.weak_every = 40;
	t.weak_polarity = 1;
	t.weak_level = pow(10, -40.0 / 20);
	rom_file(&t);
	ASSERT("no comparator", rom_reads(&t, 0, 0, 0));
	free(t.s);
}

/* Silence holds no blocks. */
void test_cecb_rom_silence()
{
	cecb_rom_options o;
	cecb_rom_result *r = malloc(sizeof(*r));
	float *z = calloc(48000 * 2, sizeof(*z));

	_cecb_rom_default_options(&o);
	ASSERT_EQUALS(0, _cecb_rom_decode(z, 48000 * 2, 48000, &o, r));
	ASSERT_EQUALS(0, r->nblocks);
	ASSERT("not ended", r->status != CECB_ROM_ENDED);
	free(z);
	free(r);
}

int main()
{
	remove("test.c10");
	remove("test.cas");
	remove("test8.wav");
	remove("test16.wav");
	remove("test24.wav");
	remove("test32.wav");

	RUN(test_cecb_bulkerase);
	RUN(test_cecb_create);
	RUN(test_cecb_read);
	RUN(test_cecb_readln);
	RUN(test_cecb_machine_language_addresses);
	RUN(test_cecb_rewind);
	RUN(test_cecb_rejected_seek);
	RUN(test_cecb_wav_trailing_chunk);
	RUN(test_cecb_write_read_only);
	RUN(test_cecb_token);
	RUN(test_cecb_bulkerase_header);
	RUN(test_cecb_wav_chunk_before_data);
	RUN(test_cecb_wav_float);
	RUN(test_cecb_wav_silence_before_leader);
	RUN(test_cecb_ncpy_name);
	RUN(test_cecb_cas_last_byte);
	RUN(test_cecb_cas_append_keeps_bits);
	RUN(test_cecb_cas_append_byte_aligned);
	RUN(test_cecb_cas_start_bit);
	RUN(test_cecb_wav_level_square);
	RUN(test_cecb_wav_level_dc_offset);
	RUN(test_cecb_wav_level_fade);
	RUN(test_cecb_wav_level_clipped);
	RUN(test_cecb_wav_level_silence);
	RUN(test_cecb_wav_level_cas);
	RUN(test_cecb_wav8_silence);
	RUN(test_cecb_wav_slow_tones);
	RUN(test_cecb_rom_speed_limits);
	RUN(test_cecb_rom_comparator);
	RUN(test_cecb_rom_silence);

	return TEST_REPORT();
}
