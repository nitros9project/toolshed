/********************************************************************
 * libdecbsrec.c - S-Record encode and decode routines.
 *
 * $Id$
 ********************************************************************/
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "decbpath.h"

#define BLOCK_QUANTUM 256
#define PREAMBLE 0x00
#define POSTAMBLE 0xff


/* Input: Binary segmented machine language file
   Output: S-Record text file

   Each block becomes S1 records of up to 32 bytes, and the postamble an S9
   record with the exec address.  A file that ends after a block, with no
   postamble, has no S9 record.  Anything that isn't a block or a postamble,
   or a block longer than the rest of the file, is refused.
*/

error_code _decb_srec_encode(unsigned char *in_buffer, int in_size,
			     char **out_buffer, u_int * out_size)
{
	error_code ec = 0;
	size_t buffer_size;
	int in_buffer_position;
	int length, address, count;
	u_char checksum, type;

	*out_size = 0;
	*out_buffer = malloc(BLOCK_QUANTUM);
	if (*out_buffer == NULL)
	{
		return EOS_MF;
	}
	buffer_size = BLOCK_QUANTUM;
	(*out_buffer)[0] = '\0';

	in_buffer_position = 0;

	/* Output S1 records (data) */
	while (in_buffer_position < in_size)
	{
		int i;
		u_char buffer[32];

		type = in_buffer[in_buffer_position];
		if (type == POSTAMBLE)
		{
			break;
		}
		if (type != PREAMBLE)
		{
			fprintf(stderr,
				"S-record encode: $%02X at offset %d is not a block or a postamble\n",
				type, in_buffer_position);
			return EOS_IA;
		}
		if (in_size - in_buffer_position < 5)
		{
			fprintf(stderr,
				"S-record encode: the block header at offset %d is cut short\n",
				in_buffer_position);
			return EOS_IA;
		}
		in_buffer_position++;

		length = in_buffer[in_buffer_position++] << 8;
		length += in_buffer[in_buffer_position++];
		address = in_buffer[in_buffer_position++] << 8;
		address += in_buffer[in_buffer_position++];

		if (length > in_size - in_buffer_position)
		{
			fprintf(stderr,
				"S-record encode: the block at offset %d says it is %d bytes, but only %d are left\n",
				in_buffer_position - 5, length,
				in_size - in_buffer_position);
			return EOS_IA;
		}

		while (length > 0)
		{
			count = 0;

			if ((ec =
			     _decb_buffer_sprintf(out_size, out_buffer,
						  &buffer_size, "S1")) != 0)
				return ec;

			while ((count < 32) && (length > 0))
			{
				buffer[count++] =
					in_buffer[in_buffer_position++];
				length--;
			}

			checksum = 0xff;
			checksum -= count + 3;
			if ((ec =
			     _decb_buffer_sprintf(out_size, out_buffer,
						  &buffer_size, "%2.2X",
						  count + 3)) != 0)
				return ec;

			checksum -= (address >> 8) & 0xff;
			checksum -= (address >> 0) & 0xff;
			if ((ec =
			     _decb_buffer_sprintf(out_size, out_buffer,
						  &buffer_size, "%4.4X",
						  address & 0xffff)) != 0)
				return ec;

			for (i = 0; i < count; i++)
			{
				checksum -= buffer[i];
				if ((ec =
				     _decb_buffer_sprintf(out_size,
							  out_buffer,
							  &buffer_size,
							  "%2.2X",
							  buffer[i])) != 0)
					return ec;
			}

			if ((ec =
			     _decb_buffer_sprintf(out_size, out_buffer,
						  &buffer_size, "%2.2X\n",
						  checksum)) != 0)
				return ec;

			address += count;
		}
	}

	/* Output S9 record (execution address) */

	if (in_buffer_position < in_size)
	{
		int postvar = 0;

		if (in_size - in_buffer_position < 5)
		{
			fprintf(stderr,
				"S-record encode: the postamble at offset %d is cut short\n",
				in_buffer_position);
			return EOS_IA;
		}
		in_buffer_position++;

		checksum = 0xff;
		count = 0;
		postvar = in_buffer[in_buffer_position++] << 8;
		postvar += in_buffer[in_buffer_position++];
		address = in_buffer[in_buffer_position++] << 8;
		address += in_buffer[in_buffer_position++];

		checksum -= count + 0x03;
		checksum -= (address >> 8) & 0xff;
		checksum -= (address >> 0) & 0xff;

		if (postvar != 0)
			fprintf(stderr,
				"ignoring non-null post-amble word: %04x\n",
				postvar);

		if ((ec =
		     _decb_buffer_sprintf(out_size, out_buffer, &buffer_size,
					  "S9%2.2X%4.4X%2.2X\n", count + 3,
					  address, checksum)) != 0)
			return ec;
	}

	return ec;
}

