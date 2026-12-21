#!/bin/sh
# speed_gate.sh BUILD OUT PROGRAM ROUTE [WINDOW]...: the native renderer's host costs against the exact one's
# (NATIVE.md's speed gate). Each runs ROUTE with --gpu-null (a back end that draws nothing) and --gs-prof, and
# port/tools/gs_prof_sum.py prints each WINDOW's frame times and time columns side by side (WINDOW: NAME:LO-HI;
# by default select:1300-1800 fight:2050-2600, the US route's).
#   BUILD: a build of both renderers (CFJ_RENDER_BOTH); OUT: a new folder for the runs; PROGRAM: arcade, us, jp
#   or eu; ROUTE: a file of the headless program's options (--data, --frames, --press...), its paths as the
#   programs see them.
# The gate's numbers are the A9's: an ARM build (cmake/mister.cmake with -DCFJ_RENDER_BOTH=ON, the headless
# programs) run under qemu, in an image that has the cross libraries and python3, e.g.
#   docker run --rm -e QEMU_LD_PREFIX=/usr/arm-linux-gnueabihf -v WT:/wt -v DISC:/disc:ro -v OUT:/out \
#       IMAGE sh /wt/port/tools/speed_gate.sh /wt/port/build-mister /out/run us /out/route.txt
# Nothing else should run meanwhile: qemu's times follow the host's load. PYTHON: the python to run (python3).
set -u
[ $# -ge 4 ] || { echo "usage: $0 BUILD OUT PROGRAM ROUTE [NAME:LO-HI]..." >&2; exit 2; }
build=$(cd "$1" && pwd)
out=$2
program=$3
route=$(cat "$4")
shift 4
tools=$(cd "$(dirname "$0")/../port/tools" && pwd)
exe=
[ -f "$build/cfj_headless_${program}.exe" ] && exe=.exe
# the programs' renderer is the build's CFJ_RENDER (native unless set), the other's named for it
native=$build/cfj_headless_${program}$exe
exact=$build/cfj_headless_${program}_exact$exe
if grep -q '^CFJ_RENDER:STRING=exact$' "$build/CMakeCache.txt" 2> /dev/null; then
    native=$build/cfj_headless_${program}_native$exe exact=$build/cfj_headless_${program}$exe
fi
[ -f "$exact" ] && [ -f "$native" ] || { echo "$0: no $exact and $native (CFJ_RENDER_BOTH)" >&2; exit 2; }
mkdir -p "$out"
for side in exact native; do
    eval "prog=\$$side"
    # shellcheck disable=SC2086
    "$prog" $route --no-sound --gpu-null --gs-prof "$out/prof_$side.txt" --log "$out/$side.log" > /dev/null 2>&1 ||
        { echo "$0: the $side run failed (see $out/$side.log)" >&2; exit 1; }
done
windows=
for w in "$@"; do
    windows="$windows --window $w"
done
# shellcheck disable=SC2086
"${PYTHON:-python3}" -I "$tools/gs_prof_sum.py" "$out/prof_exact.txt" "$out/prof_native.txt" $windows |
    tee "$out/speed.txt"
