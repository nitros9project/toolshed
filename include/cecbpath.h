/********************************************************************
 * cecbpath.h -Cassette BASIC path definitions header file
 *
 * $Id$
 ********************************************************************/

#ifndef	_CECBPATH_H
#define	_CECBPATH_H

#include <math.h>
#ifdef __cplusplus
extern "C" {
#endif

#define CAS_FILE_EXTENSION ".cas"
#define WAV_FILE_EXTENSION ".wav"
#define C10_FILE_EXTENSION ".c10"

#include "util.h"

/* File descriptor */
/* Cassette BASIC doesn't have a file descriptor per se, but we use this structure as one. */

typedef struct _cecb_dir_entry
{
//	u_char	magic1;
//		/* 0x55
//		*/
//	u_char	magic2;
//		/* 0x3c
//		*/
//	u_char block_type;
//		/* 0x00 for directory entries
//		*/
//	u_char block_length;
//		/* Number of bytes that follow
//		*/
	u_char	filename[8];
		/* Left justified, space filled
		*/
	u_char	file_type;
		/* 00 - BASIC
		   01 - BASIC Data
		   02 - Machine Language program
		   03 - Text Editor Source
		*/
	u_char	ascii_flag;
		/* 00 - Binary file
		   FF - ASCII file
		*/
	u_char	gap_flag;
		/* 00 - No gap
		   FF - gap
		*/
	u_char	ml_load_address1;
	u_char	ml_load_address2;
		/* Machine language load address
		*/
	u_char	ml_exec_address1;
	u_char	ml_exec_address2;
		/* Machine language execution address
		*/
//	u_char	checksum;
//		/* 8 bit checksum from block_type thru ml_exec_address, inclusive
//		*/
//	u_char	magic3;
//		/* 0x55
//		*/
} cecb_dir_entry;

typedef struct
{
	u_char	file_type;		/* 0 = BASIC program, 1 = BASIC data file,
	                           2 = M/L program, 3 = Text editor source file */
	u_char	data_type;		/* 0 = Binary, 255 = ASCII */
	u_char	gap_flag;		/* 0 = No Gap, 255 = Gap */
	int		ml_load_address;
	int		ml_exec_address;
} cecb_file_stat, *Cecb_file_stat;

typedef enum { NONE=0, CAS, C10, WAV } _tape_type;

typedef union
{
	unsigned char uc_value;
	short s_value;
	int i_value;
	double d_value;
} value_union;

typedef struct _cecb_path_id
{
	int				mode;					/* access mode */
	_tape_type		tape_type;				/* true for WAV files, false for CAS files */
	char			*imgfile;				/* pointer to image file */
	char			filename[8];			/* Filename requested */
	cecb_dir_entry  dir_entry;
	unsigned int	filepos;				/* file position */
	int				israw;					/* No file I/O possible, just get/set blocks */
	long			play_at;				/* Sample or bit to begin reading */
	unsigned char	data[256];				/* Current blocks data */
	unsigned char	block_type;				/* The block type of held data */
	unsigned char   block_cksum;			/* Block checksum encoded into the data stream */
	unsigned char   block_cksum_calc;		/* Block checksum calculated from data */
	int				current_pointer;		/* Current location in current block */
	unsigned char	length;					/* Length of data in above block */
	int				eof_flag;				/* End of file flag. Set when last block read */
	long			cas_start_byte;			/* Byte where file starts */
	unsigned char	cas_start_bit;			/* Bit where file starts.  Fist bit of block type. */
	long			cas_current_byte;		/* byte position in CAS file */
	unsigned char   cas_current_bit;		/* bit position in byte of CAS file */
	long            cas_total_bytes;        /* number of bytes in CAS file */
	unsigned char	cas_byte;				/* current byte read from file */
	unsigned int	wav_riff_size;
	unsigned short	wav_audioFormat;		/* Format from WAV file */
	long			wav_data_start;			/* File position of start of data chunk */
	int				wav_data_length;		/* Length of data chunk */
	long			wav_total_samples;		/* Tot number of samples in data */
	unsigned int	wav_sample_rate;		/* Sample rate of WAV file */
	unsigned short  wav_bits_per_sample;	/* bits per sample of WAV file */
	int				wav_mode;				/* 0 - unaligned */
											/* 1 - found leader */
	long			wav_start_sample;		/* Sample where file starts. Fist bit of block type. */
	long			wav_current_sample;		/* Current sample position in WAV file */
	double			wav_ratio_high;			/* Calculated high ratio */
	double			wav_ratio_low;			/* Calculated low ratio */
	value_union		wav_zero_high;
	value_union		wav_zero_low;
	long			wav_crossings[5];		/* Sample position of last five zero crossings. */
	int				wav_low_sample_count,
					wav_high_sample_count;
	int				wav_average_sample_count;	/* Bit Deliniation */
	value_union		wav_ss1, wav_ss2;		/* Previous and current samples */
	unsigned char	*buffer_1200,			/* WAV data used for writing */
					*buffer_2400;
	size_t          buffer_1200_length,
					buffer_2400_length;
	long			extra_chunks_buffer_size;
	char			*extra_chunks_buffer;
	FILE			*fd;					/* file path pointer */
} *cecb_path_id;

error_code _cecb_bulkerase(char *path, int sample_rate, int bits_per_sample, double silence_length);
error_code _cecb_create(cecb_path_id *path, char *pathlist, int mode, int file_type, int data_type, int gap, int ml_load_address, int ml_exec_address);
error_code _cecb_open(cecb_path_id *path, char *pathlist, int mode );
error_code _cecb_close(cecb_path_id path);
error_code _cecb_seek(cecb_path_id path, long pos, int mode);
error_code _cecb_parse_cas( cecb_path_id path );
error_code _cecb_parse_riff( cecb_path_id path );
error_code _cecb_read( cecb_path_id path, void *buffer, u_int *size );
error_code _cecb_readln(cecb_path_id path, void *buffer, u_int *size);
error_code _cecb_gs_fd(cecb_path_id path, cecb_file_stat *stat);
error_code _cecb_gs_eof(cecb_path_id path);
error_code _cecb_gs_pos(cecb_path_id path, u_int *pos);
error_code _cecb_read_next_dir_entry( cecb_path_id path, cecb_dir_entry *dir_entry );
error_code _cecb_ncpy_name(cecb_dir_entry e, u_char *name, size_t len);
error_code _cecb_read_next_block( cecb_path_id path, unsigned char *block_type, unsigned char *block_length, unsigned char *data  );
error_code _cecb_read_bits( cecb_path_id path, int count, unsigned char *result );
error_code _cecb_read_bits_wav( cecb_path_id path, int count, unsigned char *result );
error_code _cecb_read_bits_cas( cecb_path_id path, int count, unsigned char *result );
error_code _cecb_write_cas_data( cecb_path_id path, char *buffer, int total_length);
int _cecb_write_wav_audio(cecb_path_id path, char *buffer, int total_length);
int _cecb_write_wav_audio_repeat_byte(cecb_path_id path, int length, char byte);
error_code _cecb_write(cecb_path_id path, void *buffer, unsigned int *size);
error_code _cecb_write_block( cecb_path_id path, unsigned char block_type, unsigned char *data, int length );
error_code _cecb_write_leader( cecb_path_id path );
error_code _cecb_write_silence( cecb_path_id path, double length );
int _cecb_write_wav_audio(cecb_path_id path, char *buffer, int total_length);
int _cecb_write_wav_audio_repeat_byte(cecb_path_id path, int length, char byte);
int _cecb_write_wav_repeat_byte(cecb_path_id path, int length, unsigned char byte);
int _cecb_write_wav_repeat_short(cecb_path_id path, int length, short bytes);
error_code _cecb_detoken(unsigned char *in_buffer, int in_size, char **out_buffer, u_int * out_size);
error_code _cecb_entoken(unsigned char *in_buffer, int in_size, unsigned char **out_buffer, u_int * out_size, int path_type);
long next_zero_crossing(cecb_path_id path);
error_code position_tape(cecb_path_id path, long sample_position);
void advance_to_next_leader(cecb_path_id path, double timeout, double min_length);
error_code create_sinusoidal_write_buffers(cecb_path_id path);

/* Signal level of a run of WAV samples. Levels are fractions of full
   scale (1.0), so 20 * log10() of one is its level in dBFS. */
typedef struct
{
	long	sample_count;		/* samples measured */
	double	peak_positive;		/* highest sample, 0 or more */
	double	peak_negative;		/* lowest sample, 0 or less */
	double	dc_offset;			/* mean of the samples */
	double	rms;				/* RMS about the mean, so DC is left out */
	long	window_count;		/* RMS windows measured */
	double	window_rms_min;		/* quietest window */
	double	window_rms_max;		/* loudest window */
	long	clipped;			/* samples at the format's lowest or highest value */
} cecb_wav_level;

error_code _cecb_wav_level(cecb_path_id path, long start, long end, double window_seconds, cecb_wav_level *level);
double _cecb_level_db(double level);

/* WAV and CAS global settings copied by _cecb_open and _cecb_create */
extern double cecb_ratio;
extern double cecb_threshold;
extern double cecb_zero_adjust;
// extern _wave_parity cecb_wave_parity;
extern long cecb_start_sample;
extern int cecb_suggest_mc10;


#include <cocopath.h>

#ifdef __cplusplus
}
#endif

#endif	/* _CECBPATH_H */
