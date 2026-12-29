/* Regression tests for miscellaneous utilities. */

#include <stdlib.h>
#include <string.h>

#include "tinytest.h"
#include "queue.h"
#include "cocotypes.h"
#include "cococonv.h"
#include "cocopath.h"
#include "cocochars.h"
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include "testposix.h"

static void check_delete_position(int count, int position)
{
	NodeType head = NULL;
	NodeType target, node;
	int values[] = {10, 20, 30};
	int remaining[3];
	int i, ec, remaining_count = 0;
	int terminated;

	for (i = 0; i < count; i++)
	{
		ec = qAddNode(&head, &values[i], sizeof(values[i]));
		ASSERT_EQUALS(0, ec);
	}

	target = head;
	for (i = 0; i < position; i++)
	{
		target = qGetNextNode(target);
	}
	ec = qDeleteNode(&head, target);

	/* Save the remaining sequence and release the queue before asserting. */
	for (node = head; node != NULL && remaining_count < 3;
	     node = qGetNextNode(node))
	{
		remaining[remaining_count++] = *(int *)node->data;
	}
	terminated = node == NULL;
	while (head != NULL)
	{
		qDeleteLastNode(&head);
	}

	ASSERT_EQUALS(0, ec);
	ASSERT_EQUALS(count - 1, remaining_count);
	ASSERT("remaining queue must terminate", terminated);
	for (i = 0; i < remaining_count; i++)
	{
		ASSERT_EQUALS(values[i < position ? i : i + 1], remaining[i]);
	}
}

static void test_delete_tail(void)
{
	check_delete_position(3, 2);
}

static void test_delete_head(void)
{
	check_delete_position(3, 0);
}

static void test_delete_middle(void)
{
	check_delete_position(3, 1);
}

static void test_delete_only_node(void)
{
	check_delete_position(1, 0);
}

static void test_int4_unsigned_values(void)
{
	u_char bytes[][4] = {
		{0x00, 0x00, 0x00, 0x00},
		{0x12, 0x34, 0x56, 0x78},
		{0x7f, 0xff, 0xff, 0xff},
		{0x80, 0x00, 0x00, 0x00},
		{0x89, 0xab, 0xcd, 0xef},
		{0xff, 0xff, 0xff, 0xff}
	};
	unsigned int expected[] = {
		0x00000000U, 0x12345678U, 0x7fffffffU,
		0x80000000U, 0x89abcdefU, 0xffffffffU
	};
	unsigned int actual;
	size_t i;

	for (i = 0; i < sizeof(expected) / sizeof(expected[0]); i++)
	{
		actual = int4(bytes[i]);
		ASSERT_EQUALS(expected[i], actual);
	}
}

/* Run NativeToDECB on a copy of 'in' and compare with 'expected'.  The
   outputs start as values the function must overwrite. */
static void check_native_to_decb(const char *in, const char *expected)
{
	u_int in_size = (u_int) strlen(in);
	u_int expected_size = (u_int) strlen(expected);
	char *source = malloc(in_size + 1);
	char *out = NULL;
	u_int out_size = 0xFFFFFFFFU;
	int same;

	ASSERT("source buffer", source != NULL);
	memcpy(source, in, in_size + 1);

	NativeToDECB(source, in_size, &out, &out_size);
	free(source);

	ASSERT("NativeToDECB must set the new buffer", out != NULL);
	same = out_size == expected_size
		&& memcmp(expected, out, expected_size) == 0;
	free(out);

	ASSERT_EQUALS(expected_size, out_size);
	ASSERT("translated text", same);
}

static void test_native_to_decb_unix(void)
{
	check_native_to_decb("10 PRINT\n20 END\n", "10 PRINT\r20 END\r");
}

static void test_native_to_decb_dos(void)
{
	check_native_to_decb("10 PRINT\r\n20 END\r\n", "10 PRINT\r20 END\r");
}

