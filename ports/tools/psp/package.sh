#!/bin/sh
# usage: tools/psp/package.sh VERSION BUILD OUTDIR   (bash or sh, with zip)
# The PSP package from a PSP build (BUILD: build.sh's build-psp, its psp_PROGRAM/EBOOT.PBP, LICENSE.txt and
# licenses/): OUTDIR/cfj-psp-VERSION.zip, with PSP/GAME/cfj_PROGRAM/ to copy to the Memory Stick (each program's
# EBOOT.PBP, and a note in each folder saying which data goes there), docs/PSP.md as README.md, NOTICE.md,
# LICENSE.txt and licenses/, and its .sha256. Every file has the commit's time (SOURCE_DATE_EPOCH).
set -eu
v=${1:?usage: package.sh VERSION BUILD OUTDIR} build=${2:?} out=${3:?}
port=$(cd "$(dirname "$0")/../.." && pwd)
build=$(cd "$build" && pwd)
mkdir -p "$out"
out=$(cd "$out" && pwd)
name=cfj-psp-$v
stage=$(mktemp -d)
s=$stage/$name
found=0
for p in arcade us jp eu; do
    [ -f "$build/psp_$p/EBOOT.PBP" ] || continue
    g=$s/PSP/GAME/cfj_$p
    mkdir -p "$g"
    cp "$build/psp_$p/EBOOT.PBP" "$g/"
    case $p in
    arcade) : > "$g/PUT jam1-dvd0.iso AND fghtjam.zip HERE.txt" ;;
    us) : > "$g/PUT THE US DISC HERE AS cfe_us.iso.txt" ;;
    jp) : > "$g/PUT THE JAPANESE DISC HERE AS cfj_jp.iso.txt" ;;
    eu) : > "$g/PUT THE EUROPEAN DISC HERE AS cfj_eu.iso.txt" ;;
    esac
    found=$((found + 1))
done
[ "$found" -gt 0 ] || { echo "no PSP programs in $build"; exit 1; }
cp "$port/docs/PSP.md" "$s/README.md"
cp "$port/NOTICE.md" "$s/NOTICE.md"
cp "$build/LICENSE.txt" "$s/LICENSE.txt"
cp -R "$build/licenses" "$s/licenses"
t=${SOURCE_DATE_EPOCH:-0}
(cd "$stage" && find "$name" -exec touch -h -d "@$t" {} + &&
    find "$name" | LC_ALL=C sort | TZ=UTC zip -X -9 -q -@ "$out/$name.zip")
(cd "$out" && sha256sum "$name.zip" > "$name.zip.sha256")
ls -l "$out/$name.zip"