/* Input: Binary single record machine language file
   Output: S-Record text file
*/

error_code _decb_srec_encode_sr(unsigned char *in_buffer, int in_size,
				int start_address, int exec_address,
				char **out_buffer, u_int * out_size)
{
	error_code ec = 0;
	u_char *newbuffer;

	/* A block's length is 16 bits. */
	if (in_size < 0 || in_size > 0xffff)
	{
		fprintf(stderr,
			"_decb_srec_encode_sr: %d bytes is too long for one block\n",
			in_size);
		return EOS_IA;
	}

	/* Convert single record file into a single segment multiple record file */

	newbuffer = malloc(in_size + 10);

	if (newbuffer == NULL)
	{
		fprintf(stderr,
			"_decb_srec_encode_sr: memory allocation failed\n");
		return EOS_MF;
	}

	newbuffer[0] = PREAMBLE;
	newbuffer[1] = (in_size >> 8) & 0xff;
	newbuffer[2] = (in_size >> 0) & 0xff;
	newbuffer[3] = (start_address >> 8) & 0xff;
	newbuffer[4] = (start_address >> 0) & 0xff;
	memcpy(&(newbuffer[5]), in_buffer, in_size);
	newbuffer[in_size + 5] = POSTAMBLE;
	newbuffer[in_size + 6] = 0;
	newbuffer[in_size + 7] = 0;
	newbuffer[in_size + 8] = (exec_address >> 8) & 0xff;
	newbuffer[in_size + 9] = (exec_address >> 0) & 0xff;

	/* Now send it to multiple record encoding */
	ec = _decb_srec_encode(newbuffer, in_size + 10, out_buffer, out_size);

	free(newbuffer);

	return ec;
}


/* One S-record: its type, and the bytes after its count (the address, the
   data and the checksum). */
typedef struct
{
	int type;
	int count;
	u_char bytes[255];
	int line;
} srec_record;


static int hex_value(u_char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;

	return -1;
}


static int hex_byte(const u_char *in_buffer, int in_size, int position)
{
	int high, low;

	if (position + 1 >= in_size)
		return -1;
	high = hex_value(in_buffer[position]);
	low = hex_value(in_buffer[position + 1]);
	if (high < 0 || low < 0)
		return -1;

	return (high << 4) | low;
}


/* Read the next record from *position, skipping blank lines.  The result is
   1 for a record, 0 at the end of the text, or an error code (negated). */