/* Text with no line end at all, such as a one-line file without a final
   newline, used to leave the outputs unset. */
static void test_native_to_decb_no_line_end(void)
{
	check_native_to_decb("PRINT \"HI\"", "PRINT \"HI\"");
}

/* Text that already has CoCo line ends used to leave the outputs unset. */
static void test_native_to_decb_cr_only(void)
{
	check_native_to_decb("10 PRINT\r20 END\r", "10 PRINT\r20 END\r");
}

/* A CR before the first LF made the whole buffer count as CR-only text,
   so the LFs that followed were left in. */
static void test_native_to_decb_cr_before_lf(void)
{
	check_native_to_decb("A\rB\nC\n", "A\rB\rC\r");
}

/* In DOS text, a lone LF still ends a line; it used to be dropped, joining
   two lines into one. */
static void test_native_to_decb_dos_with_lone_lf(void)
{
	check_native_to_decb("A\r\nB\nC\r\n", "A\rB\rC\r");
}

/* An all-blank Disk BASIC or cassette name must not make
   DECBStringToCString read the byte before the name. */
static void test_decb_string_blank_name(void)
{
	u_char *name = malloc(8);
	u_char ext[3] = {' ', ' ', ' '};
	u_char out[13];

	ASSERT("name buffer", name != NULL);
	memset(name, ' ', 8);
	memset(out, 'x', sizeof(out));
	DECBStringToCString(name, ext, out);
	free(name);

	ASSERT_STRING_EQUALS("", (char *) out);
}

static void test_decb_string_round_trip(void)
{
	u_char name[8], ext[3];
	u_char out[13];

	CStringToDECBString(name, ext, (u_char *) "HELLO.BAS");
	ASSERT_MEM_EQUALS("HELLO   ", name, 8);
	ASSERT_MEM_EQUALS("BAS", ext, 3);
	DECBStringToCString(name, ext, out);
	ASSERT_STRING_EQUALS("HELLO.BAS", (char *) out);

	CStringToDECBString(name, ext, (u_char *) "A");
	DECBStringToCString(name, ext, out);
	ASSERT_STRING_EQUALS("A", (char *) out);
}

/* Every OS-9 permission bit has a host bit of its own, so converting there
   and back keeps them all; the directory bit picks the kind of file. Windows
   has no permissions for others, so there only the owner's are kept. */
static void test_permissions_round_trip(void)
{
	int attrs, unix_perms, back;
#if defined(WIN32)
	const int kept = FAP_READ | FAP_WRITE | FAP_EXEC;
#else
	const int kept = FAP_READ | FAP_WRITE | FAP_EXEC | FAP_PREAD | FAP_PWRITE | FAP_PEXEC;
#endif

	for (attrs = 0; attrs < 0x40; attrs++)
	{
		unix_perms = CoCoToUnixPerms(attrs);
		back = UnixToCoCoPerms(unix_perms);
		ASSERT_EQUALS(attrs & kept, back);
		ASSERT("a file", S_ISREG(unix_perms));
	}
	ASSERT("a directory", S_ISDIR(CoCoToUnixPerms(FAP_DIR | FAP_READ)));
	ASSERT_EQUALS(S_IRUSR | S_IWUSR, CoCoToUnixPerms(FAP_READ | FAP_WRITE) & 0777);
	ASSERT_EQUALS(FAP_EXEC, UnixToCoCoPerms(S_IFREG | S_IXUSR));
#if !defined(WIN32)
	ASSERT_EQUALS(S_IRUSR | S_IWUSR | S_IROTH, CoCoToUnixPerms(FAP_READ | FAP_WRITE | FAP_PREAD) & 0777);
	ASSERT_EQUALS(FAP_EXEC | FAP_PEXEC, UnixToCoCoPerms(S_IFREG | S_IXUSR | S_IXOTH));
	/* Group bits have no OS-9 counterpart. */
	ASSERT_EQUALS(0, UnixToCoCoPerms(S_IRGRP | S_IWGRP | S_IXGRP));
#endif
}

