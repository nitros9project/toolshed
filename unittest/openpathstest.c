/*
 * Tests of several paths open at once on one disk image, as cocofuse has when
 * more than one file is in use.  Each path must see the space the others have
 * taken, or files are given the same sectors.
 */

#include <string.h>

#include "tinytest.h"
#include <toolshed.h>
#include "imagedamage.h"

#define IMAGE "openpaths_test.dsk"
#define RW (FAM_READ | FAM_WRITE)
#define CHUNK 2048
#define CHUNKS 8
#define FILES 3

/* An assertion that fails in a helper only returns from the helper. */
#define STEP(call) \
	{ \
		call; \
		if (tt_current_test_failed) \
		{ \
			return; \
		} \
	}

static const char *const names[FILES] = { IMAGE ",A.DAT", IMAGE ",B.DAT", IMAGE ",C.DAT" };

static const diskimage_format image_formats[] = { DISKIMAGE_RAW, DISKIMAGE_DMK, DISKIMAGE_HFE };
#define IMAGE_FORMATS (sizeof(image_formats) / sizeof(image_formats[0]))

static const _path_type types[] = { OS9, DECB, DRAGONDOS, FLEX };
#define TYPES (sizeof(types) / sizeof(types[0]))

static void make_disk(_path_type type, diskimage_format format)
{
	static const u_int one_based[2] = { 1, 1 };
	int cluster_size = 0;
	u_int sectors, bytes;

	remove(IMAGE);
	switch (type)
	{
	case OS9:
		ASSERT_EC(0, _os9_format_image(IMAGE, format, 0, 40, 18, 18, 2, 256, &cluster_size, "Test", 8, 48, 1, 1,
					       0, 0, 3, one_based, 0, &sectors, &bytes));
		break;
	case DECB:
		ASSERT_EC(0, _decb_dskini_format(IMAGE, format, 35, NULL, 1, 256, 0));
		break;
	case DRAGONDOS:
		ASSERT_EC(0, _dragondos_dskinit(IMAGE, format, 40, 1));
		break;
	default:
		ASSERT_EC(0, _flex_dskinit(IMAGE, format, 40, 1, 1, 0, "TEST", 1));
		break;
	}
}

static void create(coco_path_id *path, const char *name)
{
	coco_file_stat stat;

	memset(&stat, 0, sizeof(stat));
	stat.perms = FAP_READ | FAP_WRITE;
	ASSERT_EC(0, _coco_create(path, (char *) name, RW, &stat));
}

static void put(coco_path_id path, u_int position, int value, u_int count)
{
	static u_char data[CHUNK];
	u_int size = count;

	memset(data, value, count);
	ASSERT_EC(0, _coco_seek(path, position, SEEK_SET));
	ASSERT_EC(0, _coco_write(path, data, &size));
	ASSERT_EQUALS(count, size);
}

/* The file starts with count bytes of value. */
static void check(const char *name, int value, u_int count)
{
	static u_char data[CHUNK * CHUNKS * 2];
	coco_path_id path = NULL;
	u_int size = count, i;

	memset(data, ~value, sizeof(data));
	ASSERT_EC(0, _coco_open(&path, (char *) name, FAM_READ));
	ASSERT_EC(0, _coco_read(path, data, &size));
	ASSERT_EQUALS(count, size);
	for (i = 0; i < count && data[i] == value; i++)
	{
	}
	ASSERT_EQUALS(count, i);
	ASSERT_EC(0, _coco_close(path));
}

