/* Tests for the info command. */

#include <string.h>
#include "testposix.h"

#include "tinytest.h"
#include "cocopath.h"
#include "diskimage.h"
#include "flexpath.h"
#include "imagedamage.h"

#define TEST_IMAGE "info_test.dsk"
#define TEST_OTHER "info_other.dsk"
#define OUTPUT_FILE "info_output.txt"
#define ERRORS_FILE "info_errors.txt"

#define DMK_TRACK_LENGTH 0x1900
#define DMK_FLAG_SINGLE_SIDED 0x10

/* The images these tests make number their sectors from 1 on both sides. */
static const u_int one_based[2] = { 1, 1 };
#define DMK_FIRST_SECTOR 128

#define MARK_NORMAL 0xFB
#define MARK_DELETED 0xF8

static u_char image[1024 * 1024];
static char output[16384];
static char errors[1024];

static int dmk_tracks;
static int dmk_sides;
static u_char *dmk_track;
static int dmk_pos;
static int dmk_slot;

/* ASSERT_EQUALS evaluates its second argument twice, so calls with side
   effects keep their result here first. */
static int call_result;
#define ASSERT_CALL(expected, call) \
	{ \
		call_result = (call); \
		ASSERT_EQUALS(expected, call_result); \
	}

static unsigned short crc16(unsigned short crc, const u_char *data, int size)
{
	int i, bit;

	for (i = 0; i < size; i++)
	{
		crc ^= (unsigned short)(data[i] << 8);
		for (bit = 0; bit < 8; bit++)
		{
			crc = (crc & 0x8000) ? (unsigned short)((crc << 1) ^ 0x1021) : (unsigned short)(crc << 1);
		}
	}
	return crc;
}

static void read_file(const char *pathname, char *buffer, size_t size)
{
	FILE *fp = fopen(pathname, "rb");
	size_t got = 0;

	if (fp != NULL)
	{
		got = fread(buffer, 1, size - 1, fp);
		fclose(fp);
	}
	buffer[got] = '\0';
	test_text_output(buffer);
}

/* Run info, keeping what it prints, and return its result. */
static const char *tool;

static int run_info(const char *arguments)
{
	char command[512];
	int result;

	snprintf(command, sizeof(command), "../%s/%s info %s > %s 2> %s", tool, tool, arguments, OUTPUT_FILE, ERRORS_FILE);
	result = system(command);
	read_file(OUTPUT_FILE, output, sizeof(output));
	read_file(ERRORS_FILE, errors, sizeof(errors));
	remove(OUTPUT_FILE);
	remove(ERRORS_FILE);

	return result;
}

static void dmk_begin(int tracks, int sides)
{
	long size = 16 + (long)tracks * sides * DMK_TRACK_LENGTH;

	memset(image, 0, size);
	image[1] = (u_char)tracks;
	image[2] = DMK_TRACK_LENGTH & 0xFF;
	image[3] = DMK_TRACK_LENGTH >> 8;
	image[4] = sides == 1 ? DMK_FLAG_SINGLE_SIDED : 0;
	dmk_tracks = tracks;
	dmk_sides = sides;
}

static void dmk_select_track(int cylinder, int side)
{
	dmk_track = &image[16 + (long)(cylinder * dmk_sides + side) * DMK_TRACK_LENGTH];
	dmk_pos = DMK_FIRST_SECTOR;
	dmk_slot = 0;
}

/* Record a double density sector on the selected track. */
static void dmk_add_sector(int cylinder, int side, int id, int size_code, u_char mark, int bad_data_crc)
{
	int size = 128 << size_code;
	unsigned int pointer;
	unsigned short crc;
	u_char *field;

	memset(&dmk_track[dmk_pos], 0xA1, 3);
	dmk_pos += 3;
	pointer = dmk_pos | 0x8000;
	dmk_track[dmk_slot * 2] = pointer & 0xFF;
	dmk_track[dmk_slot * 2 + 1] = (u_char)(pointer >> 8);
	dmk_slot++;

	field = &dmk_track[dmk_pos];
	field[0] = 0xFE;
	field[1] = (u_char)cylinder;
	field[2] = (u_char)side;
	field[3] = (u_char)id;
	field[4] = (u_char)size_code;
	crc = crc16(0xCDB4, field, 5);
	field[5] = (u_char)(crc >> 8);
	field[6] = (u_char)crc;
	dmk_pos += 7;

	memset(&dmk_track[dmk_pos], 0x4E, 22);
	dmk_pos += 22 + 12;
	memset(&dmk_track[dmk_pos], 0xA1, 3);
	dmk_pos += 3;

	field = &dmk_track[dmk_pos];
	field[0] = mark;
	memset(&field[1], 0xE5, size);
	crc = crc16(0xCDB4, field, 1 + size);
	if (bad_data_crc)
	{
		crc ^= 0xFFFF;
	}
	field[1 + size] = (u_char)(crc >> 8);
	field[2 + size] = (u_char)crc;
	dmk_pos += 3 + size;

	memset(&dmk_track[dmk_pos], 0x4E, 24);
	dmk_pos += 24;
}

