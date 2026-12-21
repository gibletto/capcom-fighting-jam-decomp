#!/bin/sh
# native_gate.sh BUILD OUT PROGRAM ROUTE VSYNCS: the native renderer against the exact one (NATIVE.md's gates), on
# one route. BUILD: a build of both (CFJ_RENDER_BOTH, the default on the PC and Linux); OUT: a new folder for the
# runs; PROGRAM: arcade, us, jp or eu; ROUTE: a file of the headless program's options (--data, --card, --frames,
# --press...); VSYNCS: the vsyncs whose states are compared, as --state-dump takes them (1500,2000,2550).
#   - the frame lists (--frame-list, port/tools/frame_list.py): the draws, their state and what they sample, less
#     the differences port/tools/native_frames_mask.txt accepts, each for its stated reason;
#   - the game's states (port/tools/state_diff.py by symbol, less port/tools/native_mask.txt's).
# Prints a line a check and exits 1 when one fails. NM: the nm to read the programs' symbols with (nm).
set -u
[ $# -eq 5 ] || { echo "usage: $0 BUILD OUT PROGRAM ROUTE VSYNCS" >&2; exit 2; }
build=$(cd "$1" && pwd)
out=$2
program=$3
route=$(cat "$4")
vsyncs=$5
tools=$(cd "$(dirname "$0")/../port/tools" && pwd)
exe=
[ -f "$build/cfj_headless_${program}.exe" ] && exe=.exe
# the programs' renderer is the build's CFJ_RENDER (native unless set), the other's named for it
native=$build/cfj_headless_${program}$exe
exact=$build/cfj_headless_${program}_exact$exe
if grep -q '^CFJ_RENDER:STRING=exact$' "$build/CMakeCache.txt" 2> /dev/null; then
    native=$build/cfj_headless_${program}_native$exe exact=$build/cfj_headless_${program}$exe
fi
mkdir -p "$out/exact" "$out/native"
fail=0
for side in exact native; do
    eval "prog=\$$side"
    # shellcheck disable=SC2086
    (cd "$out/$side" && "$prog" $route --frame-list frames.txt --log frames.log > /dev/null 2>&1)
    # shellcheck disable=SC2086
    (cd "$out/$side" && "$prog" $route --state-dump "$vsyncs" --log states.log > /dev/null 2>&1)
done
if python3 -I "$tools/frame_list.py" "$out/exact/frames.txt" "$out/native/frames.txt" \
    --mask "$tools/native_frames_mask.txt" > "$out/frames.txt"; then
    echo "frame list: $(head -1 "$out/frames.txt")"
else
    echo "frame list DIFFERS: $(head -2 "$out/frames.txt" | tr '\n' ' ') (see $out/frames.txt)"
    fail=1
fi
for v in $(echo "$vsyncs" | tr ',' ' '); do
    python3 -I "$tools/state_diff.py" "$out/exact/state_$v" "$out/native/state_$v" --exe "$exact" "$native" \
        --mask "$tools/native_mask.txt" > "$out/state_$v.txt"
    bad=$(grep 'words differ' "$out/state_$v.txt" | grep -v '^  ' | grep -v ': 0 words differ')
    if [ -z "$bad" ]; then
        echo "state $v: the same$(grep '^symbols only' "$out/state_$v.txt" | sed 's/^/; /')"
    else
        echo "state $v DIFFERS: $(echo "$bad" | tr '\n' ' ')(see $out/state_$v.txt)"
        fail=1
    fi
done
exit $fail
