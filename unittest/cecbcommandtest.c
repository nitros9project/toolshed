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

	return TEST_REPORT();
}
