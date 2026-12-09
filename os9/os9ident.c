/********************************************************************
 * os9ident.c - OS-9 ident utility
 *
 * $Id$
 ********************************************************************/
#include <stdio.h>
#include <string.h>

#include "cocotypes.h"
#include "cocopath.h"
#include "os9module.h"
#include "util.h"
#include "toolshed.h"


static char const *const types[16] = {
	"???", "Prog", "Subr", "Multi", "Data", "USR 5", "USR 6", "USR 7",
	"USR 8", "USR 9", "USR A", "USR B", "System", "File Manager",
	"Device Driver", "Device Descriptor"
};

static char const *const langs[16] = {
	"Data", "6809 Obj", "Basic09 I-Code", "Pascal P-Code", "C I-Code",
	"Cobol I-Code", "Fortran I-Code", "6309 Obj", "???", "???", "???",
	"???", "???", "???", "???", "???"
};

static int shortFlag = 0;

/* Each module's CRC is its last 3 bytes. */
#define CRC_SIZE	3




/* Help message */
static char const *const helpMessage[] = {
	"Syntax: ident {[<opts>]} {<file> [<...>]} {[<opts>]}\n",
	"Usage:  Display OS-9 module information.\n",
	"Options:\n",
	"     -s    short output\n",
	NULL
};



/* A name or other string at offset in a module of size bytes, made printable.
   An OS-9/6809 string ends with a byte with bit 7 set, an OS-9/68K one with a
   zero byte; either is cut short at the end of the module, or at 79
   characters.  *length is how many bytes of the module it took. */
static char *module_string(const u_char *module, u_int size, u_int offset, int osk, u_int *length)
{
	static char cleaned[80];
	u_int i = 0;

	*length = 0;
	if (offset >= size)
	{
		strcpy(cleaned, "?");
		return cleaned;
	}

	while (offset + i < size && i < sizeof(cleaned) - 1)
	{
		u_char c = module[offset + i];

		if (osk && c == 0)
		{
			break;
		}
		cleaned[i++] = (char) (c & 0x7F);
		if (!osk && (c & 0x80))
		{
			break;
		}
	}
	cleaned[i] = '\0';
	*length = i;

	return cleaned;
}

/* A table entry, or "???" for a value past its end. */
static const char *table_entry(char const *const *table, u_int count, u_int value)
{
	return value < count ? table[value] : "???";
}

static char *modPermission(int perm)
{
	static char tmpBuf[17];
	int i;

	for (i = 0; i < 4; i++)
	{
		sprintf(&tmpBuf[i * 4], "-%c%c%c",
			(perm & 0x4000) ? 'e' : '-',
			(perm & 0x2000) ? 'w' : '-',
			(perm & 0x1000) ? 'r' : '-');
		perm <<= 4;
	}

	return tmpBuf;
}


static void ident_osk(OSK_MODULE_t * mod, u_int module_size)
{
	int i;
	char *name;
	u_char *CRC, *buffer = (u_char *) mod;
	u_int length;
	u_char calccrc[3] = {0xff, 0xff, 0xff};
	error_code crcerror;

	/* gather all information here */
	name = module_string(buffer, module_size, int4(mod->name), 1, &length);
	CRC = &buffer[module_size - CRC_SIZE];
	crcerror = _os9_crc_compute((u_char *) mod, module_size, calccrc);

	if (shortFlag == 1)
	{
		printf("  %3d $%02X%02X $%02X%02X%02X %c %s\n", int2(mod->edit),
		       mod->type, mod->lang, CRC[0], CRC[1], CRC[2],
		       crcerror != 0 ? '.' : '?', name);
		return;
	}

	printf("Header for :      %s\n", name);
	printf("Module size:      $%-8X     #%d\n", module_size, module_size);
	printf("Owner:            %d.%d\n", int2(mod->owner), int2(mod->owner + 2));
	printf("Module CRC :      $%02X%02X%02X       ", CRC[0],
	       CRC[1], CRC[2]);

	if (crcerror != 0 )
	{
		printf( "Good CRC\n" );
	}
	else
	{
		calccrc[0] = 0xff;
		calccrc[1] = 0xff;
		calccrc[2] = 0xff;
		_os9_crc_compute((u_char *) mod, module_size - CRC_SIZE, calccrc);
		calccrc[0] ^= 0xff;
		calccrc[1] ^= 0xff;
		calccrc[2] ^= 0xff;

		printf( "Mismatch calculated: $%02X%02X%02X\n",
			calccrc[0], calccrc[1], calccrc[2]);
	}

	printf("Header Parity:    $%04X         Good parity\n",
	       int2(mod->parity));
	printf("Edition:          $%-8X     #%d\n", int2(mod->edit),
	       int2(mod->edit));
	printf("Ty/La At/Rev      $%02X%02X         $%02X%02X\n", mod->type,
	       mod->lang, mod->attr, mod->revs);
	printf("Permission:       $%-4X         %s\n", int2(mod->accs),
	       modPermission(int2(mod->accs)));

	switch (mod->type)
	{
	case Prgrm:
		i = int4(mod->data.program.exec);
		printf("Exec. off:        $%-8X     #%d\n", i, i);
		i = int4(mod->data.program.mem);
		printf("Data size:        $%-8X     #%d\n", i, i);
		i = int4(mod->data.program.stack);
		printf("Stack size:       $%-8X     #%d\n", i, i);
		i = int4(mod->data.program.idata);
		printf("Init. data off:   $%-8X     #%d\n", i, i);
		i = int4(mod->data.program.irefs);
		printf("Data ref. off:    $%-8X     #%d\n", i, i);
		printf("Prog Mod");
		break;
	case Devic:
		printf("Dev Descr");
		break;
	case Drivr:
		printf("Dev Drv");
		break;
	case FlMgr:
		printf("File Mngr");
		break;
	case Systm:
		printf("System Mod");
		break;
	case Traplib:
		printf("Trap Hnlr");
		break;
	default:
		printf("%s", table_entry(types, 16, mod->type));
		break;
	}
	printf(", %s", (mod->lang == Objct) ? "68000 obj" : table_entry(langs, 16, mod->lang));

	if (mod->attr & 0x80)
		printf(", Sharable");
	if (mod->attr & 0x40)
		printf(", Sticky Module");
	if (mod->attr & 0x20)
		printf(", System State Process");
	printf("\n");
}


