# Capcom Fighting Jam: the ports

Native ports of Capcom Fighting Jam (Capcom Fighting Evolution in the US and Europe), built from the matching
decompilation of the arcade program (FJMLOAD, Namco System 246) and the three PlayStation 2 programs. They have
menus, settings and rollback netplay (GekkoNet). Releases are for Windows, Linux (an AppImage, which runs on a
Steam Deck too) and the MiSTer. The tree also builds for the 3DS and the PSP, which aren't released yet.

The ports hold source code only. Each version needs the user's own copy of the game: `docs/PLAYING.md` says what,
and how to play. `docs/NETPLAY.md` shows how to play online, with pictures.

## The tree

This folder is `ports/` in the decomp's repo. It compiles the decomp's C as it is (`src/`, `acrsdk/common`,
`arcade/`, `srcps2/`, the sound engine's EE side), with HOST_PORT forms where the host needs a different one
(`docs/HOST_NAMES.md`), and replaces the rest of the machine. The PS2 drawing modules are replaced by adapted
copies (`port/native`, `docs/NATIVE.md`).

| folder | what |
|---|---|
| `port/game` | the host under the game: the frame, the files, the memory card, the arcade board, CRI's middleware, Sony's libraries, the maths that ran on VU0 |
| `port/native` | the native renderer: the decomp's drawing modules, adapted to hand the host commands |
| `port/gs` | the GS, its DMA, VIF1 and VU1 (the clays' path, and the whole of the exact renderer's), and the reference renderer |
| `port/gpu` | the frame list and its GPU back ends (SDL_GPU, OpenGL 3.3, and the MiSTer's OpenGL 1.4) |
| `port/snd` | the sound: the IOP's sound driver, the SPU2, the music's ADX streams |
| `port/state` | saving and loading the game's whole state, for rollback |
| `port/net` | netplay |
| `port/front` | the front end every platform shares: `cfj.cfg`, the menus, OSC |
| `port/pc` | Windows and Linux, on SDL3 |
| `port/ctr` | the 3DS |
| `port/psp` | the PSP |
| `port/mister` | the MiSTer, on its GPU core |
| `port/sys` | coroutines and the other per-system pieces |
| `port/ext` | third-party libraries (`NOTICE.md`) |
| `port/tools` | the build's scripts and checks |
| `tools/linux`, `tools/mister` | the Linux and MiSTer toolchains, in Docker |
| `docs` | the documents below |

## Building

Every build is 32-bit, as the game assumes, and needs the decomp's tree around this folder (or `CFJ_DECOMP`).

- **Windows:** MSYS2's mingw32 (i686) GCC, CMake, Ninja and Python 3, its `make` (GCC runs LTO's jobs with it), and
  SDL3: SDL's own `SDL3-devel-VERSION-mingw.tar.gz` (its [releases](https://github.com/libsdl-org/SDL/releases); CI
  uses 3.4.22), unpacked to SDL3_FOLDER:

      cmake -G Ninja -B build -DCMAKE_C_COMPILER=gcc -DCMAKE_PREFIX_PATH=SDL3_FOLDER/i686-w64-mingw32
      ninja -C build

  This builds the launcher `cfj`, a program for each version (`cfj_arcade`, `cfj_us`, `cfj_jp`, `cfj_eu`), and a
  headless program for each (`cfj_headless_us` and so on) for tests. Without SDL3, only the headless programs.
  `CFJ_RENDER` picks the renderer (`native`, the default, or `exact`), and `CFJ_RENDER_BOTH` (on by default on
  Windows and Linux) builds the other renderer's programs too: the headless ones as `cfj_headless_us_exact` and so
  on, the PC's in `build/exact/` (`docs/NATIVE.md`). `tools/windows/package.sh VERSION build OUTDIR` makes
  `cfj-windows-VERSION.zip` from `cmake --install`'s folder.
- **Linux:** `tools/linux/build.sh VERSION OUTDIR` (on Linux, or in Git Bash with Docker Desktop) builds the same
  programs in Debian bullseye's i386 toolchain (`tools/linux/Dockerfile`), and `package.sh` makes
  `cfj-linux-VERSION.tar.gz` with `CFJ-i686.AppImage`. `VERSION` dev is a test build that checks for no updates.
  The programs are built without PIE. Their pictures and sound are the Windows build's, byte for byte.
