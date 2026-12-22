#!/bin/sh
# usage: tools/windows/build.sh VERSION OUTDIR   (Windows with MSYS2: its MINGW32 shell, or Git Bash)
# The Windows package, as CI and the maintainer both build it: the programs in build-windows-release with the compiler
# and SDL3 that toolchain.sha256 pins, then package.sh into OUTDIR. One commit makes the same package, byte for byte.
# MSYS2 needs mingw-w64-i686-cmake, -ninja and -python, and make; git is the caller's. What's pinned is fetched once,
# into CFJ_TOOLS_CACHE (default ~/.cache/cfj). MSYS2: its folder (default C:/msys64), when run from Git Bash.
# CFJ_DECOMP: the decompilation (default: the tree around this one).
set -eu
v=${1:?usage: build.sh VERSION OUTDIR} out=${2:?usage: build.sh VERSION OUTDIR}
port=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$out"
out=$(cd "$out" && pwd)
dec=$(cd "${CFJ_DECOMP:-$port/..}" && pwd)
cache=${CFJ_TOOLS_CACHE:-${HOME:?}/.cache/cfj}
mkdir -p "$cache"
if [ "${MSYSTEM:-}" != MINGW32 ]; then
    # Git Bash: again in MSYS2's own shell, with this one's git after it (the settings go as arguments: another
    # MSYS's programs don't take its variables)
    git=$(cygpath -m "$(dirname "$(command -v git)")")
    export MSYSTEM=MINGW32
    exec "${MSYS2:-C:/msys64}/usr/bin/bash.exe" -lc 'exec env "$@"' env "CFJ_GIT=$git" \
        "CFJ_DECOMP=$(cygpath -m "$dec")" "CFJ_TOOLS_CACHE=$(cygpath -m "$cache")" \
        ${SOURCE_DATE_EPOCH:+"SOURCE_DATE_EPOCH=$SOURCE_DATE_EPOCH"} \
        sh "$(cygpath -m "$port/tools/windows/build.sh")" "$v" "$(cygpath -m "$out")"
fi
cache=$(cygpath -u "$cache")
[ -z "${CFJ_GIT:-}" ] || PATH=$PATH:$(cygpath -u "$CFJ_GIT")
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$port" log -1 --format=%ct)}
# (the logs' commit, the same from a clone with the tags and one without)
CFJ_BUILD_ID=$(git -C "$port" describe --always --dirty --exclude "*" --abbrev=7)
export SOURCE_DATE_EPOCH CFJ_BUILD_ID

# what's pinned, in a folder named by the list: fetched to one side, checked, unpacked, then moved into place whole
list=$port/tools/windows/toolchain.sha256
tools=$cache/windows-$(grep -v '^#' "$list" | sha256sum | cut -c1-16)
if [ ! -f "$tools/checked" ]; then
    [ ! -e "$tools" ] || { echo "build.sh: $tools is there but not whole; move it away" >&2; exit 1; }
    dl=$(mktemp -d "$cache/fetch.XXXXXX")
    trap 'rm -rf "$dl"' EXIT
    grep -v '^#' "$list" | tr -d '\r' | while read -r sum file; do
        name=$(basename "$file")
        case $file in
        SDL3-*)
            sdl=${file#SDL3-devel-}
            url=https://github.com/libsdl-org/SDL/releases/download/release-${sdl%-mingw.tar.gz}/$file ;;
        *) url=https://repo.msys2.org/$file ;;
        esac
        curl -fsSL --proto '=https' --tlsv1.2 --retry 3 -o "$dl/$name" "$url"
        echo "$sum  $dl/$name" | sha256sum -c --quiet
        mkdir -p "$dl/root"
        bsdtar -xf "$dl/$name" -C "$dl/root" --exclude '.*'
        rm "$dl/$name"
    done
    mv "$dl"/root/SDL3-* "$dl/root/sdl3"
    [ -f "$dl/root/mingw32/bin/gcc.exe" ] && [ -f "$dl/root/usr/bin/zip.exe" ] &&
        [ -f "$dl/root/sdl3/i686-w64-mingw32/bin/SDL3.dll" ] ||
        { echo "build.sh: the pinned files have no gcc, zip or SDL3" >&2; exit 1; }
    cp "$list" "$dl/root/checked"
    mv "$dl/root" "$tools"
fi
PATH=$tools/mingw32/bin:$PATH:$tools/usr/bin
export PATH
[ "$(cygpath -m "$(command -v gcc)")" = "$(cygpath -m "$tools/mingw32/bin/gcc")" ] ||
    { echo "build.sh: gcc is $(command -v gcc), not the pinned one" >&2; exit 1; }

cd "$port"
build=build-windows-release
cmake -G Ninja -B $build -DCMAKE_C_COMPILER="$(cygpath -m "$tools/mingw32/bin/gcc.exe")" \
    -DCMAKE_CXX_COMPILER="$(cygpath -m "$tools/mingw32/bin/g++.exe")" -DCMAKE_BUILD_TYPE= \
    -DCMAKE_PREFIX_PATH="$(cygpath -m "$tools/sdl3/i686-w64-mingw32")" -DCFJ_DECOMP="$(cygpath -m "$dec")" \
    -DCFJ_VERSION="$v" > /dev/null
NINJA_CHECK_QUIET=1 sh tools/ninja_check.sh $build
CFJ_ZIP=$tools/usr/bin/zip sh tools/windows/package.sh "$v" $build "$out"
