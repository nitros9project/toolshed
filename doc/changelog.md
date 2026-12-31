# ToolShed Changelog

## [v2.8.0] - 2026-12-31

### New Features & Enhancements

* **FLEX support**: Added `libflex` and the `cflex` utility for formatting disks, managing files and their protection, and inspecting FLEX images, with FLEX text translation and binary file decoding. Reads raw images with short or padded track 0, and JVC, VDK, DMK and SDF images, and is integrated with `libcoco`, `cocofuse` and the `info` filesystem report. Copies keep random files, protection and dates (`#124`, `#128`, `#136`, `#155`).
* **FLEX boot disks**: Added `cflex gen`, which makes a double density FLEX disk boot on the Color Computer with `RUN "FLEX"`, laid out as FHL's PUTLDR and LINK lay it out, with ToolShed's own FLEX.BAS and loader. Tested by booting FHL Color FLEX 5.0 in MAME.
* **FLEX disk checks**: Added `cflex check` and `_flex_check`, which follow the directory, every file and the free chain, and report sectors in two chains or in none, files whose chains, record numbers or random file maps disagree with their directory entries, and a free chain that disagrees with the SIR.
* **FLEX filenames**: A file whose name FLEX wouldn't make, such as `A*B.TXT`, can now be read, copied, renamed and deleted by the name its directory entry has; it used to be refused as a badly formed pathname, which also stopped `cflex dsave` there. Files copied to the host, by `copy` into a folder or by `dsave`, get "_" in place of characters the host can't hold, using the new `TSHostSafeName`. If two names become the same, `dsave` gives the changed one "~1", "~2" and so on, so no file replaces another.
* **HFE images**: `libdiskimage` reads, writes and creates HFE version 1 images (HxC Floppy Emulator, FlashFloppy), so every command that takes a disk image works on them, and `decb dskini`, `os9 format`, `dgndos dskinit` and `cflex dskinit` accept `-fhfe` or a `.hfe` extension. MFM and FM tracks are decoded from their bit cells, single density at either rate, and a sector write encodes the new data and CRC in place with the clock bits at both ends kept valid. New images are 250 kbit/s and 300 rpm, laid out as hxcfe writes them (`#143`).
* **DMK track length**: The four format commands take `-L<len>` to set the length of each DMK track, and `-Lhfe` for the 6400 bytes a track has after a round trip through HFE, so DMK images made by ToolShed compare equal to converted ones. The extra bytes lengthen gap 4 only (`#143`).
* **`decb fstat` LOADM files**: For a binary M/L program, `decb fstat` lists each LOADM block's start address and length, in hexadecimal and decimal, and the exec address. A symbol table that EDTASM's `/WS` switch appends after the postamble is listed too, with macros and undefined or multiply defined symbols marked; other bytes there, or a table with a name that isn't printable, are only counted.
* **Disk image creation**: Added `_diskimage_create_ex`, which can make DMK and SDF images with a single density track 0, or every track single density, and sector numbers that carry on across the second side, as FLEX disks need.
* **`decb dir -u`**: `-u=<display>` shows the names in a directory as Disk BASIC does on `vdg`, `vdg-t1-inverse`, `vdg-t1-lc`, `gime-vdg-inverse`, `gime-vdg-lc` or `gime-hr`, using Unicode: block graphics, arrows, inverse video and the Color Computer 3's accented letters, rather than octal numbers. Colors and inverse video are shown on a terminal only. Without the option nothing changes.
* **`cecb score`**: Grades each file on a WAV capture from 0 to 100 by how surely a Color Computer would load it, and says what limits it. It reads the capture as Color BASIC does, with a model of the cassette input and of BASIC's read routines, rather than with ToolShed's own decoder. `-Pcoco1` and `-Pcoco2` use levels measured on real machines, and add the range of playback levels at which each file reads (`#146`, `#148`, `#150`).
* **`cecb leader` levels**: Each leader's peak and RMS level in dBFS, crest factor, level range, DC offset and count of clipped samples are now shown, with only the precision the samples support (`#147`).
* **`os9 format` sector numbers and single density**: `-I` sets the number of each track's first sector, for each side if need be. It is now 0 for `-k` and for a short track 0, as OS-9/68K machines and the Dragon Beta need, and 1 otherwise. `-sd` makes DMK and SDF images single density, and `-sd0` does so for track 0 only (`#127`).
* **macOS Quick Look extension**: Pressing Space on a disk image in the Finder shows its format, track layout and directory. It is in `gui/quicklook`, to be built from source (`#137`).
* **DiskShed on macOS**: Disk images dropped on DiskShed's icon are opened, and DiskShed is listed under Open With for them (`#139`).

### Bug Fixes

