# The data layer

What the port reads from the user's copy, how each platform reads it, and the saves. The first targets are the
arcade program and the US disc; the Japanese and European discs follow with the same layer.

## What the game reads

The decomp's C holds the game's code and tables. Besides them the game needs:

| what | arcade | US disc | read by |
|---|---|---|---|
| the program, for its cut data | `FJMLOAD` on the security card (`fghtjam.zip`: `jam1vera.ic002` + `jam1vera_spr.ic002`) | `SLUS_209.50` | the host at start-up |
| common data | `AFS00.AFS` on the DVD (`jam1-dvd0.chd`), 145,952,768 | `AFS00.AFS`, the same bytes | ADXF (`ADXF_OpenAfs`, partition 0) |
| language data | `AFS_DATA.AFS`, 132,820,992 | `A_DATA_E.AFS`, 134,371,328 | ADXF (partition 1) |
| the movie | `MOVIE/ALL_D1.SFD`, 43,532,288 | `MOVIE/ALL_D1_E.SFD`, 44,374,016 | Sofdec (`mwPly*`) |
| the version | `VERSION.DAT`, 80 (and `PATCH00.PCH` when it calls for one; the DVD has none) | - | `flFileRead` (arcade/arcade.c) |
| the file list | `0FLIST.DIR`, 36 | the same, 46 | CRI's DVD file system (`flADX.c`), for its own lookups |

`AFS00.AFS` is the same on the arcade DVD and the US and Japanese discs (SHA-1 1659f8cd...), so a device that holds
both programs keeps one copy. The Japanese disc's `AFS_DATA.AFS` (133,093,376) is not the arcade's. The IOP modules
(`MODULES/*.IRX`, the card's `AC*` modules), `FONT8_8.TM2` (no code names it) and the arcade DVD's two
`JAMDAT0*.BIN` (1.25 GB each) are not read.

### Cut data

The decomp cuts 68 pieces from the user's program (`config/cutdata.txt`, `config/ps2us/cutdata.txt`: name,
address, size, SHA-1): 52 sound banks (`snd/*`, the PHD tables that `src/data/snd/src/*.c` include into sized
arrays, `char phd_coin[368] = { #include "snd/phd_coin.inc" };`) and 16 VU1 programs (`vu/*`). Two US banks
differ from the arcade's.