static void free_space(_path_type type, u_int *free_units)
{
	coco_path_id path = NULL;
	u_int space = 0, i;

	ASSERT_EC(0, _coco_open(&path, type == OS9 ? IMAGE ",@" : IMAGE ",", FAM_READ));
	switch (type)
	{
	case OS9:
		for (i = 0; i < _os9_total_clusters(path->path.os9); i++)
		{
			space += !_os9_ckbit(path->path.os9->bitmap, i);
		}
		break;
	case DECB:
		for (i = 0; i < 68; i++)
		{
			space += path->path.decb->FAT[i] == 0xFF;
		}
		break;
	case DRAGONDOS:
		ASSERT_EC(0, _dragondos_gs_free(path->path.dragondos, &space));
		break;
	default:
		/* The chain itself has as many as the SIR says. */
		ASSERT_EC(0, _flex_count_free_chain(path->path.flex, &space));
		ASSERT_EC(0, _flex_gs_free(path->path.flex, &i));
		ASSERT_EQUALS(space, i);
		break;
	}
	ASSERT_EC(0, _coco_close(path));
	*free_units = space;
}

/* Files growing in turn each keep what was written, and deleting them gives
   back all they took. */
static void grow_in_turn(_path_type type, diskimage_format format)
{
	coco_path_id paths[FILES];
	u_int before = 0, after = 0;
	int f, i;

	STEP(make_disk(type, format));
	STEP(free_space(type, &before));
	for (f = 0; f < FILES; f++)
	{
		STEP(create(&paths[f], names[f]));
	}
	for (i = 0; i < CHUNKS; i++)
	{
		for (f = 0; f < FILES; f++)
		{
			STEP(put(paths[f], i * CHUNK, 'A' + f, CHUNK));
		}
	}
	for (f = 0; f < FILES; f++)
	{
		ASSERT_EC(0, _coco_close(paths[f]));
	}
	for (f = 0; f < FILES; f++)
	{
		STEP(check(names[f], 'A' + f, CHUNK * CHUNKS));
	}
	for (f = 0; f < FILES; f++)
	{
		ASSERT_EC(0, _coco_delete((char *) names[f]));
	}
	STEP(free_space(type, &after));
	ASSERT_EQUALS(before, after);
}

void test_files_growing_in_turn()
{
	size_t t, f;

	for (t = 0; t < TYPES; t++)
	{
		for (f = 0; f < IMAGE_FORMATS; f++)
		{
			STEP(grow_in_turn(types[t], image_formats[f]));
		}
	}
	remove(IMAGE);
}

/* Space another path frees or takes while a file is open is neither lost nor
   given out twice. */
void test_delete_and_create_while_open()
{
	size_t t;
	u_int before = 0, after = 0;

	for (t = 0; t < TYPES; t++)
	{
		coco_path_id a, b, c;
		int i;

		STEP(make_disk(types[t], DISKIMAGE_RAW));
		STEP(free_space(types[t], &before));
		STEP(create(&b, names[1]));
		for (i = 0; i < CHUNKS; i++)
		{
			STEP(put(b, i * CHUNK, 'B', CHUNK));
		}
		ASSERT_EC(0, _coco_close(b));

		STEP(create(&a, names[0]));
		STEP(put(a, 0, 'A', CHUNK));
		ASSERT_EC(0, _coco_delete((char *) names[1]));
		STEP(create(&c, names[2]));
		for (i = 0; i < CHUNKS; i++)
		{
			STEP(put(c, i * CHUNK, 'C', CHUNK));
			STEP(put(a, (i + 1) * CHUNK, 'A', CHUNK));
		}
		ASSERT_EC(0, _coco_close(a));
		ASSERT_EC(0, _coco_close(c));

		STEP(check(names[0], 'A', CHUNK * (CHUNKS + 1)));
		STEP(check(names[2], 'C', CHUNK * CHUNKS));
		ASSERT_EC(0, _coco_delete((char *) names[0]));
		ASSERT_EC(0, _coco_delete((char *) names[2]));
		STEP(free_space(types[t], &after));
		ASSERT_EQUALS(before, after);
	}
	remove(IMAGE);
}

/* cocofuse sets a file's size through a path of its own, so the path the file
   is open on must notice.  Disk BASIC files can't be cut. */