* **`dump -h`**: `-h` now shows the help, as it does for other commands, in `os9`, `decb`, `cecb`, `dgndos` and `cflex`. It used to leave out the header, with a warning since 2020 to use `-t` instead. A script that still uses `-h` for that needs `-t`. (SourceForge bug 15)
* **`os9 modbust`**: A module whose size is smaller than its header no longer makes modbust write past its buffer, and one that says it is bigger than the rest of the file, or whose name doesn't end inside it, is refused rather than read past. OS-9/68K names, which end with a zero byte, are read as such. A module named with a `/`, or `..`, is not written outside the current directory. A module that can't be written out is now an error.
* **`os9 padrom`**: Write errors, such as a full disk image, are reported instead of ignored, and so is running out of memory with `-b`. The error names the file. A pad size or `-c` value that isn't one is refused, and the library's `TSPadROM` refuses a negative size instead of padding nearly 4 GiB.
* **`os9 id`**: An image name too long for its buffer no longer overflows it, a sector 0 that can't be read is reported instead of shown as garbage, and a disk name that fills all 32 bytes is no longer shown with the bytes after it. An error opening an image is reported once.
* **`cecb bulkerase`**: Names ending in `.cas` or `.c10` now make an empty CAS image, as the help says and the library does; they used to be skipped as not WAV files. An image that can't be made is now an error, and a `-b` other than 8, 16, 24 or 32, a `-s` of 0 or less, or a negative `-l` is refused instead of making a broken WAV file.
* **`cecb fstat`**: A file that can't be opened makes fstat fail wherever it is on the command line; only the last file used to count. A path whose type can't be read is now closed.
* **Cassette files added to a CAS image**: A file written after another on a CAS or C10 image now starts on a byte of its own. It used to start on the last bit of the image, so it and every file after it were one bit out of step with the image's bytes, which tools that read CAS images a byte at a time can't follow.
* **`cecb copy` to a name already on the tape**: Copying to `tape,NAME` when NAME was already there took it for a directory and added the source's name to it, so `copy text tape.cas,TXT` a second time wrote a file called `TXTtext`. `_cecb_open` now refuses to open a file as a directory, as `_decb_open` does.
* **`cecb` exit status**: An unknown command now exits with 1 instead of 0, and an error code past 255 or below 0, such as copy's -1, exits with 1 rather than with only its low 8 bits.
* **Truncating host files on Windows**: `_native_truncate` did nothing on Windows, so `cecb bulkerase` left the old contents of an existing image there. It now changes the file's size with `_chsize_s`.
* **`os9 ident`**: Modules are no longer read into a fixed 64 KiB buffer, so an OS-9/68K module bigger than that, or a 6809 module whose size is smaller than its header, can't run past it. A size past the end of the file, a broken header parity or a too-small size is now an error rather than exit status 0, and names and device descriptor strings are read only inside their module. OS-9/68K modules get a line of their own with `-s`, their owner is shown as group.user, and a type or language past the tables is shown as `???` instead of being read from past them.
* **S-record decoding (`cecb copy -f`)**: `_decb_srec_decode` skipped any record but S1 and S9 by moving its output instead of its input, so an S0 header, which most assemblers write, made it write past its buffer. It now checks each line's hex digits, byte count and checksum, skips S0, S5 and S6 records, refuses S2, S3, S7 and S8 records, and never reads past the end of the text. `_decb_srec_encode` refuses what isn't a machine-language binary, or a block longer than the file, instead of reading past it. Failures report the error instead of -1.
* **`os9 dcheck`**: A sector number equal to the disk's sector count was taken as on the disk, so dcheck marked a bit past its map and read past the image, and a file descriptor the image was too short to hold ended dcheck with "terminating". Both are now counted as bad file descriptor sectors. `-p` named paths by cluster number, so it missed them on disks with clusters of more than one sector, and it now names file descriptors too. A name that fills its field without a last byte marked, for the volume or a file, is no longer read past, a long image name no longer overflows its buffer, and an error is reported once.
* **`os9` exit status**: An error code past 255, such as padrom's 258, now exits with 1. It used to keep only its low 8 bits, so 258 exited as 2, and a code of 256 or 1024 would have exited as 0.
* **`decb copy`**: Several files copied into a Disk BASIC image, or into an HDB-DOS drive of one, were given names in a 256-byte buffer with no check, so a long name ran past it. The target is now checked like a host folder's. A copy that fails to tokenize, or a `-c` that fails, used to exit with 255 and leave an empty file behind; the conversion is now done before the file is made, and the error is reported. `_decb_binconcat` refuses a file that isn't a machine-language program, or whose blocks or postamble are cut short, instead of reading past it. A file that doesn't fit on the disk is deleted whatever error the write gives, and "two or more sources requires target to be a directory" is now an error rather than exit status 0. Errors name the files.
* **`decb dsave`**: A wrong number of arguments, an unknown option or a `-x` without a path now exits with "illegal argument" rather than 1, "unknown error". A target that is a file, such as a disk image given without its comma, is refused; dsave used to show or run copies into a folder of that name, which all failed.
* **`os9 deldir`**: Without `-q`, deldir deleted the directory and everything in it when there was no answer to its question to read, such as when its input was empty or redirected. It now quits, leaving the directory. An `l` answer followed by the end of the input no longer lists the directory over and over without end, and an answer longer than 9 characters no longer overflows its buffer.
* **`os9 dcheck` and boot tracks**: A boot track written by `os9 gen` was listed sector by sector as allocated but not in the file structure, as was LSN 2-17 of a disk formatted for DragonDOS. dcheck now names a boot track that starts with `OS` on track 34, or in LSN 2-17, and the DragonDOS area kept for one, and doesn't count them. A track without `OS` is still listed. `get_boottrack_lsn` no longer prints errors when asked to be quiet. (SourceForge bug 48)
* **Empty `SOURCE_DATE_EPOCH`**: Set but empty, `SOURCE_DATE_EPOCH` was read as 0, so files copied onto OS-9 and Disk BASIC images, and other dates ToolShed sets, were dated 1 January 1970. An empty value is now ignored, as it is when unset or not a number. The check is in one place, `SourceDateEpoch`.
* **Native directories**: Asking for the status of a host directory, such as with `_native_gs_fd_pathlist`, read through a file pointer that a directory doesn't have, which crashed where a directory can't be opened as a file, as on Windows. Its status is now asked for by name, and its position is refused. A directory that can't be read is reported when it is opened, rather than opened with nothing to read.
* **`decb reveal`**: Arguments it can't use now say what is wrong rather than only exiting with "illegal argument", and it no longer says "1 sectors" or "1 bytes".
* **`decb` exit status**: An error code past 255, such as copy's 257 for a BASIC syntax error, now exits with 1. It used to keep only its low 8 bits, so 256, "out of memory", exited as 0.
* **`os9 gen` and clusters**: A kernel track that doesn't start on a cluster boundary, such as at LSN 612 with 8 sector clusters, had its first cluster left free in the allocation map, because gen rounded the track's start up to the next cluster. A file copied in later could overwrite the start of the track. gen now allocates every cluster the track touches. `os9 dcheck` now counts the start of that cluster as part of the track too, rather than listing those sectors as allocated but not in the file structure. Found by Mark Murray.
* **Several files open on one image**: writing to two files at once on the same OS-9, Disk BASIC, Dragon DOS or FLEX image no longer gives them the same sectors, which overwrote one file with the other's data. Each open path kept its own copy of the disk's free space; it now takes in what other paths have changed before allocating, and writes its own changes straight away. A path that reads a file sees it grow, shrink or change as another writes it, and one whose file has been deleted gets a "not found" error, rather than reading, writing or (on OS-9) cutting whatever is given the space next. `cocofuse` could do this when two files were copied to a mounted image together.
* **`cocofuse`**: requests are handled one at a time, as the libraries it uses are not safe to call from several threads.
* **`cocofuse` and open image files**: Some requests, such as access checks, left the image file open. Each request now closes any path it opens, and a file's own path is kept from when it is opened until it is released.
* **`cocofuse` and `mv`**: Moving a file to another directory used to do nothing and report success. It is now refused as a move between filesystems is, so `mv` copies the file and deletes the original. Errors with no Unix equivalent are reported as I/O errors, rather than as one byte read or written.
* **`cocofuse` on macOS**: The program is linked with a path to the fuse-t library in `/usr/local/lib`. It used to fail to start with "Library not loaded: @rpath/libfuse-t.dylib".
* **`cocofuse` with Dragon DOS and FLEX disks**: These can be mounted again. `cocofuse` asked for `disk,/`, and both take the slash as part of a filename, so the root directory was refused and on macOS the mount failed. A file that doesn't exist is now reported as not found rather than as permission denied, which stopped new files being made: `_coco_gs_fd_pathlist` and `_coco_gs_size_pathlist` return the error from opening the name as a file, not the one from then trying it as a directory.
* **`cocofuse` and empty FLEX files**: A FLEX disk can't hold an empty file, so `cocofuse` keeps a new or emptied one itself until something is written to it. One still empty when the disk is unmounted is lost.
* **Protecting an open Dragon DOS or FLEX file**: A path already open to write to a file can still do so after another path protects it, as on OS-9. Paths opened later can't. Copying a read-only file to a mounted disk could otherwise fail part way.
* **Replacing Disk BASIC files with long names**: Creating a file whose name was cut to fit its directory entry, such as `FILE.TEXT`, stored as `FILE.TEX`, crashed the second time, because the existing file was looked for by the name given and never found. `_decb_create` now erases the entry it found, so `decb copy -r` to such a name replaces the file. If the existing file can't be erased, that is now an error rather than an endless retry.
* **`os9 attr` on files without write permission**: Permissions taken from an OS-9 file or directory can be given back. `os9 attr` opened the file for writing to change its attributes, which the missing permission refused, and `chmod` in `cocofuse` did the same. The new `FAM_ATTRIBUTES` mode opens a file whatever its permissions, to read or change its attributes only. `_os9_ss_attr` no longer clears a directory's directory bit.
* **OS-9 names of 29 characters**: Creating a file or directory with a name of 29 characters, the longest allowed, could crash, as it did on macOS. `os9 copy -r` had by then deleted the file it was replacing. Reading such a name also wrote one byte past the space for it.
* **`os9 del` and `os9 rename` with a damaged name**: OS-9 marks the last character of a name. With a name of 29 characters that isn't marked, these read and could change the memory after it, so a file that other commands could open might not be found, or the program could crash. The name is now taken as 29 characters.
* **DiskShed's version**: The macOS application gives its own version, 1.1.0. DiskShed 1.0.0 said it was 0.1.0, because the version in its CMake project had not been changed.
* **Unknown options and commands**: Options a command doesn't have, which were ignored, taken for a file name or reported with exit status 0, are now refused with "illegal argument", 187, as are `os9 format`'s option errors. `decb` with an unknown command now fails too; `decb dsave -e` used to go on after one and copy a subfolder's files under run-together names, and `decb dsave` now refuses a folder that holds folders (`#133`, `#135`, `#142`).
* **Options that did the wrong thing**: `os9 attr -p<x>` and `-n<x>` read their letter again as another option, so `-pe` also set owner execute. `cecb -r`, `-t`, `-n` and `-s` crashed without a value. `decb dskini -h` and `-h0` made an empty image, and `-g` is now checked to be 1 to 192. `os9 copy -a=` refuses letters it doesn't know. Several help screens were corrected (`#135`).
* **WAV files `cecb` couldn't read**: Files with other chunks before the audio data, and 32 and 64 bit floating point files, can now be read. A capture whose tones run slow, or that opens with a second or so of silence, no longer has its files missed: the leader ratio threshold is now the documented 0.3, and a leader is timed from its first wave (`#126`, `#144`, `#145`).
* **WAV files `cecb` writes**: 8 bit audio is centered on 128 rather than 127, and `bulkerase` writes the right block size and header length (`#126`, `#147`).
* **CAS images**: The last byte of a CAS or C10 image was not written, writing that began part way through a byte cleared the bits before it, and `cecb -s` was ignored for these images. Names no longer gain a trailing ". ", which overflowed a buffer for names of eight characters (`#140`).
* **`cecb copy -k`**: Detokenizing a Disk BASIC program crashed (`#126`).
* **`cecb leader` frequencies**: The highest and lowest frequencies were swapped (`#144`).
* **`decb copy -a` and `cecb copy -a`**: Text without a line feed, such as one line with no line end, wrote data from an unset pointer and could crash. Text with mixed line ends no longer keeps line feeds or loses line ends (`#151`).
* **Disk BASIC images with more than 35 tracks**: `info` found no filesystem on some of them, such as 80 track images that `decb dir` lists (`#138`).
* **OS-9 images with a short track 0**: Raw images that leave out track 0's unused sectors are now read correctly. Everything past track 0 was read from the wrong place (`#152`).
* **Copies that fill the disk**: The partly written file is deleted, and an OS-9 write that runs out of space no longer leaves clusters marked as used that belong to no file (`#123`).
* **`os9 gen` on Dragon disks**: A kernel track of more than 16 sectors overwrote the root directory. It is now refused, and gen no longer crashes when `OS9Boot` can't be created (`#154`).
* **OS-9 create and `os9 deldir`**: Creating a file with the name of a directory, or deleting a directory that can't be written, used memory after freeing it and could crash (`#149`).
* **Dragon DOS files**: Tokenizing a very short line, such as `1'`, wrote past a buffer. Copying `disk,PROG/BAS` to a folder now names the copy `PROG.BAS` rather than `BAS`. Killing a file with a damaged extent no longer frees the directory track (`#122`).
* **`decb binbust` and `attr`**: `binbust` reports a file that is cut short, and write errors. `attr` with options but no file name shows its help, rather than nothing (`#159`).
* **ToolShed on Windows**: `dsave -e` runs its commands from an MSYS2 shell, `dsave` of a host folder no longer crashes, `os9 fstat` shows file sizes, and `decb list` and `dgndos list` no longer double carriage returns. A Disk BASIC image is closed when opening or creating a file on it fails, which had kept the image from being deleted (`#131`).

