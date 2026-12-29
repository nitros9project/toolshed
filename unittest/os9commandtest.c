/*
 * ALWAYS BE TESTING!!!
 *
 * ALWAYS BE WRITING MORE TESTS!!!
 *
 * THIS WORK IS **NEVER** DONE!!!
 */

#include "tinytest.h"
#include <toolshed.h>
#include <os9module.h>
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

/* With 8 sector clusters, the kernel track at LSN 612 starts in the middle
   of cluster 76. gen used to round its first cluster up to 77, leaving LSN
   612-615 free, so a file copied in afterwards overwrote them. */
void test_os9_gen_track_mid_cluster()
{
	const char *image = "test_gen_cluster.dsk";
	static u_char track[16 * 256], copy[16 * 256], sector[256];
	FILE *fp;
	size_t got, written;
	int i;

	remove(image);
	ASSERT_EC(0, system("../os9/os9 format -q -l2048 -c8 test_gen_cluster.dsk > /dev/null 2>&1"));
	write_filled("test_gen_cluster_track.bin", 0x4F, sizeof(track));
	ASSERT_EC(0, system("../os9/os9 gen -t=test_gen_cluster_track.bin test_gen_cluster.dsk > /dev/null 2>&1"));

	/* Clusters 76 to 78, LSN 608-631, hold the track. */
	fp = fopen(image, "rb");
	ASSERT("open the image", fp != NULL);
	fseek(fp, 256L, SEEK_SET);
	got = fread(sector, 1, sizeof(sector), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(sector), got);
	for (i = 76; i <= 78; i++)
	{
		ASSERT("the cluster is allocated", (sector[i / 8] & (0x80 >> (i % 8))) != 0);
	}

	/* A file big enough to reach the track's clusters goes around them. */
	fp = fopen("test_gen_cluster_big.bin", "wb");
	ASSERT("make the file", fp != NULL);
	for (i = 0; i < 700; i++)
	{
		written = fwrite(sector, 1, sizeof(sector), fp);
		ASSERT_EQUALS(sizeof(sector), written);
	}
	fclose(fp);
	ASSERT_EC(0, system("../os9/os9 copy test_gen_cluster_big.bin test_gen_cluster.dsk,BIG > /dev/null 2>&1"));

	memset(track, 0x4F, sizeof(track));
	fp = fopen(image, "rb");
	ASSERT("open the image", fp != NULL);
	fseek(fp, 612 * 256L, SEEK_SET);
	got = fread(copy, 1, sizeof(copy), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(copy), got);
	ASSERT_MEM_EQUALS(track, copy, sizeof(track));

	remove(image);
	remove("test_gen_cluster_track.bin");
	remove("test_gen_cluster_big.bin");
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

/* A hard disk image's sectors have no numbers within a track, so a track may
   have more of them than a sector number can count. */
void test_os9_format_long_tracks()
{
	/* 257, 65537, 524287 and 257 sectors in each track. */
	static const char *const sizes[] = { "-l514", "-l65537", "-l524287", "-l524280" };
	static u_char track[16 * 256], copy[16 * 256];
	char command[128];
	char output[4096];
	int status;
	size_t i, got;
	FILE *fp;

	for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
	{
		int length = snprintf(command, sizeof(command), "format -q %s test_long.dsk", sizes[i]);

		ASSERT("the command fits", length > 0 && length < (int) sizeof(command));
		remove("test_long.dsk");
		status = format_command(command, output, sizeof(output));
		ASSERT_EQUALS(0, status);
		ASSERT_STRING_EQUALS("", output);
	}

	/* The last one can be used. */
	write_filled("test_long_track.bin", 0x4F, sizeof(track));
	ASSERT_EC(0, system("../os9/os9 copy test_long_track.bin test_long.dsk,FILE > /dev/null 2>&1"));
	ASSERT_EC(0, system("../os9/os9 gen -t=test_long_track.bin test_long.dsk > /dev/null 2>&1"));
	ASSERT_EC(0, system("../os9/os9 copy test_long.dsk,FILE test_long_out.bin > /dev/null 2>&1"));

	memset(track, 0x4F, sizeof(track));
	fp = fopen("test_long_out.bin", "rb");
	ASSERT("the file is copied back", fp != NULL);
	got = fread(copy, 1, sizeof(copy), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(copy), got);
	ASSERT_MEM_EQUALS(track, copy, sizeof(track));

	/* A hard disk's kernel track is at LSN 612. */
	fp = fopen("test_long.dsk", "rb");
	ASSERT("open the image", fp != NULL);
	fseek(fp, 612 * 256L, SEEK_SET);
	got = fread(copy, 1, sizeof(copy), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(copy), got);
	ASSERT_MEM_EQUALS(track, copy, sizeof(track));

	status = format_command("dcheck test_long.dsk", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the disk is intact", strstr(output, "file structure is intact") != NULL);

	/* A format that numbers the sectors still can't have such a track. */
	remove("test_long.jvc");
	status = format_command("format -q -l514 test_long.jvc", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the refusal names the limit", strstr(output, "past 255") != NULL);
	ASSERT_EQUALS(0, image_exists("test_long.jvc"));
	remove("test_long.vdk");
	status = format_command("format -q -l514 test_long.vdk", output, sizeof(output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the refusal names the limit", strstr(output, "past 255") != NULL);
	ASSERT_EQUALS(0, image_exists("test_long.vdk"));

	remove("test_long.dsk");
	remove("test_long_track.bin");
	remove("test_long_out.bin");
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

/* id shows the whole of LSN0 of a disk that OS-9 made. */
void test_os9_id_of_real_disk()
{
	static const char expected[] =
		"\nLSN0 Information:\n"
		"  Total sectors   :   630\n"
		"  Track size      :   18\n"
		"  Bytes in bitmap :   79\n"
		"  Sectors/Cluster :   1\n"
		"  Root dir sector :   2\n"
		"  Disk owner      :   0.0  \n"
		"  Disk attributes :   dsewrewr\n"
		"  Disk ID         :   $1973\n"
		"  Disk format     :   $2 (48 TPI, Double Density, Single Sided)\n"
		"  Sectors/track   :   18\n"
		"  Boot sector     :   0\n"
		"  Bootfile size   :   0\n"
		"  Creation date   :   02/14/1987 12:37\n"
		"  Disk name       :   FILES\n"
		"  Bytes/Sector    :   256\n"
		"  Sectors Track 0 :   18\n";
	char output[4096];
	int status;

	status = real_os9_command("id " REAL_OS9, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS(expected, output);
}

/* Each bit of the format byte is named, and a 68K LSN0 adds its own fields. */
void test_os9_id_formats()
{
	char output[4096];
	int status;

	remove("test_id_ds.dsk");
	remove("test_id_sd.dmk");
	remove("test_id_osk.dsk");
	remove("test_id_512.dsk");
	status = run_command_timed("../os9/os9 format -q -ds -t80 -9 -nIDTEST test_id_ds.dsk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 format -q -sd -st10 -sz10 test_id_sd.dmk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 format -q -k test_id_osk.dsk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 format -q -bs512 test_id_512.dsk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../os9/os9 id test_id_ds.dsk", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("96 tpi, double density, double sided",
	       strstr(output, "  Disk format     :   $7 (96 TPI, Double Density, Double Sided)\n") != NULL);
	ASSERT("the total", strstr(output, "  Total sectors   :   2880\n") != NULL);
	ASSERT("the name", strstr(output, "  Disk name       :   IDTEST\n") != NULL);
	ASSERT("no 68K fields", strstr(output, "Sync Bytes") == NULL);

	status = run_command_timed("../os9/os9 id test_id_sd.dmk", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("48 tpi, single density, single sided",
	       strstr(output, "  Disk format     :   $0 (48 TPI, Single Density, Single Sided)\n") != NULL);
	ASSERT("the track 0 sectors", strstr(output, "  Sectors Track 0 :   10\n") != NULL);

	status = run_command_timed("../os9/os9 id test_id_osk.dsk", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the sync bytes", strstr(output, "  Sync Bytes      :   $4372757A (CRUZ)\n") != NULL);
	ASSERT("the bitmap sector", strstr(output, "  Bitmap Sector   :   1\n") != NULL);
	ASSERT("the version", strstr(output, "  LSN0 Version ID :   1\n") != NULL);
	ASSERT("the 68K track 0 sectors", strstr(output, "  Sectors Track 0 :   18\n") != NULL);

	status = run_command_timed("../os9/os9 id test_id_512.dsk", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the sector size", strstr(output, "  Bytes/Sector    :   512\n") != NULL);

	/* Every disk named is shown, in order. */
	status = run_command_timed("../os9/os9 id test_id_ds.dsk test_id_sd.dmk", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(2, count_text(output, "LSN0 Information:"));
	ASSERT("the first disk first",
	       strstr(output, "IDTEST") != NULL && strstr(output, "IDTEST") < strstr(output, "Single Density"));

	remove("test_id_ds.dsk");
	remove("test_id_sd.dmk");
	remove("test_id_osk.dsk");
	remove("test_id_512.dsk");
}

/* A disk that can't be opened stops id with its error; no disk shows help. */
void test_os9_id_errors()
{
	char output[4096];
	int status;

	remove("test_id_missing.dsk");
	status = run_command_timed("../os9/os9 id test_id_missing.dsk", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT("the error is reported", strstr(output, "error 216 opening 'test_id_missing.dsk") != NULL);
	ASSERT("nothing is shown", strstr(output, "LSN0 Information:") == NULL);

	status = run_command_timed("../os9/os9 id", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("help", strstr(output, "Syntax: id") != NULL);
}

/* Write bytes to a host file. */
static void write_bytes(const char *pathname, const u_char *bytes, size_t size)
{
	FILE *fp = fopen(pathname, "wb");

	ASSERT("create the file", fp != NULL);
	if (fp == NULL)
		return;
	fwrite(bytes, 1, size, fp);
	fclose(fp);
}

/* Check a host file holds exactly these bytes. */
static void check_bytes(const char *pathname, const u_char *bytes, size_t size)
{
	u_char back[1024];
	long got = read_file(pathname, back, sizeof(back));

	ASSERT_EQUALS((long) size, got);
	if (got == (long) size)
		ASSERT_EQUALS(0, memcmp(bytes, back, size));
}

/* modbust splits merged 6809 modules into one file each, named for the
   module, and steps over what isn't a module between them. */
void test_os9_modbust_6809()
{
	static const u_char first[] = {
		0x87, 0xCD, 0x00, 0x15, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 'B', '6', 0x80 | 'A', 0x01, 0x02, 0x03
	};
	static const u_char second[] = {
		0x87, 0xCD, 0x00, 0x13, 0x00, 0x0D, 0x21, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 0x80 | 'B', 0x04, 0x05, 0x06
	};
	u_char merged[sizeof(first) + 2 + sizeof(second)];
	char output[4096];
	int status;
	size_t at = 0;

	/* Two bytes that are not a module sit between the two. */
	memcpy(merged, first, sizeof(first));
	at = sizeof(first);
	merged[at++] = 0x12;
	merged[at++] = 0x34;
	memcpy(merged + at, second, sizeof(second));
	at += sizeof(second);
	ASSERT_EQUALS(sizeof(merged), at);

	remove("TMB6A");
	remove("TMB");
	write_bytes("test_modbust.bin", merged, sizeof(merged));
	status = run_command_timed("../os9/os9 modbust test_modbust.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the first is named", strstr(output, "Busting module TMB6A...") != NULL);
	ASSERT("the second is named", strstr(output, "Busting module TMB...") != NULL);
	check_bytes("TMB6A", first, sizeof(first));
	check_bytes("TMB", second, sizeof(second));

	remove("TMB6A");
	remove("TMB");
	remove("test_modbust.bin");
}

/* An OS-9/68K module, with its 4 byte size and name offset, is busted too. */
void test_os9_modbust_68k()
{
	u_char module[0x40];
	char output[4096];
	int status;
	int i;

	memset(module, 0, sizeof(module));
	module[0] = 0x4A;	/* M$ID */
	module[1] = 0xFC;
	module[3] = 0x01;	/* M$SysRev */
	module[7] = sizeof(module);	/* M$Size */
	module[15] = 0x30;	/* M$Name */
	memcpy(module + 0x30, "TMBK", 5);
	for (i = 0x35; i < (int) sizeof(module); i++)
		module[i] = (u_char) (0x80 + i);	/* the CRC and the like */

	remove("TMBK");
	write_bytes("test_modbust.bin", module, sizeof(module));
	status = run_command_timed("../os9/os9 modbust test_modbust.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("it is named", strstr(output, "Busting module TMBK...") != NULL);
	check_bytes("TMBK", module, sizeof(module));

	remove("TMBK");
	remove("test_modbust.bin");
}

/* A merged file that can't be opened is an error; no file shows help. */
void test_os9_modbust_errors()
{
	char output[4096];
	int status;

	remove("test_modbust_missing.bin");
	status = run_command_timed("../os9/os9 modbust test_modbust_missing.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT("the error is reported",
	       strstr(output, "error 216 opening file test_modbust_missing.bin") != NULL);

	status = run_command_timed("../os9/os9 modbust", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("help", strstr(output, "Syntax: modbust") != NULL);
}

/* padrom pads at the end with $FF, or at the start with -b, and with the
   character -c gives.  A file already the size is left alone. */
void test_os9_padrom_pads()
{
	static const u_char end_ff[] = { 'A', 'B', 'C', 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
	static const u_char start_space[] = { ' ', ' ', ' ', ' ', ' ', 'A', 'B', 'C' };
	static const u_char end_a[] = { 'A', 'B', 'C', 'A', 'A', 'A' };
	char output[4096];
	int status;

	write_bytes("test_padrom1.bin", (const u_char *) "ABC", 3);
	write_bytes("test_padrom2.bin", (const u_char *) "ABC", 3);
	status = run_command_timed("../os9/os9 padrom 8 test_padrom1.bin test_padrom2.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", end_ff, sizeof(end_ff));
	check_bytes("test_padrom2.bin", end_ff, sizeof(end_ff));

	/* The right size already, so nothing changes. */
	status = run_command_timed("../os9/os9 padrom 8 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", end_ff, sizeof(end_ff));

	write_bytes("test_padrom1.bin", (const u_char *) "ABC", 3);
	status = run_command_timed("../os9/os9 padrom -b -c=32 8 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", start_space, sizeof(start_space));

	/* The options may follow, and -c takes any base. */
	write_bytes("test_padrom1.bin", (const u_char *) "ABC", 3);
	status = run_command_timed("../os9/os9 padrom 6 test_padrom1.bin -c0101", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", end_a, sizeof(end_a));

	remove("test_padrom1.bin");
	remove("test_padrom2.bin");
}

/* padrom pads a file in an OS-9 image as well. */
void test_os9_padrom_in_image()
{
	static const u_char padded[] = { 0x00, 0x00, 0x00, 0x00, 'R', 'O', 'M' };
	char rom[] = "ROM";
	coco_file_stat fstat;
	coco_path_id path;
	u_char back[16];
	u_int size;
	error_code ec;
	int status;

	remove("test_padrom.dsk");
	status = run_command_timed("../os9/os9 format -q test_padrom.dsk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	memset(&fstat, 0, sizeof(fstat));
	fstat.perms = FAP_READ | FAP_WRITE;
	ec = _coco_create(&path, "test_padrom.dsk,ROM", FAM_WRITE, &fstat);
	ASSERT_EQUALS(0, ec);
	size = 3;
	ec = _coco_write(path, rom, &size);
	ASSERT_EQUALS(0, ec);
	_coco_close(path);

	status = run_command_timed("../os9/os9 padrom -b -c0 7 test_padrom.dsk,ROM", 5, NULL, 0);
	ASSERT_EQUALS(0, status);

	ec = _coco_open(&path, "test_padrom.dsk,ROM", FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(back);
	ec = _coco_read(path, back, &size);
	ASSERT_EQUALS(0, ec);
	_coco_close(path);
	ASSERT_EQUALS(sizeof(padded), size);
	ASSERT_EQUALS(0, memcmp(padded, back, sizeof(padded)));

	remove("test_padrom.dsk");
}

/* A file bigger than the pad size, a pad size that isn't one and a file that
   isn't there are all errors, named with the file, and the file is left as
   it was. */
void test_os9_padrom_errors()
{
	char output[4096];
	int status;

	/* EOS_PADROM is past 255, so it exits 1 rather than as 2. */
	write_bytes("test_padrom1.bin", (const u_char *) "ABCDEF", 6);
	status = run_command_timed("../os9/os9 padrom 4 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(1, status);
	ASSERT("the file is named", strstr(output, "padrom: error 258 padding 'test_padrom1.bin'") != NULL);
	ASSERT("the reason is given", strstr(output, "file is larger than pad size") != NULL);
	check_bytes("test_padrom1.bin", (const u_char *) "ABCDEF", 6);

	status = run_command_timed("../os9/os9 padrom 0 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("the reason is given", strstr(output, "illegal pad size '0'") != NULL);
	status = run_command_timed("../os9/os9 padrom junk test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	status = run_command_timed("../os9/os9 padrom -3 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	check_bytes("test_padrom1.bin", (const u_char *) "ABCDEF", 6);

	/* A pad character must be given, and fit in a byte. */
	status = run_command_timed("../os9/os9 padrom -c 8 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("the reason is given", strstr(output, "-c needs a pad character") != NULL);
	status = run_command_timed("../os9/os9 padrom -c= 8 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	status = run_command_timed("../os9/os9 padrom -c256 8 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("the reason is given", strstr(output, "pad character '256' is not 0 to 255") != NULL);
	check_bytes("test_padrom1.bin", (const u_char *) "ABCDEF", 6);

	/* The first file that fails stops the rest. */
	remove("test_padrom_missing.bin");
	write_bytes("test_padrom2.bin", (const u_char *) "AB", 2);
	status = run_command_timed("../os9/os9 padrom 8 test_padrom_missing.bin test_padrom2.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT("the file is named", strstr(output, "error 216 padding 'test_padrom_missing.bin'") != NULL);
	check_bytes("test_padrom2.bin", (const u_char *) "AB", 2);

	/* No file, or no pad size, shows help. */
	status = run_command_timed("../os9/os9 padrom", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("help", strstr(output, "Syntax: padrom") != NULL);
	status = run_command_timed("../os9/os9 padrom 8", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("help", strstr(output, "Syntax: padrom") != NULL);

	remove("test_padrom1.bin");
	remove("test_padrom2.bin");
}

/* Padding more than one write's worth, an empty file, and a binary pad
   character. */
void test_os9_padrom_sizes()
{
	static u_char expected[600];
	char output[4096];
	int status;

	memset(expected, 0xFF, sizeof(expected));
	memcpy(expected, "XYZ", 3);
	write_bytes("test_padrom1.bin", (const u_char *) "XYZ", 3);
	status = run_command_timed("../os9/os9 padrom 600 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", expected, sizeof(expected));

	memset(expected, 0xFF, sizeof(expected));
	memcpy(expected + sizeof(expected) - 3, "XYZ", 3);
	write_bytes("test_padrom1.bin", (const u_char *) "XYZ", 3);
	status = run_command_timed("../os9/os9 padrom -b 600 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", expected, sizeof(expected));

	/* An empty file is all padding, at either end. */
	memset(expected, 'A', 5);
	write_bytes("test_padrom1.bin", expected, 0);
	status = run_command_timed("../os9/os9 padrom -b -c%1000001 5 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", expected, 5);
	write_bytes("test_padrom1.bin", expected, 0);
	status = run_command_timed("../os9/os9 padrom -c65 5 test_padrom1.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	check_bytes("test_padrom1.bin", expected, 5);

	remove("test_padrom1.bin");
}

/* Padding past what an image can hold is reported, not ignored. */
void test_os9_padrom_disk_full()
{
	char output[4096];
	int status;

	remove("test_padrom_full.dsk");
	status = run_command_timed("../os9/os9 format -q -t2 test_padrom_full.dsk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	write_bytes("test_padrom1.bin", (const u_char *) "AB", 2);
	status = run_command_timed("../os9/os9 copy test_padrom1.bin test_padrom_full.dsk,AB", 5, NULL, 0);
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../os9/os9 padrom 100000 test_padrom_full.dsk,AB", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_DF, status);
	ASSERT("the file is named", strstr(output, "error 248 padding 'test_padrom_full.dsk,AB'") != NULL);

	remove("test_padrom_full.dsk");
	remove("test_padrom1.bin");
}

/* TSPadROM refuses a negative pad size rather than padding nearly 4 GiB. */
void test_os9_padrom_library_negative_size()
{
	error_code ec;

	write_bytes("test_padrom1.bin", (const u_char *) "AB", 2);
	ec = TSPadROM("test_padrom1.bin", -1, 0, 0);
	ASSERT_EQUALS(EOS_IA, ec);
	ec = TSPadROM("test_padrom1.bin", -1, 0, 1);
	ASSERT_EQUALS(EOS_IA, ec);
	check_bytes("test_padrom1.bin", (const u_char *) "AB", 2);
	remove("test_padrom1.bin");
}

/* Run modbust on bytes, giving its status and output. */
static int run_modbust(const u_char *bytes, size_t size, char *output, size_t capacity)
{
	write_bytes("test_modbust.bin", bytes, size);

	return run_command_timed("../os9/os9 modbust test_modbust.bin", 5, output, capacity);
}

/* Modules whose header can't be right are refused, without a crash and
   without a file for them; the modules before them are still busted. */
void test_os9_modbust_bad_modules()
{
	static const u_char good[] = {
		0x87, 0xCD, 0x00, 0x10, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 0x80 | 'G'
	};
	/* M$Size of 2, smaller than the header. */
	static const u_char tiny[] = { 0x87, 0xCD, 0x00, 0x02, 0x41, 0x42, 0x43, 0x44 };
	/* M$Size of 64, but 16 bytes in the file. */
	static const u_char cut[] = {
		0x87, 0xCD, 0x00, 0x40, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 0x80 | 'C'
	};
	/* M$Name past the end of the module. */
	static const u_char far_name[] = {
		0x87, 0xCD, 0x00, 0x10, 0x01, 0x00, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 0x80 | 'F', 'X', 0x80 | 'Y'
	};
	/* M$Name inside the header. */
	static const u_char header_name[] = {
		0x87, 0xCD, 0x00, 0x10, 0x00, 0x02, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 0x80 | 'H'
	};
	/* A name with no last byte before the module ends. */
	static const u_char unended[] = {
		0x87, 0xCD, 0x00, 0x10, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 'U', 0x80 | 'X'
	};
	/* A name that would leave the current directory. */
	static const u_char path_name[] = {
		0x87, 0xCD, 0x00, 0x12, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'.', '.', '/', 'T', 0x80 | 'P'
	};
	static const u_char dot_dot[] = {
		0x87, 0xCD, 0x00, 0x0F, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'.', 0x80 | '.'
	};
	/* An OS-9/68K size near 4 GiB. */
	static const u_char huge_osk[] = {
		0x4A, 0xFC, 0x00, 0x01, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x10, 'T', 'M', 'K', 0x00
	};
	/* An OS-9/68K name with no zero byte to end it. */
	static const u_char unended_osk[] = {
		0x4A, 0xFC, 0x00, 0x01, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x10, 'T', 'M', 'K', 0x80 | 'Z'
	};
	static const struct
	{
		const u_char *bytes;
		size_t size;
		int status;
		const char *message;
	} bad[] = {
		{ tiny, sizeof(tiny), EOS_BMID, "says it is 2 bytes, smaller than its header" },
		{ cut, sizeof(cut), EOS_EOF, "is cut short: it says it is 64 bytes, but only 16 are left" },
		{ cut, 3, EOS_EOF, "is cut short" },
		{ far_name, sizeof(far_name), EOS_BMID, "has no name inside it" },
		{ header_name, sizeof(header_name), EOS_BMID, "has no name inside it" },
		{ unended, sizeof(unended) - 1, EOS_BMID, "has no name inside it" },
		{ path_name, sizeof(path_name), EOS_BPNAM, "is named '../TP', which can't be a file name" },
		{ dot_dot, sizeof(dot_dot), EOS_BPNAM, "is named '..', which can't be a file name" },
		{ huge_osk, sizeof(huge_osk), EOS_EOF, "is cut short" },
		{ unended_osk, sizeof(unended_osk), EOS_BMID, "has no name inside it" },
	};
	u_char merged[sizeof(good) + 64];
	char output[4096];
	char expected[128];
	int status;
	int length;
	size_t i;

	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
	{
		/* The good module goes first, so the bad one is at offset 16. */
		remove("TMG");
		memcpy(merged, good, sizeof(good));
		memcpy(merged + sizeof(good), bad[i].bytes, bad[i].size);
		status = run_modbust(merged, sizeof(good) + bad[i].size, output, sizeof(output));
		ASSERT_EQUALS(bad[i].status, status);
		length = snprintf(expected, sizeof(expected), "the module at offset 16 of 'test_modbust.bin' %s",
				  bad[i].message);
		ASSERT_EQUALS(1, length > 0 && (size_t) length < sizeof(expected));
		ASSERT("the reason is given", strstr(output, expected) != NULL);
		check_bytes("TMG", good, sizeof(good));
	}

	/* None of the bad ones made a file. */
	ASSERT_EQUALS(0, image_exists("TMC"));
	ASSERT_EQUALS(0, image_exists("TMH"));
	ASSERT_EQUALS(0, image_exists("TP"));
	ASSERT_EQUALS(0, image_exists("TMK"));

	remove("TMG");
	remove("test_modbust.bin");
}

/* A module that can't be written out is an error, not a success. */
void test_os9_modbust_create_error()
{
	static const u_char module[] = {
		0x87, 0xCD, 0x00, 0x13, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 'B', 'D', 'I', 0x80 | 'R'
	};
	char output[4096];
	int status;

	rmdir("TMBDIR");
	status = mkdir("TMBDIR", 0755);
	ASSERT_EQUALS(0, status);
	status = run_modbust(module, sizeof(module), output, sizeof(output));
	ASSERT("refused", status != 0 && status != COMMAND_CRASHED && status != COMMAND_TIMED_OUT);
	ASSERT("the module is named", strstr(output, "creating 'TMBDIR'") != NULL);

	rmdir("TMBDIR");
	remove("test_modbust.bin");
}

/* Modules can be busted from a file in an OS-9 image, and a byte left over
   after the last module is ignored. */
void test_os9_modbust_from_image()
{
	static const u_char module[] = {
		0x87, 0xCD, 0x00, 0x10, 0x00, 0x0D, 0x11, 0x81, 0x00, 0x00, 0x0D, 0x00, 0x00,
		'T', 'M', 0x80 | 'I', 0x55
	};
	char output[4096];
	int status;

	remove("test_modbust.dsk");
	remove("TMI");
	status = run_command_timed("../os9/os9 format -q test_modbust.dsk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	write_bytes("test_modbust.bin", module, sizeof(module));
	status = run_command_timed("../os9/os9 copy test_modbust.bin test_modbust.dsk,MERGED", 5, NULL, 0);
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../os9/os9 modbust test_modbust.dsk,MERGED", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("it is named", strstr(output, "Busting module TMI...") != NULL);
	check_bytes("TMI", module, sizeof(module) - 1);

	remove("TMI");
	remove("test_modbust.bin");
	remove("test_modbust.dsk");
}

/* id reports a name too long to open, and an image that is not a disk,
   without showing anything. */
void test_os9_id_bad_images()
{
	static char command[512];
	char output[4096];
	int status;

	strcpy(command, "../os9/os9 id ");
	memset(command + strlen(command), 'x', 300);
	command[14 + 300] = '\0';
	status = run_command_timed(command, 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_BPNAM, status);
	ASSERT("the reason is given", strstr(output, "is too long") != NULL);

	/* The error is given once, by id, and once by os9 with its text. */
	write_filled("test_id_short.dsk", 0, 100);
	status = run_command_timed("../os9/os9 id test_id_short.dsk", 5, output, sizeof(output));
	ASSERT("refused", status != 0 && status != COMMAND_CRASHED && status != COMMAND_TIMED_OUT);
	ASSERT_EQUALS(1, count_text(output, "id: error"));
	ASSERT("nothing is shown", strstr(output, "LSN0 Information:") == NULL);

	remove("test_id_short.dsk");
}

/* A disk name that fills its 32 bytes, with no last byte marked, is shown
   whole and no further. */
void test_os9_id_full_name()
{
	u_char lsn0[256];
	char output[4096];
	char expected[64];
	FILE *fp;
	int status;
	long got;

	remove("test_id_name.dsk");
	status = run_command_timed("../os9/os9 format -q test_id_name.dsk", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	got = read_file("test_id_name.dsk", lsn0, sizeof(lsn0));
	ASSERT_EQUALS(256, got);
	memset(lsn0 + 0x1F, 'N', 32);	/* DD.NAM */
	lsn0[0x3F] = 'Q';	/* the byte after it, in DD.OPT */
	fp = fopen("test_id_name.dsk", "r+b");
	ASSERT("open the image", fp != NULL);
	fwrite(lsn0, 1, sizeof(lsn0), fp);
	fclose(fp);

	status = run_command_timed("../os9/os9 id test_id_name.dsk", 5, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	strcpy(expected, "  Disk name       :   ");
	memset(expected + strlen(expected), 'N', 32);
	strcpy(expected + 22 + 32, "\n");
	ASSERT("the whole name and no more", strstr(output, expected) != NULL);

	remove("test_id_name.dsk");
}

/* Give an OS-9/6809 module of size bytes its ID, size, header parity and
   CRC; the rest of it is the caller's. */
static void seal_os9_module(u_char *module, u_int size)
{
	u_char crc[3] = { 0xFF, 0xFF, 0xFF };
	u_char parity = 0;
	int i;

	module[0] = 0x87;
	module[1] = 0xCD;
	module[2] = (u_char) (size >> 8);
	module[3] = (u_char) size;
	for (i = 0; i < 8; i++)
		parity ^= module[i];
	module[8] = (u_char) ~parity;
	_os9_crc_compute(module, size - 3, crc);
	module[size - 3] = (u_char) ~crc[0];
	module[size - 2] = (u_char) ~crc[1];
	module[size - 1] = (u_char) ~crc[2];
}

/* The same for an OS-9/68K module, whose header is 48 bytes. */
static void seal_osk_module(u_char *module, u_int size)
{
	u_char crc[3] = { 0xFF, 0xFF, 0xFF };
	unsigned int parity = 0;
	int i;

	module[0] = 0x4A;
	module[1] = 0xFC;
	module[4] = (u_char) (size >> 24);
	module[5] = (u_char) (size >> 16);
	module[6] = (u_char) (size >> 8);
	module[7] = (u_char) size;
	for (i = 0; i < 46; i += 2)
		parity ^= (module[i] << 8) | module[i + 1];
	parity = ~parity & 0xFFFF;
	module[46] = (u_char) (parity >> 8);
	module[47] = (u_char) parity;
	_os9_crc_compute(module, size - 3, crc);
	module[size - 3] = (u_char) ~crc[0];
	module[size - 2] = (u_char) ~crc[1];
	module[size - 1] = (u_char) ~crc[2];
}

/* A 6809 program module named TPROG, edition 7, of 21 bytes. */
static u_int make_os9_program(u_char *module)
{
	static const u_char body[] = {
		0, 0, 0, 0, 0x00, 0x0D, 0x11, 0x81, 0,
		0x00, 0x12, 0x01, 0x00,			/* exec, mem */
		'T', 'P', 'R', 'O', 0x80 | 'G', 7,	/* name, edition */
		0, 0, 0					/* CRC */
	};

	memcpy(module, body, sizeof(body));
	seal_os9_module(module, sizeof(body));

	return sizeof(body);
}

/* A 6809 device descriptor named TDESC, for RBF and TDRV. */
static u_int make_os9_descriptor(u_char *module)
{
	static const u_char body[] = {
		0, 0, 0, 0, 0x00, 0x13, 0xF1, 0x81, 0,
		0x00, 0x19, 0x00, 0x1C,			/* fmgr, driver */
		0xFF, 0xFF, 0xC0, 0x00, 0x01, 0x01,	/* mode, port, opt, dtype */
		'T', 'D', 'E', 'S', 0x80 | 'C', 3,	/* name, edition */
		'R', 'B', 0x80 | 'F',			/* file manager */
		'T', 'D', 'R', 0x80 | 'V',		/* driver */
		0, 0, 0
	};

	memcpy(module, body, sizeof(body));
	seal_os9_module(module, sizeof(body));

	return sizeof(body);
}

/* An OS-9/68K program module named TOSK, of size bytes (at least 80). */
static u_int make_osk_program(u_char *module, u_int size)
{
	memset(module, 0, size);
	module[3] = 0x01;			/* M$SysRev */
	module[9] = 0x02;			/* M$Owner 0.2 */
	module[11] = 0x05;
	module[15] = 0x48;			/* M$Name */
	module[16] = 0x05;			/* M$Accs: owner and group read/execute */
	module[17] = 0x55;
	module[18] = Prgrm;			/* M$Type */
	module[19] = Objct;			/* M$Lang */
	module[20] = 0x80;			/* M$Attr: sharable */
	module[21] = 0x01;
	module[23] = 0x0C;			/* M$Edit 12 */
	module[0x33] = 0x50;			/* M$Exec */
	module[0x3B] = 0x40;			/* M$Mem */
	module[0x3F] = 0x80;			/* M$Stack */
	memcpy(module + 0x48, "TOSK", 5);
	seal_osk_module(module, size);

	return size;
}

/* Run ident with options on bytes, giving its status and output. */
static int run_ident(const char *options, const u_char *bytes, size_t size, char *output, size_t capacity)
{
	char command[128];
	int length;

	write_bytes("test_ident.bin", bytes, size);
	length = snprintf(command, sizeof(command), "../os9/os9 ident %s test_ident.bin", options);
	if (length < 0 || (size_t) length >= sizeof(command))
		return -100;

	return run_command_timed(command, 5, output, capacity);
}

/* ident shows each 6809 module of a merged file, fully or with -s. */
void test_os9_ident_6809_modules()
{
	static u_char merged[256];
	static char output[8192];
	u_int size;
	int status;

	size = make_os9_program(merged);
	size += make_os9_descriptor(merged + size);

	status = run_ident("", merged, size, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the program", strstr(output, "Header for : TPROG\n") != NULL);
	ASSERT("its size", strstr(output, "Module size: $16  #22\n") != NULL);
	ASSERT("its exec", strstr(output, "Exec. off  : $0012  #18\n") != NULL);
	ASSERT("its data", strstr(output, "Data size  : $0100  #256\n") != NULL);
	ASSERT("its edition", strstr(output, "Edition    : $07  #7\n") != NULL);
	ASSERT("its kind", strstr(output, "Prog mod, 6809 Obj, re-ent, R/O\n") != NULL);
	ASSERT("the descriptor", strstr(output, "Header for : TDESC\n") != NULL);
	ASSERT("its file manager", strstr(output, "File Mgr   : RBF\n") != NULL);
	ASSERT("its driver", strstr(output, "Driver     : TDRV\n") != NULL);
	ASSERT("its edition", strstr(output, "Edition    : $03  #3\n") != NULL);
	ASSERT("its kind", strstr(output, "Device Descriptor mod, 6809 Obj, re-ent, R/O\n") != NULL);
	ASSERT_EQUALS(2, count_text(output, "(Good)"));

	status = run_ident("-s", merged, size, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("short program", strstr(output, "    7 $11 $") != NULL && strstr(output, " . TPROG\n") != NULL);
	ASSERT("short descriptor", strstr(output, "    3 $F1 $") != NULL && strstr(output, " . TDESC\n") != NULL);

	/* A wrong CRC is shown, with the one it should be. */
	merged[20] ^= 0x01;
	status = run_ident("", merged, size, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the mismatch", strstr(output, "(Mismatch calculated: $") != NULL);
	status = run_ident("-s", merged, size, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("marked", strstr(output, " ? TPROG\n") != NULL);

	remove("test_ident.bin");
}

/* ident shows an OS-9/68K module, fully or with -s, and one bigger than
   64K, which once ran past ident's buffer. */
void test_os9_ident_68k_modules()
{
	static u_char module[70000];
	static char output[8192];
	int status;

	make_osk_program(module, 96);
	status = run_ident("", module, 96, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the name", strstr(output, "Header for :      TOSK\n") != NULL);
	ASSERT("the size", strstr(output, "Module size:      $60           #96\n") != NULL);
	ASSERT("the owner", strstr(output, "Owner:            2.5\n") != NULL);
	ASSERT("the CRC", strstr(output, "Good CRC\n") != NULL);
	ASSERT("the edition", strstr(output, "Edition:          $C            #12\n") != NULL);
	ASSERT("the permissions", strstr(output, "Permission:       $555          -----e-r-e-r-e-r\n") != NULL);
	ASSERT("the exec", strstr(output, "Exec. off:        $50           #80\n") != NULL);
	ASSERT("the stack", strstr(output, "Stack size:       $80           #128\n") != NULL);
	ASSERT("its kind", strstr(output, "Prog Mod, 68000 obj, Sharable\n") != NULL);

	status = run_ident("-s", module, 96, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("short", strncmp(output, "   12 $0101 $", 13) == 0 && strstr(output, " . TOSK\n") != NULL);
	ASSERT_EQUALS(1, count_lines(output));

	/* Types and languages past the tables are shown as such. */
	module[18] = 0x20;
	module[19] = 0x30;
	seal_osk_module(module, 96);
	status = run_ident("", module, 96, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("unknown kind", strstr(output, "\n???, ???, Sharable\n") != NULL);

	make_osk_program(module, sizeof(module));
	status = run_ident("", module, sizeof(module), output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the big one", strstr(output, "Module size:      $11170        #70000\n") != NULL);
	ASSERT("its CRC", strstr(output, "Good CRC\n") != NULL);

	remove("test_ident.bin");
}

/* Damaged modules stop ident with an error, after the good ones before
   them, and never take it past the file. */
void test_os9_ident_bad_modules()
{
	static u_char merged[512];
	static char output[8192];
	u_int good, size;
	int status;

	good = make_os9_program(merged);

	/* A broken header parity. */
	size = good + make_os9_program(merged + good);
	merged[good + 8] ^= 0x01;
	status = run_ident("", merged, size, output, sizeof(output));
	ASSERT_EQUALS(EOS_BMID, status);
	ASSERT_EQUALS(1, count_text(output, "Header for : TPROG"));
	ASSERT("the parity", strstr(output, "Bad header parity.  Expected 0xFF, got 0x") != NULL);

	/* A size smaller than the header, with good parity. */
	make_os9_program(merged + good);
	merged[good + 2] = 0;
	merged[good + 3] = 4;
	merged[good + 8] = 0;
	merged[good + 8] = (u_char) ~(merged[good] ^ merged[good + 1] ^ merged[good + 2] ^ merged[good + 3] ^
			   merged[good + 4] ^ merged[good + 5] ^ merged[good + 6] ^ merged[good + 7]);
	status = run_ident("", merged, size, output, sizeof(output));
	ASSERT_EQUALS(EOS_BMID, status);
	ASSERT("too small", strstr(output, "the module at offset 22 of test_ident.bin says it is 4 bytes") != NULL);

	/* A module the file cuts short, in its body and in its header. */
	make_os9_program(merged + good);
	status = run_ident("", merged, size - 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_EOF, status);
	ASSERT("short", strstr(output, "Module short.  Expected 0x0016, got 0x0011") != NULL);
	status = run_ident("", merged, good + 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_EOF, status);
	ASSERT("short header", strstr(output, "is cut short in its header") != NULL);

	/* A 68K module with a broken parity, and one the file cuts short. */
	make_osk_program(merged + good, 96);
	merged[good + 47] ^= 0x01;
	status = run_ident("", merged, good + 96, output, sizeof(output));
	ASSERT_EQUALS(EOS_BMID, status);
	ASSERT("the 68K parity", strstr(output, "Bad header parity.  Expected 0xFFFF, got 0x") != NULL);
	make_osk_program(merged + good, 96);
	status = run_ident("", merged, good + 60, output, sizeof(output));
	ASSERT_EQUALS(EOS_EOF, status);
	ASSERT("short 68K", strstr(output, "Module short.  Expected 0x0060, got 0x003C") != NULL);

	/* A name offset past the module is shown as "?", not read. */
	merged[good + 4] = 0x7F;
	merged[good + 5] = 0xF0;
	merged[good + 8] = 0;
	seal_os9_module(merged + good, 22);
	merged[good + 4] = 0x7F;
	merged[good + 5] = 0xF0;
	merged[good + 8] = (u_char) ~(merged[good] ^ merged[good + 1] ^ merged[good + 2] ^ merged[good + 3] ^
			   merged[good + 4] ^ merged[good + 5] ^ merged[good + 6] ^ merged[good + 7]);
	status = run_ident("", merged, good + 22, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("no name", strstr(output, "Header for : ?\n") != NULL);

	/* What isn't a module ends the list without an error. */
	memset(merged + good, 0, 8);
	status = run_ident("", merged, good + 8, output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("the module first", strstr(output, "Header for : TPROG") != NULL);
	ASSERT("then the rest", strstr(output, "Not OS9 module, skipping.") != NULL);

	/* A file that isn't there is reported once. */
	remove("test_ident_missing.bin");
	status = run_command_timed("../os9/os9 ident test_ident_missing.bin", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT_EQUALS(1, count_text(output, "ident: error 216 opening file test_ident_missing.bin"));

	remove("test_ident.bin");
}

#define DCHECK_IMAGE	"test_dcheck.dsk"

/* Write bytes into the dcheck image at offset. */
static void dcheck_poke(long offset, const void *bytes, size_t size)
{
	FILE *fp = fopen(DCHECK_IMAGE, "r+b");

	ASSERT("the image exists", fp != NULL);
	fseek(fp, offset, SEEK_SET);
	fwrite(bytes, 1, size, fp);
	fclose(fp);
}

/* A full sized image, with format's options, holding A and B of 300 bytes
   each and an empty directory D. */
static void dcheck_image(const char *options)
{
	u_char data[300];
	char command[128];
	int status, length;

	memset(data, 'x', sizeof(data));
	write_bytes("test_dcheck.bin", data, sizeof(data));
	remove(DCHECK_IMAGE);
	length = snprintf(command, sizeof(command), "../os9/os9 format -q -e %s " DCHECK_IMAGE, options);
	ASSERT_EQUALS(1, length > 0 && (size_t) length < sizeof(command));
	status = run_command_timed(command, 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 copy test_dcheck.bin " DCHECK_IMAGE ",A", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 copy test_dcheck.bin " DCHECK_IMAGE ",B", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 makdir " DCHECK_IMAGE ",D", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	remove("test_dcheck.bin");
}

/* A file's descriptor LSN and its first segment. */
static void dcheck_file(const char *name, u_int *fd_lsn, fd_stats *fd)
{
	char pathlist[64];
	int length;
	os9_path_id p;

	length = snprintf(pathlist, sizeof(pathlist), DCHECK_IMAGE ",%s", name);
	ASSERT("it fits", length > 0 && (size_t) length < sizeof(pathlist));
	ASSERT_EC(0, _os9_open(&p, pathlist, strcmp(name, "D") == 0 ? FAM_DIR | FAM_READ : FAM_READ));
	*fd_lsn = p->pl_fd_lsn;
	ASSERT_EC(0, _os9_gs_fd(p, sizeof(*fd), fd));
	ASSERT_EC(0, _os9_close(p));
}

/* Write a file descriptor back. */
static void dcheck_put_fd(u_int fd_lsn, const fd_stats *fd)
{
	dcheck_poke((long) fd_lsn * 256, fd, sizeof(*fd));
}

/* Run dcheck with options on the image. */
static int dcheck_run(const char *options, char *output, size_t capacity)
{
	char command[128];
	int length = snprintf(command, sizeof(command), "../os9/os9 dcheck %s " DCHECK_IMAGE, options);

	if (length < 0 || (size_t) length >= sizeof(command))
		return -100;

	return run_command_timed(command, 10, output, capacity);
}

/* Two files sharing sectors, on a disk of 2 sector clusters: -p names both
   files for each shared sector, -b hides the lines for sectors that are
   allocated but unused, and -s shows only the counts. */
void test_os9_dcheck_shared_sectors()
{
	static char output[65536];
	char expected[128];
	int length;
	fd_stats a, b;
	u_int a_lsn, b_lsn, shared;
	int status;

	dcheck_image("-c2");
	dcheck_file("A", &a_lsn, &a);
	dcheck_file("B", &b_lsn, &b);
	shared = int3(a.fd_seg[0].lsn);
	memcpy(b.fd_seg[0].lsn, a.fd_seg[0].lsn, 3);
	dcheck_put_fd(b_lsn, &b);

	status = dcheck_run("-p", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("2 sector clusters", strstr(output, "2 sectors per cluster\n") != NULL);
	length = snprintf(expected, sizeof(expected), "Sector $%6.6X was previously allocated\n", shared);
	ASSERT("it fits", length > 0 && (size_t) length < sizeof(expected));
	ASSERT("the shared sector", strstr(output, expected) != NULL);
	ASSERT("each of its sectors", strstr(output, "3 previously allocated cluster found\n") != NULL);
	ASSERT("the pathlists", strstr(output, "\nPathlists for questionable clusters\n") != NULL);
	length = snprintf(expected, sizeof(expected), "Sector $%6.6X in path: " DCHECK_IMAGE ",./A\n", shared);
	ASSERT("it fits", length > 0 && (size_t) length < sizeof(expected));
	ASSERT("A is named", strstr(output, expected) != NULL);
	length = snprintf(expected, sizeof(expected), "Sector $%6.6X in path: " DCHECK_IMAGE ",./B\n", shared);
	ASSERT("it fits", length > 0 && (size_t) length < sizeof(expected));
	ASSERT("B is named", strstr(output, expected) != NULL);
	ASSERT("each once", count_text(output, expected) == 1);
	ASSERT("B's own sectors are unused", strstr(output, ") in allocation map but not in file structure\n") != NULL);
	ASSERT("damaged", strstr(output, "file structure is NOT intact\n") != NULL);
	ASSERT("the directories", strstr(output, "2 directories\n") != NULL);
	ASSERT("the files", strstr(output, "2 files\n") != NULL);

	status = dcheck_run("-b", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("no unused lines", strstr(output, ") in allocation map but not in file structure\n") == NULL);
	ASSERT("still counted", strstr(output, "\n3 clusters in allocation map but not in file structure\n") != NULL);
	ASSERT("no pathlists without -p", strstr(output, "Pathlists") == NULL);

	status = dcheck_run("-s", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("no summary", strstr(output, "previously allocated cluster found") == NULL);
	ASSERT("the counts", strstr(output, "2 directories\n2 files\n") != NULL);

	remove(DCHECK_IMAGE);
}

/* Sectors in the file structure but not the allocation map are named by -p
   with their sector numbers, not their cluster numbers, file descriptors
   included. */
void test_os9_dcheck_unallocated_paths()
{
	static char output[65536];
	char expected[128];
	int length;
	os9_path_id p;
	fd_stats a;
	u_int a_lsn, data;
	int status;

	dcheck_image("-c2");
	dcheck_file("A", &a_lsn, &a);
	data = int3(a.fd_seg[0].lsn);
	ASSERT_EC(0, _os9_open(&p, DCHECK_IMAGE ",@", FAM_READ | FAM_WRITE));
	_os9_delbit(p->bitmap, data / 2, 1);
	_os9_delbit(p->bitmap, a_lsn / 2, 1);
	ASSERT_EC(0, _os9_close(p));

	status = dcheck_run("-p", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	length = snprintf(expected, sizeof(expected), "Sector $%6.6X in path: " DCHECK_IMAGE ",./A\n", data);
	ASSERT("it fits", length > 0 && (size_t) length < sizeof(expected));
	ASSERT("the data sector", strstr(output, expected) != NULL);
	length = snprintf(expected, sizeof(expected), "Sector $%6.6X in path: " DCHECK_IMAGE ",./A\n", a_lsn);
	ASSERT("it fits", length > 0 && (size_t) length < sizeof(expected));
	ASSERT("the file descriptor", strstr(output, expected) != NULL);
	ASSERT("damaged", strstr(output, "file structure is NOT intact\n") != NULL);

	remove(DCHECK_IMAGE);
}

/* A sector number at or past the end of the disk is reported, and dcheck
   neither reads nor marks past it. */
void test_os9_dcheck_past_the_end()
{
	static char output[65536];
	const u_char end[3] = { 0x00, 0x02, 0x76 };	/* 630, the first past the end */
	fd_stats b, d;
	u_int b_lsn, d_lsn;
	long offset;
	int status;

	dcheck_image("");
	offset = os9_entry_offset(DCHECK_IMAGE ",.", "A");
	ASSERT("A's entry", offset >= 0);
	dcheck_poke(offset + D_NAMELEN, end, sizeof(end));

	dcheck_file("B", &b_lsn, &b);
	_int3(629, b.fd_seg[0].lsn);
	_int2(2, b.fd_seg[0].num);
	dcheck_put_fd(b_lsn, &b);

	dcheck_file("D", &d_lsn, &d);
	_int3(630, d.fd_seg[0].lsn);
	dcheck_put_fd(d_lsn, &d);

	status = dcheck_run("", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("A's entry", strstr(output, "File: " DCHECK_IMAGE ",./A, contains bad LSN\n") != NULL);
	ASSERT("B's segment", strstr(output, "*** Bad FD segment ($000275-$000277) for file: " DCHECK_IMAGE ",./B") != NULL);
	ASSERT("D's segment", strstr(output, "File descriptor for directory " DCHECK_IMAGE ",./D is bad") != NULL);
	ASSERT("three bad", strstr(output, "3 bad file descriptor sector\n") != NULL);
	ASSERT("damaged", strstr(output, "file structure is NOT intact\n") != NULL);
	ASSERT("to the end", strstr(output, "2 directories\n1 files\n") != NULL);

	remove(DCHECK_IMAGE);
}

/* On an image shorter than its disk, a file descriptor past the image's end
   is reported as unreadable rather than ending dcheck. */
void test_os9_dcheck_short_image()
{
	static char output[65536];
	const u_char lsn[3] = { 0x00, 0x02, 0x58 };	/* 600 */
	long offset;
	int status;

	remove(DCHECK_IMAGE);
	write_bytes("test_dcheck.bin", (const u_char *) "hello", 5);
	status = run_command_timed("../os9/os9 format -q " DCHECK_IMAGE, 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 copy test_dcheck.bin " DCHECK_IMAGE ",H", 5, NULL, 0);
	ASSERT_EQUALS(0, status);
	offset = os9_entry_offset(DCHECK_IMAGE ",.", "H");
	ASSERT("H's entry", offset >= 0);
	dcheck_poke(offset + D_NAMELEN, lsn, sizeof(lsn));

	status = dcheck_run("", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("reported", strstr(output, "File: " DCHECK_IMAGE ",./H, its file descriptor at $000258 can't be read\n") != NULL);
	ASSERT("to the end", strstr(output, "1 bad file descriptor sector\n") != NULL && strstr(output, "1 directory\n") != NULL);

	remove(DCHECK_IMAGE);
	remove("test_dcheck.bin");
}

/* A volume name or a directory entry's name that fills its field without a
   last byte marked is read to the end of the field and no further. */
void test_os9_dcheck_unended_names()
{
	static char output[65536];
	u_char name[D_NAMELEN];
	u_char volume[32];
	char expected[128];
	long offset;
	int status;

	dcheck_image("");
	memset(volume, 'V', sizeof(volume));
	dcheck_poke(0x1F, volume, sizeof(volume));
	offset = os9_entry_offset(DCHECK_IMAGE ",.", "A");
	ASSERT("A's entry", offset >= 0);
	memset(name, 'N', sizeof(name));
	dcheck_poke(offset, name, sizeof(name));

	status = dcheck_run("", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	strcpy(expected, "Volume - '");
	memset(expected + 10, 'V', 32);
	strcpy(expected + 42, "' in file: " DCHECK_IMAGE "\n");
	ASSERT("the volume", strstr(output, expected) != NULL);
	ASSERT("intact", strstr(output, "file structure is intact\n") != NULL);
	ASSERT("both files", strstr(output, "2 files\n") != NULL);

	remove(DCHECK_IMAGE);
}

/* A file rather than a disk, a name too long, an image that isn't there and
   a cluster size of 0 are errors, each reported once. */
void test_os9_dcheck_errors()
{
	static char output[65536];
	static char command[512];
	const u_char zero[2] = { 0, 0 };
	int status;

	dcheck_image("");
	status = dcheck_run("", output, sizeof(output));
	ASSERT_EQUALS(0, status);
	ASSERT("intact", strstr(output, "file structure is intact\n") != NULL);

	status = run_command_timed("../os9/os9 dcheck " DCHECK_IMAGE ",A", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_BPNAM, status);
	ASSERT_EQUALS(1, count_text(output, "only OS-9 disks"));

	strcpy(command, "../os9/os9 dcheck ");
	memset(command + 18, 'x', 300);
	command[18 + 300] = '\0';
	status = run_command_timed(command, 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_BPNAM, status);
	ASSERT("too long", strstr(output, "is too long") != NULL);

	remove("test_dcheck_missing.dsk");
	status = run_command_timed("../os9/os9 dcheck test_dcheck_missing.dsk", 5, output, sizeof(output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT_EQUALS(1, count_text(output, "dcheck: error 216"));

	dcheck_poke(6, zero, sizeof(zero));	/* DD.BIT */
	status = dcheck_run("", output, sizeof(output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("the reason", strstr(output, "Sectors per cluster cannot be zero.\n") != NULL);

	remove(DCHECK_IMAGE);
}

#define OS9_RENAME_IMAGE "test_os9_rename.dsk"

/* Write a small file onto an OS-9 image. */
static void os9_small_file(const char *pathlist)
{
	os9_path_id path;
	u_int size = 6;

	ASSERT_EC(0, _os9_create(&path, (char *) pathlist, FAM_WRITE, FAP_READ | FAP_WRITE));
	ASSERT_EC(0, _os9_write(path, "hello\r", &size));
	ASSERT_EC(0, _os9_close(path));
}

/* rename gives a file or directory a new name, refuses a name already used
   in any case, and leaves the file as it was when it refuses. */
void test_os9_rename_command()
{
	int status;
	FILE *fp;

	remove(OS9_RENAME_IMAGE);
	ASSERT_EC(0, system("../os9/os9 format -q " OS9_RENAME_IMAGE " > /dev/null 2>&1"));
	os9_small_file(OS9_RENAME_IMAGE ",FIRST");
	os9_small_file(OS9_RENAME_IMAGE ",SECOND");
	ASSERT_EC(0, _os9_makdir(OS9_RENAME_IMAGE ",SUBDIR"));
	os9_small_file(OS9_RENAME_IMAGE ",SUBDIR/INSIDE");

	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",FIRST SECOND", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_FAE, status);
	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",FIRST second", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_FAE, status);
	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",FIRST SUBDIR", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_FAE, status);
	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",MISSING THIRD", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);
	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",FIRST bad/name", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);
	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",FIRST ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEF", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);
	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",FIRST .", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	status = run_command_timed("../os9/os9 rename -x " OS9_RENAME_IMAGE ",FIRST THIRD", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(EOS_IA, status);

	status = run_command_timed("../os9/os9 dir " OS9_RENAME_IMAGE, 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("refusals left FIRST", strstr(os9_dir_output, "FIRST") != NULL);
	ASSERT("refusals made no THIRD", strstr(os9_dir_output, "THIRD") == NULL);

	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",FIRST third", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 rename " OS9_RENAME_IMAGE ",SUBDIR NEWDIR", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../os9/os9 dir " OS9_RENAME_IMAGE, 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the file has its new name", strstr(os9_dir_output, "third") != NULL);
	ASSERT("and not its old one", strstr(os9_dir_output, "FIRST") == NULL);
	ASSERT("the directory has its new name", strstr(os9_dir_output, "NEWDIR") != NULL);
	ASSERT("and not its old one", strstr(os9_dir_output, "SUBDIR") == NULL);
	status = run_command_timed("../os9/os9 list " OS9_RENAME_IMAGE ",third " OS9_RENAME_IMAGE ",NEWDIR/INSIDE", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(0, strcmp("hello\nhello\n", os9_dir_output));

	/* A path with no image renames a host file. */
	remove("test_os9_rename_native.txt");
	remove("test_os9_rename_moved.txt");
	fp = fopen("test_os9_rename_native.txt", "wb");
	ASSERT("create a host file", fp != NULL);
	fclose(fp);
	status = run_command_timed("../os9/os9 rename test_os9_rename_native.txt test_os9_rename_moved.txt", 10, os9_dir_output, sizeof(os9_dir_output));
	ASSERT_EQUALS(0, status);
	fp = fopen("test_os9_rename_moved.txt", "rb");
	ASSERT("the host file has its new name", fp != NULL);
	if (fp != NULL)
	{
		fclose(fp);
	}
	remove("test_os9_rename_moved.txt");
	remove(OS9_RENAME_IMAGE);
}

#define OS9_DELDIR_IMAGE "test_os9_deldir.dsk"

/* Run deldir with options, answering its question with answers, and set
   kept to whether DOOMED is still on the image afterwards. */
static void run_deldir(const char *answers, const char *options, int *status, int *kept)
{
	char command[512];
	int written;
	long got;

	*status = -1;
	*kept = -1;
	remove(OS9_DELDIR_IMAGE);
	ASSERT_EC(0, system("../os9/os9 format -q " OS9_DELDIR_IMAGE " > /dev/null 2>&1"));
	ASSERT_EC(0, _os9_makdir(OS9_DELDIR_IMAGE ",DOOMED"));
	os9_small_file(OS9_DELDIR_IMAGE ",DOOMED/CONTENTS");

	written = snprintf(command, sizeof(command), "printf '%s' | ../os9/os9 deldir %s " OS9_DELDIR_IMAGE ",DOOMED", answers, options);
	ASSERT("the command fits", written > 0 && (size_t) written < sizeof(command));
	*status = run_command_timed(command, 10, os9_dir_output, sizeof(os9_dir_output));

	ASSERT_EC(0, system("../os9/os9 dir " OS9_DELDIR_IMAGE " > test_os9_deldir.txt 2>&1"));
	got = read_file("test_os9_deldir.txt", (u_char *) command, sizeof(command) - 1);
	ASSERT("read the listing", got >= 0);
	command[got < 0 ? 0 : got] = '\0';
	remove("test_os9_deldir.txt");

	*kept = strstr(command, "DOOMED") != NULL;
}

/* deldir asks before it deletes, and deletes only when told to. With no
   answer left to read it quits: it used to delete the directory, or after a
   listing ask again forever, and a long answer overflowed its buffer. */
void test_os9_deldir_asks()
{
	int status, kept;
	char long_answer[300];
	char input[400];
	int written;

	run_deldir("", "", &status, &kept);
	ASSERT("no answer keeps the directory", kept == 1 && status == 0);
	run_deldir("q\\n", "", &status, &kept);
	ASSERT("quit keeps the directory", kept == 1 && status == 0);
	run_deldir("l\\n", "", &status, &kept);
	ASSERT("list then no answer keeps the directory", kept == 1 && status == 0);
	ASSERT("it was listed", strstr(os9_dir_output, "CONTENTS") != NULL);
	run_deldir("x\\nq\\n", "", &status, &kept);
	ASSERT("an unknown answer asks again", kept == 1 && status == 0);

	memset(long_answer, 'x', sizeof(long_answer) - 1);
	long_answer[sizeof(long_answer) - 1] = '\0';
	written = snprintf(input, sizeof(input), "%s\\nq\\n", long_answer);
	ASSERT("the input fits", written > 0 && (size_t) written < sizeof(input));
	run_deldir(input, "", &status, &kept);
	ASSERT("a long answer keeps the directory", kept == 1 && status == 0);

	run_deldir("d\\n", "", &status, &kept);
	ASSERT("delete deletes it", kept == 0 && status == 0);
	run_deldir("", "-q", &status, &kept);
	ASSERT("so does -q, without asking", kept == 0 && status == 0);

	remove(OS9_DELDIR_IMAGE);
}

#define BOOT_IMAGE	"test_dcheck_boot.dsk"
#define BOOT_TRACK	"test_dcheck_boot_track.bin"
#define BOOT_OUTPUT_MAX	8192

/* Write a boot track of size bytes, starting with signature. */
static void write_boot_track(const char *signature, size_t size)
{
	FILE *fp = fopen(BOOT_TRACK, "wb");
	size_t i;

	ASSERT("make the boot track", fp != NULL);
	fputs(signature, fp);
	for (i = strlen(signature); i < size; i++)
	{
		fputc((int) (i & 0xFF), fp);
	}
	fclose(fp);
}

/* Format with arguments, write the boot track with gen_arguments (none if
   NULL), and run dcheck into output. */
static void dcheck_boot(const char *arguments, const char *gen_arguments, char *output, int *status)
{
	char command[256];
	int written;

	*status = -1;
	output[0] = '\0';
	remove(BOOT_IMAGE);
	written = snprintf(command, sizeof(command), "../os9/os9 format -q -e %s " BOOT_IMAGE " > /dev/null 2>&1", arguments);
	ASSERT("the format command fits", written > 0 && (size_t) written < sizeof(command));
	ASSERT_EC(0, system(command));
	if (gen_arguments != NULL)
	{
		written = snprintf(command, sizeof(command), "../os9/os9 gen %s -t=" BOOT_TRACK " " BOOT_IMAGE " > /dev/null 2>&1", gen_arguments);
		ASSERT("the gen command fits", written > 0 && (size_t) written < sizeof(command));
		ASSERT_EC(0, system(command));
	}
	*status = run_command_timed("../os9/os9 dcheck " BOOT_IMAGE, 20, output, BOOT_OUTPUT_MAX);
}

/* A boot track os9 gen writes is allocated, but no file holds it. dcheck
   says where it is rather than listing its sectors as allocated but not in
   the file structure (SourceForge bug 48). One without the "OS" that the DOS
   and BOOT commands look for is still listed, so lost clusters there are not
   hidden. */
void test_os9_dcheck_boot_tracks()
{
	static char output[BOOT_OUTPUT_MAX];
	int status;

	/* Track 34 of a single sided disk; 4002 bytes is 16 sectors. */
	write_boot_track("OS", 4002);
	dcheck_boot("", "", output, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("the track is named", strstr(output, "Sectors 612 ($000264) to 627 ($000273) hold a Disk BASIC boot track\n") != NULL);
	ASSERT("its sectors aren't listed", strstr(output, "Logical sector") == NULL);
	ASSERT("none are counted", strstr(output, "\n0 clusters in allocation map but not in file structure\n") != NULL);

	/* Double sided, where track 34 starts at LSN 1224, and two sector
	   clusters. */
	dcheck_boot("-t40 -ds -c2", "", output, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("on both sides", strstr(output, "Sectors 1224 ($0004C8) to 1239 ($0004D7) hold a Disk BASIC boot track\n") != NULL);
	ASSERT("none are counted", strstr(output, "\n0 clusters in allocation map but not in file structure\n") != NULL);

	/* With eight sector clusters, LSN 612 is in the middle of cluster 76,
	   whose first sectors, 608-611, went with the track too. */
	dcheck_boot("-l2048 -c8", "", output, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("from the start of its cluster", strstr(output, "Sectors 608 ($000260) to 631 ($000277) hold a Disk BASIC boot track\n") != NULL);
	ASSERT("its sectors aren't listed", strstr(output, "Logical sector") == NULL);
	ASSERT("none are counted", strstr(output, "\n0 clusters in allocation map but not in file structure\n") != NULL);

	/* Without its signature it is listed as before. */
	write_boot_track("", 18 * 256);
	dcheck_boot("", "", output, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("no track is named", strstr(output, "boot track") == NULL);
	ASSERT("its sectors are listed", strstr(output, "Logical sector 612 ($000264) of cluster 612 ($000264) in allocation map but not in file structure\n") != NULL);
	ASSERT("and counted", strstr(output, "\n18 clusters in allocation map but not in file structure\n") != NULL);

	/* No boot track, nothing to say. */
	dcheck_boot("", NULL, output, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("no track is named", strstr(output, "boot track") == NULL);
	ASSERT("none are counted", strstr(output, "\n0 clusters in allocation map but not in file structure\n") != NULL);

	/* A DragonDOS disk keeps LSN 2-17 for its boot track. */
	dcheck_boot("-t40 -ds -dd -dr", NULL, output, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("the area is named", strstr(output, "Sectors 2 ($000002) to 17 ($000011) are kept for a DragonDOS boot track\n") != NULL);
	ASSERT("none are counted", strstr(output, "\n0 clusters in allocation map but not in file structure\n") != NULL);

	write_boot_track("OS", 16 * 256);
	dcheck_boot("-t40 -ds -dd -dr", "-d", output, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("the track is named", strstr(output, "Sectors 2 ($000002) to 17 ($000011) hold a DragonDOS boot track\n") != NULL);
	ASSERT("none are counted", strstr(output, "\n0 clusters in allocation map but not in file structure\n") != NULL);

	remove(BOOT_IMAGE);
	remove(BOOT_TRACK);
}

#define OS9_SDE_IMAGE "test_os9_sde.dsk"
#define OS9_SDE_NATIVE "test_os9_sde.txt"

/* Copy a host file onto a new image with the environment given, and get the
   year its descriptor says it was last changed, since 1900. */
static void copy_dated(const char *environment, int *year)
{
	char command[256];
	int written;
	os9_path_id path;
	fd_stats stats;
	FILE *fp;

	*year = -1;
	remove(OS9_SDE_IMAGE);
	ASSERT_EC(0, system("../os9/os9 format -q " OS9_SDE_IMAGE " > /dev/null 2>&1"));
	fp = fopen(OS9_SDE_NATIVE, "wb");
	ASSERT("make the host file", fp != NULL);
	fputs("dated\n", fp);
	fclose(fp);
	written = snprintf(command, sizeof(command), "env %s ../os9/os9 copy " OS9_SDE_NATIVE " " OS9_SDE_IMAGE ",DATED > /dev/null 2>&1", environment);
	ASSERT("the command fits", written > 0 && (size_t) written < sizeof(command));
	ASSERT_EC(0, system(command));
	ASSERT_EC(0, _os9_open(&path, OS9_SDE_IMAGE ",DATED", FAM_READ));
	ASSERT_EC(0, _os9_gs_fd(path, sizeof(stats), &stats));
	_os9_close(path);
	*year = stats.fd_dat[0];
	remove(OS9_SDE_IMAGE);
	remove(OS9_SDE_NATIVE);
}

/* SOURCE_DATE_EPOCH set to a time dates copies then. Set but empty, it is
   ignored, as it is when unset; copies used to be dated 1 January 1970. */
void test_os9_copy_source_date_epoch()
{
	int year;

	copy_dated("SOURCE_DATE_EPOCH=1000000000", &year);
	ASSERT_EQUALS(101, year);
	copy_dated("SOURCE_DATE_EPOCH=", &year);
	ASSERT("an empty value isn't 1970", year >= 100);
	copy_dated("SOURCE_DATE_EPOCH=soon", &year);
	ASSERT("nor is one that isn't a time", year >= 100);
	copy_dated("-u SOURCE_DATE_EPOCH", &year);
	ASSERT("unset, it is now", year >= 100);
}

#define ATTR_IMAGE	"test_os9_attr.dsk"

static int attr_of(char *pathlist)
{
	coco_file_stat stat;

	return _coco_gs_fd_pathlist(pathlist, &stat) == 0 ? stat.attributes : -1;
}

/* Permissions taken away can be given back, with attr and with the library,
   but still keep the file from being opened. */
void test_os9_attr_gives_permissions_back()
{
	char *names[] = {ATTR_IMAGE ",FILE", ATTR_IMAGE ",DIR"};
	char command[256];
	os9_path_id os9;
	coco_path_id path;
	u_int size = 5;
	error_code ec;
	int i;

	remove(ATTR_IMAGE);
	ec = system("../os9/os9 format -e " ATTR_IMAGE " > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = _os9_create(&os9, names[0], FAM_READ | FAM_WRITE, FAP_READ | FAP_WRITE);
	ASSERT_EQUALS(0, ec);
	ec = _os9_write(os9, "hello", &size);
	ASSERT_EQUALS(0, ec);
	ec = _os9_close(os9);
	ASSERT_EQUALS(0, ec);
	ec = _os9_makdir(names[1]);
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 2; i++)
	{
		int directory = i == 1 ? FAP_DIR : 0;
		int attributes;

		snprintf(command, sizeof(command), "../os9/os9 attr -q %s -nr -nw", names[i]);
		ec = system(command);
		ASSERT_EQUALS(0, ec);
		attributes = attr_of(names[i]);
		ASSERT_EQUALS(directory, attributes & (FAP_DIR | FAP_READ | FAP_WRITE));
		ec = _coco_open(&path, names[i], FAM_READ | directory);
		ASSERT_EQUALS(EOS_FNA, ec);
		ec = _coco_open(&path, names[i], FAM_WRITE | directory);
		ASSERT_EQUALS(EOS_FNA, ec);

		snprintf(command, sizeof(command), "../os9/os9 attr -q %s -r -w", names[i]);
		ec = system(command);
		ASSERT_EQUALS(0, ec);
		attributes = attr_of(names[i]);
		ASSERT_EQUALS(directory | FAP_READ | FAP_WRITE, attributes & (FAP_DIR | FAP_READ | FAP_WRITE));

		/* The library's permissions leave a directory a directory. */
		ec = _coco_open(&path, names[i], FAM_WRITE | FAM_ATTRIBUTES);
		ASSERT_EQUALS(0, ec);
		ec = _coco_ss_attr(path, 0);
		ASSERT_EQUALS(0, ec);
		_coco_close(path);
		attributes = attr_of(names[i]);
		ASSERT_EQUALS(directory, attributes);
		ec = _coco_open(&path, names[i], FAM_WRITE | FAM_ATTRIBUTES);
		ASSERT_EQUALS(0, ec);
		ec = _coco_ss_attr(path, FAP_READ | FAP_WRITE);
		ASSERT_EQUALS(0, ec);
		_coco_close(path);
		attributes = attr_of(names[i]);
		ASSERT_EQUALS(directory | FAP_READ | FAP_WRITE, attributes);
	}

	ec = _coco_gs_size_pathlist(names[0], &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(5, size);
	ec = system("../os9/os9 dcheck " ATTR_IMAGE " > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	remove(ATTR_IMAGE);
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
	RUN(test_os9_format_long_tracks);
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
	RUN(test_os9_gen_track_mid_cluster);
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
	RUN(test_os9_id_of_real_disk);
	RUN(test_os9_id_formats);
	RUN(test_os9_id_errors);
	RUN(test_os9_modbust_6809);
	RUN(test_os9_modbust_68k);
	RUN(test_os9_modbust_errors);
	RUN(test_os9_padrom_pads);
	RUN(test_os9_padrom_in_image);
	RUN(test_os9_padrom_errors);
	RUN(test_os9_padrom_sizes);
	RUN(test_os9_padrom_disk_full);
	RUN(test_os9_padrom_library_negative_size);
	RUN(test_os9_modbust_bad_modules);
	RUN(test_os9_modbust_create_error);
	RUN(test_os9_modbust_from_image);
	RUN(test_os9_id_bad_images);
	RUN(test_os9_id_full_name);
	RUN(test_os9_ident_6809_modules);
	RUN(test_os9_ident_68k_modules);
	RUN(test_os9_ident_bad_modules);
	RUN(test_os9_dcheck_shared_sectors);
	RUN(test_os9_dcheck_unallocated_paths);
	RUN(test_os9_dcheck_past_the_end);
	RUN(test_os9_dcheck_short_image);
	RUN(test_os9_dcheck_unended_names);
	RUN(test_os9_dcheck_errors);
	RUN(test_os9_rename_command);
	RUN(test_os9_deldir_asks);
	RUN(test_os9_dcheck_boot_tracks);
	RUN(test_os9_copy_source_date_epoch);
	RUN(test_os9_attr_gives_permissions_back);
	return TEST_REPORT();
}