static void dmk_add_full_track(int cylinder, int side)
{
	int id;

	dmk_select_track(cylinder, side);
	for (id = 1; id <= 18; id++)
	{
		dmk_add_sector(cylinder, side, id, 1, MARK_NORMAL, 0);
	}
}

static void dmk_write(void)
{
	FILE *fp = fopen(TEST_IMAGE, "wb");

	fwrite(image, 1, 16 + (long)dmk_tracks * dmk_sides * DMK_TRACK_LENGTH, fp);
	fclose(fp);
}

static void test_dmk_report(void)
{
	int cylinder, id;

	dmk_begin(35, 1);
	for (cylinder = 0; cylinder < 35; cylinder++)
	{
		if (cylinder != 17 && cylinder != 18)
		{
			dmk_add_full_track(cylinder, 0);
		}
	}
	dmk_select_track(17, 0);
	dmk_add_sector(17, 0, 4, 2, MARK_NORMAL, 0);
	dmk_select_track(18, 0);
	for (id = 1; id <= 18; id++)
	{
		dmk_add_sector(18, 0, id, 1, id == 3 ? MARK_DELETED : MARK_NORMAL, id == 17);
	}
	dmk_write();

	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);

	ASSERT_STRING_EQUALS(
		TEST_IMAGE " is a DMK disk image.\n"
		"Tracks 0 to 16 are 18 sectors (1-18), 256 bytes each.\n"
		"Track 17 is 1 512 byte sector (4).\n"
		"Track 18 is 18 sectors (1-18), 256 bytes each. Sector 3 has a deleted data mark. "
		"Sector 17 has a CRC error in its data segment.\n"
		"Tracks 19 to 34 are 18 sectors (1-18), 256 bytes each.\n",
		output);
}

static void test_not_a_disk_image(void)
{
	FILE *fp = fopen("info_file.txt", "wb");

	fputs("This is not a disk image.\n", fp);
	fclose(fp);

	ASSERT_NEQUALS(0, run_info("info_file.txt"));
	remove("info_file.txt");

	ASSERT_STRING_EQUALS("info_file.txt is not a DMK, SDF, JVC, VDK, HFE version 1, nor raw disk image.\n", output);
}

/* HFE version 2 (revision 1) and version 3 files are recognised but can't be read. */
static void check_hfe_version(const char *signature, u_char revision)
{
	u_char header[512];
	FILE *fp = fopen("info_hfe.hfe", "wb");
	size_t written;

	memset(header, 0xFF, sizeof(header));
	memcpy(header, signature, 8);
	header[8] = revision;
	header[9] = 40;
	header[10] = 1;
	written = fwrite(header, 1, sizeof(header), fp);
	fclose(fp);
	ASSERT_EQUALS(sizeof(header), written);

	ASSERT_NEQUALS(0, run_info("info_hfe.hfe"));
	remove("info_hfe.hfe");

	ASSERT_STRING_EQUALS("info_hfe.hfe is not a DMK, SDF, JVC, VDK, HFE version 1, nor raw disk image.\n", output);
}

static void test_hfe_other_versions(void)
{
	check_hfe_version("HXCPICFE", 1);
	check_hfe_version("HXCHFEV3", 0);
}

static void check_created(diskimage_format format, const char *name, u_int sides, const char *tracks)
{
	char expected[256];

	remove(TEST_IMAGE);
	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, format, sides, 35, 256, 18, 0, 0, 0xFF));
	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);

	snprintf(expected, sizeof(expected), "%s is %s disk image.\n%s\n", TEST_IMAGE, name, tracks);
	ASSERT_STRING_EQUALS(expected, output);
}

