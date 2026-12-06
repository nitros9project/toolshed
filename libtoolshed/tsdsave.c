/********************************************************************
 * tsdsave.c - Copy the contents of a directory or device
 *
 * dsave doesn't copy anything itself.  It writes the commands that would, and
 * runs them if asked.
 ********************************************************************/
#include <stdlib.h>
#include <string.h>
#ifndef WIN32
#include <sys/wait.h>
#endif

#include <cocotypes.h>
#include <cocopath.h>
#include <toolshed.h>

static int singlequotes;


/* This function escapes the single quote character for later passing to a shell */
static char *EscapePart(char *dest, const char *src)
{
	while (*src != 0)
	{
		if (*src == '\'' && singlequotes)
		{
			*dest++ = '\'';
			*dest++ = '\\';
			*dest++ = '\'';
		}

		*dest++ = *src++;
	}

	*dest = '\0';

	return dest;
}


static char *ShellEscapePath(const char *source, const char *src_path_separator,
			     const u_char * direntry_name_buffer)
{
	char *buffer = malloc((strlen(source) + strlen(src_path_separator) +
			       strlen((const char *) direntry_name_buffer)) * 4 + 1);

	if (buffer != NULL)
	{
		char *p;

		p = EscapePart(buffer, source);
		p = EscapePart(p, src_path_separator);
		EscapePart(p, (const char *) direntry_name_buffer);
	}

	return buffer;
}


/* Run a command, and return its exit status rather than how it is packed in
   the wait status, which would not survive being an exit status itself. */
static error_code run_command(const char *command)
{
#ifdef WIN32
	/* cmd.exe drops the first and last quotes of a command with more than
	   two, so the whole command is quoted once more. */
	char *quoted = malloc(strlen(command) + 3);
	int status;

	if (quoted == NULL)
	{
		return EOS_OM;
	}
	sprintf(quoted, "\"%s\"", command);
	status = system(quoted);
	free(quoted);
#else
	int status = system(command);
#endif

#ifndef WIN32
	if (status != -1 && WIFEXITED(status))
	{
		return WEXITSTATUS(status);
	}
#endif

	return status;
}


/* Show a command, and run it if asked. */
static error_code issue_command(const ts_dsave_options *options, const char *command)
{
	puts(command);

	/* What it runs may print too, and must come after this. */
	fflush(stdout);

	return options->execute ? run_command(command) : 0;
}


/* The names a directory's files have, and those given to its files on the
   host that differ from them. */
typedef struct
{
	char **names;
	size_t count, size;
} name_list;


static int add_name(name_list *list, const char *name)
{
	char *copy;

	if (list->count == list->size)
	{
		size_t size = list->size == 0 ? 32 : list->size * 2;
		char **names = realloc(list->names, size * sizeof(char *));

		if (names == NULL)
		{
			return -1;
		}
		list->names = names;
		list->size = size;
	}
	copy = malloc(strlen(name) + 1);
	if (copy == NULL)
	{
		return -1;
	}
	strcpy(copy, name);
	list->names[list->count++] = copy;

	return 0;
}


static void free_names(name_list *list)
{
	size_t i;

	for (i = 0; i < list->count; i++)
	{
		free(list->names[i]);
	}
	free(list->names);
	list->names = NULL;
	list->count = list->size = 0;
}


/* Hosts may ignore case, so names that differ only in case are the same. */
static int has_name(const name_list *list, const char *name)
{
	size_t i;

	for (i = 0; i < list->count; i++)
	{
		if (strcasecmp(list->names[i], name) == 0)
		{
			return 1;
		}
	}

	return 0;
}


/* Read the names of the files in 'source'. */
static error_code read_names(char *source, name_list *names)
{
	coco_path_id path;
	coco_dir_entry dirent;
	error_code ec = _coco_open(&path, source, FAM_DIR | FAM_READ);

	if (ec != 0)
	{
		return ec;
	}
	while (ec == 0 && _coco_readdir(path, &dirent) == 0)
	{
		u_char name[255];

		_coco_ncpy_name(&dirent, name, sizeof(name));
		if (add_name(names, (const char *) name) != 0)
		{
			ec = EOS_OM;
		}
	}
	_coco_close(path);

	return ec;
}


