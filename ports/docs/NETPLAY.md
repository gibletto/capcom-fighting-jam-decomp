# Netplay

Two players, one on each computer, over the internet or a local network. Play uses rollback (GekkoNet). Each side
plays the game ahead on a guess at the other's input. When the real input arrives and differs, it goes back and
plays the frames again. Windows and Linux play each other.

## What both sides need

- The same release of the ports, and the same version of the game (arcade, US, Japanese or European).
- The same game data: the two sides compare theirs as they connect and stop if it differs.
- Each player plays as their own player 1: their keys or first pad. The host is player 1 in the game, the one
  who joins player 2.

Both games start as a new machine finds them: no memory card, no backup memory, and the same fixed clock. A
session's play is never saved.

## Hosting and joining

The host starts its version with `--host`, the other player with `--join`:

    cfj_us --host                 (UDP port 7000, or cfj.cfg's net_port)
    cfj_us --host 7100
    cfj_us --join 192.0.2.20:7000
    cfj_us --join XXXXXX-XXXXXX-XXXXXX
    cfj_us --join lan

The game starts once the two have found each other. Until then the window's title says what it is doing, and Esc
gives up.

- **On a local network**, join the host's address and port, or `lan` for the first host on the network that
  answers.
- **Over the internet**, the host's window title shows its room code once it has one (XXXXXX-XXXXXX-XXXXXX). The
  other player joins with the code, which carries the host's public address and a key. The key is new each time
  someone hosts, and a hello from the internet without it is refused.
- If the host's router doesn't let the other player in, either:
  - forward the host's UDP port on that router to the host's computer; or
  - give the host the joining side's code (its window title shows it while joining by code). The host then sets
    `net_peer = CODE` in `cfj.cfg` and hosts again, and both sides open the way to each other.

`cfj.cfg`'s `net_host = PORT` or `net_join = ADDRESS` start a session the same way at every start.

### Through a relay

A host whose router lets nothing in can host through a relay: a server that gives the host a port of its own and
passes packets between that port and the host. Set `net_relay = IP:PORT` (or `NAME:PORT`) in the host's `cfj.cfg`,
or `CFJ_NET_RELAY` in its environment for one run, and host as usual. The room code is then the relay's, and the
other player joins it as any code; neither player sees the other's address. These releases have the relay's
client only: the relay is a server someone runs for the players who use it. Its protocol is at the top of
`port/net/net_relay.h`.

### From the menu

F1's NETPLAY tab does the same without a command line. Each choice starts the game again, into the session:

- HOST: hosts on `net_port` (7000).
- JOIN LAN: joins the first host on this network.
- JOIN COPIED: joins the room code or IP:PORT copied to the clipboard (from a chat, say). It shows what it found,
  and is dim until there's one.

During a session the tab shows the other side, the ping and the delay, and LEAVE THE SESSION, which starts the
game again without one. The host's room code is there too; choose it to copy it. PLAY (`net_mode`) and DELAY
(`net_delay`) are the next session's.

## Settings

In `cfj.cfg`, the same on both sides or each side's own:

- `net_delay`: frames of input delay (F1's NETPLAY DELAY sets it too). The default is `auto`, chosen from the ping
  as the match starts. `auto_delay` leans to more delay and fewer rollbacks, `auto_rollback` to the reverse. A
  number from 0 to 10 fixes it. In rollback each side keeps its own.
- `net_delay_most`: the most `auto` picks (2, or 3 on a display of 120 Hz or more).
- `net_prediction`: how many frames a side plays ahead of the other's input (8).
- `net_saving`: `limited`, the default, saves the last frame with both sides' input known, and every fourth frame
  as it's played, which becomes the one to go back to if its inputs come as guessed. So nothing runs again only to
  save, and a correction goes back a few frames more than it must. `full` saves every frame, so a correction goes
  back only as far as the wrong guess. If either side asks for limited, both use it.
- `net_mode = delay`: delay-based play, with no rollback (F1's NETPLAY PLAY sets it too). Both sides then wait for
  each other's input every frame. It suits steady, short connections only.
- `net_port`: the host's port (7000), and the joining side's own (any, by default).
- `net_open = on`: the host takes a hello from the internet without the room code's key, for an address shared
  some other way.
- `net_relay`: the relay a host hosts through (above), `off` by default.
- `net_stun`: the STUN server that tells the host its public address for the room code, as `NAME:PORT`. The
  default is Google's public one (`stun.l.google.com:19302`). Any other STUN server works; `off` asks none, and
  then there is no room code (join by address).

## While playing

- Nothing pauses a session: P and F1 don't hold the game. F1's menu opens over it as the game goes on.
- If one side's game goes out of step with the other's, the match stops and says so.
- If the other side leaves or its input stops for too long, the match ends with the reason.
- The log (`cfj_us.log` and so on) ends each session with its numbers: frames, rollbacks, the ping, and any waits.
- At the end of a session, whichever side ended it, the game says how often the other side's input stalled (late
  0.1 s or more) and, when there were many, how often it paused briefly. A few are a network's; many, or long ones,
  are the marks of a lag switch.

## Safety

What the netplay does with what comes in from the network:

- **Strangers are kept out.** A hello from the internet must carry the room code's key, which is new each time
  someone hosts; without it the host refuses it, saying nothing more about itself. Only this network's hellos (a
  private address, or one on the host's own networks) need no key, and `net_open = on` lets any in.
- **The host can't be used to flood someone else.** It keeps nothing for a hello: it answers with a cookie that
  the joining side must bring back. Each answer is no larger than the packet it answers, and answers to one address,
  and in all, are limited to a few a second.
- **The game's packets are sealed.** The two sides agree keys by X25519, bound to the room code's key, and every
  packet after that is sealed with XChaCha20-Poly1305. A packet that doesn't open, or one already taken, is dropped
  without a word.
- **Only a player's buttons cross.** Each side sends its pad's sixteen buttons and nothing of the cabinet's (the
  test and service switches stay at home). Every setting the host sends is checked against its limits, and both
  sides compare their game data and build before the game starts.
- **Floods are bounded.** A side reads at most 256 packets between frames and drops any larger than 1400 bytes.
  A session whose other side goes silent ends by itself.
- **Every parser reads only what is there.** Each length is checked against what is left before a read, and a
  packet that is cut short, too long, or out of range is dropped.

What it can't do:

- The other player sees your address, and you theirs (a relay hides both from each other, but the relay sees both).
- Either player can leave, stall or lag a session; the counts at its end show the stalls.
- The room code's key is short enough to type: it keeps strangers out but is not a password. Someone on the path
  between the two players as they connect (or a relay) could find it from a hello and stand between them; a game's
  inputs are all there would be to see or change.
- Each side runs the whole game, so a player can read or change their own copy's memory. Two sides that differ
  stop at the next checksum.

## Testing

`tools/net_gate.sh` is the gate: one side at a time, on any two hosts (`host`, then `join` on the other), each side
checked by its own count of desyncs and then the two sides' checksums compared (`compare`). Its `stress` side runs
alone, going back each frame and comparing. Its `plain` side runs a route with no session: compare two hosts' plain
runs first, a PC's against an ARM build's (under qemu-user in the MiSTer toolchain's image, `QEMU_LD_PREFIX` set to
`/usr/arm-linux-gnueabihf`), because a byte that differs at the first frame stops every session between them, and
`state_trace.py hostwords` names it from the two `parts.bin`. The checksum covers the bytes the game carries from
one fight frame to the next, listed in `port/state/state_sum_table.c`, less words that hold host addresses: two
hosts in step have the same sum whatever their compilers and layouts. `port/tools/state_trace.py table` makes the
list from traces of fights (`CFJ_STATE_TRACE` builds, see `port/state/state_trace.c`), less words that differ
between hosts (`port/state/state_sum_host.txt`). Lag, loss and the like come from `CFJ_NET_*` switches, listed at
the top of `port/net/net_play.c`.

The session's report ends with the frames shown by how many frames were run again before each, the mean time of
such a frame, its most, and how many took longer than a frame. That is the measure of what rollback costs on a
host.

Two gates test the netplay against hostile input, both in Docker on one PC:

- `test_net_code` (a CMake target, built with `-DCFJ_NET_SAN=ON` for ASan and UBSan) tests the room codes and
  the STUN replies, then runs a fuzzer over both: `test_net_code [ROUNDS] [SEED]`.
- `tools/net_hostile.sh` plays sessions in one container between two headless programs built with
  `-DCFJ_NET_SAN=ON`, under attack from `port/net/test_net_hostile.c`: junk and floods at both sides, a hostile peer
  in the middle that drops, delays, copies, forges, cuts and repeats packets (and in its `mutate` run changes bytes
  inside the seal), and a hostile relay. A run passes with both sides playing to the end in step, at most 8 packets
  a frame, no answer larger than its question, and no sanitizer report; `mutate` passes when both sides end by
  themselves. Its header lists the runs.

Rollback's own tests are in `port/game/host_test.c`, switched on by the environment in any headless program:

- `CFJ_MISPREDICT=N`, from `CFJ_MISPREDICT_FROM=V`: every 2N frames, N frames are run on made-up pads and shown.
  Then the state before them is loaded, and N - 1 frames are run again on the route's pads, as a session does after
  a wrong guess.
- `CFJ_MASH=V[,V2]`: from vertical blank V on, player 1 presses buttons from a hash of the time. It is the same in
  every run, so a fight has things happening in it. With V2, player 2 does too from V2 on, on a hash of its own: in a
  session each side plays its own player, so both sides set the same value for a versus with both players pressing.
- `CFJ_TEST_FLIP=V[,I]`: in a session, at vertical blank V, one side flips a bit of a byte the checksum covers. The
  session must find the desync.
- `CFJ_MEMHASH=FILE`: a line for each frame shown. It holds the state's sums, the picture's, the GS's registers',
  VU1's data's, and the GS's memory's in 64 KB blocks.

A run with `CFJ_MISPREDICT` and one without, on the same route and both with `CFJ_MEMHASH`, should give the same
lines. `port/tools/memhash_cmp.py PLAIN TEST` compares them and names the parts that differ:

    CFJ_MASH=2100 CFJ_MEMHASH=plain.txt build/cfj_headless_us_native $ROUTE --frames 12000 --no-sound
    CFJ_MASH=2100 CFJ_MEMHASH=test.txt CFJ_MISPREDICT=8 CFJ_MISPREDICT_FROM=304 build/cfj_headless_us_native \
        $ROUTE --frames 12000 --no-sound
    python3 port/tools/memhash_cmp.py plain.txt test.txt

A state that leaves a renderer's part out (its memory, VU1) passes this only when the frames run again leave that
part as the first run did.
