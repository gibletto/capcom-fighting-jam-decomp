#!/bin/sh
# usage: .github/pkg_check.sh DIR FOLDER...
# Before a release or nightly takes them: the packages in DIR, unpacked (the zips, the tar.gz and the AppImage's
# squashfs, with unzip, tar and unsquashfs), must not name any FOLDER, the build machines' own (the programs keep
# only short names of the trees they were built from: CMakeLists.txt's -ffile-prefix-map), and must hold no game
# data (a disc or DVD image, a MAME set, the game's programs, archives or saves).
set -eu
dir=${1:?usage: pkg_check.sh DIR FOLDER...}
shift
[ $# -gt 0 ] || { echo "usage: pkg_check.sh DIR FOLDER..."; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for f in "$dir"/*.zip "$dir"/*.tar.gz; do
    [ -f "$f" ] || continue
    d="$work/$(basename "$f")"
    mkdir -p "$d"
    case $f in *.zip) unzip -q "$f" -d "$d" ;; *) tar -xzf "$f" -C "$d" ;; esac
done
find "$work" -name '*.AppImage' | while IFS= read -r a; do
    # the squashfs after the AppImage's runtime: at its first "hsqs" that unsquashfs takes
    for o in $(grep -a -b -o hsqs "$a" | cut -d: -f1); do
        unsquashfs -q -o "$o" -d "$a.d" "$a" > /dev/null 2>&1 && break
        rm -rf "$a.d"
    done
    [ -d "$a.d" ] || { echo "$a: no squashfs"; exit 1; }
done
# what each holds, not the AppImage's compressed bytes
hits=$(for p in "$@"; do
    grep -r -a -l -F -- "$p" "$work" | grep -v '\.AppImage$' | while IFS= read -r f; do echo "  ${f#"$work"/} names $p"; done
done)
data=$(find "$work" -type f | grep -i -E '\.(iso|chd|cue|bin|img|zip|7z|afs|adx|sfd|elf|irx|ps2|ic[0-9]+)$|/(FJMLOAD|S[LC][UPE][SMC]_[0-9.]+)$' \
    | sed "s|^$work/|  game data? |")
echo "$(find "$work" -type f ! -name '*.AppImage' | wc -l) files in $(ls "$dir" | grep -c -E '\.(zip|tar\.gz)$') packages looked at"
[ -z "$hits$data" ] || { printf '%s\n%s\n' "$hits" "$data" | grep .; exit 1; }