/* Each OS-9 error that has a host errno comes back as itself. */
static void test_error_round_trip(void)
{
	error_code codes[] = {EOS_FNA, EOS_PNNF, EOS_BMODE, EOS_FAE, EOS_PTHFUL, EOS_DF, EOS_BPNAM};
	size_t i;

	for (i = 0; i < sizeof(codes) / sizeof(codes[0]); i++)
	{
		ASSERT_EQUALS(codes[i], UnixToCoCoError(CoCoToUnixError(codes[i])));
	}
	ASSERT_EQUALS(0, CoCoToUnixError(0));
	ASSERT_EQUALS(-1, CoCoToUnixError(EOS_EOF));

	ASSERT_EQUALS(0, UnixToCoCoError(0));
	ASSERT_EQUALS(EOS_FNA, UnixToCoCoError(EPERM));
	ASSERT_EQUALS(EOS_FNA, UnixToCoCoError(ENOTDIR));
	ASSERT_EQUALS(EOS_PNNF, UnixToCoCoError(EIO));
	ASSERT_EQUALS(EOS_PTHFUL, UnixToCoCoError(EMFILE));
	ASSERT_EQUALS(EOS_BMODE, UnixToCoCoError(EROFS));
	/* Others pass through unchanged. */
	ASSERT_EQUALS(EINTR, UnixToCoCoError(EINTR));
}

/* An OS-9 string ends with the byte whose top bit is set. */
static void test_os9_strings(void)
{
	u_char name[8] = "ABC";
	u_char one[2] = { 'Z' | 0x80, 'Q' };
	u_char longer[8] = { 'A', 'B', 'C' | 0x80, 'D', 'E', 0 };

	CStringToOS9String(name);
	ASSERT_MEM_EQUALS("AB\xC3", name, 3);
	ASSERT_EQUALS(3, OS9Strlen(name));
	OS9StringToCString(name);
	ASSERT_STRING_EQUALS("ABC", (char *) name);

	ASSERT_EQUALS(1, OS9Strlen(one));
	ASSERT_EQUALS(3, OS9Strlen(longer));
	OS9StringToCString(longer);
	ASSERT_STRING_EQUALS("ABC", (char *) longer);
}

/* Blanks after a short extension are not part of the name. */
static void test_decb_string_short_extension(void)
{
	u_char name[8], ext[3];
	u_char out[13];

	CStringToDECBString(name, ext, (u_char *) "README.T");
	ASSERT_MEM_EQUALS("README  ", name, 8);
	ASSERT_MEM_EQUALS("T  ", ext, 3);
	DECBStringToCString(name, ext, out);
	ASSERT_STRING_EQUALS("README.T", (char *) out);

	CStringToDECBString(name, ext, (u_char *) "FULLNAME.EX");
	DECBStringToCString(name, ext, out);
	ASSERT_STRING_EQUALS("FULLNAME.EX", (char *) out);
}

/* Put the environment's SOURCE_DATE_EPOCH back as it was. */
static void restore_epoch(const char *saved)
{
	if (saved != NULL)
	{
		setenv("SOURCE_DATE_EPOCH", saved, 1);
	}
	else
	{
		unsetenv("SOURCE_DATE_EPOCH");
	}
}

/* With SOURCE_DATE_EPOCH set to a time, every timestamp is that time, in
   UTC, so builds are the same wherever they run. Without it, or with a value
   that isn't a time, they are the time given, in local time. */