- **3DS:** devkitARM with libctru and citro3d:

      cmake -G Ninja -B build-3ds -DCMAKE_TOOLCHAIN_FILE=port/cmake/3ds-native.cmake
      ninja -C build-3ds

  It builds the arcade and US programs, and their CIAs where devkitPro has makerom. `tools/ctr/package.sh VERSION
  build-3ds OUTDIR` makes `cfj-3ds-VERSION.zip`. `docs/3DS.md` covers playing on it.
- **PSP:** the pspdev toolchain: `tools/psp/build.sh` (in WSL or Linux) builds the four programs' EBOOTs in
  `build-psp`, and `tools/psp/package.sh` makes `cfj-psp-VERSION.zip`. `docs/PSP.md` covers playing on it.
- **MiSTer:** `tools/mister/build.sh VERSION OUTDIR` (Docker; Git Bash on Windows) builds the release as CI does:
  the Pinedra SDK it pins, the game in `tools/mister/Dockerfile`'s toolchain,
  `MiSTer_CFJ` and the package. By hand: `docker build -t cfj-bullseye-armhf tools/mister`, then CMake with
  `-DCMAKE_TOOLCHAIN_FILE=port/cmake/mister.cmake` in that image. It builds the headless programs, and with
  `-DCFJ_GPU_SDK=DIR` (the Pinedra SDK, its `include/SDL2` and `lib/`) a program for each version
  (`cfj_mister_arcade`, `cfj_mister_us`, `cfj_mister_jp`, `cfj_mister_eu`, `port/mister`): the GPU core's driver's
  SDL2 and OpenGL 1.4 (`port/gpu/gpu_gl1.c`), run with the libraries of the player's install of the core, and the
  sound through its SDL2. `tools/mister/build-hps.sh` builds `MiSTer_CFJ`, the MiSTer main the game starts from
  (`tools/mister/agpl`), and `tools/mister/package.sh VERSION BUILD OUTDIR` makes the package that
  `tools/mister/cfj_setup.sh` installs.

## Testing

The headless programs run the game without a window or sound device:

    build/cfj_headless_us --data DISC --frames 2400 --press 150:left --press 170:cross --check 60 --log us.log
    build/cfj_headless_arcade --data DVD --card fghtjam.zip --frames 3000 --check 60 --log arcade.log

- `--press VSYNC:BUTTON[+BUTTON...][:FRAMES[:PAD]]` holds buttons from a vertical blank (cross, start, up, l1 and
  so on; on the arcade, select is a coin).
- `--check N` logs a checksum of the game's state and of the GS's memory every N vertical blanks. Two runs' logs
  are the same when the game is deterministic.
- `--shot V,V...` writes the picture at those vertical blanks (`--gs-dump` the GS's memory with it).
- `--wav FILE` writes the sound; `--no-sound` (or `CFJ_SOUND=0`) leaves it silent.
- `--state-test N` loads the state of N frames before at every Nth frame and runs the frames again, comparing
  each with the first run.
- `--gs-plain` turns off the reference renderer's fast paths; `--gs-renderer shadow` checks the GPU renderers'
  bookkeeping against it; `--vu1 interp` or `check` runs VU1's microcode in the interpreter, or both ways.
- `--gs-prof FILE` writes a line a frame of the GS's work and its costs.
- `--frame-list FILE` writes each frame's draws, their state, what they sample and their vertices
  (`port/tools/frame_list.py` compares two runs'). `--gpu-null` draws nothing, for timing the CPU side.
- `--vu1-four-check` runs each clay strip packet in full and on its last four vertices, as a frame run again does,
  and stops at a difference (`docs/NATIVE.md`).
- `--gs-pipe on` runs the GS side on a thread of its own (below).
- `--prof on` (or `--test-run SECONDS`, a hands-free run of a fixed route) logs where each frame's time went, by
  part. `--prefault on` or `off` touches the state's memory at the start (on by default on Linux, so a frame's
  first writes take no page faults).
- Rollback's tests are switched on by the environment (`port/game/host_test.c`, `docs/NETPLAY.md`'s Testing):
  `CFJ_MISPREDICT`, `CFJ_SAVE_EVERY`, `CFJ_MASH`, `CFJ_MEMHASH` and, on Linux, `CFJ_RESIDENT`.