void test_cut_by_another_path()
{
	static const _path_type can_cut[] = { OS9, DRAGONDOS, FLEX };
	size_t t;

	for (t = 0; t < sizeof(can_cut) / sizeof(can_cut[0]); t++)
	{
		coco_path_id a, b, cutter;
		u_int before = 0, after = 0;
		int i;

		STEP(make_disk(can_cut[t], DISKIMAGE_RAW));
		STEP(free_space(can_cut[t], &before));
		STEP(create(&a, names[0]));
		for (i = 0; i < CHUNKS; i++)
		{
			STEP(put(a, i * CHUNK, 'A', CHUNK));
		}
		STEP(put(a, CHUNK * (CHUNKS - 1) + 10, 'X', 4));

		ASSERT_EC(0, _coco_open(&cutter, (char *) names[0], RW));
		ASSERT_EC(0, _coco_ss_size(cutter, 6));
		ASSERT_EC(0, _coco_close(cutter));

		STEP(create(&b, names[1]));
		for (i = 0; i < CHUNKS; i++)
		{
			STEP(put(b, i * CHUNK, 'B', CHUNK));
		}
		STEP(put(a, 6, 'A', CHUNK));
		ASSERT_EC(0, _coco_close(a));
		ASSERT_EC(0, _coco_close(b));

		STEP(check(names[0], 'A', CHUNK + 6));
		STEP(check(names[1], 'B', CHUNK * CHUNKS));
		ASSERT_EC(0, _coco_delete((char *) names[0]));
		ASSERT_EC(0, _coco_delete((char *) names[1]));
		STEP(free_space(can_cut[t], &after));
		ASSERT_EQUALS(before, after);
	}
	remove(IMAGE);
}

/* Two OS-9 files growing past the end of a sector of the bitmap, which has
   several, while another path gives back space in the first. */
void test_os9_large_bitmap()
{
	static const u_int one_based[2] = { 1, 1 };
	coco_path_id paths[2], filler;
	int cluster_size = 0;
	u_int sectors, bytes, before = 0, after = 0;
	int f, i;

	/* Taking 32 sectors at a time keeps the files within 47 segments. */
	remove(IMAGE);
	ASSERT_EC(0, _os9_format_image(IMAGE, DISKIMAGE_RAW, 0, 255, 18, 18, 2, 256, &cluster_size, "Test", 32, 48, 1, 1,
				       0, 0, 3, one_based, 0, &sectors, &bytes));
	ASSERT("the bitmap has several sectors", sectors > 3 * 2048);
	STEP(free_space(OS9, &before));

	STEP(create(&filler, names[2]));
	for (i = 0; i < 1900 * 256 / CHUNK; i++)
	{
		STEP(put(filler, i * CHUNK, 'C', CHUNK));
	}
	ASSERT_EC(0, _coco_close(filler));

	STEP(create(&paths[0], names[0]));
	STEP(create(&paths[1], names[1]));
	for (i = 0; i < 100; i++)
	{
		if (i == 50)
		{
			ASSERT_EC(0, _coco_delete((char *) names[2]));
		}
		for (f = 0; f < 2; f++)
		{
			STEP(put(paths[f], i * CHUNK, 'A' + f, CHUNK));
		}
	}
	for (f = 0; f < 2; f++)
	{
		static u_char data[CHUNK * 100];
		u_int size = sizeof(data);
		u_int wrong = 0;
		size_t n;

		ASSERT_EC(0, _coco_seek(paths[f], 0, SEEK_SET));
		ASSERT_EC(0, _coco_read(paths[f], data, &size));
		ASSERT_EQUALS(sizeof(data), size);
		for (n = 0; n < sizeof(data); n++)
		{
			wrong += data[n] != 'A' + f;
		}
		ASSERT_EQUALS(0, wrong);
		ASSERT_EC(0, _coco_close(paths[f]));
		ASSERT_EC(0, _coco_delete((char *) names[f]));
	}
	STEP(free_space(OS9, &after));
	ASSERT_EQUALS(before, after);
	remove(IMAGE);
}

