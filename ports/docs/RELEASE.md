# Making a release, for maintainers

A release is a version tag. GitHub's workflow builds and attaches the Windows, Linux and MiSTer packages. The
maintainer then signs them on their own machine, once a build of the tag there is the same as CI's, byte for byte. The 3DS and PSP builds aren't released yet: `build.yml` builds them on every push, and their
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
| windows | `cfj-windows-VERSION.zip`: `tools/windows/build.sh`, with the compiler and SDL3 it pins |
| linux | `cfj-linux-VERSION.tar.gz`, the 32-bit AppImage: `tools/linux/build.sh` in its Docker toolchain |
| mister | `cfj-mister-VERSION.tar.gz` and `cfj_setup.sh`: `tools/mister/build.sh` (below) |
| check | every package unpacked by `.github/pkg_check.sh`: no build machine's folder and no game data in it |
| publish | the tag's release, with notes from `.github/notes.sh` if it has none yet, and the packages attached |

Each package has a `.sha256` beside it, and every file in it has the commit's time (`SOURCE_DATE_EPOCH`), so one
commit makes the same packages. CI signs nothing; they're signed afterwards (below). Publishing a
release by hand runs the same jobs; running the workflow by hand with a tag attaches the packages to that tag's
release, and with none only builds them.
`nightly.yml` uses the same jobs each night `main` has changed, for the pre-release `VERSION-nightly`. Its packages
aren't signed: `cfj_update` skips it, and `cfj_setup` installs it from the package beside it.

## The version: CFJ_VERSION

The PC programs' update check compares `CFJ_VERSION` with the tag of the newest release on GitHub, at each start
and by F1's CHECK NOW, and offers to install that when it's newer (`port/pc/update_check.c`, `update_install.c`). Set it with CMake:
`-DCFJ_VERSION=0.9.0`. A build without it is a test build: it reports itself as `dev` and makes no check.

- CI takes the version from the tag (a leading `v` dropped), or the commit's short hash when there's no tag. The
  build scripts, `tools/windows/build.sh VERSION OUTDIR` and `tools/linux/build.sh` (`dev` for none), pass it on.
- The 3DS and PSP have no update check, so their builds take no version. It's only in their packages' names.
- The MiSTer's programs take it for the lobby, which pairs only players of one version; they make no update check.
  `tools/mister/package.sh VERSION` stops if a program lacks it, and writes it to `games/cfj/VERSION`. `cfj_update`
  (`tools/mister/cfj_setup.sh --update`) compares that with the version in the newest release's
  `cfj-mister-VERSION.tar.gz`.

## The MiSTer package

CI builds it with `tools/mister/build.sh VERSION OUTDIR`, which anyone can run (Docker; Git Bash on Windows):

- The Pinedra SDK that `tools/mister/pinedra-sdk.sha256` pins: `pinedra-sdk-0.5.83.tar.gz` from the release
  `driver-v0.5.83` of [catallo/pinedra-gpu](https://github.com/catallo/pinedra-gpu/releases), checked against that
  sum, not the release's own `.sha256` alone. It is fetched once into `CFJ_SDK_CACHE` (default `~/.cache/cfj`),
  outside the tree, and only its SDL2 headers and `lib/libSDL2-2.0.so.0` are kept: the build reads nothing else of
  it, and the package holds none of it (the game runs on the core and libraries of the Pinedra GPU the player
  installed, `docs/MISTER.md`). A newer SDK is taken by changing the pin, after the gates.
- The game in `tools/mister/Dockerfile`'s toolchain (`build-mister-release`).
- `MiSTer_CFJ`, the MiSTer main the game starts from: `tools/mister/build-hps.sh` builds it from Main_MiSTer at a
  pinned commit, with the compiler upstream uses (Arm's GCC 10.2, checked by its sha256) in a pinned image
  (`tools/mister/hps`).
- `tools/mister/package.sh`, in the game's image: `cfj-mister-VERSION.tar.gz` (files below `/media/fat`, with
  `games/cfj/MANIFEST`), `cfj_setup.sh` beside it, and `cfj-mister-VERSION.sha256` for both.

One commit makes the same package, byte for byte, on any host: every file has the commit's time, the files' modes
are set in the image, and the toolchains, the tools that pack it and the SDK are pinned.

## The Windows package

`tools/windows/build.sh VERSION OUTDIR` builds it, on CI and on the maintainer's machine (MSYS2; its MINGW32 shell, or
Git Bash). `tools/windows/toolchain.sha256` pins the compiler, its libraries, zip and SDL3, file by file: the script
fetches them once into `~/.cache/cfj` from MSYS2's archive and SDL's releases, checks them, and compiles, links and
packs with nothing else. To take newer ones, change the list, then build and run the gates. MSYS2's own cmake, ninja
and python drive the build and don't change what it makes.