The gates: `tools/native_gate.sh` (the native renderer's frame lists and game states against the exact
renderer's), `tools/speed_gate.sh` (both renderers' CPU costs, for an ARM build under qemu) and
`tools/net_gate.sh` (a netplay session's two sides, on any two hosts).

A run with `--frames` is a test: it reads `cfj.cfg` but writes nothing, uses no memory card unless `--memcard`
names one, and keeps the game's clock fixed. The PC programs take the same options, plus `--hidden` for a window
that isn't shown.

## How it works

**The frame.** The game runs on a coroutine of its own (`port/game/host_main.c`). Each time it waits for the
vertical blank, the host runs the blank's interrupts, the sound and the movie's servers, and shows the picture.
The game keeps its own 59.94 Hz timer.

**The files.** `port/game/files.c` reads the user's copy: an ISO or BIN image, a CHD (MAME's arcade DVD, or a
DVD's) or a folder, and the security card's pages from MAME's zip. Reads finish at once. `docs/DATA.md` describes
the data the game reads and the saves' formats.

**The renderers.** The programs draw through the native renderer (`docs/NATIVE.md`). Adapted copies of the
decomp's PS2 drawing modules keep everything the game can see and hand the host commands instead of GS packets.
The host turns those into a frame list for the GPU. The clays (the stages and 3D models) keep their path through
VIF1 and VU1. The exact renderer runs the decomp's modules as they are through the host's GS, below. It is the
reference the native one is checked against, and the PC and Linux packages carry it in `exact/`.

**The GS.** The foundation library's DMA goes to a GS of the host's (`port/gs`). `gs_gif.c` follows the DMA chains,
VIF1's codes and the GIF's tags into the GS's registers and transfers. On the exact renderer, `gs_mem.c` keeps its
4 MB in the GS's page and block layouts, so that what the game uploads, draws and reads back comes out as on the PS2,
and `gs_draw.c` is the reference renderer, drawing each primitive through the GS's texture, fog, test and blend
stages. The picture is the main read circuit's alone, sharp, as PCSX2 shows it; `--crtc merge` blends the two
circuits as the game asks, a softer picture.

**The reference renderer's fast paths** give the same memory as the plain code:

- a clear is written straight;
- a sprite's columns are worked out once;
- a triangle's rows come from its edges;
- the filter is chosen once per primitive;
- textures are kept decoded, and decoded again only where a page they lie in was written;
- a transfer is written a block's run at a time;
- a whole transfer of data seen before is copied in from the pages it made then, and not at all when nothing has
  written those pages since;
- the primitives are drawn on several threads (`--gs-threads N`; by default one per core, up to 16), each on a run
  of rows.

**The GPU renderers** draw the native renderer's frame list, or the exact renderer's primitives. `docs/RENDERERS.md`
describes them, what they draw differently, and their costs. `--renderer gl1` (a test option of the PC programs)
draws with the MiSTer's back end, `port/gpu/gpu_gl1.c`, on the desktop's OpenGL.

**VU1.** The game's VU1 programs (the select and versus screens, the fight's gauges) come from the user's program.
`port/gs/vu1_run.c` knows each by its code and runs it as C (`vu1_c.c`), which does what the microcode does to the
bit; all 15 have C. The busiest keep their vertex stage in locals and skip the VU's clamps when no value can reach
them (the matrices' and the vertex's words between 2^-40 and 2^20, or 0), with NEON where there is one. `gs_vu1.c`,
an interpreter of the microcode, is the C's reference, and runs any code that isn't one of the game's programs.
`port/tools/vudis.py` lists a program's microcode.

**The pipe.** `--gs-pipe on` gives the GS side a thread of its own. The game's thread keeps the DMA, VIF1 and VU1,
and copies what they hand the GIF into a ring; the GS side's thread takes it from there, draws, and shows the frame
while the game runs the next one (one frame behind at most). An image the game sends again from the same place,
unchanged, goes as the copy sent before, which the GS side knows without comparing it. A read-back, a picture, a
check or a state's save waits for the GS side; the FINISH interrupt doesn't, as the game's thread finds the FINISH
writes in the packets' tags. The GS's memory is the same with the pipe on or off. The 3DS runs it on a New 3DS's
second core.

