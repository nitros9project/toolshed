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
#include "imagedamage.h"
#include "commandrun.h"

void test_decb_command_dskini()
{
	error_code ec;
	native_path_id nativepath;
	u_int size;

	ec = system("../decb/decb dskini test.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	
	ec = _native_open(&nativepath, "test.dsk", FAM_READ);
	ASSERT_EQUALS(0, ec);

	ec = _native_gs_size(nativepath, &size);	
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(35*18*256, size);

	ec = _native_close(nativepath);
	ASSERT_EQUALS(0, ec);
}

void test_decb_command_copy()
{
	error_code ec;
	native_path_id nativepath;
	coco_path_id cocopath;
	u_int source_size, dest_size;

 	ec = system("../decb/decb copy does_not_exist test.dsk,DNE.TXT > /dev/null 2>&1");
 	ASSERT_EQUALS(1, WIFEXITED(ec));
 	ec = WEXITSTATUS(ec);
	ASSERT_EQUALS(EOS_PNNF, ec);

	/* Test a simple copy */
	
	ec = system("../decb/decb copy Makefile test.dsk,MAKEF.TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	ec = _native_open(&nativepath, "Makefile", FAM_READ);
	ASSERT_EQUALS(0, ec);

	ec = _native_gs_size(nativepath, &source_size);	
	ASSERT_EQUALS(0, ec);

	ec = _native_close(nativepath);
	ASSERT_EQUALS(0, ec);

	ec = _coco_open(&cocopath, "test.dsk,MAKEF.TXT", FAM_READ);
	ASSERT_EQUALS(0, ec);

	ec = _coco_gs_size(cocopath, &dest_size);	
	ASSERT_EQUALS(0, ec);

	ec = _coco_close(cocopath);
	ASSERT_EQUALS(0, ec);

	ASSERT_EQUALS(dest_size, source_size);

	/* Test a copy of an empty file */
	
	remove("empty_file");
	ec = system("touch empty_file > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	ec = system("../decb/decb copy empty_file test.dsk,EMPTY.TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	ec = _native_open(&nativepath, "empty_file", FAM_READ);
	ASSERT_EQUALS(0, ec);

	ec = _native_gs_size(nativepath, &source_size);	
	ASSERT_EQUALS(0, ec);

	ec = _native_close(nativepath);
	ASSERT_EQUALS(0, ec);

	ec = _coco_open(&cocopath, "test.dsk,EMPTY.TXT", FAM_READ);
	ASSERT_EQUALS(0, ec);

	ec = _coco_gs_size(cocopath, &dest_size);	
	ASSERT_EQUALS(0, ec);

	ec = _coco_close(cocopath);
	ASSERT_EQUALS(0, ec);

	ASSERT_EQUALS(dest_size, source_size);
}

void test_decb_command_copy_to_native_directory()
{
	error_code ec;
	FILE *file;
	const unsigned char contents[] = {0x00, 0x01, 0x0a, 0x0d, 0x80, 0xff};
	unsigned char result[sizeof(contents) + 1];
	const char *targets[] = {"decb_copy_dir", "decb_copy_dir/"};
	char command[256];
	size_t size;
	int i;

	ec = system("../decb/decb dskini copy_dir.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	file = fopen("copy_source", "wb");
	ASSERT("create source file", file != NULL);
	size = fwrite(contents, 1, sizeof(contents), file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(contents), size);
	ASSERT_EQUALS(0, ec);
	ec = system("../decb/decb copy copy_source copy_dir.dsk,SOURCE.BIN > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = system("mkdir -p decb_copy_dir");
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 2; i++)
	{
		remove("decb_copy_dir/SOURCE.BIN");
		snprintf(command, sizeof(command),
			 "../decb/decb copy copy_dir.dsk,SOURCE.BIN %s > /dev/null 2>&1",
			 targets[i]);
		ec = system(command);
		ASSERT_EQUALS(0, ec);
		file = fopen("decb_copy_dir/SOURCE.BIN", "rb");
		ASSERT("open extracted file", file != NULL);
		size = fread(result, 1, sizeof(result), file);
		ec = fclose(file);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(sizeof(contents), size);
		ASSERT_MEM_EQUALS(contents, result, sizeof(contents));
	}

	remove("decb_copy_dir/SOURCE.BIN");
	remove("decb_copy_dir");
	remove("copy_source");
	remove("copy_dir.dsk");
}

void test_decb_command_copy_eol_same_type()
{
	error_code ec;
	FILE *file;
	coco_path_id path;
	const char contents[] = "FIRST\rSECOND\nTHIRD\r\n";
	char result[sizeof(contents)];
	const char *commands[] = {
		"../decb/decb copy -l copy_eol.dsk,SOURCE.TXT copy_eol.dsk,DEST.TXT > /dev/null 2>&1",
		"../decb/decb copy -l copy_eol_source copy_eol_dest > /dev/null 2>&1"
	};
	char *destinations[] = {"copy_eol.dsk,DEST.TXT", "copy_eol_dest"};
	u_int size;
	size_t written;
	int i;

	ec = system("../decb/decb dskini copy_eol.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	remove("copy_eol_dest");
	file = fopen("copy_eol_source", "wb");
	ASSERT("create EOL source file", file != NULL);
	written = fwrite(contents, 1, sizeof(contents) - 1, file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(contents) - 1, written);
	ASSERT_EQUALS(0, ec);
	ec = system("../decb/decb copy copy_eol_source copy_eol.dsk,SOURCE.TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 2; i++)
	{
		ec = system(commands[i]);
		ASSERT_EQUALS(0, ec);
		ec = _coco_open(&path, destinations[i], FAM_READ);
		ASSERT_EQUALS(0, ec);
		ec = _coco_gs_size(path, &size);
		ASSERT_EQUALS(0, ec);
		if (size != sizeof(contents) - 1)
		{
			_coco_close(path);
			ASSERT_EQUALS(sizeof(contents) - 1, size);
		}
		size = sizeof(result);
		ec = _coco_read(path, result, &size);
		_coco_close(path);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(sizeof(contents) - 1, size);
		ASSERT_MEM_EQUALS(contents, result, size);
	}

	remove("copy_eol_source");
	remove("copy_eol_dest");
	remove("copy_eol.dsk");
}

void test_decb_command_copy_empty_metadata()
{
	error_code ec;
	FILE *file;
	coco_path_id path;
	coco_file_stat statbuf;
	u_int size;
	const char *commands[] = {
		"../decb/decb copy -3a copy_empty_source copy_empty.dsk,EMPTY.TXT > /dev/null 2>&1",
		"../decb/decb copy copy_empty.dsk,EMPTY.TXT copy_empty.dsk,COPY.TXT > /dev/null 2>&1"
	};
	char *destinations[] = {"copy_empty.dsk,EMPTY.TXT", "copy_empty.dsk,COPY.TXT"};
	int i;

	ec = system("../decb/decb dskini copy_empty.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	file = fopen("copy_empty_source", "wb");
	ASSERT("create empty source file", file != NULL);
	ec = fclose(file);
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 2; i++)
	{
		ec = system(commands[i]);
		ASSERT_EQUALS(0, ec);
		ec = _coco_open(&path, destinations[i], FAM_READ);
		ASSERT_EQUALS(0, ec);
		ec = _coco_gs_fd(path, &statbuf);
		ASSERT_EQUALS(0, ec);
		ec = _coco_gs_size(path, &size);
		_coco_close(path);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(0, size);
		ASSERT_EQUALS(3, statbuf.file_type);
		ASSERT_EQUALS(255, statbuf.data_type);
	}

	remove("copy_empty_source");
	remove("copy_empty.dsk");
}

void test_decb_command_copy_token_metadata()
{
	error_code ec, close_ec;
	FILE *file;
	coco_path_id path;
	coco_file_stat statbuf;
	const char program[] = "10 PRINT \"TEST\"\n20 GOTO 10\n";
	char result[sizeof(program)];
	const char *commands[] = {
		"../decb/decb copy -t copy_token_source copy_token.dsk,TOKENS.BAS > /dev/null 2>&1",
		"../decb/decb copy -t copy_token.dsk,TOKENS.BAS copy_token.dsk,TEXT.BAS > /dev/null 2>&1"
	};
	char *destinations[] = {"copy_token.dsk,TOKENS.BAS", "copy_token.dsk,TEXT.BAS"};
	u_int size;
	size_t written;
	int i;

	ec = system("../decb/decb dskini copy_token.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	file = fopen("copy_token_source", "wb");
	ASSERT("create BASIC source", file != NULL);
	written = fwrite(program, 1, sizeof(program) - 1, file);
	ec = fclose(file);
	ASSERT_EQUALS(sizeof(program) - 1, written);
	ASSERT_EQUALS(0, ec);

	for (i = 0; i < 2; i++)
	{
		ec = system(commands[i]);
		ASSERT_EQUALS(0, ec);
		ec = _coco_open(&path, destinations[i], FAM_READ);
		ASSERT_EQUALS(0, ec);
		ec = _coco_gs_fd(path, &statbuf);
		close_ec = _coco_close(path);
		ASSERT_EQUALS(0, ec);
		ASSERT_EQUALS(0, close_ec);
		ASSERT_EQUALS(0, statbuf.file_type);
		ASSERT_EQUALS(i == 0 ? 0 : 255, statbuf.data_type);
	}

	ec = _coco_open(&path, destinations[1], FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(result);
	ec = _coco_read(path, result, &size);
	close_ec = _coco_close(path);
	remove("copy_token_source");
	remove("copy_token.dsk");
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(0, close_ec);
	ASSERT_EQUALS(sizeof(program) - 1, size);
	ASSERT_MEM_EQUALS(program, result, size);
}

void test_decb_command_attr_no_comma_spec()
{
	error_code ec;
	int i;
	const char *const commands[] = {
		"../decb/decb attr no_comma.dsk > /dev/null 2>&1",
		"../decb/decb attr -a no_comma.dsk > /dev/null 2>&1",
		"../decb/decb attr no_comma.dsk no_comma.dsk,KEEP.TXT > /dev/null 2>&1",
		"../decb/decb attr no_comma.dsk,KEEP.TXT no_comma.dsk > /dev/null 2>&1",
		"../decb/decb attr no_comma.dsk,NOPE.TXT no_comma.dsk > /dev/null 2>&1",
		"../decb/decb attr no_comma.dsk,KEEP.TXT > /dev/null 2>&1",
	};
	const int expected[] = {EOS_BPNAM, EOS_BPNAM, EOS_BPNAM, EOS_BPNAM,
		EOS_PNNF, 0};

	remove("no_comma.dsk");
	remove("no_comma.before");

	ec = system("../decb/decb dskini no_comma.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = system("../decb/decb copy Makefile no_comma.dsk,KEEP.TXT > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	ec = system("cp no_comma.dsk no_comma.before");
	ASSERT_EQUALS(0, ec);

	/* A failed spec must be reported even when another spec succeeds. */
	for (i = 0; i < 6; i++)
	{
		ec = system(commands[i]);
		ASSERT_EQUALS(1, WIFEXITED(ec));
		ec = WEXITSTATUS(ec);
		ASSERT_EQUALS(expected[i], ec);
		ec = system("cmp -s no_comma.dsk no_comma.before");
		ASSERT_EQUALS(0, ec);
	}

	remove("no_comma.before");
	remove("no_comma.dsk");
}

/* A raw path is the whole disk, by either copy routine. */
void test_decb_command_copy_raw_path()
{
	static u_char image[161280], copy[161280];
	char buffer[4096];
	FILE *fp;
	error_code ec;
	size_t size;

	remove("test_raw.dsk");
	remove("test_raw.bin");

	ec = system("../decb/decb dskini test_raw.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);

	fp = fopen("test_raw.dsk", "rb");
	size = fread(image, 1, sizeof(image), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(image), size);

	ec = system("../decb/decb copy test_raw.dsk, test_raw.bin > /dev/null 2>&1");
	ASSERT_EQUALS(0, ec);
	fp = fopen("test_raw.bin", "rb");
	size = fread(copy, 1, sizeof(copy), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(copy), size);
	ASSERT_EQUALS(0, memcmp(image, copy, sizeof(image)));
	remove("test_raw.bin");

	ec = TSCopyFile("test_raw.dsk,", "test_raw.bin", 0, 1, 0, 0, buffer, sizeof(buffer));
	ASSERT_EQUALS(0, ec);
	fp = fopen("test_raw.bin", "rb");
	size = fread(copy, 1, sizeof(copy), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(copy), size);
	ASSERT_EQUALS(0, memcmp(image, copy, sizeof(image)));

	remove("test_raw.dsk");
	remove("test_raw.bin");
}

/* A copy never replaces a host file that looks like a disk image, even with -r. */
void test_decb_command_copy_refuses_disk_images()
{
	static const char *const commands[] = {
		"../decb/decb copy test_guard_src.txt %s > /dev/null 2> test_guard_err.txt",
		"../decb/decb copy -r test_guard_src.txt %s > /dev/null 2> test_guard_err.txt",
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
	status = system("../decb/decb copy -r test_guard_src.txt test_guard.txt > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_guard.txt", "rb");
	got = fread(after, 1, sizeof(after), fp);
	fclose(fp);
	ASSERT_EQUALS(12, got);

	remove("test_guard.txt");
	remove("test_guard_src.txt");
	remove("test_guard_err.txt");
}

/* -x names the executable, in the commands shown and those run. */
void test_decb_command_dsave_executable()
{
	static char output[4096];
	FILE *fp;
	size_t got;
	int status;

	status = system("rm -rf test_x_src test_x_dst && mkdir test_x_src test_x_dst"
			" && echo one > test_x_src/one.txt");
	ASSERT_EQUALS(0, status);

	/* Shown only, under its usual name by default */
	status = system("../decb/decb dsave test_x_src test_x_dst > test_x_out.txt 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_x_out.txt", "rb");
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	output[got] = 0;
	test_text_output(output);
	ASSERT("it shows the usual name", strncmp(output, "decb copy 'test_x_src/one.txt' 'test_x_dst/one.txt'", 44) == 0);
	fp = fopen("test_x_dst/one.txt", "rb");
	ASSERT("nothing was copied", fp == NULL);

	/* Shown only, under the given name */
	status = system("../decb/decb dsave -x=no/such/decb test_x_src test_x_dst > test_x_out.txt 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_x_out.txt", "rb");
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	output[got] = 0;
	test_text_output(output);
	ASSERT("it shows the given name", strncmp(output, "'no/such/decb' copy ", 18) == 0);

	/* An empty search path shows it is not the shell finding it. */
	status = system("PATH=/nonexistent:/bin:/usr/bin ../decb/decb dsave -e -x=../decb/decb test_x_src test_x_dst > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_x_dst/one.txt", "rb");
	ASSERT("the file was copied", fp != NULL);
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	ASSERT_EQUALS(4, got);

	/* One that isn't there fails, and says so in the exit status */
	status = system("../decb/decb dsave -e -r -x=no/such/decb test_x_src test_x_dst > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	ASSERT_NEQUALS(0, WEXITSTATUS(status));

	/* It needs a path */
	status = system("../decb/decb dsave -x test_x_src test_x_dst > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);

	status = system("rm -rf test_x_src test_x_dst test_x_out.txt");
	ASSERT_EQUALS(0, status);
}

/* An unknown command fails, as it does in os9 and dgndos. */
void test_decb_command_unknown()
{
	int status;

	status = system("../decb/decb makdir test_unknown.dsk,sub > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	ASSERT_NEQUALS(0, WEXITSTATUS(status));
}

/* Disk BASIC has no directories, so dsave refuses a folder that holds one,
   rather than copying its files under names run together with the folder's. */
void test_decb_command_dsave_subdirectory()
{
	static char output[4096];
	FILE *fp;
	size_t got;
	int status;

	status = system("rm -rf test_sub_src && mkdir test_sub_src test_sub_src/sub"
			" && echo one > test_sub_src/a.txt && echo two > test_sub_src/sub/b.txt");
	ASSERT_EQUALS(0, status);
	remove("test_nodirs.dsk");
	status = system("../decb/decb dskini test_nodirs.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);

	status = system("../decb/decb dsave -e -x=../decb/decb test_sub_src test_nodirs.dsk, > test_sub_out.txt 2>&1");
	ASSERT_NEQUALS(0, status);
	fp = fopen("test_sub_out.txt", "rb");
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	output[got] = 0;
	ASSERT("it says why", strstr(output, "has no directories") != NULL);
	ASSERT("it runs no makdir", strstr(output, "makdir") == NULL);

	status = system("../decb/decb dir test_nodirs.dsk > test_sub_out.txt 2>&1");
	ASSERT_EQUALS(0, status);
	fp = fopen("test_sub_out.txt", "rb");
	got = fread(output, 1, sizeof(output) - 1, fp);
	fclose(fp);
	output[got] = 0;
	ASSERT("no file was named after the folder", strstr(output, "SUB") == NULL && strstr(output, "sub") == NULL);

	status = system("rm -rf test_sub_src test_nodirs.dsk test_sub_out.txt");
	ASSERT_EQUALS(0, status);
}

/* hdbconv only takes a raw image, and leaves what looks like an image alone. */
void test_decb_command_hdbconv()
{
	static u_char before[4608], after[4608];
	FILE *fp;
	size_t got;
	int status;

	remove("test_hdb.dmk");
	remove("test_hdb.dsk");
	remove("test_hdb.bin");
	remove("test_hdb_keep.dsk");

	status = system("../decb/decb dskini test_hdb.dmk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = system("../decb/decb hdbconv test_hdb.dmk test_hdb.bin > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	fp = fopen("test_hdb.bin", "rb");
	ASSERT("nothing was made", fp == NULL);

	/* A raw image converts, each sector taking twice the room. */
	status = system("../decb/decb dskini test_hdb.dsk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = system("../decb/decb hdbconv test_hdb.dsk test_hdb.bin > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	{
		struct stat st;

		ASSERT_EQUALS(0, stat("test_hdb.bin", &st));
		ASSERT_EQUALS(161280 * 2, (long) st.st_size);
	}

	/* The target is not replaced if it looks like an image. */
	memset(before, 0x5A, sizeof(before));
	fp = fopen("test_hdb_keep.dsk", "wb");
	fwrite(before, 1, sizeof(before), fp);
	fclose(fp);
	status = system("../decb/decb hdbconv test_hdb.dsk test_hdb_keep.dsk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	fp = fopen("test_hdb_keep.dsk", "rb");
	got = fread(after, 1, sizeof(after), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(before), got);
	ASSERT_EQUALS(0, memcmp(before, after, sizeof(before)));

	remove("test_hdb.dmk");
	remove("test_hdb.dsk");
	remove("test_hdb.bin");
	remove("test_hdb_keep.dsk");
}

/* Check a dskini makes the format asked for, and a disk that works. */
static void check_dskini_format(const char *arguments, const char *pathname, diskimage_format expected)
{
	char command[256];
	char text[] = "hello";
	char back[16];
	char pathlist[128];
	diskimage_format format = DISKIMAGE_UNKNOWN;
	decb_path_id p;
	u_int size = sizeof(text);
	error_code ec;
	int status;

	remove(pathname);
	snprintf(command, sizeof(command), "../decb/decb dskini %s %s > /dev/null 2>&1", arguments, pathname);
	status = system(command);
	ASSERT_EQUALS(0, status);

	ec = _diskimage_identify(pathname, &format);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(expected, format);

	snprintf(pathlist, sizeof(pathlist), "%s,FILE.TXT", pathname);
	ec = _decb_create(&p, pathlist, FAM_WRITE, 0, 0);
	ASSERT_EQUALS(0, ec);
	ec = _decb_write(p, text, &size);
	ASSERT_EQUALS(0, ec);
	ec = _decb_close(p);
	ASSERT_EQUALS(0, ec);

	ec = _decb_open(&p, pathlist, FAM_READ);
	ASSERT_EQUALS(0, ec);
	size = sizeof(back);
	ec = _decb_read(p, back, &size);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(sizeof(text), size);
	ASSERT_EQUALS(0, memcmp(text, back, size));
	ec = _decb_close(p);
	ASSERT_EQUALS(0, ec);
	remove(pathname);
}

void test_decb_command_dskini_formats()
{
	u_int filesystems;
	error_code ec;
	int status;

	/* By extension */
	check_dskini_format("", "test_fmt.dmk", DISKIMAGE_DMK);
	check_dskini_format("", "test_fmt.SDF", DISKIMAGE_SDF);
	check_dskini_format("", "test_fmt.vdk", DISKIMAGE_VDK);
	check_dskini_format("", "test_fmt.hfe", DISKIMAGE_HFE);
	check_dskini_format("", "test_fmt.dsk", DISKIMAGE_RAW);
	/* A JVC image of this layout needs no header, and so is raw. */
	check_dskini_format("", "test_fmt.jvc", DISKIMAGE_RAW);

	/* The option wins */
	check_dskini_format("-fdmk", "test_fmt.dsk", DISKIMAGE_DMK);
	check_dskini_format("-fDMK -4", "test_fmt.dat", DISKIMAGE_DMK);
	check_dskini_format("-fraw", "test_fmt.dmk", DISKIMAGE_RAW);
	check_dskini_format("-fhfe", "test_fmt.dsk", DISKIMAGE_HFE);

	/* A DMK track length; HFE tracks are already that length */
	check_dskini_format("-Lhfe", "test_fmt.dmk", DISKIMAGE_DMK);
	remove("test_fmt.dmk");
	status = system("../decb/decb dskini -Lhfe test_fmt.dmk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	{
		FILE *fp = fopen("test_fmt.dmk", "rb");
		u_char header[4];
		int got;

		ASSERT("the image was made", fp != NULL);
		got = (int) fread(header, 1, sizeof(header), fp);
		ASSERT_EQUALS(4, got);
		fseek(fp, 0, SEEK_END);
		ASSERT_EQUALS(16 + 35 * 0x1900, ftell(fp));
		fclose(fp);
		ASSERT_EQUALS(0x00, header[2]);
		ASSERT_EQUALS(0x19, header[3]);
	}
	check_dskini_format("-L0x1A00 -4", "test_fmt.dmk", DISKIMAGE_DMK);
	check_dskini_format("-Lhfe", "test_fmt.hfe", DISKIMAGE_HFE);
	remove("test_fmt.sdf");
	status = system("../decb/decb dskini -Lhfe test_fmt.sdf > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	status = system("../decb/decb dskini -L6400 test_fmt.hfe > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	status = system("../decb/decb dskini -L6000 test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	{
		FILE *fp = fopen("test_fmt.sdf", "rb");

		ASSERT("nothing was made", fp == NULL);
	}

	/* It is found to be Disk BASIC */
	remove("test_fmt.dmk");
	status = system("../decb/decb dskini test_fmt.dmk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	ec = _coco_detect_filesystems("test_fmt.dmk", &filesystems);
	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(COCO_FS_DECB, filesystems);

	/* An existing disk of that format is initialized again, and any other left alone */
	status = system("../decb/decb dskini test_fmt.dmk > /dev/null 2>&1");
	ASSERT_EQUALS(0, status);
	status = system("../decb/decb dskini -fsdf test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	status = system("../decb/decb dskini -fraw test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);

	/* Many drives need a raw image */
	remove("test_fmt.dmk");
	status = system("../decb/decb dskini -h2 test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
	{
		FILE *fp = fopen("test_fmt.dmk", "rb");

		ASSERT("nothing was made", fp == NULL);
	}

	/* And an unknown format is refused */
	status = system("../decb/decb dskini -fxyz test_fmt.dmk > /dev/null 2>&1");
	ASSERT_NEQUALS(0, status);
}

/* The commands, not only the library, on an image with tracks. */
static void check_decb_commands(const char *image)
{
	static const char *const steps[] = {
		"dskini %s",
		"copy -2 -b test_cmd_src.txt %s,FILE.BIN",
		"copy -3 -a -l test_cmd_src.txt %s,TEXT.TXT",
		"dir %s,",
		"dump %s,FILE.BIN",
		"list %s,TEXT.TXT",
		"free %s",
		"fstat %s,FILE.BIN",
		"attr %s,FILE.BIN",
		"rename %s,FILE.BIN NEW.BIN",
		"copy %s,NEW.BIN test_cmd_out.bin",
		"kill %s,TEXT.TXT",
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
		snprintf(command, sizeof(command), "../decb/decb %s > test_cmd_log.txt 2>&1", step);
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

void test_decb_commands_on_images_with_tracks()
{
	FILE *fp = fopen("test_cmd_src.txt", "wb");
	int i;

	for (i = 0; i < 200; i++)
	{
		fputs("a line of text\n", fp);
	}
	fclose(fp);

	check_decb_commands("test_cmd.dmk");
	check_decb_commands("test_cmd.sdf");
	check_decb_commands("test_cmd.vdk");
	remove("test_cmd_src.txt");
}

static int reveal_command(const char *arguments, char *output, size_t capacity)
{
	char command[512];
	FILE *fp;
	size_t count;
	int status;

	snprintf(command, sizeof(command), "../decb/decb reveal %s 2>&1", arguments);
	fp = popen(command, "r");
	if (fp == NULL) return -1;
	count = fread(output, 1, capacity - 1, fp);
	output[count] = 0;
	test_text_output(output);
	status = pclose(fp);
	return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

void test_decb_reveal()
{
	const char *images[] = { "test_reveal.dsk", "test_reveal.dmk", "test_reveal.sdf", "test_reveal.vdk", "test_reveal.jvc" };
	char output[4096], arguments[256];
	unsigned int i;

	for (i = 0; i < sizeof(images) / sizeof(images[0]); i++)
	{
		decb_path_id path;
		u_char data[256] = {0};
		u_int size = sizeof(data);
		unsigned int granule, lsn;
		char command[256];
		remove(images[i]);
		snprintf(command, sizeof(command), "../decb/decb dskini %s > /dev/null 2>&1", images[i]);
		ASSERT("reveal operation status", (system(command)) == 0);
		snprintf(arguments, sizeof(arguments), "%s,FILE.BIN", images[i]);
		ASSERT("reveal operation status", (_decb_create(&path, arguments, FAM_WRITE, 2, 0)) == 0);
		ASSERT("reveal operation status", (_decb_write(path, data, &size)) == 0);
		granule = path->dir_entry.first_granule;
		ASSERT("reveal operation status", (_decb_close(path)) == 0);
		lsn = granule * 9 + (granule > 33 ? 18 : 0);
		snprintf(arguments, sizeof(arguments), "%s %u:255", images[i], lsn);
		ASSERT("reveal operation status", (reveal_command(arguments, output, sizeof(output))) == 0);
		ASSERT("file owner and position", strstr(output, "FILE.BIN") && strstr(output, "file byte 255"));
		snprintf(arguments, sizeof(arguments), "%s %u:0", images[i], lsn + 1);
		ASSERT("reveal operation status", (reveal_command(arguments, output, sizeof(output))) == 0);
		ASSERT("allocation slack", strstr(output, "past the end of the file"));
		snprintf(arguments, sizeof(arguments), "%s 307:0", images[i]);
		ASSERT("reveal operation status", (reveal_command(arguments, output, sizeof(output))) == 0);
		ASSERT("FAT entry", strstr(output, "FAT entry for granule 0"));
		snprintf(arguments, sizeof(arguments), "%s 308:13", images[i]);
		ASSERT("reveal operation status", (reveal_command(arguments, output, sizeof(output))) == 0);
		ASSERT("directory field", strstr(output, "FILE.BIN") && strstr(output, "first granule"));
		snprintf(arguments, sizeof(arguments), "%s 0:256", images[i]);
		ASSERT("reveal operation status", (reveal_command(arguments, output, sizeof(output))) == EOS_IA);
		snprintf(arguments, sizeof(arguments), "-b %s 0", images[i]);
		ASSERT("reveal operation status", (reveal_command(arguments, output, sizeof(output))) == 0);
		ASSERT("container byte", strstr(output, "Byte 0"));
		snprintf(arguments, sizeof(arguments), "-b %s 99999999", images[i]);
		ASSERT("reveal operation status", (reveal_command(arguments, output, sizeof(output))) == 0);
		ASSERT("physical end", strstr(output, "past the physical end"));
		if (i == 0)
		{
			snprintf(arguments, sizeof(arguments), "-b %s %u", images[i], lsn * 256 + 255);
			ASSERT("raw byte mapping status", reveal_command(arguments, output, sizeof(output)) == 0);
			ASSERT("raw byte maps to file", strstr(output, "FILE.BIN") && strstr(output, "file byte 255"));
			snprintf(arguments, sizeof(arguments), "%s,", images[i]);
			ASSERT("open corrupt fixture", _decb_open(&path, arguments, FAM_READ | FAM_WRITE) == 0);
			path->FAT[granule] = granule;
			ASSERT("save cyclic chain", _decb_close(path) == 0);
			snprintf(arguments, sizeof(arguments), "%s 0", images[i]);
			ASSERT("cyclic chain terminates", reveal_command(arguments, output, sizeof(output)) == 0);
		}
		remove(images[i]);
	}
}

/* Where a sector of track 17 is in a raw image of one drive. */
#define DECB_T17(sector)	((17 * 18 + (sector) - 1) * 256L)
#define DECB_DIR_IMAGE		"test_decb_dir.dsk"
#define DECB_DIR_DMK		"test_decb_dir.dmk"
#define DECB_DIR_NATIVE		"test_decb_dir.bin"

static char dir_output[65536];

static int peek_byte(const char *pathname, long offset)
{
	FILE *fp = fopen(pathname, "rb");
	int byte;

	if (fp == NULL)
	{
		return -1;
	}
	fseek(fp, offset, SEEK_SET);
	byte = fgetc(fp);
	fclose(fp);

	return byte;
}

static void poke_bytes(const char *pathname, long offset, int value, int count)
{
	FILE *fp = fopen(pathname, "r+b");

	ASSERT("the image exists", fp != NULL);
	fseek(fp, offset, SEEK_SET);
	while (count-- > 0)
	{
		fputc(value, fp);
	}
	fclose(fp);
}

static void write_native_bytes(const char *pathname, int size)
{
	FILE *fp = fopen(pathname, "wb");

	ASSERT("the file can be made", fp != NULL);
	while (size-- > 0)
	{
		fputc('A' + size % 26, fp);
	}
	fclose(fp);
}

/* A FAT chain that loops back on itself is reported, not followed forever. */
void test_decb_command_dir_fat_loop()
{
	int status, first;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, system("../decb/decb dskini " DECB_DIR_IMAGE " > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 5000);
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",LOOP.BIN > /dev/null 2>&1"));
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",GOOD.BIN > /dev/null 2>&1"));

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("3 granules", strstr(dir_output, "LOOP     BIN  2  B  3\n") != NULL);

	/* The file's first granule now points at itself. */
	first = peek_byte(DECB_DIR_IMAGE, DECB_T17(3) + 13);
	poke_bytes(DECB_DIR_IMAGE, DECB_T17(2) + first, first, 1);

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_WT, status);
	ASSERT("the looped file has no size", strstr(dir_output, "LOOP     BIN  2  B  ?\n") != NULL);
	ASSERT("the next file is listed", strstr(dir_output, "GOOD     BIN  2  B  3\n") != NULL);

	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* A disk name that fills its sector is printed without running past it. */
void test_decb_command_dir_unended_disk_name()
{
	static char expected[300];
	int status;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, system("../decb/decb dskini " DECB_DIR_IMAGE " > /dev/null 2>&1"));
	poke_bytes(DECB_DIR_IMAGE, DECB_T17(17), 'N', 256);

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	memset(expected, 'N', 256);
	strcpy(expected + 256, "\n");
	ASSERT("the whole name, and no more", strstr(dir_output, expected) != NULL);

	/* Names that can't be printed are escaped. */
	poke_bytes(DECB_DIR_IMAGE, DECB_T17(17), 0x01, 1);
	poke_bytes(DECB_DIR_IMAGE, DECB_T17(17) + 1, 0, 1);
	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("an escaped name", strstr(dir_output, "\n\\1\n") != NULL);

	remove(DECB_DIR_IMAGE);
}

/* dir -u shows names as each display does.  The disk name and the names of
   two files are poked in, as not every shell and file system takes such
   names. */
void test_decb_command_dir_displays()
{
	static const struct
	{
		const char *option;
		const char *disk_name;
		const char *lowercase;
		const char *blocks;
	} displays[] = {
		{"", "\n\\317\\323\\271\n", "\nhi^_`\\177\\10  txt  2  B  1\n", "\n\\201\\237\\212\\200\\240\\341A  BIN  2  B  1\n"},
		{"-u=vdg", "\n█▄▚\n", "\nhi↑←`\\177\\10  txt  2  B  1\n", "\n▗█▌\xC2\xA0\xC2\xA0▗A  BIN  2  B  1\n"},
		{"-u=vdg-t1-inverse", "\n█▄▚\n", "\nhi↑←`\\177\\10  txt  2  B  1\n", "\n▗█▌\xC2\xA0\xC2\xA0▗A  BIN  2  B  1\n"},
		{"-u=vdg-t1-lc", "\n█▄▚\n", "\nhi↑←^_\\10  txt  2  B  1\n", "\n▗█▌\xC2\xA0\xC2\xA0▗A  BIN  2  B  1\n"},
		{"-u=gime-vdg-inverse", "\n█▄▚\n", "\nhi↑←`\\177\\10  txt  2  B  1\n", "\n▗█▌\xC2\xA0\xC2\xA0▗A  BIN  2  B  1\n"},
		{"-u=gime-vdg-lc", "\n█▄▚\n", "\nhi↑←^_\\10  txt  2  B  1\n", "\n▗█▌\xC2\xA0\xC2\xA0▗A  BIN  2  B  1\n"},
		{"-uGIME-HR", "\nOS9\n", "\nhi↑←^_\\10  txt  2  B  1\n", "\nüƒèÇ aA  BIN  2  B  1\n"}
	};
	static const char disk_name[] = "\317\323\271";
	static const char names[2][12] = { "hi^_`\177\10 txt", "\201\237\212\200\240\341A BIN" };
	char command[256];
	int status, i, j;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, system("../decb/decb dskini " DECB_DIR_IMAGE " > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 10);
	for (i = 0; i < 2; i++)
	{
		snprintf(command, sizeof(command), "../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",F%d.BIN > /dev/null 2>&1", i);
		ASSERT_EC(0, system(command));
		for (j = 0; j < 11; j++)
		{
			poke_bytes(DECB_DIR_IMAGE, DECB_T17(3) + 32 * i + j, (u_char) names[i][j], 1);
		}
	}
	for (i = 0; i < 4; i++)
	{
		poke_bytes(DECB_DIR_IMAGE, DECB_T17(17) + i, (u_char) disk_name[i], 1);
	}

	for (i = 0; i < (int) (sizeof(displays) / sizeof(displays[0])); i++)
	{
		snprintf(command, sizeof(command), "../decb/decb dir %s " DECB_DIR_IMAGE, displays[i].option);
		status = run_command_timed(command, 10, dir_output, sizeof(dir_output));
		ASSERT_EQUALS(0, status);
		ASSERT(displays[i].option, strstr(dir_output, displays[i].disk_name) != NULL);
		ASSERT(displays[i].option, strstr(dir_output, displays[i].lowercase) != NULL);
		ASSERT(displays[i].option, strstr(dir_output, displays[i].blocks) != NULL);
		ASSERT("no color outside a terminal", strchr(dir_output, '\033') == NULL);
	}

	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* A directory sector that can't be read doesn't hide those after it. */
void test_decb_command_dir_missing_directory_sector()
{
	char command[256];
	int status, i;

	remove(DECB_DIR_DMK);
	ASSERT_EC(0, system("../decb/decb dskini -fdmk " DECB_DIR_DMK " > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 10);
	for (i = 0; i < 9; i++)
	{
		snprintf(command, sizeof(command), "../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_DMK ",F%d.BIN > /dev/null 2>&1", i);
		ASSERT_EC(0, system(command));
	}

	/* The first 8 entries are in sector 3, the 9th in sector 4. */
	image_remove_sector(DECB_DIR_DMK, 17, 0, 3);
	status = run_command_timed("../decb/decb dir " DECB_DIR_DMK, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_SECT, status);
	ASSERT("the lost sector's files are not listed", strstr(dir_output, "F0 ") == NULL);
	ASSERT("the next sector's file is listed", strstr(dir_output, "F8       BIN  2  B  1\n") != NULL);

	remove(DECB_DIR_DMK);
	remove(DECB_DIR_NATIVE);
}

/* Pathnames too long for dir are refused, not copied past their buffer. */
void test_decb_command_dir_long_pathname()
{
	static char command[2048];
	int status;

	strcpy(command, "../decb/decb dir ");
	memset(command + strlen(command), 'x', 1000);
	command[17 + 1000] = '\0';

	status = run_command_timed(command, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);

	strcat(command, ":0");
	status = run_command_timed(command, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);
}

/* Killing a raw path names no file, so it is refused and nothing is lost. */
void test_decb_command_kill_raw_path()
{
	int status;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, system("../decb/decb dskini " DECB_DIR_IMAGE " > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 10);
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",FIRST.BIN > /dev/null 2>&1"));

	status = run_command_timed("../decb/decb kill " DECB_DIR_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the first file is still there", strstr(dir_output, "FIRST    BIN  2  B  1\n") != NULL);

	status = run_command_timed("../decb/decb free " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("its granule is still used", strstr(dir_output, "Free granules: 67 ") != NULL);

	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* Names are found without regard to case, so a file whose name differs only
   in case is the same file: copy refuses it, or with -r replaces it, rather
   than making a second entry. */
void test_decb_command_copy_replaces_any_case()
{
	int status;
	u_int size;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, system("../decb/decb dskini " DECB_DIR_IMAGE " > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 10);
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",FOO.BIN > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 3000);

	status = run_command_timed("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",foo.bin", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_FAE, status);

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the file is untouched", strstr(dir_output, "FOO      BIN  2  B  1\n") != NULL);
	ASSERT("no second entry", strstr(dir_output, "foo      bin") == NULL);

	ASSERT_EC(0, system("../decb/decb copy -r -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",foo.bin > /dev/null 2>&1"));

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the old entry is gone", strstr(dir_output, "FOO      BIN") == NULL);
	ASSERT("one new entry", strstr(dir_output, "foo      BIN") == NULL
	       && strstr(dir_output, "foo      bin  2  B  2\n") != NULL);

	ASSERT_EC(0, _decb_gs_size_pathlist(DECB_DIR_IMAGE ",FOO.BIN", &size));
	ASSERT_EQUALS(3000, size);

	status = run_command_timed("../decb/decb free " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("only the new file's granules are used", strstr(dir_output, "Free granules: 66 ") != NULL);

	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* rename finds its file without regard to case, as every other command does,
   and may change only the case of a name. */
void test_decb_command_rename_any_case()
{
	int status;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, system("../decb/decb dskini " DECB_DIR_IMAGE " > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 10);
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",FOO.BIN > /dev/null 2>&1"));
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",OTHER.BIN > /dev/null 2>&1"));

	status = run_command_timed("../decb/decb rename " DECB_DIR_IMAGE ",foo.bin BAR.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the old name is gone", strstr(dir_output, "FOO      BIN") == NULL);
	ASSERT("the new name is there", strstr(dir_output, "BAR      BIN  2  B  1\n") != NULL);

	/* Another file with the name in any case is in the way. */
	status = run_command_timed("../decb/decb rename " DECB_DIR_IMAGE ",BAR.BIN other.bin", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_FAE, status);

	/* The file's own name in another case is not. */
	status = run_command_timed("../decb/decb rename " DECB_DIR_IMAGE ",BAR.BIN bar.bin", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the case changed", strstr(dir_output, "bar      bin  2  B  1\n") != NULL);
	ASSERT("the other file is untouched", strstr(dir_output, "OTHER    BIN  2  B  1\n") != NULL);

	status = run_command_timed("../decb/decb rename " DECB_DIR_IMAGE ",NOPE.BIN NEW.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);

	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* A raw attr request must not overwrite the first file's directory entry. */
void test_decb_command_attr_raw_path()
{
	int status;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, _decb_dskini(DECB_DIR_IMAGE, 35, NULL, 1, 256, 0));
	write_native_bytes(DECB_DIR_NATIVE, 10);
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",KEEP.BIN > /dev/null 2>&1"));
	ASSERT_EC(0, system("cp " DECB_DIR_IMAGE " test_attr_before.bin"));
	status = run_command_timed("../decb/decb attr -a " DECB_DIR_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EC(0, system("cmp -s " DECB_DIR_IMAGE " test_attr_before.bin"));
	ASSERT_EQUALS(EOS_BPNAM, status);
	status = run_command_timed("../decb/decb attr " DECB_DIR_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);
	remove("test_attr_before.bin");
	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* Attribute write failures must reach the caller, not look successful. */
void test_decb_command_attr_write_protected()
{
	decb_path_id path;
	decb_file_stat statbuf;
	int status;

	remove(DECB_DIR_DMK);
	ASSERT_EC(0, _decb_dskini_format(DECB_DIR_DMK, DISKIMAGE_DMK, 35, NULL, 1, 256, 0));
	ASSERT_EC(0, _decb_create(&path, DECB_DIR_DMK ",KEEP.BIN", FAM_WRITE, 2, 0));
	ASSERT_EC(0, _decb_close(path));
	ASSERT_EC(0, _diskimage_set_write_protect(DECB_DIR_DMK, 1));
	status = run_command_timed("../decb/decb attr -a " DECB_DIR_DMK ",KEEP.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_WP, status);
	ASSERT_EC(0, _decb_gs_fd_pathlist(DECB_DIR_DMK ",KEEP.BIN", &statbuf));
	ASSERT_EQUALS(0, statbuf.data_type);
	remove(DECB_DIR_DMK);
}

/* A later successful fstat must not hide an earlier missing file. */
void test_decb_command_fstat_errors()
{
	decb_path_id path;
	int status;

	remove(DECB_DIR_DMK);
	ASSERT_EC(0, _decb_dskini_format(DECB_DIR_DMK, DISKIMAGE_DMK, 35, NULL, 1, 256, 0));
	ASSERT_EC(0, _decb_create(&path, DECB_DIR_DMK ",KEEP.BIN", FAM_WRITE, 2, 0));
	ASSERT_EC(0, _decb_close(path));
	status = run_command_timed("../decb/decb fstat " DECB_DIR_DMK ",NOPE.BIN " DECB_DIR_DMK ",KEEP.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT("the valid file is still reported", strstr(dir_output, "File Information for " DECB_DIR_DMK ",KEEP.BIN") != NULL);
	/* A cyclic chain's size error must be returned before printing the chain. */
	ASSERT_EC(0, _decb_open(&path, DECB_DIR_DMK ",KEEP.BIN", FAM_READ | FAM_WRITE));
	path->FAT[path->dir_entry.first_granule] = path->dir_entry.first_granule;
	ASSERT_EC(0, _decb_close(path));
	status = run_command_timed("../decb/decb fstat " DECB_DIR_DMK ",KEEP.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_WT, status);
	image_remove_sector(DECB_DIR_DMK, 17, 0, 2);
	status = run_command_timed("../decb/decb fstat " DECB_DIR_DMK ",KEEP.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_SECT, status);
	remove(DECB_DIR_DMK);
}

/* Copy continues after a missing source but must still return its error. */
void test_decb_command_copy_preserves_error()
{
	int status;
	u_int size;

	remove(DECB_DIR_IMAGE);
	remove("test_missing_copy_source");
	ASSERT_EC(0, _decb_dskini(DECB_DIR_IMAGE, 35, NULL, 1, 256, 0));
	write_native_bytes("bugcopy.bin", 10);
	status = run_command_timed("../decb/decb copy test_missing_copy_source bugcopy.bin " DECB_DIR_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT_EC(0, _decb_gs_size_pathlist(DECB_DIR_IMAGE ",bugcopy.bin", &size));
	ASSERT_EQUALS(10, size);
	remove(DECB_DIR_IMAGE);
	remove("bugcopy.bin");
}

static void write_native_raw(const char *pathname, const unsigned char *bytes, size_t size)
{
	FILE *fp = fopen(pathname, "wb");
	size_t written;

	ASSERT("the file can be made", fp != NULL);
	written = fwrite(bytes, 1, size, fp);
	fclose(fp);
	ASSERT_EQUALS(size, written);
}

static size_t read_native_raw(const char *pathname, unsigned char *bytes, size_t capacity)
{
	FILE *fp = fopen(pathname, "rb");
	size_t count;

	if (fp == NULL)
	{
		return 0;
	}
	count = fread(bytes, 1, capacity, fp);
	fclose(fp);

	return count;
}

/* Put bytes in a file of the image as an M/L program, and fstat it. */
static void fstat_loadm(const unsigned char *bytes, u_int size, int ascii, int *status)
{
	decb_path_id path;
	u_int written = size;

	remove(DECB_DIR_DMK);
	ASSERT_EC(0, _decb_dskini_format(DECB_DIR_DMK, DISKIMAGE_DMK, 35, NULL, 1, 256, 0));
	ASSERT_EC(0, _decb_create(&path, DECB_DIR_DMK ",PROG.BIN", FAM_WRITE, 2, ascii));
	ASSERT_EC(0, _decb_write(path, (void *)bytes, &written));
	ASSERT_EQUALS(size, written);
	ASSERT_EC(0, _decb_close(path));
	*status = run_command_timed("../decb/decb fstat " DECB_DIR_DMK ",PROG.BIN", 10, dir_output, sizeof(dir_output));
	remove(DECB_DIR_DMK);
}

#define LOADM_BLOCKS \
	0x00, 0x00, 0x07, 0x0E, 0x00, 0x86, 0x01, 0x97, 0x00, 0x7E, 0x0E, 0x00, \
	0x00, 0x00, 0x02, 0x0F, 0x00, 0x12, 0x34, \
	0xFF, 0x00, 0x00, 0x0E, 0x00
#define LOADM_BLOCK_LINES \
	"  LOADM blocks       :\n" \
	"    Block 1          : start $0E00 (3584), length $0007 (7)\n" \
	"    Block 2          : start $0F00 (3840), length $0002 (2)\n" \
	"  Exec address       : $0E00 (3584)\n"
/* The table EDTASM wrote, assembling a program with /WS in MAME. */
#define SQUARES_SYMBOLS \
	0x01, 0x00, 0x8F, 0x00, 0x00, 0x96, 0x48, 0x45, 0x58, 0x54, 0x41, 0x42, \
	0x31, 0x00, 0x96, 0x4E, 0x49, 0x42, 0x42, 0x4C, 0x45, 0x30, 0x67, 0x96, \
	0x50, 0x53, 0x44, 0x4F, 0x4E, 0x45, 0x30, 0x56, 0x85, 0x43, 0x4C, 0x53, \
	0x4C, 0x50, 0x30, 0x3F, 0x84, 0x57, 0x41, 0x49, 0x54, 0x30, 0x33, 0x96, \
	0x44, 0x4F, 0x4E, 0x4D, 0x53, 0x47, 0x32, 0x14, 0x96, 0x50, 0x52, 0x54, \
	0x57, 0x52, 0x44, 0x30, 0x57, 0x96, 0x50, 0x52, 0x54, 0x48, 0x45, 0x58, \
	0x30, 0x5D, 0x84, 0x4C, 0x4F, 0x4F, 0x50, 0x30, 0x0A, 0x95, 0x43, 0x4F, \
	0x55, 0x4E, 0x54, 0x32, 0x20, 0x96, 0x50, 0x52, 0x54, 0x53, 0x54, 0x52, \
	0x30, 0x4C, 0x95, 0x54, 0x49, 0x54, 0x4C, 0x45, 0x32, 0x00, 0x93, 0x43, \
	0x4C, 0x53, 0x30, 0x3A, 0x85, 0x53, 0x54, 0x41, 0x52, 0x54, 0x30, 0x00, \
	0x86, 0x43, 0x55, 0x52, 0x50, 0x4F, 0x53, 0x00, 0x88, 0x86, 0x43, 0x48, \
	0x52, 0x4F, 0x55, 0x54, 0xA0, 0x02, 0x86, 0x50, 0x4F, 0x4C, 0x43, 0x41, \
	0x54, 0xA0, 0x00, 0x00 \

/* EDTASM's table for a program with two macros, each called with its
   arguments, and COUNT, which SET left undefined: SET never defines a symbol
   in DISK EDTASM+ 01.00.00, as it passes $02 where it needs $03 at $3986. */
#define MACTEST_SYMBOLS \
	0x01, 0x00, 0x66, 0x00, 0x00, 0x94, 0x46, 0x4C, 0x41, 0x47, 0x30, 0x39, \
	0x95, 0x44, 0x30, 0x30, 0x30, 0x31, 0x30, 0x1A, 0x85, 0x4C, 0x30, 0x30, \
	0x30, 0x31, 0x30, 0x10, 0x94, 0x4D, 0x53, 0x47, 0x32, 0x30, 0x2C, 0x95, \
	0x44, 0x30, 0x30, 0x30, 0x30, 0x30, 0x0D, 0x85, 0x4C, 0x30, 0x30, 0x30, \
	0x30, 0x30, 0x03, 0x94, 0x4D, 0x53, 0x47, 0x31, 0x30, 0x20, 0xA4, 0x4E, \
	0x41, 0x52, 0x47, 0x00, 0x02, 0x85, 0x53, 0x54, 0x41, 0x52, 0x54, 0x30, \
	0x00, 0x15, 0x43, 0x4F, 0x55, 0x4E, 0x54, 0x00, 0x00, 0x8D, 0x53, 0x54, \
	0x4F, 0x52, 0x45, 0x4B, 0x4B, 0x8D, 0x50, 0x52, 0x49, 0x4E, 0x54, 0x4A, \
	0xD7, 0x86, 0x43, 0x48, 0x52, 0x4F, 0x55, 0x54, 0xA0, 0x02, 0x00 \

/* EDTASM's table for a program that uses GONE but never defines it, and
   defines TWO as 1 and then 2. */
#define ERRTEST_SYMBOLS \
	0x01, 0x00, 0x16, 0x00, 0x00, 0xC3, 0x54, 0x57, 0x4F, 0x00, 0x01, 0x14, \
	0x47, 0x4F, 0x4E, 0x45, 0x00, 0x00, 0x85, 0x53, 0x54, 0x41, 0x52, 0x54, \
	0x31, 0x00, 0x00 \

/* EDTASM's table for CNT SET 5 and then CNT SET 6, with its SET corrected in
   memory. */
#define SETTEST_SYMBOLS \
	0x01, 0x00, 0x0F, 0x00, 0x00, 0xA3, 0x43, 0x4E, 0x54, 0x00, 0x06, 0x85, \
	0x53, 0x54, 0x41, 0x52, 0x54, 0x30, 0x00, 0x00

/* EDTASM's table for a program with an unknown opcode, NOPE, which it takes to
   be a macro, a macro DUP that is also a label, a macro LATER used before it is
   defined, and ST, which is never defined. */
#define BADMACRO_SYMBOLS \
	0x01, 0x00, 0x1B, 0x00, 0x00, 0x12, 0x53, 0x54, 0x00, 0x00, 0x1C, 0x4E, \
	0x4F, 0x50, 0x45, 0x00, 0x00, 0xCB, 0x44, 0x55, 0x50, 0x4A, 0x91, 0x1D, \
	0x4C, 0x41, 0x54, 0x45, 0x52, 0x00, 0x00, 0x00

/* EDTASM's table for a program with no symbols. */
#define EMPTY_SYMBOLS \
	0x01, 0x00, 0x01, 0x00, 0x00, 0x00

/* EDTASM's /WS symbol table: DONE = 4, used before it is defined, START =
   $0E00, and the zero that ends it. */
#define EDTASM_SYMBOLS \
	0x01, 0x00, 0x10, 0x00, 0x00, \
	0x94, 'D', 'O', 'N', 'E', 0x00, 0x04, \
	0x85, 'S', 'T', 'A', 'R', 'T', 0x0E, 0x00, \
	0x00

/* fstat lists a LOADM file's blocks, exec address and EDTASM symbols. */
void test_decb_command_fstat_loadm()
{
	static const unsigned char plain[] = { LOADM_BLOCKS };
	static const unsigned char symbols[] = { LOADM_BLOCKS, EDTASM_SYMBOLS };
	static const unsigned char symbols_extra[] = { LOADM_BLOCKS, EDTASM_SYMBOLS, 0x1A, 0x1A, 0x1A };
	static const unsigned char unprintable[] = { LOADM_BLOCKS, 0x01, 0x00, 0x08, 0x00, 0x00, 0x84, 'D', 0x01, 'N', 'E', 0x00, 0x04, 0x00 };
	static const unsigned char unended[] = { LOADM_BLOCKS, 0x01, 0x00, 0x08, 0x00, 0x00, 0x84, 'D', 'O', 'N', 'E', 0x00, 0x04 };
	static const unsigned char mactest[] = { LOADM_BLOCKS, MACTEST_SYMBOLS };
	static const unsigned char settest[] = { LOADM_BLOCKS, SETTEST_SYMBOLS };
	static const unsigned char badmacro[] = { LOADM_BLOCKS, BADMACRO_SYMBOLS };
	static const unsigned char empty[] = { LOADM_BLOCKS, EMPTY_SYMBOLS };
	static const unsigned char errtest[] = { LOADM_BLOCKS, ERRTEST_SYMBOLS };
	static const unsigned char no_length[] = { LOADM_BLOCKS, 0x01, 0x00, 0x02, 0x00, 0x00, 0x80, 0x00 };
	static const unsigned char wrong_length[] = { LOADM_BLOCKS, 0x01, 0x00, 0x09, 0x00, 0x00, 0x84, 'D', 'O', 'N', 'E', 0x00, 0x04, 0x00 };
	static const unsigned char squares[] = { LOADM_BLOCKS, SQUARES_SYMBOLS };
	static const unsigned char other_header[] = { LOADM_BLOCKS, 0x02, 0x00, 0x08, 0x00, 0x00, 0x84, 'D', 'O', 'N', 'E', 0x00, 0x04, 0x00 };
	static const unsigned char truncated[] = { 0x00, 0x00, 0x10, 0x0E, 0x00, 0x86, 0x01 };
	static const unsigned char unknown[] = { 0x00, 0x00, 0x01, 0x0E, 0x00, 0x39, 0x55, 0x00, 0x00, 0x00, 0x00 };
	static const unsigned char not_loadm[] = { 'T', 'E', 'X', 'T' };
	int status = -1;

	fstat_loadm(plain, sizeof(plain), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("the blocks and exec address are listed", strstr(dir_output, LOADM_BLOCK_LINES) != NULL);
	ASSERT("nothing follows the postamble", strstr(dir_output, "Extra bytes") == NULL && strstr(dir_output, "Symbol table") == NULL);

	fstat_loadm(symbols, sizeof(symbols), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("the symbols are listed", strstr(dir_output, LOADM_BLOCK_LINES
		"  Symbol table       : 2 symbols\n"
		"    DONE   $0004 (4)\n"
		"    START  $0E00 (3584)\n") != NULL);
	ASSERT("the table has no extra bytes", strstr(dir_output, "Extra bytes") == NULL);

	fstat_loadm(symbols_extra, sizeof(symbols_extra), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("bytes after the table are counted", strstr(dir_output, "    START  $0E00 (3584)\n  Extra bytes        : 3\n") != NULL);

	fstat_loadm(unprintable, sizeof(unprintable), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("an unprintable label is only counted", strstr(dir_output, LOADM_BLOCK_LINES "  Extra bytes        : 13\n") != NULL);
	ASSERT("and no symbol is listed", strstr(dir_output, "Symbol table") == NULL);

	fstat_loadm(unended, sizeof(unended), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("an unended table is only counted", strstr(dir_output, "  Extra bytes        : 12\n") != NULL);
	fstat_loadm(mactest, sizeof(mactest), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("macros, NARG and an undefined symbol are noted", strstr(dir_output, "  Symbol table       : 13 symbols\n"
		"    FLAG   $3039 (12345)\n"
		"    D0001  $301A (12314)\n"
		"    L0001  $3010 (12304)\n"
		"    MSG2   $302C (12332)\n"
		"    D0000  $300D (12301)\n"
		"    L0000  $3003 (12291)\n"
		"    MSG1   $3020 (12320)\n"
		"    NARG   $0002 (2) redefinable\n"
		"    START  $3000 (12288)\n"
		"    COUNT  $0000 (0) undefined\n"
		"    STORE  macro\n"
		"    PRINT  macro\n"
		"    CHROUT $A002 (40962)\n") != NULL);
	fstat_loadm(settest, sizeof(settest), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("a symbol from SET is redefinable", strstr(dir_output, "  Symbol table       : 2 symbols\n"
		"    CNT    $0006 (6) redefinable\n"
		"    START  $3000 (12288)\n") != NULL);
	fstat_loadm(badmacro, sizeof(badmacro), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("macros have no value, defined or not", strstr(dir_output, "  Symbol table       : 4 symbols\n"
		"    ST     $0000 (0) undefined\n"
		"    NOPE   macro undefined\n"
		"    DUP    macro multiply defined\n"
		"    LATER  macro undefined\n") != NULL);
	fstat_loadm(empty, sizeof(empty), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("an empty table has no symbols", strstr(dir_output, LOADM_BLOCK_LINES "  Symbol table       : 0 symbols\n") != NULL);
	ASSERT("and no extra bytes", strstr(dir_output, "Extra bytes") == NULL);
	fstat_loadm(errtest, sizeof(errtest), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("a symbol defined twice is noted", strstr(dir_output, "  Symbol table       : 3 symbols\n"
		"    TWO    $0001 (1) multiply defined\n"
		"    GONE   $0000 (0) undefined\n"
		"    START  $3100 (12544)\n") != NULL);
	fstat_loadm(no_length, sizeof(no_length), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("an entry with no name is only counted", strstr(dir_output, "  Extra bytes        : 7\n") != NULL);
	fstat_loadm(wrong_length, sizeof(wrong_length), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("a table its header's length disagrees with is only counted", strstr(dir_output, "  Extra bytes        : 13\n") != NULL);
	fstat_loadm(squares, sizeof(squares), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("EDTASM's own table is listed", strstr(dir_output, "  Symbol table       : 17 symbols\n"
		"    HEXTAB $3100 (12544)\n") != NULL);
	ASSERT("a symbol past the strings", strstr(dir_output, "    DONMSG $3214 (12820)\n") != NULL);
	ASSERT("its last symbol too", strstr(dir_output, "    POLCAT $A000 (40960)\n") != NULL);
	ASSERT("and nothing is left over", strstr(dir_output, "Extra bytes") == NULL);
	fstat_loadm(other_header, sizeof(other_header), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("another header is only counted", strstr(dir_output, "  Extra bytes        : 13\n") != NULL);

	fstat_loadm(truncated, sizeof(truncated), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("a short block is reported", strstr(dir_output,
		"    Block 1          : start $0E00 (3584), length $0010 (16)\n"
		"  Truncated at       : $0000 (0)\n") != NULL);
	fstat_loadm(unknown, sizeof(unknown), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("an unknown block type is reported", strstr(dir_output, "  Unknown block type : $55 at $0006 (6)\n") != NULL);
	ASSERT("and no exec address", strstr(dir_output, "Exec address") == NULL);

	fstat_loadm(not_loadm, sizeof(not_loadm), 0, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("another M/L file has no blocks", strstr(dir_output, "  LOADM blocks       : None\n") != NULL);
	fstat_loadm(plain, sizeof(plain), 255, &status);
	ASSERT_EQUALS(0, status);
	ASSERT("an ASCII file is not read as LOADM", strstr(dir_output, "LOADM") == NULL);
}

#define BINBUST_IN		"test_binbust_in.bin"
#define BINBUST_OUT		"test_binbust_out.bin"
#define BINBUST_COMMAND		"../decb/decb binbust " BINBUST_IN " " BINBUST_OUT

/* Run binbust on bytes, leaving its output file in result. */
static int binbust_bytes(const unsigned char *bytes, size_t size, unsigned char *result, size_t capacity, size_t *count)
{
	int status;

	remove(BINBUST_OUT);
	write_native_raw(BINBUST_IN, bytes, size);
	status = run_command_timed(BINBUST_COMMAND, 10, dir_output, sizeof(dir_output));
	*count = read_native_raw(BINBUST_OUT, result, capacity);
	remove(BINBUST_IN);
	remove(BINBUST_OUT);

	return status;
}

/* binbust keeps the data of each block and drops the ambles around it,
   empty blocks included. */
void test_decb_command_binbust()
{
	const unsigned char program[] = {
		0x00, 0x00, 0x03, 0x40, 0x00, 'A', 'B', 'C',
		0x00, 0x00, 0x00, 0x50, 0x00,
		0x00, 0x00, 0x02, 0x60, 0x00, 'D', 'E',
		0xff, 0x00, 0x00, 0x40, 0x00
	};
	unsigned char result[64];
	size_t count;
	int status;

	status = binbust_bytes(program, sizeof(program), result, sizeof(result), &count);
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(5, count);
	ASSERT_MEM_EQUALS("ABCDE", result, 5);
	ASSERT_STRING_EQUALS("", dir_output);

	/* It also writes into a disk image. */
	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, _decb_dskini(DECB_DIR_IMAGE, 35, NULL, 1, 256, 0));
	write_native_raw(BINBUST_IN, program, sizeof(program));
	status = run_command_timed("../decb/decb binbust " BINBUST_IN " " DECB_DIR_IMAGE ",BUST.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../decb/decb copy " DECB_DIR_IMAGE ",BUST.BIN " BINBUST_OUT, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	count = read_native_raw(BINBUST_OUT, result, sizeof(result));
	ASSERT_EQUALS(5, count);
	ASSERT_MEM_EQUALS("ABCDE", result, 5);
	remove(BINBUST_IN);
	remove(BINBUST_OUT);
	remove(DECB_DIR_IMAGE);
}

/* binbust warns about an end record with a length, and fails on an unknown
   block type or a file cut short, keeping the data it got before. */
void test_decb_command_binbust_errors()
{
	const unsigned char long_end[] = {
		0x00, 0x00, 0x01, 0x40, 0x00, 'Z',
		0xff, 0x00, 0x05, 0x40, 0x00
	};
	const unsigned char unknown_type[] = {
		0x00, 0x00, 0x01, 0x40, 0x00, 'Z',
		0x55, 0x00, 0x00, 0x00, 0x00
	};
	const unsigned char no_end[] = {
		0x00, 0x00, 0x01, 0x40, 0x00, 'Z'
	};
	const unsigned char short_header[] = {
		0x00, 0x00, 0x01, 0x40, 0x00, 'Z',
		0xff, 0x00
	};
	const unsigned char short_block[] = {
		0x00, 0x00, 0x01, 0x40, 0x00, 'Z',
		0x00, 0x00, 0x04, 0x40, 0x01, 'Y'
	};
	unsigned char result[64];
	size_t count;
	int status;

	status = binbust_bytes(long_end, sizeof(long_end), result, sizeof(result), &count);
	ASSERT_EQUALS(0, status);
	ASSERT("it warns about the end record", strstr(dir_output, "Malformed end record") != NULL);
	ASSERT_EQUALS(1, count);
	ASSERT_EQUALS('Z', result[0]);

	status = binbust_bytes(unknown_type, sizeof(unknown_type), result, sizeof(result), &count);
	ASSERT_EQUALS(EOS_IC, status);
	ASSERT("it names the block type", strstr(dir_output, "Unknown block type $55") != NULL);
	ASSERT_EQUALS(1, count);

	status = binbust_bytes(no_end, sizeof(no_end), result, sizeof(result), &count);
	ASSERT_EQUALS(EOS_EOF, status);
	ASSERT("it reports the missing end", strstr(dir_output, "Unexpected EOF") != NULL);
	ASSERT_EQUALS(1, count);

	status = binbust_bytes(short_header, sizeof(short_header), result, sizeof(result), &count);
	ASSERT_EQUALS(EOS_EOF, status);
	ASSERT("it reports the cut header", strstr(dir_output, "Unexpected EOF") != NULL);
	ASSERT_EQUALS(1, count);

	status = binbust_bytes(short_block, sizeof(short_block), result, sizeof(result), &count);
	ASSERT_EQUALS(EOS_EOF, status);
	ASSERT("it reports the cut block", strstr(dir_output, "Unexpected EOF in data block") != NULL);
	ASSERT_EQUALS(1, count);
}

/* binbust refuses options it doesn't know, a missing input, and shows its
   help for the wrong number of names. */
void test_decb_command_binbust_arguments()
{
	int status;

	remove(BINBUST_IN);
	remove(BINBUST_OUT);
	status = run_command_timed("../decb/decb binbust -x " BINBUST_IN " " BINBUST_OUT, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	status = run_command_timed("../decb/decb binbust " BINBUST_IN, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("it shows its help", strstr(dir_output, "Syntax: binbust") != NULL);
	status = run_command_timed(BINBUST_COMMAND, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT("it names the missing input", strstr(dir_output, "opening '" BINBUST_IN "'") != NULL);
	ASSERT("no output is made", read_native_raw(BINBUST_OUT, (unsigned char *) dir_output, 1) == 0);
}

/* list -s writes a binary's blocks as S1 records of at most 32 bytes, then
   its exec address as an S9 record. */
void test_decb_command_list_srec()
{
	unsigned char program[5 + 33 + 5];
	int i;
	int status;

	program[0] = 0x00;
	program[1] = 0x00;
	program[2] = 33;
	program[3] = 0x40;
	program[4] = 0x00;
	for (i = 0; i < 33; i++)
	{
		program[5 + i] = i;
	}
	program[38] = 0xff;
	program[39] = 0x00;
	program[40] = 0x00;
	program[41] = 0x40;
	program[42] = 0x05;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, _decb_dskini(DECB_DIR_IMAGE, 35, NULL, 1, 256, 0));
	write_native_raw(DECB_DIR_NATIVE, program, sizeof(program));
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",PROG.BIN > /dev/null 2>&1"));
	status = run_command_timed("../decb/decb list -s " DECB_DIR_IMAGE ",PROG.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS("S1234000000102030405060708090A0B0C0D0E0F101112131415161718191A1B1C1D1E1FAC\n"
			  "S1044020207B\n"
			  "S9034005B7\n", dir_output);
	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* list -t shows a tokenized program as text, and fails on one whose length
   is longer than the file. */
void test_decb_command_list_tokens()
{
	const char program[] = "10 PRINT \"TEST\"\n20 GOTO 10\n";
	const unsigned char too_long[] = {0xff, 0x10, 0x00, 0x00, 0x00};
	int status;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, _decb_dskini(DECB_DIR_IMAGE, 35, NULL, 1, 256, 0));
	write_native_raw(DECB_DIR_NATIVE, (const unsigned char *) program, sizeof(program) - 1);
	ASSERT_EC(0, system("../decb/decb copy -t " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",PROG.BAS > /dev/null 2>&1"));

	/* Without -t the tokens come out as they are. */
	status = run_command_timed("../decb/decb list " DECB_DIR_IMAGE ",PROG.BAS", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the tokens are not text", strstr(dir_output, "PRINT") == NULL);

	status = run_command_timed("../decb/decb list -t " DECB_DIR_IMAGE ",PROG.BAS", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS(program, dir_output);

	write_native_raw(DECB_DIR_NATIVE, too_long, sizeof(too_long));
	ASSERT_EC(0, system("../decb/decb copy -0b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",BAD.BAS > /dev/null 2>&1"));
	status = run_command_timed("../decb/decb list -t " DECB_DIR_IMAGE ",BAD.BAS", 10, dir_output, sizeof(dir_output));
	/* EOS_SN is 257, and an exit status keeps only its low byte. */
	ASSERT_EQUALS(EOS_SN & 0xff, status);

	status = run_command_timed("../decb/decb list -z " DECB_DIR_IMAGE ",PROG.BAS", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

/* attr sets the file and data types it is given, keeps the others, and
   shows what the entry holds afterwards. */
void test_decb_command_attr_sets()
{
	struct
	{
		const char *options;
		int file_type;
		int data_type;
		const char *shown;
	} cases[] = {
		{"-0", 0, 0, "File type:  BASIC program (0)\nData type:  Binary (0)\n\n"},
		{"-1a", 1, 255, "File type:  BASIC data file (1)\nData type:  ASCII (255)\n\n"},
		{"-2 -b", 2, 0, "File type:  Machine-language program (2)\nData type:  Binary (0)\n\n"},
		{"-3", 3, 0, "File type:  Text editor file (3)\nData type:  Binary (0)\n\n"},
		{"-a", 3, 255, "File type:  Text editor file (3)\nData type:  ASCII (255)\n\n"},
		{"-b2", 2, 0, "File type:  Machine-language program (2)\nData type:  Binary (0)\n\n"},
	};
	decb_path_id path;
	decb_file_stat statbuf;
	char command[256];
	size_t i;
	int status;
	int length;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, _decb_dskini(DECB_DIR_IMAGE, 35, NULL, 1, 256, 0));
	ASSERT_EC(0, _decb_create(&path, DECB_DIR_IMAGE ",KEEP.BIN", FAM_WRITE, 2, 0));
	ASSERT_EC(0, _decb_close(path));

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
	{
		length = snprintf(command, sizeof(command), "../decb/decb attr %s " DECB_DIR_IMAGE ",KEEP.BIN", cases[i].options);
		ASSERT("the command fits", length > 0 && length < (int) sizeof(command));
		status = run_command_timed(command, 10, dir_output, sizeof(dir_output));
		ASSERT_EQUALS(0, status);
		ASSERT_STRING_EQUALS(cases[i].shown, dir_output);
		ASSERT_EC(0, _decb_gs_fd_pathlist(DECB_DIR_IMAGE ",KEEP.BIN", &statbuf));
		ASSERT_EQUALS(cases[i].file_type, statbuf.file_type);
		ASSERT_EQUALS(cases[i].data_type, statbuf.data_type);
	}

	/* Without options it only shows them. */
	status = run_command_timed("../decb/decb attr " DECB_DIR_IMAGE ",KEEP.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS(cases[5].shown, dir_output);

	/* Types Disk BASIC doesn't define are shown as unknown. */
	ASSERT_EC(0, _decb_open(&path, DECB_DIR_IMAGE ",KEEP.BIN", FAM_WRITE));
	ASSERT_EC(0, _decb_gs_fd(path, &statbuf));
	statbuf.file_type = 7;
	statbuf.data_type = 1;
	ASSERT_EC(0, _decb_ss_fd(path, &statbuf));
	ASSERT_EC(0, _decb_close(path));
	status = run_command_timed("../decb/decb attr " DECB_DIR_IMAGE ",KEEP.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS("File type:  ??? (7)\nData type:  ??? (1)\n\n", dir_output);
	remove(DECB_DIR_IMAGE);
}

/* attr given only options shows its help instead of doing nothing, and
   refuses an option it doesn't know. */
void test_decb_command_attr_options_only()
{
	int status;

	status = run_command_timed("../decb/decb attr -a", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("it shows its help", strstr(dir_output, "Syntax: attr") != NULL);
	status = run_command_timed("../decb/decb attr -z " DECB_DIR_IMAGE ",KEEP.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
}

/* Read a whole file, native or in an image; -1 if it can't be opened. */
static long read_coco_file(char *pathlist, unsigned char *bytes, u_int capacity)
{
	coco_path_id path;
	u_int size = capacity;
	error_code ec;

	if (_coco_open(&path, pathlist, FAM_READ) != 0)
	{
		return -1;
	}
	ec = _coco_read(path, bytes, &size);
	_coco_close(path);
	if (ec != 0 && ec != EOS_EOF)
	{
		return -1;
	}

	return size;
}

#define COPY_IMAGE	"test_copy_many.dsk"
#define COPY_HDB	"test_copy_many_hdb.dsk"

/* Several sources go into an image, an HDB-DOS drive or a host folder. */
void test_decb_command_copy_many()
{
	unsigned char bytes[64];
	int status;

	remove(COPY_IMAGE);
	remove(COPY_HDB);
	ASSERT_EC(0, _decb_dskini(COPY_IMAGE, 35, NULL, 1, 256, 0));
	write_native_raw("tca.txt", (const unsigned char *)"one", 3);
	write_native_raw("tcb.txt", (const unsigned char *)"two!", 4);

	/* Into an image. */
	status = run_command_timed("../decb/decb copy tca.txt tcb.txt " COPY_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(3, read_coco_file(COPY_IMAGE ",TCA.TXT", bytes, sizeof(bytes)));
	ASSERT_MEM_EQUALS("one", bytes, 3);
	ASSERT_EQUALS(4, read_coco_file(COPY_IMAGE ",TCB.TXT", bytes, sizeof(bytes)));
	ASSERT_MEM_EQUALS("two!", bytes, 4);

	/* Into the second drive of an HDB-DOS image, and only there. */
	status = run_command_timed("../decb/decb dskini -h2 " COPY_HDB, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../decb/decb copy tca.txt tcb.txt " COPY_HDB ",:1", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(3, read_coco_file(COPY_HDB ",TCA.TXT:1", bytes, sizeof(bytes)));
	ASSERT_EQUALS(4, read_coco_file(COPY_HDB ",TCB.TXT:1", bytes, sizeof(bytes)));
	ASSERT_EQUALS(-1, read_coco_file(COPY_HDB ",TCA.TXT:0", bytes, sizeof(bytes)));

	/* Out of an image into a host folder. */
	status = system("rm -rf test_copy_dir && mkdir test_copy_dir");
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../decb/decb copy " COPY_IMAGE ",TCA.TXT " COPY_IMAGE ",TCB.TXT test_copy_dir", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(3, read_coco_file("test_copy_dir/TCA.TXT", bytes, sizeof(bytes)));
	ASSERT_EQUALS(4, read_coco_file("test_copy_dir/TCB.TXT", bytes, sizeof(bytes)));

	/* Two sources and a target that isn't a folder is an error. */
	status = run_command_timed("../decb/decb copy tca.txt tcb.txt " COPY_IMAGE ",ONE.TXT", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("it says why", strstr(dir_output, "two or more sources requires target to be a directory") != NULL);
	ASSERT_EQUALS(-1, read_coco_file(COPY_IMAGE ",ONE.TXT", bytes, sizeof(bytes)));

	status = system("rm -rf test_copy_dir");
	ASSERT_EQUALS(0, status);
	remove("tca.txt");
	remove("tcb.txt");
	remove(COPY_HDB);
	remove(COPY_IMAGE);
}

/* A target name too long for the copy's buffer is refused, not overrun. */
void test_decb_command_copy_long_target()
{
	char name[241];
	char command[600];
	int length, status;

	remove(COPY_IMAGE);
	ASSERT_EC(0, _decb_dskini(COPY_IMAGE, 35, NULL, 1, 256, 0));
	/* The name is checked before the file is opened, so it needn't exist,
	   which Windows wouldn't allow with a name this long. */
	memset(name, 'n', sizeof(name) - 1);
	name[sizeof(name) - 1] = '\0';
	write_native_raw("tca.txt", (const unsigned char *)"one", 3);

	/* Into an image, and into an HDB-DOS drive of one. */
	length = snprintf(command, sizeof(command), "../decb/decb copy tca.txt %s " COPY_IMAGE ",", name);
	ASSERT("the command fits", length > 0 && (size_t)length < sizeof(command));
	status = run_command_timed(command, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);
	ASSERT("it says which", strstr(dir_output, "is too long") != NULL);
	length = snprintf(command, sizeof(command), "../decb/decb copy tca.txt %s " COPY_IMAGE ",:0", name);
	ASSERT("the command fits", length > 0 && (size_t)length < sizeof(command));
	status = run_command_timed(command, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_BPNAM, status);

	remove("tca.txt");
	remove(COPY_IMAGE);
}

/* -l turns a CoCo file's carriage returns into the host's line ends. */
void test_decb_command_copy_eol_to_native()
{
	unsigned char bytes[64];
	int status;

	remove(COPY_IMAGE);
	remove("test_copy_eol_out.txt");
	ASSERT_EC(0, _decb_dskini(COPY_IMAGE, 35, NULL, 1, 256, 0));
	write_native_raw("tca.txt", (const unsigned char *)"ONE\nTWO\n", 8);
	status = run_command_timed("../decb/decb copy -l tca.txt " COPY_IMAGE ",LINES.TXT", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(8, read_coco_file(COPY_IMAGE ",LINES.TXT", bytes, sizeof(bytes)));
	ASSERT_MEM_EQUALS("ONE\rTWO\r", bytes, 8);
	status = run_command_timed("../decb/decb copy -l " COPY_IMAGE ",LINES.TXT test_copy_eol_out.txt", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
#ifdef _WIN32
	ASSERT_EQUALS(10, read_coco_file("test_copy_eol_out.txt", bytes, sizeof(bytes)));
	ASSERT_MEM_EQUALS("ONE\r\nTWO\r\n", bytes, 10);
#else
	ASSERT_EQUALS(8, read_coco_file("test_copy_eol_out.txt", bytes, sizeof(bytes)));
	ASSERT_MEM_EQUALS("ONE\nTWO\n", bytes, 8);
#endif

	remove("test_copy_eol_out.txt");
	remove("tca.txt");
	remove(COPY_IMAGE);
}

/* -c joins a program's blocks; what isn't a program is refused, and
   leaves nothing behind. */
void test_decb_command_copy_concat()
{
	const unsigned char program[] = {
		0x00, 0x00, 0x02, 0x30, 0x00, 0x11, 0x22,
		0x00, 0x00, 0x01, 0x30, 0x02, 0x33,
		0xff, 0x00, 0x00, 0x30, 0x00
	};
	const unsigned char joined[] = {
		0x00, 0x00, 0x03, 0x30, 0x00, 0x11, 0x22, 0x33,
		0xff, 0x00, 0x00, 0x30, 0x00
	};
	const unsigned char *bad[] = {
		(const unsigned char *)"\x00\x00\x09\x30\x00\x11\xff\x00\x00\x30\x00",	/* block longer than the file */
		(const unsigned char *)"\x00\x00\x01\x30\x00\x11",			/* no postamble */
		(const unsigned char *)"\x00\x00\x01\x30\x00\x11\xff\x00",		/* short postamble */
		(const unsigned char *)"Hello"						/* not a program */
	};
	const size_t bad_size[] = { 11, 6, 8, 5 };
	unsigned char bytes[64];
	size_t i;
	int status;

	remove(COPY_IMAGE);
	ASSERT_EC(0, _decb_dskini(COPY_IMAGE, 35, NULL, 1, 256, 0));
	write_native_raw("test_copy_prog.bin", program, sizeof(program));
	status = run_command_timed("../decb/decb copy -2b -c test_copy_prog.bin " COPY_IMAGE ",PROG.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_EQUALS(sizeof(joined), read_coco_file(COPY_IMAGE ",PROG.BIN", bytes, sizeof(bytes)));
	ASSERT_MEM_EQUALS(joined, bytes, sizeof(joined));

	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
	{
		write_native_raw("test_copy_prog.bin", bad[i], bad_size[i]);
		status = run_command_timed("../decb/decb copy -2b -c test_copy_prog.bin " COPY_IMAGE ",BAD.BIN", 10, dir_output, sizeof(dir_output));
		ASSERT_EQUALS(EOS_IA, status);
		ASSERT_EQUALS(-1, read_coco_file(COPY_IMAGE ",BAD.BIN", bytes, sizeof(bytes)));
	}

	remove("test_copy_prog.bin");
	remove(COPY_IMAGE);
}

/* A BASIC program that won't tokenize is an error, and leaves no file. */
void test_decb_command_copy_token_error()
{
	unsigned char bytes[64];
	int status;

	remove(COPY_IMAGE);
	ASSERT_EC(0, _decb_dskini(COPY_IMAGE, 35, NULL, 1, 256, 0));
	write_native_raw("tca.txt", (const unsigned char *)"64000 PRINT 1\n", 14);
	status = run_command_timed("../decb/decb copy -t tca.txt " COPY_IMAGE ",BAD.BAS", 10, dir_output, sizeof(dir_output));
	/* EOS_SN is 257, past what an exit status holds. */
	ASSERT_EQUALS(1, status);
	ASSERT("it gives the error", strstr(dir_output, "Error: 257") != NULL);
	ASSERT_EQUALS(-1, read_coco_file(COPY_IMAGE ",BAD.BAS", bytes, sizeof(bytes)));

	remove("tca.txt");
	remove(COPY_IMAGE);
}

/* A file too big for the disk is an error, and its granules are given back. */
void test_decb_command_copy_disk_full()
{
	unsigned char bytes[64];
	int status;
	char *free_before;

	remove(COPY_IMAGE);
	ASSERT_EC(0, _decb_dskini(COPY_IMAGE, 35, NULL, 1, 256, 0));
	status = run_command_timed("../decb/decb free " COPY_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	free_before = strdup(dir_output);
	write_native_bytes("test_copy_big.bin", 200000);
	status = run_command_timed("../decb/decb copy test_copy_big.bin " COPY_IMAGE ",BIG.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_DF, status);
	ASSERT_EQUALS(-1, read_coco_file(COPY_IMAGE ",BIG.BIN", bytes, sizeof(bytes)));
	status = run_command_timed("../decb/decb free " COPY_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS(free_before, dir_output);
	free(free_before);

	remove("test_copy_big.bin");
	remove(COPY_IMAGE);
}

#define REVEAL_DMK	"test_reveal_bytes.dmk"
#define REVEAL_SDF	"test_reveal_bytes.sdf"
#define REVEAL_DSK	"test_reveal_fs.dsk"
#define REVEAL_FAT	(307 * 256L)

/* Run reveal, and check its status and that it says something. */
static void reveal_says(const char *arguments, int expected, const char *text)
{
	char command[512];
	static char output[4096];
	int length, status;

	length = snprintf(command, sizeof(command), "../decb/decb reveal %s", arguments);
	ASSERT("the command fits", length > 0 && (size_t)length < sizeof(command));
	status = run_command_timed(command, 10, output, sizeof(output));
	test_text_output(output);
	if (status != expected || strstr(output, text) == NULL)
	{
		fprintf(stderr, "reveal %s said:\n%s", arguments, output);
	}
	ASSERT_EQUALS(expected, status);
	ASSERT(text, strstr(output, text) != NULL);
}

/* Every kind of byte in a DMK or SDF image is named. */
void test_decb_reveal_container_bytes()
{
	remove(REVEAL_DMK);
	remove(REVEAL_SDF);
	ASSERT_EC(0, _decb_dskini_format(REVEAL_DMK, DISKIMAGE_DMK, 35, NULL, 1, 256, 0));
	ASSERT_EC(0, _decb_dskini_format(REVEAL_SDF, DISKIMAGE_SDF, 35, NULL, 1, 256, 0));

	/* A DMK track: header, gap, ID field, gap, data mark, data, CRC. */
	reveal_says("-b " REVEAL_DMK " 0", 0, "Byte 0 is in the image header (byte 0 of 16).");
	reveal_says("-b " REVEAL_DMK " 100", 0, "Byte 100 is in the track header / sector pointer table for cylinder 0, side 0 (byte 84 of 128).");
	reveal_says("-b " REVEAL_DMK " 150", 0, "Byte 150 is in inter-sector data, and 37 bytes before sector 1's ID field (cylinder 0, side 0).");
	reveal_says("-b " REVEAL_DMK " 186", 0, "and 1 byte before sector 1's ID field");
	reveal_says("-b " REVEAL_DMK " 190", 0, "Byte 190 is byte 3 of sector 1's ID field (cylinder 0, side 0).");
	reveal_says("-b " REVEAL_DMK " 194", 0, "Byte 194 is in inter-sector data, 1 byte after the last byte of sector 1's ID field (cylinder 0, side 0), and 37 bytes before sector 1's data address mark (cylinder 0, side 0).");
	reveal_says("-b " REVEAL_DMK " 231", 0, "Byte 231 is byte 0 of sector 1's data address mark (cylinder 0, side 0).");
	reveal_says("-b " REVEAL_DMK " 232", 0, "Byte 232 is byte 0 of sector 1's data field (cylinder 0, side 0).\nExamining LSN 0, byte 0 (track 0, sector 1)");
	reveal_says("-b " REVEAL_DMK " 489", 0, "Byte 489 is byte 1 of sector 1's data CRC (cylinder 0, side 0).");
	reveal_says("-b " REVEAL_DMK " 490", 0, "1 byte after the last byte of sector 1's data CRC (cylinder 0, side 0), and 35 bytes before sector 12's ID field");

	/* A sector whose ID is damaged isn't one the filesystem reads. */
	poke_bytes(REVEAL_DMK, 190, 0x0C, 1);
	reveal_says("-b " REVEAL_DMK " 300", 0, "This sector is not a logical sector used by filesystem reads.");

	/* SDF has a bigger header and track table. */
	reveal_says("-b " REVEAL_SDF " 300", 0, "Byte 300 is in the image header (byte 300 of 512).");
	reveal_says("-b " REVEAL_SDF " 600", 0, "Byte 600 is in the track header / sector pointer table for cylinder 0, side 0 (byte 88 of 256).");
	reveal_says("-b " REVEAL_SDF " 1000", 0, "Examining LSN 0, byte 144 (track 0, sector 1)");

	remove(REVEAL_DMK);
	remove(REVEAL_SDF);
}

/* FAT entries, directory fields and file granules are explained. */
void test_decb_reveal_filesystem()
{
	decb_path_id path;
	unsigned char data[3000];
	u_int size = sizeof(data);
	unsigned int first, second;
	char arguments[128], expected[256];
	int length;

	remove(REVEAL_DSK);
	ASSERT_EC(0, _decb_dskini(REVEAL_DSK, 35, NULL, 1, 256, 0));
	memset(data, 'x', sizeof(data));
	ASSERT_EC(0, _decb_create(&path, REVEAL_DSK ",SMALL.TXT", FAM_WRITE, 3, 0xff));
	size = 5;
	ASSERT_EC(0, _decb_write(path, data, &size));
	ASSERT_EC(0, _decb_close(path));
	ASSERT_EC(0, _decb_create(&path, REVEAL_DSK ",BIG.BIN", FAM_WRITE, 2, 0));
	size = sizeof(data);
	ASSERT_EC(0, _decb_write(path, data, &size));
	first = path->dir_entry.first_granule;
	second = path->FAT[first];
	ASSERT_EC(0, _decb_close(path));
	ASSERT_EC(0, _decb_create(&path, REVEAL_DSK ",GONE.TXT", FAM_WRITE, 3, 0xff));
	ASSERT_EC(0, _decb_close(path));
	ASSERT_EC(0, _decb_kill(REVEAL_DSK ",GONE.TXT"));

	/* The FAT. */
	reveal_says(REVEAL_DSK " 307:34", 0, "This is the FAT entry for granule 34 ($C1): last granule, with 1 sector used.");
	length = snprintf(arguments, sizeof(arguments), REVEAL_DSK " 307:%u", first);
	ASSERT("the arguments fit", length > 0 && (size_t)length < sizeof(arguments));
	length = snprintf(expected, sizeof(expected), "next granule is %u.", second);
	ASSERT("the text fits", length > 0 && (size_t)length < sizeof(expected));
	reveal_says(arguments, 0, expected);
	reveal_says(REVEAL_DSK " 307:0", 0, "This is the FAT entry for granule 0 ($FF): UNALLOCATED (free space).");
	poke_bytes(REVEAL_DSK, REVEAL_FAT + 1, 0xD0, 1);
	reveal_says(REVEAL_DSK " 307:1", 0, "($D0): invalid granule link.");
	poke_bytes(REVEAL_DSK, REVEAL_FAT + 1, 0xFF, 1);
	reveal_says(REVEAL_DSK " 307:68", 0, "This is reserved space after the FAT.");

	/* The directory. */
	reveal_says(REVEAL_DSK " 308:0", 0, "This is byte 0 of directory entry 1 (SMALL.TXT): filename.");
	reveal_says(REVEAL_DSK " 308:9", 0, "(SMALL.TXT): extension.");
	reveal_says(REVEAL_DSK " 308:11", 0, "(SMALL.TXT): file type.");
	reveal_says(REVEAL_DSK " 308:12", 0, "(SMALL.TXT): ASCII/binary flag.");
	reveal_says(REVEAL_DSK " 308:15", 0, "(SMALL.TXT): last sector byte count.");
	reveal_says(REVEAL_DSK " 308:16", 0, "(SMALL.TXT): Color TDECB file status.");
	reveal_says(REVEAL_DSK " 308:18", 0, "(SMALL.TXT): logical record size.");
	reveal_says(REVEAL_DSK " 308:19", 0, "(SMALL.TXT): record terminator.");
	reveal_says(REVEAL_DSK " 308:31", 0, "(SMALL.TXT): reserved space.");
	reveal_says(REVEAL_DSK " 308:32", 0, "This is byte 0 of directory entry 2 (BIG.BIN): filename.");
	reveal_says(REVEAL_DSK " 308:64", 0, "This is byte 0 of directory entry 3 (deleted/free): filename.");
	reveal_says(REVEAL_DSK " 308:96", 0, "This is byte 0 of directory entry 4 (unused): filename.");
	reveal_says(REVEAL_DSK " 316:255", 0, "This is byte 31 of directory entry 72 (unused): reserved space.");
	reveal_says(REVEAL_DSK " 306:0", 0, "This is reserved space on the directory track.");
	reveal_says(REVEAL_DSK " 317:0", 0, "This is reserved space on the directory track.");

	/* A file's second granule, and what's past its end. */
	length = snprintf(arguments, sizeof(arguments), REVEAL_DSK " %u:10",
			  second * 9 + (second > 33 ? 18 : 0));
	ASSERT("the arguments fit", length > 0 && (size_t)length < sizeof(arguments));
	length = snprintf(expected, sizeof(expected),
			  "This is byte 10 of granule %u, owned by file \"BIG.BIN\" (file byte 2314).", second);
	ASSERT("the text fits", length > 0 && (size_t)length < sizeof(expected));
	reveal_says(arguments, 0, expected);
	length = snprintf(arguments, sizeof(arguments), REVEAL_DSK " %u:200",
			  second * 9 + (second > 33 ? 18 : 0) + 2);
	ASSERT("the arguments fit", length > 0 && (size_t)length < sizeof(arguments));
	reveal_says(arguments, 0, "This is unused allocation space past the end of the file.");

	/* A chain that runs into a free granule is called corrupt. */
	poke_bytes(REVEAL_DSK, REVEAL_FAT + second, 0xFF, 1);
	length = snprintf(arguments, sizeof(arguments), REVEAL_DSK " %u:0",
			  second * 9 + (second > 33 ? 18 : 0));
	ASSERT("the arguments fit", length > 0 && (size_t)length < sizeof(arguments));
	reveal_says(arguments, 0, "The file's granule chain is corrupt.");

	remove(REVEAL_DSK);
}

/* Bytes and sectors reveal can't explain, and arguments it can't use. */
void test_decb_reveal_errors()
{
	int status;

	remove(REVEAL_DSK);

	/* Past the 68 granules of a 40 track disk. */
	ASSERT_EC(0, _decb_dskini(REVEAL_DSK, 40, NULL, 1, 256, 0));
	reveal_says(REVEAL_DSK " 650:0", 0, "This is outside the configured 68-granule filesystem.");
	reveal_says(REVEAL_DSK " 720:0", 0, "This sector is missing, unreadable, or past the physical end (error 241).");
	remove(REVEAL_DSK);

	/* A second HDB-DOS drive: a byte of the first isn't in it. */
	ASSERT_EC(0, _decb_dskini(REVEAL_DSK, 35, NULL, 2, 256, 0));
	reveal_says("-b " REVEAL_DSK ",:1 100", 0, "This sector data is outside the selected Disk BASIC geometry.");
	reveal_says("-b " REVEAL_DSK ",:1 161290", 0, "Examining LSN 0, byte 10 (track 0, sector 1)");
	remove(REVEAL_DSK);

	/* An image cut short before its FAT. */
	ASSERT_EC(0, _decb_dskini(REVEAL_DSK, 35, NULL, 1, 256, 0));
	status = truncate(REVEAL_DSK, REVEAL_FAT);
	ASSERT_EQUALS(0, status);
	reveal_says(REVEAL_DSK " 0:0", 0, "Granule 0 cannot be classified: the FAT is unreadable (error 241).");
	reveal_says(REVEAL_DSK " 308:0", 0, "This sector is missing, unreadable, or past the physical end (error 241).");

	/* Arguments. */
	reveal_says(REVEAL_DSK " 0 1", EOS_IA, "too many arguments ('1')");
	reveal_says(REVEAL_DSK " x", EOS_IA, "'x' is not an LSN");
	reveal_says(REVEAL_DSK " 0:256", EOS_IA, "the byte in '0:256' must be 0 to 255");
	reveal_says(REVEAL_DSK " 1:2x", EOS_IA, "'1:2x' is not an LSN[:byte]");
	reveal_says(REVEAL_DSK " 99999999999", EOS_IA, "LSN 99999999999 is too big");
	reveal_says("-b " REVEAL_DSK " 1:2", EOS_IA, "'1:2' is not a byte offset");
	reveal_says("-z " REVEAL_DSK " 0", EOS_IA, "unknown option '-z'");
	reveal_says(REVEAL_DSK, EOS_IA, "Syntax: reveal");
	reveal_says("-h", 0, "Syntax: reveal");

	remove(REVEAL_DSK);
}

#define DSAVE_SRC	"test_ds_src"
#define DSAVE_IMAGE	"test_ds.dsk"

/* dsave passes -l, -t and -r on to copy, and with -e they take effect. */
void test_decb_command_dsave_options()
{
	unsigned char bytes[64];
	long size;
	int status;

	status = system("rm -rf " DSAVE_SRC " && mkdir " DSAVE_SRC);
	ASSERT_EQUALS(0, status);
	write_native_raw(DSAVE_SRC "/one.txt", (const unsigned char *)"A\nB\n", 4);
	remove(DSAVE_IMAGE);
	ASSERT_EC(0, _decb_dskini(DSAVE_IMAGE, 35, NULL, 1, 256, 0));

	/* Shown only, with the options after each copy. */
	status = run_command_timed("../decb/decb dsave -l -t -r " DSAVE_SRC " " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS("decb copy '" DSAVE_SRC "/one.txt' '" DSAVE_IMAGE ",one.txt' -r -l -t\n", dir_output);
	ASSERT_EQUALS(-1, read_coco_file(DSAVE_IMAGE ",ONE.TXT", bytes, sizeof(bytes)));

	/* The buffer size is taken, in any form, and makes no difference. */
	status = run_command_timed("../decb/decb dsave -b=16K -b8 -bk " DSAVE_SRC " " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS("decb copy '" DSAVE_SRC "/one.txt' '" DSAVE_IMAGE ",one.txt'\n", dir_output);

	/* With one argument, the source is the current folder. */
	status = run_command_timed("sh -c 'cd " DSAVE_SRC " && ../../decb/decb dsave ../" DSAVE_IMAGE ",'", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT_STRING_EQUALS("decb copy './one.txt' '../" DSAVE_IMAGE ",one.txt'\n", dir_output);

	/* -l turns the line ends into Disk BASIC's. */
	status = run_command_timed("../decb/decb dsave -e -l -x=../decb/decb " DSAVE_SRC " " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	size = read_coco_file(DSAVE_IMAGE ",ONE.TXT", bytes, sizeof(bytes));
	ASSERT_EQUALS(4, size);
	ASSERT_MEM_EQUALS("A\rB\r", bytes, 4);

	/* -r is needed to copy over it; -t tokenizes. */
	write_native_raw(DSAVE_SRC "/one.txt", (const unsigned char *)"10 END\n", 7);
	status = run_command_timed("../decb/decb dsave -e -t -x=../decb/decb " DSAVE_SRC " " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_NEQUALS(0, status);
	status = run_command_timed("../decb/decb dsave -e -t -r -x=../decb/decb " DSAVE_SRC " " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	size = read_coco_file(DSAVE_IMAGE ",ONE.TXT", bytes, sizeof(bytes));
	ASSERT("it is a tokenized program", size > 3 && bytes[0] == 0xff);

	status = system("rm -rf " DSAVE_SRC);
	ASSERT_EQUALS(0, status);
	remove(DSAVE_IMAGE);
}

/* dsave's mistakes are errors, and say what is wrong. */
void test_decb_command_dsave_errors()
{
	int status;

	status = system("rm -rf " DSAVE_SRC " && mkdir " DSAVE_SRC);
	ASSERT_EQUALS(0, status);
	write_native_raw(DSAVE_SRC "/one.txt", (const unsigned char *)"A\n", 2);
	remove(DSAVE_IMAGE);
	ASSERT_EC(0, _decb_dskini(DSAVE_IMAGE, 35, NULL, 1, 256, 0));

	status = run_command_timed("../decb/decb dsave", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("it shows its help", strstr(dir_output, "Syntax: dsave") != NULL);
	status = run_command_timed("../decb/decb dsave a b c", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	status = run_command_timed("../decb/decb dsave -q " DSAVE_SRC " " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("it names the option", strstr(dir_output, "unknown option 'q'") != NULL);
	status = run_command_timed("../decb/decb dsave -x " DSAVE_SRC " " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	status = run_command_timed("../decb/decb dsave -h", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("it shows its help", strstr(dir_output, "Syntax: dsave") != NULL);

	/* A disk image without its comma isn't taken for a folder. */
	status = run_command_timed("../decb/decb dsave -e -x=../decb/decb " DSAVE_SRC " " DSAVE_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	ASSERT("it says what to give", strstr(dir_output, "for a disk image, give '" DSAVE_IMAGE ",'") != NULL);
	ASSERT("it copies nothing", strstr(dir_output, "decb copy") == NULL);

	/* A source that isn't there. */
	status = run_command_timed("../decb/decb dsave test_ds_nosuch " DSAVE_IMAGE ",", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);

	status = system("rm -rf " DSAVE_SRC);
	ASSERT_EQUALS(0, status);
	remove(DSAVE_IMAGE);
}

/* kill finds names in any case, deletes each file it is given and frees its
   granules, and stops at the first file it cannot delete. */
void test_decb_command_kill_files()
{
	int status;

	remove(DECB_DIR_IMAGE);
	ASSERT_EC(0, system("../decb/decb dskini " DECB_DIR_IMAGE " > /dev/null 2>&1"));
	write_native_bytes(DECB_DIR_NATIVE, 5000);
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",ONE.BIN > /dev/null 2>&1"));
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",TWO.BIN > /dev/null 2>&1"));
	ASSERT_EC(0, system("../decb/decb copy -2b " DECB_DIR_NATIVE " " DECB_DIR_IMAGE ",THREE.BIN > /dev/null 2>&1"));

	status = run_command_timed("../decb/decb free " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("three files use nine granules", strstr(dir_output, "Free granules: 59 ") != NULL);

	status = run_command_timed("../decb/decb kill " DECB_DIR_IMAGE ",one.bin", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../decb/decb kill " DECB_DIR_IMAGE ",TWO.BIN " DECB_DIR_IMAGE ",MISSING.BIN " DECB_DIR_IMAGE ",THREE.BIN",
				   10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);
	ASSERT("the missing file is named", strstr(dir_output, "MISSING.BIN") != NULL);

	status = run_command_timed("../decb/decb dir " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("ONE is gone", strstr(dir_output, "ONE") == NULL);
	ASSERT("TWO, before the missing file, is gone", strstr(dir_output, "TWO") == NULL);
	ASSERT("THREE, after it, is kept", strstr(dir_output, "THREE    BIN  2  B  3\n") != NULL);
	status = run_command_timed("../decb/decb free " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("their granules are free", strstr(dir_output, "Free granules: 65 ") != NULL);

	status = run_command_timed("../decb/decb kill " DECB_DIR_IMAGE ",ONE.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_PNNF, status);
	status = run_command_timed("../decb/decb kill -x " DECB_DIR_IMAGE ",THREE.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(EOS_IA, status);
	status = run_command_timed("../decb/decb kill", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("no file shows the syntax", strstr(dir_output, "Syntax: kill") != NULL);

	status = run_command_timed("../decb/decb kill " DECB_DIR_IMAGE ",THREE.BIN", 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	status = run_command_timed("../decb/decb free " DECB_DIR_IMAGE, 10, dir_output, sizeof(dir_output));
	ASSERT_EQUALS(0, status);
	ASSERT("the disk is empty again", strstr(dir_output, "Free granules: 68 ") != NULL);

	remove(DECB_DIR_IMAGE);
	remove(DECB_DIR_NATIVE);
}

int main()
{
	remove("test.dsk");
	RUN(test_decb_reveal);
	RUN(test_decb_command_dskini);
	RUN(test_decb_command_copy);
	RUN(test_decb_command_copy_to_native_directory);
	RUN(test_decb_command_copy_eol_same_type);
	RUN(test_decb_command_copy_empty_metadata);
	RUN(test_decb_command_copy_token_metadata);
	RUN(test_decb_command_attr_no_comma_spec);
	RUN(test_decb_command_copy_raw_path);
	
	RUN(test_decb_command_copy_refuses_disk_images);
	RUN(test_decb_command_dsave_executable);
	RUN(test_decb_command_dsave_subdirectory);
	RUN(test_decb_command_unknown);
	RUN(test_decb_command_hdbconv);
	RUN(test_decb_command_dskini_formats);
	RUN(test_decb_commands_on_images_with_tracks);
	RUN(test_decb_command_dir_fat_loop);
	RUN(test_decb_command_dir_unended_disk_name);
	RUN(test_decb_command_dir_displays);
	RUN(test_decb_command_dir_missing_directory_sector);
	RUN(test_decb_command_dir_long_pathname);
	RUN(test_decb_command_kill_raw_path);
	RUN(test_decb_command_copy_replaces_any_case);
	RUN(test_decb_command_rename_any_case);
	RUN(test_decb_command_attr_raw_path);
	RUN(test_decb_command_attr_write_protected);
	RUN(test_decb_command_fstat_errors);
	RUN(test_decb_command_fstat_loadm);
	RUN(test_decb_command_copy_preserves_error);
	RUN(test_decb_command_binbust);
	RUN(test_decb_command_binbust_errors);
	RUN(test_decb_command_binbust_arguments);
	RUN(test_decb_command_list_srec);
	RUN(test_decb_command_list_tokens);
	RUN(test_decb_command_attr_sets);
	RUN(test_decb_command_attr_options_only);
	RUN(test_decb_command_copy_many);
	RUN(test_decb_command_copy_long_target);
	RUN(test_decb_command_copy_eol_to_native);
	RUN(test_decb_command_copy_concat);
	RUN(test_decb_command_copy_token_error);
	RUN(test_decb_command_copy_disk_full);
	RUN(test_decb_reveal_container_bytes);
	RUN(test_decb_reveal_filesystem);
	RUN(test_decb_reveal_errors);
	RUN(test_decb_command_dsave_options);
	RUN(test_decb_command_dsave_errors);
	RUN(test_decb_command_kill_files);
	return TEST_REPORT();
}
