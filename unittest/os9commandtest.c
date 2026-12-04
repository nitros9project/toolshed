/*
 * ALWAYS BE TESTING!!!
 *
 * ALWAYS BE WRITING MORE TESTS!!!
 *
 * THIS WORK IS **NEVER** DONE!!!
 */

#include "tinytest.h"
#include <toolshed.h>
#include <utime.h>
#include <time.h>
#include "testposix.h"
#include "imagedamage.h"
#include "commandrun.h"

/* Enough for the 40 track images of the gap tests */
#define GAP_IMAGE_MAX	(40 * 18 * 256)

void test_os9_command_format()
{
	error_code ec;
	native_path_id nativepath;
	u_int size;

	ec = system("../os9/os9 format -e test.dsk -l65000 > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	
	ec = _native_open(&nativepath, "test.dsk", FAM_READ);
	ASSERT_EQUALS(0, ec);

	ec = _native_gs_size(nativepath, &size);	
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(65000*256, size);

	ec = _native_close(nativepath);
	ASSERT_EQUALS(0, ec);
	
	ec = _os9_makdir("test.dsk,/CMDS");
	ASSERT_EQUALS(0, ec);
}

void test_os9_command_copy_metadata()
{
	error_code ec;
	struct stat native_stat;
	os9_path_id os9path;
	fd_stats os9_fstat;
	int os9_fstat_size = sizeof(os9_fstat);
	fd_stats converted_native_fstat = {0};

	/* Detect reproducible build */
	char *sde_env = getenv("SOURCE_DATE_EPOCH");
	int use_sde = 0;
	time_t sde_val = 0;
	if (sde_env != NULL) {
		char *endptr;
		sde_val = strtoll(sde_env, &endptr, 10);
		if (*endptr == '\0' && sde_val >= 0) {
			use_sde = 1;
		}
	}
 
	/* Create a file on the disk image with known content */
	ec = _os9_create(&os9path, "test.dsk,meta.txt",
	                 FAM_READ | FAM_WRITE, FAP_READ | FAP_WRITE);
	ASSERT_EQUALS(0, ec);
	char *buf = "hello";
	u_int size = strlen(buf);
	ec = _os9_write(os9path, buf, &size);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(os9path);
	ASSERT_EQUALS(0, ec);
 
	/* Set the OS9 file's modification date to a fixed date in the 1980s:
	 * January 15, 1987 at 10:30 (OS9 fd_dat: year, month, day, hour, min).
	 * January is chosen to avoid DST ambiguity in the mktime round-trip. */
	ec = _os9_open(&os9path, "test.dsk,meta.txt", FAM_READ | FAM_WRITE);
	ASSERT_EQUALS(0, ec);
	ec = _os9_gs_fd(os9path, os9_fstat_size, &os9_fstat);
	ASSERT_EQUALS(0, ec);
	os9_fstat.fd_dat[0] = 87;  /* year: 1987 (years since 1900) */
	os9_fstat.fd_dat[1] = 1;   /* month: January */
	os9_fstat.fd_dat[2] = 15;  /* day */
	os9_fstat.fd_dat[3] = 10;  /* hour */
	os9_fstat.fd_dat[4] = 30;  /* minute */
	ec = _os9_ss_fd(os9path, os9_fstat_size, &os9_fstat);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(os9path);
	ASSERT_EQUALS(0, ec);
 
	/* Copy from OS9 image to native filesystem */
	ec = system("../os9/os9 copy test.dsk,meta.txt meta_out.txt > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
 
	/* Read the OS9 file's modification time */
	ec = _os9_open(&os9path, "test.dsk,meta.txt", FAM_READ);
	ASSERT_EQUALS(0, ec);
	ec = _os9_gs_fd(os9path, os9_fstat_size, &os9_fstat);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(os9path);
	ASSERT_EQUALS(0, ec);
 
	/* Check that the native file's mtime matches the OS9 last_modified_time */
	ec = stat("meta_out.txt", &native_stat);
	ASSERT_EQUALS(0, ec);
	UnixToOS9Time(native_stat.st_mtime, (char *) converted_native_fstat.fd_dat);
	
// 	fprintf(stderr, "os9_fstat.fd_dat: %d %d %d %d %d\n", os9_fstat.fd_dat[0], os9_fstat.fd_dat[1],os9_fstat.fd_dat[2], os9_fstat.fd_dat[3], os9_fstat.fd_dat[4]);
// 	fprintf(stderr, "converted_native_fstat.fd_dat: %d %d %d %d %d\n", converted_native_fstat.fd_dat[0], converted_native_fstat.fd_dat[1],converted_native_fstat.fd_dat[2], converted_native_fstat.fd_dat[3], converted_native_fstat.fd_dat[4]);
	
	if (use_sde) {
		/* Reproducible mode: Destination is pinned to SOURCE_DATE_EPOCH */
		ASSERT_EQUALS(sde_val, native_stat.st_mtime);

		struct tm *expected_tm = gmtime(&sde_val);
		fd_stats expected_from_sde = {0};
		expected_from_sde.fd_dat[0] = expected_tm->tm_year;
		expected_from_sde.fd_dat[1] = expected_tm->tm_mon + 1;
		expected_from_sde.fd_dat[2] = expected_tm->tm_mday;
		expected_from_sde.fd_dat[3] = expected_tm->tm_hour;
		expected_from_sde.fd_dat[4] = expected_tm->tm_min;

		ASSERT_MEM_EQUALS(expected_from_sde.fd_dat, converted_native_fstat.fd_dat, 5);
	} else {
		ASSERT_MEM_EQUALS(os9_fstat.fd_dat, converted_native_fstat.fd_dat, 5);
	}

	/* Change the native file's mtime to a different fixed date:
     * March 3, 1984 at 14:15 */
    struct utimbuf native_utime;
    struct tm native_tm;
    memset(&native_tm, 0, sizeof(native_tm));
    native_tm.tm_year = 84;  /* 1984 */
    native_tm.tm_mon  = 2;   /* March */
    native_tm.tm_mday = 3;
    native_tm.tm_hour = 14;
    native_tm.tm_min  = 15;
    native_tm.tm_isdst = -1;
    native_utime.modtime = mktime(&native_tm);
    native_utime.actime  = native_utime.modtime;
    ec = utime("meta_out.txt", &native_utime);
    ASSERT_EQUALS(0, ec);

    /* Copy native file back into the disk image */
    ec = system("../os9/os9 copy meta_out.txt test.dsk,meta_back.txt > /dev/null 2>&1");
    ASSERT_EQUALS(0, ec);

    /* Read the OS9 file's modification time */
    fd_stats os9_back_fstat;
    ec = _os9_open(&os9path, "test.dsk,meta_back.txt", FAM_READ);
    ASSERT_EQUALS(0, ec);
    ec = _os9_gs_fd(os9path, os9_fstat_size, &os9_back_fstat);
    ASSERT_EQUALS(0, ec);
    ec = _os9_close(os9path);
    ASSERT_EQUALS(0, ec);

    /* Check that the OS9 file's mtime matches the native file's mtime */
    fd_stats expected_back_fstat = {0};
	if (use_sde) {
		UnixToOS9Time(sde_val, (char *) expected_back_fstat.fd_dat);
	} else {
		UnixToOS9Time(native_utime.modtime, (char *) expected_back_fstat.fd_dat);
	}

// 	fprintf(stderr, "os9_back_fstat.fd_dat: %d %d %d %d %d\n", os9_back_fstat.fd_dat[0], os9_back_fstat.fd_dat[1],os9_back_fstat.fd_dat[2], os9_back_fstat.fd_dat[3], os9_back_fstat.fd_dat[4]);
// 	fprintf(stderr, "expected_back_fstat.fd_dat: %d %d %d %d %d\n", expected_back_fstat.fd_dat[0], expected_back_fstat.fd_dat[1],expected_back_fstat.fd_dat[2], expected_back_fstat.fd_dat[3], expected_back_fstat.fd_dat[4]);

    ASSERT_MEM_EQUALS(expected_back_fstat.fd_dat, os9_back_fstat.fd_dat, 5);

	remove("meta_out.txt");
}

void test_os9_command_copy_exit_status()
{
	error_code ec;
	FILE *file;
	coco_path_id path;
	const char contents[] = "copy status regression\n";
	char result[sizeof(contents)];
	size_t written;
	u_int size;
	int i;
	const char *commands[] = {
		"../os9/os9 copy copy_status_source copy_status.dsk,ONE.TXT > /dev/null 2>&1",
		"../os9/os9 copy copy_status_missing copy_status.dsk,MISSING.TXT > /dev/null 2>&1",
		"../os9/os9 copy copy_status_source copy_status.dsk,ONE.TXT > /dev/null 2>&1",
		"../os9/os9 copy copy_status_missing copy_status_source copy_status.dsk, > /dev/null 2>&1",
		"../os9/os9 copy -r copy_status_source copy_status_missing copy_status.dsk, > /dev/null 2>&1"
	};
	const int expected[] = {0, EOS_PNNF, EOS_FAE, EOS_PNNF, EOS_PNNF};

	ec = system("../os9/os9 format -e copy_status.dsk -l630 > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	remove("copy_status_missing");
	file = fopen("copy_status_source", "wb");
	ASSERT("create copy source", file != NULL);
	written = fwrite(contents, 1, sizeof(contents) - 1, file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(contents) - 1, written);
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 5; i++)
	{
		ec = system(commands[i]);
		ASSERT_EQUALS(1, WIFEXITED(ec));
		ec = WEXITSTATUS(ec);
		ASSERT_EQUALS(expected[i], ec);

		/* A failed source must not prevent a later valid source from copying. */
		if (i == 3)
		{
			ec = _coco_open(&path, "copy_status.dsk,copy_status_source", FAM_READ);
			ASSERT_EQUALS(0, ec);
			size = sizeof(result);
			ec = _coco_read(path, result, &size);
			_coco_close(path);
			ASSERT_EQUALS(0, ec);
			ASSERT_EQUALS(sizeof(contents) - 1, size);
			ASSERT_MEM_EQUALS(contents, result, size);
		}
	}

	remove("copy_status_source");
	remove("copy_status.dsk");
}

/* A format that fails must report it, and leave an existing image alone. */
void test_os9_command_format_rejects_bad_t0s()
{
	FILE *file;
	int ec;

	file = fopen("bad_t0.dsk", "wb");
	ASSERT("create existing image", file != NULL);
	fputs("keep", file);
	fclose(file);

	ec = system("../os9/os9 format -q -st18 -sz19 bad_t0.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(1, WIFEXITED(ec));
	ASSERT_NEQUALS(0, WEXITSTATUS(ec));

	file = fopen("bad_t0.dsk", "rb");
	ASSERT("reopen existing image", file != NULL);
	ASSERT_EQUALS(0, fseek(file, 0, SEEK_END));
	ASSERT_EQUALS(4, ftell(file));
	fclose(file);
	ec = remove("bad_t0.dsk");
	ASSERT_EQUALS(0, ec);

}

/* A root directory past T0S must still be identified as an OS-9 image, or the
 * tools treat the disk as Disk BASIC. Copy a file in and back out to prove it.
 */
void test_os9_command_root_past_short_t0()
{
	const char *formats[] = {
		"../os9/os9 format -q -t4 -ds -st18 -sz1 min_t0.dsk > /dev/null 2>&1",
		"../os9/os9 format -q -t4 -ds -st18 -sz2 min_t0.dsk > /dev/null 2>&1",
		"../os9/os9 format -q -e -k -t4 -ds -st18 -sz2 min_t0.dsk > /dev/null 2>&1",
		"../os9/os9 format -q -dr -t8 -ds -st18 -sz14 min_t0.dsk > /dev/null 2>&1"
	};
	const char contents[] = "root past track 0\n";
	char result[sizeof(contents)];
	FILE *file;
	size_t count;
	int ec, i;

	file = fopen("min_t0_source", "wb");
	ASSERT("create copy source", file != NULL);
	count = fwrite(contents, 1, sizeof(contents) - 1, file);
	fclose(file);
	ASSERT_EQUALS(sizeof(contents) - 1, count);

	for (i = 0; i < 4; i++)
	{
		remove("min_t0.dsk");
		remove("min_t0_result");
		ec = system(formats[i]);
		ASSERT_EQUALS(0, ec);
		ec = system("../os9/os9 dir min_t0.dsk, > /dev/null 2>&1");
		ASSERT_EQUALS(0, ec);
		ec = system("../os9/os9 copy min_t0_source min_t0.dsk,FILE > /dev/null 2>&1");
		ASSERT_EQUALS(0, ec);
		ec = system("../os9/os9 copy min_t0.dsk,FILE min_t0_result > /dev/null 2>&1");
		ASSERT_EQUALS(0, ec);
		file = fopen("min_t0_result", "rb");
		ASSERT("open copy result", file != NULL);
		count = fread(result, 1, sizeof(result), file);
		fclose(file);
		ASSERT_EQUALS(sizeof(contents) - 1, count);
		ASSERT_MEM_EQUALS(contents, result, count);
	}

	remove("min_t0.dsk");
	remove("min_t0_result");
	remove("min_t0_source");
}

void test_os9_command_no_comma_spec()
{
	error_code ec;
	os9_path_id path;
	char *filename = NULL;
	int i;
	const char *const commands[] = {
		"../os9/os9 del no_comma.dsk > /dev/null 2>&1",
		"../os9/os9 attr no_comma.dsk > /dev/null 2>&1",
		"../os9/os9 attr -e no_comma.dsk > /dev/null 2>&1",
		"../os9/os9 attr no_comma.dsk no_comma.dsk,KEEP > /dev/null 2>&1",
		"../os9/os9 attr no_comma.dsk,KEEP no_comma.dsk > /dev/null 2>&1",
		"../os9/os9 attr no_comma.dsk,NOPE no_comma.dsk > /dev/null 2>&1",
		"../os9/os9 attr no_comma.dsk,KEEP > /dev/null 2>&1",
	};
	const int expected[] = {EOS_BPNAM, EOS_BPNAM, EOS_BPNAM, EOS_BPNAM,
		EOS_BPNAM, EOS_PNNF, 0};

	remove("no_comma.dsk");
	remove("no_comma.before");

	ec = system("../os9/os9 format -q -t35 no_comma.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = _os9_create(&path, "no_comma.dsk,KEEP", FAM_WRITE, FAP_READ | FAP_WRITE);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(path);
	ASSERT_EQUALS(0, ec);
	ec = _os9_create(&path, "no_comma.dsk,GONE", FAM_WRITE, FAP_READ | FAP_WRITE);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(path);
	ASSERT_EQUALS(0, ec);
	ec = system("cp no_comma.dsk no_comma.before");
	ASSERT_EQUALS(0, ec);

	/* A spec without a comma names no file in an image, so it must fail
	 * without crashing and without changing the image. */
	for (i = 0; i < 7; i++)
	{
		ec = system(commands[i]);
		ASSERT_EQUALS(1, WIFEXITED(ec));
		ec = WEXITSTATUS(ec);
		ASSERT_EQUALS(expected[i], ec);
		ec = system("cmp -s no_comma.dsk no_comma.before");
		ASSERT_EQUALS(0, ec);
	}

	ec = _os9_open_parent_directory(&path, "no_comma.dsk", FAM_DIR | FAM_READ,
					&filename);
	ASSERT_EQUALS(EOS_BPNAM, ec);
	ASSERT("no filename returned", filename == NULL);

	/* Specs before the bad one are still processed, and del stops at it. */
	ec = system("../os9/os9 del no_comma.dsk,GONE no_comma.dsk no_comma.dsk,KEEP > /dev/null 2>&1");
	ASSERT_EQUALS(1, WIFEXITED(ec));
	ec = WEXITSTATUS(ec);
	ASSERT_EQUALS(EOS_BPNAM, ec);
	ec = _os9_open(&path, "no_comma.dsk,GONE", FAM_READ);
	ASSERT_EQUALS(EOS_PNNF, ec);
	ec = _os9_open(&path, "no_comma.dsk,KEEP", FAM_READ);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(path);
	ASSERT_EQUALS(0, ec);

	remove("no_comma.before");
	remove("no_comma.dsk");
}

static long file_contents(const char *pathname, u_char *buffer, long size)
{
	FILE *fp = fopen(pathname, "rb");
	long got;

	if (fp == NULL)
	{
		return -1;
	}
	got = (long) fread(buffer, 1, size, fp);
	fclose(fp);

	return got;
}

/* A raw path is the whole disk, and has no file descriptor to take details from. */
void test_os9_command_copy_raw_path()
{
	static u_char image[161280], copy[161280];
	struct stat st;
	time_t started = time(NULL);
	error_code ec;
	long size;

	remove("test_raw.dsk");
	remove("test_raw.bin");

	ec = system("../os9/os9 format -q -e -t35 -st18 test_raw.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	ec = system("../os9/os9 copy test_raw.dsk,@ test_raw.bin > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	ASSERT_EQUALS(0, stat("test_raw.bin", &st));
	ASSERT("the owner can read the copy", (st.st_mode & S_IRUSR) != 0);
	ASSERT("the copy has no date from the disk", st.st_mtime >= started - 2);

	size = file_contents("test_raw.dsk", image, sizeof(image));
	ASSERT_EQUALS(161280, size);
	size = file_contents("test_raw.bin", copy, sizeof(copy));
	ASSERT_EQUALS(161280, size);
	ASSERT_EQUALS(0, memcmp(image, copy, sizeof(image)));

	/* The disk says it is longer than the file: a sector it needs is missing. */
	ASSERT_EQUALS(0, truncate("test_raw.dsk", 100 * 256));
	remove("test_raw.bin");
	ec = system("../os9/os9 copy test_raw.dsk,@ test_raw.bin > /dev/null 2>&1");
	ASSERT_NEQUALS(0, ec);

	remove("test_raw.dsk");
	remove("test_raw.bin");
}

/* -l only changes line endings between native files and disk images. */
void test_os9_command_copy_eol_same_type()
{
	static const u_char text[] = "one\rtwo\r";
	u_char back[sizeof(text)];
	os9_path_id p;
	error_code ec;
	u_int size = sizeof(text) - 1;
	long got;

	remove("test_eol.dsk");
	remove("test_eol.txt");
	remove("test_eol2.txt");

	ec = system("../os9/os9 format -q -e -t35 -st18 test_eol.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = _os9_create(&p, "test_eol.dsk,A", FAM_READ | FAM_WRITE, FAP_READ | FAP_WRITE);
	ASSERT_EQUALS(0, ec);
	ec = _os9_write(p, (void *) text, &size);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(p);
	ASSERT_EQUALS(0, ec);

	/* Disk image to disk image */
	ec = system("../os9/os9 copy -l test_eol.dsk,A test_eol.dsk,B > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = _os9_open(&p, "test_eol.dsk,B", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(back);
	ec = _os9_read(p, back, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(sizeof(text) - 1, size);
	ASSERT_EQUALS(0, memcmp(text, back, size));
	ec = _os9_close(p);
	ASSERT_EQUALS(0, ec);

	/* Native file to native file */
	ec = system("printf 'one\\ntwo\\n' > test_eol.txt");
	ASSERT_EQUALS(0, ec);
	ec = system("../os9/os9 copy -l test_eol.txt test_eol2.txt > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	got = file_contents("test_eol2.txt", back, sizeof(back));
	ASSERT_EQUALS(8, got);
	ASSERT_EQUALS(0, memcmp("one\ntwo\n", back, got));

	remove("test_eol.dsk");
	remove("test_eol.txt");
	remove("test_eol2.txt");
}

/* A copy never replaces a host file that looks like a disk image, even with -r. */
void test_os9_command_copy_refuses_disk_images()
{
	static const char *const commands[] = {
		"../os9/os9 copy test_guard_src.txt %s > /dev/null 2> test_guard_err.txt",
		"../os9/os9 copy -r test_guard_src.txt %s > /dev/null 2> test_guard_err.txt",
	};
	static const char *const targets[] = { "test_guard.dsk", "test_guard.bin" };
	static char before[4608], after[4608], message[512];
	FILE *fp;
	size_t i, got;
	int t, status;

	fp = fopen("test_guard_src.txt", "wb");
	fputs("replacement\n", fp);
	fclose(fp);

	for (t = 0; t < 2; t++)
	{
		char command[256];

		/* One looks like an image by name, the other by its size. */
		memset(before, 0x5A, sizeof(before));
		fp = fopen(targets[t], "wb");
		fwrite(before, 1, sizeof(before), fp);
		fclose(fp);

		for (i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
		{
			snprintf(command, sizeof(command), commands[i], targets[t]);
			status = system(command);
			ASSERT_NEQUALS(0, status);

			fp = fopen("test_guard_err.txt", "rb");
			got = fread(message, 1, sizeof(message) - 1, fp);
			fclose(fp);
			message[got] = 0;
			test_text_output(message);
			ASSERT("it says why", strstr(message, "looks like a disk image") != NULL);

			fp = fopen(targets[t], "rb");
			got = fread(after, 1, sizeof(after), fp);
			fclose(fp);
			ASSERT_EQUALS(sizeof(before), got);
			ASSERT_EQUALS(0, memcmp(before, after, sizeof(before)));
		}
		remove(targets[t]);
	}

	/* Other files are still written. */
	fp = fopen("test_guard.txt", "wb");
	fputs("old\n", fp);
	fclose(fp);
	status = system("../os9/os9 copy -r test_guard_src.txt test_guard.txt > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_guard.txt", "rb");
	got = fread(after, 1, sizeof(after), fp);
	fclose(fp);
	ASSERT_EQUALS(12, got);

	remove("test_guard.txt");
	remove("test_guard_src.txt");
	remove("test_guard_err.txt");
}

/* dsave runs copy, so it refuses too, and its own exit status says so. */
void test_os9_command_dsave_refuses_disk_images()
{
	static char before[4608], after[4608];
	FILE *fp;
	size_t got;
	int status;

	status = system("rm -rf test_dsave_src test_dsave_dst && mkdir test_dsave_src test_dsave_dst"
			" && echo new > test_dsave_src/x.dsk");
	ASSERT_EQUALS(0, status);
	memset(before, 0x5A, sizeof(before));
	fp = fopen("test_dsave_dst/x.dsk", "wb");
	fwrite(before, 1, sizeof(before), fp);
	fclose(fp);

	status = system("PATH=../os9:$PATH ../os9/os9 dsave -e -r test_dsave_src test_dsave_dst > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	ASSERT_EQUALS(EOS_FAE, WEXITSTATUS(status));

	fp = fopen("test_dsave_dst/x.dsk", "rb");
	got = fread(after, 1, sizeof(after), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(before), got);
	ASSERT_EQUALS(0, memcmp(before, after, sizeof(before)));

	status = system("rm -rf test_dsave_src test_dsave_dst");
	ASSERT_EQUALS(0, status);
}

/* -x names the executable, in the commands shown and those run. */
void test_os9_command_dsave_executable()
{
	static char output[4096];
	FILE *fp;
	size_t got;
	int status;

	status = system("rm -rf test_x_src test_x_dst && mkdir test_x_src test_x_dst"
			" && echo one > test_x_src/one.txt");
	ASSERT_EQUALS(0, status);

	/* Shown only, under its usual name by default */
	status = system("../os9/os9 dsave test_x_src test_x_dst > test_x_out.txt 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_x_out.txt", "rb");
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	output[got] = 0;
	test_text_output(output);
	ASSERT("it shows the usual name", strncmp(output, "os9 copy 'test_x_src/one.txt' 'test_x_dst/one.txt'", 44) == 0);
	fp = fopen("test_x_dst/one.txt", "rb");
	ASSERT("nothing was copied", fp == NULL);

	/* Shown only, under the given name */
	status = system("../os9/os9 dsave -x=no/such/os9 test_x_src test_x_dst > test_x_out.txt 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_x_out.txt", "rb");
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	output[got] = 0;
	test_text_output(output);
	ASSERT("it shows the given name", strncmp(output, "'no/such/os9' copy ", 18) == 0);

	/* An empty search path shows it is not the shell finding it. */
	status = system("PATH=/nonexistent:/bin:/usr/bin ../os9/os9 dsave -e -x=../os9/os9 test_x_src test_x_dst > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_x_dst/one.txt", "rb");
	ASSERT("the file was copied", fp != NULL);
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	ASSERT_EQUALS(4, got);

	/* One that isn't there fails, and says so in the exit status */
	status = system("../os9/os9 dsave -e -r -x=no/such/os9 test_x_src test_x_dst > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	ASSERT_NEQUALS(0, WEXITSTATUS(status));

	/* It needs a path */
	status = system("../os9/os9 dsave -x test_x_src test_x_dst > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);

	status = system("rm -rf test_x_src test_x_dst test_x_out.txt");
	ASSERT_EQUALS(0, status);
}

/* Check a format makes the format asked for, and a disk that works. */
static void check_format_format(const char *arguments, const char *pathname, diskimage_format expected)
{
	static u_char text[3000], back[3000];
	char command[256];
	char pathlist[128];
	diskimage_format format = DISKIMAGE_UNKNOWN;
	os9_path_id p;
	u_int size = sizeof(text);
	u_int filesystems;
	error_code ec;
	int status, i;

	for (i = 0; i < (int) sizeof(text); i++)
	{
		text[i] = (u_char) (i * 7);
	}

	remove(pathname);
	snprintf(command, sizeof(command), "../os9/os9 format -q %s %s > /dev/null 2>&1", arguments, pathname);
	status = system(command);
	ASSERT_EQUALS(0, status);

	ec = _diskimage_identify(pathname, &format);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(expected, format);

	ec = _coco_detect_filesystems(pathname, &filesystems);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(COCO_FS_OS9, filesystems);

	snprintf(pathlist, sizeof(pathlist), "%s,FILE", pathname);
	ec = _os9_create(&p, pathlist, FAM_READ | FAM_WRITE, FAP_READ | FAP_WRITE);
	ASSERT_EQUALS(0, ec);
	ec = _os9_write(p, text, &size);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(p);
	ASSERT_EQUALS(0, ec);

	ec = _os9_open(&p, pathlist, FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(back);
	ec = _os9_read(p, back, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(sizeof(text), size);
	ASSERT_EQUALS(0, memcmp(text, back, size));
	ec = _os9_close(p);
	ASSERT_EQUALS(0, ec);

	snprintf(command, sizeof(command), "../os9/os9 dcheck %s > /dev/null 2>&1", pathname);
	status = system(command);
	ASSERT_EQUALS(0, status);
	remove(pathname);
}

void test_os9_command_format_formats()
{
	int status;

	/* By extension */
	check_format_format("", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("", "test_fmt.SDF", DISKIMAGE_SDF);
	check_format_format("", "test_fmt.vdk", DISKIMAGE_VDK);
	check_format_format("-e", "test_fmt.dsk", DISKIMAGE_RAW);
	/* A JVC image of this layout needs no header, and so is raw. */
	check_format_format("", "test_fmt.jvc", DISKIMAGE_RAW);

	/* The option wins */
	check_format_format("-fdmk", "test_fmt.dsk", DISKIMAGE_DMK);
	check_format_format("-e -fraw", "test_fmt.dmk", DISKIMAGE_RAW);

	/* Other layouts */
	check_format_format("-ds", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("-t40 -ds", "test_fmt.vdk", DISKIMAGE_VDK);
	check_format_format("-sz10", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("-ds -sz10", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("-bs512 -st9", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("-st10 -t80 -ds", "test_fmt.jvc", DISKIMAGE_JVC);
	check_format_format("-dr", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("", "test_fmt.hfe", DISKIMAGE_HFE);
	check_format_format("-ds -sz10 -sd0", "test_fmt.hfe", DISKIMAGE_HFE);
	check_format_format("-sd -st10", "test_fmt.hfe", DISKIMAGE_HFE);
	check_format_format("-Lhfe -ds", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("-Lhfe -sz10 -sd0", "test_fmt.dmk", DISKIMAGE_DMK);
	check_format_format("-Lhfe", "test_fmt.hfe", DISKIMAGE_HFE);
	remove("test_fmt.dmk");
	status = system("../os9/os9 format -q -L6400 test_fmt.vdk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	status = system("../os9/os9 format -q -Lx test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);

	/* An existing file is not replaced by these formats */
	remove("test_fmt.dmk");
	status = system("../os9/os9 format -q test_fmt.dmk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = system("../os9/os9 format -q test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	remove("test_fmt.dmk");

	/* A layout the format can't hold, and an unknown format, are refused */
	status = system("../os9/os9 format -q -sz10 test_fmt.vdk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);

	/* 18 sectors of 512 bytes don't fit on a track. */
	status = system("../os9/os9 format -q -bs512 test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	status = system("../os9/os9 format -q -sd test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	status = system("../os9/os9 format -q -fxyz test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
}

/* The commands, not only the library, on an image with tracks. */
static void check_os9_commands(const char *image)
{
	static const char *const steps[] = {
		"format -q -e %s",
		"copy test_cmd_src.txt %s,FILE",
		"copy -l test_cmd_src.txt %s,TEXT",
		"makdir %s,DIR",
		"copy test_cmd_src.txt %s,DIR/INNER",
		"dir -e -r %s,",
		"dump %s,FILE",
		"list %s,TEXT",
		"free %s",
		"attr %s,FILE",
		"attr -w %s,FILE",
		"attr %s,DIR/INNER",
		"rename %s,FILE RENAMED",
		"reveal %s 2",
		"dcheck %s",
		"copy %s,RENAMED test_cmd_out.bin",
		"del %s,TEXT",
		"deldir -q %s,DIR",
	};
	char command[256];
	size_t i;
	int status;

	remove(image);
	remove("test_cmd_out.bin");
	for (i = 0; i < sizeof(steps) / sizeof(steps[0]); i++)
	{
		char step[128];

		snprintf(step, sizeof(step), steps[i], image);
		snprintf(command, sizeof(command), "../os9/os9 %s > test_cmd_log.txt 2>&1", step);
		status = system(command);
		if (status != 0)
		{
			printf("failed: %s\n", command);
		}
		ASSERT_EQUALS(0, status);
	}
	status = system("cmp test_cmd_src.txt test_cmd_out.bin");
	ASSERT_EQUALS(0, status);
	remove(image);
	remove("test_cmd_out.bin");
	remove("test_cmd_log.txt");
}

void test_os9_commands_on_images_with_tracks()
{
	FILE *fp = fopen("test_cmd_src.txt", "wb");
	int i;

	for (i = 0; i < 200; i++)
	{
		fputs("a line of text\n", fp);
	}
	fclose(fp);

	check_os9_commands("test_cmd.dmk");
	check_os9_commands("test_cmd.sdf");
	check_os9_commands("test_cmd.vdk");
	remove("test_cmd_src.txt");
}

/* gen links a boot file and writes the kernel track through a raw path. */
static void check_os9_gen(const char *image)
{
	static char boot[2048], track[4608];
	os9_path_id p;
	char command[256];
	u_char sector[256];
	error_code ec;
	FILE *fp;
	int status;

	memset(boot, 0x87, sizeof(boot));
	memset(track, 0x4F, sizeof(track));
	fp = fopen("test_gen_boot.bin", "wb");
	fwrite(boot, 1, sizeof(boot), fp);
	fclose(fp);
	fp = fopen("test_gen_track.bin", "wb");
	fwrite(track, 1, sizeof(track), fp);
	fclose(fp);

	remove(image);
	snprintf(command, sizeof(command), "../os9/os9 format -q -t40 %s > /dev/null 2>&1", image);
	status = system(command);
	ASSERT_EQUALS(0, status);
	snprintf(command, sizeof(command),
		 "../os9/os9 gen -b=test_gen_boot.bin -t=test_gen_track.bin %s > /dev/null 2>&1", image);
	status = system(command);
	ASSERT_EQUALS(0, status);

	snprintf(command, sizeof(command), "%s,@", image);
	ec = _os9_open(&p, command, FAM_READ);
	ASSERT_EQUALS(0, ec);
	ASSERT_NEQUALS(0, int3(p->lsn0->dd_bt));
	ASSERT_EQUALS(sizeof(boot), int2(p->lsn0->dd_bsz));

	/* The kernel track is track 34, whatever the image. */
	ec = _os9_lsn_get(p, 34 * 18, 0, sector, sizeof(sector));
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(0x4F, sector[0]);

	ec = _os9_lsn_get(p, int3(p->lsn0->dd_bt), 0, sector, sizeof(sector));
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(0x87, sector[0]);
	ec = _os9_close(p);
	ASSERT_EQUALS(0, ec);

	remove(image);
	remove("test_gen_boot.bin");
	remove("test_gen_track.bin");
}

void test_os9_gen_on_images_with_tracks()
{
	check_os9_gen("test_gen.dsk");
	check_os9_gen("test_gen.dmk");
	check_os9_gen("test_gen.sdf");
}

static long read_file(const char *pathname, u_char *buffer, size_t size)
{
	FILE *fp = fopen(pathname, "rb");
	long got;

	if (fp == NULL)
	{
		return -1;
	}
	got = (long) fread(buffer, 1, size, fp);
	fclose(fp);

	return got;
}

/* How many bytes in a range are not the value. */
static long count_other(const u_char *buffer, long start, long end, u_char value)
{
	long count = 0;
	long i;

	for (i = start; i < end; i++)
	{
		count += buffer[i] != value;
	}

	return count;
}

static void format_gap_image(const char *arguments, const char *image, u_char *before, long *before_size)
{
	char command[256];
	int status;

	remove(image);
	snprintf(command, sizeof(command), "../os9/os9 format -q %s %s > /dev/null 2>&1", arguments, image);
	status = system(command);
	ASSERT_EQUALS(0, status);
	*before_size = read_file(image, before, GAP_IMAGE_MAX);
}

/* The rest of a sector of a new end of file is $FF, but the sectors skipped
   to get there are zero, and a sector already in a gap keeps its zeros. */
void test_os9_raw_extend_of_quick_format()
{
	static u_char before[GAP_IMAGE_MAX], after[GAP_IMAGE_MAX];
	const char *image = "test_gap.dsk";
	u_char data[32];
	os9_path_id p;
	long before_size, after_size;
	error_code ec;

	format_gap_image("-t40", image, before, &before_size);
	ASSERT_EQUALS(11 * 256, before_size);
	memset(data, 0x5C, sizeof(data));

	ec = _os9_open(&p, "test_gap.dsk,@", FAM_READ | FAM_WRITE);
	ASSERT_EQUALS(0, ec);
	ec = _os9_lsn_put(p, 100, 16, data, sizeof(data));
	ASSERT_EQUALS(0, ec);
	ec = _os9_lsn_put(p, 50, 16, data, sizeof(data));
	ASSERT_EQUALS(0, ec);
	ec = _os9_lsn_put(p, 101, 16, data, sizeof(data));
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(p);
	ASSERT_EQUALS(0, ec);

	after_size = read_file(image, after, sizeof(after));
	ASSERT_EQUALS(102 * 256, after_size);
	ASSERT_MEM_EQUALS(before, after, before_size);

	/* Past the old end, as far as the sector written back into the gap */
	ASSERT_EQUALS(0, count_other(after, before_size, 50 * 256 + 16, 0x00));
	ASSERT_EQUALS(0, count_other(after, 50 * 256 + 16, 50 * 256 + 48, 0x5C));
	ASSERT_EQUALS(0, count_other(after, 50 * 256 + 48, 100 * 256, 0x00));

	/* The last sectors, past a gap and with none */
	ASSERT_EQUALS(0, count_other(after, 100 * 256, 100 * 256 + 16, 0xFF));
	ASSERT_EQUALS(0, count_other(after, 100 * 256 + 16, 100 * 256 + 48, 0x5C));
	ASSERT_EQUALS(0, count_other(after, 100 * 256 + 48, 101 * 256 + 16, 0xFF));
	ASSERT_EQUALS(0, count_other(after, 101 * 256 + 16, 101 * 256 + 48, 0x5C));
	ASSERT_EQUALS(0, count_other(after, 101 * 256 + 48, 102 * 256, 0xFF));
	remove(image);
}

/* Neither file fills its last sector, to see what pads each of them. */
#define GAP_BOOT_SIZE	2100
#define GAP_TRACK_SIZE	4500
#define GAP_TRACK_LSN	(34 * 18)

static void write_gen_files(void)
{
	static char boot[GAP_BOOT_SIZE], track[GAP_TRACK_SIZE];
	FILE *fp;

	memset(boot, 0x87, sizeof(boot));
	memset(track, 0x4F, sizeof(track));
	fp = fopen("test_gap_boot.bin", "wb");
	fwrite(boot, 1, sizeof(boot), fp);
	fclose(fp);
	fp = fopen("test_gap_track.bin", "wb");
	fwrite(track, 1, sizeof(track), fp);
	fclose(fp);
}

static void run_gen(const char *image)
{
	char command[256];
	int status;

	snprintf(command, sizeof(command),
		 "../os9/os9 gen -b=test_gap_boot.bin -t=test_gap_track.bin %s > /dev/null 2>&1", image);
	status = system(command);
	ASSERT_EQUALS(0, status);
}

/* gen writes the kernel track before OS9Boot, so on a quick format it first
   extends the image to track 34. */
void test_os9_gen_on_quick_format()
{
	static u_char before[GAP_IMAGE_MAX], after[GAP_IMAGE_MAX];
	const char *image = "test_gap.dsk";
	const long track = GAP_TRACK_LSN * 256L;
	long before_size, after_size, boot, boot_end;
	int i;

	write_gen_files();
	format_gap_image("-t40", image, before, &before_size);
	run_gen(image);

	after_size = read_file(image, after, sizeof(after));
	ASSERT_EQUALS((GAP_TRACK_LSN + 18) * 256L, after_size);

	/* What was there is kept, but for the sectors gen has to change. */
	ASSERT_MEM_EQUALS(before + 0x1F, after + 0x1F, 256 - 0x1F);
	for (i = 0; i < 256; i++)
	{
		ASSERT_EQUALS(before[256 + i], after[256 + i] & before[256 + i]);
	}
	ASSERT_MEM_EQUALS(before + 3 * 256, after + 3 * 256, 64);
	ASSERT_EQUALS(0, count_other(after, 4 * 256, before_size, 0x00));

	/* OS9Boot lands in the gap, whose zeros stay after its last byte. */
	boot = int3(((lsn0_sect *) after)->dd_bt) * 256L;
	boot_end = boot + GAP_BOOT_SIZE;
	ASSERT_NEQUALS(0, boot);
	ASSERT_EQUALS(GAP_BOOT_SIZE, int2(((lsn0_sect *) after)->dd_bsz));
	ASSERT_EQUALS(0, count_other(after, boot, boot_end, 0x87));
	ASSERT_EQUALS(0, count_other(after, boot_end, track, 0x00));

	/* The kernel track is the end of the image, and $FF pads its last sector. */
	ASSERT_EQUALS(0, count_other(after, track, track + GAP_TRACK_SIZE, 0x4F));
	ASSERT_EQUALS(0, count_other(after, track + GAP_TRACK_SIZE, after_size, 0xFF));

	remove(image);
	remove("test_gap_boot.bin");
	remove("test_gap_track.bin");
}

/* A fully formatted image has no gap: gen changes only what it writes. */
void test_os9_gen_on_full_format()
{
	static u_char before[GAP_IMAGE_MAX], after[GAP_IMAGE_MAX];
	const char *image = "test_gap.dsk";
	const long track = GAP_TRACK_LSN * 256L;
	long before_size, after_size, boot, boot_end;

	write_gen_files();
	format_gap_image("-e -t40", image, before, &before_size);
	ASSERT_EQUALS(40 * 18 * 256L, before_size);
	run_gen(image);

	after_size = read_file(image, after, sizeof(after));
	ASSERT_EQUALS(before_size, after_size);

	/* Past the root directory, all but OS9Boot, its descriptor before it,
	   and the kernel track stays as formatted. */
	boot = int3(((lsn0_sect *) after)->dd_bt) * 256L;
	boot_end = boot + GAP_BOOT_SIZE;
	ASSERT_EQUALS(0, count_other(after, boot, boot_end, 0x87));
	ASSERT_MEM_EQUALS(before + 4 * 256, after + 4 * 256, boot - 256 - 4 * 256);
	ASSERT_MEM_EQUALS(before + boot_end, after + boot_end, track - boot_end);
	ASSERT_EQUALS(0, count_other(after, track, track + GAP_TRACK_SIZE, 0x4F));
	ASSERT_MEM_EQUALS(before + track + GAP_TRACK_SIZE, after + track + GAP_TRACK_SIZE,
			  after_size - track - GAP_TRACK_SIZE);

	remove(image);
	remove("test_gap_boot.bin");
	remove("test_gap_track.bin");
}

static void write_filled(const char *pathname, int fill, size_t size)
{
	static u_char data[4608];
	FILE *fp = fopen(pathname, "wb");

	if (fp == NULL)
		return;
	memset(data, fill, size);
	fwrite(data, 1, size, fp);
	fclose(fp);
}

/* The DragonDOS boot area is LSN 2-17 and the root directory follows it, so
   gen -d refuses a kernel track of more than 16 sectors and the image keeps
   its root directory.  A 16 sector track still goes in. */
void test_os9_gen_dragon_track_size()
{
	const char *image = "test_gen_dragon.dsk";
	static char output[1024];
	u_char lsn0[256], before[256], after[256];
	long dir;
	FILE *fp;
	int status;

	remove(image);
	status = system("../os9/os9 format -q -e -t40 -ds -dd -dr test_gen_dragon.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen(image, "rb");
	fread(lsn0, 1, sizeof(lsn0), fp);
	dir = int3(((lsn0_sect *) lsn0)->dd_dir) * 256L;
	fseek(fp, dir, SEEK_SET);
	fread(before, 1, sizeof(before), fp);
	fclose(fp);
	ASSERT_EQUALS(18 * 256L, dir);

	write_filled("test_gen_dragon_track.bin", 0x4F, 16 * 256 + 48);
	status = run_command_timed("../os9/os9 gen -d -t=test_gen_dragon_track.bin test_gen_dragon.dsk",
				   20, output, sizeof(output));
	ASSERT_NEQUALS(COMMAND_CRASHED, status);
	ASSERT_NEQUALS(0, status);
	ASSERT("says it is the Dragon boot area", strstr(output, "Dragon boot area") != NULL);

	fp = fopen(image, "rb");
	fseek(fp, dir, SEEK_SET);
	fread(after, 1, sizeof(after), fp);
	fclose(fp);
	ASSERT_MEM_EQUALS(before, after, sizeof(after));

	write_filled("test_gen_dragon_track.bin", 0x4F, 16 * 256);
	write_filled("test_gen_dragon_boot.bin", 0x87, 1024);
	status = run_command_timed("../os9/os9 gen -d -t=test_gen_dragon_track.bin "
				   "-b=test_gen_dragon_boot.bin test_gen_dragon.dsk",
				   20, output, sizeof(output));
	ASSERT_EQUALS(0, status);

	/* the image is still readable: OS9Boot is listed and LSN0 points at it */
	status = run_command_timed("../os9/os9 dir test_gen_dragon.dsk",
				   20, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("lists OS9Boot", strstr(output, "OS9Boot") != NULL);
	fp = fopen(image, "rb");
	fread(lsn0, 1, sizeof(lsn0), fp);
	fclose(fp);
	ASSERT("dd_bt is set", int3(((lsn0_sect *) lsn0)->dd_bt) != 0);
	ASSERT_EQUALS(1024, int2(((lsn0_sect *) lsn0)->dd_bsz));

	remove(image);
	remove("test_gen_dragon_track.bin");
	remove("test_gen_dragon_boot.bin");
}

/* When OS9Boot can't be made (here the root directory is damaged), gen
   gives the error and does not crash. */
void test_os9_gen_create_error()
{
	const char *image = "test_gen_bad.dsk";
	static char output[1024];
	static u_char junk[256];
	FILE *fp;
	int status;

	remove(image);
	status = system("../os9/os9 format -q -e -t40 -ds -dd -dr test_gen_bad.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	memset(junk, 0xFF, sizeof(junk));
	fp = fopen(image, "r+b");
	fseek(fp, 18 * 256L, SEEK_SET);
	fwrite(junk, 1, sizeof(junk), fp);
	fclose(fp);

	write_filled("test_gen_bad_boot.bin", 0x87, 1024);
	status = run_command_timed("../os9/os9 gen -d -b=test_gen_bad_boot.bin test_gen_bad.dsk",
				   20, output, sizeof(output));
	ASSERT_NEQUALS(COMMAND_CRASHED, status);
	ASSERT_NEQUALS(0, status);
	ASSERT("gives the create error", strstr(output, "creating") != NULL);

	remove(image);
	remove("test_gen_bad_boot.bin");
}

#define REAL_OS9 "\"../../../unittest/testdata/os9 files mame.dmk\""
#define REAL_OS9_OUTPUT "test_real_os9.txt"

/* Run a command on a disk that OS-9 made, keeping its output. */
static int real_os9_command(const char *arguments, char *output, size_t capacity)
{
	char command[256];
	FILE *fp;
	size_t got;
	int status;

	snprintf(command, sizeof(command), "../os9/os9 %s > " REAL_OS9_OUTPUT " 2>&1", arguments);
	status = system(command);
	output[0] = '\0';
	fp = fopen(REAL_OS9_OUTPUT, "rb");
	if (fp != NULL)
	{
		got = fread(output, 1, capacity - 1, fp);
		output[got] = '\0';
		test_text_output(output);
		fclose(fp);
	}
	remove(REAL_OS9_OUTPUT);

	return status;
}

/* Independently obtain data positions from the test containers. */
static void reveal_data_offset(const char *image, diskimage_format format,
			       unsigned int cylinder, unsigned int side, unsigned int sector, long *result)
{
	FILE *fp = fopen(image, "rb");
	long offset, record;
	u_char bytes[4];
	diskimage_id disk;
	diskimage_geometry geometry;

	ASSERT("open reveal image", fp != NULL);
	if (format == DISKIMAGE_DMK)
		offset = damage_dmk_id(fp, cylinder, side, sector) + 45;
	else if (format == DISKIMAGE_SDF)
	{
		offset = damage_sdf_entry(fp, cylinder, side, sector, &record);
		ASSERT("the reveal sector exists", offset >= 0);
		fseek(fp, offset + 2, SEEK_SET);
		fread(bytes, 1, 2, fp);
		offset = record + ((bytes[0] | (bytes[1] << 8)) & 0x3FFF);
	}
	else
	{
		ASSERT_EC(0, _diskimage_open(&disk, image, FAM_READ));
		ASSERT_EC(0, _diskimage_query_geometry(disk, &geometry));
		ASSERT_EC(0, _diskimage_close(disk));
		offset = ((cylinder * geometry.sides + side) * geometry.sectors_per_track + sector - 1) * geometry.sector_size;
		if (format == DISKIMAGE_VDK)
		{
			fread(bytes, 1, 4, fp);
			offset += bytes[2] | (bytes[3] << 8);
		}
		else if (format == DISKIMAGE_JVC)
		{
			fseek(fp, 0, SEEK_END);
			offset += ftell(fp) % 256;
		}
	}
	fclose(fp);
	*result = offset;
}

void test_os9_reveal_container_data()
{
	static const struct {
		const char *image;
		const char *options;
		diskimage_format format;
	} cases[] = {
		{ "test_reveal.dsk", "-e", DISKIMAGE_RAW },
		{ "test_reveal.dsk", "-e -sz10", DISKIMAGE_RAW },
		{ "test_reveal.vdk", "", DISKIMAGE_VDK },
		{ "test_reveal.jvc", "-ds -st10", DISKIMAGE_JVC },
		{ "test_reveal.dmk", "-ds", DISKIMAGE_DMK },
		{ "test_reveal.sdf", "", DISKIMAGE_SDF },
		{ "test_reveal.dmk", "-sz10", DISKIMAGE_DMK },
		{ "test_reveal.dmk", "-bs512 -st9", DISKIMAGE_DMK }
	};
	char arguments[192], output[4096], expected[4096], pathlist[80];
	os9_path_id path;
	unsigned int bps, root, total, targets[5], spt, t0s, sides, first[2];
	size_t i, j;
	int status;

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
	{
		remove(cases[i].image);
		snprintf(arguments, sizeof(arguments), "format -q %s %s", cases[i].options, cases[i].image);
		status = real_os9_command(arguments, output, sizeof(output));
		ASSERT_EQUALS(0, status);
		snprintf(pathlist, sizeof(pathlist), "%s,@", cases[i].image);
		ASSERT_EC(0, _os9_open(&path, pathlist, FAM_READ));
		bps = path->bps;
		root = int3(path->lsn0->dd_dir);
		total = int3(path->lsn0->dd_tot);
		spt = path->spt;
		t0s = path->t0s;
		sides = path->sides;
		first[0] = path->first_sector[0];
		first[1] = path->first_sector[1];
		ASSERT_EC(0, _os9_close(path));
		targets[0] = 0;
		targets[1] = 1;
		targets[2] = root;
		targets[3] = root + 1;
		targets[4] = total - 1;
		for (j = 0; j < sizeof(targets) / sizeof(targets[0]); j++)
		{
			unsigned int lsn = targets[j];
			unsigned int track = lsn < t0s ? 0 : (lsn - t0s) / spt + 1;
			unsigned int sector = (lsn < t0s ? lsn : (lsn - t0s) % spt) + first[track % sides];
			long offset = -1;
			char *description;

			reveal_data_offset(cases[i].image, cases[i].format, track / sides, track % sides, sector, &offset);
			ASSERT("sector data offset found", offset >= 0);

			snprintf(arguments, sizeof(arguments), "reveal %s %u:%u", cases[i].image, lsn, bps - 1);
			status = real_os9_command(arguments, expected, sizeof(expected));
			ASSERT_EQUALS(0, status);
			description = strstr(expected, "This is");
			if (description == NULL)
				description = strstr(expected, "doesn't currently map");
			ASSERT("filesystem description found", description != NULL);
			snprintf(arguments, sizeof(arguments), "reveal -b %s %ld", cases[i].image, offset + bps - 1);
			status = real_os9_command(arguments, output, sizeof(output));
			ASSERT_EQUALS(0, status);
			ASSERT("container data maps to the same filesystem location", strstr(output, description) != NULL);
		}
		remove(cases[i].image);
	}
}

void test_os9_reveal_container_fields()
{
	char arguments[128], output[4096];
	long first, second, next_track;
	int status;
	struct stat st;

	remove("test_reveal.dmk");
	status = real_os9_command("format -q test_reveal.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	reveal_data_offset("test_reveal.dmk", DISKIMAGE_DMK, 0, 0, 1, &first);
	reveal_data_offset("test_reveal.dmk", DISKIMAGE_DMK, 0, 0, 7, &second);
	status = real_os9_command("reveal -b test_reveal.dmk 0", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("image header", strstr(output, "image header") != NULL);
	ASSERT("not LSN0", strstr(output, "Examining LSN") == NULL);
	status = real_os9_command("reveal -b test_reveal.dmk 16", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("track header", strstr(output, "track header") != NULL);
	snprintf(arguments, sizeof(arguments), "reveal -b test_reveal.dmk %ld", first - 45);
	status = real_os9_command(arguments, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("sector ID", strstr(output, "sector 1's ID field") != NULL);
	snprintf(arguments, sizeof(arguments), "reveal -b test_reveal.dmk %ld", first + 256);
	status = real_os9_command(arguments, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("sector CRC", strstr(output, "sector 1's data CRC") != NULL);
	snprintf(arguments, sizeof(arguments), "reveal -b test_reveal.dmk %ld", first + 263);
	status = real_os9_command(arguments, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("gap after physical sector", strstr(output, "6 bytes after the last byte of sector 1's data CRC") != NULL);
	snprintf(arguments, sizeof(arguments), "%ld bytes before sector 7's ID field", second - 45 - (first + 263));
	ASSERT("next physical sector, not next logical sector", strstr(output, arguments) != NULL);
	ASSERT("gap is not filesystem data", strstr(output, "Examining LSN") == NULL);

	/* Missing sectors do not shift LSNs, and their IDs remain describable. */
	reveal_data_offset("test_reveal.dmk", DISKIMAGE_DMK, 1, 0, 1, &next_track);
	image_remove_sector("test_reveal.dmk", 1, 0, 1);
	snprintf(arguments, sizeof(arguments), "reveal -b test_reveal.dmk %ld", next_track);
	status = real_os9_command(arguments, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("rejected sector", strstr(output, "not a logical sector") != NULL);
	ASSERT("no filesystem interpretation", strstr(output, "Examining LSN") == NULL);
	reveal_data_offset("test_reveal.dmk", DISKIMAGE_DMK, 1, 0, 2, &next_track);
	snprintf(arguments, sizeof(arguments), "reveal -b test_reveal.dmk %ld", next_track);
	status = real_os9_command(arguments, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("following LSN unchanged", strstr(output, "Examining LSN 19") != NULL);
	stat("test_reveal.dmk", &st);
	snprintf(arguments, sizeof(arguments), "reveal -b test_reveal.dmk %lld", (long long)st.st_size);
	status = real_os9_command(arguments, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("file boundary", strstr(output, "past the physical end") != NULL);
	status = real_os9_command("reveal -b test_reveal.dmk 12junk", output, sizeof(output));
	ASSERT_NEQUALS(0, status);
	remove("test_reveal.dmk");

	/* A header can be explained without an OS-9 filesystem at all. */
	ASSERT_EC(0, _diskimage_create("test_reveal.vdk", DISKIMAGE_VDK, 1, 1, 256, 18, 18, 1, 0xFF));
	status = real_os9_command("reveal -b test_reveal.vdk 1", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("container alone", strstr(output, "image header") != NULL);
	remove("test_reveal.vdk");

	status = real_os9_command("format -q -e -sz10 test_reveal.dsk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	status = real_os9_command("reveal -b test_reveal.dsk 2560", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("unused raw track-zero slot", strstr(output, "a short track 0's empty slots") != NULL);
	ASSERT("unused slot is not an LSN", strstr(output, "Examining LSN") == NULL);
	status = real_os9_command("reveal test_reveal.dsk 0:256", output, sizeof(output));
	ASSERT_NEQUALS(0, status);
	remove("test_reveal.dsk");
}

static int count_lines(const char *text)
{
	int lines = 0;

	for (; *text != '\0'; text++)
	{
		lines += *text == '\n';
	}

	return lines;
}

/* What OS-9's free said, with the free sectors in many holes. */
void test_os9_free_of_real_disk()
{
	static char output[4096];
	int status = real_os9_command("free " REAL_OS9 ",", output, sizeof(output));

	ASSERT_EQUALS(0, status);
	ASSERT("as OS-9 said", strstr(output, "138 Free sectors, largest block 114 sectors\n") != NULL);
}

/* A file nobody can read does not end the listing. */
void test_os9_dir_extended_of_real_disk()
{
	static char output[16384];
	int status = real_os9_command("dir -e " REAL_OS9 ",", output, sizeof(output));

	ASSERT_EQUALS(0, status);
	/* The heading is 4 lines, and OS-9 listed 29 entries. */
	ASSERT_EQUALS(4 + 29, count_lines(output));
	ASSERT("no permissions", strstr(output, "  0.0     1987/02/14 1212   --------      BF       300 ATTRNONE\n") != NULL);
	ASSERT("the owner", strstr(output, "  1.2     1987/02/14 1222   ---wr-wr     1CB       100 OWNED\n") != NULL);
	ASSERT("the last entry", strstr(output, "1CD       875 DIRCMD\n") != NULL);

	status = real_os9_command("dir -e -r " REAL_OS9 ",", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the deepest file", strstr(output, "11F       512 FILE\n") != NULL);
	ASSERT("the last of the big directory", strstr(output, "19F         0 F69\n") != NULL);
}

/* A file descriptor that cannot be read is reported, and the rest still list. */
void test_os9_dir_extended_missing_fd()
{
	static char output[16384];
	int status;

	status = system("cp " REAL_OS9 " test_real_os9.dmk");
	ASSERT_EQUALS(0, status);
	/* EMPTY's file descriptor is LSN 10. */
	image_remove_sector("test_real_os9.dmk", 0, 0, 11);
	status = real_os9_command("dir -e test_real_os9.dmk,", output, sizeof(output));
	ASSERT_NEQUALS(0, status);
	ASSERT("names the file", strstr(output, "error 241 reading the file descriptor of 'test_real_os9.dmk,./EMPTY'\n") != NULL);
	ASSERT("the next one is listed", strstr(output, "1 ONEBYTE\n") != NULL);
	ASSERT("the last one is listed", strstr(output, " DIRCMD\n") != NULL);
	remove("test_real_os9.dmk");
}

void test_os9_fstat_of_real_disk()
{
	static char output[4096];
	int status;

	status = real_os9_command("fstat " REAL_OS9 ",ATTRNONE", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("no permissions", strstr(output, "Attributes         : --------\n") != NULL);
	ASSERT("its size", strstr(output, "File size          : 300 ($12C)\n") != NULL);

	status = real_os9_command("fstat " REAL_OS9 ",OWNED", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("its owner", strstr(output, "Owner              : 1.2") != NULL);

	status = real_os9_command("fstat " REAL_OS9 ",BIGDIR", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("a directory", strstr(output, "Attributes         : d-ewrewr\n") != NULL);
	ASSERT("two segments", strstr(output, " 2. LSN2 (") != NULL && strstr(output, " 3. LSN3 (") == NULL);

	status = real_os9_command("fstat " REAL_OS9 ",FULLSEGS", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("as many segments as RBF allows", strstr(output, "47. LSN47 (") != NULL && strstr(output, "48. LSN48 (") == NULL);
}

/* OS-9 counts directories among the files, as 111, and this counts them apart. */
void test_os9_dcheck_of_real_disk()
{
	static char output[4096];
	int status = real_os9_command("dcheck " REAL_OS9, output, sizeof(output));

	ASSERT_EQUALS(0, status);
	ASSERT("intact", strstr(output, "'FILES' file structure is intact\n") != NULL);
	ASSERT("the directories", strstr(output, "10 directories\n") != NULL);
	ASSERT("the files", strstr(output, "102 files\n") != NULL);
}

void test_os9_ident_of_real_disk()
{
	static char output[4096];
	int status = real_os9_command("ident " REAL_OS9 ",DIRCMD", output, sizeof(output));

	ASSERT_EQUALS(0, status);
	ASSERT("the size", strstr(output, "$36B") != NULL);
	ASSERT("the CRC OS-9 reported", strstr(output, "$4D8369 (Good)") != NULL);
}

/* After changes, the disk still has what dcheck looks for. */
void test_os9_dcheck_after_changing_real_disk()
{
	static char output[4096];
	int status;

	status = system("cp " REAL_OS9 " test_real_os9.dmk");
	ASSERT_EQUALS(0, status);
	status = real_os9_command("del test_real_os9.dmk,FULLSEGS", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	status = real_os9_command("rename test_real_os9.dmk,S256 RENAMED", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	status = real_os9_command("makdir test_real_os9.dmk,DELS/NEWDIR", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	status = real_os9_command("deldir -q test_real_os9.dmk,ALLGONE", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	status = real_os9_command("dcheck test_real_os9.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("intact", strstr(output, "file structure is intact\n") != NULL);
	ASSERT("nothing lost", strstr(output, "0 clusters in file structure but not in allocation map\n") != NULL
	       && strstr(output, "0 clusters in allocation map but not in file structure\n") != NULL);
	remove("test_real_os9.dmk");
}

/*
 * OS-9 stops a file at 47 segments, but follows a 48th if a disk has one.  Tandy's
 * OS-9 read this one back, its dcheck said the file structure was intact, and
 * its free said 137 sectors with a largest block of 84.  It refused to add a
 * sector with E$SLF, and its del left the 48th segment allocated.
 */
#define FULL_LIST_IMAGE "test_48_segments.dmk"

static u_char pattern_byte(int seed, u_int offset)
{
	return (u_char) (seed + ((offset & 255) ^ (offset >> 8)));
}

/* Give FULLSEGS, of 47 one-sector segments and 12032 bytes, a 48th at LSN 600. */
static void add_48th_segment(void)
{
	u_char sector[256];
	os9_path_id p;
	fd_stats fd;
	int i, status;

	status = system("cp " REAL_OS9 " " FULL_LIST_IMAGE);
	ASSERT_EQUALS(0, status);
	ASSERT_EC(0, _os9_open(&p, FULL_LIST_IMAGE ",FULLSEGS", FAM_READ | FAM_WRITE));
	ASSERT_EC(0, _os9_gs_fd(p, sizeof(fd), &fd));
	ASSERT_EQUALS(0, int3(fd.fd_seg[47].lsn));
	for (i = 0; i < 256; i++)
	{
		sector[i] = pattern_byte(13, 12032 + i);
	}
	ASSERT_EC(0, _os9_lsn_put(p, 600, 0, sector, sizeof(sector)));
	_os9_allbit(p->bitmap, 600, 1);
	_int3(600, fd.fd_seg[47].lsn);
	_int2(1, fd.fd_seg[47].num);
	_int4(12288, fd.fd_siz);
	ASSERT_EC(0, _os9_lsn_put(p, p->pl_fd_lsn, 0, &fd, sizeof(fd)));
	ASSERT_EC(0, _os9_close(p));
}

void test_os9_48_segments_read()
{
	static u_char data[13000];
	static char output[4096];
	os9_path_id p;
	u_int size = sizeof(data), i;
	int status;

	add_48th_segment();
	ASSERT_EC(0, _os9_open(&p, FULL_LIST_IMAGE ",FULLSEGS", FAM_READ));
	ASSERT_EC(0, _os9_read(p, data, &size));
	ASSERT_EQUALS(12288, size);
	for (i = 0; i < size; i++)
	{
		ASSERT_EQUALS(pattern_byte(13, i), data[i]);
	}
	size = sizeof(data);
	ASSERT_EC(EOS_EOF, _os9_read(p, data, &size));
	ASSERT_EC(0, _os9_close(p));

	status = real_os9_command("free " FULL_LIST_IMAGE ",", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("as OS-9 said", strstr(output, "137 Free sectors, largest block 84 sectors\n") != NULL);
	remove(FULL_LIST_IMAGE);
}

void test_os9_48_segments_dcheck()
{
	static char output[4096];
	int status;

	add_48th_segment();
	status = real_os9_command("dcheck " FULL_LIST_IMAGE, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("as OS-9 said", strstr(output, "'FILES' file structure is intact\n") != NULL);
	ASSERT("no bad descriptor", strstr(output, "0 bad file descriptor sector\n") != NULL);
	ASSERT("nothing lost", strstr(output, "0 clusters in allocation map but not in file structure\n") != NULL
	       && strstr(output, "0 clusters in file structure but not in allocation map\n") != NULL);
	remove(FULL_LIST_IMAGE);
}

/* The same in the loop that walks a directory: EMPTYDIR with 47 more segments. */
void test_os9_48_segments_directory_dcheck()
{
	static u_char sector[256];
	static char output[4096];
	os9_path_id p;
	fd_stats fd;
	int first, count, i, status;

	status = system("cp " REAL_OS9 " " FULL_LIST_IMAGE);
	ASSERT_EQUALS(0, status);
	ASSERT_EC(0, _os9_open(&p, FULL_LIST_IMAGE ",EMPTYDIR", FAM_DIR | FAM_READ | FAM_WRITE));
	ASSERT_EC(0, _os9_gs_fd(p, sizeof(fd), &fd));
	first = int3(fd.fd_seg[0].lsn);
	count = int2(fd.fd_seg[0].num);
	ASSERT_EQUALS(0, int3(fd.fd_seg[1].lsn));
	for (i = 1; i < count; i++)
	{
		ASSERT_EC(0, _os9_lsn_put(p, first + i, 0, sector, sizeof(sector)));
	}
	for (i = 1; i < NUM_SEGS; i++)
	{
		int lsn = 516 + (i - 1) * 2;

		ASSERT_EC(0, _os9_lsn_put(p, lsn, 0, sector, sizeof(sector)));
		_os9_allbit(p->bitmap, lsn, 1);
		_int3(lsn, fd.fd_seg[i].lsn);
		_int2(1, fd.fd_seg[i].num);
	}
	_int4((count + NUM_SEGS - 1) * 256, fd.fd_siz);
	ASSERT_EC(0, _os9_lsn_put(p, p->pl_fd_lsn, 0, &fd, sizeof(fd)));
	ASSERT_EC(0, _os9_close(p));

	status = real_os9_command("dcheck " FULL_LIST_IMAGE, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("intact", strstr(output, "'FILES' file structure is intact\n") != NULL);
	ASSERT("no bad descriptor", strstr(output, "0 bad file descriptor sector\n") != NULL);
	ASSERT("nothing lost", strstr(output, "0 clusters in allocation map but not in file structure\n") != NULL
	       && strstr(output, "0 clusters in file structure but not in allocation map\n") != NULL);
	remove(FULL_LIST_IMAGE);
}

/* Like OS-9, a full list refuses another sector, and the file stays as it was. */
void test_os9_48_segments_cannot_grow()
{
	static u_char more[256], data[13000];
	os9_path_id p;
	u_int size = sizeof(more), i;

	add_48th_segment();
	ASSERT_EC(0, _os9_open(&p, FULL_LIST_IMAGE ",FULLSEGS", FAM_READ | FAM_WRITE));
	ASSERT_EC(0, _os9_seek(p, 12288, SEEK_SET));
	ASSERT_EC(EOS_SF, _os9_write(p, more, &size));
	ASSERT_EC(0, _os9_close(p));

	ASSERT_EC(0, _os9_open(&p, FULL_LIST_IMAGE ",FULLSEGS", FAM_READ));
	size = sizeof(data);
	ASSERT_EC(0, _os9_read(p, data, &size));
	ASSERT_EC(0, _os9_close(p));
	ASSERT_EQUALS(12288, size);
	for (i = 0; i < size; i++)
	{
		ASSERT_EQUALS(pattern_byte(13, i), data[i]);
	}
	remove(FULL_LIST_IMAGE);
}

/* OS-9's del leaves the 48th segment allocated, at 185 free.  This frees it. */
void test_os9_48_segments_delete()
{
	static char output[4096];
	int status;

	add_48th_segment();
	status = real_os9_command("del " FULL_LIST_IMAGE ",FULLSEGS", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	status = real_os9_command("free " FULL_LIST_IMAGE ",", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("all 48 and the file descriptor", strstr(output, "186 Free sectors, largest block 114 sectors\n") != NULL);
	remove(FULL_LIST_IMAGE);
}

#define REAL_CLUSTERS "\"../../../unittest/testdata/os9 clusters mame.dmk\""

/* What OS-9's free and dcheck said of a disk with 2-sector clusters. */
void test_os9_real_clusters()
{
	static char output[8192];
	int status;

	status = real_os9_command("free " REAL_CLUSTERS ",", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("as OS-9 said", strstr(output, "226 Free sectors, largest block 214 sectors\n") != NULL);
	ASSERT("the clusters", strstr(output, "2-sector clusters") != NULL);

	/* OS-9 counts the 3 directories under the root among its 27 files. */
	status = real_os9_command("dcheck " REAL_CLUSTERS, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("intact", strstr(output, "'CLUSTER2' file structure is intact\n") != NULL);
	ASSERT("the directories", strstr(output, "4 directories\n") != NULL);
	ASSERT("the files", strstr(output, "24 files\n") != NULL);

	status = real_os9_command("dir -e " REAL_CLUSTERS ",", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("a segment that starts inside a cluster", strstr(output, "36      3000 UNCUT\n") != NULL);
}

/* The steps OS-9 took, and what its free said after each, leave nothing lost. */
void test_os9_real_clusters_delete()
{
	static const struct
	{
		const char *name;
		const char *free;
	} steps[] = {
		{ "EMPTY", "228 Free sectors, largest block 214 sectors\n" },
		{ "UNCUT", "242 Free sectors, largest block 214 sectors\n" },
		{ "COMB", "268 Free sectors, largest block 214 sectors\n" },
		{ "ODDA", "274 Free sectors, largest block 214 sectors\n" },
		{ "CUT1100", "280 Free sectors, largest block 214 sectors\n" },
	};
	static char output[8192];
	char arguments[128];
	size_t i;
	int status;

	status = system("cp " REAL_CLUSTERS " test_real_clusters.dmk");
	ASSERT_EQUALS(0, status);
	for (i = 0; i < sizeof(steps) / sizeof(steps[0]); i++)
	{
		snprintf(arguments, sizeof(arguments), "del test_real_clusters.dmk,%s", steps[i].name);
		status = real_os9_command(arguments, output, sizeof(output));
		ASSERT_EQUALS(0, status);
		status = real_os9_command("free test_real_clusters.dmk,", output, sizeof(output));
		ASSERT_EQUALS(0, status);
		ASSERT("as OS-9 said", strstr(output, steps[i].free) != NULL);
	}
	status = real_os9_command("dcheck test_real_clusters.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("nothing lost", strstr(output, "0 clusters in allocation map but not in file structure\n") != NULL);
	remove("test_real_clusters.dmk");
}

#define OS9_DIR_IMAGE	"test_os9_dir.dsk"
#define OS9_DIR_DEPTH	20

static char os9_dir_output[1024 * 1024];

/* Where a directory's entry for name is in a raw image, or -1. */
static long os9_entry_offset(const char *directory, const char *name)
{
	os9_path_id path;
	fd_stats fd;
	os9_dir_entry entry;
	char entry_name[D_NAMELEN + 1];
	long index = 0, offset = -1;

	if (_os9_open(&path, (char *) directory, FAM_DIR | FAM_READ) != 0)
	{
		return -1;
	}
	if (_os9_lsn_get(path, path->pl_fd_lsn, 0, &fd, sizeof(fd)) == 0)
	{
		while (_os9_readdir(path, &entry) == 0)
		{
			memcpy(entry_name, entry.name, D_NAMELEN);
			entry_name[D_NAMELEN] = '\0';
			OS9StringToCString((u_char *) entry_name);
			if (strcmp(entry_name, name) == 0)
			{
				offset = (long) int3(fd.fd_seg[0].lsn) * path->bps + index * sizeof(os9_dir_entry);
				break;
			}
			index++;
		}
	}
	_os9_close(path);

	return offset;
}

/* A directory's file descriptor LSN, or 0. */
static u_int os9_directory_lsn(const char *directory)
{
	os9_path_id path;
	u_int lsn;

	if (_os9_open(&path, (char *) directory, FAM_DIR | FAM_READ) != 0)
	{
		return 0;
	}
	lsn = path->pl_fd_lsn;
	_os9_close(path);

	return lsn;
}

static void os9_poke(long offset, const void *bytes, size_t size)
{
	FILE *fp = fopen(OS9_DIR_IMAGE, "r+b");

	ASSERT("the image exists", fp != NULL);
	fseek(fp, offset, SEEK_SET);
	fwrite(bytes, 1, size, fp);
	fclose(fp);
}

/* Point a directory's entry for name at another directory. */
static void os9_relink(const char *directory, const char *name, u_int lsn)
{
	long offset = os9_entry_offset(directory, name);
	u_char bytes[3] = { (u_char) (lsn >> 16), (u_char) (lsn >> 8), (u_char) lsn };

	ASSERT("the entry exists", offset >= 0);
	os9_poke(offset + D_NAMELEN, bytes, sizeof(bytes));
}

static int count_text(const char *text, const char *find)
{
	int count = 0;

	while ((text = strstr(text, find)) != NULL)
	{
		count++;
		text++;
	}

	return count;
}

/* Directories reached by more than one entry, as each of these is by two,
   are listed once each: not once for each of the 2^20 ways to them.  A loop
   back up the tree is not followed either. */
void test_os9_dir_recurse_repeated_directories()
{
	char pathlist[OS9_DIR_DEPTH][256];
	char command[512];
	int status, level, length;

	remove(OS9_DIR_IMAGE);
	ASSERT_EC(0, system("../os9/os9 format -e " OS9_DIR_IMAGE " -l4000 > /dev/null 2>&1"));
	/* Every length is checked, which also tells GCC nothing is cut off. */
	for (level = 0; level < OS9_DIR_DEPTH; level++)
	{
		if (level == 0)
		{
			length = snprintf(pathlist[level], sizeof(pathlist[level]), OS9_DIR_IMAGE ",L1");
		}
		else
		{
			length = snprintf(pathlist[level], sizeof(pathlist[level]), "%s/L%d", pathlist[level - 1], level + 1);
		}
		ASSERT("the pathlist fits", length > 0 && length < (int) sizeof(pathlist[level]));
		length = snprintf(command, sizeof(command), "../os9/os9 makdir %s > /dev/null 2>&1", pathlist[level]);
		ASSERT("the command fits", length > 0 && length < (int) sizeof(command));
		ASSERT_EC(0, system(command));
		length = snprintf(command, sizeof(command), "../os9/os9 makdir %s/X > /dev/null 2>&1", pathlist[level]);
		ASSERT("the command fits", length > 0 && length < (int) sizeof(command));
		ASSERT_EC(0, system(command));
	}

	status = run_command_timed("../os9/os9 dir -r " OS9_DIR_IMAGE ",", 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(1 + 2 * OS9_DIR_DEPTH, count_text(os9_dir_output, "Directory of"));

	/* Each X now goes to the next level down, and the last back to the top. */
	for (level = 0; level < OS9_DIR_DEPTH; level++)
	{
		u_int lsn = os9_directory_lsn(level + 1 < OS9_DIR_DEPTH ? pathlist[level + 1] : pathlist[0]);

		ASSERT("the directory exists", lsn != 0);
		os9_relink(pathlist[level], "X", lsn);
	}

	status = run_command_timed("../os9/os9 dir -r " OS9_DIR_IMAGE ",", 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_WT, status);
	ASSERT_EQUALS(1 + OS9_DIR_DEPTH, count_text(os9_dir_output, "Directory of"));
	ASSERT_EQUALS(OS9_DIR_DEPTH, count_text(os9_dir_output, "already listed the directory"));

	status = run_command_timed("../os9/os9 dir -e -r " OS9_DIR_IMAGE ",", 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_WT, status);
	ASSERT_EQUALS(1 + OS9_DIR_DEPTH, count_text(os9_dir_output, "Directory of"));

	/* Without -r nothing is followed, so nothing is wrong. */
	status = run_command_timed("../os9/os9 dir -e " OS9_DIR_IMAGE ",L1", 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);

	remove(OS9_DIR_IMAGE);
}

/* A name whose last character doesn't have its top bit set is listed
   without running past the entry, and escaped if it can't be printed. */
void test_os9_dir_unended_name()
{
	static const char expected[] = "NNNNNNNNNNNNNNNNNNNNNNNNNNNN\\1\n";
	u_char name[D_NAMELEN];
	long offset;
	int status;

	remove(OS9_DIR_IMAGE);
	ASSERT_EC(0, system("../os9/os9 format -e " OS9_DIR_IMAGE " -l4000 > /dev/null 2>&1"));
	ASSERT_EC(0, system("../os9/os9 makdir " OS9_DIR_IMAGE ",NAMED > /dev/null 2>&1"));
	offset = os9_entry_offset(OS9_DIR_IMAGE ",.", "NAMED");
	ASSERT("the entry exists", offset >= 0);
	memset(name, 'N', sizeof(name));
	name[D_NAMELEN - 1] = 0x01;
	os9_poke(offset, name, sizeof(name));

	status = run_command_timed("../os9/os9 dir -e " OS9_DIR_IMAGE ",", 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the whole name, and no more", strstr(os9_dir_output, expected) != NULL);

	status = run_command_timed("../os9/os9 dir " OS9_DIR_IMAGE ",", 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the whole name, and no more", strstr(os9_dir_output, "NNNNNNNNNNNNNNNNNNNNNNNNNNNN\\1") != NULL);

	remove(OS9_DIR_IMAGE);
}

/* Pathnames that are empty or too long are refused, not copied past their
   buffer or read before it. */
void test_os9_dir_bad_pathnames()
{
	static char command[4096];
	int status;

	status = run_command_timed("../os9/os9 dir ''", 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);

	strcpy(command, "../os9/os9 dir ");
	memset(command + strlen(command), 'x', 3000);
	command[15 + 3000] = '\0';
	status = run_command_timed(command, 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);

	/* One that only grows too long when ',.' is added. */
	memset(command + 15, 'x', 1021);
	command[15 + 1021] = '\0';
	status = run_command_timed(command, 20, os9_dir_output, sizeof(os9_dir_output));
	ASSERT("refused without crashing", status != COMMAND_CRASHED && status != COMMAND_TIMED_OUT && status != 0);
}

/* Every pair is attempted, but a later success must not hide an open error. */
void test_os9_cmp_open_errors()
{
	char output[4096];
	int status;
	FILE *fp = fopen("test_cmp_source.txt", "wb");

	ASSERT("create comparison source", fp != NULL);
	fputs("same\n", fp);
	fclose(fp);
	remove("test_cmp_missing.txt");
	status = run_command_timed("../os9/os9 cmp test_cmp_missing.txt test_cmp_source.txt test_cmp_source.txt test_cmp_source.txt",
				   5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT("the later pair was compared", strstr(output, "Bytes compared:") != NULL);
	status = run_command_timed("../os9/os9 cmp test_cmp_source.txt test_cmp_missing.txt",
				   5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	status = run_command_timed("../os9/os9 cmp test_cmp_source.txt test_cmp_source.txt",
				   5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	remove("test_cmp_source.txt");
}

/* list's syntax accepts multiple files, in argument order. */
void test_os9_list_multiple_files()
{
	char output[4096];
	os9_path_id path;
	u_int size;
	int status;

	remove("test_list.dsk");
	ASSERT_EC(0, system("../os9/os9 format -q test_list.dsk > /dev/null 2>&1"));
	ASSERT_EC(0, _os9_create(&path, "test_list.dsk,ONE", FAM_WRITE, FAP_READ | FAP_WRITE));
	size = 6;
	ASSERT_EC(0, _os9_write(path, "first\r", &size));
	ASSERT_EC(0, _os9_close(path));
	ASSERT_EC(0, _os9_create(&path, "test_list.dsk,TWO", FAM_WRITE, FAP_READ | FAP_WRITE));
	size = 7;
	ASSERT_EC(0, _os9_write(path, "second\r", &size));
	ASSERT_EC(0, _os9_close(path));
	status = run_command_timed("../os9/os9 list test_list.dsk,ONE test_list.dsk,TWO", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(0, strcmp("first\nsecond\n", output));
	status = run_command_timed("../os9/os9 list test_list.dsk,ONE test_list.dsk,MISSING", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	remove("test_list.dsk");
}

/* An existing descriptor with missing data is a read error, not success. */
void test_os9_list_read_error()
{
	char output[4096];
	os9_path_id path;
	fd_stats fd;
	u_int size = 5;
	int status;

	remove("test_list_bad.dmk");
	ASSERT_EC(0, system("../os9/os9 format -q test_list_bad.dmk > /dev/null 2>&1"));
	ASSERT_EC(0, _os9_create(&path, "test_list_bad.dmk,TEXT", FAM_WRITE, FAP_READ | FAP_WRITE));
	ASSERT_EC(0, _os9_write(path, "text\r", &size));
	ASSERT_EC(0, _os9_gs_fd(path, sizeof(fd), &fd));
	ASSERT_EC(0, _os9_close(path));
	image_remove_sector("test_list_bad.dmk", int3(fd.fd_seg[0].lsn) / 18, 0,
			    int3(fd.fd_seg[0].lsn) % 18 + 1);
	status = run_command_timed("../os9/os9 list test_list_bad.dmk,TEXT", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	/* cmp must preserve a read failure through closing both paths too. */
	status = run_command_timed("../os9/os9 cmp test_list_bad.dmk,TEXT test_list_bad.dmk,TEXT", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	remove("test_list_bad.dmk");
}

/* Run "os9 format" and give back its exit status, keeping its output. */
static int format_command(const char *arguments, char *output, size_t capacity)
{
	/* WEXITSTATUS takes the address of its argument on macOS, so it cannot be
	   given a call. */
	int status = real_os9_command(arguments, output, capacity);

	return WEXITSTATUS(status);
}

/* The numbering an image records, as os9 reads it back. */
static void recorded_numbering(const char *image, unsigned int first[2])
{
	char pathlist[80];
	os9_path_id path;

	snprintf(pathlist, sizeof(pathlist), "%s,@", image);
	ASSERT_EC(0, _os9_open(&path, pathlist, FAM_READ));
	first[0] = path->first_sector[0];
	first[1] = path->first_sector[1];
	ASSERT_EC(0, _os9_close(path));
}

/* The total sectors an image records, or 0 if it cannot be opened. */
static unsigned int recorded_total(const char *image)
{
	char pathlist[80];
	os9_path_id path;
	unsigned int total = 0;

	snprintf(pathlist, sizeof(pathlist), "%s,@", image);
	if (_os9_open(&path, pathlist, FAM_READ) == 0)
	{
		total = int3(path->lsn0->dd_tot);
		_os9_close(path);
	}

	return total;
}

static int image_exists(const char *image)
{
	FILE *fp = fopen(image, "rb");

	if (fp == NULL)
	{
		return 0;
	}

	fclose(fp);

	return 1;
}

void test_os9_format_first_sector()
{
	char output[4096];
	unsigned int first[2];
	int status;

	/* Numbered from 1 unless asked, and from 0 when asked. */
	remove("test_fs.dmk");
	status = format_command("format -q -t35 -st18 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	recorded_numbering("test_fs.dmk", first);
	ASSERT_EQUALS(1, first[0]);
	ASSERT_EQUALS(1, first[1]);

	remove("test_fs.dmk");
	status = format_command("format -q -t35 -st18 -I0 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	recorded_numbering("test_fs.dmk", first);
	ASSERT_EQUALS(0, first[0]);
	ASSERT_EQUALS(0, first[1]);

	/* A number for each side. */
	remove("test_fs.dmk");
	status = format_command("format -q -ds -t35 -st18 -I1,19 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	recorded_numbering("test_fs.dmk", first);
	ASSERT_EQUALS(1, first[0]);
	ASSERT_EQUALS(19, first[1]);

	/* A number for each side needs two sides, whichever container is asked for.
	   The single value still describes a single sided disk. */
	remove("test_fs.dmk");
	status = format_command("format -q -t35 -st18 -I1,19 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the refusal names the sides", strstr(output, "Invalid initial sector values requested for single sided disk") != NULL);
	ASSERT_EQUALS(0, image_exists("test_fs.dmk"));

	remove("test_fs.dsk");
	status = format_command("format -q -t35 -st18 -I1,19 test_fs.dsk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT_EQUALS(0, image_exists("test_fs.dsk"));

	remove("test_fs.dsk");
	status = format_command("format -q -t35 -st18 -I1 test_fs.dsk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	remove("test_fs.dsk");

	/* 240 is the last start a sixteen sector track allows. */
	remove("test_fs.dmk");
	status = format_command("format -q -t35 -st16 -I240 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);

	remove("test_fs.dmk");
	status = format_command("format -q -t35 -st16 -I241 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the refusal names the limit", strstr(output, "past 255") != NULL);
	ASSERT_EQUALS(0, image_exists("test_fs.dmk"));

	/* Track 0 holds ten sectors and fits from 246; the tracks after it hold
	   sixteen and do not, so the whole disk is checked, not just track 0. */
	status = format_command("format -q -t80 -st16 -sz10 -I246 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the refusal names the limit", strstr(output, "past 255") != NULL);
	status = format_command("format -q -ds -t80 -st16 -sz10 -I246,0 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT_EQUALS(0, image_exists("test_fs.dmk"));

	/* A number that is not a number is refused, not read as zero. */
	status = format_command("format -q -t35 -st18 -I300 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the refusal names the option", strstr(output, "-I wants") != NULL);
	status = format_command("format -q -t35 -st18 -Ix test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	status = format_command("format -q -t35 -st18 -I-1 test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	status = format_command("format -q -t35 -st18 -I1,x test_fs.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT_EQUALS(0, image_exists("test_fs.dmk"));
}

void test_os9_format_numbering_defaults()
{
	char output[4096];
	unsigned int first[2];
	FILE *fp;
	u_char header[4];
	size_t got;
	int status;

	/* -k asks for a track numbered from 0, which a DMK records. */
	remove("test_kn.dmk");
	status = format_command("format -q -k -t35 -st18 test_kn.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	recorded_numbering("test_kn.dmk", first);
	ASSERT_EQUALS(0, first[0]);

	/* Raw and VDK number their own sectors, so they keep 1 and still work. */
	remove("test_kn.dsk");
	status = format_command("format -q -k test_kn.dsk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	recorded_numbering("test_kn.dsk", first);
	ASSERT_EQUALS(1, first[0]);

	remove("test_kn.vdk");
	status = format_command("format -q -k test_kn.vdk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	recorded_numbering("test_kn.vdk", first);
	ASSERT_EQUALS(1, first[0]);

	/* Asking outright for a number they cannot hold warns, and goes on. */
	remove("test_kn.vdk");
	status = format_command("format -q -I0 test_kn.vdk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the dropped number is reported",
	       strstr(output, "does not include a mechanism to express physical sector numbers") != NULL);
	ASSERT("the report is a warning", strstr(output, "Warning:") != NULL);

	/* A number for each side is dropped the same way, with the same words. */
	remove("test_kn.vdk");
	status = format_command("format -q -ds -I0,5 test_kn.vdk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("per-side numbering is reported",
	       strstr(output, "does not include a mechanism to express physical sector numbers") != NULL);

	/* JVC holds one number, in header byte 3, so nothing is dropped. */
	remove("test_kn.jvc");
	status = format_command("format -q -I0 test_kn.jvc", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("nothing was dropped", strstr(output, "does not include a mechanism") == NULL);
	fp = fopen("test_kn.jvc", "rb");
	ASSERT("the image was made", fp != NULL);
	if (fp != NULL)
	{
		got = fread(header, 1, sizeof(header), fp);
		ASSERT_EQUALS(sizeof(header), got);
		fclose(fp);
		ASSERT_EQUALS(0, header[3]);
	}

	/* It records a number but has room for only one, so a value per side is
	   refused rather than written as a disk that was not asked for. */
	remove("test_kn.jvc");
	status = format_command("format -q -ds -I0,19 test_kn.jvc", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the refusal names the reason", strstr(output, "records one initial sector number") != NULL);
	ASSERT_EQUALS(0, image_exists("test_kn.jvc"));

	/* A raw image takes the same arguments, records nothing and says so: the
	   same command has to make the same disk whatever the output format. */
	remove("test_kn.dsk");
	status = format_command("format -q -ds -I1,19 test_kn.dsk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("per-side numbering is reported",
	       strstr(output, "does not include a mechanism to express physical sector numbers") != NULL);
	ASSERT_EQUALS(1, image_exists("test_kn.dsk"));

	remove("test_kn.dmk");
	remove("test_kn.dsk");
	remove("test_kn.vdk");
	remove("test_kn.jvc");
}

void test_os9_format_error_paths()
{
	char output[4096];
	const char *containers[] = { "dmk", "sdf", "dsk", "vdk", "jvc" };
	char name[32];
	FILE *fp;
	long size;
	size_t i;
	int status;

	/* A layout the format cannot hold is refused by the library, and the
	   refusal arrives as two lines: the layout, then the code. */
	remove("test_err.dmk");
	status = format_command("format -q -sd -t35 -st18 test_err.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("the layout is named",
	       strstr(output, "can't have this layout in this format") != NULL);
	ASSERT("the code is reported", strstr(output, "error 187 formatting") != NULL);
	ASSERT_EQUALS(0, image_exists("test_err.dmk"));

	/* An image that is already there is kept, not overwritten. */
	remove("test_err.dmk");
	status = format_command("format -q -t2 -st18 test_err.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	size = -1;
	fp = fopen("test_err.dmk", "rb");
	ASSERT("the first image was made", fp != NULL);
	if (fp != NULL)
	{
		ASSERT_EQUALS(0, fseek(fp, 0, SEEK_END));
		size = ftell(fp);
		fclose(fp);
	}
	status = format_command("format -q -t2 -st18 test_err.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_FAE, status);
	ASSERT("the reason is given",
	       strstr(output, "exists, and only a raw image replaces one") != NULL);
	fp = fopen("test_err.dmk", "rb");
	ASSERT("the image is still there", fp != NULL);
	if (fp != NULL)
	{
		ASSERT_EQUALS(0, fseek(fp, 0, SEEK_END));
		ASSERT_EQUALS(size, ftell(fp));
		fclose(fp);
	}
	remove("test_err.dmk");

	/* The shapes of -I that are not one or two numbers: an empty first field,
	   a missing second field, trailing junk, and no number at all. */
	{
		const char *shapes[] = { "-I,5", "-I1,", "-I1x", "-I" };
		char arguments[64];
		size_t s;

		for (s = 0; s < sizeof(shapes) / sizeof(shapes[0]); s++)
		{
			snprintf(arguments, sizeof(arguments), "format -q -t2 -st18 %s test_err.dmk",
				 shapes[s]);
			remove("test_err.dmk");
			status = format_command(arguments, output, sizeof(output));
			ASSERT_EQUALS(EOS_SECT, status);
			ASSERT("the shape is named as the problem",
			       strstr(output, "-I wants a sector number") != NULL);
			ASSERT_EQUALS(0, image_exists("test_err.dmk"));
		}
	}

	/* A container that records the number has nothing to report: no warning and
	   no dropped request. */
	remove("test_err.dmk");
	status = format_command("format -q -t2 -st18 -I0 test_err.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("nothing was dropped",
	       strstr(output, "does not include a mechanism") == NULL);
	ASSERT("nothing was warned about", strstr(output, "Warning:") == NULL);
	remove("test_err.dmk");

	/* A number for each side needs two sides in every container: the refusal is
	   the same whichever holds the disk. */
	for (i = 0; i < sizeof(containers) / sizeof(containers[0]); i++)
	{
		char arguments[64];

		snprintf(name, sizeof(name), "test_err.%s", containers[i]);
		remove(name);
		snprintf(arguments, sizeof(arguments), "format -q -t35 -st18 -I0,19 %s", name);
		status = format_command(arguments, output, sizeof(output));
		ASSERT_EQUALS(EOS_SECT, status);
		ASSERT("the sides are named as the problem",
		       strstr(output, "Invalid initial sector values requested for single sided disk") != NULL);
		ASSERT_EQUALS(0, image_exists(name));
	}
}

void test_os9_format_single_density()
{
	char output[4096];
	unsigned int total;
	int status;

	/* Every track single density. */
	remove("test_sd.dmk");
	status = format_command("format -q -sd -t35 -st10 test_sd.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	total = recorded_total("test_sd.dmk");
	ASSERT_EQUALS(35 * 10, total);

	/* Track 0 side 0 alone, the shape OS-9 and the Dragon Beta record. */
	remove("test_sd.dmk");
	status = format_command("format -q -e -t80 -st16 -sz10 -sd0 test_sd.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	total = recorded_total("test_sd.dmk");
	ASSERT_EQUALS((80 * 16) - 16 + 10, total);

	/* A short track 0 is one track and not one per side, so the disk stays
	   usable: dcheck walks the numbering of every sector. */
	remove("test_sd.dmk");
	status = format_command("format -q -e -ds -t80 -st16 -sz10 -sd0 test_sd.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	total = recorded_total("test_sd.dmk");
	ASSERT_EQUALS((80 * 16 * 2) - 16 + 10, total);
	status = format_command("dcheck test_sd.dmk", output, sizeof(output));
	ASSERT_EQUALS(0, status);

	/* More sectors than a single density track holds is refused. */
	remove("test_sd.dmk");
	status = format_command("format -q -sd -t35 -st18 test_sd.dmk", output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT_EQUALS(0, image_exists("test_sd.dmk"));

	remove("test_sd.dmk");
}

/* A command line format refuses exits with EOS_IA, not 0, says why, and
   makes no image. */
void test_os9_format_option_errors()
{
	static const struct
	{
		const char *option;
		const char *message;
	} refused[] = {
		{"-c3", "cluster size must be a power of two"},
		{"-c0", "cluster size must be a power of two"},
		{"-bs300", "bytes per sector must be a multiple of 256"},
		{"-bX", "unknown option 'bX'"},
		{"-dX", "unknown option 'dX'"},
		{"-sX", "unknown option 'sX'"},
		{"-Z", "unknown option 'Z'"},
		{"-fnosuch", "unknown format 'nosuch'"},
	};
	char command[64];
	char output[512];
	size_t i;
	int status;
	int length;

	for (i = 0; i < sizeof(refused) / sizeof(refused[0]); i++)
	{
		remove("test_opt.dmk");
		length = snprintf(command, sizeof(command), "format -q %s test_opt.dmk", refused[i].option);
		ASSERT_EQUALS(1, length > 0 && (size_t) length < sizeof(command));
		status = format_command(command, output, sizeof(output));
		ASSERT_EQUALS(EOS_IA, status);
		ASSERT_EQUALS(1, strstr(output, refused[i].message) != NULL);
		ASSERT_EQUALS(0, image_exists("test_opt.dmk"));
	}

	/* Help is not an error. */
	status = format_command("format -h", output, sizeof(output));
	ASSERT_EQUALS(0, status);

	remove("test_opt.dmk");
}

int main()
{
	remove("test.dsk");
	RUN(test_os9_command_format);
	RUN(test_os9_cmp_open_errors);
	RUN(test_os9_list_multiple_files);
	RUN(test_os9_list_read_error);
	RUN(test_os9_command_copy_metadata);
	RUN(test_os9_command_copy_exit_status);
	RUN(test_os9_command_format_rejects_bad_t0s);
	RUN(test_os9_command_root_past_short_t0);
	RUN(test_os9_command_no_comma_spec);
	RUN(test_os9_command_copy_raw_path);
	RUN(test_os9_command_copy_eol_same_type);

	RUN(test_os9_command_copy_refuses_disk_images);
	RUN(test_os9_command_dsave_refuses_disk_images);
	RUN(test_os9_command_dsave_executable);
	RUN(test_os9_command_format_formats);
	RUN(test_os9_commands_on_images_with_tracks);
	RUN(test_os9_reveal_container_data);
	RUN(test_os9_format_first_sector);
	RUN(test_os9_format_numbering_defaults);
	RUN(test_os9_format_error_paths);
	RUN(test_os9_format_single_density);
	RUN(test_os9_format_option_errors);
	RUN(test_os9_reveal_container_fields);
	RUN(test_os9_gen_on_images_with_tracks);
	RUN(test_os9_raw_extend_of_quick_format);
	RUN(test_os9_gen_on_quick_format);
	RUN(test_os9_gen_on_full_format);
	RUN(test_os9_gen_dragon_track_size);
	RUN(test_os9_gen_create_error);
	RUN(test_os9_free_of_real_disk);
	RUN(test_os9_dir_extended_of_real_disk);
	RUN(test_os9_dir_extended_missing_fd);
	RUN(test_os9_fstat_of_real_disk);
	RUN(test_os9_dcheck_of_real_disk);
	RUN(test_os9_ident_of_real_disk);
	RUN(test_os9_dcheck_after_changing_real_disk);
	RUN(test_os9_48_segments_read);
	RUN(test_os9_48_segments_dcheck);
	RUN(test_os9_48_segments_directory_dcheck);
	RUN(test_os9_48_segments_cannot_grow);
	RUN(test_os9_48_segments_delete);
	RUN(test_os9_real_clusters);
	RUN(test_os9_real_clusters_delete);
	RUN(test_os9_dir_recurse_repeated_directories);
	RUN(test_os9_dir_unended_name);
	RUN(test_os9_dir_bad_pathnames);
	return TEST_REPORT();
}
