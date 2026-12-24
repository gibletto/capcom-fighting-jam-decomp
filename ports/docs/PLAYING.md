# Playing

The ports play Capcom Fighting Jam (Capcom Fighting Evolution in the US and Europe) on Windows, Linux and the
MiSTer: the arcade version and the three PlayStation 2 versions (US, Japanese, European). No game data comes with
them: each version needs your own copy. This file covers Windows and Linux; `MISTER.md` covers the MiSTer.

## What each version needs

| version | program | data |
|---|---|---|
| arcade | `cfj_arcade` | MAME's `jam1-dvd0.chd` (the DVD), or an ISO extracted from it, and MAME's `fghtjam.zip` (the security card) |
| US | `cfj_us` | the US disc (SLUS_209.50) |
| Japanese | `cfj_jp` | the Japanese disc (SLPM_657.94) |
| European | `cfj_eu` | the European disc (SLES_528.54) |

A disc is an ISO image (2048-byte sectors), a BIN image (2352-byte sectors), a DVD's CHD (`chdman createdvd`), or a
folder of the disc's files. Put them beside the programs under the names `cfj.cfg` gives by default
(`jam1-dvd0.chd`, `fghtjam.zip`, `cfe_us.iso`, `cfj_jp.iso`, `cfj_eu.iso`), or point `arcade_data` (or
`arcade_card`, `us_data`, `jp_data`, `eu_data`) in `cfj.cfg` at them, or let the start screen ask. The European
version runs at 60 Hz, as if its boot menu's NTSC had been chosen.

## Starting

Run `cfj` (`cfj.exe` on Windows, `CFJ-i686.AppImage` on Linux, a Steam Deck included: add it to Steam as a non-Steam
game to play it in Game Mode). The first time, it asks which version to play and where its data is, then remembers
both in `cfj.cfg`. After that it starts the same version straight away. F1's SETTINGS changes the version. Each
version's program can also be started on its own, or with `cfj --arcade`, `--us`, `--jp` or `--eu`.

The Linux programs are 32-bit x86. A Steam Deck runs them as it is; another x86-64 system needs its 32-bit
libraries (those Steam installs are enough).

Everything the programs keep is beside them: `cfj.cfg`, the memory card, the arcade's backup memory and the logs.

## Keys

| | player 1 | player 2 |
|---|---|---|
| up, down, left, right | arrow keys | I, K, J, L |
| square, triangle, R1 (punches) | A, S, D | F, G, H |
| cross, circle, R2 (kicks) | Z, X, C | V, B, N |
| L1, L2 | Q, W | R, T |
| start | 1 | 2 |
| select (the arcade's coin) | 5 | 6 |

Gamepads work too: the first is player 1, the second player 2, with the punches on the left face button, the top
one and the right shoulder, and the kicks on the bottom, right and right trigger. F1's CONTROLS changes any of
them, for keys and pads alike.

- F1 opens the menu and holds the game: CONTROLS, SETTINGS (the menus' language, the version, the memory
  card, the test menu, restarting), DISPLAY (renderer, resolution, scaling, filter, full screen, vsync), SOUND and
  NETPLAY (the online lobby, hosting and joining: see NETPLAY.md). A setting marked * takes effect at the next start.
- The menus and the lobby are in English or Japanese. F5, or Y on a pad, changes the language; the way to the other
  one is at the top right, in its own words, and can be clicked. They start in the computer's language
  (`menu_language` in `cfj.cfg`: `en`, `ja` or `auto`).
- F2 is the arcade's test switch, 9 its service button.
- F11 or Alt+Enter switches full screen, P pauses, F12 saves the picture (with F1's menu open, the menu), Esc
  quits.

## Saves

- The PS2 versions share one memory card, `cfj_memcard1.ps2`, as on a console. It is a PCSX2 card image: a card from
  PCSX2 can be used as it is (`memcard = PATH` in `cfj.cfg`), or copied over this one with F1's MEMORY CARD.
- The arcade keeps its backup memory (settings, records) in `cfj_backup.bin`.

## Settings

`cfj.cfg` is written the first time, with every setting commented out at its default and a note on each. F1
changes most of them. The others:

- `audio_device`: part of an output's name, to play on that one;
- `stereo = on`: stereo even where the game asks for mono (the arcade's factory setting does);
- `gpu_driver = vulkan` or `direct3d12`: the GPU renderer's back end;
- `update_check = off`: no check for a newer release when the game starts (below);
- `osc`: where to send the fight's state as OSC messages (`docs/OSC.md`);
- the `net_` settings: `docs/NETPLAY.md`.

## Updates

On Windows and Linux the game checks GitHub for a newer release each time it starts. If there is one, it asks: UPDATE
NOW, LATER, or DON'T REMIND ME. F1 also shows it near the top right (on CONTROLS, at the bottom), whatever you picked:
press up from a tab's top row to reach it, or click it. CHECK NOW, on F1's SETTINGS, checks again whenever you like,
and becomes UPDATE NOW when there's a newer one.

UPDATE NOW downloads the release, checks its signature, installs it over this copy, and restarts the game. Your
settings and saves stay as they are. If anything goes wrong, nothing is changed. The signature is made with a key that
only the maintainer holds, not GitHub, so a package changed on GitHub after it was signed won't install.

The game can't update itself in a folder it can't write to, during a netplay session, or on Linux when it isn't run
from its AppImage. Then it offers the releases page instead. (0.1.0 and 0.2.0 only have the page: get the next release
from there once.) The MiSTer has its own updater, `cfj_update` (`docs/MISTER.md`).

## When something goes wrong

- The start screen says what is missing and where to put it.
- `cfj.log` (the launcher's) and the version's own log (`cfj_us.log` and so on) beside the programs say what
  happened. Please include them with a report.
- Renderer: `renderer = gl` in `cfj.cfg` if the GPU renderer won't start on your system. `renderer = exact` (or
  `soft`, drawn by the CPU) runs the `exact` folder's programs, which emulate the PS2's graphics chip: slower, but
  the reference if a picture looks wrong (please say which renderer a report is from).
