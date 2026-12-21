#!/bin/sh
# direct_gate.sh BUILD OUT PROGRAM ROUTE: gl1's shown frame buffers drawn straight into the window (the MiSTer's
# way, CFJ_GL1_DIRECT) against them drawn into textures and copied, on one route. Both run the windowed program,
# hidden, at the device's size, with the window's picture summed at each present (CFJ_GL1_SUMS); the direct run
# draws into a test window of its own, unflipped, the picture at its top (the PC's window isn't the device's).
#   - the pictures, by vsync: all the same, the re-shows and the frames drawn again included (listed);
#   - the game's sums (--check 50): the same.
# BUILD: a PC build; OUT: a new folder for the runs; PROGRAM: arcade, us, jp or eu; ROUTE: a file of the program's
# options (--data, --card, --frames, --press...). Prints a line a check and exits 1 when one fails.
set -u
[ $# -eq 4 ] || { echo "usage: $0 BUILD OUT PROGRAM ROUTE" >&2; exit 2; }
build=$(cd "$1" && pwd)
out=$2
prog=$build/cfj_$3.exe
[ -f "$prog" ] || prog=$build/cfj_$3
route=$(cat "$4")
mkdir -p "$out"
out=$(cd "$out" && pwd)
# shellcheck disable=SC2086
(cd "$out" && CFJ_GL1_SUMS=1 CFJ_GL1_DIRECT=0 "$prog" --hidden --renderer gl1 --no-sound --resolution 1 $route \
    --check 50 --log copied.log > copied.txt 2>&1)
# shellcheck disable=SC2086
(cd "$out" && CFJ_GL1_SUMS=1 CFJ_GL1_DIRECT=test CFJ_GL1_DIRECT_OY=0 "$prog" --hidden --renderer gl1 --no-sound \
    --resolution 1 $route --check 50 --log direct.log > direct.txt 2>&1)
fail=0
for side in copied direct; do
    grep -oE 'vsync [0-9]+: picture [0-9A-F]+' "$out/$side.log" | awk '!seen[$2]++ { print $2 + 0, $4 }' \
        | sort -k1,1 > "$out/$side.pictures"
    grep -oE 'vsync [0-9]+: state .* game [0-9A-F]+' "$out/$side.log" | awk '{ print $2 + 0, $NF }' > "$out/$side.games"
done
join "$out/copied.pictures" "$out/direct.pictures" > "$out/pictures"
n=$(wc -l < "$out/pictures")
differ=$(awk '$2 != $3 { print $1 }' "$out/pictures" | sort -n | tr '\n' ' ')
missing=$(($(wc -l < "$out/copied.pictures") - n))
if [ "$n" -gt 0 ] && [ -z "$differ" ]; then
    echo "pictures: the same at $n vsyncs ($missing presented by one run only)"
else
    echo "pictures DIFFER at $(echo "$differ" | wc -w) of $n vsyncs: $differ"
    fail=1
fi
grep -E 'drawn straight into the|holding another' "$out/direct.log" | sed 's/^gpu: /  /'
echo "  left up at: $(grep -oE 'vsync [0-9]+: picture [0-9A-F]+, left up' "$out/direct.log" | awk '{ print $2 + 0 }' \
    | tr '\n' ' ')"
echo "  drawn again at: $(grep -oE 'vsync [0-9]+: .*drawn again.*' "$out/direct.log" | awk '{ print $2 + 0 }' \
    | tr '\n' ' ')"
if [ -s "$out/copied.games" ] && cmp -s "$out/copied.games" "$out/direct.games"; then
    echo "game sums: the same ($(wc -l < "$out/copied.games") checks)"
else
    echo "game sums DIFFER (see $out/copied.games, $out/direct.games)"
    fail=1
fi
exit $fail
