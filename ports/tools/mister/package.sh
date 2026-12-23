#!/bin/sh
# usage: tools/mister/package.sh VERSION BUILD OUTDIR   (Linux: tools/mister/build.sh runs it in its image)
# The MiSTer package: OUTDIR/cfj-mister-VERSION.tar.gz (files below /media/fat, with games/cfj/MANIFEST), and
# cfj_setup.sh beside it, which installs it, with their .sha256. BUILD: the MiSTer build (its cfj_mister_arcade,
# cfj_mister_us, cfj_mister_jp, cfj_mister_eu, cfj_verify, LICENSE.txt and licenses/); WRAPPER: MiSTer_CFJ
# (build-hps.sh's, build-mister-hps/MiSTer_CFJ). The release's signature (cfj_setup.sh --update checks it) is made
# afterwards, by the maintainer: docs/RELEASE.md.
set -eu
v=${1:?usage: package.sh VERSION BUILD OUTDIR} build=${2:?} out=${3:?}
port=$(cd "$(dirname "$0")/../.." && pwd)
build=$(cd "$build" && pwd)
wrapper=${WRAPPER:-$port/build-mister-hps/MiSTer_CFJ}
mkdir -p "$out"
out=$(cd "$out" && pwd)
# (the lobby pairs players of one version: a program without it would find nobody)
for m in arcade us jp eu; do
    grep -aqF "$v" "$build/cfj_mister_$m" || { echo "package.sh: cfj_mister_$m wasn't built as $v" >&2; exit 1; }
done
name=cfj-mister-$v
stage=$(mktemp -d)
s=$stage/$name
mkdir -p "$s/games/cfj/bin" "$s/games/cfj/licenses/MiSTer_CFJ/source" "$s/_Other" "$s/Scripts"
cp "$wrapper" "$s/MiSTer_CFJ"
cp "$build/cfj_mister_arcade" "$build/cfj_mister_us" "$build/cfj_mister_jp" "$build/cfj_mister_eu" "$build/cfj_verify" \
    "$s/games/cfj/bin/"
cp "$port/port/mister/cfj-pinedra.sh" "$s/games/cfj/cfj-pinedra"
cp "$port/docs/MISTER.md" "$s/games/cfj/README.md"
cp "$build/LICENSE.txt" "$s/games/cfj/licenses/LICENSE.txt"
cp "$port/NOTICE.md" "$s/games/cfj/licenses/NOTICE.md"
cp "$build"/licenses/* "$s/games/cfj/licenses/"
cp "$port/tools/mister/agpl/LICENSE" "$port/tools/mister/agpl/NOTICE.md" "$s/games/cfj/licenses/MiSTer_CFJ/"
cp "$port/tools/mister/agpl/wrapper/"* "$port/tools/mister/build-hps.sh" "$s/games/cfj/licenses/MiSTer_CFJ/source/"
cp "$port/tools/mister/cfj_setup.sh" "$port/tools/mister/cfj_update.sh" "$s/Scripts/"
# one setname for all (one MiSTer.ini section, one button map); the wrapper takes the version from the file's path
for m in Arcade:arcade US:us JP:jp EU:eu; do
    printf '%s\n' '<mistergamedescription>' '  <rbf>pinedra/config/Pinedra Collection</rbf>' \
        '  <setname same_dir="1">CFJ Pinedra</setname>' "  <file delay=\"0\" type=\"f\" index=\"0\" path=\"${m#*:}\"/>" \
        '</mistergamedescription>' > "$s/_Other/CFJ ${m%%:*} (Pinedra).mgl"
done
echo "$v" > "$s/games/cfj/VERSION"
find "$s" -type f -exec chmod 644 {} +
chmod 755 "$s/MiSTer_CFJ" "$s/games/cfj/bin/"* "$s/games/cfj/cfj-pinedra" "$s/Scripts/cfj_setup.sh" \
    "$s/Scripts/cfj_update.sh"
(cd "$s" && find . -type f ! -path ./games/cfj/MANIFEST | sed 's|^\./||' | LC_ALL=C sort |
    while IFS= read -r f; do sha256sum "$f"; done | sed 's/ \*/  /' > games/cfj/MANIFEST)
# every file with the commit's time (SOURCE_DATE_EPOCH), so one commit makes the same package
tar --sort=name --owner=0 --group=0 --numeric-owner --mode='u+rwX,go+rX,go-w' --mtime="@${SOURCE_DATE_EPOCH:-0}" \
    -C "$s" -cf "$stage/$name.tar" .
gzip -9n < "$stage/$name.tar" > "$out/$name.tar.gz"
cp "$port/tools/mister/cfj_setup.sh" "$out/cfj_setup.sh"
(cd "$out" && sha256sum "$name.tar.gz" cfj_setup.sh > "$name.sha256")
ls -l "$out/$name.tar.gz" "$out/cfj_setup.sh"
