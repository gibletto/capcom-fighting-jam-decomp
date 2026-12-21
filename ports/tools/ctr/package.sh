#!/bin/sh
# usage: tools/ctr/package.sh VERSION BUILD OUTDIR   (bash or sh, with zip; MAKEROM and BANNERTOOL for the CIAs)
# The 3DS package from a 3DS build (BUILD: its cfj_PROGRAM ELFs, .3dsx, art_PROGRAM/ and licenses/):
# OUTDIR/cfj-3ds-VERSION.zip, with sd/3ds/cfj/ to copy to the SD card (each program's .3dsx, and the folders its
# data goes in), each program's CIA, docs/3DS.md as README.md, NOTICE.md, LICENSE.txt and licenses/, and its
# .sha256; each CIA on its own too.
# A CIA the build didn't make (no makerom where devkitPro is) is made here with MAKEROM and BANNERTOOL from
# art_PROGRAM/cia.txt, as port/cmake/3ds-native.cmake's ctr_create_cia makes it. Every file has the commit's time
# (SOURCE_DATE_EPOCH), but makerom gives each CIA its own ticket, so the CIAs differ from build to build.
set -eu
v=${1:?usage: package.sh VERSION BUILD OUTDIR} build=${2:?} out=${3:?}
port=$(cd "$(dirname "$0")/../.." && pwd)
build=$(cd "$build" && pwd)
mkdir -p "$out"
out=$(cd "$out" && pwd)
name=cfj-3ds-$v
stage=$(mktemp -d)
s=$stage/$name
mkdir -p "$s/sd/3ds/cfj"
found=0
for art in "$build"/art_*; do
    [ -f "$art/cia.txt" ] || continue
    p=${art##*/art_}
    t=cfj_$p
    [ -f "$build/$t.3dsx" ] || { echo "no $build/$t.3dsx"; exit 1; }
    cp "$build/$t.3dsx" "$s/sd/3ds/cfj/"
    # the folder its data goes in
    mkdir -p "$s/sd/3ds/cfj/$p"
    case $p in
    arcade) : > "$s/sd/3ds/cfj/arcade/PUT AN ISO OF jam1-dvd0.chd AND fghtjam.zip HERE.txt" ;;
    us) : > "$s/sd/3ds/cfj/us/PUT THE US DISC HERE (AN ISO, BIN OR IMG IMAGE).txt" ;;
    esac
    if [ ! -f "$build/$t.cia" ]; then
        : "${MAKEROM:?no $t.cia in the build: give MAKEROM and BANNERTOOL}" "${BANNERTOOL:?}"
        tr -d '\r' < "$art/cia.txt" > "$stage/cia.txt"    # (CMake on Windows writes CRLF)
        { read -r title; read -r description; read -r author; read -r defs; } < "$stage/cia.txt"
        "$BANNERTOOL" makebanner -i "$art/banner.png" -a "$art/banner.wav" -o "$stage/$t.bnr" > /dev/null
        "$BANNERTOOL" makesmdh -s "$title" -l "$description" -p "$author" -i "$art/icon.png" \
            -o "$stage/$t.cia.smdh" > /dev/null
        # shellcheck disable=SC2086
        "$MAKEROM" -f cia -o "$stage/$t.cia" -target t -exefslogo -elf "$build/$t" -rsf "$art/$t.rsf" \
            -icon "$stage/$t.cia.smdh" -banner "$stage/$t.bnr" $defs
        cp "$stage/$t.cia" "$s/"
    else
        cp "$build/$t.cia" "$s/"
    fi
    cp "$s/$t.cia" "$out/"
    (cd "$out" && sha256sum "$t.cia" > "$t.cia.sha256")
    found=$((found + 1))
done
[ "$found" -gt 0 ] || { echo "no 3DS programs in $build"; exit 1; }
cp "$port/docs/3DS.md" "$s/README.md"
cp "$port/NOTICE.md" "$s/NOTICE.md"
cp "$build/LICENSE.txt" "$s/LICENSE.txt"
cp -R "$build/licenses" "$s/licenses"
t=${SOURCE_DATE_EPOCH:-0}
(cd "$stage" && find "$name" -exec touch -h -d "@$t" {} + &&
    find "$name" | LC_ALL=C sort | TZ=UTC zip -X -9 -q -@ "$out/$name.zip")
(cd "$out" && sha256sum "$name.zip" > "$name.zip.sha256")
ls -l "$out/$name.zip"