/* 'name' was changed to be one the host can hold.  If that made it the name
   of another file in the directory, or one already given to a changed name,
   add "~1", "~2" and so on before its extension, so that no file replaces
   another.  Names the host can hold as they are stay as they are. */
static error_code unique_host_name(char *name, size_t size, const name_list *names, name_list *given)
{
	char base[255], ext[255], *dot;
	unsigned int n;

	if (strlen(name) >= sizeof(base))
	{
		return EOS_BPNAM;
	}
	strcpy(base, name);
	ext[0] = '\0';
	dot = strrchr(base, '.');
	if (dot != NULL && dot != base)
	{
		strcpy(ext, dot);
		*dot = '\0';
	}
	for (n = 1; has_name(names, name) || has_name(given, name); n++)
	{
		int length;

		if (n > 9999)
		{
			return EOS_BPNAM;
		}
		length = snprintf(name, size, "%s~%u%s", base, n, ext);
		if (length < 0 || (size_t) length >= size)
		{
			return EOS_BPNAM;
		}
	}

	return add_name(given, name) == 0 ? 0 : EOS_OM;
}


static error_code do_dsave(const ts_dsave_options *options, const char *runner, char *source, char *target)
{
	error_code ec = 0;
	coco_dir_entry dirent;
	char command[2048];
	char sourcePathList[1024];
	coco_path_id sourcePath;
	char *src_path_separator, *dst_path_separator;
	const char *quote = singlequotes ? "'" : "\"";
	_path_type type;
	int host = strchr(target, ',') == NULL;
	name_list names = { NULL, 0, 0 }, given = { NULL, 0, 0 };

	/* On the host, a name changed to one it can hold mustn't become that of
	   another file, so all the names are needed first. */
	if (host)
	{
		ec = read_names(source, &names);
		if (ec != 0)
		{
			free_names(&names);
			return (ec);
		}
	}

	ec = _coco_open(&sourcePath, source, FAM_DIR | FAM_READ);
	if (ec != 0)
	{
		free_names(&names);
		return (ec);
	}

	src_path_separator = "/";

	/* avoid leading slash in path on source image */
	if (source[strlen(source) - 1] == ',')
		src_path_separator = "";

	/* avoid double slash if source is a folder with trailing slash */
	if (strlen(source) > 1 && source[strlen(source) - 1] == '/')
		source[strlen(source) - 1] = '\0';

	_coco_identify_image(target, &type);

	if ((type == OS9) || (type == NATIVE))
		dst_path_separator = "/";
	else
		dst_path_separator = "";

	/* avoid leading slash in path on target image */
	if (target[strlen(target) - 1] == ',')
		dst_path_separator = "";

	/* avoid double slash if source is a folder with trailing slash */
	if (strlen(target) > 1 && target[strlen(target) - 1] == '/')
		target[strlen(target) - 1] = '\0';

	ec = 0;

	while (ec == 0 && _coco_readdir(sourcePath, &dirent) == 0)
	{
		u_char direntry_name_buffer[255];
		char target_name[255];

		_coco_ncpy_name(&dirent, direntry_name_buffer, 255);

		/* The name in the target, which on the host must be one it can
		   hold. */
		strcpy(target_name, (const char *) direntry_name_buffer);
		if (host)
		{
			TSHostSafeName(target_name);
		}

		if ((direntry_name_buffer[0] != '\0')
		    && (direntry_name_buffer[0] != 255)
		    && (strncmp((const char *) direntry_name_buffer, ".", 2)
			!= 0)
		    && (strncmp((const char *) direntry_name_buffer, "..", 3)
			!= 0))
		{
			coco_path_id filePath;
			int isdir = 1;
			int length;

			if (host && strcmp(target_name, (const char *) direntry_name_buffer) != 0)
			{
				ec = unique_host_name(target_name, sizeof(target_name), &names, &given);
				if (ec != 0)
				{
					break;
				}
			}

			length = snprintf(sourcePathList, sizeof(sourcePathList), "%s%s%s", source,
					  src_path_separator, direntry_name_buffer);
			if (length < 0 || (size_t) length >= sizeof(sourcePathList))
			{
				ec = EOS_BPNAM;
				break;
			}

			ec = _coco_open(&filePath, sourcePathList,
					FAM_DIR | FAM_READ);
			if (ec != 0)
			{
				isdir = 0;

				ec = _coco_open(&filePath, sourcePathList,
						FAM_READ);
				if (ec != 0)
				{
					break;
				}
			}

			_coco_close(filePath);

			if (isdir == 1)
			{
				char newTarget[1024];

				/* We've encountered a directory */

				if (options->no_directories)
				{
					fprintf(stderr, "dsave: can't copy directory '%s': this filesystem has no directories\n",
						sourcePathList);
					ec = EOS_BPNAM;
					break;
				}

				/* 1. make directory on target IF target path is relative */
				if (strcmp(target, "/") == 0)
				{
					length = snprintf(newTarget, sizeof(newTarget), "%s%s",
							  dst_path_separator, target_name);
				}
				else
				{
					length = snprintf(newTarget, sizeof(newTarget), "%s%s%s", target,
							  dst_path_separator, target_name);
				}
				if (length < 0 || (size_t) length >= sizeof(newTarget))
				{
					ec = EOS_BPNAM;
					break;
				}

				/* 2. make directory on target */
				length = snprintf(command, sizeof(command), "%s makdir %s%s%s",
						  runner, quote, newTarget, quote);
				if (length < 0 || (size_t) length >= sizeof(command))
				{
					ec = EOS_BPNAM;
					break;
				}

				ec = issue_command(options, command);
				if (ec != 0)
				{
					break;
				}

				/* 3. call this function again */
				ec = do_dsave(options, runner, sourcePathList, newTarget);
			}
			else
			{
				/* We've encountered a file -- just copy */
				char opts[64], *escaped_source, *escaped_dest;

				opts[0] = 0;

				if (options->rewrite)
				{
					strcat(opts, " -r");
				}

				if (options->eol_translate)
				{
					strcat(opts, " -l");
				}

				if (options->token_translate)
				{
					strcat(opts, " -t");
				}

				/* Only some copy commands have this. */
				if (options->copy_buffer_size > 0)
				{
					sprintf(opts + strlen(opts), " -b=%u", options->copy_buffer_size);
				}

				escaped_source = ShellEscapePath(source, src_path_separator, direntry_name_buffer);
				escaped_dest = ShellEscapePath(target, dst_path_separator, (const u_char *) target_name);

				if (escaped_source == NULL || escaped_dest == NULL)
				{
					ec = EOS_OM;
				}
				else
				{
					length = snprintf(command, sizeof(command), "%s copy %s%s%s %s%s%s%s",
							  runner, quote, escaped_source, quote,
							  quote, escaped_dest, quote, opts);
					if (length < 0 || (size_t) length >= sizeof(command))
					{
						ec = EOS_BPNAM;
					}
					else
					{
						ec = issue_command(options, command);
					}
				}

				free(escaped_source);
				free(escaped_dest);
			}
		}
	}

	_coco_close(sourcePath);
	free_names(&names);
	free_names(&given);

	return (ec);
}


/*
 * TSDSave()
 *
 * Copy the contents of a directory or device, using the copy commands of
 * options->executable, or of options->program as the shell finds it.
 */
error_code TSDSave(const ts_dsave_options *options, char *source, char *target)
{
	char runner[1024];

#ifdef WIN32
	/* Commands that are run go to cmd.exe, whatever shell started this one.
	   Those only shown can use single quotes if a Posix-like shell seems to
	   be in use. */
	singlequotes = !options->execute && getenv("SHELL") != NULL;
#else
	singlequotes = 1;
#endif

	if (options->executable == NULL)
	{
		if (strlen(options->program) >= sizeof(runner))
		{
			return EOS_BPNAM;
		}
		strcpy(runner, options->program);
	}
	else
	{
		char *p;

		/* Each character could become four, and it needs quotes. */
		if (strlen(options->executable) * 4 + 3 > sizeof(runner))
		{
			return EOS_BPNAM;
		}
		p = runner;
		*p++ = singlequotes ? '\'' : '"';
		p = EscapePart(p, options->executable);
		*p++ = singlequotes ? '\'' : '"';
		*p = '\0';
	}

	return do_dsave(options, runner, source, target);
}