## Signing

The game's UPDATE NOW and `cfj_update` install only a package signed with the release key, and CI never signs. Once CI
has attached the packages, the maintainer signs them on their own machine, in a fresh clone of the tag:

    git clone -b 0.9.0 https://github.com/gibletto/capcom-fighting-jam-decomp && cd capcom-fighting-jam-decomp/ports
    sh tools/mister/sign_release.sh PATH/TO/cfj-release.key 0.9.0 --upload

(On Windows, in Git Bash with Docker Desktop, with MSYS2's MinGW gcc first on the path for its signer:
`PATH=/c/msys64/mingw64/bin:$PATH`.)

It downloads CI's packages and checks them against their `.sha256`, builds the tag's three here with the same scripts,
and goes on only when this machine's files are CI's, byte for byte: a package made from anything but the tag's source
can't be signed. It signs CI's packages, checks the signatures against `tools/mister/update_key.pub` and, with
`--upload`, attaches a `.sig` for each to the release (without it, it names their folder). It refuses a key that lies
inside a git repository or isn't `update_key.pub`'s. Until the `.sig` is there, UPDATE NOW says the release isn't signed
yet and a MiSTer says the download failed: sign soon after CI publishes.

## The release key

Every updater trusts one Ed25519 key: the public half in `tools/mister/update_key.pub`, built into the PC's programs
(`port/pc/update_install.c`) and the MiSTer's `cfj_verify` (`port/mister/update_verify.c`), which its package carries.
What it signs: `cfj-update` (`cfj-mister-update` for the MiSTer's), the package's file name and the BLAKE2b-512 of its
bytes, each after a newline (`port/front/update_sig.h`). The name holds the version, so an old package can't be passed
off as a new one; the game takes only a newer one, and `cfj_update` an older one only when it's told to (`--force`).

Make the key once, on the maintainer's machine, outside every repository:

    gcc -O2 -I port/ext/monocypher -I port/front tools/mister/release_sign.c port/ext/monocypher/monocypher.c \
        -o build/release_sign       # Windows: add -lbcrypt
    build/release_sign key PATH/TO/cfj-release.key      # prints the public half

Put the printed 64 hex digits on a line of their own in `tools/mister/update_key.pub` and commit that; the next
builds check against it. The key is there: the MiSTer's package is signed from the first public release on, the
Windows and Linux ones from the release after 0.2.0. A build configured with `-DCFJ_UPDATE_KEY_FILE=FILE` trusts that
file's key instead (CMake warns): it is for tests, and is never released.

The secret key never goes into a repository, onto GitHub (not as a CI secret either) or into a package: anyone
with it can make players' machines install their files. Keep it offline, with a backup. Every copy checks
against the key it was built with, so if the key is lost or leaks, the players have to install a release with the new
key by hand, which the updaters can't do for them.

To test the MiSTer's whole updater without the real key, `tools/mister/update_gate.sh OUTDIR` (Docker) signs packages
with a key it makes for the run, serves them over HTTPS and checks that `cfj_setup.sh` installs the good ones and refuses
bad names, links, signatures, older versions and HTTP. It also builds `cfj_verify` with the release key and checks
that it refuses a package signed with the test key.

The PC's is tested with a build of its own: `-DCFJ_UPDATE_KEY_FILE` a test key's public half and `-DCFJ_VERSION` one
below the latest release. `CFJ_UPDATE_FROM=FOLDER` takes the release's files from a folder instead of GitHub (signed
with the test key by `release_sign`, and checked the same), with GitHub's answer to the check in its `latest.json`
(`{"tag_name": "0.0.2"}`), and `CFJ_UPDATE_NOW=1` picks UPDATE NOW at the start.