### Build, Testing & Documentation

* **Changelog fragments**: Pull requests add their changelog entries as files in `doc/changelog-fragments/` instead of editing `doc/changelog.md`, so open pull requests no longer conflict there. `doc/collect-changelog.sh` collects them when a release is made.
* **Rebuilding `cocofuse`**: `cocofuse` is now rebuilt when a ToolShed library or header it uses changes. `make` used to call it up to date and leave it linked with the old libraries.
* **Windows tests**: The unit tests also run natively on Windows, and CI builds and tests there. CI's macOS builds run only on `main`, and DiskShed is built for a pull request only when `gui/` changes (`#121`, `#131`, `#132`).
* **Compiler fixes**: Fixed builds with GCC 14, and native Windows builds with GCC 16 (`#122`, `#130`).
* **Manual**: Corrected `ToolShed.md` against what the tools do (`#141`).

## [v2.7.0] - 2026-11-19

### New Features & Enhancements

* **Disk image formats**: Added `libdiskimage`, a shared library for raw, DMK, SDF, JVC, and VDK images, and moved `decb` and `os9` onto it. Image write protection is honored, and `decb dskini` and `os9 format` accept `-f<name>` to select the output format (`#96`, `#99`).
* **Dragon DOS support**: Added `libdragondos` and the `dgndos` utility for formatting disks, managing files and attributes, and inspecting Dragon DOS images. Includes Dragon BASIC tokenization/detokenization, binary header decoding, backup directory recovery, and integration with `libcoco` and `cocofuse` (`#97`).
* **Image information**: Added `info` subcommands to `decb`, `os9`, and `dgndos` to report container format, track layout, sector errors, and possible filesystems, replacing the intermediate standalone `diskinfo` utility (`#96`, `#99`, `#103`).
* **Image inspection**: Added `decb reveal` and `dgndos reveal`, and made `os9 reveal` container-aware. Inspect filesystem metadata, file ownership, free space, and container headers/gaps by LSN or image byte offset (`#102`, `#104`).
* **Command usability**: Added two-letter subcommand aliases and descriptive command listings (`#107`).
* **Shared dump implementation**: Unified dump formatting and binary decoding around bounded, streaming reads, preserving hexadecimal, assembler, and C output modes. Added shared formatting options to `cecb dumpblock`, terminal-only ASCII highlighting, and improved error reporting (`#85`).
* **File copying and scripts**: Added `dgndos dsave`, shared save-script generation, and protection against accidentally overwriting host disk images with copy commands (`#97`, `#99`).

