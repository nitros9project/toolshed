/********************************************************************
 * toolshed.h - ToolShed global header
 *
 * $Id$
 ********************************************************************/
#ifdef __cplusplus
extern "C" {
#endif
#include <cocopath.h>

#define TS_MAXSTR	128


/* ERROR CODES */
#define EOS_BMID		205	/* OS-9's E$BMID: not a usable module */
#define EOS_PADROM		258


const char *TSReportError(error_code te);

error_code TSPadROM(char *pathlist, int padSize, char padChar, int padAtStart);
int TSDirectory(char *pathlist);
int TSIsDirectory(char *pathlist);
error_code TSRename(char *pathlist, char *new_name);
error_code TSDelete(char *pathlist);
error_code TSRBFAttrGet(char *p, char *attr, char *strattr);
error_code TSRBFAttrSet(char *file, int attrSetMask, int attrResetMask, char *attr, char *strattr);
error_code TSMoveFile(char *srcfile, char *dstfile);
/* How TSDSave is to copy */
typedef struct
{
	const char *program;		/* the command as the shell finds it, such as "os9" */
	const char *executable;		/* the path to run instead of program, or NULL */
	int execute;			/* run the commands, not only show them */
	int rewrite;
	int eol_translate;
	int token_translate;
	u_int copy_buffer_size;		/* passed to copy, if not zero */
	int no_directories;		/* the filesystem has none, so a directory is an error */
} ts_dsave_options;

error_code TSDSave(const ts_dsave_options *options, char *source, char *target);
error_code TSCopyFile(char *srcfile, char *dstfile, int eolTranslate, int rewrite, int owner, int owner_set, char *buffer, u_int buffer_size);

/* Give a copied file the source's metadata, as TSCopyFile does once it has
   copied the data: its attributes and dates, with the dates replaced by
   SOURCE_DATE_EPOCH if that is set. */
void TSSetCopiedMetadata(char *dstfile, coco_file_stat *fdesc);

/* Make a filename from a disk image one the host can hold, by changing to
   "_" each character it can't: "/", control characters and those past
   ASCII everywhere, and on Windows also \ : * ? " < > |. */
void TSHostSafeName(char *name);
void NativeToCoCo(char *buffer, u_int size, char **newBuffer, u_int *newSize);
void CoCoToNative(char *buffer, u_int size, char **newBuffer, u_int *newSize);
EOL_Type DetermineEOLType(char *buffer, int size);
int TSMakeDirectory(char *p);
error_code TSRBFFree(char *file, char *dname, u_int *month, u_int *day, u_int *year, u_int *bps, u_int *total_sectors, u_int *bytes_free, u_int *free_sectors, u_int *largest_free_block, u_int *sectors_per_cluster, u_int *largest_count, u_int *sector_count);
error_code TSDECBFree(char *file, u_int *free_granules);

#ifdef __cplusplus
}
#endif