static void test_each_format(void)
{
	const char *one_side = "Tracks 0 to 34 are 18 sectors (1-18), 256 bytes each.";
	const char *two_sides = "Tracks 0 to 34, both sides, are 18 sectors (1-18), 256 bytes each.";

	check_created(DISKIMAGE_RAW, "a raw", 1, one_side);
	check_created(DISKIMAGE_JVC, "a JVC", 2, two_sides);
	check_created(DISKIMAGE_DMK, "a DMK", 2, two_sides);
	check_created(DISKIMAGE_SDF, "an SDF", 1, one_side);
	check_created(DISKIMAGE_VDK, "a VDK", 1, one_side);
}

static void test_short_track0(void)
{
	remove(TEST_IMAGE);
	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, DISKIMAGE_RAW, 1, 35, 256, 18, 10, 0, 0xFF));
	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);
	ASSERT_STRING_EQUALS(
		TEST_IMAGE " is a raw disk image.\n"
		"Track 0 is 10 sectors (1-10), 256 bytes each.\n"
		"Tracks 1 to 34 are 18 sectors (1-18), 256 bytes each.\n",
		output);

	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, DISKIMAGE_DMK, 2, 3, 256, 18, 10, 0, 0xFF));
	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);
	ASSERT_STRING_EQUALS(
		TEST_IMAGE " is a DMK disk image.\n"
		"Track 0, side 0, is 10 sectors (1-10), 256 bytes each.\n"
		"Track 0, side 1, is 18 sectors (1-18), 256 bytes each.\n"
		"Tracks 1 to 2, both sides, are 18 sectors (1-18), 256 bytes each.\n",
		output);
}

static void test_track_layouts(void)
{
	dmk_begin(8, 1);
	dmk_add_full_track(0, 0);

	/* Tracks 1 and 2 have no sectors, nor does track 7. */
	dmk_select_track(3, 0);
	dmk_add_sector(3, 0, 1, 1, MARK_NORMAL, 0);
	dmk_add_sector(3, 0, 2, 1, MARK_NORMAL, 0);
	dmk_add_sector(3, 0, 4, 2, MARK_NORMAL, 0);

	dmk_select_track(4, 0);
	dmk_add_sector(4, 0, 1, 1, MARK_NORMAL, 0);
	dmk_add_sector(4, 0, 3, 1, MARK_NORMAL, 0);
	dmk_add_sector(4, 0, 4, 1, MARK_NORMAL, 0);
	dmk_add_sector(4, 0, 5, 1, MARK_NORMAL, 0);
	dmk_add_sector(4, 0, 7, 1, MARK_NORMAL, 0);

	dmk_select_track(5, 0);
	dmk_add_sector(5, 0, 1, 0, MARK_NORMAL, 0);
	dmk_add_sector(5, 0, 2, 1, MARK_NORMAL, 0);
	dmk_add_sector(5, 0, 3, 2, MARK_NORMAL, 0);

	/* Recorded out of order: sector numbers are reported in ascending order. */
	dmk_select_track(6, 0);
	dmk_add_sector(6, 0, 2, 1, MARK_DELETED, 1);
	dmk_add_sector(6, 0, 1, 1, MARK_NORMAL, 0);
	dmk_write();

	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);

	ASSERT_STRING_EQUALS(
		TEST_IMAGE " is a DMK disk image.\n"
		"Track 0 is 18 sectors (1-18), 256 bytes each.\n"
		"Tracks 1 to 2 have no sectors.\n"
		"Track 3 is 2 sectors (1-2), 256 bytes each, and 1 512 byte sector (4).\n"
		"Track 4 is 5 sectors (1, 3-5, 7), 256 bytes each.\n"
		"Track 5 is 1 128 byte sector (1), 1 256 byte sector (2), and 1 512 byte sector (3).\n"
		"Track 6 is 2 sectors (1-2), 256 bytes each. "
		"Sector 2 has a deleted data mark and a CRC error in its data segment.\n"
		"Track 7 has no sectors.\n",
		output);
}

static void test_tracks_differ_only_in_condition(void)
{
	int id;

	dmk_begin(2, 1);
	dmk_add_full_track(0, 0);
	dmk_select_track(1, 0);
	for (id = 1; id <= 18; id++)
	{
		dmk_add_sector(1, 0, id, 1, MARK_NORMAL, id == 9);
	}
	dmk_write();

	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);

	ASSERT_STRING_EQUALS(
		TEST_IMAGE " is a DMK disk image.\n"
		"Track 0 is 18 sectors (1-18), 256 bytes each.\n"
		"Track 1 is 18 sectors (1-18), 256 bytes each. Sector 9 has a CRC error in its data segment.\n",
		output);
}