### Bug Fixes

* **OS-9 disk layout and allocation**:
  * Corrected short-track-zero formatting and I/O across the track boundary, including OS-9/68000 track-zero geometry. Invalid geometry is rejected before modifying an image (`#94`).
  * Fixed allocation cleanup after failed creates, allocation beyond the disk's last cluster, segment-list bounds checks, and reads from truncated segment lists (`#111`).
  * Fixed raw read lengths and write positions, line lengths across segments, and deletion of write-only files (`#83`).
  * Corrected largest-free-block reporting, access to metadata for files without permissions, segment limits, cluster release/truncation, and `dcheck` segment/bitmap handling (`#100`).
* **Disk BASIC files and commands**:
  * Fixed overwrite lengths, line lengths across granules, and segmented binary handling, including address `$FFFF` and execution-address extraction (`#82`).
  * Fixed copies into native directories, same-format copies with `-l`, and empty-file metadata preservation (`#88`).
  * Rejected raw paths in `kill` and `attr` to prevent directory corruption. Made copy/rename name comparisons case-insensitive and preserved errors from `attr`, `fstat`, and multi-source copy (`#113`, `#116`).
* **Cassette files and commands**:
  * Fixed line reads, full load/execution addresses, rewind buffering, and rejection of writes through read-only paths (`#84`).
  * Fixed BASIC data-file types, native directory destinations, same-format line-ending preservation, and ASCII metadata for detokenized BASIC (`#91`).
  * Fixed rejected seeks changing the read position, rewind of 24/32-bit WAV files, and trailing WAV metadata writes (`#114`).
