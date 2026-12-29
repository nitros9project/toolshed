/********************************************************************
 * cocochars.h - Color Computer characters as Unicode
 *
 * Showing a byte as a Color Computer would takes two steps: the operating
 * system turns the byte into a screen code, then the video chip draws the
 * screen code.  Only the second is here.  For the first, see
 * _decb_screen_code() for Disk BASIC.
 ********************************************************************/
#ifndef	_COCOCHARS_H
#define	_COCOCHARS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <cocotypes.h>

typedef enum
{
	COCO_DISPLAY_NONE,
	COCO_DISPLAY_VDG,		/* MC6847, 32 columns */
	COCO_DISPLAY_VDG_T1_INVERSE,	/* MC6847T1, 32 columns, lowercase off */
	COCO_DISPLAY_VDG_T1_LC,		/* MC6847T1, 32 columns, lowercase on */
	COCO_DISPLAY_GIME_VDG_INVERSE,	/* CoCo 3, 32 columns, lowercase off */
	COCO_DISPLAY_GIME_VDG_LC,	/* CoCo 3, 32 columns, lowercase on */
	COCO_DISPLAY_GIME_HR		/* CoCo 3, 40 or 80 columns */
} coco_display;

#define COCO_GLYPH_NO_COLOR	-1

typedef struct
{
	const char *utf8;	/* the character */
	int color;		/* of a block, on black: 0 (green) to 7 (orange), or COCO_GLYPH_NO_COLOR */
	int inverse;		/* drawn in inverse video */
} coco_glyph;

/* Large enough for any glyph with its terminal sequences. */
#define COCO_GLYPH_TEXT_MAX	40

/* The display with this name in any case, or COCO_DISPLAY_NONE. */
coco_display _coco_display_from_name(const char *name);

/* What a display draws for a screen code. */
coco_glyph _coco_screen_glyph(coco_display display, u_char screen_code);

/* A glyph as text.  The color and inverse video are kept only if it is for a
   terminal.  Returns the length, as snprintf() does. */
int _coco_glyph_text(const coco_glyph *glyph, int terminal, char *text, size_t capacity);

/* Prepare standard output for UTF-8.  Returns nonzero if it is a terminal
   that takes color sequences.  Call _coco_terminal_end() when done. */
int _coco_terminal_start(void);
void _coco_terminal_end(void);

#ifdef __cplusplus
}
#endif

#endif	/* _COCOCHARS_H */
