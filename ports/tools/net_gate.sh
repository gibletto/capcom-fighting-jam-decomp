#!/bin/sh
# net_gate.sh: the netplay gate, one side at a time, for two programs on any two hosts (the MiSTer's ARM build
# against a PC's, a qemu ARM build against an x86 one): each side's session checked by its own count of desyncs, then
# the two sides' checksums compared frame by frame where both logged one.
#
#   net_gate.sh host OUT PROGRAM ROUTE [PORT]       hosts (PORT, 7101), the route's player 1
#   net_gate.sh join OUT PROGRAM ROUTE ADDR:PORT    joins, the route's player 2
#   net_gate.sh stress OUT PROGRAM ROUTE [FRAMES]   alone: each frame the last FRAMES (8) run again and compared
#   net_gate.sh plain OUT PROGRAM ROUTE             alone, no session: each vertical blank's checksum, and the
#                                                   listed bytes each 10th (parts.bin) for state_trace.py hostwords
#   net_gate.sh compare OUT_A OUT_B                 the two sides' checksums, on the frames both have (but the last 8)
#
# PROGRAM: a headless program (cfj_headless_us and so on); ROUTE: a file of its options (--data, --frames,
# --press...), paths as the program sees them; OUT: a folder for this side's log (side.log) and checksums
# (sums.txt). Both sides take the same route. The session compares the game's listed bytes each frame
# (CFJ_NET_SUMS=1), alike between two programs that lay the game out otherwise. NET_GATE_MODE:
# rollback (delay 0, 8 frames predicted: the default) or delay (delay-based, as the MiSTer plays without its fast
# state); NET_GATE_LAG: CFJ_NET_LAG's ms,jitter,loss for both sides (40,20,2), "" for none. Exit status: 0 when the
# side ran to its end with no desync (compare: when no frame differs), else 1. Run plain on two unlike hosts (an ARM
# build and an x86 one) before their sessions: a session can't start when they differ at its first frame.
set -u
usage() {
    sed -n '2,20p' "$0" >&2
    exit 2
}
[ $# -ge 3 ] || usage
what=$1
out=$2
mkdir -p "$out" || exit 2

# the side's run, its log checked: "N desyncs" with N 0, and no session over before its end
check() {
    log=$out/side.log
    n=$(sed -n 's/^netplay: \([0-9][0-9]*\) desyncs$/\1/p' "$log" | tail -n 1)
    if [ -z "$n" ]; then
        echo "$what: no desync count in $log (the session didn't run to its end)"
        grep -i 'netplay' "$log" | tail -n 3
        return 1
    fi
    grep -E '^netplay: (rollback|delay-based),|frames, [0-9]+ run again|^netplay: [0-9]+ desyncs' "$log"
    [ "$n" -eq 0 ] && echo "$what: passed" && return 0
    echo "$what: $n desyncs"
    return 1
}

case $what in
host | join | stress)
    [ $# -ge 4 ] || usage
    program=$3
    route=$(cat "$4") || exit 2
    export CFJ_NET_SUMS=1 CFJ_NET_LOG="$out/sums.txt"
    case $what in
    stress)
        export CFJ_NET_STRESS="${5:-8}"
        role=
        ;;
    *)
        export CFJ_NET_LAG="${NET_GATE_LAG-40,20,2}"
        if [ "${NET_GATE_MODE:-rollback}" = delay ]; then
            export CFJ_NET_MODE=delay
        else
            export CFJ_NET_DELAY=0 CFJ_NET_DELAY_FIXED=1
        fi
        [ -n "$CFJ_NET_LAG" ] || unset CFJ_NET_LAG
        if [ "$what" = host ]; then
            role="--host ${5:-7101}"
        else
            [ $# -ge 5 ] || usage
            role="--join $5"
        fi
        ;;
    esac
    # shellcheck disable=SC2086
    "$program" $route --no-sound $role > "$out/side.log" 2>&1
    rc=$?
    check || exit 1
    [ $rc -eq 0 ] || { echo "$what: the program ended with $rc"; exit 1; }
    ;;
plain)
    [ $# -ge 4 ] || usage
    route=$(cat "$4") || exit 2
    parts=$out/parts.bin
    command -v cygpath > /dev/null && parts=$(cygpath -m "$parts") # a Windows program's path, in Git Bash
    # shellcheck disable=SC2086
    CFJ_SUM_PARTS="10,$parts" "$3" $route --no-sound --check 1 > "$out/side.log" 2>&1
    rc=$?
    # the check lines' "game" sum, as a session logs its frames'
    sed -n 's/^vsync \([0-9][0-9]*\): .* game \([0-9A-F]*\)$/\1 \2/p' "$out/side.log" > "$out/sums.txt"
    [ $rc -eq 0 ] && [ -s "$out/sums.txt" ] || { echo "plain: the program ended with $rc"; exit 1; }
    echo "plain: $(wc -l < "$out/sums.txt") frames"
    ;;
compare)
    a=$2/sums.txt b=$3/sums.txt
    [ -f "$a" ] && [ -f "$b" ] || { echo "compare: no $a or $b"; exit 1; }
    # each frame's last checksum on each side (a frame run again logs again), the frames both have compared but a
    # session's last 8 (its end may leave them shown on a guess no correction came for)
    # (each 16th frame's, the health checks': a save ahead that a guess made wrong isn't always taken again)
    awk 'NR == FNR { if ($2 != "00000000" && $1 % 16 == 0) a[$1] = $2; if ($1 + 0 > la) la = $1 + 0; next }
         $2 != "00000000" && $1 % 16 == 0 { b[$1] = $2 }
         { if ($1 + 0 > lb) lb = $1 + 0 }
         END { last = (la < lb ? la : lb) - 8
               for (f in b) if ((f in a) && f + 0 <= last) {
                   n++; if (a[f] != b[f]) { d++; if (d <= 5) print "frame " f ": " a[f] " " b[f] } }
               print n + 0 " frames both logged (to " last "), " d + 0 " differ"; exit (d > 0 || n == 0) }' "$a" "$b"
    ;;
*)
    usage
    ;;
esac
