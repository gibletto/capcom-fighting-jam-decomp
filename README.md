# Capcom Fighting Jam - arcade and PS2 program source

**AI Disclosure**:
Yes, this used Claude.
The names in here are Capcom's wherever they could be found. Capcom Fighting Evolution's PS2 prototype kept its
symbols and its debug information, which name most of the routines, variables, structs, fields and source files the
two games share. The rest are ours, written in Capcom's style. Blame us for those.

## What this is

This is *Capcom Fighting Jam*'s program turned back into C source code. One source tree builds four programs, and
each one comes out exactly the same, byte for byte, as the one that shipped:

- the arcade game, JAM1 Ver. A (MAME's `fghtjam`)
- the US PS2 disc, *Capcom Fighting Evolution* (SLUS-20950)
- the Japanese PS2 disc, *Capcom Fighting Jam* (SLPM-65794)
- the European PS2 disc, *Capcom Fighting Evolution* (SLES-52854)

```
build/FJMLOAD                   2,271,408 bytes   sha1 419438a48840037408cb8ff6fa2ae04ae29a645d   the arcade program
build/jam1vera.ic002            8,388,608 bytes   sha1 165195a773bac717b5701647bca4073d86906f4e   the arcade's security card, with the program on it
build/jam1vera_spr.ic002          262,144 bytes   sha1 60146cddc3474cd4c5b51d13cf116dce1664a759   the card's spare bytes (error correction)

build/ps2us/SLUS_209.50         2,270,000 bytes   sha1 78b5a0ff3898ba689fc333f4fd179b9eae812d32   the US program
build/ps2jp/SLPM_657.94         2,310,960 bytes   sha1 48943491252b6421240effed963f14f2a9d14072   the Japanese program
build/ps2eu/SLES_528.54         2,278,704 bytes   sha1 24eea4a9d8a5eba084813a20b88f7d99ffc7c039   the European program

build/ps2us/SLUS_209.50.iso 2,372,730,880 bytes   sha1 2a435f8b7fd3ffd147e4f3e9c3bb44d2197dd6b6   the US disc
build/ps2jp/SLPM_657.94.iso 2,370,600,960 bytes   sha1 2cbbe29e9eb312d73d4e43702282cdbd6e25fce3   the Japanese disc
build/ps2eu/SLES_528.54.iso 2,372,075,520 bytes   sha1 0502470bdc6cd4a389ad2ff7627af250a5bb6407   the European disc
```

The arcade game runs on Namco's System 246, an arcade board built from PS2 parts. The program is on a memory card
in the security cart, and the DVD only holds the game's data. The PS2 discs have the same game with a home menu,
memory card saves and their own text.

Most files are shared by all four programs. Where a PS2 version is different, the file marks it: `TARGET_PS2` for
all three discs, `TARGET_OVERSEAS` for the US and European discs, and `TARGET_US`, `TARGET_JP` or `TARGET_EU` for one
disc only.

All four programs build exactly from this source.

## Playing it

`ports/` builds the four versions as native programs for Windows, Linux and the MiSTer, with menus, settings and
netplay. Ready-built ones are on the [releases page](https://github.com/gibletto/capcom-fighting-jam-decomp/releases);
`ports/docs/PLAYING.md` says what each version needs and how to play, and `ports/README.md` how to build them. They
need your own copy of the game too.

## What you need

Your own copy of the game, in `rom/`:

| your copy | what it builds |
| --- | --- |
| MAME's `fghtjam.zip` (the arcade set) | the arcade program and card, and the Japanese and European programs |
| the US disc | the US program and the US disc image |
| the Japanese disc | the Japanese program and the Japanese disc image |
| the European disc | the European program and the European disc image |

The build only takes two things from your copy: the sound banks and the VU1 microcode. Everything else is built from
this source.

The arcade card has the same sound banks and microcode as the Japanese and European discs, so `fghtjam.zip` is
enough to build those two programs. It can't make their disc images, because those need the disc. Two of the US
disc's sound banks are different, so the US program needs the US disc.

From `fghtjam.zip` the build only reads the security card:

    jam1vera.ic002       8,388,608 bytes   sha1 165195a773bac717b5701647bca4073d86906f4e
    jam1vera_spr.ic002     262,144 bytes   sha1 60146cddc3474cd4c5b51d13cf116dce1664a759

A disc can be an `.iso`, a `.bin` with its `.cue`, or a `.chd`. A `.chd` needs MAME's `chdman` (on Debian or Ubuntu,
`sudo apt install mame-tools`). The file name doesn't matter. The disc images above are the known good dumps, so you
can check yours against them. Writing a disc image needs about 2.3 GB of free space.

## Tools

- Linux, or Windows with WSL. On Debian or Ubuntu:

      sudo dpkg --add-architecture i386
      sudo apt update
      sudo apt install python3 ninja-build gcc-multilib libc6:i386

  Sony's compilers are 32-bit Linux programs, and the build compiles a small helper for them with `gcc -m32`.
- The compilers. `python3 tools/toolchains.py` downloads them into `toolchains/` and checks them. If you already have
  them, set `FJM_TOOLCHAINS` to their folder instead.

  | what | from | SHA-256 |
  | --- | --- | --- |
  | Metrowerks CodeWarrior for PS2 3.0b50 (compiler and assembler) | [decomp.me's compilers](https://github.com/decompme/compilers/releases/download/compilers/mwcps2-3.0b50-030527.tar.gz) | `74afc8c7cc13d129d3da205ebaed749a3f5eb789a321c7a669709f11d3d7c653` |
  | Metrowerks CodeWarrior for PS2 3.0b38 (linker) | [decomp.me's compilers](https://github.com/decompme/compilers/releases/download/compilers/mwcps2-3.0b38-030307.tar.gz) | `db3d0606c77d4335d2ad884a1285a4bc3b9e68cdd6161dd46d6e2a2cd3313276` |
  | Sony's ee-gcc 2.96 | [decomp.me's compilers](https://github.com/decompme/compilers/releases/download/compilers/ee-gcc2.96.tar.xz) | `0590d2ca9da8f5903889d66761220d14b47a8d14ba987ca53db84a1650a1fd0a` |
  | Sony's ee-gcc 2.9 (991111-01) | [decomp.me's compilers](https://github.com/decompme/compilers/releases/download/compilers/ee-gcc2.9-991111-01.tar.xz) | `ed684fd98f89d36b0121caab311052089103e3b36241fcef4338cc9ea41c75b8` |
  | wibo 1.2.0, which runs the Metrowerks tools on Linux | [decompals/wibo](https://github.com/decompals/wibo/releases/download/1.2.0/wibo-x86_64) | `13f86a2d618f0dbe67179d349625345eabf9b46450295cb4c904e49f6aff85af` |

- `chdman`, only if your disc is a `.chd`.

## Building

Get the compilers once:

    python3 tools/toolchains.py

### The arcade game

Put `fghtjam.zip` in `rom/`, then:

    python3 tools/setup.py
    python3 tools/configure.py
    ninja -C build

`setup.py` takes the program, `FJMLOAD`, off your card and checks it. The build cuts the sound banks and microcode out
of it, compiles everything, links it and checks the result. Then it writes the program back into a copy of the card.
It ends with:

    OK: FJMLOAD matches (sha1 419438a48840037408cb8ff6fa2ae04ae29a645d)
    build/jam1vera.ic002: 8388608 bytes, sha1 165195a773bac717b5701647bca4073d86906f4e OK
    build/jam1vera_spr.ic002: 262144 bytes, sha1 60146cddc3474cd4c5b51d13cf116dce1664a759 OK

To play it in MAME, swap the two card files in your `fghtjam` set for these. The card only fits a program of the
same size, so a change has to keep `FJMLOAD` the same length.

### The US disc

Put the US disc in `rom/`, then:

    python3 tools/setup.py --target ps2us
    python3 tools/configure.py --target ps2us
    ninja -C build/ps2us

`setup.py` reads `SLUS_209.50` off the disc and checks it. The build makes the program the same way, then writes a
copy of the whole disc with the new program on it. It ends with:

    OK: SLUS_209.50 matches (sha1 78b5a0ff3898ba689fc333f4fd179b9eae812d32)
    build/ps2us/SLUS_209.50.iso: 2372730880 bytes, sha1 2a435f8b7fd3ffd147e4f3e9c3bb44d2197dd6b6; the USA disc's image is 2a435f8b7fd3ffd147e4f3e9c3bb44d2197dd6b6: OK

To build only the program and skip the disc image, run `ninja -C build/ps2us ok`. If the disc isn't in `rom/`, give
its path: `python3 tools/setup.py --target ps2us PATH`.

### The Japanese and European discs

These work like the US disc, with `--target ps2jp` (in `build/ps2jp`) or `--target ps2eu` (in `build/ps2eu`):

    python3 tools/setup.py --target ps2jp
    python3 tools/configure.py --target ps2jp
    ninja -C build/ps2jp

With the disc in `rom/`, you get the program and the disc image. With only `fghtjam.zip`, `setup.py` takes the sound
banks and microcode from the arcade card instead and checks each piece. Then you get the program only, checked
against its SHA-1. To use the card even when a disc is in `rom/`, name the zip:
`python3 tools/setup.py --target ps2jp rom/fghtjam.zip`.

## Things that were learned on the way

- **The PS2 prototype has debug information.** Capcom Fighting Evolution's prototype kept its symbols, its types and
  the source line of each instruction. That named most of the code, and the line numbers showed where statements
  and `case` labels were.
- **One routine needs the compiler's leftover state.** On the Japanese and European discs, `flPADACRConf` only
  matches when `mlPAD.c` is compiled right after `ps2PAD.c`, in the same run of the compiler. The compiler remembers
  a double-precision helper call from `ps2PAD.c`, and that costs `flPADACRConf` one more register. Capcom's tools
  kept the compiler loaded between files, so this was most likely just the order of the build.
  `config/ps2jp/compile_after.txt` and `config/ps2eu/compile_after.txt` set this up.
- **The libraries used other compilers.** Capcom's code is Metrowerks. Sony's libraries use two versions of GCC, and
  CRI's and newlib use GCC 2.96. `config/compilers.txt` lists each module's compiler and options.
- **The European disc runs at 50 Hz.** It has a video mode menu at boot (PAL, NTSC or progressive). In PAL mode the
  game runs one extra game frame every five, so it plays at the same speed as at 60 Hz.

## Layout

    src/           the game: fighters (plNN.c, with plsNN.c and pshlNN.c for their effects and shots), modes,
                   menus, effects, drawing, sound tables, messages
    srcps2/        what only the PS2 discs have: the boot menu, memory card saves and their messages
    acrsdk/        Capcom's PS2 library: graphics, DMA, VU code, pads, memory, maths (flps2asm.s and vutext.s
                   were written in assembler)
    arcade/        the System 246 side: boot, credits, the test menu
    middleware/    Capcom's layers over CRI's ADX and Sofdec, its sound engine and its fonts
    lib/           the libraries linked into the programs: Sony's (libgraph, libdma, libvu0, libipu, libmpeg,
                   libkernl, libcdvd, libmc, libpad2, libvib, libdbc), newlib and libgcc, CRI's ADX and Sofdec,
                   and Namco's System 246 I/O library
    sdk/           Sony's crt0
    include/       headers
    *.lcf          the link for each program: fjmload.lcf, slus_209.50.lcf, slpm_657.94.lcf, sles_528.54.lcf
    config/        compilers.txt: each library module's compiler and options; cutdata.txt: where the build
                   cuts the sound banks and microcode from your copy, with their SHA-1s; ps2us/, ps2jp/,
                   ps2eu/: the same for each disc, and compile_after.txt
    tools/         the build, the compiler download, the card reader and writer (card.py, ps2mc.py) and the
                   disc reader and writer (ps2disc.py)
    rom/           your fghtjam.zip and discs go here
    ports/         the native ports (ports/README.md)

## Names

The arcade program has no names in it. They came from these places:

- **Capcom Fighting Evolution's PS2 prototype.** It shares most of its code with this game and kept its symbols and
  debug information: the names of routines, variables, structs, fields and source files, and their line numbers.
- **Capcom vs. SNK 2's US PS2 disc** (SLUS-20246), whose symbols name some of the platform code.
- **What the code does**, for everything else, in the same style.

## Compilers

Capcom's code (`src/`, `srcps2/`, `acrsdk/`, `arcade/`, `middleware/`) is built with Metrowerks CodeWarrior for PS2
3.0b50, with `-O4,p -sdatathreshold 0 -str readonly`, and linked with its 3.0b38 linker. The libraries are built with
Sony's GCC 2.96 and 2.9, with the options `config/compilers.txt` gives each module. The few assembler files were
written in assembler to begin with.

Everything here builds to the exact bytes, and nothing gets patched afterwards.

## Contributing

Issues are turned off for now. They'll open once the first release has had time to settle.

Everything has to keep matching exactly. After a change, build all four programs and check that the SHA-1 lines
still match. Most files are shared, so a change for one program can break another.

Good changes make the code easier to read: a better name, a field worked out, or a clearer way to write a routine
that still builds the same bytes. A few routines only match with code that probably isn't what Capcom wrote, like a
cast that shouldn't be needed. Cleaning those up is very welcome.

## License

GNU Affero General Public License v3.0 (`LICENSE`). `NOTICE.md` lists what the license doesn't cover, and the files
adapted from another project.
