#!/bin/sh
# usage: tools/mister/build.sh VERSION OUTDIR   (Linux, or Git Bash with Docker Desktop)
# The MiSTer release, as CI makes it and as the maintainer makes it again to check CI's before signing it
# (docs/RELEASE.md): the game against the Pinedra SDK that pinedra-sdk.sha256 pins, in
# Dockerfile's toolchain (build-mister-release); MiSTer_CFJ with build-hps.sh; then package.sh into OUTDIR. One commit makes the same package, byte for byte (SOURCE_DATE_EPOCH: the commit's time).
# The SDK is fetched from its author's release once, checked against the pinned sum, and kept outside the tree in
# CFJ_SDK_CACHE (default ~/.cache/cfj): only its SDL2 headers and libSDL2, which is all the build reads.
# CFJ_DECOMP: the decompilation (default: the tree around this one).
set -eu
v=${1:?usage: build.sh VERSION OUTDIR} out=${2:?usage: build.sh VERSION OUTDIR}
port=$(cd "$(dirname "$0")/../.." && pwd)
dec=$(cd "${CFJ_DECOMP:-$port/..}" && pwd)
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$port" log -1 --format=%ct 2> /dev/null || echo 0)}
export SOURCE_DATE_EPOCH
mkdir -p "$out"
out=$(cd "$out" && pwd)
host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }

# the SDK the pin names
read -r sum file < "$port/tools/mister/pinedra-sdk.sha256"
sdkv=${file#pinedra-sdk-}
sdkv=${sdkv%.tar.gz}
case $sdkv in
    "" | *[!0-9.]*) echo "build.sh: pinedra-sdk.sha256 names no SDK version" >&2; exit 1 ;;
esac
top=pinedra-sdk-$sdkv
cache=${CFJ_SDK_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/cfj}
sdk=$cache/$top
if [ ! -f "$sdk/checked" ]; then
    [ ! -e "$sdk" ] || { echo "build.sh: $sdk is left from an unfinished fetch: remove it" >&2; exit 1; }
    mkdir -p "$cache"
    dl=$(mktemp -d "$cache/fetch.XXXXXX")
    curl -fsSL --proto '=https' --tlsv1.2 -o "$dl/$file" \
        "https://github.com/catallo/pinedra-gpu/releases/download/driver-v$sdkv/$file"
    (cd "$dl" && printf '%s  %s\n' "$sum" "$file" | sha256sum -c --quiet) ||
        { echo "build.sh: $file isn't the SDK pinedra-sdk.sha256 pins" >&2; exit 1; }
    want="$top/include/SDL2 $top/lib/libSDL2-2.0.so.0"
    # (from its folder: Git Bash's tar takes D:/... for a remote host's file)
    # shellcheck disable=SC2086
    (cd "$dl" && tar -xzf "$file" --no-same-owner --no-same-permissions $want)
    [ -f "$dl/$top/lib/libSDL2-2.0.so.0" ] && [ -f "$dl/$top/include/SDL2/SDL.h" ] ||
        { echo "build.sh: $file has no SDL2" >&2; exit 1; }
    if find "$dl/$top" ! -type f ! -type d | grep -q .; then
        echo "build.sh: $file's SDL2 has links or special files" >&2
        exit 1
    fi
    mv "$dl/$top" "$sdk"
    echo "$sum  $file" > "$sdk/checked"
fi

build=build-mister-release
# (MiSTer_CFJ in a folder this script makes: on a Linux host the container's folders are root's)
MISTER_BUILD="$port/$build-hps" sh "$port/tools/mister/build-hps.sh" > /dev/null
docker build -q -t cfj-bullseye-armhf "$(host "$port/tools/mister")" > /dev/null
# built and packed in the image, on its own file system: it's quicker, and the files' modes and tar's and gzip's bytes
# are the same on every host (a Windows folder keeps no programs' x bits); its ninja.log here
mkdir -p "$out" "$port/$build"
tree=$(mktemp -d)
trap 'rm -rf "$tree"' EXIT
sh "$port/tools/tree_tar.sh" "$tree/tree.tar" "$port" "$dec"
MSYS_NO_PATHCONV=1 docker run --rm -i -e SOURCE_DATE_EPOCH -e WRAPPER=/hps/MiSTer_CFJ \
    -v "$(host "$port/$build-hps"):/hps:ro" -v "$(host "$sdk"):/sdk:ro" -v "$(host "$port/$build"):/log" \
    -v "$(host "$out"):/out" -w / cfj-bullseye-armhf sh -c \
    "tar -xf - && cd port &&
     cmake -S . -B $build -G Ninja -DCMAKE_TOOLCHAIN_FILE=port/cmake/mister.cmake -DCMAKE_BUILD_TYPE= \
        -DCFJ_DECOMP=/decomp -DCFJ_GPU_SDK=/sdk -DCFJ_PGO=none -DCFJ_PGO_DIR= -DCFJ_VERSION=$v > /dev/null &&
     { NINJA_CHECK_QUIET=1 sh tools/ninja_check.sh $build; r=\$?; cp $build/ninja.log /log/; [ \$r = 0 ]; } &&
     sh tools/mister/package.sh $v $build /out" < "$tree/tree.tar"