static void test_empty_raw_image(void)
{
	FILE *fp = fopen(TEST_IMAGE, "wb");

	fclose(fp);

	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);

	ASSERT_STRING_EQUALS(TEST_IMAGE " is a raw disk image.\nIt has no tracks.\n", output);
}

static void test_missing_file(void)
{
	ASSERT_NEQUALS(0, run_info("info_missing.dsk"));

	ASSERT_STRING_EQUALS("", output);
	ASSERT("names the file", strstr(errors, "info_missing.dsk") != NULL);
}

static void test_several_files(void)
{
	remove(TEST_IMAGE);
	remove(TEST_OTHER);
	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, DISKIMAGE_RAW, 1, 35, 256, 18, 0, 0, 0xFF));
	ASSERT_CALL(0, _diskimage_create(TEST_OTHER, DISKIMAGE_VDK, 1, 40, 256, 18, 0, 0, 0xFF));

	ASSERT_CALL(0, run_info(TEST_IMAGE " " TEST_OTHER));
	remove(TEST_IMAGE);
	remove(TEST_OTHER);

	ASSERT_STRING_EQUALS(
		TEST_IMAGE " is a raw disk image.\n"
		"Tracks 0 to 34 are 18 sectors (1-18), 256 bytes each.\n"
		"\n"
		TEST_OTHER " is a VDK disk image.\n"
		"Tracks 0 to 39 are 18 sectors (1-18), 256 bytes each.\n",
		output);
}

static void test_one_bad_file_sets_status(void)
{
	remove(TEST_IMAGE);
	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, DISKIMAGE_RAW, 1, 1, 256, 18, 0, 0, 0xFF));

	ASSERT_NEQUALS(0, run_info("info_missing.dsk " TEST_IMAGE));
	remove(TEST_IMAGE);

	ASSERT("still reports the good file", strstr(output, "Track 0 is 18 sectors") != NULL);
}

static void test_usage(void)
{
	ASSERT_NEQUALS(0, run_info(""));
	ASSERT("usage on stderr", strstr(errors, "Syntax: info") != NULL);

	ASSERT_CALL(0, run_info("-h"));
	ASSERT("usage on request", strstr(errors, "Syntax: info") != NULL);

	ASSERT_NEQUALS(0, run_info("-x"));
	ASSERT("unknown option named", strstr(errors, "-x") != NULL);
}

static void test_set_write_protect(void)
{
	diskimage_geometry geometry;
	diskimage_id disk;

	remove(TEST_IMAGE);
	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, DISKIMAGE_DMK, 1, 2, 256, 18, 0, 0, 0xFF));

	ASSERT_CALL(0, run_info("-p " TEST_IMAGE));
	ASSERT("reported as protected", strstr(output, "is now write protected.") != NULL);
	ASSERT_CALL(0, _diskimage_open(&disk, TEST_IMAGE, FAM_READ));
	ASSERT_CALL(0, _diskimage_query_geometry(disk, &geometry));
	ASSERT_EQUALS(1, geometry.write_protected);
	_diskimage_close(disk);

	ASSERT_CALL(0, run_info(TEST_IMAGE));
	ASSERT("the report says so", strstr(output, "It is write protected.\n") != NULL);

	ASSERT_CALL(0, run_info(TEST_IMAGE " -u"));
	ASSERT("reported as not protected", strstr(output, "no longer write protected.") != NULL);
	ASSERT_CALL(0, _diskimage_open(&disk, TEST_IMAGE, FAM_READ));
	ASSERT_CALL(0, _diskimage_query_geometry(disk, &geometry));
	ASSERT_EQUALS(0, geometry.write_protected);
	_diskimage_close(disk);
	remove(TEST_IMAGE);

	/* A raw image has no flag to set. */
	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, DISKIMAGE_RAW, 1, 2, 256, 18, 0, 0, 0xFF));
	ASSERT_NEQUALS(0, run_info("-p " TEST_IMAGE));
	ASSERT("no flag reported", strstr(errors, "no write protect flag") != NULL);
	remove(TEST_IMAGE);
}