* **Directory listings**: Hardened directory commands against cyclic allocation chains, truncated WAV files, unreadable sectors, overlong paths, and malformed names. OS-9 recursive listings avoid repeatedly traversing the same directory; printable output escapes control characters where needed (`#99`, `#112`).
* **Error reporting and filenames**:
  * Fixed `os9 del` crashing on paths without a comma and made `os9 attr`, `decb attr`, and `os9 copy` return failures correctly (`#89`, `#95`).
  * Preserved `os9 cmp` open/read errors and made `os9 list` process all input files and return read failures (`#115`).
  * Reported missing disk images as "pathname not found", corrected cassette and Disk BASIC filename validation, rejected empty OS-9 names, and prevented creation of OS-9 names containing spaces (`#93`, `#108`, `#109`).
* **Shared libraries**: Fixed native line-read counts, write-only opens, seek errors, and renames; corrected queue tail deletion and unsigned 32-bit decoding (`#86`, `#87`).

### Build, Testing & Documentation

* Expanded regression coverage for file I/O, command errors, damaged images, BASIC metadata, allocation bitmap boundaries, and container formats. Added command timeouts and ensured TinyTest retains earlier failures (`#82`–`#94`, `#99`, `#107`, `#111`–`#116`).
* Fixed CECB dependency tracking and propagation of sub-build failures, plus Linux GCC and Windows MinGW format-checking failures (`#110`, `#113`).
* Retained command-line packages as CI artifacts for Linux, Windows, and macOS ARM64/Intel (`#106`).
* Fixed DiskShed AppImage icon packaging, pinned wxWidgets source builds for macOS CI, and corrected DiskShed release tag version extraction (`#98`, `#105`, `#118`).
* Documented the modular library architecture, library reuse, new commands, and release procedures (`#101`, `#117`).