static void ident_os9(OS9_MODULE_t * mod, u_int module_size)
{
	char *name;
	u_char *CRC, *buffer = (u_char *) mod;
	int i, typelang, attrev, hdrparity;
	u_int name_offset, length;
	u_char edition;
	u_char calccrc[3] = {0xff, 0xff, 0xff};
	error_code crcerror;

	/* gather all information here; the edition follows the name */
	name_offset = INT(mod->name);
	name = module_string(buffer, module_size, name_offset, 0, &length);
	hdrparity = mod->parity;
	CRC = &buffer[module_size - CRC_SIZE];
	edition = name_offset + length < module_size ? buffer[name_offset + length] : 0;
	typelang = mod->tyla;
	attrev = mod->atrv;
	crcerror = _os9_crc_compute((u_char *) mod, module_size, calccrc);

	if (shortFlag == 1)
	{
		char CRCindicator;

		if (crcerror != 0)
		{
			CRCindicator = '.';
		}
		else
		{
			CRCindicator = '?';
		}

		printf("  %3d $%02X $%02X%02X%02X %c %s\n", edition, typelang,
		       CRC[0], CRC[1], CRC[2], CRCindicator, name);
		return;
	}

	printf("Header for : %s\n", name);
	printf("Module size: $%X  #%d\n", module_size, module_size);
	printf("Module CRC : $%02X%02X%02X ", CRC[0], CRC[1], CRC[2]);

	if (crcerror != 0 )
	{
		printf( "(Good)\n" );
	}
	else
	{
		calccrc[0] = 0xff;
		calccrc[1] = 0xff;
		calccrc[2] = 0xff;
		_os9_crc_compute((u_char *) mod, module_size - CRC_SIZE, calccrc);
		calccrc[0] ^= 0xff;
		calccrc[1] ^= 0xff;
		calccrc[2] ^= 0xff;

		printf( "(Mismatch calculated: $%02X%02X%02X)\n",
			calccrc[0], calccrc[1], calccrc[2]);
	}

	printf("Hdr parity : $%02X\n", hdrparity);

	switch ((mod->tyla & TYPE_MASK) >> 4)
	{
	case Drivr:
	case Prgrm:
		i = INT(mod->data.program.exec);
		printf("Exec. off  : $%04X  #%d\n", i, i);
		i = INT(mod->data.program.mem);
		printf("Data size  : $%04X  #%d\n", i, i);
		break;

	case Devic:
		printf("File Mgr   : %s\n",
		       module_string(buffer, module_size, INT(mod->data.descriptor.fmgr), 0, &length));
		printf("Driver     : %s\n",
		       module_string(buffer, module_size, INT(mod->data.descriptor.driver), 0, &length));
		break;

	case NULL_TYPE:
	case TYPE_6:
	case TYPE_7:
	case TYPE_8:
	case TYPE_9:
	case TYPE_A:
	case Traplib:
	case Systm:
		break;
	}

	printf("Edition    : $%02X  #%d\n", edition, edition);
	printf("Ty/La At/Rv: $%02X $%02x\n", typelang, attrev);
	printf("%s mod, ", types[(typelang & TYPE_MASK) >> 4]);
	printf("%s, ", langs[typelang & LANG_MASK]);
	printf("%s, %s\n", (attrev & ReEnt) ? "re-ent" : "non-share",
	       (attrev & Modprot) ? "R/W" : "R/O");
	printf("\n");
}


