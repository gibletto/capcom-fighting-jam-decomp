#!/bin/sh
# usage: tools/windows/package.sh VERSION BUILD OUTDIR   (MSYS2's shell, with zip; CFJ_ZIP: another one)
# The Windows package: OUTDIR/cfj-windows-VERSION.zip, cmake --install's folder (the launcher cfj.exe, the versions'
# programs, SDL3.dll, PLAYING.md, NETPLAY.md, NOTICE.md, LICENSE.txt and licenses/), and its .sha256. No cfj.cfg:
# the launcher makes it, so a release unpacked over a folder keeps a player's. Every file has the commit's time
# (SOURCE_DATE_EPOCH), so one commit makes the same zip.
set -eu
v=${1:?usage: package.sh VERSION BUILD OUTDIR} build=${2:?} out=${3:?}
mkdir -p "$out"
out=$(cd "$out" && pwd)
name=cfj-windows-$v
stage=$(mktemp -d)
cmake --install "$build" --prefix "$stage/$name" > /dev/null
# (the lobby pairs players of one version, and the update check compares it. CMake drops it from an old BUILD whose
# compiler moved: configure that one afresh)
for f in "$stage/$name"/cfj_*.exe; do
    grep -aqF "$v" "$f" || { echo "package.sh: $(basename "$f") wasn't built as $v" >&2; exit 1; }
done
t=${SOURCE_DATE_EPOCH:-0}
(cd "$stage" && find "$name" -exec touch -h -d "@$t" {} + &&
    find "$name" | LC_ALL=C sort | TZ=UTC "${CFJ_ZIP:-zip}" -X -9 -q -@ "$out/$name.zip")
(cd "$out" && sha256sum "$name.zip" > "$name.zip.sha256")
ls -l "$out/$name.zip"
