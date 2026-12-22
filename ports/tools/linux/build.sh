#!/bin/sh
# usage: tools/linux/build.sh VERSION OUTDIR   (Linux, or Git Bash with Docker Desktop)
# The Linux package: the launcher and the versions' programs for 32-bit x86 in Dockerfile's toolchain (build-linux32),
# then package.sh into OUTDIR. VERSION dev: a test build, with no update check. CFJ_DECOMP: the decompilation
# (default: the tree around this one). CFJ_RENDER: the programs' renderer (native, the default, with the exact
# renderer's in exact/; docs/NATIVE.md).
set -eu
v=${1:?usage: build.sh VERSION OUTDIR} out=${2:?usage: build.sh VERSION OUTDIR}
port=$(cd "$(dirname "$0")/../.." && pwd)
dec=$(cd "${CFJ_DECOMP:-$port/..}" && pwd)
# the packages' file times: the commit's
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$port" log -1 --format=%ct 2> /dev/null || echo 0)}
export SOURCE_DATE_EPOCH
mkdir -p "$out"
out=$(cd "$out" && pwd)
host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }
version=-DCFJ_VERSION=$v
[ "$v" != dev ] || version=-DCFJ_VERSION=

docker build --platform linux/386 -q -t cfj-linux-i386 "$(host "$port/tools/linux")" > /dev/null
# (in the container's own file system; its ninja.log here)
mkdir -p "$port/build-linux32"
tree=$(mktemp -d)
trap 'rm -rf "$tree"' EXIT
sh "$port/tools/tree_tar.sh" "$tree/tree.tar" "$port" "$dec"
# setarch: cmake takes the processor from uname, which says x86_64 in a 32-bit container
MSYS_NO_PATHCONV=1 docker run --rm -i --platform linux/386 -v "$(host "$port/build-linux32"):/log" \
    -v "$(host "$out"):/out" -e SOURCE_DATE_EPOCH -w / cfj-linux-i386 setarch i686 sh -c \
    "tar -xf - && cd port && cmake -S . -B build-linux32 -G Ninja -DCMAKE_BUILD_TYPE= \
        -DCMAKE_PREFIX_PATH=/opt/sdl3 -DCFJ_DECOMP=/decomp -DCFJ_RENDER=${CFJ_RENDER:-native} $version > /dev/null &&
     ninja -C build-linux32 > /log/ninja.log && sh tools/linux/package.sh $v build-linux32 /out" < "$tree/tree.tar"
