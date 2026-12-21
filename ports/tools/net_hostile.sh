#!/bin/sh
# usage: tools/net_hostile.sh BUILD OUTDIR DISC ROUTE [FRAMES [RUN...]]   (Git Bash with Docker Desktop, or Linux)
# Netplay on a hostile network. BUILD: a 32-bit Linux build configured with -DCFJ_NET_SAN=ON (ASan and UBSan on
# port/net, GekkoNet and Monocypher) that has cfj_headless_us, e.g.
#     docker run --rm --platform linux/386 -v "$PWD/..:/wt" -w /wt/port cfj-linux-i386 setarch i686 sh -c \
#         "cmake -S . -B build-linux-san -G Ninja -DCFJ_DECOMP=/wt -DCFJ_NET_SAN=ON && ninja -C build-linux-san cfj_headless_us"
# DISC: the US disc's image; ROUTE: a file of the headless options both players play (their presses; its --data and
# --frames are replaced). Each run is a pair in one container (tools/linux's image) over 127.0.0.1, with
# port/net/test_net_hostile.c (also ASan and UBSan) at them:
#   direct   junk and floods at the host while it waits, then at both sides through the match
#   middle   the joining side joins a hostile peer, which joins the host and passes the packets on, sealed anew, with
#            drops, copies, stale and held-back ones, and on the wire repeated, cut, forged and oversized ones and
#            floods; junk at both sides too
#   delay    middle, delay-based
#   mutate   middle, with bytes changed inside the seal too
#   relay    the host through a hostile relay (CFJ_NET_RELAY), joined by its room code; the relay passes the packets
#            on and sends the host junk of its own; junk at the place and both sides too
# All but mutate pass when both sides play FRAMES (3000) with 0 desyncs and the same checksums, sending no more than
# 8 packets a frame, and no answer to the junk is larger than what it was sent; mutate when both sides end by
# themselves (no crash, no hang). Every run: no sanitizer report from the games or the attacker. RUN: some of them
# (default all). CFJ_NET_SOCK_THREAD=1 in the environment runs the games with the socket's calls on a thread of their
# own; rerun delay with it after changes to net_udp.c.
set -u
port=$(cd "$(dirname "$0")/.." && pwd)

if [ "${1:-}" = --inside ]; then
    # in the container: /port, /exe (BUILD), /data (DISC's folder), /w (OUTDIR/RUN); $2 RUN, $3 FRAMES, $4 the disc
    run=$2 frames=$3 disc=$4
    cd /w || exit 1
    for s in host join attack; do mkdir -p $s; done
    gcc -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -I/port/port/ext/monocypher \
        /port/port/net/test_net_hostile.c /port/port/ext/monocypher/monocypher.c -o attack/test_net_hostile || exit 1
    HOSTILE_GAME_ID=$(sed -n 's/.*CFJ_GAME_ID 0x\([0-9A-Fa-f]*\).*/\1/p' /exe/gen/game_id.h)
    export HOSTILE_GAME_ID
    route=$(sed -e "s|--data [^ ]*|--data /data/$disc|" -e "s|--frames [0-9]*||" /w/route.txt | tr -d '\r\n')
    export CFJ_NET_BIND=127.0.0.1 CFJ_NET_STUN=off CFJ_NET_LOG=sums.txt CFJ_MASH=2200,2200
    export ASAN_OPTIONS=detect_leaks=0:log_path=asan UBSAN_OPTIONS=print_stacktrace=1:log_path=ubsan
    limit=$((frames / 15 + 120))
    mode=
    [ "$run" = delay ] && mode=CFJ_NET_MODE=delay
    pids=
    attack() {
        (cd attack && exec ./test_net_hostile "$@" >> attack.log 2>&1) &
        pids="$pids $!"
    }
    relay=
    if [ "$run" = relay ]; then
        attack relay $limit 7320
        relay=CFJ_NET_RELAY=127.0.0.1:7320
    fi
    # shellcheck disable=SC2086
    (cd host && env $mode $relay timeout $limit /exe/cfj_headless_us $route --frames "$frames" --no-sound \
        --host 7300 > run.log 2>&1; echo $? > exit.txt) &
    hpid=$!
    sleep 1
    to=127.0.0.1:7300
    case $run in
    direct)
        attack spray $limit 127.0.0.1:7300 ;;
    middle | delay | mutate)
        level=1
        [ "$run" = mutate ] && level=2
        attack middle $limit 7310 127.0.0.1:7300 $level
        attack spray $limit 127.0.0.1:7300
        to=127.0.0.1:7310 ;;
    relay)
        attack spray $limit 127.0.0.1:7300 127.0.0.1:7321
        to=
        for i in $(seq 1 300); do
            to=$(sed -n 's/^netplay: this side.s code \([-0-9A-Z]*\) (the relay.s)$/\1/p' host/run.log 2> /dev/null)
            [ -n "$to" ] && break
            sleep 0.2
        done ;;
    esac
    # shellcheck disable=SC2086
    (cd join && env $mode timeout $limit /exe/cfj_headless_us $route --frames "$frames" --no-sound --join "$to" \
        > run.log 2>&1; echo $? > exit.txt) &
    jpid=$!
    # the joining side's port, once it has one, for junk at it too
    for i in $(seq 1 600); do
        case $run in
        direct) at=$(sed -n 's/^netplay: \(127\.0\.0\.1:[0-9]*\) joins$/\1/p' host/run.log 2> /dev/null) ;;
        relay) at=$(sed -n 's/^relay: the first sender is at \(.*\)$/\1/p' attack/attack.log 2> /dev/null) ;;
        *) at=$(sed -n 's/^middle: the joining side is at \(.*\)$/\1/p' attack/attack.log 2> /dev/null) ;;
        esac
        at=$(echo "$at" | head -n 1)
        [ -n "$at" ] && { attack spray $limit "$at"; break; }
        sleep 0.2
    done
    wait $hpid $jpid
    sleep 1
    # shellcheck disable=SC2086
    kill -TERM $pids 2> /dev/null
    wait
    exit 0