/* A path open only for reading sees what another writes to the file. */
void test_reader_sees_file_grow()
{
	size_t t;

	for (t = 0; t < TYPES; t++)
	{
		coco_path_id a, reader, writer;
		static u_char data[CHUNK * 4];
		u_int size, before, i;

		STEP(make_disk(types[t], DISKIMAGE_RAW));
		STEP(create(&a, names[0]));
		STEP(put(a, 0, 'A', 1000));
		ASSERT_EC(0, _coco_close(a));

		ASSERT_EC(0, _coco_open(&reader, (char *) names[0], FAM_READ));
		size = 10;
		ASSERT_EC(0, _coco_read(reader, data, &size));
		ASSERT_EC(0, _coco_gs_size(reader, &before));

		ASSERT_EC(0, _coco_open(&writer, (char *) names[0], RW));
		STEP(put(writer, 1000, 'A', CHUNK));
		STEP(put(writer, 1000 + CHUNK, 'A', 952));
		/* What is already in the reader's sector changes too. */
		STEP(put(writer, 20, 'Z', 4));
		ASSERT_EC(0, _coco_close(writer));

		ASSERT_EC(0, _coco_gs_size(reader, &size));
		ASSERT("the size has grown", size > before && size >= 4000);
		ASSERT_EC(0, _coco_seek(reader, 10, SEEK_SET));
		size = 3990;
		ASSERT_EC(0, _coco_read(reader, data, &size));
		ASSERT_EQUALS(3990, size);
		for (i = 0; i < size; i++)
		{
			ASSERT_EQUALS(i >= 10 && i < 14 ? 'Z' : 'A', data[i]);
		}
		ASSERT_EC(0, _coco_close(reader));
	}
	remove(IMAGE);
}

/* A path to a file that has been deleted doesn't read or write the space, or
   the directory entry or file descriptor, that another file has since been
   given.  Closing it leaves that file alone too. */
void test_deleted_while_open()
{
	size_t t;

	for (t = 0; t < TYPES; t++)
	{
		coco_path_id a, b, reader;
		u_char data[16];
		u_int size, before = 0, after = 0;
		int i;

		STEP(make_disk(types[t], DISKIMAGE_RAW));
		STEP(free_space(types[t], &before));
		STEP(create(&a, names[0]));
		STEP(put(a, 0, 'A', CHUNK));
		ASSERT_EC(0, _coco_open(&reader, (char *) names[0], FAM_READ));
		ASSERT_EC(0, _coco_delete((char *) names[0]));

		size = sizeof(data);
		ASSERT_EC(EOS_PNNF, _coco_read(reader, data, &size));
		ASSERT_EQUALS(0, size);

		STEP(create(&b, names[1]));
		for (i = 0; i < CHUNKS; i++)
		{
			STEP(put(b, i * CHUNK, 'B', CHUNK));
		}
		/* Asked twice, as the first answer must not be forgotten. */
		for (i = 0; i < 2; i++)
		{
			size = sizeof(data);
			ASSERT_EC(EOS_PNNF, _coco_read(reader, data, &size));
			ASSERT_EQUALS(0, size);
			size = sizeof(data);
			ASSERT_EC(EOS_PNNF, _coco_write(a, data, &size));
			ASSERT_EQUALS(0, size);
			size = sizeof(data);
			ASSERT_EC(EOS_PNNF, _coco_readln(reader, data, &size));
			ASSERT_EQUALS(0, size);
			ASSERT_EC(EOS_PNNF, _coco_gs_size(reader, &size));
		}
		ASSERT_EC(0, _coco_close(reader));
		ASSERT_EC(0, _coco_close(a));
		ASSERT_EC(0, _coco_close(b));

		STEP(check(names[1], 'B', CHUNK * CHUNKS));
		ASSERT_EC(0, _coco_delete((char *) names[1]));
		STEP(free_space(types[t], &after));
		ASSERT_EQUALS(before, after);
	}
	remove(IMAGE);
}