static int srec_next(const u_char *in_buffer, int in_size, int *position,
		     int *line, srec_record *record)
{
	int i, value, sum;

	/* Skip blank space and the ends of lines. */
	while (*position < in_size && (isspace(in_buffer[*position]) || in_buffer[*position] == 0x1A))
	{
		if (in_buffer[*position] == '\n')
			(*line)++;
		(*position)++;
	}
	if (*position >= in_size)
		return 0;

	record->line = *line;
	if ((in_buffer[*position] != 'S' && in_buffer[*position] != 's')
	    || *position + 1 >= in_size || !isdigit(in_buffer[*position + 1]))
	{
		fprintf(stderr, "S-record line %d: not an S-record\n", *line);
		return -EOS_IA;
	}
	record->type = in_buffer[*position + 1] - '0';
	*position += 2;

	record->count = hex_byte(in_buffer, in_size, *position);
	if (record->count < 0)
	{
		fprintf(stderr, "S-record line %d: no byte count\n", *line);
		return -EOS_IA;
	}
	*position += 2;
	sum = record->count;

	for (i = 0; i < record->count; i++)
	{
		value = hex_byte(in_buffer, in_size, *position);
		if (value < 0)
		{
			fprintf(stderr,
				"S-record line %d: it has fewer bytes than its count of %d\n",
				*line, record->count);
			return -EOS_IA;
		}
		record->bytes[i] = (u_char) value;
		sum += value;
		*position += 2;
	}

	/* The line must end here. */
	if (*position < in_size && !isspace(in_buffer[*position]) && in_buffer[*position] != 0x1A)
	{
		fprintf(stderr,
			"S-record line %d: it has more than its count of %d bytes\n",
			*line, record->count);
		return -EOS_IA;
	}

	if ((sum & 0xff) != 0xff)
	{
		fprintf(stderr, "S-record line %d: bad checksum\n", *line);
		return -EOS_CRC;
	}

	switch (record->type)
	{
	case 0:
	case 5:
	case 6:
		break;

	case 1:
	case 9:
		/* An address and a checksum, at least. */
		if (record->count < 3)
		{
			fprintf(stderr,
				"S-record line %d: a count of %d is too short for an S%d record\n",
				*line, record->count, record->type);
			return -EOS_IA;
		}
		break;

	case 2:
	case 3:
	case 7:
	case 8:
		fprintf(stderr,
			"S-record line %d: S%d records have addresses wider than 16 bits\n",
			*line, record->type);
		return -EOS_IA;

	default:
		fprintf(stderr, "S-record line %d: S%d is not a record type\n",
			*line, record->type);
		return -EOS_IA;
	}

	return 1;
}


/* Input: S-Record text file
   Output: Segmented binary machine language file

   Each S1 record becomes a block, and the S9 record the postamble; with no
   S9 record, the first S1 record's address is the exec address.  S0, S5
   and S6 records are skipped, and anything after S9 is ignored.  A line that
   isn't an S-record, a bad checksum, or no S1 record at all is an error.
*/

error_code _decb_srec_decode(unsigned char *in_buffer, int in_size,
			     u_char ** out_buffer, u_int * out_size)
{
	srec_record record;
	int pass, position, line, result;
	int start_address = -1, exec_address = -1;
	u_int out_position = 0;

	*out_buffer = NULL;
	*out_size = 0;

	/* The first pass checks the records and sizes the binary, the second
	   writes it. */
	for (pass = 0; pass < 2; pass++)
	{
		position = 0;
		line = 1;
		out_position = 0;

		while ((result = srec_next(in_buffer, in_size, &position, &line, &record)) == 1)
		{
			int address;

			if (record.type != 1 && record.type != 9)
			{
				continue;
			}
			address = (record.bytes[0] << 8) | record.bytes[1];

			if (record.type == 9)
			{
				exec_address = address;
				break;
			}

			if (start_address == -1)
				start_address = address;

			if (pass == 1)
			{
				u_char *out = *out_buffer + out_position;

				out[0] = PREAMBLE;
				out[1] = 0;
				out[2] = (u_char) (record.count - 3);
				out[3] = (u_char) (address >> 8);
				out[4] = (u_char) address;
				memcpy(out + 5, record.bytes + 2, record.count - 3);
			}
			out_position += 5 + (record.count - 3);
		}

		if (result < 0)
		{
			free(*out_buffer);
			*out_buffer = NULL;
			*out_size = 0;
			return -result;
		}

		if (pass == 0)
		{
			if (out_position == 0)
			{
				fprintf(stderr,
					"_decb_srec_decode: no S1 records, so no binary.\n");
				return EOS_IA;
			}

			*out_size = out_position + 5;	/* and the postamble */
			*out_buffer = malloc(*out_size);
			if (*out_buffer == NULL)
			{
				fprintf(stderr,
					"_decb_srec_decode: memory allocation failed.\n");
				*out_size = 0;
				return EOS_MF;
			}
		}
	}

	if (exec_address == -1)
		exec_address = start_address;

	(*out_buffer)[out_position++] = POSTAMBLE;
	(*out_buffer)[out_position++] = 0;
	(*out_buffer)[out_position++] = 0;
	(*out_buffer)[out_position++] = (exec_address >> 8) & 0xff;
	(*out_buffer)[out_position++] = (exec_address >> 0) & 0xff;

	return 0;
}
