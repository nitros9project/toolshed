/* Regression tests for miscellaneous utilities. */

#include <stdlib.h>
#include <string.h>

#include "tinytest.h"
#include "queue.h"
#include "cocotypes.h"
#include "cococonv.h"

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

	return TEST_REPORT();
}
