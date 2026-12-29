/********************************************************************
 * libdecbscreen.c - Bytes as Disk BASIC puts them on the screen
 ********************************************************************/
#include "decbpath.h"


/* The screen code BASIC stores to print a byte, or -1 for a control
   character, which it either ignores or acts on (backspace and enter).

   A 32 column screen is written by the routine at $A30A of Color BASIC, and a
   40 or 80 column one by Super Extended Color BASIC, which stores the byte
   as it is. */
int _decb_screen_code(coco_display display, u_char byte)
{
	if (byte < 0x20)
	{
		return -1;
	}
	if (display == COCO_DISPLAY_GIME_HR || byte >= 0x80)
	{
		return byte;
	}
	if (byte < 0x40)
	{
		return byte + 0x40;
	}
	if (byte < 0x60)
	{
		return byte;
	}

	return byte - 0x60;
}
