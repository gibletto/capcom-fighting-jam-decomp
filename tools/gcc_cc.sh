#!/bin/sh
# Run an ee-gcc (2.96, 2.9-ee-991111-01) on one C file (tools/gcc.py writes the command):
#   sh gcc_cc.sh TOOLCHAIN MEMCPY.so OUT.o SRC.c ASMDIR INCDIR... -- FLAGS...
# TOOLCHAIN may be COMPILER:ASSEMBLER, two toolchains: the driver and cc1 from the first, as from the second.
#
# The toolchain's 32-bit programs can't stat a file on a WSL mount of a Windows drive (its 64-bit inode numbers give
# EOVERFLOW), so they work on a copy in /tmp: the C file, its include folders and ASMDIR (the INCLUDE_ASM'd
# routines, in the old assembler's dialect). The driver finds cc1 and as through PATH: it looks for them only
# under the prefix it was built with.
T=${1%%:*}; A=${1#*:}; so=$2; out=$(realpath -m "$3"); src=$4; asm=$5; shift 5
w=$(mktemp -d)
mkdir "$w/src" "$w/asm"
cp "$src" "$w/src/"
n=0; incs=""
while [ $# -gt 0 ] && [ "$1" != "--" ]; do
    mkdir "$w/inc$n"
    cp -r "$1/." "$w/inc$n/"
    incs="$incs -I$w/inc$n"
    n=$((n + 1)); shift
done
shift
[ -d "$asm" ] && cp -r "$asm/." "$w/asm/"
# memcpy made memmove for the old assembler (tools/gcc_memcpy.c), built by tools/gcc.py before any compile
cp "$so" "$w/memcpy.so" || { rm -rf "$w"; exit 1; }
PATH="$(echo "$T"/lib/gcc-lib/ee/*):$A/ee/bin:/usr/bin:/bin"
export PATH
# the compiler's own as would come first: -B points the driver at the assembler's
[ "$A" != "$T" ] && set -- -B"$A/ee/bin/" "$@"
cd "$w/src" && LD_PRELOAD="$w/memcpy.so" "$T/bin/ee-gcc" $incs -Wa,-I"$w/asm" "$@" -c -o "$w/out.o" "$(basename "$src")"
r=$?
[ $r -eq 0 ] && cp "$w/out.o" "$out"
rm -rf "$w"
exit $r
