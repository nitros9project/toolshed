ToolShed v2.8.0
-------------

## A Color Computer Cross-Development Toolset

![ToolShed](cover.jpg)

<https://github.com/nitros9project/toolshed>

---

* [Introduction](#introduction)
* [Modular Architecture and Library Reuse](#libraries)
* [A Tutorial On Disk Images](#tutorial)
  * [Disk Extraction Under Windows/DOS](#de_win)
  * [Disk Extraction Under Linux](#de_linux)
  * [Pathname Elements](#path_elements)
  * [Support for HDB-DOS](#de_hdb_dos)
* [os9](#os9) - Manipulate OS-9 formatted disk images
  * [ATTR](#attr_os9) - Display or modify file attributes
  * [CMP](#cmp) - Compare the contents of two files
  * [COPY](#copy_os9) - Copy one or more files to a target directory
  * [DCHECK](#dcheck) - Verify the file structure of an RBF disk image
  * [DEL](#del) - Delete one or more files
  * [DELDIR](#deldir) - Delete a directory and its contents
  * [DIR](#dir_os9) - Display the contents of a directory
  * [DSAVE](#dsave_os9) - Copy the contents of a directory or device
  * [DUMP](#dump_os9) - Display the contents of a binary file
  * [FORMAT](#format) - Create a disk image of a given size and type
  * [FREE](#free_os9) - Display the amount of free space on an image
  * [FSTAT](#fstat_os9) - Display the file descriptor sector for a file
  * [GEN](#gen) - Prepare a disk image for booting
  * [ID](#id) - Display sector 0 of an image
  * [IDENT](#ident) - Display OS-9 module information
  * [INFO](#info) - Report disk image format and track layout, or change write protection
  * [LIST](#list_os9) - Display contents of a text file
  * [MAKDIR](#makdir) - Create one or more directories
  * [MODBUST](#modbust) - Bust a single merged file of OS-9 modules into separate files
  * [PADROM](#padrom) - Pad a file to a specific length
  * [RENAME](#rename_os9) - Give a file a new filename
  * [REVEAL](#reveal_os9) - Explain what lives at a given LSN of a disk image
* [decb](#decb) - Manipulate RSDOS formatted disk images
  * [Options](#decb_exec_option) - The DECB executive's option
  * [ATTR](#attr_decb) - Display or modify file attributes
  * [BINBUST](#binbust) - Remove ambles from DECB binaries
  * [COPY](#copy_decb) - Copy one or more files to a target directory
  * [DIR](#dir_decb) - Display the directory of a Disk BASIC image
  * [DSAVE](#dsave_decb) - Copy the contents of a directory or device
  * [DSKINI](#dskini) - Create a Disk BASIC image of a given size
  * [DUMP](#dump_decb) - Display the contents of a binary file
  * [FREE](#free_decb) - Display the number of free granules
  * [FSTAT](#fstat_decb) - Display the file descriptor sector for a file
  * [HDBCONV](#hdbconv) - Converts an HDB-DOS disk image into a 512-byte sector compatible one
  * [INFO](#info) - Report disk image format and track layout, or change write protection
  * [KILL](#kill) - Remove files from a Disk BASIC image
  * [LIST](#list_decb) - Display the contents of a file
  * [REVEAL](#reveal_decb) - Explain a disk image location
  * [RENAME](#rename_decb) - Give a file a new filename
* [cecb](#cecb) - Manipulate Color BASIC and Micro Color BASIC cassette files
  * [BULKERASE](#bulkerase) - Create a container for cassette data
  * [DIR](#dir_cecb) - Display the directory of a Cassette BASIC image
  * [FSTAT](#fstat_cecb) - Display the file descriptor for a file
  * [DUMP](#dump_cecb) - Display the contents of a binary file
  * [DUMPBLOCK](#dumpblock_cecb) - Scan and print a hex dump of CoCo Cassette blocks
  * [LIST](#list_cecb) - Display the contents of a file
  * [COPY](#copy_cecb) - Copy one or more files to a cassette container
  * [LEADER](#leader_cecb) - Analyse leader in a WAV file
  * [SCORE](#score_cecb) - Grade a WAV capture by how surely a CoCo would load it
* [ar2](#ar2)
* [dis68](#dis68)
* [lst2cmt](#lst2cmt) - Create MAME comment file
* [dgndos](#dgndos) - Manipulate Dragon DOS formatted disk images
  * [ATTR](#attr_dgndos) - Display or change whether files are protected
  * [COPY](#copy_dgndos) - Copy one or more files to a target file or directory
  * [DIR](#dir_dgndos) - Display the contents of a disk's directory
  * [DSAVE](#dsave_dgndos) - Copy the contents of a disk or directory
  * [DSKINIT](#dskinit_dgndos) - Create a Dragon DOS image
  * [DUMP](#dump_dgndos) - Display the contents of a binary file
  * [FREE](#free_dgndos) - Display the amount of free space on an image
  * [FSTAT](#fstat_dgndos) - Display detailed information about a file
  * [INFO](#info) - Report disk image format and track layout, or change write protection
  * [KILL](#kill_dgndos) - Delete one or more files
  * [LIST](#list_dgndos) - Display the contents of a text file
  * [REVEAL](#reveal_dgndos) - Explain a disk image location
  * [RENAME](#rename_dgndos) - Give a file a new filename
* [cflex](#cflex) - Manipulate FLEX formatted disk images
  * [ATTR](#attr_cflex) - Display or change the protection of files
  * [CHECK](#check_cflex) - Check the directory, files and free chain of an image
  * [COPY](#copy_cflex) - Copy one or more files to a target file or directory
  * [DIR](#dir_cflex) - Display the contents of a disk's directory
  * [DSAVE](#dsave_cflex) - Copy the contents of a disk or directory
  * [DSKINIT](#dskinit_cflex) - Create a FLEX image
  * [DUMP](#dump_cflex) - Display the contents of a binary file
  * [FREE](#free_cflex) - Display the amount of free space on an image
  * [FSTAT](#fstat_cflex) - Display detailed information about a file
  * [GEN](#gen_cflex) - Make a disk boot FLEX on the Color Computer
  * [INFO](#info) - Report disk image format and track layout, or change write protection
  * [KILL](#kill_cflex) - Delete one or more files
  * [LIST](#list_cflex) - Display the contents of a text file
  * [RENAME](#rename_cflex) - Give a file a new filename

---

<h2 id="introduction">Introduction</h2>

Some of the ToolShed Team: Tormod Volden, Tim Lindner, James Jones, Mark Marlette, Boisy Pitre, Roy Justus

Say hello to ToolShed, a free software product which houses a set of utilities designed  to help you create programs and applications for several computing platforms for the Color Computer and Dragon systems running BASIC or NitrOS-9.

ToolShed brings you the ease and speed of developing these programs to your modern personal computer running Windows, Mac OS X or Linux. The tools in the shed consist of a stand-alone assembler, file managers for OS-9, Disk BASIC, Dragon DOS, FLEX and cassette images, and more.

If you have performed assembly language programming on the CoCo before, you're probably familiar with either EDTASM under Disk BASIC, or the asm, rma and rlink tools under OS-9. ToolShed brings you similar tools that allow you to assemble 6809 and 6309 code efficiently.

### A Little Bit Of History

ToolShed started out life in the mid-to-late 1990s as a 6809 cross-assembler under Linux developed by Alan DeKok and Boisy Pitre. Specifically designed for assembling the source base to NitrOS-9, the assembler was expanded to include support for the 6309. Later, additional tools to read disk images from OS-9 and Disk BASIC images were created and added to the shed. Now, the tool shed has now been expanded to include a number of useful software tools that can assist greatly in the software development process.

### os9, decb & cecb

The main task of these tools is to allow the manipulation, inspection and copying of files from disk and cassette images to your PC's file system, and vice versa. The os9 tool recognizes disk images that contain data in the RBF file format created under OS-9 or NitrOS-9, while the decb tool recognizes disk images formatted under Disk BASIC for the Color Computer. The cecb tool recognizes cassette data in the wave, CAS, and C10 formats, for both Color BASIC and Micro Color BASIC.

The `os9`, `decb`, `dgndos`, `cflex`, and `cecb` executives also accept two-letter
subcommand codes. Run an executive without arguments (or with `-h`) to list
each full name, its code in parentheses, and a short description. For example,
`decb dr disk.dsk,` is equivalent to `decb dir disk.dsk,`. Shared subcommands
use the same codes across executives; full names remain supported. OS-9's
`id` command is already two letters and remains `id`.

### rma & rlink

Managing a sizable assembly language source file for a complex program can be daunting. It is easy to become confused and lost in lines and lines of source code. rma (relocatable macro assembler) and rlink (relocatable linker) are two tools that are well suited for handling programs large and small, and work together to create both Disk BASIC and NitrOS-9 object files.

The relocatable macro assembler and linker give you the ability to write complex assembly language programs in different source files, then link them together to form a single OS-9 or Disk BASIC object file that can be loaded and executed.

These two commands are no longer included in the ToolShed project.

### rdump

The output of the rma macro assembler is a ROF (relocatable object file). rdump allows the inspection of this intermediate file, and can also act as a disassembler.

This command is no longer included in the ToolShed project.

### mamou

If you are comfortable with using the asm assembler that was part of OS-9/6809, then you will feel at home with mamou. This tool is more suited for assembly language programs that contain their entire source code in one file.

This assembler is included for historical purposes and should not be used for new development. For example, the NitrOS-9 project has switched to the LWASM assembler.

### ar2

Carl Kreider is a long time OS-9/6809 user and programmer, and has graciously given us permission to include his archiver utility, ar2, in ToolShed.

### lst2cmt

This is a tool used to convert lwasm listing files into MAME comment files.

### info subcommand

The os9, decb, dgndos and cflex tools share an info subcommand to report the format and track layout of DMK, HFE, SDF, JVC, VDK and raw disk images.

### dgndos

This is a tool used to manipulate, inspect and copy files on disk images formatted under Dragon DOS.

### cflex

This is a tool used to manipulate, inspect and copy files on disk images formatted under FLEX, the operating system from Technical Systems Consultants that Frank Hogg Laboratory sold for the Color Computer.

---
<h2 id="libraries">Modular Architecture and Library Reuse</h2>

ToolShed is more than a collection of command-line programs. Its disk, filesystem and cassette operations are implemented in reusable C libraries. The command-line tools provide argument handling and presentation, while the libraries handle image formats, directories, file allocation and data transfer. Another application can call these libraries directly without running the ToolShed commands or parsing their output.

### Library Layers

Image formats and filesystems are separate concerns. For example, DMK describes how tracks and sectors are stored in a host file, while Disk BASIC describes how files are organized within those sectors. The same filesystem code can therefore work with several image formats.

The main layers are:

* **Image access:** `libdiskimage` reads and writes sectors in supported disk-image containers.
* **Filesystem and cassette access:** `librbf`, `libdecb`, `libdragondos`, `libflex` and `libcecb` interpret files and directories; `libnative` accesses the host filesystem.
* **Common file access:** `libcoco` presents a shared interface over those backends.
* **Shared tool operations:** `libtoolshed` builds higher-level operations on the common interface.
* **Supporting routines:** `libmisc` and `libsys` supply conversions, checksums and other common services.

These are cooperating libraries, not isolated packages: callers must also link the dependencies of the layer they use.

### Libraries and Their Uses

The library source directories are at the project root. Their public headers are in `include/`; the Unix build produces static archives in the corresponding `build/unix/` directories.

| Library | Main headers | Purpose and use |
| --- | --- | --- |
| `libdiskimage` | `diskimage.h` | Identifies, creates and accesses raw, JVC, VDK, DMK, SDF and HFE (version 1) images, decoding and encoding the MFM and FM bit cells of HFE tracks. Provides geometry queries, sector enumeration, sector reads and writes, and write-protection handling. Used by the disk filesystem libraries and the shared `info` subcommand; useful independently for image inspectors, sector editors and emulator utilities. |
| `librbf` | `os9path.h`, `rbfutil.h` | Implements OS-9/NitrOS-9 RBF filesystems, including directories, allocation bitmaps, file attributes, formatting and file I/O. Supplies the filesystem operations behind `os9` and the OS-9 backend of `libcoco`. |
| `libdecb` | `decbpath.h`, `decbutil.h` | Implements Disk BASIC filesystems, FAT/granule allocation, directory entries, formatting and HDB-DOS drive/offset access. Also supplies BASIC token conversion and binary conversion helpers. Used by `decb` and the Disk BASIC backend of `libcoco`. |
| `libdragondos` | `dragondospath.h` | Implements Dragon DOS directories, allocation, file access, protection attributes, formatting and BASIC token conversion. Used by `dgndos` and the Dragon DOS backend of `libcoco`. |
| `libflex` | `flexpath.h` | Implements FLEX directories, the free chain, sector-chained file access, random files, protection attributes and formatting, with FLEX text and binary file helpers. Used by `cflex` and the FLEX backend of `libcoco`. |
| `libcecb` | `cecbpath.h` | Implements cassette file access for WAV, CAS and C10 containers, including cassette blocks and BASIC token conversion. Used by `cecb` and the cassette backend of `libcoco`; it does not use the disk-sector layer. |
| `libnative` | `nativepath.h` | Wraps host files and directories in a path-based API similar to the image backends. Enables transfers between host files and image contents through `libcoco`. |
| `libcoco` | `cocopath.h` | Dispatches common open, read, write, seek, directory and metadata operations to native, OS-9, Disk BASIC, Dragon DOS, FLEX or cassette paths. Also detects possible disk filesystems, including multiple filesystems in one image. Used by shared copy operations and applications that work across several backends. |
| `libtoolshed` | `toolshed.h`, `cocodump.h` | Supplies shared operations such as file copying, line-ending conversion, ROM padding, hex dumps and DSAVE command generation/execution. Used by command-line tools to avoid duplicating higher-level behavior. Some routines print output or invoke commands, so use the lower-level file APIs when an application needs full control of presentation and execution. |
| `libmisc` | `cococonv.h`, `queue.h`, `util.h` | Supplies byte-order and string conversions, queues, host-to-CoCo error mapping and miscellaneous utility routines used throughout the libraries and tools. |
| `libsys` | `cocosys.h` | Supplies OS-9-style CRC and pathname-parsing routines used by other ToolShed components. |

### Using the Libraries in Other Projects

Choose the lowest layer that meets the application's needs:

* A sector viewer can use `libdiskimage` without interpreting any filesystem.
* An OS-9 image editor can use the `_os9_*` API in `os9path.h`; a Disk BASIC, Dragon DOS or FLEX editor can use `_decb_*`, `_dragondos_*` or `_flex_*` respectively.
* A file browser or extraction utility supporting several systems can use `_coco_open()`, `_coco_read()`, `_coco_readdir()` and related calls. Paths such as `disk.dsk,FILE.TXT` identify a file inside an image; host paths identify native files. See [Pathname Elements](#path_elements) for the syntax.
* A build tool can use shared copy or conversion routines to place generated files into images.

For images containing more than one filesystem, `_coco_detect_filesystems()` returns a bitmask of possible filesystems. Automatic selection is not a substitute for choosing the intended filesystem: use its specific API when that choice matters. Image-format detection and filesystem detection are separate operations.

Build the libraries with `make -C build/unix`, add `include/` to the compiler's header search path, and link the required archives from `build/unix/lib*/`. With static linking, put dependent libraries before the libraries that supply their dependencies. The application and unit-test Makefiles show working link configurations for the complete file-access stack. The normal Unix install target installs tools and documentation, not a separate library development package.

For example, this small program queries an image's geometry without opening a filesystem. Save it as `image_geometry.c`:

```c
#include <stdio.h>
#include <cocopath.h> /* FAM_READ */
#include <diskimage.h>

int main(int argc, char **argv)
{
    diskimage_id disk;
    diskimage_geometry geometry;
    error_code ec;
    error_code close_ec;

    if (argc != 2)
        return 1;

    ec = _diskimage_open(&disk, argv[1], FAM_READ);
    if (ec != 0)
        return 1;

    ec = _diskimage_query_geometry(disk, &geometry);
    if (ec == 0)
        printf("%u cylinders, %u sides, %u logical sectors\n",
               geometry.cylinders, geometry.sides, geometry.total_sectors);

    close_ec = _diskimage_close(disk);
    return ec != 0 || close_ec != 0;
}
```

From the ToolShed root, compile and run it on a Unix-like host with:

```sh
cc -Iinclude image_geometry.c \
    build/unix/libdiskimage/libdiskimage.a \
    build/unix/libmisc/libmisc.a \
    build/unix/libsys/libsys.a -lm -o image_geometry
./image_geometry disk.dsk
```

The headers describe the APIs and data structures; `unittest/` contains examples of opening, creating, reading and modifying images. Most I/O routines return an `error_code` (`0` for success), and read/write calls use an in/out size parameter. Check each call's documented behavior, handle errors and short transfers, and close every successfully opened path. Some routines may also emit diagnostics.

An application can alternatively compile the required library sources into its own build. DiskShed, the wxWidgets GUI in `gui/wx/`, demonstrates this approach: its CMake configuration builds the filesystem sources into a static library and links a C++ application against it. Use the public headers rather than private implementation headers, retain the applicable license notices, and consult the current source and tests when updating an integration.

---
<h2 id="tutorial">A Tutorial On Disk Images</h2>

One of the most frequent questions that come up in dealing with Color Computer disks is "How do I move the data from my old disks over to my PC?"  When discussing the moving of files between a NitrOS-9 or Disk BASIC disk, the physical disk media is of no concern to ToolShed -- in fact, this software does not even know how to extract information from a physical diskette. What ToolShed does understand is the logical underpinnings of the RBF and Disk BASIC file systems, and how to properly manipulate files at that level.

The fact that ToolShed is agnostic to physical media begs the question: how does one transfer the contents of a physical disk to a location where ToolShed can work on the image, and vice versa?  The answer is dependent upon the host computer. For Windows systems, utilities exist to extract image data from physical floppy disks and onto a hard drive for use. For Linux and Mac OS X, there are varying approaches, depending on your media, for obtaining an image from a physical diskette.

<h3 id="de_win">Disk Extraction Under Windows/DOS</h3>

For the example below, we will assume that the 3.5" 720K floppy drive is `A:`, and the 5.25" 360K floppy drive is `B:`

The tool required to transfer DSK images to floppies under DOS/Windows is `DSKINI.EXE`.

Once `DSKINI.EXE` has been downloaded and extracted, call up a Command Prompt window under Windows (if you're not using MS-DOS), and insert a blank 5.25" 360K diskette into drive B. Presuming the image being transferred is `nos96309l2v030200_ds40_1.dsk`, type:

    DSKINI /T40 /D B: NOS963~1.DSK

Note the use of the mangled filename form here. If you are running Windows, you can type the full length filename

Once the transfer completes, you should have an exact image of the disk on the floppy, and can now use that floppy on a real CoCo.

<h3 id="de_linux">Disk Extraction Under Linux</h3>

For Linux users, you will need to download the fdutils package at http://fdutils.linux.lu/. Once installed, insert a blank floppy into your 5.25" 360K or 3.5" 1.44MB/720K drive. It will be either /dev/fd0 or /dev/fd1 depending on its position in the drive chain. For this example, we will assume /dev/fd1.

You must tell Linux the type of disk in the drive. You must do this EVERY TIME you insert a disk into the floppy drive, as Linux "forgets" the disk type when you take the disk out:

    setfdprm /dev/fd1 coco40ds

Now you can format the disk:

    fdformat /dev/fd1

Once the format is complete, transfer the image as follows:

    dd if=nos96309l2v030200_ds40_1.dsk of=/dev/fd1

Once the command is complete, the disk will contain the image and can be used in a CoCo disk drive system.

<h3 id="path_elements">Pathname Elements</h3>

Since ToolShed runs on various platforms, then there must be a method to differentiate between host file system pathnames and OS-9/Disk BASIC pathnames within the image itself. This is achieved by mandating the use of the , (comma) character as a delineator between the host path and the OS-9/Disk BASIC path (the path within the disk image). To better understand this, let's take a look at a few examples.

On our theoretical host computer, a file exists that you wished to have copied to an OS-9 disk image. The file to copy, test1, resides on the host file system in the same directory as the disk image file, os9.dsk. To copy test1 to the disk image, you would type:

    os9 copy test1 os9.dsk,

Notice the use of the comma at the end of the second parameter. This tells the os9 program that you wish to copy the file test1 over to the root directory of the os9.dsk image.

What happens if you don't put the comma at the end of the second parameter?  os9 copy would copy test1 on top of the os9.dsk image, replacing your entire disk image with the contents of test1, so the copy commands refuse to do that. An existing file on the host that is or looks like a disk image is never replaced, even with -r. The copy is refused, and says why. A file looks like one if it has the extension .dsk, .vdk, .dmk, .sdf, .hfe, .jvc, .os9, .img or .ima, has the header of a disk image format, or is at least a track long (4608 bytes) and a whole number of sectors. This applies to os9, decb, cecb, dgndos and cflex copy, and to dsave. To replace such a file, delete it first.

Let's take the example a step further. A file exists in the os9.dsk image file, in RBF format, that you wish to copy to your host file system, in the root directory. The file on the disk image is named test2, and resides in the RBF subdirectory path DIR1/DIR2. How would you copy the file to your host file system's root?

For Mac OS X or Linux:

    os9 copy os9.dsk,DIR1/DIR2/test2 /

For Windows/DOS:

    os9 copy os9.dsk,DIR1/DIR2/test2 C:\

Once again, the comma is used to differentiate the local file system from the RBF file system that exists in the disk image file.

You can even copy files between disk images. Assume you had a disk image named nuther.dsk and wanted to copy the above file to the root directory of that disk image.

    os9 copy os9.dsk,DIR1/DIR2/test2 nuther.dsk,

Note the comma is present in both arguments, indicating that both pathlists point to a file within an RBF disk image. In fact, every command in the ToolShed package recognizes this distinct meaning and use of the comma.

This intelligence allows ToolShed to act differently depending upon whether it is acting on the file on a disk image or host file system. The result is that some commands built into ToolShed, such as copy, cmp, dump and ident, also work on the host file system. Others, such as dir, list, attr and fstat, work only inside a disk image.

An example of this:

    os9 dump os9.dsk,startup

will display a hex dump of the file startup on the specified disk image. Similarly:

    os9 dump startup

will display a hex dump of the file startup in the current directory of the host file system.

<h3 id="de_hdb_dos">Support for HDB-DOS</h3>

ToolShed supports specialized path symbols for HDB-DOS hard disk images. A pathlist with a drive number or offset, and `decb dskini -h` with more than one drive, require a raw disk image; on any other image they fail.

The colon allows you to select which disk image is active:

    decb copy disk.dsk,NEW.DAT:3 disk.dsk,OLD.DAT:23

This command will copy "NEW.DAT" on the fourth disk image in disk.dsk to "OLD.DAT" on the 24th disk image on disk.dsk. The disk image count starts at zero.

Another feature of HDB-DOS is an offset to be used for the first disk image. This allows HDB-DOS to share a hard disk with OS-9. Use the '+' to specify an offset.

    DECB list -t hd.img,NEW.BAS:3+1348276

The number after the plus is the offset. It can be expressed in decimal or hexadecimal form. Prepend the number with '0x' to use hexadecimal.

---

<h2 id="os9">os9</h2>
The following pages document the commands built into the os9 tool. As the examples above illustrated, the built in commands such as dir, copy, etc. must be executed from the os9 executive, and any parameters for that command follow the command name.

Issuing the os9 command without any parameters will provide a list of available subcommands. Issuing a subcommand without any parameters will display help on using the subcommand.

While many commands will work fine on host file systems, some commands are designed to only be run on an RBF disk image or file within that image. The Scope section makes it clear in what context the command should be run.

---

<h3 id="attr_os9">ATTR - Display or modify file attributes</h3>

#### Syntax and Scope

    attr {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for RBF disk image files only.

#### Options
<table>
<tr><td>-q</td><td>quiet mode (suppress output)</td></tr>
<tr><td>-e</td><td>set execute permission</td></tr>
<tr><td>-w</td><td>set write permission</td></tr>
<tr><td>-r</td><td>set read permission</td></tr>
<tr><td>-s</td><td>set single user bit</td></tr>
<tr><td>-p[ewr]</td><td>set public execute, write or read permission</td></tr>
<tr><td>-n[ewrs]</td><td>unset execute, write, read or single user permission</td></tr>
<tr><td>-np[ewr]</td><td>unset public execute, public write or public read permission</td></tr>
</table>
#### Description

Every file in the RBF file system possesses attributes. These attributes determine how a file can be accessed: whether it can be executed, written or read to by its owner or others, whether it is a directory, and whether or not it can be opened more than once at a time.

The attr command allows you to display the attributes of a file or modify these attributes by specifying the above options. If the attribute for a given file is set, then it appears in its proper position. If the attribute is not set, a dash (-) character appears in its place.

#### Examples

Displaying a file's attributes:

    os9 attr os9l2.dsk,startup
    ----r-wr

Turn off a file's public read attribute:

    os9 attr os9l2.dsk,startup -npr
    ------wr

---

<h3 id="cmp">CMP - Compare the contents of two files</h3>

####Syntax and Scope

    cmp {[<opts>]} <file1> <file2> {[<...>]} {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Description

cmp compares the contents of two files, on a byte-by-byte basis, and displays a summary of the differences, as well as an indication of which file was longer. cmp is not suitable for line by line comparisons, only byte comparisons.

#### Examples

Comparing two files of the same size and content:

    os9 cmp file1 file2

    Differences
    None
    Bytes compared:   00027600
    Bytes different:  00000000

Comparing two files of different size and content:

    os9 cmp image1,shortfile image2,longfile
    Differences
    byte      #1 #2
    ========  == ==
    00000001  6f 61
    0000000c  69 61
    00000013  0a 20
    Bytes compared:   00000014
    Bytes different:  00000003
    image2,longfile is longer

---

<h3 id="copy_os9">COPY - Copy one or more files to a target directory</h3>

#### Syntax and Scope

    copy {[<opts>]} <srcfile> {[<...>]} <target> {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
| Option        | Description |
|---------------|-------------|
| `-b=size`     | Set copy buffer size in bytes or kilobytes (e.g. `512`, `4K`) |
| `-l`          | Enable end-of-line translation (use for text files only) |
| `-o=id`       | Set file owner ID in the destination file descriptor |
| `-r`          | Overwrite the destination file if it already exists |
| `-a=attrs`    | Set OS-9 file attributes, using the same letters as attr (e.g. `-a=ewrpr`) |

#### Description

The copy command will create an exact copy of a file on either an RBF disk image or on the host file system. If a file already exists on the destination disk image or file system, an error will be returned. If you want to force the copy, use the -r option.

The -l option performs end of line translation when copying between the host file system and the RBF disk image. You should only use the -l option on text files, not binary files. When copying files to a disk image, the user id of the user on the host system is set in the file's ID sector. If you want to override this, you can use the -o option, specifying the ID of the file's owner as it resides on the RBF disk image.

The `-a` option sets the OS-9 file attribute bits stored in the file descriptor sector. It takes the letters of the attr command's options: `e`, `w`, `r` and `s` set execute, write, read and single user; `pe`, `pw` and `pr` set public execute, write and read; and an `n` in front of any of these clears it instead.

#### Examples

Copying a file from an RBF disk image to the host:

    os9 copy os9l2.dsk,cmds/procs procs
    Copying a file from the host to an RBF disk image:
    os9 copy -a=epe binary_file os9l2.dsk,binfile
    Copying a text file from the host to an RBF disk image:
    os9 copy -l text_file os9l2.dsk,txtfile

---

<h3 id="dcheck">DCHECK - Verify the file structure of an RBF disk image</h3>

#### Syntax and Scope

    dcheck {[<opts>]} {<disk> [<...>]} {[<opts>]}

This command is intended for RBF disk images only.

#### Options
<table>
<tr><td>-s</td><td>check the number of directories and files and display the results.</td></tr>
<tr><td>-b</td><td>suppress listing of unused clusters</td></tr>
<tr><td>-p</td><td>print pathlists of questionable clusters</td></tr>
</table>

#### Description

The dcheck command verifies the integrity of an RBF disk image's structure by running a series of internal tests to determine the veracity of the bitmap to the actual state of the file system.

With -p, each questionable sector is listed with the pathlist of every file or directory that uses it, as `Sector $00000D in path: disk.dsk,./FILE`. File descriptors and sector numbers past the end of the disk, and sectors the image is too short to hold, are counted as bad file descriptor sectors.

A boot track, such as `os9 gen` writes, is allocated but belongs to no file. When one starts with `OS`, as the Disk BASIC `DOS` and DragonDOS `BOOT` commands require, dcheck names its sectors, as `Sectors 612 ($000264) to 629 ($000275) hold a Disk BASIC boot track`, instead of listing them as allocated but not in the file structure. It looks on track 34, where `os9 gen` puts a Disk BASIC boot track, and in LSN 2-17 for DragonDOS. LSN 2-17 of a disk laid out for DragonDOS, with its root directory at LSN 18, are named as kept for a boot track even before one is written.

#### Examples

Using dcheck to verify an RBF disk image:

    os9 dcheck l2tools.dsk
    Volume - 'Level II Tools' in file: l2tools
    $004F bytes in allocation map
    1 sector per cluster
    $000276 total sectors on media
    Sector $000002 is start of root directory file descriptor
    Building secondary allocation map...
    Comparing primary and secondary allocation maps...
    0 previously allocated cluster found
    0 clusters in file structure but not in allocation map
    0 clusters in allocation map but not in file structure
    0 bad file descriptor sector
    'Level II Tools' file structure is intact
    2 directories
    28 files

---

<h3 id="del">DEL - Delete one or more files</h3>

#### Syntax and Scope

    del {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for RBF disk images only.

#### Description

del will delete a file from the disk. It does not delete directories (see deldir if you want to delete directories).

#### Examples

Deleting a file on an RBF disk image:

    os9 del os9l2.dsk,sys/stdfonts

---

<h3 id="deldir">DELDIR - Delete a directory and its contents</h3>

#### Syntax and Scope

    deldir {[<opts>]} {<directory>} {[<opts>]}

This command is intended for RBF disk image files only.

#### Options

<table>
<tr><td>-q</td><td>quiet mode (suppress interaction)</td></tr>
</table>

#### Description

deldir will delete a directory from the disk. If the -q option is specified, it will quietly delete any files and subdirectories; otherwise, it will prompt you upon entering each directory that it finds.

#### Examples

Deleting a directory on an RBF disk image:

    os9 deldir os9l2.dsk,sys
    Deleting directory: os9l2.dsk,sys
    List directory, delete directory, or quit? (l/d/q) d

---

<h3 id="dir_os9">DIR - Display the contents of a directory</h3>

#### Syntax and Scope

    dir {[<opts>]} {<dir> [<...>]} {[<opts>]}

This command is intended for RBF disk images only.

#### Options

<table>
<tr><td>-a</td><td>show all files</td></tr>
<tr><td>-e</td><td>extended directory</td></tr>
<tr><td>-r</td><td>recurse directories</td></tr>
</table>

#### Description

The dir command displays the contents of directories on an RBF disk image.

#### Examples

Displaying an extended directory on an RBF disk image:

    os9 dir -e l2tools,
                               Directory of l2tools,.
     Owner    Last modified    Attributes Sector Bytecount Name
    -------   ---------------  ---------- ------ --------- ----
      0.0     1988/06/02 2133   d-ewrewr       B       864 CMDS
      0.0     1988/06/02 2339   -----ewr     115      2003 Install1
      0.0     1988/06/02 2338   ------wr      E2      1315 Install2
      0.0     1988/06/02 2338   ------wr     10F      1316 InstallH

---

<h3 id="dsave_os9">DSAVE - Copy the contents of a directory or device</h3>

#### Syntax and Scope

    dsave {[<opts>]} {[<source>]} <target> {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
<table>
<tr><td>-b=size</td><td>size of copy buffer in bytes or K-bytes</td></tr>
<tr><td>-e</td><td>actually execute commands</td></tr>
<tr><td>-l</td><td>perform end of line translation on copy</td></tr>
<tr><td>-r</td><td>force rewrite on copy</td></tr>
<tr><td>-x=path</td><td>os9 executable to run the commands with, rather than the one the shell finds</td></tr>
</table>

#### Description

The dsave command recursively copies files from a directory to another device.

dsave runs `os9 copy` and `os9 makdir` to do the copying, and by default the shell finds `os9` as it would any command. Use -x to name the one to use, such as the one you just built. Without -e it only shows the commands. If a command fails, dsave stops and exits with its status.

---

<h3 id="dump_os9">DUMP - Display the contents of a binary file</h3>

#### Syntax and Scope

    dump {[<opts>]} {<file> [<...>]} {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
<table>
<tr><td>-a</td><td>dump output in assembler format (hex)</td></tr>
<tr><td>-b</td><td>dump output in assembler format (binary)</td></tr>
<tr><td>-c</td><td>don't display ASCII character data</td></tr>
<tr><td>-e</td><td>dump output in C format</td></tr>
<tr><td>-t</td><td>don't display header</td></tr>
<tr><td>-l</td><td>don't display line label/count</td></tr>
<tr><td>-z</td><td>decode DECB or Dragon DOS binary</td></tr>
</table>
#### Description

The dump command allows you to see the contents of any file, including binary files. It does this by displaying the data in hexadecimal format and providing cues such as offset labels and headers so that it is easy to reference the location of a specific byte. By default, the output of a typical dump will look like this:

      Addr     0 1  2 3  4 5  6 7  8 9  A B  C D  E F 0 2 4 6 8 A C E
    --------  ---- ---- ---- ---- ---- ---- ---- ---- ----------------
    00000000  0002 7612 004f 0001 0000 0200 00ff 5e12 ..v..O........^.
    00000010  0200 1200 0000 0000 0000 5805 0513 004c ..........X....L
    00000020  6576 656c 2049 4920 546f 6f6c f300 0000 evel II Tools...
    00000030  0000 0000 0000 0000 0000 0000 0000 0001 ................
    00000040  0003 2001 0028 0200 0012 0012 0308 0058 .. ..(.........X
    00000050  0000 0000 0000 0000 0000 0000 0079 3600 .............y6.
    00000060  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000070  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000080  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000090  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000a0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000b0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000c0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000d0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000e0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000f0  0000 0000 0000 0000 0000 0000 0000 0000 ................

Note that the address of the offset on the left column increases by 16 ($10) bytes each line, and the header above shows the position of the byte into that 16 byte line. An additional piece of information provided is the ASCII character table on the right that shows the ASCII representation of the characters on that line.

Additional command line options are provided to omit certain parts of the dump output, including the header and ASCII data. Also, the -a and -b options are provided to allow dumping of a file's contents into a format digestible by certain assemblers.

---

<h3 id="format">FORMAT - Create a disk image of a given size and type</h3>

#### Syntax and Scope

    format {[<opts>]} <disk> {[<...>]} {[<opts>]}

This command is intended to work on the host file system only.

#### Options
<table>
<tr><td>-bsX</td><td>bytes per sector (default = 256)</td></tr>
<tr><td>-cX</td><td>cluster size</td></tr>
<tr><td>-e</td><td>format entire disk (make full sized image)</td></tr>
<tr><td>-fX</td><td>image format: raw, jvc, vdk, dmk, sdf or hfe (default from the disk's extension, otherwise raw)</td></tr>
<tr><td>-LX</td><td>bytes in each track of a DMK image, header included: 6378 (the default) to 10560, or hfe for the 6400 bytes an HFE image has</td></tr>
<tr><td>-k</td><td>make OS-9/68K LSN0</td></tr>
<tr><td>-nX</td><td>disk name</td></tr>
<tr><td>-q</td><td>quiet; do not report format summary</td></tr>
</table>

#### Floppy Options
<table>
<tr><td>-4</td><td>48 tpi (default)</td></tr>
<tr><td>-9</td><td>96 tpi</td></tr>
<tr><td>-saX</td><td>sector allocation size (SAS, default = 8)</td></tr>
<tr><td>-sd</td><td>single density</td></tr>
<tr><td>-sd0</td><td>single density on track 0 only, the rest double (Dragon Beta)</td></tr>
<tr><td>-dd</td><td>double density (default)</td></tr>
<tr><td>-ss</td><td>single sided (default)</td></tr>
<tr><td>-ds</td><td>double sided</td></tr>
<tr><td>-tX</td><td>tracks (default = 35)</td></tr>
<tr><td>-stX</td><td>sectors per track (default = 18)</td></tr>
<tr><td>-szX</td><td>sectors for track 0 (default = 18)</td></tr>
<tr><td>-iX</td><td>interleave (default = 3)</td></tr>
<tr><td>-In[,m]</td><td>a track's first sector number, or one for each side of a double sided disk (default 1, or 0 for -k and a short track 0)</td></tr>
<tr><td>-dr</td><td>format a Dragon disk</td></tr>
</table>

#### Hard Drive Options
<table>
<tr><td>-lX</td><td>number of logical sectors (floppy options ignored)</td></tr>
</table>

#### Description

Without -f, the format comes from the disk's extension, and otherwise it is raw. A raw image replaces a file that exists, and any other format does not. Those formats always hold the whole disk, with or without -e, and can't be made with every layout: see the limits of each format in diskimage.h.

A DMK track is 128 + 6250 bytes, as MAME writes it, unless -L asks for more. HFE stores each side of a track in whole 256 byte blocks, so a 6250 byte track becomes 6272 bytes, and a DMK converted to HFE and back comes back with 6400 byte tracks. -Lhfe makes DMK images that length to start with, so the two compare equal. The extra bytes only lengthen gap 4: a layout that would not fit in 6250 bytes is still refused. An HFE image always has tracks of 6400 bytes in DMK terms, so -Lhfe may be given for it too. -L is refused for any other format.

The format command creates a file on the host file system which itself is an empty RBF disk image. This image can then be used to hold files and directories.

Besides the normal options, there are two other groups of options: floppy options and hard drive options. Each set of options are mutually exclusive, and aren't meant to be mixed together.

Floppy options allow an RBF image to be created with certain flags set in LSN0 which identify the physical aspect of the disk (single vs. double density, single or double sided, 48 or 96 tracks per inch, etc.). These options do not affect how files are read or written to the image. They are important, however, if you choose to bring the disk image over to a physical floppy disk. The floppy options should be manipulated to match the physical media to which the image will be transferred.

The hard drive option, -l, lets you specify the size of the RBF image you wish to create in sectors. Combined with the -bs option, you can create a disk image of considerable size with this option. Note that images created with the -l option shouldn't be transferred to floppy disks. Note that in order to create a fully sized disk image, the -e option needs to be used. Otherwise, the disk image will be made only large enough to accommodate the LSN0, bitmap and root directory sectors.

#### Example

To create an empty disk image that will fit neatly onto a 35 track single-sided 5.25" floppy disk, type:

    os9 format ss35.dsk -ss -t35 -e
    For a 40 track, double-sided 5.25" floppy disk image, type:
    os9 format ds40.dsk -ds -t40 -e
    For an 80 track, double-sided 3.5" floppy disk image, type:
    os9 format ds80.dsk -ds -t80 -e -9

---

<h3 id="free_os9">FREE - Display the amount of free space on an image</h3>

#### Syntax and Scope

    free {[<opts>]} {<disk> [<...>]} {[<opts>]}

This command is intended for RBF disk image files only.

#### Description

free displays the amount of free space on an RBF image.

#### Example
    os9 free l2tools
    "Level II Tools" created on 05/05/1988
    Capacity: 157KB (630 sectors) 1-sector clusters
    352 Free sectors, largest block 344 sectors
    Free space: 88KB (90112 bytes)

---

<h3 id="fstat_os9">FSTAT - Display the file descriptor sector for a file</h3>

#### Syntax and Scope

    fstat {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for RBF disk image files only.

#### Description

fstat displays information about a file from the file descriptor sector.

#### Example
    os9 fstat l2tools,cmds/wend
    File Information for l2tools,cmds/wend
      Attributes         : --e-rewr
      Owner              : 0.0
      Last modified date : 02/16/1987 00:09
      Link count         : 1
      File size          : 43 ($2B)
      Creation date      : 02/16/1987
      Segment list:
         1. LSN1 ($10D)   1 sector

---

<h3 id="gen">GEN - Prepare a disk image for booting</h3>

#### Syntax and Scope

    gen {[<opts>]} {<disk_image>}

This command will work on RBF disk images only.

#### Options
<table>
<tr><td>-b=bootfile</td><td>bootfile to copy and link to the image</td></tr>
<tr><td>-c</td><td>CoCo disk (default)</td></tr>
<tr><td>-d</td><td>Dragon disk</td></tr>
<tr><td>-e</td><td>Extended boot (fragmented)</td></tr>
<tr><td>-t=trackfile</td><td>kernel trackfile to copy to the image</td></tr>
<tr><td>-lX</td><td>special boot track/kernel track start LSN</td></tr>
</table>

#### Description

The gen command gives a disk image the ability to become a bootable disk for a CoCo, Dragon or MM/1.

#### Examples

* **Local files example:**
  ```bash
  os9 gen -b=OS9Boot -t=customtrack.bin new.dsk
  ```
  Copies the standalone boot file (`OS9Boot`) and kernel track file (`customtrack.bin`) from your host system and writes them directly into `new.dsk`.

* **Files inside an image example:**
  ```bash
  os9 gen -b=disk.dsk,folder/MyBootFile -t=disk.dsk,folder/ts.bin new.dsk
  ```
  Extracts the boot file and kernel track file located *inside* an existing disk image (`disk.dsk`), then writes them into `new.dsk`.

* **Default paths example:**
  ```bash
  os9 gen -b=disk.dsk, -t=disk.dsk, new.dsk
  ```
  Uses the standard default boot and track file locations inside `disk.dsk` to prepare `new.dsk` for booting.
  
---

<h3 id="id">ID - Display sector 0 of an image</h3>

#### Syntax

    id {[<opts>]} {<disk> [<...>]} {[<opts>]}

This command is intended for RBF disk images only.

#### Description

id displays information about an image from the identification sector (LSN 0).

#### Examples
    os9 id l2tools
    LSN0 Information:
      Total sectors   :   630
      Track size      :   18
      Bytes in bitmap :   79
      Sectors/Cluster :   1
      Root dir sector :   2
      Disk owner      :   0.0
      Disk attributes :   dsewrewr
      Disk ID         :   $5E12
      Disk format     :   $2 (48 TPI, Double Density, Single Sided)
      Sectors/track   :   18
      Boot sector     :   0
      Bootfile size   :   0
      Creation date   :   05/05/1988 19:00
      Disk name       :   Level II Tools
      Bytes/Sector    :   256
      Sectors Track 0 :   18

---

<h3 id="ident">IDENT - Display OS-9 module information</h3>

#### Syntax and Scope

    ident {[<opts>]} {<file> [<...>]} {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
<table>
<tr><td>-s</td><td>short output</td></tr>
</table>

#### Description

The ident command displays a summary of information about one or more OS-9 modules.

Both OS-9/6809 and OS-9/68K modules are shown, and -s gives each a line of its own for either. ident stops at the first thing in a file that isn't a module. A module with a bad header parity, a size too small for its header, or a size past the end of the file stops ident with an error.

#### Examples
    os9 ident l2tools,cmds/wcopy
    Header for : Wcopy
    Module size: $33C  #828
    Module CRC : $5A42B2 (Good)
    Hdr parity : $17
    Exec. off  : $00D2  #210
    Data size  : $0500  #1280
    Edition    : $43  #67
    Ty/La At/Rv: $11 $81
    Prog mod, 6809 Obj, re-ent, R/O

---

<h3 id="list_os9">LIST - Display contents of a text file</h3>

#### Syntax and Scope

    list {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for RBF disk image files only.

#### Description

The list command displays the contents of text files.

#### Examples
    os9 list l2tools,installh
    t
    *************************************
    *   L e v e l    I I    T o o l s   *
    *                                   *
    *  Copyright (C) 1988               *
    *  Alpha Software Technologies      *
    *  All rights reserved              *
    *                                   *
    *  Installation now in progress... *
    *************************************
    -t

---

<h3 id="makdir">MAKDIR - Create one or more directories</h3>

#### Syntax and Scope

    makdir {<dirname> [<...>]}

This command is intended for RBF disk images only.

#### Description

The makdir command creates directories.

---

<h3 id="modbust">MODBUST - Bust a single merged file of OS-9 modules into separate files</h3>

#### Syntax and Scope

    modbust {[<opts>]} {<file> [<...>]} {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Description

The modbust command will create separate files, each containing an OS-9 module, from a single file that contains one or more merged OS-9 modules. The resulting files are created on the host file system, and the names of the files reflect the name of the module.

Both OS-9/6809 and OS-9/68K modules are busted. A module whose header can't be right (a size smaller than its header or past the end of the file, or a name that doesn't end inside the module) stops modbust with an error, as does a module whose name isn't a plain file name, such as one with a `/` in it. The modules before it are still written.

---

<h3 id="padrom">PADROM - Pad a file to a specific length</h3>

#### Syntax and Scope

    padrom {[<opts>]} <padsize> {<file> [<...>]} {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
<table>
<tr><td>-b</td><td>place padding at the beginning of the file</td></tr>
<tr><td>-c[=]n</td><td>character to pad (n=dec, %bin, 0oct or $hex)</td></tr>
</table>
#### Description

The padrom command extends the size of a file to the passed size with the passed padding character.

The pad character must be from 0 to 255. A file already bigger than the pad size is left as it is, and padrom stops there with an error that names the file.

---

<h3 id="rename_os9">RENAME - Give a file a new filename</h3>

#### Syntax and Scope

    rename {<file> <newfilename>}

This command is intended for RBF disk image files only.

#### Description

The rename command renames a file with a new filename.

---

<h3 id="reveal_os9">REVEAL - Explain what lives at a given LSN of a disk image</h3>

#### Syntax and Scope

    reveal {[<opts>]} <disk> <lsn>[:<offset>]
    reveal -b <disk> <byte-offset>

This command is intended for RBF disk image files only.

#### Description

Reveal takes an LSN (and, optionally, a byte offset within that sector) or an absolute byte offset into the image, and explains, in plain English, exactly what lives at that location: a field of LSN0, a bitmap byte and the cluster/LSN range it tracks, a file descriptor and which field of it, a segment entry, a directory entry (and which byte of its name or LSN pointer), or a byte inside a file's data. If the LSN doesn't map to anything reveal recognizes, it reports whether the bitmap marks it allocated or free, and whether it falls within the boot track.

With `-b`, the offset is a byte position in the actual container file, including image headers and inter-sector data. Reveal recognizes image and track headers, sector ID fields, data address marks, sector data, data CRCs, JVC attribute bytes, unused raw-image slots on a short track zero, and HFE blocks no track side uses. A byte inside a logical sector's data is translated to its filesystem LSN and described as above. Other bytes are described at the container level, without interpreting them as filesystem data. Duplicated single-density bytes map to the same decoded sector byte. In an HFE image a byte of the file holds bit cells, so it is given as the decoded byte whose cells are mostly in it.

For gaps, reveal reports the distances to the nearest preceding and following sector fields in physical file order, with sector numbers, cylinders and sides. These need not be consecutive sector numbers on an interleaved disk. For example:

    Byte 495 is in inter-sector data, 6 bytes after the last byte of sector 1's data CRC (cylinder 0, side 0), and 30 bytes before sector 7's ID field (cylinder 0, side 0).

Distances are measured from the preceding field's last byte and the following field's first byte. Sector numbers in these descriptions are on-disk IDs, not OS-9 LSNs. Missing sectors do not renumber later LSNs. IDs and data belonging to rejected sectors can still be described as container structures, but are not interpreted as live filesystem sectors. Image headers and gaps can be examined even if the container does not hold a readable OS-9 filesystem.

Without `-b`, `LSN[:offset]` continues to address filesystem sector data; the optional offset must be smaller than the filesystem's bytes per sector. Numeric inputs accept decimal or a `0x` hexadecimal prefix.

Options:

    -b    Treat <offset> as an absolute byte offset from the start
          of the disk image, rather than an LSN[:offset] pair.
          Describe container fields and gaps, or filesystem contents
          when the byte is inside logical sector data.
    -d    Dragon disk (used to find the location of a boot track)

#### Example

    os9 reveal 68SDC.VHD -b 88179138

    Examining LSN 344,449, byte 194 of '68SDC.VHD'...

    This is byte 164,290 of file "/SOURCECODE/ASM/NITROS9/CMDS/grfdrv_older_source.lzh" (the 164,291st byte overall), found in the 2nd segment/extent of this file, which begins at LSN 344,064.

---

<h2 id="decb">decb</h2>

The following pages document the commands built into the decb tool. Its interface is similar to that of the os9 tool discussed in previous pages.

Issuing the decb command without any parameters will provide a list of available subcommands. Issuing a subcommand without any parameters will display help on using the subcommand.

Use decb to copy files to and from Disk BASIC formatted disk images to your host file system. While many commands will work fine on host file systems, some commands are designed to only be run on a Disk BASIC disk image or file within that image. The Scope section makes it clear in what context the command should be run.

<h3 id="decb_exec_option">The DECB executive's option</h3>

The DECB executive has one option specified before the sub-command:

<table>
<tr><td>-g<num></td><td>Granule count in FAT (used when writing)</td></tr>
<tr><td></td><td>68: 35 track disk (default)</td></tr>
<tr><td></td><td>78: 40 track disk</td></tr>
<tr><td></td><td>156: 80 track disk</td></tr>
</table>

This allows you to specify the number of granules available when writing to a disk image. Any count from 1 to 192 is accepted.

---

<h3 id="attr_decb">ATTR - Display or modify file attributes</h3>

#### Syntax and Scope

    attr {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for Disk BASIC disk image files only.

#### Options
<table>
<tr><td>-0</td><td>BASIC program</td></tr>
<tr><td>-1</td><td>BASIC data file</td></tr>
<tr><td>-2</td><td>Machine-language program</td></tr>
<tr><td>-3</td><td>Text file</td></tr>
<tr><td>-a</td><td>ASCII file</td></tr>
<tr><td>-b</td><td>Binary file</td></tr>
</table>
#### Description

Every file in the Disk BASIC file system possesses attributes. These attributes determine the representation of the file's contents, as well as what application the file is intended for. The attr command allows you to modify these attributes by specifying the above

#### Examples

Change a file's attribute to a text file:

    decb attr decb.dsk,TEST.DAT -3

---

<h3 id="binbust">BINBUST - Remove ambles from DECB binaries</h3>

#### Syntax and Scope

    binbust <input file> <output file>

This command is for a file from anywhere.

#### Options

No options.

#### Description

DECB binary files are composed of one or more data records, each preceded by a 5-byte header (type, length, load address), followed by a final 5-byte execution record. Binbust removes these record headers and trailers, concatenating the data blocks into a single unadorned binary file.

#### Examples

Process a file:

    decb binbust decb.dsk,EPROM.BIN dos.bin

---

<h3 id="copy_decb">COPY - Copy one or more files to a target directory</h3>

#### Syntax and Scope

    copy {[<opts>]} <srcfile> {[<...>]} <target> {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
<table>
<tr><td>-[0-3]</td><td>file type (when copying to a Disk BASIC image)</td></tr>
<tr><td></td><td>0 = BASIC program</td></tr>
<tr><td></td><td>1 = BASIC data file</td></tr>
<tr><td></td><td>2 = machine-language program</td></tr>
<tr><td></td><td>3 = text editor source file</td></tr>
<tr><td>-[a|b]</td><td>data type (a = ASCII, b = binary)</td></tr>
<tr><td>-l</td><td>perform end of line translation</td></tr>
<tr><td>-r</td><td>rewrite if file exists</td></tr>
<tr><td>-t</td><td>perform BASIC token translation</td></tr>
<tr><td>-c</td><td>perform segment concatenation on machine language loadables</td></tr>
</table>
#### Description

The copy command will create an exact copy of a file on either a Disk BASIC disk image or on the host file system. The -l option performs end of line translation when copying between the host file system and the Disk BASIC disk image. You should only use the -l option on text files, not binary files. If a file already exists on the destination disk image or file system, an error will be returned. If you want to force the copy, use the -r option.

With two or more source files, the target must be a directory, a Disk BASIC image (`decb.dsk,`) or an HDB-DOS drive of one (`hdb.dsk,:3`); each file keeps its name there. With -c, a file that isn't a machine-language program, or whose blocks or postamble are cut short, is refused. A file that can't be converted, or that doesn't fit on the disk, is an error and leaves no file behind.

#### Examples

Copying a file from a Disk BASIC disk image to the host:

    decb copy decb.dsk,TEST.BAS TEST.BAS
    Copying a BASIC file from the host to a Disk BASIC disk image with tokenization:
    decb copy myprog.bas -t decb.dsk,MYPROG.BAS
    Copying a text file from the host to a Disk BASIC disk image:
    decb copy -l -3 -a file.txt decb.dsk,file.txt

---

<h3 id="dir_decb">DIR - Display the directory of a Disk BASIC image</h3>

#### Syntax and Scope

    dir {[<opts>]} {<dir> [<...>]} {[<opts>]}

This command is intended for Disk BASIC disk images only.

#### Options
<table>
<tr><td>-u=display</td><td>show names as a Color Computer does, in Unicode: vdg, vdg-t1-inverse, vdg-t1-lc, gime-vdg-inverse, gime-vdg-lc or gime-hr</td></tr>
</table>

#### Description

The dir command displays the directory of a Disk BASIC disk image.

A name can hold bytes that aren't ASCII, such as the block graphics some disks draw pictures with in their directory. They are normally shown as a backslash and an octal number. With -u, they are shown as Disk BASIC's own DIR command shows them. The same byte looks different on different machines, so -u takes the display to follow:

<table>
<tr><td>vdg</td><td>Color Computer 1 or 2, with a 6847</td></tr>
<tr><td>vdg-t1-inverse</td><td>Color Computer 2 with a 6847T1, lowercase off</td></tr>
<tr><td>vdg-t1-lc</td><td>Color Computer 2 with a 6847T1, lowercase on</td></tr>
<tr><td>gime-vdg-inverse</td><td>Color Computer 3 with 32 columns, lowercase off</td></tr>
<tr><td>gime-vdg-lc</td><td>Color Computer 3 with 32 columns, lowercase on</td></tr>
<tr><td>gime-hr</td><td>Color Computer 3 with 40 or 80 columns</td></tr>
</table>

A 6847 has no lowercase, and shows it as inverse capitals. A 6847T1, and a Color Computer 3 with 32 columns, do the same as BASIC sets them up, but a program can turn their lowercase on. So vdg, vdg-t1-inverse and gime-vdg-inverse show the same characters, as do vdg-t1-lc and gime-vdg-lc.

On a terminal, block graphics are in color, and inverse capitals are in inverse video. In a file or a pipe there is no color, and inverse capitals are given as the lowercase they stand for. The terminal needs to use UTF-8. Control characters, which Disk BASIC doesn't show, are still given in octal.

Names shown with -u can't be typed back as the name of a file to another command.

#### Examples

Displaying a directory

    decb dir decb.dsk,

Displaying a directory as a Color Computer 1 or 2 would

    decb dir -u=vdg decb.dsk,

---

<h3 id="dsave_decb">DSAVE - Copy the contents of a directory or device</h3>

#### Syntax and Scope

    dsave {[<opts>]} {[<source>]} <target> {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
<table>
<tr><td>-e</td><td>actually execute commands</td></tr>
<tr><td>-l</td><td>perform end of line translation on copy</td></tr>
<tr><td>-r</td><td>force rewrite on copy</td></tr>
<tr><td>-t</td><td>perform BASIC token translation</td></tr>
<tr><td>-x=path</td><td>decb executable to run the commands with, rather than the one the shell finds</td></tr>
</table>

#### Description

The dsave command copies each file from a disk or directory to another.

dsave runs `decb copy` to do the copying, and by default the shell finds `decb` as it would any command. `-b=size` is accepted and ignored, since decb copy has no buffer size. Use -x to name the one to use, such as the one you just built. Without -e it only shows the commands. If a command fails, dsave stops and exits with its status.

Disk BASIC has no directories, so a source directory that holds one is refused when dsave reaches it. A Disk BASIC target needs its comma (`decb.dsk,`); a target that is a file without one is refused, since the copies would go to a folder of that name.

---

<h3 id="dskini">DSKINI - Create a Disk BASIC image of a given size</h3>

#### Syntax and Scope

    dskini {[<opts>]} <disk> {[<...>]} {[<opts>]}

This command is intended to work on the host file system only.

#### Options
<table>
<tr><td>-3</td><td>35 track disk (default)</td></tr>
<tr><td>-4</td><td>40 track disk</td></tr>
<tr><td>-8</td><td>80 track disk</td></tr>
<tr><td>-f<name></td><td>image format: raw, jvc, vdk, dmk, sdf or hfe (default from the disk's extension, otherwise raw)</td></tr>
<tr><td>-L<len></td><td>bytes in each track of a DMK image, header included: 6378 (the default) to 10560, or hfe for the 6400 bytes an HFE image has (see os9 <a href="#format">format</a>)</td></tr>
<tr><td>-h<num></td><td>create <num> HDB-DOS drives</td></tr>
<tr><td>-n<name></td><td>HDB-DOS disk name</td></tr>
<tr><td>-s</td><td>create a "skitzo" disk</td></tr>
</table>
#### Description

The dskini command creates a file on the host file system which itself is an empty Disk BASIC disk image. This image can then be used to hold files.

#### Examples

To create an empty disk image that will fit neatly onto a 35 track single-sided 5.25" floppy disk, type:

    decb dskini ss35.dsk -3
    For a 40 track, single-sided 5.25" floppy disk image, type:
    decb dskini ss40.dsk -4
    For an 80 track, single-sided 3.5" floppy disk image, type:
    decb dskini ss80.dsk -8
    For a disk image containing 124 HDB-DOS 35 track single-sided virtual drives:
    decb dskini hdbdrives.dsk -h124
    For a DMK image, by its extension or by asking for it:
    decb dskini ss35.dmk
    decb dskini -fdmk ss35.img
    For a DMK image whose tracks are as long as an HFE image's, or an HFE image:
    decb dskini -Lhfe ss35.dmk
    decb dskini ss35.hfe

Without -f, the format comes from the disk's extension, and otherwise it is raw. Only a raw image can hold more than one HDB-DOS drive. An existing disk in another format than the one asked for is left alone.

---

<h3 id="dump_decb">DUMP - Display the contents of a binary file</h3>

#### Syntax and Scope

    dump {[<opts>]} {<file> [<...>]} {[<opts>]}

This command will work on Disk BASIC and RBF disk image files as well as host files.

#### Options
<table>
<tr><td>-a</td><td>dump output in assembler format (hex)</td></tr>
<tr><td>-b</td><td>dump output in assembler format (binary)</td></tr>
<tr><td>-c</td><td>don't display ASCII character data</td></tr>
<tr><td>-e</td><td>dump output in C format</td></tr>
<tr><td>-t</td><td>don't display header</td></tr>
<tr><td>-l</td><td>don't display line label/count</td></tr>
<tr><td>-z</td><td>decode DECB or Dragon DOS binary</td></tr>
</table>
#### Description

The dump command allows you to see the contents of any file, including binary files. It does this by displaying the data in hexadecimal format and providing cues such as offset labels and headers so that it is easy to reference the location of a specific byte. By default, the output of a typical dump will look like this:

      Addr     0 1  2 3  4 5  6 7  8 9  A B  C D  E F 0 2 4 6 8 A C E
    --------  ---- ---- ---- ---- ---- ---- ---- ---- ----------------
    00000000  0002 7612 004f 0001 0000 0200 00ff 5e12 ..v..O........^.
    00000010  0200 1200 0000 0000 0000 5805 0513 004c ..........X....L
    00000020  6576 656c 2049 4920 546f 6f6c f300 0000 evel II Tools...
    00000030  0000 0000 0000 0000 0000 0000 0000 0001 ................
    00000040  0003 2001 0028 0200 0012 0012 0308 0058 .. ..(.........X
    00000050  0000 0000 0000 0000 0000 0000 0079 3600 .............y6.
    00000060  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000070  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000080  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000090  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000a0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000b0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000c0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000d0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000e0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000f0  0000 0000 0000 0000 0000 0000 0000 0000 ................

Note that the address of the offset on the left column increases by 16 ($10) bytes each line, and the header above shows the position of the byte into that 16 byte line. An additional piece of information provided is the ASCII character table on the right that shows the ASCII representation of the characters on that line.

Additional command line options are provided to omit certain parts of the dump output, including the header and ASCII data. Also, the -a and -b options are provided to allow dumping of a file's contents into a format digestible by certain assemblers.

---

<h3 id="free_decb">FREE - Display the number of free granules</h3>

#### Syntax and Scope

    free {[<opts>]} {<disk> [<...>]} {[<opts>]}

This command is intended for Disk BASIC disk image files only.

#### Description

free displays the number of free granules.

#### Examples

    decb free decb.dsk,
	Free granules: 1 (2304 bytes)

---
<h3 id="fstat_decb">FSTAT - Display the file descriptor sector for a file</h3>

#### Syntax and Scope

    fstat {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for Disk BASIC disk image files only.

#### Description

fstat displays detailed information about a file.

For a binary M/L program, fstat also lists the blocks LOADM would load, each with its start address and length in hexadecimal and decimal, and the exec address from its postamble. If the file goes on after the postamble with the symbol table that EDTASM's `/WS` switch or ZBUG's `PS` command writes, fstat lists its symbols and their values, newest first as EDTASM keeps them, and notes a macro's name, a symbol that was never defined, one defined twice with different values, and one that may be given a new value, such as `NARG`. Bytes after the postamble that aren't such a table, or that hold a symbol name with a character that isn't printable, are only counted.

Some things to know when reading a symbol table:

* A macro is listed without a value, as the one in the table is only the place in memory where EDTASM kept the macro's text.
* `macro undefined` is often a mistyped opcode. EDTASM takes an opcode it doesn't know to be a macro, so `NOPE` is added to the table. A macro that is used before it is defined is listed the same way.
* DISK EDTASM+ 01.00.00 never defines a symbol given a value with `SET`: it reports `UNDEFINED SYMBOL`, uses zero for the value, and fstat lists the symbol as undefined. This is an error in EDTASM. It is corrected by changing the byte at `$3986` from `$02` to `$03` once EDTASM is in memory, and fstat then lists the symbol as redefinable.

#### Example
	decb fstat DISK.DSK,FILE.DOC
	File Information for DISK.DSK,FILE.DOC
	  File type          : Data
	  Data type          : ASCII
	  File size          : 3769 bytes
	  First granule      : 31
	  Last sector        : 185 bytes
	  FAT chain          : [31:2304] [28:1465]

	decb fstat DISK.DSK,PROG.BIN
	File Information for DISK.DSK,PROG.BIN
	  File type          : M/L Program
	  Data type          : Binary
	  File size          : 52 bytes
	  First granule      : 34
	  Last sector        : 52 bytes
	  FAT chain          : [34:52]
	  LOADM blocks       :
	    Block 1          : start $0E00 (3584), length $0007 (7)
	    Block 2          : start $0F00 (3840), length $0002 (2)
	  Exec address       : $0E00 (3584)
	  Symbol table       : 3 symbols
	    DONE   $0004 (4)
	    START  $0E00 (3584)
	    LOOP   $0E05 (3589)

---

<h3 id="hdbconv">HDBCONV - Converts an HDB-DOS disk image into a 512-byte sector compatible one</h3>

#### Syntax and Scope

    hdbconv {[<opts>]} <srcfile> {[<...>]} <target> {[<opts>]}

#### Options
<table>
<tr><td>-2</td><td>go from 512-byte sector to 256-byte sector</td></tr>
<tr><td>-5</td><td>go from 256-byte sector to 512-byte sector (default)</td></tr>
</table>
#### Description

This command converts an HDB-DOS disk image into a 512-byte sector compatible one. The source must be a raw disk image, and an existing target that looks like a disk image is not replaced.

---

<h3 id="kill">KILL - Remove files from a Disk BASIC image</h3>

#### Syntax and Scope

    kill {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for Disk BASIC disk images only.

#### Description

kill will permanently remove a file from the disk.

#### Examples

Killing a file on a Disk BASIC disk image:

    decb kill decb.dsk,KILLME.BIN

---

<h3 id="list_decb">LIST - Display the contents of a file</h3>

#### Syntax and Scope

    list {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for Disk BASIC disk image files.

#### Options
<table>
<tr><td>-t</td><td>perform BASIC token translation</td></tr>
<tr><td>-s</td><td>perform S-Record encoding of binary</td></tr>
</table>

The list command displays the contents of text files. It can list ASCII text files, as well as both ASCII and tokenized BASIC files.

#### Examples
    decb list -t games.dsk,start.bas
    10 CLS
    20 PRINT "START GAME"
    30 LOADM "GAME"
    40 EXEC

---

<h3 id="reveal_decb">REVEAL - Explain a disk image location</h3>

    decb reveal <disk> <lsn>[:<offset>]
    decb reveal -b <disk> <byte-offset>

Explain a zero-based LSN (track * 18 + sector - 1), optionally with a byte
offset from 0 through 255. Reveal identifies FAT links, directory entry fields,
reserved sectors, file ownership and file byte offsets, allocation space past
EOF, and free or unclaimed granules. The executive's `-g` option controls the
granule count for extended disks. Disk paths accept the usual `,:drive[+offset]`
selection for raw images.

With `-b`, the offset is absolute within the image file. Reveal describes image
and track headers, sector ID fields, CRCs, attributes and gaps, then explains
the filesystem location if the byte belongs to sector data. Raw, DMK, SDF,
HFE, VDK and JVC images are supported. Numbers accept decimal or a `0x` hexadecimal
prefix. Missing sectors and unreadable filesystem metadata are reported;
granule chains are bounded to safely inspect damaged images.

<h3 id="rename_decb">RENAME - Give a file a new filename</h3>

#### Syntax and Scope

    rename {<file> <newfilename>}

This command is intended for Disk BASIC disk image files only.

#### Description

The rename command renames a file with a new filename.

---

<h2 id="cecb">cecb</h2>

The following pages document the commands built into the cecb tool. Its interface is similar to that of the os9 tool discussed in previous pages.

Issuing the cecb command without any parameters will provide a list of available subcommands. Issuing a subcommand without any parameters will display help on using the subcommand.

Use cecb to copy files to and from Color BASIC and Micro Color BASIC formatted cassette images to your host file system. While many commands will work fine with host file systems, some commands are designed to only be run on a BASIC cassette image or file within that image. The Scope section makes it clear in what context the command should be run.

Cecb can work with WAV, CAS, and C10 cassette file containers.

#### Syntax and Scope

    cecb {[<opts>]} <subcommand>

This command is intended for BASIC cassette and disk image files only.

#### Options
<table>
<tr><td>-r[real]</td><td>Set WAV file FSK aspect ratio for autodetection. Default: 1.85</td></tr>
<tr><td>-t[%]</td><td>Set WAV file FSK aspect ratio threshold. Default: 0.3 (30%)</td></tr>
<tr><td>-n[%]</td><td>Set near-zero threshold for WAV samples. Default: 0.00001 (0.001%)</td></tr>
<tr><td>-s[n]</td><td>Start at sample/bit [n] in the input file.</td></tr>
<tr><td>-z</td><td>Suggest MC-10 mode. Use MC-10 WAV files and MicroColor BASIC tokens.</td></tr>
</table>
% is a decimal number between 0 and 1. A value can also be the next argument, as in `-r 1.85`.

The MC10 mode gives the command hints on when to use MC10 characteristics. It uses different audio wave forms in WAV files. It also uses MC10 (and MCX128) BASIC tokens.

The C10 format defaults to MC10 formats. The WAV and CAS default to CoCo formats.

The aspect ratio mentioned above is low frequency divided by the high frequency. People normally think the two FSK Color Computer tape format frequencies are 2400 Hz and 1200 Hz. This is an aspect ratio of 2.0. But the actual ratio coming from the Color Computer's circuitry is 1.85. The value is adjustable because aging tapes, and badly configured tape players, can cause the ratio to drift over time.

---
<h3 id="bulkerase">BULKERASE - Create a cassette image of a given characteristics.</h3>

#### Syntax and Scope

    bulkerase {[<opts>]} <file> {[<...>]} {[<opts>]}

This command is intended to work on the host file system only.

#### Options
<table>
<tr><td>-s[num]</td><td>Sample rate of WAV file (11025, 22050, 44100, etc. Default: 22050).</td></tr>
<tr><td>-b[num]</td><td>Bits per sample of WAV files (8, 16, 24, 32, default: 16).</td></tr>
<tr><td>-l[num]</td><td>Length of silence to record in WAV file. (default: 0.5 seconds).</td></tr>
</table>
#### Description

The bulkerase command creates a file on the host file system which itself is an empty Cassette BASIC image. This image can then be used to hold files. The name decides the kind of image: a name ending in `.wav` makes a WAV file of silence, and one ending in `.cas` or `.c10` makes an empty CAS file. Other names are skipped. An existing file is emptied.

The options apply to WAV files only. `-b` must be 8, 16, 24 or 32, `-s` above 0, and `-l` not negative. If an image can't be made, bulkerase says so and exits with an error once it has tried the others.

#### Examples

To create an empty image, type:

    cecb bulkerase test.wav
    Creating WAV file: test.wav
          Sample Rate: 22050
      Bits Per Sample: 16
       Silence Length: 0.500000

---

<h3 id="dir_cecb">DIR - Display the directory of a Cassette BASIC image</h3>

#### Syntax and Scope

    dir {[<opts>]} {<dir> [<...>]} {[<opts>]}

This command is intended for Cassette BASIC images only.

#### Description

The dir command displays the directory of a BASIC cassette image.

#### Examples

Displaying a directory

    cecb dir test.wav,
    Directory of: test.wav,

      HELLO    0 ($00) B ($00)

---
<h3 id="fstat_cecb">FSTAT - Display the file descriptor for a file</h3>

#### Syntax and Scope

    fstat {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for Cassette BASIC images only.

#### Description

fstat displays detailed information about a file: its type, whether it is ASCII or binary, whether it is written with gaps between blocks, and, for a machine language program, its load and execution addresses. A value Color BASIC doesn't write is shown in hex. A file that isn't on a cassette image is reported as such. If any file given can't be opened, fstat still shows the others, and exits with an error.

#### Example
	cecb fstat test.wav,HELLO
	File Information for test.wav,HELLO
	  File type            : BASIC Program ($00)
	  Data type            : Binary ($00)
	  Gap type             : No ($00)
	  ML Load Address      : 0 ($0000)
	  ML Execution Address : 0 ($0000)

---

<h3 id="dump_cecb">DUMP - Display the contents of a binary file</h3>

#### Syntax and Scope

    dump {[<opts>]} {<file> [<...>]} {[<opts>]}

This command will work on Disk BASIC, RBF disk image files and Cassette files as well as host files.

#### Options
<table>
<tr><td>-a</td><td>dump output in assembler format (hex)</td></tr>
<tr><td>-b</td><td>dump output in assembler format (binary)</td></tr>
<tr><td>-c</td><td>don't display ASCII character data</td></tr>
<tr><td>-e</td><td>dump output in C format</td></tr>
<tr><td>-t</td><td>don't display header</td></tr>
<tr><td>-l</td><td>don't display line label/count</td></tr>
<tr><td>-z</td><td>decode DECB or Dragon DOS binary</td></tr>
</table>
#### Description

The dump command allows you to see the contents of any file, including binary files. It does this by displaying the data in hexadecimal format and providing cues such as offset labels and headers so that it is easy to reference the location of a specific byte. By default, the output of a typical dump will look like this:

      Addr     0 1  2 3  4 5  6 7  8 9  A B  C D  E F 0 2 4 6 8 A C E
    --------  ---- ---- ---- ---- ---- ---- ---- ---- ----------------
    00000000  0002 7612 004f 0001 0000 0200 00ff 5e12 ..v..O........^.
    00000010  0200 1200 0000 0000 0000 5805 0513 004c ..........X....L
    00000020  6576 656c 2049 4920 546f 6f6c f300 0000 evel II Tools...
    00000030  0000 0000 0000 0000 0000 0000 0000 0001 ................
    00000040  0003 2001 0028 0200 0012 0012 0308 0058 .. ..(.........X
    00000050  0000 0000 0000 0000 0000 0000 0079 3600 .............y6.
    00000060  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000070  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000080  0000 0000 0000 0000 0000 0000 0000 0000 ................
    00000090  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000a0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000b0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000c0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000d0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000e0  0000 0000 0000 0000 0000 0000 0000 0000 ................
    000000f0  0000 0000 0000 0000 0000 0000 0000 0000 ................

Note that the address of the offset on the left column increases by 16 ($10) bytes each line, and the header above shows the position of the byte into that 16 byte line. An additional piece of information provided is the ASCII character table on the right that shows the ASCII representation of the characters on that line.

Additional command line options are provided to omit certain parts of the dump output, including the header and ASCII data. Also, the -a and -b options are provided to allow dumping of a file's contents into a format digestible by certain assemblers.

---
<h3 id="dumpblock_cecb">DUMPBLOCK - Scan and print a hex dump of CoCo Cassette blocks</h3>

#### Syntax and Scope

    dumpblock {[<opts>]} <imagefile> {[<opts>]}

This command is intended for Cassette BASIC images (`.wav`, `.cas`, `.c10`) only.

#### Description

The `dumpblock` command scans a Color Computer cassette image file sequentially, printing the header details (block type, length, checksum, and exact image position markers) followed by a dump of each raw block's contents. It uses the same formatter as `os9 dump`, `decb dump`, and `cecb dump`, with offsets restarting at zero for each block. It continues through non-fatal checksum warnings and end-of-file blocks (type `0xFF`) to scan the entire image.

#### Options

* `-h`, `-?` : Show the help message and exit.
* `-a` : Dump output in assembler format (hex).
* `-b` : Dump output in assembler format (binary).
* `-e` : Dump output in C format.
* `-c` : Omit ASCII character data.
* `-t` : Omit the dump column header.
* `-l` : Omit line labels/counts.

Formatting options may be combined and placed before or after the image name.
Block metadata is always displayed. When output is a terminal, all four dump
commands show printable ASCII byte values and characters in green; redirected
output contains no color codes. Checksum warnings are also colored on a terminal.

#### Examples

Scanning a `.cas` image and dumping a header block:

Scanning a `.wav` image file:

    cecb dumpblock -t test.wav
    Scanning blocks in: test.wav
    Format: WAV
    ------------------------------------------------------------
    Block: Type=0x00, Len=15, CKSUM=0x02, End Sample=243200

    00000000  4845 4c4c 4f20 2020 0000 0042 4153 49   HELLO   ...BASI

---
<h3 id="list_cecb">LIST - Display the contents of a file</h3>

#### Syntax and Scope

    list {[<opts>]} {<file> [<...>]} {[<opts>]}

This command is intended for BASIC image files.

#### Options
<table>
<tr><td>-t</td><td>perform BASIC token translation</td></tr>
<tr><td>-s</td><td>perform S-Record encoding of binary</td></tr>
</table>

The list command displays the contents of text files. It can list ASCII text files, as well as both ASCII and tokenized BASIC files.

#### Examples
    cecb list -t games.cas,START
    10 CLS
    20 PRINT "START GAME"
    30 LOADM "GAME"
    40 EXEC

---

<h3 id="copy_cecb">COPY - Copy one or more files the end of a target image</h3>

#### Syntax and Scope

    copy {[<opts>]} <srcfile> {[<...>]} <target> {[<opts>]}

This command will work on Disk BASIC, RBF disk image files and Cassette image as well as host files.

#### Options

<table>
<tr><td>-[0-3]</td><td>file type (when copying to a Cassette BASIC image)</td></tr>
<tr><td></td><td>0 = BASIC program</td></tr>
<tr><td></td><td>1 = BASIC data file</td></tr>
<tr><td></td><td>2 = machine-language program</td></tr>
<tr><td></td><td>3 = text editor source file</td></tr>
<tr><td>-[a|b]</td><td>data type (a = ASCII, b = binary)</td></tr>
<tr><td>-[g|n]</td><td>gap mode (g = gaps, n = no gaps)</td></tr>
<tr><td>-d&lt;n&gt;</td><td>load address</td></tr>
<tr><td>-e&lt;n&gt;</td><td>execution address</td></tr>
<tr><td>-l</td><td>translate line endings</td></tr>
<tr><td>-t</td><td>entokenize BASIC ASCII text</td></tr>
<tr><td>-k</td><td>detokenize BASIC program</td></tr>
<tr><td>-s</td><td>encode as Motorola S-record</td></tr>
<tr><td>-f</td><td>decode Motorola S-record</td></tr>
<tr><td>-c</td><td>concatenate machine-language segments</td></tr>
<tr><td>-p</td><td>honor global start position (may overwrite data)</td></tr>
</table>

#### Description

The copy command adds a file to the end of a cassette image, or copies a file from a cassette image to the host file system or a disk image. The -l option performs end of line translation when copying between the host file system and the cassette image. You should only use the -l option on text files, not binary files. There is no -r option: a file copied to a cassette image is always added after what is already there.

The -f option reads S0, S1, S5, S6 and S9 records, in upper or lower case, and makes a machine-language program of a block for each S1 record. Records with addresses wider than 16 bits (S2, S3, S7 and S8), a bad checksum, or a line that isn't an S-record are refused with the line number.

#### Examples

Copying a file from a cassette image to the host:

    cecb copy cecb.wav,TEST test.bas
    Copying a BASIC file from the host to a cassette image with tokenization:
    cecb copy myprog.bas -t cecb.wav,MYPROG
    Copying a text file from the host to a cassette BASIC image:
    cecb copy -l3a file.txt cecb.wav,FILE

---

<h3 id="leader_cecb">LEADER - Analyse leader in a WAV file.</h3>

#### Syntax and Scope

    leader <wavfile>

This command looks for alternating frequencies with the aspect ratio specified in the cecb executive options. Statistics are provided for each block found: its frequencies and its signal level.

#### Options

#### Description

During preservation of CoCo cassette tapes, recovering data is essential. There are two known frequencies that are written. But due to a variety of factors the wave forms captured can be shifted in frequency. With this command, you can try different aspect ratios (and thresholds) to see if any leaders are found. You can then use the results to tune further data extraction attempts.

A leader is a steady tone, so its level shows how well a tape was recorded and captured. Levels are in dBFS, decibels relative to the largest value the WAV file can hold, so 0 dBFS is full scale and quieter signals are negative.

* **Peak level** is the largest sample, of either sign. The positive and negative peaks are also shown, as a lopsided wave can be read differently by the two halves of a zero crossing.
* **RMS level** is the average power of the leader, with any DC offset left out. On this scale a full scale sine wave is -3.0 dBFS.
* **Crest factor** is the peak level less the RMS level. A clean sine wave is 3.0 dB and a square wave 0.0 dB. Clipping lowers it; noise and spikes raise it.
* **RMS range** is the quietest and loudest RMS level over 20 ms windows of the leader. A wide range means the level wavers, from dropouts or a stretched or poorly aligned tape.
* **DC offset** is the average of the samples, as a percentage of full scale. A large offset moves the wave off the zero crossing threshold.
* **Clipped samples** counts samples at the lowest or highest value the file can hold. Any at all mean the capture was too hot and the wave was flattened.

#### Examples

    cecb -r1.5 -t0.25 leader file.wav

    Leader analysis. Find alternating frequencies.
	Target ratio: 1.500 (1.125 - 1.875)

	Block length 0.7142 seconds (71685-103180)
	Zero crossing count: 515
	Average ratio: 1.905
	High frequency average: 2100.0 Hz, max: 2100.0 Hz (21 samples), min: 2100.0 Hz (21 samples)
	Low frequency average: 1102.5 Hz, max: 1102.5 Hz (40 samples), min: 1102.5 Hz (40 samples)
	Peak level: -2.2 dBFS (positive -2.2 dBFS, negative -2.2 dBFS)
	RMS level: -5.2 dBFS, crest factor: 3.0 dB
	RMS range: -5.2 dBFS to -5.2 dBFS over 35 windows of 20 ms
	DC offset: +0.00% of full scale
	Clipped samples: 0 of 31495

The numbers after block length are the start and end samples. The numbers of samples after the highest and lowest frequencies are the lengths of those waves: a wave is a whole number of samples long, so a frequency can only change in the steps these show. At 44100 Hz, a 2100 Hz wave is 21 samples, and one sample more or less moves it by about 100 Hz.

---

<h3 id="score_cecb">SCORE - Grade a WAV capture by how surely a CoCo would load it.</h3>

#### Syntax and Scope

    score {[<opts>]} <wavfile> {[<opts>]}

This command reads each file on a WAV recording the way a Color Computer's own ROM would, and grades how surely a CoCo would load it.

#### Options

    -T<up>,<down> = The CoCo's input switches high above +up dBFS and
                    low below -down dBFS. Default: -23,-35
    -T<up>,+<down> = The same, but low below +down dBFS: both levels
                    on positive swings.
    -Tnone        = Switch at every zero crossing.
    -H<dB>        = Instead, put the positive level this far under
                    each file's typical half cycle peak.
    -C<ms>        = Input coupling time constant. Default: 20
    -P<machine>   = coco1 or coco2: the input levels measured on one
                    of each, and the levels at which each file reads.
    -v            = List every block.

#### Description

`cecb dir` and `cecb copy` decode a recording with ToolShed's own decoder, which finds data a CoCo cannot, and can miss data a CoCo can read. `score` instead uses a model of Color BASIC's cassette read routines: the input passes through the cassette port's AC coupling and comparator, is sampled on the ROM's 28-cycle polling loop at the CoCo's 0.894886 MHz clock, and is decoded by the ROM's sync (CASON) and block reader (GETBLK), with BASIC's own timing limits, in the order CLOADM calls them. The model was checked against Color BASIC 1.2 running in MAME, where it reads and fails at the same tape speeds, and against a real CoCo 1, where it named the blocks that failed on every load of five real captures.

A recording with several files on it is read through once to find them, and each file is then graded on its own. Each is read from 16 start points, 5 ms apart, as loads on a real CoCo start at different points of a leader. For every bit, `score` measures how far the edge that ended its measurement was from the poll that splits a 1 from a 0 (one poll is 31.3 µs). The grade, from 0 to 100, is the lowest of:

* reading: under 16 of 16 start points, at most 49, in proportion;
* bit timing: 50 + 40 × m ÷ 3, where m is the worst bit's margin in polls. A CoCo 1 recorded directly gives about 3 polls, about 90; ideal audio about 4.8 polls, 100;
* clipping: at most 95 if any sample clips.

The tape score is its weakest file's. These weights are provisional.

It also says whether the 1 bits or the 0 bits come closer to flipping, which shows whether the tones run slow or fast, and it tells a recording too quiet to switch a CoCo's input apart from one with no CoCo data at all.

The default comparator levels, -23 and -35 dBFS, come from one CoCo 1 hearing the captures played as recorded through a Mac's headphone jack at volume -10.8 dB. The input needs a larger positive swing than negative. Another playback chain or volume moves these levels; set them with `-T`, or with `-H` relative to each file's own level.

`-Pcoco1` and `-Pcoco2` use the levels measured on one CoCo 1 and one CoCo 2 (Color BASIC 1.2, Extended Color BASIC 1.1), and add each file's playback window: the file is turned down and up, -24 to +12 dB in 1 dB steps, read from two start points at each, and `score` reports the gains, in dB from as recorded, at which that machine reads it. The CoCo 1's levels (-23 and -35 dBFS, the default) are for files played through a Mac's headphone jack at volume -10.8 dB. The CoCo 2's levels are for the same jack and volume. Its input goes high above a positive level and low again below a lower positive level, rather than below a negative one, so as a recording gets quieter its high half cycles shrink and its low ones stretch: it reads clean, quiet tones only down to about -16 dBFS, where the CoCo 1 reads to about -20, yet it loads loud real tapes slightly better. Its levels, -26 dBFS up and +(-30) dBFS down (`-T -26,+-30`), named the failing blocks of all seven real captures it loaded. `-T` overrides a preset's levels.

#### Examples

    cecb score "Radio Ball.wav"

    Radio Ball.wav: 2 files.
    The input switches at -23.0 dBFS on positive swings and -35.0 dBFS on negative ones.

          at     file      type  reads  worst bit       typ pk  score  limited by
        0:00  TYPE       0    16/16   40.9 us 1.31p   -6.5    67  bit timing: 1 bits near the split (slow)
        0:04  TYPE       0    16/16   45.4 us 1.45p   -6.2    69  bit timing: 1 bits near the split (slow)

    Tape score: 67 (its weakest file, TYPE     at 0:00). 2 of 2 files read from every start.

    cecb score -Pcoco2 "Radio Ball.wav"

    Radio Ball.wav: 2 files.
    The input switches high above -26.0 dBFS and low below +(-30.0 dBFS), both on positive swings.

    Model: the CoCo 2, played through a Mac's headphone jack at volume -10.8 dB.
    Window: the gains, in dB from as recorded (scanned -24 to +12), at which it reads.

          at     file      type  reads  worst bit       typ pk  score  window            limited by
        0:00  TYPE       0    16/16   38.5 us 1.23p   -6.5    66  -1..>=+12         bit timing: 1 bits near the split (slow)
        0:04  TYPE       0    16/16   42.8 us 1.37p   -6.2    68  -2..>=+12         bit timing: 1 bits near the split (slow)

    Tape score: 66 (its weakest file, TYPE     at 0:00). 2 of 2 files read from every start.

---

<h2 id="ar2">ar2</h2>

Ar is a utility modeled loosely after the archive utility in "Software Tools" the Kernighan & Plauger book. Its purpose is to gather together files into a common file to save disk space, keep related files together, ease the transmission of files by telephone, and other similar uses. It preserves file attributes such as last-modify date, creation date, owner, and permissions. Ar uses Lempel-Zev compression on text and binary files, so substantial space savings can result. Several versions of the same file can be kept in one archive without file name contention.

Carl Kreider, author of ar and ar2, at the 6th Annual Atlanta CoCo Fest, October 1995

The command line syntax is:

    ar <-command>[options] <archive_name> [file_specification(s)]

The items enclosed in <> are required and those in [] are optional.

The commands operate on the archive in some way:
<table>
<tr><td>d</td><td>delete file(s) from the archive</td></tr>
<tr><td>m</td><td>move file(s) to the archive (add and then delete)</td></tr>
<tr><td>p</td><td>print file(s) to standard output</td></tr>
<tr><td>t</td><td>print a table of contents for the archive</td></tr>
<tr><td>u</td><td>update/add file(s) to the archive</td></tr>
<tr><td>x</td><td>extract file(s) from the archive</td></tr>
</table>
The options modify the behavior of a command:
<table>
<tr><td>a</td><td>include all versions of specified files (affect p,t,x commands)</td></tr>
<tr><td>bnn</td><td>set compression to 'nn' bits maximum (affects u command)</td></tr>
<tr><td>o</td><td>make archives compatible with old ar (affects u command)</td></tr>
<tr><td>s</td><td>suppress compression of binaries (affects u command)</td></tr>
<tr><td>ss</td><td>suppress compression of all files (affects u command)</td></tr>
<tr><td>z</td><td>get names of files to process from standard input</td></tr>
</table>
Most of these commands and modifiers are obvious, but the detailed operation is not so obvious. A version number is kept as part of the header record associated with each file in the archive. The current file has a version number of '0'. Older versions of files with the same names have successively greater numbers. Commands normally operate only on the current version of each file -- those with a version of '0'. The 'a' option will cause all versions to be selected. To avoid name conflicts on extraction, the version number for all but the current version will be appended to the name of the created file.

Ar will normally compress binary modules, but these may not compress well using Lempel-Zev compression. It is possible for files to actually grow, although this is less likely as the number of bits used increases.

A file spec can include the meta characters '?' (matches any single character) and '*' (matches any string of zero or more characters). Thus the following examples are valid file specifications:

        *.c       matches ar.c, dir.c, but not dir.h or dir.cc
        ar.?      matches ar.c, ar.h, but not ar.ch
        a*z       matches az, abz, abcz, abcdz, etc.
        *.*       matches anything with at least one dot in it
        *         matches anything and everything

Since the stock OS9 (6809) shell, as well as the MSDOS command.com, does not expand any meta characters, Ar provides internal expansion of same. This is transparent under OSK and UNIX when using Ar for update since it also accepts a list of files on the command line. In the case of extraction, deletion, and printing, we do not want the shell to generate filenames from the current directory. In this case, any file specification containing meta characters must be quoted to protect it from the shell.

Meta characters can be used for files both bound for the archive and for files to be extracted. The p, t, and x commands default to '\*' if no explicit file list is given. The u and d commands MUST have a file spec. The file specification can include a path list if it is not absolute. That is, '/d0/work/\*.c' will not be accepted, but 'work/\*.c' will be. During extraction, if the directory in the path list of the archived file cannot be found, it will be created. Here are some sample command lines.

Print all files, even old versions:
    ar -pa archfile
Print all current files:
    ar -p archfile
Print all current files with '.c' suffix:
    ar -p archfile *.c
Print only 'file.c' :
    ar -p archfile file.c
The x and t commands would work the same way, but the u command is slightly different. Sample command lines follow.

Add all files with '.c' suffix without compression:
    ar -us archfile *.c
Add ALL files; compress all except modules:
    ar -u archfile *
Add only 'command', but don't compress it:
    ar -us archfile command
Add only 'file.c':
    ar -u archfile file.c

If a file with the same name as the one to be added exists in the archive already, the version number of the existing one is incremented and the new version is added to the end of the archive. The attribute section of the file descriptor is saved in the archive and restored to the file (as much as is possible) on extraction. OS9 limits this to owner, creation date, last modified date, and permissions. Size, of course, will be the same.

Pre-extension is used during extraction to avoid segment table overflow problems, and will be added to update as soon as the mechanism becomes clear.

The concatenation of two '.ar' files is still an archive, with certain limitations. If a duplicate file with duplicate version appears in both archives prior to concatenation, only the last one physically in the archive file will be saved on extraction. (Both version will actually be extracted, but the last one will overwrite earlier versions.)  One could, of course, double the size of Ar with all manner of prompting, perusing, and choosing in cases like that but I prefer to rely on the innate ability of the user deal with such problems outside of Ar.

The archive file is opened in update only if necessary, so the last modified date of the archive is not disturbed by extraction or perusal. This should go a long way toward making rational backup of archives possible.

---

<h2 id="dis68">dis68</h2>

This is a disassembler for OS-9/68K written by Carl Kreider and Dan Poole.

It was written for OS-9/68K on OS-9/68K using the Microware compiler, which was more or less K&R at the time.  It has since been updated to compile with a modern compiler on Linux and on macOS.

The disassembler doesn't really know what to do without a parameter file to direct it.  It is not smart enough to figure out the contents of a binary by itself.  Normally one examines a hex dump of the binary to figure out what is text, what is code, and what is data.  It often takes a couple iterations to sort out. If you see garbage output instead of clean disassembly, it may be data or text instead of code. Fix the parameter file and try again.

The parameter file does not have to be specified on the command line if its name is the name of the binary with ".prm" tacked on. That is what dis68 will look for unless a name is provided with the -p option.  The format of the parm file is a letter specifying what this block should be and a hex address of the last byte of the block. For example, the parm file for the included demonstration binary, bsrl, is this:

    l 47
    t 4d
    c 5f

Since it is an OS-9/68K module and dis68 is not told otherwise, it will first take apart the module header. Next, it will assume long (32 bit) data up to and including address 0x47, text up to and including address 0x4d, and code up to and including address 0x5f.

---

<h2 id="lst2cmt">lst2cmt</h2>

This is a tool used to convert lwasm listing files into MAME comment files. It was originally written by Eric Canales in PowerBASIC. It was rewritten in C by tim lindner.

#### Syntax and Scope

    lst2cmt {[<opts>]} <srcfile> <destfile> {[<opts>]}

#### Options
<table>
<tr><td>-nocrc</td><td>Writes comment lines with no CRC field</td></tr>
<tr><td>-s&lt;system&gt;</td><td>Sets the system MAME should apply the comments file to. Default is blank, but this is required be specified.</td></tr>
<tr><td>-c&lt;cpu&gt;</td><td>Sets the CPU MAME should apply the comments file to. Default is ":maincpu".</td></tr>
<tr><td>-nolinenumbers</td><td>Remove line numbers. Useful if your debugger has limited space.</td></tr>
<tr><td>-o&lt;offset&gt;</td><td>Offset the memory locations to place the comments.</td></tr>
</table>

#### Description

The lwasm assembler can produce a listing file. An assembler listing file will include line number, object code, source code, and comments all in one text file.
The MAME emulator has the ability to display comments next to its disassembly view.
This tool allows you to process lwasm's listing files to produce a file MAME can use to display comments next to the disassembly.

#### Notes

1. Comments in between code lines will not be visible in MAME. Only comments placed after the mnemonic and operand.
2. Comments will only be displayed in MAME if the CRC of the object codes matches what is in the comment file.
3. MAME comments are automatically loaded. By default, the comment file location is next to the MAME executable in a folder called 'comments'. The name of the comment file must be the MAME driver short name and dot 'cmt'. Inside the comment file, the name of the driver must match the driver you are running. Inside the comment file, the name of the cpu must also match the running driver.
4. MAME does not have comments turned on by default. There is a menu item to turn them off.
5. MAME displays comments very far to the right in the disassembly. You may have to make the window very large to see them.

---

<h2 id="info">info (os9, decb, dgndos and cflex)</h2>

This shared subcommand reports the format and track layout of disk images, and sets or clears their write protect flag. Each tool accepts every supported image format, regardless of its filesystem.

#### Syntax and Scope

    os9 info {[<opts>]} <file> {<file> ...}
    decb info {[<opts>]} <file> {<file> ...}
    dgndos info {[<opts>]} <file> {<file> ...}
    cflex info {[<opts>]} <file> {<file> ...}
    -p  set the write protect flag of a DMK, SDF or VDK image
    -u  clear the write protect flag of a DMK, SDF or VDK image
    -s  report one file's possible filesystems in the exit status

#### Description

For each file, info reports its disk image format, then the sectors on its tracks. Tracks with the same layout are reported together.

    test.dsk is a DMK disk image.
    Tracks 0 to 16 are 18 sectors (1-18), 256 bytes each.
    Track 17 is 1 512 byte sector (4).
    Track 18 is 18 sectors (1-18), 256 bytes each. Sector 3 has a deleted data mark. Sector 17 has a CRC error in its data segment.
    Tracks 19 to 34 are 18 sectors (1-18), 256 bytes each.

On a two sided image, a run of tracks is reported once if both sides match, and once for each side if not.

    Track 0, side 0, is 10 sectors (1-10), 256 bytes each.
    Track 0, side 1, is 18 sectors (1-18), 256 bytes each.
    Tracks 1 to 34, both sides, are 18 sectors (1-18), 256 bytes each.

A raw image has no tracks or sides of its own, so it is reported as tracks of 18 sectors. A raw image that holds only a FLEX filesystem is reported with FLEX's tracks instead, as its System Information Record and the image's size give them: track 0 single density unless it was padded, and the sectors of both sides numbered on, as FLEX numbers them.

    Track 0 is 20 sectors (1-20), 256 bytes each.
    Tracks 1 to 34 are 36 sectors (1-36), 256 bytes each.

A file that is not a disk image is reported as such.

If the image could hold an OS-9, Disk BASIC, Dragon DOS or FLEX filesystem, info names them. A disk can hold more than one, and Disk BASIC has nothing to identify it, so this is only what could be there.

    test.dsk is a raw disk image.
    Possible filesystems: OS-9, Disk BASIC
    Tracks 0 to 34 are 18 sectors (1-18), 256 bytes each.

`os9 dir`, `decb dir`, `dgndos dir` and `cflex dir` end their listing by naming any other filesystems the image could hold.

    Other possible filesystems: Disk BASIC

With -s, info prints nothing, and its exit status says which filesystems the one file named could hold. A status that isn't 0 isn't a failure here, so scripts using `set -e` or `&&` need to allow for it.

    0   a disk image, with no filesystem found
    1   OS-9
    2   Disk BASIC
    4   Dragon DOS
    8   FLEX
    64  not a disk image, can't be read, or the arguments are wrong

The filesystems add together, so 3 is OS-9 and Disk BASIC. -s takes one file, and can't be used with other options. For example:

    os9 info -s disk.dmk; fs=$?
    if [ $((fs & 64)) -ne 0 ]; then echo "error"; elif [ $((fs & 1)) -ne 0 ]; then echo "has OS-9"; fi

With -p or -u, info changes the write protect flag instead of reporting the layout. Raw and JVC images have no such flag. os9, decb, dgndos and cflex can read a write protected image, but cannot change it.

    file.txt is not a DMK, SDF, JVC, VDK, HFE version 1, nor raw disk image.

#### Notes

1. The exit status is 0 only if every file is a disk image.
2. Only sectors a floppy controller could find are reported. On DMK and SDF images, these are not: sectors with a bad CRC in their ID field, an ID whose track number is not the physical track, no data field, a field crossing the end of the track, or the number of an earlier sector on the same track. On JVC images with sector attributes, sectors marked "not found" are not reported either.
3. Any file whose size is a multiple of 256 bytes, including an empty file, is a valid raw disk image.

---

<h2 id="dgndos">dgndos</h2>

The following pages document the commands built into the dgndos tool. Its interface is similar to that of the decb tool.

Issuing the dgndos command without any parameters will provide a list of available subcommands. Issuing a subcommand without any parameters will display help on using the subcommand.

Use dgndos to copy files to and from Dragon DOS formatted disk images and your host file system. It works on raw, JVC, VDK, DMK, SDF and HFE images, and an image can lack any sectors a command doesn't need. A file on a disk is named `<disk>,<file>`.

Filenames follow the rules of Dragon DOS: up to 8 of A-Z, 0-9 and "-", then optionally "." or "/" and up to 3 more. Lower case is made upper. Extra characters in the first part are ignored, along with all that follows them. Extra characters in the extension are an error.

---

<h3 id="attr_dgndos">ATTR - Display or change whether files are protected</h3>

#### Syntax and Scope

    attr {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Options

    -p        protect the file
    -u        unprotect the file

#### Description

With no options, each file is reported as protected or not. A protected file can't be written to, renamed or deleted.

---

<h3 id="copy_dgndos">COPY - Copy one or more files to a target file or directory</h3>

#### Syntax and Scope

    copy {[<opts>]} <srcfile> {[<...>]} <target> {[<opts>]}

#### Options

    -l         perform end of line translation
    -r         rewrite if file exists
    -t         perform BASIC token translation

#### Description

A target of `<disk>,` or a host directory takes each file under its own name. Allocation follows the algorithm of the Dragon DOS 1.0 ROM.

An existing file on the host that is or looks like a disk image is never replaced, even with -r. The copy is refused, and says why. A file looks like one if it has the extension .dsk, .vdk, .dmk, .sdf, .hfe, .jvc, .os9, .img or .ima, has the header of a disk image format, or is at least a track long (4608 bytes) and a whole number of sectors. This guards against `dgndos copy file disk.vdk` where `disk.vdk,` was meant. Other host files are replaced without -r.

A file that doesn't fit is removed, and the error reported.

With -t, a file with the header of a saved BASIC program is listed as text, with its lines ending the way the target's system ends them. Anything else is taken to be a program's text, and is tokenized as Dragon BASIC with Dragon DOS would, giving the same file as its SAVE command. Lines must have ascending numbers, and only upper case is recognized as a keyword. Dragon BASIC's tokens differ from those of Color BASIC.

#### Examples

    dgndos copy game.bin disk.vdk,GAME.BIN
    dgndos copy -l notes.txt readme.txt disk.vdk,
    dgndos copy disk.vdk,GAME.BIN game.bin
    dgndos copy -t program.txt disk.vdk,PROGRAM.BAS
    dgndos copy -t disk.vdk,PROGRAM.BAS program.txt

---

<h3 id="dir_dgndos">DIR - Display the contents of a disk's directory</h3>

#### Syntax and Scope

    dir {[<opts>]} {<disk> [<...>]} {[<opts>]}

#### Description

Each file is listed with its name, extension, a P if it is protected, and its size in bytes.

    Directory of: disk.vdk,

    HW1      BAS  .       41
    HW2      BAS  P       41

    2 files, 682 sectors free (174592 bytes)

Entries in sectors that can't be read don't stop the rest being listed, but the first error is reported afterwards.

---

<h3 id="dsave_dgndos">DSAVE - Copy the contents of a disk or directory</h3>

#### Syntax and Scope

    dsave {[<opts>]} {[<source>]} <target> {[<opts>]}

This command will work on Dragon DOS disk image files as well as host files.

#### Options
<table>
<tr><td>-e</td><td>actually execute commands</td></tr>
<tr><td>-l</td><td>perform end of line translation on copy</td></tr>
<tr><td>-r</td><td>force rewrite on copy</td></tr>
<tr><td>-t</td><td>perform BASIC token translation</td></tr>
<tr><td>-x=path</td><td>dgndos executable to run the commands with, rather than the one the shell finds</td></tr>
</table>

#### Description

The dsave command copies each file from a disk or directory to another. It runs `dgndos copy` to do the copying, and by default the shell finds `dgndos` as it would any command. Use -x to name the one to use, such as the one you just built. Without -e it only shows the commands. If a command fails, dsave stops and exits with its status.

Dragon DOS has no directories, so a source directory that holds one is refused when dsave reaches it.

#### Examples

    dgndos dsave -e disk.vdk, saved
    dgndos dsave -e -x=build/unix/dgndos/dgndos saved disk.vdk,

---

<h3 id="dskinit_dgndos">DSKINIT - Create a Dragon DOS image</h3>

#### Syntax and Scope

    dskinit {[<opts>]} <disk> {[<...>]} {[<opts>]}

#### Options

    -t<num>  = tracks, 21 to 80 on two sides or 160 on one (default 40)
    -s<num>  = sides, 1 or 2 (default 1)
    -f<name> = image format: raw, jvc, vdk, dmk, sdf or hfe
    -L<len>  = bytes in each track of a DMK image, header included: 6378
               (the default) to 10560, or hfe for the 6400 bytes an HFE
               image has (see os9 format)

#### Description

Without -f, the format comes from the disk's extension, and otherwise it is raw. An existing file is not replaced. Disks are formatted as the DSKINIT command of Dragon DOS does, except that an 80 track single sided disk has all of its sectors free, as SuperDOS makes them. Dragon DOS 1.0 leaves half of such a disk used.

The tracks of a DMK, HFE or SDF image are laid out like a disk formatted by Dragon DOS in MAME: each starts with an index mark, and its sectors are numbered 1, 10, 2, 11 and so on around the track.

#### Examples

    dgndos dskinit disk.vdk
    dgndos dskinit -t80 -s2 -fdmk big.img

---

<h3 id="dump_dgndos">DUMP - Display the contents of a binary file</h3>

#### Syntax and Scope

    dump {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Options

    -a        dump output in assembler format (hex)
    -b        dump output in assembler format (binary)
    -c        don't display ASCII character data
    -e        dump output in C format
    -t        don't display header
    -l        don't display line label/count
    -z        decode DECB or Dragon DOS binary

#### Description

This is the same dump command as in the os9 and decb tools. With -z, a file with the header SAVE writes is decoded: its data is shown at its load address, followed by its execution address. Dragon DOS files hold a single block, unlike Disk BASIC's.

---

<h3 id="free_dgndos">FREE - Display the amount of free space on an image</h3>

#### Syntax and Scope

    free {[<opts>]} {<disk> [<...>]} {[<opts>]}

---

<h3 id="fstat_dgndos">FSTAT - Display detailed information about a file</h3>

#### Syntax and Scope

    fstat {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Description

Extents are listed as `[LSN:sectors]`.

A file saved by the SAVE command starts with a 9 byte header, which holds its type, load address, length and exec address. These are shown for a file that has one. Dragon DOS does not record a file's type anywhere else: its directory has no type or ASCII flag.

    File Information for disk.vdk,HW1.BAS
      Filename           : HW1.BAS
      Protected          : No
      File size          : 41 bytes
      First entry        : 0
      Extents            : [324:1]
      Directory entries  : 1
      File type          : 1 (BASIC program)
      Load address       : $2401
      Data length        : 32 bytes
      Exec address       : $8B8D

Other files show `File header : None`, and `Unreadable` if the image lacks the file's first sector.

---

<h3 id="kill_dgndos">KILL - Delete one or more files</h3>

#### Syntax and Scope

    kill {[<opts>]} {<file> [<...>]} {[<opts>]}

---

<h3 id="list_dgndos">LIST - Display the contents of a text file</h3>

#### Syntax and Scope

    list {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Options

    -t         perform BASIC token translation

#### Description

Carriage returns are shown as the host's line endings. With -t, a saved BASIC program is listed as Dragon BASIC would. A file that isn't one is an error.

---

<h3 id="reveal_dgndos">REVEAL - Explain a disk image location</h3>

    dgndos reveal <disk> <lsn>[:<offset>]
    dgndos reveal -b <disk> <byte-offset>

Explain a zero-based logical sector number, optionally with a byte offset
from 0 through 255. On double-sided disks, each track's side 0 precedes
side 1. Reveal describes allocation bitmap bytes and their sector ranges,
geometry fields, directory flags, filenames, extent fields, continuation
pointers, and last-sector byte counts. It identifies both the primary directory
on track 20 and its backup on track 16, using the recorded bytes of the selected
copy. File lookup uses the library's normal backup-directory recovery.

For file data, Reveal follows extents and continuation entries to report the
filename and byte position, including unused allocation space past EOF. For
unclaimed sectors it reports whether the bitmap marks them allocated or free.
Missing sectors, unreadable metadata and corrupt continuation chains are
reported, and chain traversal is bounded.

With `-b`, the offset is absolute within the image file. Reveal describes image
and track headers, sector ID fields, CRCs, attributes and gaps, then explains
the filesystem location when the byte belongs to sector data. Raw, DMK, SDF,
HFE, VDK and JVC images are supported, with one or two sides. Numbers accept decimal
or a `0x` hexadecimal prefix.

<h3 id="rename_dgndos">RENAME - Give a file a new filename</h3>

#### Syntax and Scope

    rename {<file> <newfilename>}

#### Examples

    dgndos rename disk.vdk,OLD.BAS NEW.BAS

---

<h2 id="cflex">cflex</h2>

The following pages document the commands built into the cflex tool. Its interface is similar to that of the dgndos tool.

Issuing the cflex command without any parameters will provide a list of available subcommands. Issuing a subcommand without any parameters will display help on using the subcommand.

Use cflex to copy files to and from FLEX formatted disk images and your host file system. It works on raw, JVC, VDK, DMK, SDF and HFE images. A file on a disk is named `<disk>,<file>`.

FLEX addresses a disk by track, from 0, and sector, from 1. Track 0 holds the boot sectors, the System Information Record (SIR) in sector 3, which names the volume, the geometry and the free chain, and the directory from sector 5. Every sector is linked to the next one of its file, the directory or the free chain, and holds 252 bytes of data. Only whole sectors are recorded, so a file's size is always a multiple of 252 bytes, and a file copied to the host is padded with nuls. As FLEX does, a file left with no sectors when it is closed is deleted, so copying an empty file leaves nothing on the disk. The directory ends at the first entry that has never been used, as FLEX's search ends there.

On a double sided disk, sector numbers carry on across the second side: a double density track has sectors 1 to 18 on side 0 and 19 to 36 on side 1. The Color Computer's FLEX also needs track 0 to be single density, with 10 sectors on each side, whatever the density of the other tracks. An 8 inch disk's single density track 0 has 15 sectors on each side instead. DMK and SDF images record this. A raw image holds the sectors of each track in order, with track 0 either holding only the sectors it has, or padded to as many as the other tracks. Which one is seen from the image's size, with 10 or 15 sectors on each side of a short track 0, so images from both conventions, and of 5 1/4 and 8 inch disks, can be read. JVC and VDK images can't have a short track 0, so they are always padded.

Filenames are a letter, then up to 7 letters, digits, "-" or "_", then optionally "." and up to 3 more. Names match whatever their case, and new names are made upper case. Extra characters in the first part are ignored. Extra characters in the extension are an error. A drive number in front, as in `0.FLEX.SYS`, is ignored.

A file already on a disk can also be named as its directory entry has it, even if FLEX wouldn't accept that name, as disks from other systems or damaged ones may have: up to 8 characters of any kind, then optionally "." and up to 3 more, as in `disk.dsk,A*B.TXT`. Such a file can be read, copied, renamed and deleted, but no new file is given such a name. Copied to the host, by `copy` into a folder or by `dsave`, a name gets "_" in place of each character the host can't hold: "/", control characters and those past ASCII everywhere, and `\ : * ? " < > |` on Windows. If that makes it the name of another file on the disk, or of one already changed, `dsave` adds "~1", "~2" and so on before the extension, so `A/B.TXT` is saved as `A_B~1.TXT` when the disk also has `A_B.TXT`. Names the host can hold as they are keep them, and saving the same disk again gives each file the same name.

A random file starts with sectors that map the rest, as many as its directory entry says, which FLEX makes 2. Its data is what follows them, and it can be changed but not made larger.

---

<h3 id="attr_cflex">ATTR - Display or change the protection of files</h3>

#### Syntax and Scope

    attr {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Options

    -w        write protect
    -d        delete protect
    -r        read protect
    -c        catalog protect
    -x        remove all protection, before adding any of the above

#### Description

These are the protections of FLEX's PROT command. With no options, each file's protection is shown as `WDRC`, with a `.` for each one it doesn't have. A write protected file can't be written to, deleted or renamed. As in FLEX, a delete or read protected one can't be deleted or renamed. cflex still reads read protected files, and lists catalog protected ones, which FLEX doesn't.

#### Examples

    cflex attr -w -d disk.dsk,FLEX.SYS
    cflex attr -x disk.dsk,FLEX.SYS

---

<h3 id="check_cflex">CHECK - Check the directory, files and free chain of an image</h3>

#### Syntax and Scope

    check {[<opts>]} {<disk> [<...>]} {[<opts>]}

#### Description

The directory's chain is followed, then each file's, as far as its directory entry's count of sectors, then the free chain, to the last free sector the SIR names. Nothing is changed. Each problem found is reported:

* a chain that leads off the disk, to a sector that can't be read, or back to a sector it already has
* a sector in two chains, such as two files' or a file's and the free chain's
* a file with fewer sectors than its entry says, whose last sector links on, or whose last sector isn't the one its entry names
* a data sector whose record number isn't its place in the file, counting from 1; only the first in each file is reported. A random file's two map sectors come first and aren't counted.
* a random file whose map holds a different number of data sectors than the file has
* a free chain that ends before the SIR's last free sector, or has a different number of sectors than the SIR says
* sectors past track 0 that are in no chain, a run at a time

An error on one disk, such as an image that isn't a FLEX disk or is smaller than the disk its SIR describes, is reported and the other disks are still checked. The exit status is that of the first error, or else 2 if a problem was found.

    S.BIN: track 1 sector 19 is record 7, not 2.
    S.BIN has 7 sectors, not 12.
    T.BIN and S.BIN both have track 1 sector 19.
    11 sectors from track 1 sector 2 are in no chain.
    disk.dsk: 4 problems found.

---

<h3 id="copy_cflex">COPY - Copy one or more files to a target file or directory</h3>

#### Syntax and Scope

    copy {[<opts>]} <srcfile> {[<...>]} <target> {[<opts>]}

#### Options

    -l         translate text: line ends, and FLEX's space compression
    -r         rewrite if file exists

#### Description

A target of `<disk>,` or a host directory takes each file under its own name. A new file's sectors are taken from the start of the free chain, as FLEX takes them.

FLEX text ends lines with a carriage return, records a run of spaces as $09 and a count, and is padded with nuls. With -l, a text file copied from a FLEX disk has its lines end the way the target's system ends them and its spaces expanded, and nul and $18 are dropped, as FLEX drops them when it reads text. Text copied to a FLEX disk has its lines end with a carriage return, a tab becomes the spaces to the next multiple of 8 columns, and runs of 2 to 127 spaces are compressed, as FLEX writes them. Between two FLEX disks, or two other places, -l does what it does in the other tools.

A copy from one FLEX disk to another keeps the file as it was: a random file, such as ERRORS.SYS, is still random, with its two map sectors made again on the target, and it keeps its protection and date. A copy from the host has the date the host file was last changed, and a copy to the host is given the FLEX file's date. If SOURCE_DATE_EPOCH is set, every copy is dated from it instead, in UTC, as the other tools' copies are, so a disk made from the same files is the same each time.

An existing file on the host that is or looks like a disk image is never replaced, even with -r. A file that doesn't fit is removed, and the error reported.

#### Examples

    cflex copy prog.cmd disk.dsk,PROG.CMD
    cflex copy old.dsk,ERRORS.SYS new.dmk,ERRORS.SYS
    cflex copy -l notes.txt readme.txt disk.dmk,
    cflex copy -l disk.dmk,README.TXT readme.txt

---

<h3 id="dir_cflex">DIR - Display the contents of a disk's directory</h3>

#### Syntax and Scope

    dir {[<opts>]} {<disk> [<...>]} {[<opts>]}

#### Description

The volume's name, number and date come first. Each file is listed with its name, extension, size in sectors, protection as attr shows it, an R if it is a random file, and its date.

FLEX records a year as one byte: the year less 1900, or only its last two digits. A recorded year below 70 is shown as 20xx, and any other as 1900 plus the year.

    Directory of: disk.dsk,

    Volume: CC-FLEX.FHL  Number: 502  Created: 11/27/1982

    FLEX     SYS     37  ....    03/27/1983
    ERRORS   SYS      9  .... R  10/03/1980
    PRINT    SYS      1  WD..    10/09/1982

    3 files, 47 sectors used, 19 sectors free (4788 bytes)

The free space is that the SIR records. A directory that can't be read, or whose chain loops, ends the listing, and the error is reported afterwards.

---

<h3 id="dsave_cflex">DSAVE - Copy the contents of a disk or directory</h3>

#### Syntax and Scope

    dsave {[<opts>]} {[<source>]} <target> {[<opts>]}

#### Options
<table>
<tr><td>-e</td><td>actually execute commands</td></tr>
<tr><td>-l</td><td>translate text on copy</td></tr>
<tr><td>-r</td><td>force rewrite on copy</td></tr>
<tr><td>-x=path</td><td>cflex executable to run the commands with, rather than the one the shell finds</td></tr>
</table>

#### Description

This works as dgndos dsave does, running `cflex copy` for each file. FLEX has no directories, so a source directory that holds one is refused when dsave reaches it. A file whose name the host can't hold is saved with "_" in place of the characters it can't, and a number if that name is taken, as described in [cflex](#cflex).

#### Examples

    cflex dsave -e disk.dsk, saved
    cflex dsave -e -x=build/unix/cflex/cflex saved disk.dmk,

---

<h3 id="dskinit_cflex">DSKINIT - Create a FLEX image</h3>

#### Syntax and Scope

    dskinit {[<opts>]} <disk> {[<...>]} {[<opts>]}

#### Options

    -t<num>  = tracks, 2 to 256 (default 35)
    -s<num>  = sides, 1 or 2 (default 1)
    -d       = double density, 18 sectors a side instead of 10
    -p       = pad track 0 of a raw image to as many sectors as the others
    -n<name> = volume name, as a filename: up to 8 characters, and an extension
    -v<num>  = volume number (default 1)
    -f<name> = image format: raw, jvc, vdk, dmk, sdf or hfe
    -L<len>  = bytes in each track of a DMK image, header included: 6378
               (the default) to 10560, or hfe for the 6400 bytes an HFE
               image has (see os9 format)

#### Description

Without -f, the format comes from the disk's extension, and otherwise it is raw. An existing file is not replaced. Disks are laid out as NEWDISK lays them out: the directory fills the rest of track 0, and every sector of the other tracks is in the free chain, in order. The SIR has the date, from SOURCE_DATE_EPOCH, in UTC, if it is set. Track 0 is single density, with 10 sectors on each side, even on a double density disk. The boot sectors of track 0 are left empty, as the Color Computer doesn't use them. To make a disk that boots, use [gen](#gen_cflex) on a double density disk.

DMK, HFE and SDF images are recorded as a Color Computer floppy controller would format them, with track 0, or every track of a single density disk, in single density. A raw image keeps only track 0's sectors unless -p is given. VDK images hold only double density disks.

#### Examples

    cflex dskinit work.dsk
    cflex dskinit -d -t40 -nWORK.DSK work.dmk
    cflex dskinit -d -s2 -t40 -p big.dsk

---

<h3 id="dump_cflex">DUMP - Display the contents of a binary file</h3>

#### Syntax and Scope

    dump {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Description

This is the same dump command as in the os9, decb and dgndos tools.

---

<h3 id="free_cflex">FREE - Display the amount of free space on an image</h3>

#### Syntax and Scope

    free {[<opts>]} {<disk> [<...>]} {[<opts>]}

#### Description

The geometry and free space that the SIR records are shown. The free chain is then followed, and anything wrong with it is reported, such as a chain that is shorter than the SIR says.

    Tracks: 34, sectors per track: 18
    Free sectors: 19 (4788 bytes)
    The free chain has 15 sectors, not 19.

---

<h3 id="fstat_cflex">FSTAT - Display detailed information about a file</h3>

#### Syntax and Scope

    fstat {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Description

A file's protection, type, date, size and first and last sectors are shown. A file made of the records of a FLEX binary file, such as a .CMD file, also has the addresses it loads and its transfer address shown.

    File Information for disk.dsk,LIST.CMD
      Filename           : LIST.CMD
      Write protected    : No
      Delete protected   : No
      Read protected     : No
      Catalog protected  : No
      File type          : Sequential
      Date               : 04/25/1982
      Sectors            : 3
      Data size          : 756 bytes
      First sector       : track 7, sector 17
      Last sector        : track 8, sector 1
      Binary records     : 4
      Load addresses     : $C100 to $C331
      Transfer address   : $C100

---

<h3 id="gen_cflex">GEN - Make a disk boot FLEX on the Color Computer</h3>

#### Syntax and Scope

    gen {[<opts>]} <disk> {<file>} {[<opts>]}

#### Options

    -n<name> = the file on the disk to load (default FLEX.SYS)

#### Description

The Color Computer starts FLEX from Disk BASIC, by typing `RUN "FLEX"`. gen makes a disk that can do this, as FHL's PUTLDR and LINK do. A file from the host, normally FLEX.SYS for the Color Computer, is copied to the disk first, replacing one there. Without a file, one already on the disk is used.

The disk becomes a Disk BASIC disk too. Track 17 holds a Disk BASIC directory in sector 3 and its allocation table in sector 2, with one file, FLEX.BAS, in granule 32, which is track 16 sectors 1 to 9. FLEX.BAS is in sector 1, and reads the loader in sector 9 and runs it. The loader reads the file's chain of sectors with Disk BASIC, loads its binary records, and jumps to its transfer address with all of the 64K RAM switched in. These 11 sectors are taken out of FLEX's free chain. FLEX.BAS and the loader are ToolShed's own, and are laid out where FHL's are, so FLEX's LINK command works with them too.

The disk must be double density, with at least 19 tracks, and the 11 sectors must be free, as they are on a new disk. Running gen again on a disk it set up is allowed, and links the file again. The loader reads only side 0 of each track, so on a double sided disk a file that reaches side 1 can't be loaded. Copy FLEX.SYS to a new single sided disk first.

Disk BASIC sees the disk as one of its own, but the other ToolShed commands, such as decb list, open its files as FLEX files.

#### Examples

    cflex dskinit -d -t35 boot.dmk
    cflex gen boot.dmk FLEX.SYS
    cflex gen -nFLEX2.SYS boot.dmk

---

<h3 id="kill_cflex">KILL - Delete one or more files</h3>

#### Syntax and Scope

    kill {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Description

As in FLEX, the file's sectors go to the end of the free chain, and its entry is marked deleted by putting $FF at the start of its name. A write, delete or read protected file is refused.

---

<h3 id="list_cflex">LIST - Display the contents of a text file</h3>

#### Syntax and Scope

    list {[<opts>]} {<file> [<...>]} {[<opts>]}

#### Description

Lines are shown with the host's line endings, compressed spaces are expanded, and nul and $18 are left out, as FLEX reads text.

---

<h3 id="rename_cflex">RENAME - Give a file a new filename</h3>

#### Syntax and Scope

    rename {<file> <newfilename>}

#### Description

As in FLEX, a new name with no extension keeps the file's extension, and a write, delete or read protected file is refused.

#### Examples

    cflex rename disk.dsk,OLD.TXT NEW
    cflex rename disk.dsk,NEW.TXT NEW.BAK
