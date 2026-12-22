# Making a release, for maintainers

A release is a version tag. GitHub's workflow builds and attaches the Windows, Linux and MiSTer packages. The
maintainer then signs the MiSTer package on their own machine, once a build of the tag there is the same as CI's,
byte for byte. The 3DS and PSP builds aren't released yet: `build.yml` builds them on every push, and their
packaging scripts (`tools/ctr/package.sh`, `tools/psp/package.sh`) are kept for when they are.

## The tag and what CI makes of it

Tag `main` with a plain version, signed and annotated: its message is the release notes' "New in" part.

    git tag -s 0.9.0 -m "What's new, a line each"
    git push origin 0.9.0

Only a tag that starts with a digit and has no `-` starts a release (`0.9`, `0.9.0`; not `v0.9.0` or `0.9.0-rc1`).
`.github/workflows/release.yml` then:

| job | makes |
|---|---|
| tree | checks the tree (`.github/tree_check.py`) |
| windows | `cfj-windows-VERSION.zip`: MSYS2's mingw32 GCC, `tools/windows/package.sh` |
| linux | `cfj-linux-VERSION.tar.gz`, the 32-bit AppImage: `tools/linux/build.sh` in its Docker toolchain |
| mister | `cfj-mister-VERSION.tar.gz` and `cfj_setup.sh`: `tools/mister/build.sh` (below) |
| check | every package unpacked by `.github/pkg_check.sh`: no build machine's folder and no game data in it |
| publish | the tag's release, with notes from `.github/notes.sh` if it has none yet, and the packages attached |

Each package has a `.sha256` beside it, and every file in it has the commit's time (`SOURCE_DATE_EPOCH`), so one
commit makes the same packages. CI signs nothing; the MiSTer package is signed afterwards (below). Publishing a
release by hand runs the same jobs; running the workflow by hand with a tag attaches the packages to that tag's
release, and with none only builds them.
`nightly.yml` uses the same jobs each night `main` has changed, for the pre-release `VERSION-nightly`. Its MiSTer
package isn't signed: `cfj_update` skips it, and `cfj_setup` installs it from the package beside it.

## The version: CFJ_VERSION

The PC programs' update check compares `CFJ_VERSION` with the tag of the newest release on GitHub, once a day at the
start, and offers the releases page when that's newer (`port/pc/update_check.c`). Set it with CMake:
`-DCFJ_VERSION=0.9.0`. A build without it is a test build: it reports itself as `dev` and makes no check.

- CI takes the version from the tag (a leading `v` dropped), or the commit's short hash when there's no tag. The
  Windows build passes it as `-DCFJ_VERSION`, and `tools/linux/build.sh VERSION` does the same (`dev` for none).
- The 3DS and PSP have no update check, so their builds take no version. It's only in their packages' names.
- The MiSTer's programs take none either. `tools/mister/package.sh VERSION` writes it to `games/cfj/VERSION`, and
  `cfj_update` (`tools/mister/cfj_setup.sh --update`) compares that with the version in the newest release's
  `cfj-mister-VERSION.tar.gz`.

## The MiSTer package

CI builds it with `tools/mister/build.sh VERSION OUTDIR`, which anyone can run (Docker; Git Bash on Windows):