/* Deleting an OS-9 file with another link to it leaves the file. */
void test_os9_linked_file_deleted()
{
	coco_path_id a, reader;
	fd_stats fd;
	u_char data[16];
	u_int size = sizeof(data);

	STEP(make_disk(OS9, DISKIMAGE_RAW));
	STEP(create(&a, names[0]));
	STEP(put(a, 0, 'A', CHUNK));
	ASSERT_EC(0, _os9_gs_fd(a->path.os9, sizeof(fd), &fd));
	fd.fd_lnk = 2;
	ASSERT_EC(0, _os9_ss_fd(a->path.os9, sizeof(fd), &fd));
	ASSERT_EC(0, _coco_close(a));

	ASSERT_EC(0, _coco_open(&reader, (char *) names[0], FAM_READ));
	ASSERT_EC(0, _coco_delete((char *) names[0]));
	ASSERT_EC(0, _coco_read(reader, data, &size));
	ASSERT_EQUALS(sizeof(data), size);
	ASSERT_EQUALS('A', data[0]);
	ASSERT_EC(0, _coco_close(reader));
	remove(IMAGE);
}

/* An OS-9 path to a deleted file has spare clusters to give back when it is
   closed, and must not take them from the file that has its descriptor. */
void test_os9_deleted_then_closed()
{
	coco_path_id a, b;
	u_int before = 0, during = 0;

	STEP(make_disk(OS9, DISKIMAGE_RAW));
	STEP(create(&a, names[0]));
	STEP(put(a, 0, 'A', CHUNK));
	ASSERT_EC(0, _coco_delete((char *) names[0]));
	STEP(create(&b, names[1]));
	STEP(put(b, 0, 'B', 300));
	STEP(free_space(OS9, &before));
	ASSERT_EC(0, _coco_close(a));
	STEP(free_space(OS9, &during));
	ASSERT_EQUALS(before, during);
	STEP(put(b, 300, 'B', 1000));
	ASSERT_EC(0, _coco_close(b));
	STEP(check(names[1], 'B', 1300));
	remove(IMAGE);
}

/* Creating a Disk BASIC file again erases the one there, whose directory entry
   the new file is then given.  Paths to the old file must not use the new one,
   also when the name is cut to fit the entry. */
void test_replaced_while_open()
{
	static const char *const again[] = { IMAGE ",A.DAT", IMAGE ",A.DATA" };
	size_t t;

	for (t = 0; t < sizeof(again) / sizeof(again[0]); t++)
	{
		coco_path_id a, b, reader;
		u_char data[16];
		u_int size;

		STEP(make_disk(DECB, DISKIMAGE_RAW));
		STEP(create(&a, names[0]));
		STEP(put(a, 0, 'A', CHUNK));
		ASSERT_EC(0, _coco_open(&reader, (char *) names[0], FAM_READ));

		STEP(create(&b, again[t]));
		STEP(put(b, 0, 'B', CHUNK));

		size = sizeof(data);
		ASSERT_EC(EOS_PNNF, _coco_read(reader, data, &size));
		size = sizeof(data);
		ASSERT_EC(EOS_PNNF, _coco_write(a, data, &size));
		ASSERT_EC(0, _coco_close(reader));
		ASSERT_EC(0, _coco_close(a));
		ASSERT_EC(0, _coco_close(b));

		STEP(check(names[0], 'B', CHUNK));
	}
	remove(IMAGE);
}

