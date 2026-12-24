# Notices

## No game data

This repository holds source code only. The game's program, graphics and sound come from the user's own copy,
read at start-up.

## port/data/art

`cfj_logo.png` (the game's logo) and `cfj_icon.png` (its last word) are Capcom's trademarks and artwork, used only to
name the game in the launcher and in the packages' icons and banners (`port/tools/art.py`). `cfj.ico` is made from
the icon.

## Code from other projects

All GNU AGPL-3.0, as this repository is.

- The files listed in `COMMON.tsv` come from the port of Capcom vs. SNK 2's decompilation
  ([gibletto/cvs2-naomi-dc](https://github.com/gibletto/cvs2-naomi-dc), its `ports/`): netplay, the system and
  state code, the front ends, the toolchain files and packaging. Each row names the file there, and its note says
  how it was adapted.
- The sound follows [3SX](https://github.com/crowded-street/3sx) (read at 618736413eee), the port of Street Fighter
  III: 3rd Strike's PS2 decompilation, whose `src/port/sound` stands in for the Capcom sound engine's IOP driver:
  `port/snd/cse_drv.c` adapts its `emlShim.c` (the driver's voice handling, worked out from `CSELIB00.IRX`),
  `port/snd/spu.c` its `spu.c` (the SPU2's voices) with its `interp_table.inc`, and `port/snd/adx_play.c` its
  `adx_decoder.c` (the ADX decode). The rows in `COMMON.tsv` name the files.
- The GPU renderer's SDL_GPU back end (`port/gpu/gpu_sdl.c`) follows the Capcom vs. SNK 2 port's `rd_gpu.c` in
  how it sets SDL_GPU up: the shaders built into a header by `port/tools/gpu_shaders.sh` (adapted from that
  port's, a `COMMON.tsv` row), texels read with Load, Vulkan tried before Direct3D 12, and the target shown
  through SDL's renderer on the same device. Its drawing of the GS is this port's own.
- The MiSTer's wrapper, MiSTer_CFJ (`tools/mister/agpl`), is the Capcom vs. SNK 2 port's MiSTer wrapper cut
  down (`COMMON.tsv` rows), which is itself cut down from [3s-mister-arm](https://github.com/kimchiman52/3s-mister-arm)'s
  `thirdsarm_wrapper.cpp`, 3SX's MiSTer port. It is a build of
  [Main_MiSTer](https://github.com/MiSTer-devel/Main_MiSTer) (GPL 3) with its patches, under the GNU AGPL-3.0;
  the package carries its source and patches.

A file that takes code from these says so in its first lines, as the decomp's do.

## Libraries

The Windows and Linux programs link [SDL](https://libsdl.org) 3 (zlib license): the Windows package carries
`SDL3.dll`, the Linux AppImage `libSDL3.so.0` and libxkbcommon (MIT). The Windows programs have mingw-w64's
winpthreads (MIT) linked in. GCC's runtime libraries, linked in on both, are under the GCC Runtime Library
Exception, which asks for no notice. The 3DS programs link devkitPro's libctru and citro3d (zlib license). The PSP
programs link [pspdev](https://github.com/pspdev)'s PSPSDK (BSD license), newlib and pthread-embedded (LGPL 2 or
later: the programs' source is public, so they can be built again against another build of it). The MiSTer programs
are built against the Pinedra SDK's SDL2 (zlib license) and draw through the user's own [Pinedra
GPU](https://github.com/catallo/pinedra-gpu): its core (GPL 3) and its driver and libraries (LGPL 3), which no
package carries. Each package has this file, the GNU AGPL-3.0 as `LICENSE.txt`, and the licenses of the libraries in
it in `licenses/`.

The menus' Japanese letters (`port/front/menu_font_ja.inc`) are from M+ BITMAP FONTS 2.2.4, Copyright 2002-2005 COZ
(Debian's xfonts-mplus, `mplus_j10r.bdf`). Its licence: "Unlimited permission is granted to use, copy, and distribute
it, with or without modification, either commercially and noncommercially. THESE FONTS ARE PROVIDED "AS IS" WITHOUT
WARRANTY."

`port/gpu/gpu_gs_shaders.h` is compiled shader code, built from `port/gpu/gpu_gs.hlsl` with the Windows SDK's
fxc and with [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler) (University of
Illinois/NCSA and MIT licenses). Neither is shipped or linked, and their licenses don't cover what they compile.

`port/ext/libchdr` is [libchdr](https://github.com/rtissera/libchdr) (BSD-3-Clause), for reading the arcade's
DVD and a PS2 disc image in a CHD, with the decoders it carries: the LZMA SDK's (public domain), miniz (MIT),
zstd's (BSD-3-Clause, or GPLv2) and dr_flac (public domain, or MIT-0). Their licenses are there: miniz's and
zstd's `LICENSE` as their releases have them, dr_flac's in its header.

`port/ext/pl_mpeg` is [pl_mpeg](https://github.com/phoboslab/pl_mpeg) (MIT), for the movie's MPEG-1 video; its
`LICENSE` and `VERSION.txt` are there.

`port/ext/gekkonet` is [GekkoNet](https://github.com/HeatXD/GekkoNet) (BSD-2-Clause), with zpp_bits (MIT), for
netplay's sessions; it has local changes, listed in its `VERSION.txt`. `port/ext/monocypher` is
[Monocypher](https://monocypher.org) 4.0.3 (BSD-2-Clause or CC0), for netplay's encryption and
the MiSTer updates' signatures.

Capcom Fighting Jam, Capcom Fighting Evolution and Capcom are trademarks of Capcom. This project is not
affiliated with or endorsed by Capcom, Namco or Sony.