/* Show each module in a file, from the start, until something that isn't a
   module.  A module whose header is damaged, or that the file cuts short,
   stops it with an error. */
static int do_ident(char **argv, char *filename)
{
	error_code ec = 0;
	coco_path_id path;
	u_char *data;
	u_int file_size, size, offset = 0;


	ec = _coco_open(&path, filename, FAM_READ);

	if (ec != 0)
	{
		fprintf(stderr, "%s: error %d opening file %s\n", argv[0], ec, filename);
		return (ec);
	}

	ec = _coco_gs_size(path, &file_size);
	if (ec != 0)
	{
		_coco_close(path);
		fprintf(stderr, "%s: error %d reading file %s\n", argv[0], ec, filename);
		return (ec);
	}

	data = malloc(file_size > 0 ? file_size : 1);
	if (data == NULL)
	{
		_coco_close(path);
		fprintf(stderr, "%s: cannot allocate memory\n", argv[0]);
		return (EOS_MF);
	}

	size = file_size;
	ec = file_size > 0 ? _coco_read(path, data, &size) : 0;
	_coco_close(path);
	if (ec == 0 && size != file_size)
	{
		ec = EOS_EOF;
	}
	if (ec != 0)
	{
		free(data);
		fprintf(stderr, "%s: error %d reading file %s\n", argv[0], ec, filename);
		return (ec);
	}

	while (ec == 0 && offset < file_size)
	{
		u_char *module = data + offset;
		u_int left = file_size - offset;
		int is_os9 = left >= 2 && module[0] == OS9_ID0 && module[1] == OS9_ID1;
		int is_osk = left >= 2 && module[0] == OSK_ID0 && module[1] == OSK_ID1;
		u_int header = is_osk ? OSK_HEADER_SIZE : OS9_HEADER_SIZE;
		u_int module_size;
		u_int parity;

		if (!is_os9 && !is_osk)
		{
			fprintf(stderr, "Not OS9 module, skipping.\n\n");
			break;
		}

		if (left < header)
		{
			fprintf(stderr, "%s: the module at offset %u of %s is cut short in its header\n",
				argv[0], offset, filename);
			ec = EOS_EOF;
			break;
		}

		parity = is_osk ? _osk_header((OSK_MODULE_t *) module) : _os9_header((OS9_MODULE_t *) module);
		if (parity != (is_osk ? 0xFFFFu : 0xFFu))
		{
			if (is_osk)
				fprintf(stderr, "Bad header parity.  Expected 0xFFFF, got 0x%04X\n\n", parity);
			else
				fprintf(stderr, "Bad header parity.  Expected 0xFF, got 0x%02X\n\n", parity);
			ec = EOS_BMID;
			break;
		}

		module_size = is_osk ? (u_int) int4(((OSK_MODULE_t *) module)->size)
				     : (u_int) int2(((OS9_MODULE_t *) module)->size);
		if (module_size < header + CRC_SIZE)
		{
			fprintf(stderr, "%s: the module at offset %u of %s says it is %u bytes, too small for its header and CRC\n",
				argv[0], offset, filename, module_size);
			ec = EOS_BMID;
			break;
		}
		if (module_size > left)
		{
			printf("Module short.  Expected 0x%04X, got 0x%04X\n\n", module_size, left);
			ec = EOS_EOF;
			break;
		}

		if (is_osk)
			ident_osk((OSK_MODULE_t *) module, module_size);
		else
			ident_os9((OS9_MODULE_t *) module, module_size);

		offset += module_size;
	}

	free(data);


	return (ec);
}


int os9ident(int argc, char **argv)
{
	error_code ec = 0;
	int i;
	char *p = NULL;


	if (argv[1] == NULL)
	{
		show_help(helpMessage);
		return (0);
	}


	/* Walk command line for options */

	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			for (p = &argv[i][1]; *p != '\0'; p++)
			{
				switch (*p)
				{
				case 's':
					shortFlag = 1;
					break;

				case '?':
				case 'h':
					show_help(helpMessage);
					return (0);

				default:
					fprintf(stderr,
						"%s: unknown option '%c'\n",
						argv[0], *p);
					return (EOS_IA);
				}
			}
		}
	}


	/* walk command line for pathnames */

	for (i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			continue;
		}
		else
		{
			p = argv[i];
		}

		ec = do_ident(argv, p);

		if (ec != 0)
		{
			break;
		}
	}


	return (ec);
}