- The Pinedra SDK that `tools/mister/pinedra-sdk.sha256` pins: `pinedra-sdk-0.5.83.tar.gz` from the release
  `driver-v0.5.83` of [catallo/pinedra-gpu](https://github.com/catallo/pinedra-gpu/releases), checked against that
  sum, not the release's own `.sha256` alone. It is fetched once into `CFJ_SDK_CACHE` (default `~/.cache/cfj`),
  outside the tree, and only its SDL2 headers and `lib/libSDL2-2.0.so.0` are kept: the build reads nothing else of
  it, and the package holds none of it (the game runs on the core and libraries of the Pinedra GPU the player
  installed, `docs/MISTER.md`). A newer SDK is taken by changing the pin, after the gates.
- The game in `tools/mister/Dockerfile`'s toolchain (`build-mister-release`), profile-guided from `port/mister/pgo`
  (below).
- `MiSTer_CFJ`, the MiSTer main the game starts from: `tools/mister/build-hps.sh` builds it from Main_MiSTer at a
  pinned commit, with the compiler upstream uses (Arm's GCC 10.2, checked by its sha256) in a pinned image
  (`tools/mister/hps`).
- `tools/mister/package.sh`, in the game's image: `cfj-mister-VERSION.tar.gz` (files below `/media/fat`, with
  `games/cfj/MANIFEST`), `cfj_setup.sh` beside it, and `cfj-mister-VERSION.sha256` for both.

One commit makes the same package, byte for byte, on any host: every file has the commit's time, the files' modes
are set in the image, and the toolchains, the tools that pack it and the SDK are pinned.

### Signing

`cfj_update` installs only a package signed with the release key, and CI never signs. Once CI has attached the
packages, the maintainer signs the MiSTer's on their own machine, in a checkout of the tag (the whole tree, as
committed):

    git fetch --tags && git checkout 0.9.0
    cd ports
    sh tools/mister/sign_release.sh PATH/TO/cfj-release.key 0.9.0 --upload

(On Windows, in Git Bash, with MSYS2's MinGW gcc first on the path for its signer:
`PATH=/c/msys64/mingw64/bin:$PATH`.)

It downloads CI's `cfj-mister-0.9.0.tar.gz`, `.sha256` and `cfj_setup.sh` and checks them against the `.sha256`,
builds the tag with `tools/mister/build.sh`, and goes on only when this machine's files are CI's, byte for byte: a
package made from anything but the tag's source can't be signed. It signs CI's package, checks the signature against
`tools/mister/update_key.pub` and, with `--upload`, attaches `cfj-mister-0.9.0.tar.gz.sig` to the release (without
it, it names the file). It refuses a key that lies inside a git repository or isn't `update_key.pub`'s. `cfj_update`
installs a release only when its `.sig` checks out, so until it's attached a MiSTer says the download failed: sign
soon after CI publishes.

### Refreshing the profile

The MiSTer's programs are built from counts taken on a MiSTer playing the game, kept in `port/mister/pgo`: GCC lays
the programs out by them, which takes about 12% off the game's thread at either clock, with the game's state the
same (the `game` sums of `--check`). Counts from older code are used where they still fit (`-fprofile-correction
-Wno-coverage-mismatch`) and code they never reached is built as without them, so a release doesn't need new ones;
take them again after large changes to the game's thread. The builds run in the image, from `ports/`, with the SDK
as `build.sh` keeps it:

    docker run --rm -v "$PWD:/port" -v "$PWD/..:/decomp:ro" -v "$HOME/.cache/cfj/pinedra-sdk-0.5.83:/sdk:ro" \
        -w /port cfj-bullseye-armhf sh -c "..."

1. A generate build, which writes its counts at exit straight to the card:

       cmake -G Ninja -B build-mister-pgo -DCMAKE_TOOLCHAIN_FILE=port/cmake/mister.cmake -DCFJ_DECOMP=/decomp \
           -DCFJ_GPU_SDK=/sdk -DCFJ_PGO=generate -DCFJ_PGO_DIR=/media/fat/games/cfj/pgo/counts
       ninja -C build-mister-pgo cfj_mister_us

