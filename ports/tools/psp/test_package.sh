#!/bin/sh
# usage: tools/psp/test_package.sh PROGRAM OUTDIR BUILD [NAME=BUILD[,OPTION...]]...   (in WSL, pspdev in /usr/local/pspdev)
# A real PSP's timed test runs of one program (us, jp, eu or arcade), from PSP builds (build-psp, or another folder
# built as it is with other settings; each log names its build's commit, build_id.h's: in WSL, where git can't read a
# worktree, build with CFJ_BUILD_ID=$(git.exe describe --always --dirty --abbrev=7) ninja): OUTDIR/PSP/GAME/CFJ/
# holds BUILD's, and OUTDIR/PSP/GAME/CFJ_NAME/ each other build's (another optimization of the game's C, say), or the
# same build's with options added to its args.txt after commas (SYNC=build-psp,--ge-sync); each program is titled as
# the test it is, with an args.txt and a cfj.cfg. The args.txt is a fixed route with --prof (the log kept in memory
# until the end), unpaced, ending by itself: the CPU at 222 MHz to the fight's middle, then at 333, so one run times
# the fight at both. Every folder's cfj.cfg names the one copy of the game's data, in CFJ: a disc's files in a folder
# CFJ/us (jp, eu), a tenth of its image's size, or the arcade's DVD image and card. OUTDIR/TEST-PSP.txt says what to
# do, in plain words.
set -eu
usage="usage: test_package.sh PROGRAM OUTDIR BUILD [NAME=BUILD[,OPTION...]]..."
program=${1:?$usage} out=${2:?$usage}
shift 2
[ $# -ge 1 ] || { echo "$usage" >&2; exit 2; }
export PATH=/usr/local/pspdev/bin:$PATH
port=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$out"
out=$(cd "$out" && pwd)
work=$(mktemp -d) # (each program's unpacked EBOOT; left for the system's cleaning of its temporary files)

case $program in
us) image=us key=us_data ;;
jp) image=jp key=jp_data ;;
eu) image=eu key=eu_data ;;
arcade) image=jam1-dvd0.iso key=arcade_data ;;
*) echo "$usage" >&2; exit 2 ;;
esac

# the route: menus, the select screen and a fight, 222 MHz to the fight's middle, then 333
disc_route() {
    r="--prof --frames 7200 --clock 222 --clock-at 4800:333"
    r="$r --press 150:left --press 170:$1 --press 900:start --press 960:start"
    for t in 1040 1120 1200 1280 1360 1440 1520 1600 1680 1760; do
        r="$r --press $t:$1"
    done
    echo "$r"
}
arcade_route() {
    r="--prof --frames 5400 --clock 222 --clock-at 3800:333"
    r="$r --press 600:select --press 620:select:4:2 --press 640:start --press 700:start:4:2"
    for t in 900 1000 1100 1200 1300; do
        r="$r --press $t:cross --press $((t + 40)):cross:4:2"
    done
    for t in 2000 2200 2400 2600 2800 3000 3200 3400 3600 3800 4000 4200 4400 4600 4800 5000; do
        r="$r --press $t:right:40 --press $((t + 50)):square --press $((t + 10)):left:40:2"
        r="$r --press $((t + 70)):triangle:4:2"
    done
    echo "$r"
}

first=1
for arg in "$@"; do
    if [ $first = 1 ]; then
        name= build=$arg folder=CFJ title="CFJ test" extra=
    else
        name=${arg%%=*} build=${arg#*=} folder=CFJ_$name title="CFJ test $name" extra=
        case $build in
        *,*) extra=$(echo "${build#*,}" | tr ',' ' ') build=${build%%,*} ;;
        esac
    fi
    first=0
    build=$(cd "$build" && pwd)
    g=$out/PSP/GAME/$folder
    mkdir -p "$g" "$work/$folder"
    # the program, its XMB title saying which test it is
    (cd "$work/$folder" && unpack-pbp "$build/psp_$program/EBOOT.PBP" > /dev/null &&
        mksfoex -d MEMSIZE=1 -s APP_VER=01.00 "$title" PARAM.SFO &&
        pack-pbp "$g/EBOOT.PBP" PARAM.SFO NULL NULL NULL NULL NULL DATA.PSP NULL > /dev/null)
    case $program in
    arcade) r=$(arcade_route) ;;
    jp) r=$(disc_route circle) ;;
    *) r=$(disc_route cross) ;;
    esac
    echo "$r${extra:+ $extra}" > "$g/args.txt"
    printf '%s = ms0:/PSP/GAME/CFJ/%s\n' "$key" "$image" > "$g/cfj.cfg"
    [ "$program" != arcade ] || printf 'arcade_card = ms0:/PSP/GAME/CFJ/fghtjam.zip\n' >> "$g/cfj.cfg"
done
cp "$port/tools/psp/TEST-PSP.txt" "$out/TEST-PSP.txt"
ls -l "$out"/PSP/GAME/*/EBOOT.PBP
