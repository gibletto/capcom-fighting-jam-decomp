#!/bin/sh
# /media/fat/games/cfj/cfj-pinedra [--arcade | --us | --jp | --eu]: the game on the Pinedra GPU, as MiSTer_CFJ starts
# it on the core loaded as "CFJ Pinedra"; without a flag, cfj.cfg's version (the arcade unless it says us, jp or eu).
# Settings for the driver from env.txt beside it, NAME=value a line, read last so that it overrides any here and
# cfj.cfg's (the game sets the analog refresh, PND_SCAN_HZ, from cfj.cfg's rate when env.txt doesn't)
cd "$(dirname "$0")" || exit 1
# Pinedra Collection's "no start animation", as its own games take it
grep -qx 'splash=0' /media/fat/pinedra/settings/all.cfg 2>/dev/null && export PND_SPLASH=0
# no multisampling, as the PS2 drew
export PND_MSAA=0
# the driver one frame ahead, not its default: a frame shown a vblank or two sooner
export PND_FRAMES_AHEAD=1
# SDL's sound and timer threads on CPU1, off the game's CPU0
export PND_AUDIO_CORE=1
# 240p for this game, where Pinedra Collection keeps a game's own settings (settings/cfj.cfg's crt_240p=1; env.txt's
# PND_240P=1 does the same): drawn in 240 lines, which a 15 kHz CRT shows without interlace
tr -d '\r' 2>/dev/null < /media/fat/pinedra/settings/cfj.cfg | grep -qx 'crt_240p=1' && export PND_240P=1
# the ARM at 1000 MHz while the game runs (800 as the board starts; the clock before comes back at the end). An
# overclock that not every board takes: one that doesn't freezes, and PND_CPU_MHZ=800 in env.txt keeps it at 800
export PND_CPU_MHZ=1000
if [ -f env.txt ]; then
    set -a
    . ./env.txt
    set +a
fi
[ "$PND_240P" = 1 ] || unset PND_240P
export LD_LIBRARY_PATH=/media/fat/pinedra/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
case "$1" in
--arcade | --us | --jp | --eu) prog=${1#--}; shift ;;
*) prog=arcade
   for v in us jp eu; do
       grep -Eq "^[[:space:]]*version[[:space:]]*=[[:space:]]*$v([[:space:]#]|\$)" cfj.cfg 2> /dev/null && prog=$v
   done ;;
esac
exec bin/cfj_mister_$prog "$@"
