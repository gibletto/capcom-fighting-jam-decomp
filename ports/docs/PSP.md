# The PSP

The PSP programs play every version of the game: the arcade and the three PlayStation 2 versions. The PSP build is
early, and not yet full speed everywhere (see [Speed](#speed)). No game data comes with them: each version needs your
own copy.

## What it needs

- A PSP-2000, PSP-3000, PSP Go or PSP Street (E1000) set up for homebrew, or the PPSSPP emulator.
- The game's data, one version to a folder:

| version | folder | data |
|---|---|---|
| arcade | `PSP/GAME/cfj_arcade` | MAME's `fghtjam` set: the DVD as an ISO (`jam1-dvd0.iso`, 2.8 GB) and the set's zip (`fghtjam.zip`, the security card) |
| US | `PSP/GAME/cfj_us` | the US disc (SLUS-20950) as `cfe_us.iso` |
| Japanese | `PSP/GAME/cfj_jp` | the Japanese disc (SLPM-65794) as `cfj_jp.iso` |
| European | `PSP/GAME/cfj_eu` | the European disc (SLES-52854) as `cfj_eu.iso` |

A disc is an ISO image (2048-byte sectors) or a BIN image (2352-byte sectors), or a folder of the disc's files.
The folder takes far less room: the US disc's files come to 313 MB, against its image's 2.4 GB, which is mostly
padding. Copy everything from the disc (or from its image, opened with 7-Zip) into a folder, say `PSP/GAME/cfj_us/us`,
and name it in `cfj.cfg` as below (`us_data = us`); the files are read as fast as the image's. The PSP doesn't read
CHDs. Make the arcade's ISO from MAME's CHD with
`chdman extractdvd -i jam1-dvd0.chd -o jam1-dvd0.iso`. A Memory Stick formatted FAT32 holds files over 2 GB, so
the images fit as they are.

## Setting up

1. Copy the package's `PSP` folder to the root of the Memory Stick. It merges with the `PSP` folder already there.
2. Put each version's data in its folder under the name in the table, such as `PSP/GAME/cfj_us/cfe_us.iso`.
   Another name, or another place, goes in a text file `cfj.cfg` in the same folder:

       us_data = ms0:/ISO/my disc.iso

   The keys are `arcade_data` and `arcade_card` (for `fghtjam.zip` under another name), `us_data`, `jp_data` and
   `eu_data`. A name without a path is looked for in the program's folder.
3. Start the version from the XMB's Game > Memory Stick.

Each program keeps everything in its own folder: `cfj.cfg`, the saves and its log (`cfj_us.log` and so on). The
European version runs at 60 Hz, as if its boot menu's NTSC had been chosen.

## Buttons

The PSP's buttons stand in for a DUALSHOCK 2's:

| PSP | game |
|---|---|
| D-pad, analogue stick | directions |
| square, triangle, cross, circle | the same |
| R | R1 (heavy punch) |
| L | R2 (heavy kick) |
| START, SELECT | START, SELECT (on the arcade, SELECT is a coin) |

L1 and L2 have no button by default. The menu's CONTROLS page changes any of them. HOME quits, as always.

## The menu

SELECT and START together open the menu, and the game waits while it's open. Up and down choose a row, left and
right change it, and L and R turn the page. Cross selects, circle closes, triangle sets the default.

| page | what |
|---|---|
| CONTROLS | each action's buttons: cross on a row sets it and the rows below it in turn, from the next button pressed (hold SELECT to skip one, hold START to finish) |
| SETTINGS | the menu's language, English or Japanese (Square changes it too); on the arcade, the TEST MENU switch; EXIT THE GAME |
| SOUND | the sound (on or off) and its volume |
| DISPLAY | the renderer: `gu` (the PSP's graphics chip, the default) or `soft` (the reference renderer, very slow); the picture: `aspect` (4:3, with bars at the sides) or `stretch` (the whole screen) |

A setting marked * takes effect from the next start. Everything is kept in `cfj.cfg`.

## Saves

- The arcade's backup memory (its settings and records) is kept in `cfj_backup.bin`.
- The PlayStation 2 versions' memory card is off. Its 8 MB image is more than the PSP has room for beside the game.
  At the start the game asks whether to go on without a card: choose yes. To try one anyway, add
  `memcard = cfj_memcard1.ps2` to `cfj.cfg`; the game may then run out of memory.

## Speed

The CPU runs at 333 MHz. `clock = 222` in `cfj.cfg` runs it at the PSP's usual 222 MHz instead, which saves the
battery and is slower for now. The aim is full speed at 222.

These numbers are from the PPSSPP emulator, not a real PSP, for the US version built with the native renderer
(the default, below), timed without waiting for the screen. At 333 MHz it runs at 60-80 frames a second at the
menus, about 49 at the character select and 55-70 in a fight. At 222 MHz the fight runs at 35-47. The game wants
60. PPSSPP doesn't time the PSP's graphics chip, which on a PSP draws beside the CPU, so a PSP's own numbers may
differ either way. Built with the exact renderer
(`CFJ_RENDER=exact`), it runs at about 22 at the menus and in a fight, and 16 at the character select: that one
decodes the PS2's graphics packets each frame and draws them as the PS2's graphics chip would.

## What it draws differently

The picture is drawn at the screen's 480 by 272 (363 by 272 with `aspect`), not the PS2's 640 by 448.

- No fog, and HIGHLIGHT textures are drawn as MODULATE. The game hasn't been seen using either.
- Blends that use the frame's alpha can come out differently: the PSP keeps that alpha in its stencil.
- Textures wider or taller than 512 texels are cut at 512. The European version copies the whole picture through a
  1024 by 1024 texture, which doesn't fit in memory, so that copy is left out.

The log counts each of these ("drawn otherwise than the GS").

## Testing switches

A file `args.txt` in the program's folder holds options, as the PC programs take them on their command line:
`--frames N`, `--press F:BUTTON`, `--shot F,F...`, `--check N`, `--no-sound`, `--menu-test N` and so on. With any
there, the run ends after `--frames N`, isn't paced to 60 Hz and saves nothing. Its pictures (`shot_NNNNN.bmp`) and
log go in the program's folder. Delete `args.txt` to play normally.

Five are the PSP's own. `--prof` keeps the log in memory until the run ends, so the Memory Stick isn't written
while it is timed. `--clock N` runs the CPU at 222 or 333 MHz, and `--clock-at VSYNC:MHZ` changes it from that
frame on, so one run can time a fight at both. The log names each clock as it's set, with a timed loop's measure
of the speed the CPU really got. `--ge-sync` makes the native renderer wait for the PSP's graphics chip after each
batch it gives it, as the exact renderer does, instead of going on with the next frame while the chip draws, so
the two can be timed against each other. `--crash-at VSYNC` crashes the program on purpose at that frame, to try
its crash report.

A test run still going after 20 minutes is ended, its log written with where it was. If the program crashes, its
log ends with the crash: the cause, the registers and the return addresses, after everything it had kept in
memory. That needs the custom firmware's kubridge (ARK has it); the log's start says whether the handler is in
place.

## Where it stands

The PSP build is early. What has been checked:

- `tools/psp/test_package.sh` makes the test set for a real PSP that `TEST-PSP.txt` describes: the US version in
  three folders, `CFJ`, `CFJ_O2` (built with -O2) and `CFJ_SYNC` (`--ge-sync`), each running the route for 7200
  frames with the profiler and the clock going from 222 to 333 MHz at frame 4800. In PPSSPP each runs to its end.
  It hasn't been run on a PSP.
- In PPSSPP the graphics chip drawing beside the CPU gives the same pictures and the same game as `--ge-sync`. The
  -O2 build draws the same pictures as the usual -O1; its GS hashes differ from the fight on, as any two builds'
  do (the game uploads stale pointers as texels, and they move with the build's layout). -Os was left out of the
  set.
- A build with `-fsanitize=alignment` found no unaligned access on the US route. The arcade's run was too slow in
  PPSSPP to get far.
- Not seen on a PSP yet: the crash report (PPSSPP has no handler to take over), the drawing's real timing, the
  cache writebacks before each list, and the clock's steps.

## Building

`tools/psp/build.sh` builds the four programs in the pspdev toolchain (in WSL or Linux, pspdev in
`/usr/local/pspdev`) into `build-psp/psp_PROGRAM/EBOOT.PBP`. A warning fails the build. They're the native renderer's
(`docs/NATIVE.md`); `CFJ_RENDER=exact tools/psp/build.sh` builds the exact renderer's instead, configuring
`build-psp` again (as it does going back).
`tools/psp/package.sh VERSION build-psp OUTDIR` makes `cfj-psp-VERSION.zip`.