/* A renamed file is still the same file. */
void test_renamed_while_open()
{
	size_t t;

	for (t = 0; t < TYPES; t++)
	{
		coco_path_id a;

		STEP(make_disk(types[t], DISKIMAGE_RAW));
		STEP(create(&a, names[0]));
		STEP(put(a, 0, 'A', CHUNK));
		ASSERT_EC(0, _coco_rename((char *) names[0], "C.DAT"));
		STEP(put(a, CHUNK, 'A', CHUNK));
		ASSERT_EC(0, _coco_close(a));
		STEP(check(names[2], 'A', CHUNK * 2));
	}
	remove(IMAGE);
}

/* A path reads a sector as another left it, not as it was when last read. */
void test_sector_changed_by_another_open()
{
	size_t f;

	for (f = 0; f < IMAGE_FORMATS; f++)
	{
		diskimage_id reader, writer;
		u_char out[256], in[256];
		u_int size = sizeof(in);
		int pass;

		remove(IMAGE);
		ASSERT_EC(0, _diskimage_create(IMAGE, image_formats[f], 1, 35, 256, 18, 0, 0, 0xFF));
		ASSERT_EC(0, _diskimage_open(&reader, IMAGE, FAM_READ));
		ASSERT_EC(0, _diskimage_open(&writer, IMAGE, RW));
		for (pass = 0; pass < 3; pass++)
		{
			memset(out, 0x11 * (pass + 1), sizeof(out));
			ASSERT_EC(0, _diskimage_write_sector(writer, 3, 0, 5, out, sizeof(out)));
			ASSERT_EC(0, _diskimage_read_sector(reader, 3, 0, 5, in, &size));
			ASSERT_MEM_EQUALS(out, in, sizeof(in));
		}
		ASSERT_EC(0, _diskimage_close(reader));
		ASSERT_EC(0, _diskimage_close(writer));
	}
	remove(IMAGE);
}

/* Protecting a file is for paths opened after that.  One already open to write
   still can, whatever the filesystem. */
static void protect_while_open(_path_type type)
{
	coco_path_id writer = NULL, other = NULL;
	u_char byte = 0;
	u_int size = 1;
	error_code ec;

	STEP(make_disk(type, DISKIMAGE_RAW));
	STEP(create(&writer, names[0]));
	STEP(put(writer, 0, 1, CHUNK));

	ASSERT_EC(0, _coco_open(&other, (char *) names[0], FAM_WRITE | FAM_ATTRIBUTES));
	ASSERT_EC(0, _coco_ss_attr(other, FAP_READ));
	ASSERT_EC(0, _coco_close(other));

	STEP(put(writer, CHUNK, 1, CHUNK));

	/* OS-9 refuses to open it, and the others to write to it. */
	ec = _coco_open(&other, (char *) names[0], RW);
	if (type != OS9)
	{
		ASSERT_EQUALS(0, ec);
		ec = _coco_write(other, &byte, &size);
		ASSERT_EC(0, _coco_close(other));
	}
	ASSERT_EQUALS(EOS_FNA, ec);

	ASSERT_EC(0, _coco_close(writer));
	STEP(check(names[0], 1, CHUNK * 2));
	if (type != OS9)
	{
		ASSERT_EC(EOS_FNA, _coco_delete((char *) names[0]));
	}
	remove(IMAGE);
}

static void test_protected_while_open(void)
{
	STEP(protect_while_open(OS9));
	STEP(protect_while_open(DRAGONDOS));
	STEP(protect_while_open(FLEX));
}

int main()
{
	RUN(test_sector_changed_by_another_open);
	RUN(test_files_growing_in_turn);
	RUN(test_delete_and_create_while_open);
	RUN(test_cut_by_another_path);
	RUN(test_os9_large_bitmap);
	RUN(test_reader_sees_file_grow);
	RUN(test_deleted_while_open);
	RUN(test_replaced_while_open);
	RUN(test_os9_linked_file_deleted);
	RUN(test_os9_deleted_then_closed);
	RUN(test_renamed_while_open);
	RUN(test_protected_while_open);
	return TEST_REPORT();
}