fi

build=${1:?usage: net_hostile.sh BUILD OUTDIR DISC ROUTE [FRAMES [RUN...]]}
out=${2:?usage: net_hostile.sh BUILD OUTDIR DISC ROUTE [FRAMES [RUN...]]}
disc=${3:?usage: net_hostile.sh BUILD OUTDIR DISC ROUTE [FRAMES [RUN...]]}
route=${4:?usage: net_hostile.sh BUILD OUTDIR DISC ROUTE [FRAMES [RUN...]]}
frames=${5:-3000}
[ $# -gt 5 ] && shift 5 || set -- direct middle delay mutate relay
host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }
mkdir -p "$out"
out=$(cd "$out" && pwd)
docker build --platform linux/386 -q -t cfj-linux-i386 "$(host "$port/tools/linux")" > /dev/null || exit 2
fails=0
for run in "$@"; do
    d=$out/$run
    mkdir -p "$d"
    for f in "$d"/*/asan* "$d"/*/ubsan* "$d"/*/exit.txt "$d"/*/run.log "$d"/*/sums.txt "$d"/*/*.log; do
        [ -f "$f" ] && : > "$f"
    done
    tr -d '\r' < "$route" > "$d/route.txt"
    start=$(date +%s)
    MSYS_NO_PATHCONV=1 docker run --rm --platform linux/386 -e CFJ_NET_SOCK_THREAD -v "$(host "$port"):/port:ro" \
        -v "$(host "$build"):/exe:ro" -v "$(host "$(dirname "$disc")"):/data:ro" -v "$(host "$d"):/w" \
        cfj-linux-i386 sh /port/tools/net_hostile.sh --inside "$run" "$frames" "$(basename "$disc")"
    took=$(( $(date +%s) - start ))
    he=$(cat "$d/host/exit.txt" 2> /dev/null) je=$(cat "$d/join/exit.txt" 2> /dev/null)
    val() { sed -n "$2" "$1" 2> /dev/null | tail -n 1; }
    hf=$(val "$d/host/run.log" 's/^netplay: \([0-9]*\) frames,.*/\1/p')
    jf=$(val "$d/join/run.log" 's/^netplay: \([0-9]*\) frames,.*/\1/p')
    hd=$(val "$d/host/run.log" 's/^netplay: \([0-9]*\) desyncs.*/\1/p')
    jd=$(val "$d/join/run.log" 's/^netplay: \([0-9]*\) desyncs.*/\1/p')
    hs=$(val "$d/host/run.log" 's/^netplay: ping .* \([0-9]*\) packets sent.*/\1/p')
    js=$(val "$d/join/run.log" 's/^netplay: ping .* \([0-9]*\) packets sent.*/\1/p')
    san=$(for f in "$d"/*/asan* "$d"/*/ubsan*; do [ -s "$f" ] && echo "$f"; done)
    # each frame's last checksum on each side, compared on the frames both have but the last 8
    sums() { awk '$2 != "00000000" { s[$1] = $2 } END { for (f in s) print f, s[f] }' "$1" 2> /dev/null | sort; }
    sums "$d/host/sums.txt" > "$d/host/last.txt"
    sums "$d/join/sums.txt" > "$d/join/last.txt"
    top=$(( ${hf:-0} < ${jf:-0} ? ${hf:-0} : ${jf:-0} ))
    both=$(join "$d/host/last.txt" "$d/join/last.txt" | awk -v t=$((top - 8)) '$1 + 0 <= t' | wc -l)
    differ=$(join "$d/host/last.txt" "$d/join/last.txt" | awk -v t=$((top - 8)) '$1 + 0 <= t && $2 != $3' | wc -l)
    more=$(grep -c "MORE BACK THAN SENT" "$d/attack/attack.log" 2> /dev/null)
    say="$run: $took s, exits $he $je, frames ${hf:-none} ${jf:-none}, desyncs ${hd:-?} ${jd:-?}, checksums $both"
    say="$say, $differ differ, packets sent ${hs:-?} ${js:-?}"
    ok=1
    [ -z "$san" ] && [ "${more:-0}" = 0 ] || ok=0
    if [ "$run" = mutate ]; then
        # each side ended by itself: its program's own exit (0, or 1 for a session that ended), not timeout's
        case "$he:$je" in [01]:[01]) ;; *) ok=0 ;; esac
    else
        # a side that ended as the other finished its frames (the other's leaving came first) did its own too
        for s in host join; do
            if [ "$(cat "$d/$s/exit.txt" 2> /dev/null)" = 1 ] &&
                grep -q "^netplay: over at vsync \($((frames - 3))\|$((frames - 2))\|$((frames - 1))\|$frames\): The other player left the game" "$d/$s/run.log"; then
                [ $s = host ] && he=0 || je=0
            fi
        done
        [ "$he" = 0 ] && [ "$je" = 0 ] && [ "${hd:-1}" = 0 ] && [ "${jd:-1}" = 0 ] && [ "$differ" = 0 ] &&
            [ "$both" -gt $((frames / 16 - 10)) ] && [ "${hf:-0}" -ge $((frames - 30)) ] &&
            [ "${jf:-0}" -ge $((frames - 30)) ] && [ "${hs:-0}" -le $((frames * 8)) ] &&
            [ "${js:-0}" -le $((frames * 8)) ] || ok=0
        if [ "$run" = middle ] || [ "$run" = delay ]; then
            grep -q "^middle: .* passed;" "$d/attack/attack.log" || ok=0
        fi
        if [ "$run" = relay ] && ! grep -q "^relay: .* opens, .* locks (sender [1-9]" "$d/attack/attack.log"; then
            ok=0
        fi
    fi
    if [ $ok = 1 ]; then
        echo "$say: pass"
    else
        echo "$say: FAIL"
        fails=$((fails + 1))
    fi
    [ -n "$san" ] && echo "  sanitizer reports: $san"
    grep -h "^\(middle\|spray\|relay\): [0-9]" "$d/attack/attack.log" 2> /dev/null | sed 's/^/  /'
    for s in host join; do
        grep -m 1 "^netplay: \(over at\|the states went apart\|frame [0-9]* differs\)" "$d/$s/run.log" 2> /dev/null |
            sed "s/^/  $s: /"
    done
done
[ $fails = 0 ] && echo "net hostile: all pass" || echo "net hostile: $fails FAIL"
exit $fails
