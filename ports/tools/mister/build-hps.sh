#!/bin/sh
# usage: tools/mister/build-hps.sh   (Git Bash with Docker Desktop, or Linux)
# Builds MiSTer_CFJ: Main_MiSTer at a pinned commit, patched, plus the wrapper loop (agpl/wrapper), cross-compiled
# with upstream's compiler in a pinned image (tools/mister/hps), into build-mister-hps or $MISTER_BUILD: a folder of
# its own, not one the game's container made (on a Linux host those are root's).
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=${MISTER_BUILD:-$here/../../build-mister-hps}
url=https://github.com/MiSTer-devel/Main_MiSTer.git
commit=3380931329b8acb442bd3d35a24d89f88641b7cf
img=cfj-mister-hps-gcc10

mkdir -p "$out"
out=$(cd "$out" && pwd)
src=$out/src
host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }

if [ ! -d "$src/.git" ]; then
	git clone -q --filter=blob:none --no-checkout "$url" "$src"
fi
# (the patched files put back by the checkout; the patches add none, and the wrapper's are copied over)
git -C "$src" checkout -q -f "$commit"
git -C "$src" apply "$here/agpl/wrapper/main-spd-quirk.patch" "$here/agpl/wrapper/main-mister.patch" "$here/agpl/wrapper/main-vrr.patch"
cp "$here/agpl/wrapper/cfj_wrapper.cpp" "$here/agpl/wrapper/cfj_joy_shm.h" "$here/agpl/wrapper/Makefile.cfj" "$src/"
# the version string: the pinned commit's date, not the day's (git in the container refuses a tree another user owns,
# and Makefile.cfj then takes the day's)
vdate=$(git -C "$src" log -1 --format=%cd --date=format:%y%m%d "$commit")

docker build -q -t "$img" "$(host "$here/hps")" > /dev/null
# (in the container's own file system: through a share of a Windows folder it's far slower)
(cd "$src" && tar -cf - --exclude=./.git --exclude=./bin .) | MSYS_NO_PATHCONV=1 docker run --rm -i \
	-v "$(host "$out"):/out" "$img" sh -c "mkdir -p /src && cd /src && tar -xf - &&
		make -f Makefile.cfj VDATE=$vdate && cp bin/MiSTer_CFJ /out/" > "$out/hps.log" 2>&1 || {
	grep -E "error|Error" "$out/hps.log" | head -20
	tail -n 3 "$out/hps.log"
	exit 1
}
ls -l "$out/MiSTer_CFJ"