---

## [v2.6.1] - 2026-08-29

### Bug Fixes

* **Cassette handling**: Fixed WAV extension validation during bulk erase, returned "path/file not found" for missing cassette files, and removed the restriction on opening cassette paths with directory mode (`#80`).
* **Cassette creation**: Allowed creation of new cassette image files in write mode (`#81`).
* **Error reporting**: Added messages for out-of-memory and syntax errors, corrected the `EOS_PADROM` definition, and made string comparison helpers const-correct (`#80`).

### Build & Release Automation

* Made the OS-9 command tests independent of an inherited `SOURCE_DATE_EPOCH` setting (`#79`).
* Added DiskShed binary releases with SHA-256 checksums, enabled generated release notes, and automated documentation synchronization to the wiki.

---

## [v2.6.0] - 2026-07-29

### 🆕 New Features & Utilities

* **DiskShed Graphical Disk Image Editor**: Introduced **DiskShed**, a new native GUI application for managing and inspecting disk images interactively.
  * Added contextual OS-9 module identification and `Ident` display for OS-9 modules.
  * Added native application icons, improved macOS compatibility, and optimized Windows builds with static wxWidgets caching.
  * Included complete documentation and CI workflows for prebuilt binaries across supported platforms.
* **`os9 reveal`**: Added a new command to inspect and explain OS-9 RBF disk image contents at specific LSNs or byte offsets (`#77`).
  * Translates LSNs, byte offsets, and directory structures into clear, human-readable descriptions.
  * Traverses active directory trees, identifies LSN0/bitmap/file descriptor locations, and reports deleted file remnants or free space.
  * Detects and reports filesystem corruption, truncated images, and invalid sector references.
* **`decb binbust`**: Added a new utility to strip DECB binary record headers and trailers (`#62`).
  * Concatenates multi-record DECB binaries into contiguous raw binary files (ideal for ROM extraction and disassembly).
  * Validates record headers/trailers and operates natively across host, DECB, OS-9, and CECB paths.
* **`cecb dumpblock`**: Added a new `cecb` subcommand to dump raw cassette block structures with terminal-aware color formatting (`#64`).

---

### ⚡ Enhancements & Updates

* **`os9 gen` Refactoring**: Major update to support copying boot structures directly from existing OS-9 disk images (`#71`).
  * Added support for embedding kernel track (`-t`) and `OS9Boot` (`-b`) components sourced directly from existing disk images.
  * Centralized boot track LSN calculation via a unified `get_boottrack_lsn()` helper.
  * Added strict image validation, file position tracking in `_os9_seek()`, and updated manual documentation.
* **`os9 copy` Attributes**: Added the `-a` flag to assign OS-9 file attributes directly during copy operations (e.g., `-a=erpepr`) without needing a secondary `os9 attr` step (`#60`).
* **Reproducible Builds**: Integrated standard `SOURCE_DATE_EPOCH` environment variable support across `libcoco`, `librbf`, and `libtoolshed` (`#76`).
  * Ensures deterministic file creation and modification timestamps using `gmtime()`.
  * Improved OS-9 2-digit year handling, `mktime()`/`localtime()` null-checks, and error reporting.
* **`os9 makdir`**: Improved handling when creating existing directories—reports existence gracefully without returning a hard error (`#70`).
* **`cecb` Improvements**:
  * `cecb copy`: Enforced WAV extension for bulk erase, stripped DECB headers when copying binary BASIC, defaulted copy destinations to end-of-file, and improved CLI help text (`#67`).
  * `cecb dir`: Resolved issue where directory listings stopped after reading the first file (`#65`, `#67`).

---

### 🛠️ Bug Fixes & Infrastructure Updates

* **Core Library & Memory Fixes**:
  * Fixed a heap use-after-free issue in `qDeleteLastNode` (`#73`).
  * Fixed uninitialized variable and checksum error handling in `_cecb_read_next_block` and `_cecb_read_next_dir_entry` (`#67`).
* **Build System & Tooling**:
  * Honored system `LDFLAGS` across Makefiles and ensured proper trailing newlines (`#73`, `#74`).
  * Updated `cocoroms` scripts to dynamically detect available MD5 tools (`md5` vs. `md5sum`) across BSD, macOS, and Linux (`#59`).
* **CI & Release Automation**:
  * Adjusted Windows CI builds to link runtime statically (`#75`).
  * Upgraded GitHub Actions dependencies (`actions/checkout` to v5, `upload-artifact` to v7, and Node.js runtime to v24).



## [v2.5.1] - 2026-05-03

