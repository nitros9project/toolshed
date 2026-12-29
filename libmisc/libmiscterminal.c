/********************************************************************
 * libmiscterminal.c - Prepare a terminal for UTF-8 and color
 ********************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cocochars.h"

#ifdef _WIN32

#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING	0x0004
#endif

/* The console outlives the program, so it is put back as it was. */
static HANDLE console = INVALID_HANDLE_VALUE;
static DWORD console_mode;
static UINT console_code_page;

int _coco_terminal_start(void)
{
	HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

	if (console != INVALID_HANDLE_VALUE)
	{
		_coco_terminal_end();
	}

	/* This fails for a file or a pipe. */
	if (!GetConsoleMode(output, &console_mode))
	{
		return 0;
	}

	fflush(stdout);
	console = output;
	console_code_page = GetConsoleOutputCP();
	SetConsoleOutputCP(CP_UTF8);

	/* Windows before 10 has no color sequences. */
	return SetConsoleMode(console, console_mode | ENABLE_PROCESSED_OUTPUT
			      | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
}

void _coco_terminal_end(void)
{
	if (console != INVALID_HANDLE_VALUE)
	{
		fflush(stdout);
		SetConsoleMode(console, console_mode);
		SetConsoleOutputCP(console_code_page);
		console = INVALID_HANDLE_VALUE;
	}
}

#else

#include <unistd.h>

int _coco_terminal_start(void)
{
	const char *term = getenv("TERM");

	return isatty(fileno(stdout)) && term != NULL && *term != '\0' && strcmp(term, "dumb") != 0;
}

void _coco_terminal_end(void)
{
}

#endif