The host build compiles the bank files against empty `.inc` files, so no game data is in a binary; at start-up the
host finds each bank's bytes in the user's program (the ELF's segment for its address), checks the SHA-1 and copies
them into the array of that name. The VU1 programs are not read: the renderers replace them.

## Readers

One file layer for every platform: a path inside the user's copy opens a file, and reads are by offset.

- **Containers.** A zip (MAME's set; stored or deflated), a CHD through `port/ext/libchdr`, an ISO or BIN of 2048-
  or 2352-byte sectors, or loose files in a folder. `port/sys/set_zip.c` reads the zip, `port/game/files.c` the
  rest. A CHD is read where its hunks hold the image's bytes in order: MAME's arcade DVD (a hard disk's CHD of
  512-byte units) and a PS2 DVD's (`chdman createdvd`), the last 32 hunks kept decompressed. A CD's CHD isn't
  read (no version of the game is on a CD). The arcade CHD's files read the same as the ISO extracted from it.
- **ISO9660.** The DVD's and the discs' file systems: a path to its extent. Both images are plain ISO9660 (no UDF
  needed for these files).
- **The security card.** A PS2 memory card file system (512-byte pages, 1 KB clusters, FAT through the indirect
  FAT): MAME's pair is the pages (`.ic002`) and their 16 spare bytes (`_spr.ic002`) apart. The reader takes the
  pages only and finds `/FJMLOAD` (2,271,408 bytes). The decomp's `tools/ps2mc.py` is the reference. The card
  also holds `FJMGAME`, the IOP modules and the FPGA's image, none of them needed.
- **ELF.** `FJMLOAD` and `SLUS_209.50`: the program headers, to turn a cut's address into a file offset.
- **AFS.** The ADXF shim reads an AFS's table (`AFS\0`, the count, then offset and size for each file) when
  `ADXF_LoadPartitionNw` asks for the partition, into the work area the game gives it (`ptinfo00`, `ptinfo01`);
  `ADXF_OpenAfs(partition, file)` then reads by offset.

The first run checks the files against their known SHA-1s and names the one that is wrong or
missing.

## Reads and determinism

The game reads through ADXF's asynchronous calls (`ADXF_ReadNw`, `ADXF_LoadPartitionNw`) and polls
`ADXF_GetStat`. A read finishes at a fixed frame from its start whatever the host's speed: the shim holds the
frame if the data isn't there yet. Replays, netplay and rollback rely on that.

| platform | how the data is read |
|---|---|
| Windows, Linux | the image or folder in place; the two AFS files kept in memory once read (about 280 MB) |
| MiSTer | the same, from the SD card or USB; a reader thread fills the file cache ahead, the A9's second core free for drawing |
| New 3DS, old 3DS | a pack on the SD card made the first time from the user's image: the AFS files' blocks, read ahead on the system core (`ctr_rom.c`); the movie and the music streamed by `ctr_stream.c` |
| PSP | the US disc's ISO or CHD on the memory stick, its reads on a thread of their own (`psp_reader.c`); the music streamed; no copy in memory |

A pack holds AFS00 once for both programs. The 3DS pack is about 325 MB for one program; the movie may be
re-encoded smaller for the 3DS and PSP at that step.

## Saves

### The arcade

The game keeps its settings, bookkeeping and rankings in the board's backup memory (`arcade/boot.c`: `SYS_DATA`,
32 KB at 0x50000000 through `acMemRequest`). The host keeps it as `cfj_backup.bin` beside the executable (cfj.cfg's
`backup` names another file, `off` keeps it in memory; the headless programs' `--backup`), written whole after each
request that touches it. The security card is only read: on the board it holds the programs, not saves. MAME's
System 246 driver doesn't keep this memory, so there is no MAME file to import.

### The PS2 programs

`srcps2/mcsub.c` saves through libmc: a folder `BASLUS-20950CFJSYS` with `icon.sys` (964 bytes), `icon00.ico`
(35,992) and the data file `BASLUS-20950CFJSYS` (1,200 bytes). `port/game/mcard.c` does the 12 `sceMc*` calls the
game uses over a whole card image in port 0 (port 1 has none): the game formats, lists, makes the folder and
writes its files with the card's own file system, so the card is the one an emulator uses. Each call is done at
once and `sceMcSync` gives its result; the first look at a card says it was put in, as libmc does.

- **The file.** `cfj_memcard1.ps2` beside the executable, made formatted on first use (cfj.cfg's `memcard` names
  another, `off` for no card; the headless programs have a card only with `--memcard FILE`). It's written half a
  second after the game last changed it, through a new file renamed over the old, by a thread of its own on the PC.
  The JP and EU programs use the same card, each with its own folder, as on a console.
- **PCSX2 `.ps2`.** The same format: 16,384 pages of 512 bytes, each followed by 16 spare bytes, the first 12 the
  Hamming codes of its four 128-byte quarters, 8,650,752 bytes in all. The superblock is `Sony PS2 Memory Card
  Format 1.2.0.0`: 1 KB clusters (two pages), the FAT reached through the indirect FAT list, 512-byte directory
  entries whose count is in the parent's entry (the root's in its own `.`). A card made here is laid out as the
  console's format makes one: its superblock page and codes are byte for byte a PCSX2-formatted card's. A card
  from PCSX2 is used as it is (other folders kept; larger cards too), or copied over ours with
  `--import-card FILE`.
- **A card without spare bytes** (8,388,608 bytes, as some dumps are): read the same way, and written back without
  them.
- **Not made:** PCSX2's folder cards, single-save files (`.psu`, `.max`, `.cbs`), and copying one folder between
  two cards.

The card's code is one C file with the file system, shared by every platform; the `.ps2` file is 8.25 MB on the
3DS's and PSP's cards. Netplay runs without a card.
