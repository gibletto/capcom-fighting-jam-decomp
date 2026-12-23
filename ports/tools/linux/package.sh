#!/bin/sh
# usage: tools/linux/package.sh VERSION BUILD OUTDIR   (in Dockerfile's toolchain)
# The Linux package: OUTDIR/cfj-linux-VERSION.tar.gz, as the Windows zip with CFJ-i686.AppImage in place of the
# programs (cfj, the launcher, as AppRun; the versions' programs built, of cfj_arcade, cfj_us, cfj_jp and cfj_eu,
# and the exact renderer's of each in exact/;
# libSDL3.so.0 and libxkbcommon.so.0, whose license goes in licenses/; cfj.desktop and the icon), and its .sha256. The game keeps its data, cfj.cfg and saves beside the AppImage
# ($APPIMAGE, port/pc/pc_start.c).
set -eu
v=${1:?usage: package.sh VERSION BUILD OUTDIR} build=${2:?} out=${3:?}
port=$(cd "$(dirname "$0")/../.." && pwd)
name=cfj-linux-$v
stage=$(mktemp -d)
s=$stage/$name
cmake --install "$build" --prefix "$s" > /dev/null
app=$stage/AppDir
mkdir "$app"
for f in cfj cfj_arcade cfj_us cfj_jp cfj_eu libSDL3.so.0; do
    [ ! -f "$s/$f" ] || mv "$s/$f" "$app/"
done
# the exact renderer's programs (cfj.cfg's renderer exact or soft), in a folder of their own beside them
[ ! -d "$s/exact" ] || mv "$s/exact" "$app/"
# (the lobby pairs players of one version, and the update check compares it)
for f in "$app"/cfj_*; do
    grep -aqF "$v" "$f" || { echo "package.sh: $(basename "$f") wasn't built as $v" >&2; exit 1; }
done
[ -f "$app/cfj" ] && [ -f "$app/libSDL3.so.0" ] || { echo "package.sh: no launcher or SDL in $build's install"; exit 1; }
# SDL's Wayland needs libxkbcommon, which SteamOS lacks in 32 bits; SDL loads it from its own folder first
cp -L /usr/lib/i386-linux-gnu/libxkbcommon.so.0 "$app/libxkbcommon.so.0"
cp /usr/share/doc/libxkbcommon0/copyright "$s/licenses/libxkbcommon.txt"
ln -s cfj "$app/AppRun"
cp "$port/tools/linux/cfj.desktop" "$app/cfj.desktop"
cp "$port/port/data/art/cfj_icon.png" "$app/cfj.png"
ln -s cfj.png "$app/.DirIcon"
chmod 644 "$app/cfj.png" "$app/cfj.desktop" "$app/libSDL3.so.0" "$app/libxkbcommon.so.0"
# its files and its own time the commit's (mksquashfs refuses those options with SOURCE_DATE_EPOCH set)
t=${SOURCE_DATE_EPOCH:-0}
env -u SOURCE_DATE_EPOCH mksquashfs "$app" "$stage/app.squashfs" -root-owned -noappend -comp zstd -all-time "$t" \
    -mkfs-time "$t" -quiet > /dev/null
# no version in its name: a newer one goes over it in place, so shortcuts to it keep working
cat /opt/runtime-i686 "$stage/app.squashfs" > "$s/CFJ-i686.AppImage"
chmod 755 "$s/CFJ-i686.AppImage"
chmod 644 "$s"/*.md "$s/LICENSE.txt" "$s"/licenses/*
# every file with the commit's time (SOURCE_DATE_EPOCH), so one commit makes the same package
tar --sort=name --owner=0 --group=0 --numeric-owner --mtime="@${SOURCE_DATE_EPOCH:-0}" \
    -C "$stage" -cf "$stage/$name.tar" "$name"
gzip -9n < "$stage/$name.tar" > "$out/$name.tar.gz"
(cd "$out" && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256")
ls -l "$out/$name.tar.gz"
