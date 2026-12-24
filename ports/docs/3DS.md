# The 3DS

The 3DS programs play the arcade version and the US PlayStation 2 version (Capcom Fighting Evolution). A New 3DS
(or New 2DS) is the one to play on: in fights it runs at about 45 to 55 frames a second, short of the game's 60. An
Old 3DS runs it well below that. No game data comes with them: each version needs your own copy.

## What it needs

- A 3DS set up for homebrew: the Homebrew Launcher for the `.3dsx` programs, or a title installer (FBI) for the
  `.cia` ones.
- The game's data, one version to a folder on the SD card:

| version | folder | data |
|---|---|---|
| arcade | `3ds/cfj/arcade` | MAME's `fghtjam` set: the DVD as an ISO (made from `jam1-dvd0.chd` with `chdman extractdvd -i jam1-dvd0.chd -o jam1-dvd0.iso`) and the set's zip, `fghtjam.zip` (the security card) |
| US | `3ds/cfj/us` | the US disc (SLUS-20950) as an ISO, BIN or IMG image |

The program takes the first `.iso`, `.bin` or `.img` in its folder. FAT32 holds files up to 4 GB, which these
images fit. To keep the data elsewhere, name it in `3ds/cfj/cfj.cfg`: `us_data`, `arcade_data` and `arcade_card`.

## Setting up

1. Copy the package's `sd` folder's contents to the root of the SD card. It holds `3ds/cfj` with the two programs
   (`cfj_arcade.3dsx`, `cfj_us.3dsx`) and the two data folders, each with a note saying what goes in it.
2. Put the data in its folder.
3. Start a program from the Homebrew Launcher. Or install `cfj_arcade.cia` and `cfj_us.cia` with a title installer,
   and start them from the HOME Menu. On an Old 3DS the CIAs have more memory to work with.

The game shows on the top screen, its log on the bottom one. `cfj.cfg` is written at the first start, with each
setting and a note on it. Later starts keep your lines, and add any setting it lacks at its end, commented out.

## Buttons

| PlayStation 2 | arcade | 3DS |
|---|---|---|
| directions | the stick | the +Control Pad or the Circle Pad |
| square, triangle, R1 | light, medium, heavy punch | Y, X, R |
| cross, circle, R2 | light, medium, heavy kick | B, A, ZR |
| L1, L2 | | L, ZL |
| start | start | START |
| select | coin | SELECT |

ZL and ZR are a New 3DS's. On an Old 3DS, set the heavy kick to another button in the menu's CONTROLS. SELECT and B
together end the program.

## The menu

Touch the bottom screen to open it. The game waits while it's open. Up and down choose, left and right change, L and
R turn the page, A selects and B closes it; the touch screen works too.

- DISPLAY: SCALE, `fit` (4:3, the screen's height) or `stretch` (the screen's width).
- SOUND: SOUND (from the next start) and VOLUME.
- SETTINGS: LANGUAGE, TEST MENU (on the arcade: its own test program) and EXIT THE GAME.
- CONTROLS: each of the game's controls and its 3DS buttons. A on a line sets it and those below it in turn, from
  the next button pressed; Y puts a line back to its default.

The menu is in English or Japanese, the 3DS's own language at first: X changes it.

Everything is kept in `cfj.cfg`. `old3ds = on` there runs a New 3DS as an Old one, to see how it runs on one.

## Saves

They're in `3ds/cfj`:

- the US version's memory card, `cfj_memcard1.ps2`, a PCSX2 card image (`memcard = PATH` in `cfj.cfg` names
  another);
- the arcade's backup memory (its settings and records), `cfj_backup.bin`.

## What it draws differently

The game draws at 512 by 256, the top screen's size rounded up, not the PS2's 640 by 448, so fine lines and text
are softer.

- Paletted textures are sampled nearest where the PS2 filters them (the select screen's portraits, the versus
  screen), so their edges are harder: the palette goes through the 3DS GPU's lighting tables, which take one index.
- Region clamping and repeating, fog and FBA aren't drawn, and the bits FBMSK keeps aren't cleared.
- A colour's sums can round a step differently from the PS2's.

`docs/RENDERERS.md` has the details.

## When something goes wrong

The log of the last start is `3ds/cfj/cfj_us.log` or `cfj_arcade.log`. A report with it helps.