static void test_possible_filesystems(void)
{
	ASSERT_CALL(0, run_info("\"../../../unittest/testdata/os9 mame.dmk\""));
	ASSERT("OS-9 is named", strstr(output, "is a DMK disk image.\nPossible filesystems: OS-9\nTracks") != NULL);

	ASSERT_CALL(0, run_info("\"../../../unittest/testdata/dragondos mame.vdk\""));
	ASSERT("Dragon DOS is named", strstr(output, "Possible filesystems: Dragon DOS\n") != NULL);
}

/* A raw image has no tracks of its own, so a FLEX disk's come from its SIR,
   with track 0 single density unless it was padded. */
static void check_raw_flex(u_int sides, int double_density, int padded, const char *tracks)
{
	char expected[512];

	remove(TEST_IMAGE);
	ASSERT_CALL(0, _flex_dskinit(TEST_IMAGE, DISKIMAGE_RAW, 35, sides, double_density, padded, "TEST", 1));
	ASSERT_CALL(0, run_info(TEST_IMAGE));
	remove(TEST_IMAGE);

	snprintf(expected, sizeof(expected), "%s is a raw disk image.\nPossible filesystems: FLEX\n%s", TEST_IMAGE, tracks);
	ASSERT_STRING_EQUALS(expected, output);
}

static void test_raw_flex_layout(void)
{
	check_raw_flex(1, 0, 0, "Tracks 0 to 34 are 10 sectors (1-10), 256 bytes each.\n");
	check_raw_flex(2, 0, 0, "Tracks 0 to 34 are 20 sectors (1-20), 256 bytes each.\n");
	check_raw_flex(1, 1, 0,
		"Track 0 is 10 sectors (1-10), 256 bytes each.\n"
		"Tracks 1 to 34 are 18 sectors (1-18), 256 bytes each.\n");
	check_raw_flex(2, 1, 0,
		"Track 0 is 20 sectors (1-20), 256 bytes each.\n"
		"Tracks 1 to 34 are 36 sectors (1-36), 256 bytes each.\n");
	check_raw_flex(1, 1, 1, "Tracks 0 to 34 are 18 sectors (1-18), 256 bytes each.\n");
}