static void test_source_date_epoch(void)
{
	char saved_value[64];
	const char *saved = getenv("SOURCE_DATE_EPOCH");
	char os9time[5];
	time_t given = 1234567890;	/* 2009-02-13 23:31:30 UTC */
	time_t now, got;
	struct tm *local;
	const char *bad[] = {"", "12abc", "-5"};
	size_t i;
	int ok;

	if (saved != NULL)
	{
		strncpy(saved_value, saved, sizeof(saved_value) - 1);
		saved_value[sizeof(saved_value) - 1] = '\0';
		saved = saved_value;
	}

	setenv("SOURCE_DATE_EPOCH", "1000000000", 1);	/* 2001-09-09 01:46:40 UTC */
	got = GetSafeTimestamp();
	UnixToOS9Time(given, os9time);
	restore_epoch(saved);
	ASSERT_EQUALS(1000000000, (long long) got);
	ASSERT_EQUALS(101, os9time[0]);
	ASSERT_EQUALS(9, os9time[1]);
	ASSERT_EQUALS(9, os9time[2]);
	ASSERT_EQUALS(1, os9time[3]);
	ASSERT_EQUALS(46, os9time[4]);

	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
	{
		setenv("SOURCE_DATE_EPOCH", bad[i], 1);
		now = time(NULL);
		got = GetSafeTimestamp();
		UnixToOS9Time(given, os9time);
		restore_epoch(saved);
		ok = got >= now && got - now < 60;
		ASSERT("a value that isn't a time is ignored", ok);
		local = localtime(&given);
		ASSERT("so is a local time", local != NULL);
		ASSERT_EQUALS(local->tm_year, os9time[0]);
		ASSERT_EQUALS(local->tm_mon + 1, os9time[1]);
		ASSERT_EQUALS(local->tm_mday, os9time[2]);
		ASSERT_EQUALS(local->tm_hour, os9time[3]);
		ASSERT_EQUALS(local->tm_min, os9time[4]);
	}
}

/* Draw screen codes one after another, as they'd be sent to a file or to a
   terminal. */
static const char *draw(coco_display display, int first, int last, int terminal)
{
	static char text[256 * COCO_GLYPH_TEXT_MAX];
	size_t length = 0;
	int code;

	text[0] = '\0';
	for (code = first; code <= last; code++)
	{
		coco_glyph glyph = _coco_screen_glyph(display, code);

		length += _coco_glyph_text(&glyph, terminal, text + length, sizeof(text) - length);
		if (length >= sizeof(text))
		{
			return "too long";
		}
	}

	return text;
}

/* The nonbreaking space is spelled out, as it looks like any other. */
#define BLOCKS	"\xC2\xA0" "▗▖▄▝▐▞▟▘▚▌▙▀▜▛█"
#define CAPITALS	"@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]↑←"
#define SYMBOLS	" !\"#$%&'()*+,-./0123456789:;<=>?"
#define LOWERCASE	"^abcdefghijklmnopqrstuvwxyz{|}~_"

void test_screen_glyphs()
{
	static const coco_display vdgs[] = { COCO_DISPLAY_VDG, COCO_DISPLAY_VDG_T1_INVERSE, COCO_DISPLAY_VDG_T1_LC,
		COCO_DISPLAY_GIME_VDG_INVERSE, COCO_DISPLAY_GIME_VDG_LC };
	int i, code;

	for (i = 0; i < 5; i++)
	{
		int lowercase = vdgs[i] == COCO_DISPLAY_VDG_T1_LC || vdgs[i] == COCO_DISPLAY_GIME_VDG_LC;
		const char *low = lowercase ? LOWERCASE : CAPITALS;

		ASSERT_STRING_EQUALS(low, draw(vdgs[i], 0x00, 0x1F, 0));
		ASSERT_STRING_EQUALS(SYMBOLS, draw(vdgs[i], 0x20, 0x3F, 0));
		ASSERT_STRING_EQUALS(CAPITALS, draw(vdgs[i], 0x40, 0x5F, 0));
		ASSERT_STRING_EQUALS(SYMBOLS, draw(vdgs[i], 0x60, 0x7F, 0));

		for (code = 0; code < 0x100; code++)
		{
			coco_glyph glyph = _coco_screen_glyph(vdgs[i], code);
			int inverse = code < 0x40 && (code >= 0x20 || !lowercase);

			ASSERT_EQUALS(inverse, glyph.inverse);
			ASSERT_EQUALS(code < 0x80 ? COCO_GLYPH_NO_COLOR : (code - 0x80) / 16, glyph.color);
		}
		for (code = 0x80; code < 0x100; code += 16)
		{
			ASSERT_STRING_EQUALS(BLOCKS, draw(vdgs[i], code, code + 15, 0));
		}
	}

	for (code = 0; code < 0x100; code += 0x80)
	{
		ASSERT_STRING_EQUALS("ÇüéâäàåçêëèïîßÄÅóæÆôöøûùØÖÜ§£±°ƒ", draw(COCO_DISPLAY_GIME_HR, code, code + 0x1F, 1));
		ASSERT_STRING_EQUALS(SYMBOLS CAPITALS LOWERCASE, draw(COCO_DISPLAY_GIME_HR, code + 0x20, code + 0x7F, 1));
	}
}

