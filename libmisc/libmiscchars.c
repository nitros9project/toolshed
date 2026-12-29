/********************************************************************
 * libmiscchars.c - Color Computer characters as Unicode
 *
 * The VDG characters follow the tables that came with the proposal to add
 * them to Unicode (L2/19-025).  There are none for the GIME's 40 and 80
 * column screens, so those were read from its character ROM.
 ********************************************************************/
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "cocochars.h"

#define UP_ARROW	"\xE2\x86\x91"
#define LEFT_ARROW	"\xE2\x86\x90"
#define BROKEN_BAR	"\xC2\xA6"

/* Screen characters 0x20 to 0x7F: ASCII, but for the arrows, 0x60 and 0x7F,
   and the vertical bar, which is drawn with a gap. */
static const char *const ascii[] = {
	" ", "!", "\"", "#", "$", "%", "&", "'", "(", ")", "*", "+", ",", "-", ".", "/",
	"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ":", ";", "<", "=", ">", "?",
	"@", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O",
	"P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "[", "\\", "]", UP_ARROW, LEFT_ARROW,
	"^", "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o",
	"p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "{", BROKEN_BAR, "}", "~", "_"
};

/* The four low bits light the upper left, upper right, lower left and lower
   right quarters, from the highest bit down. */
static const char *const blocks[16] = {
	"\xC2\xA0",		/* no-break space */
	"\xE2\x96\x97", "\xE2\x96\x96", "\xE2\x96\x84",
	"\xE2\x96\x9D", "\xE2\x96\x90", "\xE2\x96\x9E", "\xE2\x96\x9F",
	"\xE2\x96\x98", "\xE2\x96\x9A", "\xE2\x96\x8C", "\xE2\x96\x99",
	"\xE2\x96\x80", "\xE2\x96\x9C", "\xE2\x96\x9B", "\xE2\x96\x88"
};

/* The GIME's characters 0x00 to 0x1F. */
static const char *const international[32] = {
	"\xC3\x87", "\xC3\xBC", "\xC3\xA9", "\xC3\xA2",	/* C cedilla, u diaeresis, e acute, a circumflex */
	"\xC3\xA4", "\xC3\xA0", "\xC3\xA5", "\xC3\xA7",	/* a diaeresis, a grave, a ring, c cedilla */
	"\xC3\xAA", "\xC3\xAB", "\xC3\xA8", "\xC3\xAF",	/* e circumflex, e diaeresis, e grave, i diaeresis */
	"\xC3\xAE", "\xC3\x9F", "\xC3\x84", "\xC3\x85",	/* i circumflex, sharp s, A diaeresis, A ring */
	"\xC3\xB3", "\xC3\xA6", "\xC3\x86", "\xC3\xB4",	/* o acute, ae, AE, o circumflex */
	"\xC3\xB6", "\xC3\xB8", "\xC3\xBB", "\xC3\xB9",	/* o diaeresis, o stroke, u circumflex, u grave */
	"\xC3\x98", "\xC3\x96", "\xC3\x9C", "\xC2\xA7",	/* O stroke, O diaeresis, U diaeresis, section */
	"\xC2\xA3", "\xC2\xB1", "\xC2\xB0", "\xC6\x92"	/* pound, plus-minus, degree, florin */
};

/* The nearest of a terminal's 256 colors: green, yellow, blue, red, buff,
   cyan, magenta and orange. */
static const int terminal_colors[8] = { 46, 226, 21, 160, 231, 43, 201, 208 };


coco_display _coco_display_from_name(const char *name)
{
	static const struct
	{
		const char *name;
		coco_display display;
	} names[] = {
		{"vdg", COCO_DISPLAY_VDG},
		{"vdg-t1-inverse", COCO_DISPLAY_VDG_T1_INVERSE},
		{"vdg-t1-lc", COCO_DISPLAY_VDG_T1_LC},
		{"gime-vdg-inverse", COCO_DISPLAY_GIME_VDG_INVERSE},
		{"gime-vdg-lc", COCO_DISPLAY_GIME_VDG_LC},
		{"gime-hr", COCO_DISPLAY_GIME_HR}
	};
	size_t i;

	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
	{
		if (strcasecmp(name, names[i].name) == 0)
		{
			return names[i].display;
		}
	}

	return COCO_DISPLAY_NONE;
}


coco_glyph _coco_screen_glyph(coco_display display, u_char screen_code)
{
	coco_glyph glyph = { NULL, COCO_GLYPH_NO_COLOR, 0 };

	if (display == COCO_DISPLAY_GIME_HR)
	{
		/* The top bit isn't used. */
		screen_code &= 0x7F;
		glyph.utf8 = screen_code < 0x20 ? international[screen_code] : ascii[screen_code - 0x20];
	}
	else if (screen_code >= 0x80)
	{
		glyph.utf8 = blocks[screen_code & 0x0F];
		glyph.color = (screen_code >> 4) & 0x07;
	}
	else if (screen_code < 0x20
		 && (display == COCO_DISPLAY_VDG_T1_LC || display == COCO_DISPLAY_GIME_VDG_LC))
	{
		glyph.utf8 = ascii[screen_code + 0x40];
	}
	else
	{
		/* 64 characters, first inverse then normal.  Each 64 are in the
		   order 0x40 to 0x5F, 0x20 to 0x3F. */
		glyph.inverse = screen_code < 0x40;
		screen_code &= 0x3F;
		glyph.utf8 = ascii[screen_code < 0x20 ? screen_code + 0x20 : screen_code - 0x20];
	}

	return glyph;
}


int _coco_glyph_text(const coco_glyph *glyph, int terminal, char *text, size_t capacity)
{
	if (terminal && glyph->color != COCO_GLYPH_NO_COLOR)
	{
		/* The unlit part of a block is black. */
		return snprintf(text, capacity, "\033[38;5;%d;48;5;16m%s\033[0m",
				terminal_colors[glyph->color & 0x07], glyph->utf8);
	}
	if (terminal && glyph->inverse)
	{
		return snprintf(text, capacity, "\033[7m%s\033[0m", glyph->utf8);
	}

	return snprintf(text, capacity, "%s", glyph->utf8);
}