**The sound.** `port/snd` makes the game's sound on the game's thread, a vertical blank at a time. It runs the
IOP's sound driver as C (`cse_drv.c`) over the SPU2's 48 voices (`spu.c`), and the music's ADX streams
(`adx_play.c`), mixed at 48 kHz. Volumes and pans follow each program's own driver. `docs/SOUND.md` has the
design and a comparison with PCSX2.

**The movie.** Each version has one movie, the attract's: Sofdec, MPEG-1 video at 320x448 with ADX sound.
`port/game/sfd_dec.c` decodes it with pl_mpeg and gives each frame as the PS2's IPU did. The movie's time is
counted in vertical blanks, so its pictures and sound are the same on every run.

**The state.** `port/state/state.c` saves and loads the game's whole state between frames. The state covers the
game's data, bss and memory, the EE's registers and scratchpad, the hosts' state, the GS's registers and memory,
VIF1, the native renderer's queue, surfaces and texture copies, the SPU and the sound driver, and the game's stack
where it waits for the vertical blank: about 41 MB. VU1 isn't in it: nothing a frame leaves there reaches a later
frame (`docs/NATIVE.md`). The large parts are zones of an undo log (`port/state/state_log.c`, on Windows and
Linux): they stay live, read-only between saves, and a page's first write after a save copies its old bytes, so a
save copies only what changed since the last and a load puts back only the pages written since. The rest, about
2 MB, is copied at each save. Frames run again after a load draw nothing; the GPU's images are made again from
the surfaces and copies the load changed.

**Netplay.** `port/net` plays two sides over UDP on GekkoNet, with rollback. It has the handshake with room codes,
keys and encrypted packets; the session's saves, loads and frames run again; and its health checks.
`port/net/net_host.c` is the game's side: the program, its data and the frame. Both sides start the game as a new
machine finds it, inside the program: `host_restart` puts every byte of the game back as it was at the start. They
compare a checksum of the game's state every 16 frames. Two builds that lay the game out alike (the same program)
compare the whole state. Two that don't (Windows with Linux) compare the game's own numbers: the system's work and
the fighters'. The build id is a hash of the sources (`port/tools/game_id.py`), so every platform built from one
tree plays the others.

`port/net/lobby.c` is the online lobby's client (its connection in `lobby_link.c`, a match's result in
`lobby_report.c` and `net_report.c`), drawn by `port/front/lobby_view.c`. `lobby_turn.c` takes a match through a TURN
service (`net_turn.c` is the client), and `lobby_relay.c` through the lobby's own relay.

**The front end.** `port/front` is shared by every platform. `docs/FRONT_END.md` describes it, and how to drive a
window in a test. `docs/OSC.md` covers sending the fight's state as OSC messages.

## Documents

- `docs/PLAYING.md`: what each version needs, keys, saves and settings.
- `docs/NETPLAY.md`: how to play online (the lobby, private lobbies, codes), then every netplay setting.
- `docs/MISTER.md`: installing and playing on the MiSTer (the package's README).
- `docs/PSP.md`: the PSP (not released yet; not full speed everywhere): where the data goes, buttons, saves and
  what it draws differently.
- `docs/DATA.md`: the game's data, the readers and the saves' formats.
- `docs/3DS.md`: the 3DS (not released yet): where the data goes, buttons, saves and what it draws differently.
- `docs/NATIVE.md`: the native renderer's design.
- `docs/RENDERERS.md`: the renderers.
- `docs/SOUND.md`: the sound.
- `docs/FRONT_END.md`: the front end, for maintainers.
- `docs/OSC.md`: the fight's state over OSC.
- `docs/HOST_NAMES.md`: the names the decomp's code needs from the parts the ports replace.
- `docs/RELEASE.md`: making a release, for maintainers.

## Credits

The netplay, system, state and front-end layers began as the Capcom vs. SNK 2 port's. The sound follows 3SX's.
The MiSTer's wrapper is that port's, cut down from 3s-mister-arm's, on Main_MiSTer; the MiSTer draws through the
user's Pinedra GPU, which isn't included. `NOTICE.md` has the details and the licences, and
`COMMON.tsv` lists each file taken from another project.