void test_glyph_terminal_sequences()
{
	/* An inverse A, a normal A, a green block and an orange one. */
	ASSERT_STRING_EQUALS("\033[7mA\033[0m", draw(COCO_DISPLAY_VDG, 0x01, 0x01, 1));
	ASSERT_STRING_EQUALS("A", draw(COCO_DISPLAY_VDG, 0x41, 0x41, 1));
	ASSERT_STRING_EQUALS("\033[38;5;46;48;5;16m▗\033[0m", draw(COCO_DISPLAY_VDG, 0x81, 0x81, 1));
	ASSERT_STRING_EQUALS("\033[38;5;208;48;5;16m█\033[0m", draw(COCO_DISPLAY_VDG, 0xFF, 0xFF, 1));
}

void test_display_names()
{
	ASSERT_EQUALS(COCO_DISPLAY_VDG, _coco_display_from_name("vdg"));
	ASSERT_EQUALS(COCO_DISPLAY_VDG_T1_INVERSE, _coco_display_from_name("vdg-t1-inverse"));
	ASSERT_EQUALS(COCO_DISPLAY_VDG_T1_LC, _coco_display_from_name("vdg-t1-lc"));
	ASSERT_EQUALS(COCO_DISPLAY_GIME_VDG_INVERSE, _coco_display_from_name("GIME-VDG-Inverse"));
	ASSERT_EQUALS(COCO_DISPLAY_GIME_VDG_LC, _coco_display_from_name("gime-vdg-lc"));
	ASSERT_EQUALS(COCO_DISPLAY_GIME_HR, _coco_display_from_name("gime-hr"));
	ASSERT_EQUALS(COCO_DISPLAY_NONE, _coco_display_from_name(""));
	ASSERT_EQUALS(COCO_DISPLAY_NONE, _coco_display_from_name("vdg-t1"));
}

int main(void)
{
	RUN(test_delete_tail);
	RUN(test_delete_head);
	RUN(test_delete_middle);
	RUN(test_delete_only_node);
	RUN(test_int4_unsigned_values);
	RUN(test_native_to_decb_unix);
	RUN(test_native_to_decb_dos);
	RUN(test_native_to_decb_no_line_end);
	RUN(test_native_to_decb_cr_only);
	RUN(test_native_to_decb_cr_before_lf);
	RUN(test_native_to_decb_dos_with_lone_lf);
	RUN(test_decb_string_blank_name);
	RUN(test_decb_string_round_trip);
	RUN(test_permissions_round_trip);
	RUN(test_error_round_trip);
	RUN(test_os9_strings);
	RUN(test_decb_string_short_extension);
	RUN(test_source_date_epoch);
	RUN(test_screen_glyphs);
	RUN(test_glyph_terminal_sequences);
	RUN(test_display_names);

	return TEST_REPORT();
}
