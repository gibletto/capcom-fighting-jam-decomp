#!/bin/sh
# usage: tools/ninja_check.sh DIR [TARGET...]
# ninja in DIR, its output shown and kept in DIR/ninja.log, then the compiler's and the linker's warnings counted:
# a warning fails the build as a failed step does, so a release builds clean on every target. Only the steps this
# run makes are counted (a step built before shows nothing again): a fresh build counts them all.
dir=${1:?usage: ninja_check.sh DIR [TARGET...]}
shift
ninja -C "$dir" "$@" > "$dir/ninja.log" 2>&1
code=$?
# NINJA_CHECK_QUIET=1: the log only where something went wrong
if [ -z "${NINJA_CHECK_QUIET:-}" ]; then
    cat "$dir/ninja.log"
elif [ $code -ne 0 ]; then
    grep -E "FAILED|error:" "$dir/ninja.log" | head -10
fi
warnings=$(grep -c 'warning:' "$dir/ninja.log")
echo "$dir: ninja exit $code, $(grep -c FAILED "$dir/ninja.log") FAILED, $warnings warnings; $(grep "^\[" "$dir/ninja.log" | tail -1)"
[ "$warnings" = 0 ] || { echo "$dir: the warnings:"; grep 'warning:' "$dir/ninja.log" | head -20; }
[ $code -eq 0 ] && [ "$warnings" = 0 ]
