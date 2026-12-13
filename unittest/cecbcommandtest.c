/*
 * ALWAYS BE TESTING!!!
 *
 * ALWAYS BE WRITING MORE TESTS!!!
 *
 * THIS WORK IS **NEVER** DONE!!!
 */

#include "tinytest.h"
#include <toolshed.h>
#include "testposix.h"
#include <sys/stat.h>
#include "commandrun.h"

void test_cecb_command_copy_basic_data()
{
	error_code ec, read_ec, close_ec;
	FILE *file;
	cecb_path_id path;
	cecb_file_stat statbuf;
	const char contents[] = "123\r456\r";
	char result[sizeof(contents)];
	u_int size;
	size_t written;

	file = fopen("cecb_data_source", "wb");
	ASSERT("create BASIC data source", file != NULL);
	written = fwrite(contents, 1, sizeof(contents) - 1, file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(contents) - 1, written);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_bulkerase("cecb_data.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);

	ec = system("../cecb/cecb copy -1ag cecb_data_source cecb_data.cas,DATA > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = _cecb_open(&path, "cecb_data.cas,DATA", FAM_READ);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_gs_fd(path, &statbuf);
	size = sizeof(result);
	read_ec = _cecb_read(path, result, &size);
	close_ec = _cecb_close(path);
	remove("cecb_data_source");
	remove("cecb_data.cas");

	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(0, read_ec);
	ASSERT_EQUALS(0, close_ec);
	ASSERT_EQUALS(1, statbuf.file_type);
	ASSERT_EQUALS(255, statbuf.data_type);
	ASSERT_EQUALS(255, statbuf.gap_flag);
	ASSERT_EQUALS(sizeof(contents) - 1, size);
	ASSERT_MEM_EQUALS(contents, result, size);
}

void test_cecb_command_copy_to_native_directory()
{
	error_code ec;
	FILE *file;
	const unsigned char contents[] = {0x00, 0x01, 0x0a, 0x0d, 0x80, 0xff};
	unsigned char result[sizeof(contents) + 1];
	const char *targets[] = {"cecb_copy_dir", "cecb_copy_dir/"};
	char command[256];
	size_t size;
	int i;

	ec = _cecb_bulkerase("cecb_copy_dir.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	file = fopen("cecb_copy_source", "wb");
	ASSERT("create source file", file != NULL);
	size = fwrite(contents, 1, sizeof(contents), file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(contents), size);
	ASSERT_EQUALS(0, ec);
	ec = system("../cecb/cecb copy -3bg cecb_copy_source cecb_copy_dir.cas,SOURCE > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = system("mkdir -p cecb_copy_dir");
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 2; i++)
	{
		remove("cecb_copy_dir/SOURCE");
		snprintf(command, sizeof(command),
			 "../cecb/cecb copy cecb_copy_dir.cas,SOURCE %s > /dev/null 2>&1",
			 targets[i]);
		ec = system(command);
		ASSERT_EQUALS(0, ec);
		file = fopen("cecb_copy_dir/SOURCE", "rb");
		ASSERT("open extracted file", file != NULL);
		size = fread(result, 1, sizeof(result), file);
		ec = fclose(file);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(sizeof(contents), size);
		ASSERT_MEM_EQUALS(contents, result, sizeof(contents));
	}

	remove("cecb_copy_dir/SOURCE");
	remove("cecb_copy_dir");
	remove("cecb_copy_source");
	remove("cecb_copy_dir.cas");
}

void test_cecb_command_copy_eol_same_type()
{
	error_code ec, close_ec;
	FILE *file;
	coco_path_id path;
	const char contents[] = "FIRST\rSECOND\nTHIRD\r\n";
	char result[sizeof(contents)];
	const char *commands[] = {
		"../cecb/cecb copy -l cecb_eol.cas,SOURCE cecb_eol.cas,DEST > /dev/null 2>&1",
		"../cecb/cecb copy -l cecb_eol_source cecb_eol_dest > /dev/null 2>&1"
	};
	char *destinations[] = {"cecb_eol.cas,DEST", "cecb_eol_dest"};
	u_int size;
	size_t written;
	int i;

	ec = _cecb_bulkerase("cecb_eol.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	remove("cecb_eol_dest");
	file = fopen("cecb_eol_source", "wb");
	ASSERT("create EOL source file", file != NULL);
	written = fwrite(contents, 1, sizeof(contents) - 1, file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(contents) - 1, written);
	ASSERT_EQUALS(0, ec);
	ec = system("../cecb/cecb copy -3ag cecb_eol_source cecb_eol.cas,SOURCE > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 2; i++)
	{
		ec = system(commands[i]);
		ASSERT_EQUALS(0, ec);
		ec = _coco_open(&path, destinations[i], FAM_READ);
		ASSERT_EQUALS(0, ec);
		size = sizeof(result);
		ec = _coco_read(path, result, &size);
		close_ec = _coco_close(path);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(0, close_ec);
		ASSERT_EQUALS(sizeof(contents) - 1, size);
		ASSERT_MEM_EQUALS(contents, result, size);
	}

	remove("cecb_eol_source");
	remove("cecb_eol_dest");
	remove("cecb_eol.cas");
}

void test_cecb_command_copy_detokenize_metadata()
{
	error_code ec, read_ec, close_ec;
	FILE *file;
	cecb_path_id path;
	cecb_file_stat statbuf;
	const char program[] = "10 PRINT \"TEST\"\n";
	char result[sizeof(program)];
	u_int size;
	size_t written;

	file = fopen("cecb_token_source", "wb");
	ASSERT("create BASIC source", file != NULL);
	written = fwrite(program, 1, sizeof(program) - 1, file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(program) - 1, written);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_bulkerase("cecb_token.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	ec = system("../cecb/cecb copy -tbg cecb_token_source cecb_token.cas,TOKENS > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = system("../cecb/cecb copy -k cecb_token.cas,TOKENS cecb_token.cas,TEXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = _cecb_open(&path, "cecb_token.cas,TEXT", FAM_READ);
	ASSERT_EQUALS(0, ec);
	ec = _cecb_gs_fd(path, &statbuf);
	size = sizeof(result);
	read_ec = _cecb_read(path, result, &size);
	close_ec = _cecb_close(path);
	remove("cecb_token_source");
	remove("cecb_token.cas");

	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(0, read_ec);
	ASSERT_EQUALS(0, close_ec);
	ASSERT_EQUALS(sizeof(program) - 1, size);
	ASSERT_MEM_EQUALS(program, result, size);
	ASSERT_EQUALS(0, statbuf.file_type);
	ASSERT_EQUALS(255, statbuf.data_type);
}

/* A Disk BASIC program starts with $FF and a 2-byte size, which -k skips. */
void test_cecb_command_copy_detokenize_disk_basic()
{
	const unsigned char program[] = {
		0xff, 0x00, 0x0a,
		0x26, 0x0b, 0x00, 0x0a, 0x87, ' ', '1', 0x00,
		0x00, 0x00
	};
	const char expected[] = "10 PRINT 1";
	char result[64];
	error_code ec, read_ec, close_ec;
	cecb_path_id path;
	FILE *file;
	u_int size;
	size_t written;
	int status;

	file = fopen("cecb_disk_basic", "wb");
	ASSERT("create Disk BASIC source", file != NULL);
	written = fwrite(program, 1, sizeof(program), file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(program), written);
	ASSERT_EQUALS(0, ec);
	remove("cecb_disk_basic.cas");
	ec = _cecb_bulkerase("cecb_disk_basic.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);

	status = system("../cecb/cecb copy -k cecb_disk_basic cecb_disk_basic.cas,PROG > /dev/null 2>&1");
	ec = _cecb_open(&path, "cecb_disk_basic.cas,PROG", FAM_READ);
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(0, ec);
	size = sizeof(result);
	read_ec = _cecb_read(path, result, &size);
	close_ec = _cecb_close(path);
	remove("cecb_disk_basic");
	remove("cecb_disk_basic.cas");

	ASSERT_EQUALS(0, read_ec);
	ASSERT_EQUALS(0, close_ec);
	ASSERT("the program text", size >= sizeof(expected) - 1);
	ASSERT_MEM_EQUALS(expected, result, sizeof(expected) - 1);
}

static char cecb_dir_output[65536];

/* Put two files on a tape, list it, then list it again cut off at each of
   several places.  Every listing must end, with what was before the cut. */
static void check_cut_tape(const char *tape, int bits)
{
	char command[256];
	struct stat info;
	FILE *fp;
	int status, cut;

	fp = fopen("cecb_dir_source", "wb");
	ASSERT("create a source", fp != NULL);
	fputs("10 PRINT \"HELLO\"\r", fp);
	fclose(fp);

	remove(tape);
	ASSERT_EQUALS(0, _cecb_bulkerase((char *) tape, 44100, bits, 1.0));
	snprintf(command, sizeof(command), "../cecb/cecb copy -0a cecb_dir_source %s,FIRST > /dev/null 2>&1", tape);
	status = system(command);
	ASSERT_EQUALS(0, status);
	snprintf(command, sizeof(command), "../cecb/cecb copy -0a cecb_dir_source %s,SECOND > /dev/null 2>&1", tape);
	status = system(command);
	ASSERT_EQUALS(0, status);

	snprintf(command, sizeof(command), "../cecb/cecb dir %s", tape);
	status = run_command_timed(command, 20, cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the first file", strstr(cecb_dir_output, "  FIRST    0 ($00) A ($ff)\n") != NULL);
	ASSERT("the second file", strstr(cecb_dir_output, "  SECOND   0 ($00) A ($ff)\n") != NULL);

	/* A file cut short keeps the size its header says it has. */
	ASSERT_EQUALS(0, stat(tape, &info));
	for (cut = 1; cut < 10; cut++)
	{
		ASSERT_EQUALS(0, truncate(tape, (off_t) (info.st_size * (10 - cut) / 10)));
		status = run_command_timed(command, 20, cecb_dir_output, sizeof(cecb_dir_output));
		ASSERT("the listing ends", status != COMMAND_TIMED_OUT);
		ASSERT("the listing doesn't crash", status != COMMAND_CRASHED);
	}

	remove(tape);
	remove("cecb_dir_source");
}

void test_cecb_command_dir_cut_tapes()
{
	check_cut_tape("cecb_dir.cas", 0);
	check_cut_tape("cecb_dir8.wav", 8);
	check_cut_tape("cecb_dir16.wav", 16);
	check_cut_tape("cecb_dir24.wav", 24);
	check_cut_tape("cecb_dir32.wav", 32);
}

/* Copy writes new files at the end of a tape, but reads a source
   tape from its start, for WAV as well as CAS. */
void test_cecb_command_copy_out_of_tape()
{
	const char *tapes[] = {"cecb_out.cas", "cecb_out.wav"};
	const int bits[] = {0, 16};
	const char contents[] = "copy me\r";
	char command[128], result[sizeof(contents)];
	error_code ec;
	FILE *file;
	size_t count;
	int i, length;

	file = fopen("cecb_out_source", "wb");
	ASSERT("create source", file != NULL);
	count = fwrite(contents, 1, sizeof(contents) - 1, file);
	fclose(file);
	ASSERT_EQUALS(sizeof(contents) - 1, count);

	for (i = 0; i < 2; i++)
	{
		remove(tapes[i]);
		remove("cecb_out_result");
		ec = _cecb_bulkerase((char *) tapes[i], 44100, bits[i], 0.25);
		ASSERT_EQUALS(0, ec);

		length = snprintf(command, sizeof(command),
				  "../cecb/cecb copy -1ag cecb_out_source %s,OUT > /dev/null 2>&1",
				  tapes[i]);
		ASSERT("command fits", length > 0 && (size_t) length < sizeof(command));
		ec = system(command);
		ASSERT_EQUALS(0, ec);

		length = snprintf(command, sizeof(command),
				  "../cecb/cecb copy %s,OUT cecb_out_result > /dev/null 2>&1",
				  tapes[i]);
		ASSERT("command fits", length > 0 && (size_t) length < sizeof(command));
		ec = system(command);
		ASSERT_EQUALS(0, ec);

		file = fopen("cecb_out_result", "rb");
		ASSERT("copied file exists", file != NULL);
		count = fread(result, 1, sizeof(result), file);
		fclose(file);
		ASSERT_EQUALS(sizeof(contents) - 1, count);
		ASSERT_MEM_EQUALS(contents, result, count);

		remove(tapes[i]);
		remove("cecb_out_result");
	}

	remove("cecb_out_source");
}

/* score grades the files on a tape that cecb itself writes, and says when
   a tape holds no CoCo file at all. */
void test_cecb_command_score()
{
	char output[4096];
	const int bits[] = {8, 16};
	FILE *fp;
	int status, i;

	fp = fopen("cecb_score_source", "wb");
	ASSERT("create a source", fp != NULL);
	fputs("10 PRINT \"HELLO\"\r", fp);
	fclose(fp);

	for (i = 0; i < 2; i++)
	{
		remove("cecb_score.wav");
		ASSERT_EQUALS(0, _cecb_bulkerase("cecb_score.wav", 44100, bits[i], 0.5));
		status = system("../cecb/cecb copy -0a cecb_score_source cecb_score.wav,FIRST > /dev/null 2>&1");
		ASSERT_EQUALS(0, status);
		status = system("../cecb/cecb copy -0a cecb_score_source cecb_score.wav,SECOND > /dev/null 2>&1");
		ASSERT_EQUALS(0, status);

		status = run_command_timed("../cecb/cecb score cecb_score.wav", 60, output, sizeof(output));
		ASSERT_EQUALS(0, status);
		test_text_output(output);
		ASSERT("two files", strstr(output, "cecb_score.wav: 2 files.") != NULL);
		ASSERT("the first", strstr(output, "  FIRST      0    16/16") != NULL);
		ASSERT("the second", strstr(output, "  SECOND     0    16/16") != NULL);
		ASSERT("the tape", strstr(output, "Tape score: 100 ") != NULL);
		ASSERT("both read", strstr(output, "2 of 2 files read from every start") != NULL);
	}

	/* A preset adds each file's playback window. */
	status = run_command_timed("../cecb/cecb score -Pcoco2 cecb_score.wav", 60, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	test_text_output(output);
	ASSERT("the machine", strstr(output, "Model: the CoCo 2, played through a Mac's headphone jack at volume -10.8 dB.") != NULL);
	ASSERT("its levels", strstr(output, "The input switches high above -26.0 dBFS and low below +(-30.0 dBFS), both on positive swings.") != NULL);
	ASSERT("a window column", strstr(output, "window") != NULL);
	ASSERT("still read", strstr(output, "2 of 2 files read from every start") != NULL);
	status = run_command_timed("../cecb/cecb score -P coco1 cecb_score.wav", 60, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	test_text_output(output);
	ASSERT("the CoCo 1", strstr(output, "Model: the CoCo 1, played through a Mac's headphone jack at volume -10.8 dB.") != NULL);
	status = run_command_timed("../cecb/cecb score -Pcoco9 cecb_score.wav", 60, output, sizeof(output));
	ASSERT("an unknown machine", status != 0);

	/* -T up,+down puts both switching levels on positive swings. */
	status = run_command_timed("../cecb/cecb score -T -24,+-32 cecb_score.wav", 60, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	test_text_output(output);
	ASSERT("positive levels", strstr(output, "The input switches high above -24.0 dBFS and low below +(-32.0 dBFS), both on positive swings.") != NULL);
	ASSERT("read with them", strstr(output, "2 of 2 files read from every start") != NULL);
	status = run_command_timed("../cecb/cecb score -T -24,+ cecb_score.wav", 60, output, sizeof(output));
	ASSERT("no down level", status != 0);
	status = run_command_timed("../cecb/cecb score -T -24 cecb_score.wav", 60, output, sizeof(output));
	ASSERT("one level", status != 0);

	/* Silence: no CoCo file. */
	remove("cecb_score.wav");
	ASSERT_EQUALS(0, _cecb_bulkerase("cecb_score.wav", 44100, 16, 2.0));
	status = run_command_timed("../cecb/cecb score cecb_score.wav", 60, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	test_text_output(output);
	ASSERT("no file", strstr(output, "no CoCo file") != NULL);

	/* A missing file is an error. */
	status = run_command_timed("../cecb/cecb score cecb_score_missing.wav", 60, output, sizeof(output));
	ASSERT("missing file", status != 0);

	remove("cecb_score.wav");
	remove("cecb_score_source");
}

/* Run leader on a new tape of bits per sample holding one file, and check
   both leaders (before the header and the data blocks) have level. */
static void check_leader_level(int bits, const char *level, const char *peak)
{
	static char output[8192];
	const char contents[] = "level\r";
	char *first, *second;
	FILE *file;
	size_t count;
	int status;

	remove("cecb_leader.wav");
	file = fopen("cecb_leader_source", "wb");
	ASSERT("create source", file != NULL);
	count = fwrite(contents, 1, sizeof(contents) - 1, file);
	fclose(file);
	ASSERT_EQUALS(sizeof(contents) - 1, count);
	ASSERT_EQUALS(0, _cecb_bulkerase("cecb_leader.wav", 44100, bits, 0.5));
	status = system("../cecb/cecb copy -1a cecb_leader_source cecb_leader.wav,LEVEL > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../cecb/cecb leader cecb_leader.wav", 20, output, sizeof(output));
	remove("cecb_leader.wav");
	remove("cecb_leader_source");
	ASSERT_EQUALS(0, status);

	first = strstr(output, level);
	ASSERT("the first leader's level", first != NULL);
	second = strstr(first + 1, peak);
	ASSERT("the second leader's level", second != NULL);
	ASSERT("both leaders found", strstr(output, "Block length 0.7142 seconds") != NULL);
	ASSERT("the ratio", strstr(output, "Average ratio: 1.905\n") != NULL);
	ASSERT("the high frequency",
	       strstr(output, "max: 2100.0 Hz (21 samples), min: 2100.0 Hz (21 samples)\n") != NULL);
	ASSERT("the low frequency",
	       strstr(output, "max: 1102.5 Hz (40 samples), min: 1102.5 Hz (40 samples)\n") != NULL);
}

/* Leader shows the level of each leader. ToolShed writes a sine of
   25500 of 32768 at 16 bits, a peak of -2.2 dBFS, and 110 of 128 at 8
   bits, -1.3 dBFS. Its RMS is 3 dB under, and it is centred, with no
   DC offset and its positive and negative halves alike. */
void test_cecb_command_leader_level()
{
	check_leader_level(16,
			   "Peak level: -2.2 dBFS (positive -2.2 dBFS, negative -2.2 dBFS)\n"
			   "RMS level: -5.2 dBFS, crest factor: 3.0 dB\n"
			   "RMS range: -5.2 dBFS to -5.2 dBFS over 35 windows of 20 ms\n"
			   "DC offset: +0.00% of full scale\n"
			   "Clipped samples: 0 of 31495\n",
			   "Peak level: -2.2 dBFS");
	check_leader_level(8,
			   "Peak level: -1.3 dBFS (positive -1.3 dBFS, negative -1.3 dBFS)\n"
			   "RMS level: -4.3 dBFS, crest factor: 3.0 dB\n"
			   "RMS range: -4.3 dBFS to -4.3 dBFS over 35 windows of 20 ms\n"
			   "DC offset: +0.00% of full scale\n"
			   "Clipped samples: 0 of 31495\n",
			   "Peak level: -1.3 dBFS");
}

/* Write a host file for a test to copy or patch. */
static int write_test_file(const char *name, const void *data, size_t size)
{
	FILE *fp = fopen(name, "wb");
	size_t count;

	if (fp == NULL)
	{
		return 0;
	}
	count = fwrite(data, 1, size, fp);
	if (fclose(fp) != 0)
	{
		return 0;
	}

	return count == size;
}

/* Read up to capacity bytes of a host file; the result is how many. */
static size_t read_test_file(const char *name, unsigned char *data, size_t capacity)
{
	FILE *fp = fopen(name, "rb");
	size_t count;

	if (fp == NULL)
	{
		return 0;
	}
	count = fread(data, 1, capacity, fp);
	fclose(fp);

	return count;
}

/* Where in a CAS image the 15 byte namefile block of name starts, or -1. */
static long find_cas_header(const unsigned char *image, size_t size, const char *name)
{
	size_t i;

	for (i = 0; i + 18 <= size; i++)
	{
		if (image[i] == 0x3c && image[i + 1] == 0x00 && image[i + 2] == 0x0f
		    && memcmp(image + i + 3, name, 8) == 0)
		{
			return (long) (i + 3);
		}
	}

	return -1;
}

static int file_exists(const char *name)
{
	struct stat info;

	return stat(name, &info) == 0;
}

/* bulkerase makes empty WAV, CAS and C10 tapes, skips other names,
   and fails when it can't make a tape or is given options it can't use. */
void test_cecb_command_bulkerase()
{
	static char output[4096];
	unsigned char header[64];
	struct stat info;
	size_t count;
	int status;

	remove("cecb_be.cas");
	remove("cecb_be.C10");
	remove("cecb_be.wav");
	remove("cecb_be.txt");

	ASSERT("make a CAS tape to erase", write_test_file("cecb_be.cas", "old", 3));
	status = run_command_timed("../cecb/cecb bulkerase cecb_be.cas cecb_be.C10 cecb_be.txt", 20,
				   output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("a CAS tape", strstr(output, "Creating CAS file: cecb_be.cas\n") != NULL);
	ASSERT("a C10 tape", strstr(output, "Creating CAS file: cecb_be.C10\n") != NULL);
	ASSERT("other names are skipped",
	       strstr(output, "Skipping cecb_be.txt, not a WAV, CAS or C10 file.\n") != NULL);
	ASSERT_EQUALS(0, stat("cecb_be.cas", &info));
	ASSERT_EQUALS(0, (int) info.st_size);
	ASSERT_EQUALS(0, stat("cecb_be.C10", &info));
	ASSERT_EQUALS(0, (int) info.st_size);
	ASSERT("no file for a skipped name", !file_exists("cecb_be.txt"));

	/* 0.1 seconds at 11025 Hz is 1102 samples. */
	status = run_command_timed("../cecb/cecb bulkerase -s11025 -b8 -l0.1 cecb_be.wav", 20,
				   output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the WAV tape", strstr(output, "Creating WAV file: cecb_be.wav\n") != NULL);
	ASSERT("the sample rate", strstr(output, "      Sample Rate: 11025\n") != NULL);
	ASSERT("the sample size", strstr(output, "  Bits Per Sample: 8\n") != NULL);
	ASSERT("the silence", strstr(output, "   Silence Length: 0.100000\n") != NULL);
	ASSERT_EQUALS(0, stat("cecb_be.wav", &info));
	ASSERT_EQUALS(44 + 1102, (int) info.st_size);
	count = read_test_file("cecb_be.wav", header, sizeof(header));
	ASSERT_EQUALS(sizeof(header), count);
	ASSERT_MEM_EQUALS("RIFF", header, 4);
	ASSERT_MEM_EQUALS("WAVE", header + 8, 4);
	ASSERT_EQUALS(11025, header[24] | header[25] << 8 | header[26] << 16 | header[27] << 24);
	ASSERT_EQUALS(8, header[34] | header[35] << 8);
	ASSERT_EQUALS(128, header[44]);

	/* A tape that can't be made is an error. */
	status = run_command_timed("../cecb/cecb bulkerase cecb_be_no_such_directory/tape.wav", 20,
				   output, sizeof(output));
	ASSERT("a tape that can't be made fails", status > 0);
	ASSERT("and says so",
	       strstr(output, "cannot open virtual cassette: cecb_be_no_such_directory/tape.wav") != NULL);

	/* Options it can't use are refused before anything is made. */
	remove("cecb_be.wav");
	status = run_command_timed("../cecb/cecb bulkerase -b12 cecb_be.wav", 20, output, sizeof(output));
	ASSERT("-b12 fails", status > 0);
	ASSERT("-b12 is refused", strstr(output, "-b must be 8, 16, 24 or 32") != NULL);
	status = run_command_timed("../cecb/cecb bulkerase -s0 cecb_be.wav", 20, output, sizeof(output));
	ASSERT("-s0 fails", status > 0);
	ASSERT("-s0 is refused", strstr(output, "-s must be a sample rate above 0") != NULL);
	status = run_command_timed("../cecb/cecb bulkerase -l-1 cecb_be.wav", 20, output, sizeof(output));
	ASSERT("-l-1 fails", status > 0);
	ASSERT("-l-1 is refused", strstr(output, "-l must not be negative") != NULL);
	ASSERT("no tape for refused options", !file_exists("cecb_be.wav"));

	remove("cecb_be.cas");
	remove("cecb_be.C10");
}

/* fstat shows each field of a file's namefile block, including values
   Color BASIC doesn't write, and fails if any file it is given fails. */
void test_cecb_command_fstat()
{
	static char output[4096];
	static unsigned char image[8192];
	/* One segment of two bytes at $0E00, run at $0E10. */
	const unsigned char program[] = {0x00, 0x00, 0x02, 0x0e, 0x00, 0x41, 0x42,
					 0xff, 0x00, 0x00, 0x0e, 0x10};
	unsigned char sum;
	size_t size;
	long header;
	int status, i;

	remove("cecb_fstat.cas");
	ASSERT("make the program", write_test_file("cecb_fstat_ml", program, sizeof(program)));
	ASSERT("make the text", write_test_file("cecb_fstat_text", "X\r", 2));
	ASSERT_EQUALS(0, _cecb_bulkerase("cecb_fstat.cas", 0, 0, 0));
	status = system("../cecb/cecb copy -2bn cecb_fstat_ml cecb_fstat.cas,ML > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = system("../cecb/cecb copy -3ag cecb_fstat_text cecb_fstat.cas,TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../cecb/cecb fstat cecb_fstat.cas,ML cecb_fstat.cas,TXT cecb_fstat_text",
				   20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the program",
	       strstr(output, "File Information for cecb_fstat.cas,ML\n"
			      "  File type            : M/L Program ($02)\n"
			      "  Data type            : Binary ($00)\n"
			      "  Gap type             : No ($00)\n"
			      "  ML Load Address      : 3584 ($0e00)\n"
			      "  ML Execution Address : 3600 ($0e10)\n") != NULL);
	ASSERT("the text",
	       strstr(output, "File Information for cecb_fstat.cas,TXT\n"
			      "  File type            : Text Editor Source ($03)\n"
			      "  Data type            : ASCII ($ff)\n"
			      "  Gap type             : Yes ($ff)\n") != NULL);
	ASSERT("a host file", strstr(output, "Not cassette type file.\n") != NULL);

	/* A file type, data type and gap flag Color BASIC doesn't write,
	   on the third file of the tape. */
	status = system("../cecb/cecb copy -1bg cecb_fstat_text cecb_fstat.cas,ODD > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	size = read_test_file("cecb_fstat.cas", image, sizeof(image));
	ASSERT("the tape fits", size > 0 && size < sizeof(image));
	header = find_cas_header(image, size, "ODD     ");
	ASSERT("the ODD namefile block", header >= 0);
	image[header + 8] = 0x07;
	image[header + 9] = 0x01;
	image[header + 10] = 0x80;
	sum = 0x00 + 0x0f;
	for (i = 0; i < 15; i++)
	{
		sum += image[header + i];
	}
	image[header + 15] = sum;
	ASSERT("write the tape back", write_test_file("cecb_fstat.cas", image, size));

	status = run_command_timed("../cecb/cecb fstat cecb_fstat.cas,ODD", 20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("unknown values are shown in hex",
	       strstr(output, "  File type            : $7\n"
			      "  Data type            : $1\n"
			      "  Gap type             : $80\n") != NULL);

	/* A file that isn't there fails, wherever it is on the command line. */
	status = run_command_timed("../cecb/cecb fstat cecb_fstat.cas,NOPE cecb_fstat.cas,ML", 20,
				   output, sizeof(output));
	ASSERT("a missing first file fails", status > 0);
	ASSERT("the missing file is named", strstr(output, "cecb_fstat.cas,NOPE: error") != NULL);
	ASSERT("the rest are still shown", strstr(output, "M/L Program ($02)") != NULL);
	status = run_command_timed("../cecb/cecb fstat cecb_fstat.cas,ML cecb_fstat.cas,NOPE", 20,
				   output, sizeof(output));
	ASSERT("a missing last file fails", status > 0);

	remove("cecb_fstat.cas");
	remove("cecb_fstat_ml");
	remove("cecb_fstat_text");
}

/* dumpblock lists every block of CAS and WAV tapes, and carries on past
   a checksum that doesn't match. */
void test_cecb_command_dumpblock()
{
	static char output[8192];
	static unsigned char image[8192];
	size_t size, i;
	int status, damaged = 0;

	remove("cecb_db.cas");
	remove("cecb_db.wav");
	ASSERT("make the text", write_test_file("cecb_db_text", "X\r", 2));
	ASSERT_EQUALS(0, _cecb_bulkerase("cecb_db.cas", 0, 0, 0));
	status = system("../cecb/cecb copy -3ag cecb_db_text cecb_db.cas,TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../cecb/cecb dumpblock -t cecb_db.cas", 20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the tape", strstr(output, "Scanning blocks in: cecb_db.cas\nFormat: CAS/C10\n") != NULL);
	ASSERT("the namefile block",
	       strstr(output, "Block: Type=0x00, Len=15, CKSUM=0xb0, End Byte=160, End Bit=0\n") != NULL);
	ASSERT("its contents",
	       strstr(output, "00000000  5458 5420 2020 2020 03ff ff00 0000 00   TXT     .......") != NULL);
	ASSERT("the data block",
	       strstr(output, "Block: Type=0x01, Len=2, CKSUM=0x68, End Byte=449, End Bit=0\n") != NULL);
	ASSERT("its contents", strstr(output, "00000000  580d ") != NULL);
	ASSERT("the end of file block",
	       strstr(output, "Block: Type=0xff, Len=0, CKSUM=0xff, End Byte=595, End Bit=0\n") != NULL);

	/* A second file starts on a byte of its own, so each of its blocks
	   ends where the first file's do, one file further on: 607 bytes,
	   with the trailing silence. */
	status = system("../cecb/cecb copy -3ag cecb_db_text cecb_db.cas,TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../cecb/cecb dumpblock -t cecb_db.cas", 20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the second namefile block",
	       strstr(output, "Block: Type=0x00, Len=15, CKSUM=0xb0, End Byte=767, End Bit=0\n") != NULL);
	ASSERT("the second end of file block",
	       strstr(output, "Block: Type=0xff, Len=0, CKSUM=0xff, End Byte=1202, End Bit=0\n") != NULL);
	ASSERT("no block ends part way through a byte", strstr(output, "End Bit=128") == NULL);

	/* Change the data, not the checksum. */
	size = read_test_file("cecb_db.cas", image, sizeof(image));
	ASSERT("the tape fits", size > 0 && size < sizeof(image));
	for (i = 0; i + 5 <= size; i++)
	{
		if (image[i] == 0x3c && image[i + 1] == 0x01 && image[i + 2] == 0x02
		    && image[i + 3] == 'X' && image[i + 4] == '\r')
		{
			image[i + 3] = 'Y';
			damaged = 1;
			break;
		}
	}
	ASSERT("the data block is found", damaged);
	ASSERT("write the tape back", write_test_file("cecb_db.cas", image, size));

	status = run_command_timed("../cecb/cecb dumpblock -t cecb_db.cas", 20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the bad checksum", strstr(output, "Block: Type=0x01, Len=2, CKSUM Error=0x68 ") != NULL);
	ASSERT("the block as read", strstr(output, "00000000  590d ") != NULL);
	ASSERT("the blocks after it", strstr(output, "Block: Type=0xff, Len=0") != NULL);

	/* A WAV tape gives the sample each block ends at. */
	ASSERT_EQUALS(0, _cecb_bulkerase("cecb_db.wav", 22050, 16, 0.5));
	status = system("../cecb/cecb copy -3ag cecb_db_text cecb_db.wav,TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../cecb/cecb dumpblock -t cecb_db.wav", 20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the WAV tape", strstr(output, "Format: WAV\n") != NULL);
	ASSERT("the namefile block", strstr(output, "Block: Type=0x00, Len=15, CKSUM=0xb0, End Sample=") != NULL);
	ASSERT("the end of file block", strstr(output, "Block: Type=0xff, Len=0, CKSUM=0xff, End Sample=") != NULL);

	/* It takes one tape. */
	status = run_command_timed("../cecb/cecb dumpblock cecb_db.cas cecb_db.wav", 20, output, sizeof(output));
	ASSERT_EQUALS(1, status);
	ASSERT("a second tape is refused", strstr(output, "unexpected argument 'cecb_db.wav'") != NULL);
	status = run_command_timed("../cecb/cecb dumpblock cecb_db_missing.cas", 20, output, sizeof(output));
	ASSERT_EQUALS(1, status);
	ASSERT("a missing tape", strstr(output, "`cecb_db_missing.cas`: open error") != NULL);

	remove("cecb_db.cas");
	remove("cecb_db.wav");
	remove("cecb_db_text");
}

/* Copying to a name already on the tape adds a second file of that
   name; it used to take the first for a directory and name the second
   by adding the source's name to it. */
void test_cecb_command_copy_same_name()
{
	static char output[4096];
	char *first;
	int status;

	remove("cecb_same.cas");
	ASSERT("make the text", write_test_file("cecb_same_text", "X\r", 2));
	ASSERT_EQUALS(0, _cecb_bulkerase("cecb_same.cas", 0, 0, 0));
	status = system("../cecb/cecb copy -3ag cecb_same_text cecb_same.cas,TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = system("../cecb/cecb copy -3ag cecb_same_text cecb_same.cas,TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../cecb/cecb dir cecb_same.cas", 20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	first = strstr(output, "  TXT      3 ($03) A ($ff)\n");
	ASSERT("the first file", first != NULL);
	ASSERT("the second file", strstr(first + 1, "  TXT      3 ($03) A ($ff)\n") != NULL);
	ASSERT("no name made from the source", strstr(output, "TXTcecb_") == NULL);

	remove("cecb_same.cas");
	remove("cecb_same_text");
}

/* cecb fails for a command it doesn't have, and an error code that an
   exit status can't hold, such as copy's -1, still exits with 1. */
void test_cecb_command_exit_status()
{
	static char output[4096];
	const unsigned char program[] = {0x00, 0x00, 0x01, 0x0e, 0x00, 0x41,
					 0x00, 0x00, 0x01, 0x0f, 0x00, 0x42,
					 0xff, 0x00, 0x00, 0x0e, 0x00};
	int status;

	status = run_command_timed("../cecb/cecb nosuchcommand", 20, output, sizeof(output));
	ASSERT_EQUALS(1, status);
	ASSERT("the command is named", strstr(output, "cecb: unknown command 'nosuchcommand'") != NULL);

	/* Two segments into a machine language file fails with -1. */
	remove("cecb_exit.cas");
	ASSERT("make the program", write_test_file("cecb_exit_ml", program, sizeof(program)));
	ASSERT_EQUALS(0, _cecb_bulkerase("cecb_exit.cas", 0, 0, 0));
	status = run_command_timed("../cecb/cecb copy -2bn cecb_exit_ml cecb_exit.cas,ML", 20,
				   output, sizeof(output));
	ASSERT_EQUALS(1, status);
	ASSERT("the error", strstr(output, "Error: -1") != NULL);

	remove("cecb_exit.cas");
	remove("cecb_exit_ml");
}

/* copy -f decodes S-records onto a tape as a machine language program, and
   copy -s encodes it back; decb list -s encodes it too. */
void test_cecb_command_copy_srec()
{
	static const char srec[] = "S00600004844521B\nS1063000AABBCC98\nS10440007E3D\nS9033001CB\n";
	static const unsigned char binary[] = {
		0x00, 0x00, 0x03, 0x30, 0x00, 0xAA, 0xBB, 0xCC,
		0x00, 0x00, 0x01, 0x40, 0x00, 0x7E,
		0xFF, 0x00, 0x00, 0x30, 0x01
	};
	static const unsigned char single[] = {
		0x00, 0x00, 0x03, 0x30, 0x00, 0xAA, 0xBB, 0xCC,
		0xFF, 0x00, 0x00, 0x30, 0x01
	};
	unsigned char back[256];
	size_t got;
	int status;
	error_code ec;

	remove("cecb_srec.bin");
	remove("cecb_srec_back.s19");
	ec = _cecb_bulkerase("cecb_srec.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(1, write_test_file("cecb_srec.s19", srec, sizeof(srec) - 1));

	status = run_command_timed("../cecb/cecb copy -f cecb_srec.s19 cecb_srec.cas,PROG", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../cecb/cecb dir cecb_srec.cas", 20, cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("a machine language program", strstr(cecb_dir_output, "PROG     2") != NULL);

	status = run_command_timed("../cecb/cecb copy cecb_srec.cas,PROG cecb_srec.bin", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	got = read_test_file("cecb_srec.bin", back, sizeof(back));
	ASSERT_EQUALS(sizeof(binary), got);
	ASSERT_EQUALS(0, memcmp(binary, back, sizeof(binary)));

	status = run_command_timed("../cecb/cecb copy -s cecb_srec.cas,PROG cecb_srec_back.s19", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	got = read_test_file("cecb_srec_back.s19", back, sizeof(back) - 1);
	back[got] = '\0';
	ASSERT("the S1 records", strstr((char *) back, "S1063000AABBCC98") != NULL
	       && strstr((char *) back, "S10440007E3D") != NULL);
	ASSERT("the S9 record", strstr((char *) back, "S9033001CB") != NULL);

	status = run_command_timed("../decb/decb list -s cecb_srec.cas,PROG", 20, cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS("S1063000AABBCC98\nS10440007E3D\nS9033001CB\n", cecb_dir_output);

	/* A program saved with no gaps is one block, which list -s gives its
	   load and exec addresses. */
	ASSERT_EQUALS(1, write_test_file("cecb_srec.bin", single, sizeof(single)));
	status = run_command_timed("../cecb/cecb copy -2 -b -n cecb_srec.bin cecb_srec.cas,ONE", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../decb/decb list -s cecb_srec.cas,ONE", 20, cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS("S1063000AABBCC98\nS9033001CB\n", cecb_dir_output);

	remove("cecb_srec.cas");
	remove("cecb_srec.s19");
	remove("cecb_srec_back.s19");
	remove("cecb_srec.bin");
}

/* A damaged S-record file is refused with the code of what is wrong, and
   puts nothing on the tape. */
void test_cecb_command_copy_srec_errors()
{
	static const char bad_checksum[] = "S1063000AABBCC99\nS9033001CB\n";
	static const char header_only[] = "S00600004844521B\n";
	int status;
	error_code ec;

	ec = _cecb_bulkerase("cecb_srec.cas", 0, 0, 0);
	ASSERT_EQUALS(0, ec);

	ASSERT_EQUALS(1, write_test_file("cecb_srec.s19", bad_checksum, sizeof(bad_checksum) - 1));
	status = run_command_timed("../cecb/cecb copy -f cecb_srec.s19 cecb_srec.cas,BAD", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(EOS_CRC, status);
	ASSERT("the line", strstr(cecb_dir_output, "S-record line 1: bad checksum") != NULL);

	ASSERT_EQUALS(1, write_test_file("cecb_srec.s19", header_only, sizeof(header_only) - 1));
	status = run_command_timed("../cecb/cecb copy -f cecb_srec.s19 cecb_srec.cas,BAD", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("the reason", strstr(cecb_dir_output, "no S1 records") != NULL);

	/* Text is not a binary to encode. */
	ASSERT_EQUALS(1, write_test_file("cecb_srec.s19", header_only, sizeof(header_only) - 1));
	status = run_command_timed("../cecb/cecb copy -s cecb_srec.s19 cecb_srec_back.s19", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("the reason", strstr(cecb_dir_output, "is not a block or a postamble") != NULL);
	ASSERT_EQUALS(0, file_exists("cecb_srec_back.s19"));

	status = run_command_timed("../cecb/cecb dir cecb_srec.cas", 20, cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("nothing on the tape", strstr(cecb_dir_output, "BAD") == NULL);

	remove("cecb_srec.cas");
	remove("cecb_srec.s19");
}

/* dir lists several tapes in order, and stops at one it cannot open, having
   listed the ones before it. */
void test_cecb_command_dir_several_tapes()
{
	FILE *file;
	int status;
	char *first, *second;

	file = fopen("cecb_dirs_source", "wb");
	ASSERT("create the source", file != NULL);
	fputs("hello\n", file);
	fclose(file);
	remove("cecb_dirs_one.cas");
	remove("cecb_dirs_two.cas");
	remove("cecb_dirs_missing.cas");
	ASSERT_EQUALS(0, system("../cecb/cecb bulkerase cecb_dirs_one.cas > /dev/null 2>&1"));
	ASSERT_EQUALS(0, system("../cecb/cecb bulkerase cecb_dirs_two.cas > /dev/null 2>&1"));
	ASSERT_EQUALS(0, system("../cecb/cecb copy -2b cecb_dirs_source cecb_dirs_one.cas,AAA > /dev/null 2>&1"));
	ASSERT_EQUALS(0, system("../cecb/cecb copy -2b cecb_dirs_source cecb_dirs_one.cas,BBB > /dev/null 2>&1"));
	ASSERT_EQUALS(0, system("../cecb/cecb copy -1a cecb_dirs_source cecb_dirs_two.cas,CCC > /dev/null 2>&1"));

	status = run_command_timed("../cecb/cecb dir cecb_dirs_one.cas cecb_dirs_two.cas", 20, cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	first = strstr(cecb_dir_output, "Directory of: cecb_dirs_one.cas\n");
	second = strstr(cecb_dir_output, "Directory of: cecb_dirs_two.cas\n");
	ASSERT("both tapes, in order", first != NULL && second != NULL && first < second);
	ASSERT("the first tape's files",
	       strstr(cecb_dir_output, "  AAA      2 ($02) B ($00)\n  BBB      2 ($02) B ($00)\n") != NULL &&
	       strstr(cecb_dir_output, "BBB") < second);
	ASSERT("the second tape's file", strstr(cecb_dir_output, "  CCC      1 ($01) A ($ff)\n") > second);

	status = run_command_timed("../cecb/cecb dir cecb_dirs_one.cas cecb_dirs_missing.cas cecb_dirs_two.cas", 20,
				   cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT("a missing tape fails", status > 0);
	ASSERT("the tape before is listed", strstr(cecb_dir_output, "Directory of: cecb_dirs_one.cas\n") != NULL);
	ASSERT("the missing tape is named", strstr(cecb_dir_output, "'cecb_dirs_missing.cas'") != NULL);
	ASSERT("the tape after is not", strstr(cecb_dir_output, "cecb_dirs_two.cas") == NULL);

	status = run_command_timed("../cecb/cecb dir", 20, cecb_dir_output, sizeof(cecb_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("no tape shows the syntax", strstr(cecb_dir_output, "Syntax: dir") != NULL);

	remove("cecb_dirs_one.cas");
	remove("cecb_dirs_two.cas");
	remove("cecb_dirs_source");
}

int main()
{
	RUN(test_cecb_command_copy_basic_data);
	RUN(test_cecb_command_copy_to_native_directory);
	RUN(test_cecb_command_copy_eol_same_type);
	RUN(test_cecb_command_copy_detokenize_metadata);
	RUN(test_cecb_command_copy_detokenize_disk_basic);
	RUN(test_cecb_command_dir_cut_tapes);
	RUN(test_cecb_command_copy_out_of_tape);
	RUN(test_cecb_command_score);
	RUN(test_cecb_command_leader_level);
	RUN(test_cecb_command_bulkerase);
	RUN(test_cecb_command_fstat);
	RUN(test_cecb_command_dumpblock);
	RUN(test_cecb_command_copy_same_name);
	RUN(test_cecb_command_exit_status);
	RUN(test_cecb_command_copy_srec);
	RUN(test_cecb_command_copy_srec_errors);
	RUN(test_cecb_command_dir_several_tapes);

	return TEST_REPORT();
}