static int filesystems_status(const char *arguments)
{
	int status = run_info(arguments);

	return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static void test_filesystems_status(void)
{
	static const char *const combinations[] = { "-s", "-s -p", "-p -s", "-s -x" };
	unsigned int total_sectors, total_bytes;
	int cluster_size = 0;
	diskimage_id disk;
	u_char sector[256];
	FILE *fp;
	int number;
	size_t i;

	/* Real disks, printing nothing */
	ASSERT_CALL(COCO_FS_OS9, filesystems_status("-s \"../../../unittest/testdata/os9 mame.dmk\""));
	ASSERT_STRING_EQUALS("", output);
	ASSERT_STRING_EQUALS("", errors);
	ASSERT_CALL(COCO_FS_DRAGONDOS, filesystems_status("\"../../../unittest/testdata/dragondos mame.vdk\" -s"));

	/* A disk image with nothing on it is not an error. */
	remove(TEST_IMAGE);
	ASSERT_CALL(0, _diskimage_create(TEST_IMAGE, DISKIMAGE_RAW, 1, 35, 256, 18, 0, 0, 0xFF));
	ASSERT_CALL(0, filesystems_status("-s " TEST_IMAGE));
	remove(TEST_IMAGE);

	/* Disk BASIC, then OS-9 with a Disk BASIC track too */
	ASSERT_CALL(0, _decb_dskini(TEST_IMAGE, 35, NULL, 1, 256, 0));
	ASSERT_CALL(COCO_FS_DECB, filesystems_status("-s " TEST_IMAGE));
	remove(TEST_IMAGE);
	ASSERT_CALL(0, _os9_format(TEST_IMAGE, 0, 35, 18, 18, 1, 256, &cluster_size, "Test", 8, 8, 1, 1, 0, 0, 3,
				   &total_sectors, &total_bytes));
	ASSERT_CALL(0, _diskimage_open(&disk, TEST_IMAGE, FAM_READ | FAM_WRITE));
	memset(sector, 0, sizeof(sector));
	memset(sector, 0xFF, 68);
	ASSERT_CALL(0, _diskimage_write_sector(disk, 17, 0, 2, sector, sizeof(sector)));
	memset(sector, 0xFF, sizeof(sector));
	for (number = 3; number <= 11; number++)
	{
		ASSERT_CALL(0, _diskimage_write_sector(disk, 17, 0, number, sector, sizeof(sector)));
	}
	_diskimage_close(disk);
	ASSERT_CALL(COCO_FS_OS9 | COCO_FS_DECB, filesystems_status("-s " TEST_IMAGE));

	/* Several files are an error, as is no file */
	ASSERT_CALL(64, filesystems_status("-s " TEST_IMAGE " " TEST_IMAGE));
	ASSERT("it says why", strstr(errors, "one file only") != NULL);
	ASSERT_CALL(64, filesystems_status("-s"));

	/* And so is any other option, so that a status always means filesystems. */
	for (i = 1; i < sizeof(combinations) / sizeof(combinations[0]); i++)
	{
		char arguments[64];

		snprintf(arguments, sizeof(arguments), "%s " TEST_IMAGE, combinations[i]);
		ASSERT_CALL(64, filesystems_status(arguments));
	}
	remove(TEST_IMAGE);

	/* Not a disk image, or not there */
	fp = fopen(TEST_OTHER, "wb");
	fputs("not a disk image", fp);
	fclose(fp);
	ASSERT_CALL(64, filesystems_status("-s " TEST_OTHER));
	remove(TEST_OTHER);
	ASSERT_CALL(64, filesystems_status("-s info_no_such_file.dsk"));

	/* Without -s nothing changes. */
	ASSERT_CALL(0, run_info("\"../../../unittest/testdata/os9 mame.dmk\""));
	ASSERT("the report is printed", strstr(output, "Possible filesystems: OS-9") != NULL);
}

/* A bad CRC doesn't stop a disk being recognized, and detection doesn't warn. */
static void test_detection_on_bad_crc(void)
{
	unsigned int total_sectors, total_bytes;
	int cluster_size = 0;

	remove(TEST_IMAGE);
	ASSERT_CALL(0, _os9_format_image(TEST_IMAGE, DISKIMAGE_DMK, 0, 35, 18, 18, 1, 256, &cluster_size, "Test", 8, 48, 1, 1,
					 0, 0, 3, one_based, 0, &total_sectors, &total_bytes));
	image_damage_sector(TEST_IMAGE, 0, 0, 3);
	ASSERT_CALL(COCO_FS_OS9, filesystems_status("-s " TEST_IMAGE));
	ASSERT_STRING_EQUALS("", errors);

	/* LSN0 is still read.  Its first byte isn't one that detection looks at. */
	image_damage_sector(TEST_IMAGE, 0, 0, 1);
	ASSERT_CALL(COCO_FS_OS9, filesystems_status("-s " TEST_IMAGE));
	ASSERT_STRING_EQUALS("", errors);

	/* The root directory's first byte is, so now it isn't OS-9, still quietly. */
	image_damage_sector(TEST_IMAGE, 0, 0, 4);
	ASSERT_CALL(0, filesystems_status("-s " TEST_IMAGE));
	ASSERT_STRING_EQUALS("", errors);
	remove(TEST_IMAGE);

	ASSERT_CALL(0, _decb_dskini_format(TEST_IMAGE, DISKIMAGE_SDF, 35, NULL, 1, 256, 0));
	image_damage_sector(TEST_IMAGE, 17, 0, 3);
	ASSERT_CALL(COCO_FS_DECB, filesystems_status("-s " TEST_IMAGE));
	ASSERT_STRING_EQUALS("", errors);
	remove(TEST_IMAGE);
}

int main(void)
{
	static const char *const tools[] = { "decb", "os9", "dgndos", "cflex" };
	size_t i;

	for (i = 0; i < sizeof(tools) / sizeof(tools[0]); i++)
	{
		tool = tools[i];
		printf("Testing %s info\n", tool);
		RUN(test_dmk_report);
		RUN(test_not_a_disk_image);
		RUN(test_hfe_other_versions);
		RUN(test_each_format);
		RUN(test_short_track0);
		RUN(test_track_layouts);
		RUN(test_tracks_differ_only_in_condition);
		RUN(test_empty_raw_image);
		RUN(test_missing_file);
		RUN(test_several_files);
		RUN(test_one_bad_file_sets_status);
		RUN(test_usage);
		RUN(test_set_write_protect);

		RUN(test_possible_filesystems);
		RUN(test_raw_flex_layout);
		RUN(test_filesystems_status);
		RUN(test_detection_on_bad_crc);
	}
	return TEST_REPORT();
}