### New Features
- Added automatic Makefile header and library dependency generation ([#57](https://github.com/nitros9project/toolshed/pull/57))
- Added automatic dependency support to library Makefiles ([#56](https://github.com/nitros9project/toolshed/pull/56))
- Prepared Homebrew tap support ([#58](https://github.com/nitros9project/toolshed/pull/58))

### Bug Fixes
- Fixed token bug ([#55](https://github.com/nitros9project/toolshed/pull/55))
- Fixed metadata copy when converting OS-9 to Native format ([#54](https://github.com/nitros9project/toolshed/pull/54))

---

## [v2.5] - 2026-04-18

### New Features
- Revised WAV internals: improved leader command output, implemented dead zone, added bit depth support (24-bit writing), increased delay compensation between blocks ([#45](https://github.com/nitros9project/toolshed/pull/45))
- Changed DECB COPY to use stream load data ([#53](https://github.com/nitros9project/toolshed/pull/53))

### Bug Fixes
- Revised structure of `DD.OPT` to work for both 6809 and 68000 architectures, enabling `os9 format` to create disk images matching MM/1 bootable floppy LSN 0 layout ([#49](https://github.com/nitros9project/toolshed/pull/49))
- Fixed const conversion errors with GCC 15 (`strchr`/`strrchr` now const-correct) ([#51](https://github.com/nitros9project/toolshed/pull/51))
- Fixed `cocofuse` to link against `fuse-t` on macOS ([#45](https://github.com/nitros9project/toolshed/pull/45))

---

## [v2.4.2] - 2025-09-10

### New Features
- Added partial `_cecb_seek()` to get `cecb dump` working ([#39](https://github.com/nitros9project/toolshed/pull/39))

### Bug Fixes
- Fixed `cecb dump` ([#39](https://github.com/nitros9project/toolshed/pull/39))
- Consistently call `_coco_close()` in `do_os9gen()` ([#48](https://github.com/nitros9project/toolshed/pull/48))
- Added `-iX` interleave option to `os9 format`; default is 3 for backwards compatibility ([#47](https://github.com/nitros9project/toolshed/pull/47))
- Accommodated OS-9/68000 releases accepting either explicit boot file length/LSN or zero length/LSN of the file descriptor ([#46](https://github.com/nitros9project/toolshed/pull/46))

---

## [v2.4.1] - 2025-05-29

### Bug Fixes
- Fixed Track 0 sector size when formatting hard drive images — it should not differ from other tracks ([#29](https://github.com/nitros9project/toolshed/pull/29), [#34](https://github.com/nitros9project/toolshed/pull/34)); see also [issue #28](https://github.com/nitros9project/toolshed/issues/28)
- Refactored `sectorsTrack0` variable handling; added unit test ([#34](https://github.com/nitros9project/toolshed/pull/34))
- Fixed `modbust` so it works on native files, not just OS-9 ones ([#21](https://github.com/nitros9project/toolshed/pull/21))
- Dropped quotes from make release workflow ([#36](https://github.com/nitros9project/toolshed/pull/36))

### Build
- Added new build targets and updated CI workflows ([#33](https://github.com/nitros9project/toolshed/pull/33))
- Renamed Unix package name for clarity ([#32](https://github.com/nitros9project/toolshed/pull/32))
- Included `cocofuse` for Unix builds ([#30](https://github.com/nitros9project/toolshed/pull/30))
- Added GitHub automated build support ([#25](https://github.com/nitros9project/toolshed/pull/25), [#27](https://github.com/nitros9project/toolshed/pull/27))

---

## [v2.4] - 2025-05-25

### New Features
- Added `lst2cmt` command: converts an lwasm assembly listing to a MAME-compatible comment file ([#12](https://github.com/nitros9project/toolshed/pull/12))

### Bug Fixes
- Improved BASIC tokenizer; added token end-of-line zero handling ([#11](https://github.com/nitros9project/toolshed/pull/11))
- `padrom` now returns an error code if the pad size is insufficient ([#13](https://github.com/nitros9project/toolshed/pull/13))
- Patched `os9 format` to support disks with a different number of sectors on track zero, head zero (required for Dragon Beta/128 OS-9 L2 disks) ([#14](https://github.com/nitros9project/toolshed/pull/14))
- Freed allocated buffers during `decb copy` and `cecb copy` on error ([#15](https://github.com/nitros9project/toolshed/pull/15))
- Fixed `librbf` buffer leaks: bitmap, lsn0, filename, and file descriptor freed on error ([#16](https://github.com/nitros9project/toolshed/pull/16))
- Improved bounds checking during BASIC tokenisation using `tok_strncmp()` ([#17](https://github.com/nitros9project/toolshed/pull/17))
- Fixed `libcecb` resource leaks: `_native_close()` on early returns, freed `buffer_1200`/`buffer_2400` ([#18](https://github.com/nitros9project/toolshed/pull/18))
- Added `ASSERT_MEM_EQUALS` macro to unit tests ([#19](https://github.com/nitros9project/toolshed/pull/19))
- Fixed `os9/os9gen.c` to call `_os9_close()` on early return ([#20](https://github.com/nitros9project/toolshed/pull/20))
- Removed win32 Makefiles ([#22](https://github.com/nitros9project/toolshed/pull/22))
- Changed `stpcpy` to `strcpy` for better cross-platform compatibility ([#23](https://github.com/nitros9project/toolshed/pull/23))
- Fixed assert in testing suite for MinGW64 ([#24](https://github.com/nitros9project/toolshed/pull/24))
- Fixed C23/GCC 15 build support by prototyping function pointers ([#38](https://github.com/nitros9project/toolshed/pull/38))

---

## [v2.3 / Pre-v2.4 era] - 2024 – early 2025

### New Features
- Added `cecb` support for C10 and MC10 tokenization, plus `cecb` tests and documentation
- Added detokenization option to `decb dsave`
- Added Disk Basic binary decoder to `decb dump`
- Added `os9dump` C format output option
- Added `dis68` — a 68000 disassembler for OSK by Dan Poole and Carl Kreider
- Added `os9modbust` support for OS-9/68K modules
- `os9 dir` now escapes non-printing characters in filenames
- `os9 ident` now reports the correctly calculated CRC on mismatch
- `os9dcheck` warns about file segments spanning multiple allocation map sectors
- `os9dir` adds recursion detection
- `os9fstat` displays file size in hex as well as decimal
- `makewav`: added optional block grouping with pause + leader between groups (Bret Gordon)

### Bug Fixes
- Fixed `librbf` use-after-free in `_os9_freefile` (caused crash on macOS due to division by zero); see [SourceForge bug #52](https://sourceforge.net/p/toolshed/bugs/52/)
- Fixed HDBDOS sources to work with recent LWASM changes to RMB and re-ORG statements ([#10](https://github.com/nitros9project/toolshed/pull/10))
- Fixed `dwinit` code placement in `dw3dos` (must occur before padding) ([#43](https://github.com/nitros9project/toolshed/pull/43))
- Fixed short seek adjustment in `librbf` RBF (unnecessary for raw images) ([#8](https://github.com/nitros9project/toolshed/pull/8))
- Removed `strncpy` in `libcecb` when filling in the filename buffer ([#7](https://github.com/nitros9project/toolshed/pull/7))
- Fixed `librbf` not creating file segments spanning multiple allocation map sectors; see [NitrOS-9 bug #36](https://sourceforge.net/p/nitros9/bugs/36/)
- Fixed off-by-one when checking for full segment list in `librbf`
- Fixed `librbf` going beyond end of disk when searching for free clusters
- Fixed `libtoolshed` modifying source buffer in `Native2Coco`/`Coco2Native`
- Fixed corner-case EOL detection for `os9 copy -l` when CR-NL is split across buffer chunks; see [SourceForge bug #51](https://sourceforge.net/p/toolshed/bugs/51/)
- Fixed HDB-DOS sources to avoid RMB for addresses outside the code; see [SourceForge bug #50](https://sourceforge.net/p/toolshed/bugs/50/)
- Fixed decb image corruption for HDB-DOS virtual floppy images (granule limit enforced); see [SourceForge bug #39](https://sourceforge.net/p/toolshed/bugs/39/)
- Fixed `libdecb` infinite loop on HDB-DOS floppy image read beyond file limits
- Fixed `libdecb` path parsing for colon-delimited HDB-DOS paths
- Fixed `os9 dsave` stack overflow on Linux ext2/3/4 (`.` and `..` entries now skipped)
- Fixed `os9 dsave` shell quoting
- Fixed `libnative` opening file in append mode instead of write mode for `FAM_WRITE`
- Fixed `librbfdelete` double free; see [SourceForge bug #37](https://sourceforge.net/p/toolshed/bugs/37/)
- Fixed `os9 deldir` to correctly call `_os9_delete_directory()`
- Fixed `cecb` question mark token
- Fixed tokenizing the question mark abbreviation in DECB
- Fixed `os9 list` double free on failed file open
- Fixed `ar2`, `mamou`, `dis68` incomplete prototypes (clang 14 compatibility)
- Fixed unused variables in `os9dsave`, `cocodsave`, `os9dir`, `libdecbsrec` breaking clang 14 build
- Fixed `libdecb` to print a warning if an unusual postamble is encountered
- Fixed `cocofuse` pointer and offset size casts for 32-bit and 64-bit portability
- Fixed `mamou` string length overflows
- Fixed `librbfformat` to report calculated cluster size back to caller
- Fixed build on Cygwin and 64-bit MinGW
- Used `unsigned char` with `isdigit`/`toupper` per C standard requirements
- Fixed `makewav` Cygwin build detection
- Fixed `os9format` cluster size for large capacity HDD images
- Revamped DECB FAT handling; changed libdecb allocation algorithm to mimic ROM behavior
- Fixed `os9 format` to use `-h` for help; see [SourceForge bug #15](https://sourceforge.net/p/toolshed/bugs/15/)
- Fixed `cocoroms`: all ROM images now match original checksums
- Fixed `librbfformat` to fill sectors with `$E5` instead of zeroes

---

## [v2.2] - 2017-09-09

- Initial tagged release on GitHub migration from SourceForge.