2. On a MiSTer with Pinedra GPU, the game installed by `cfj_setup` and the US disc in `games/cfj/us/`: two runs of
   it at the board's own clock, with the start script's settings (`port/mister/cfj-pinedra.sh`), the test route to a
   fight and on through it, then the attract with its movie. Copy `cfj_mister_us` to `/media/fat/games/cfj/pgo/`,
   and beside it `route.sh`:

       #!/bin/sh
       cd /media/fat/games/cfj/pgo || exit 1
       export PND_MSAA=0 PND_FRAMES_AHEAD=1 PND_AUDIO_CORE=1 LD_LIBRARY_PATH=/media/fat/pinedra/lib
       ./cfj_mister_us --frames 4000 --press 150:left --press 170:cross --press 900:start --press 960:start \
           --press 1040:cross --press 1120:cross --press 1200:cross --press 1280:cross --press 1360:cross \
           --press 1440:cross --press 1520:cross --press 1600:cross --press 1680:cross --press 1760:cross

   and `attract.sh`, the same with `--frames 2400` and no presses. The counts folder must be new, or empty, for each
   try: the counts are added to any already there. `MiSTer_CFJ` runs the file that `/tmp/cfj-test-program` names in
   the game's place, so each run is:

       echo /media/fat/games/cfj/pgo/route.sh > /tmp/cfj-test-program
       echo "load_core /media/fat/_Other/CFJ US (Pinedra).mgl" > /dev/MiSTer_cmd

   then, once the run has ended (about 70 s for the route, 40 s for the attract), the menu loaded again. Remove
   `/tmp/cfj-test-program` after the second run.

3. Replace the files in `port/mister/pgo` with those in the card's `/media/fat/games/cfj/pgo/counts` (about 250,
   named by their objects' paths below the build folder). They're the US program's; CMakeLists.txt gives the other
   three, whose sources are the same, copies under their own objects' names, and builds every object again when the
   counts change. An object whose path has changed since takes none, silently: compare the old names with the new.

4. Before committing them: a build from them (`tools/mister/build.sh`) gives the same `game` sums on the MiSTer as a
   plain one (`-DCFJ_PGO=none`), on the route as above with `--frames 2600 --check 100` (the other sums depend on
   each build's layout, so they differ between any two builds), and its frame times (`CFJ_FRAMES=FILE` writes the
   game's frame record) are no worse than the last profile's, at the board's clock and at 1000 MHz
   (`PND_CPU_MHZ=1000`, the start script's).

### The release key

`cfj_update` trusts one Ed25519 key: the public half in `tools/mister/update_key.pub`, built into `cfj_verify`
(`port/mister/update_verify.c`), which every package carries. What it signs: `cfj-mister-update`, the package's file
name and the BLAKE2b-512 of its bytes, each after a newline (`port/mister/update_sig.h`). The name holds the version,
so an old package can't be passed off as a new one, and `cfj_update` won't install an older version unless it's
told to (`--force`).

Make the key once, on the maintainer's machine, outside every repository:

    gcc -O2 -I port/ext/monocypher -I port/mister tools/mister/release_sign.c port/ext/monocypher/monocypher.c \
        -o build/release_sign       # Windows: add -lbcrypt
    build/release_sign key PATH/TO/cfj-release.key      # prints the public half

Put the printed 64 hex digits on a line of their own in `tools/mister/update_key.pub` and commit that; the next MiSTer
build's `cfj_verify` checks against it. The key is there: every release from the first public one is signed, and
`cfj_update` installs nothing else. A build configured with `-DCFJ_UPDATE_KEY_FILE=FILE` trusts that file's key
instead (CMake warns): it is for tests, and is never released.

The secret key never goes into a repository, onto GitHub (not as a CI secret either) or into a package: anyone
with it can make a MiSTer install their files. Keep it offline, with a backup. Every MiSTer's `cfj_verify` checks
against the key it was built with, so if the key is lost or leaks, the players have to install a release with the new
key by hand (`cfj_setup` with the package), which `cfj_update` can't do for them.

To test the whole updater without the real key, `tools/mister/update_gate.sh OUTDIR` (Docker) signs packages with a
key it makes for the run, serves them over HTTPS and checks that `cfj_setup.sh` installs the good ones and refuses
bad names, links, signatures, older versions and HTTP. It also builds `cfj_verify` with the release key and checks
that it refuses a package signed with the test key.
