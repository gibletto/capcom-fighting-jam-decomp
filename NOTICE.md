# Notice

*Capcom Fighting Jam*, *Capcom Fighting Evolution*, Capcom, Namco, System 246, Sony, PlayStation 2, and all
associated game code, audiovisual assets, characters, names, and trademarks belong to their respective owners. This
preservation and reverse-engineering project is not affiliated with or endorsed by Capcom, Namco or Sony.

This repository does not grant rights to commercial game assets, ROM or disc images, the Metrowerks CodeWarrior
tools, Sony Computer Entertainment's compilers and libraries, CRI Middleware's ADX and Sofdec, Namco's System 246
libraries, emulator software, or private reference source. The reconstructed library code in `lib/` and `sdk/`
(SCE's, CRI's and Namco's libraries, and SCE's builds of newlib and libgcc, which keep their own licences) is
included only to build the program exactly; no rights to it are claimed. Users must obtain and use those materials
lawfully.

The repository license (GNU AGPL-3.0, `LICENSE`) applies only to contributor-authored reconstruction and tooling to
the extent its contributors hold the relevant rights.

## Code adapted from other projects

These files adapt code from [crowded-street/3s-decomp](https://github.com/crowded-street/3s-decomp) (GNU AGPL-3.0),
changed to match this game's binary, names and types; each says so in its first lines:

- `acrsdk/common/prilay.c` — `src/anniversary/sf33rd/AcrSDK/common/prilay.c`
- `acrsdk/ps2/flps2dma.c` — `src/anniversary/sf33rd/AcrSDK/ps2/flps2dma.c`
- `srcps2/mcsub.c` — `src/anniversary/sf33rd/Source/PS2/mc/mcsub.c`
- `srcps2/savesub.c` — `src/anniversary/sf33rd/Source/PS2/mc/savesub.c`
