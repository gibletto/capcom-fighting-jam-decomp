# Netplay

Play *Capcom Fighting Jam* against someone else on Windows, Linux or the MiSTer. This page has two parts:

- **[Playing](#playing)**: the online lobby, private lobbies, and playing with a code or on your own network.
- **[The details](#the-details)**: every setting, what keeps it safe, and how it's tested.

## Playing

Windows, Linux and the MiSTer all play each other.

**You both need the same release, and the same version of the game** (arcade, US, Japanese or European). If someone in
the lobby has another one, you'll see them but you can't play them. You also both need your own copy of the game's
data.

### Signing in

The online lobby is free. On a PC, press F1, go to **NETPLAY** and pick **PLAY ONLINE**. On the MiSTer, it's on the
same page of the game's menu, or on the OSD's Netplay page (F12).

<img src="https://github.com/gibletto/capcom-fighting-jam-decomp/releases/download/0.5.0/sign-in.png" width="560" alt="The sign-in screen, with a QR code and a code to type">

Scan the QR code with your phone, or open [decomp-lobby.com/link](https://decomp-lobby.com/link) and type the code.
Sign in there and pick a player name. You only do this once on each device.

Your sign-in is kept in `lobby.key` next to `cfj.cfg`. Treat it like a password: don't share that file, or a copy of
the folder with it in. Delete it to sign out.

### The public lobby

This is where you meet other players.

<img src="https://github.com/gibletto/capcom-fighting-jam-decomp/releases/download/0.5.0/lobby.png" width="560" alt="The lobby, with players hosting, idle, busy and playing, and a ping beside each">

- **Hosting:** they're waiting for someone. Pick them and choose **JOIN**.
- **Idle:** they're here but not hosting. You can still **CHALLENGE** them.
- **Busy:** they don't want challenges right now.
- **Playing:** they're in a match.

Nobody about? Pick **HOST A GAME** and go back to playing. The game tells you when someone wants to join.

The pings are guesses from where you both are: through the relay, then direct in brackets. Green is good, yellow is
playable, and red will feel laggy.

When someone wants to play, you decide:

<img src="https://github.com/gibletto/capcom-fighting-jam-decomp/releases/download/0.5.0/challenge.png" width="560" alt="YUNIDRAGON from North America wants to play: play, not now, ignore this session, ignore forever">

If you pick **NOT NOW**, they have to wait a bit before asking again. You can also ignore someone for this session or
forever, and undo it later from the list. Don't want challenges at all? Turn **CHALLENGES** off.

A match starts your game afresh, and so does its end: the game you had going isn't kept. After it, you're both back in
the lobby.

### Private lobbies

A private lobby is just for you and your friends. Nobody else can see it.

<img src="https://github.com/gibletto/capcom-fighting-jam-decomp/releases/download/0.5.0/private-lobby.png" width="560" alt="A private lobby with its six-letter code and the same code as a combo">

1. In the lobby, pick **PRIVATE LOBBY**, then **MAKE ONE**.
2. Give your friends the code. On a PC, Ctrl+C copies it.
3. They pick **PRIVATE LOBBY** too, then **ENTER A CODE**.

**No keyboard? Every code is also a combo.** Pick **ENTER A COMBO** and do the eight moves with your stick and
buttons.

<img src="https://github.com/gibletto/capcom-fighting-jam-decomp/releases/download/0.5.0/enter-combo.png" width="560" alt="Entering a friend's combo, with four of the eight moves done">

Up to 32 of you can be in there, and you stay in it between matches. It closes ten minutes after everyone has left, or
after two hours with no matches and nobody new.

### Relay or direct?

**CONNECTION** in the lobby is how your matches connect.

| | RELAY (the normal setting) | DIRECT |
|---|---|---|
| How it goes | through a relay server near you | straight from you to them |
| Your IP address | hidden from the other player | they can see it, and you can see theirs |
| Ping | a bit higher | as low as it gets |
| Routers | works when a router would block you | a router can get in the way |

The relay is [Cloudflare's](https://developers.cloudflare.com/realtime/turn/), with servers all over the world, so it
usually adds only a few ms. What the games send each other is encrypted, so the relay can't read it. If it doesn't work
for one of you, the game tries it once more, then goes over to the lobby's own relay by itself, which can be further
away. That can take around 20 seconds.

Direct is only used when you've **both** picked it, so only pick it with people you trust. If one of you is on RELAY,
you both get the relay. If the relay is ever down, the game asks you both before connecting directly.

When direct would be much better, you can pick **JOIN
DIRECT** or **CHALLENGE DIRECT** for that match alone. The other player then picks **PLAY DIRECT** or **PLAY BY RELAY**,
and it's only direct if they pick direct too.

### During a match

<img src="https://github.com/gibletto/capcom-fighting-jam-decomp/releases/download/0.5.0/match.png" width="560" alt="A match, with both players' names, pings, rollbacks and delays at the top">

At the top you see, for each player:

- their name and the ping
- **R**: how many frames rollback just had to correct
- **D**: their input delay, in frames

**SHOW STATS** on the NETPLAY page shows more, less or nothing. Nothing pauses a match: the menu opens over it as the
game goes on.

To leave, pick **LEAVE THE SESSION** on the NETPLAY page. On the MiSTer, it's **Leave** on the OSD's Netplay page.

### Match results and your privacy

Finished games from the public lobby are listed on [decomp-lobby.com](https://decomp-lobby.com/games?game=cfj), with
stats for the fighters. Games from a private lobby aren't listed there. Both sides send a game's numbers when it's
played to its end (the fighters, the rounds, how each ended, the time and life left, the longest combos), and they're
kept only when the two agree. A game left halfway isn't sent.

What the server keeps about you is in its [privacy page](https://decomp-lobby.com/privacy). The game only contacts it
once you open the lobby.

### Playing without the lobby

You don't need to sign in for any of these. They're on the same **NETPLAY** page:

- **On your own network:** one of you picks **HOST**, and the other picks **JOIN LAN**.
- **Over the internet:** the host sends the code on their screen to the other player, who copies it and picks **JOIN
  COPIED** (on the MiSTer, **Join with a code** on the OSD's Netplay page).

You can see each other's IP address this way, and the code carries the host's. Only play with people you trust, and
keep the code off your stream.

### Which settings?

Leave **MODE** on ROLLBACK and **INPUT DELAY** on AUTO. That suits most matches, near or far.

Playing someone a long way off, and the characters jump about? Try more delay. It feels a little heavier, but there's
less jumping. In rollback your input delay is your own, so you can each pick what suits you.

### If something goes wrong

Open an [issue](https://github.com/gibletto/capcom-fighting-jam-decomp/issues) and attach the log: `cfj_arcade.log`,
`cfj_us.log`, `cfj_jp.log` or `cfj_eu.log` next to the game, or the ones in `games/cfj/logs` on the MiSTer. If the
match stopped because the two games went out of step, please send `desync.pads` and `desync.parts` from **both** sides
too. Never attach `lobby.key`.

## The details

Play uses rollback ([GekkoNet](https://github.com/HeatXD/GekkoNet)). Each side plays the game ahead on a guess at the
other's input. When the real input arrives and differs, it goes back and plays the frames again.

- The two sides compare their game data as they connect and stop if it differs.
- Each player plays as their own player 1: their keys or first pad. The host is player 1 in the game, the one who
  joins player 2.
- Both games start as a new machine finds them: no memory card, no backup memory, and the same fixed clock. A
  session's play is never saved.

### Hosting and joining without the lobby

F1's NETPLAY tab (the game's menu on the MiSTer) has:

- HOST: hosts on `net_port` (7000), and shows your code while it waits.
- JOIN LAN: joins the first host on this network.
- JOIN COPIED (Windows and Linux): joins the room code or IP:PORT copied to the clipboard (from a chat, say). It
  shows what it found, and is dim until there's one.

During a session the tab on Windows and Linux shows the other side, the ping and the delay, the host's room code
(choose it to copy it), and LEAVE THE SESSION. On the MiSTer, leave from the OSD's Netplay page. PLAY (`net_mode`)
and DELAY (`net_delay`) are the next session's. SHOW STATS (`net_stats`) sets what a match shows at the top of the
picture: the names, the ping, the frames rolled back (R) and the input delay (D).

The same from the command line:

    cfj_us --host                 (UDP port 7000, or cfj.cfg's net_port)
    cfj_us --host 7100
    cfj_us --join 192.0.2.20:7000
    cfj_us --join XXXXXX-XXXXXX-XXXXXX
    cfj_us --join lan

The game starts once the two have found each other. Until then the screen says what it is doing, and Esc gives up.

- **On a local network**, join the host's address and port, or `lan` for the first host on the network that
  answers.
- **Over the internet**, the host's screen shows its room code once it has one (XXXXXX-XXXXXX-XXXXXX). The
  other player joins with the code, which carries the host's public address and a key. The key is new each time
  someone hosts, and a hello from the internet without it is refused.
- If the host's router doesn't let the other player in, either:
  - forward the host's UDP port on that router to the host's computer; or
  - give the host the joining side's code (its screen shows it while joining by code). The host enters it under
    THEIR CODE while it waits (or sets `net_peer = CODE` in `cfj.cfg`), and both sides open the way to each other.

`cfj.cfg`'s `net_host = PORT` or `net_join = ADDRESS` start a session the same way at every start.

#### Through a relay of your own

A host whose router lets nothing in can host through a relay: a server that gives the host a port of its own and
passes packets between that port and the host. Set `net_relay = IP:PORT` (or `NAME:PORT`) in the host's `cfj.cfg`,
or `CFJ_NET_RELAY` in its environment for one run, and host as usual. The room code is then the relay's, and the
other player joins it as any code; neither player sees the other's address. These releases have the relay's
client only: the relay is a server someone runs for the players who use it. Its protocol is at the top of
`port/net/net_relay.h`.

### Settings

In `cfj.cfg`, the same on both sides or each side's own:

- `net_delay`: frames of input delay (NETPLAY's DELAY sets it too). The default is `auto`, chosen from the ping
  as the match starts. `auto_delay` leans to more delay and fewer rollbacks, `auto_rollback` to the reverse. A
  number from 0 to 10 fixes it. In rollback each side keeps its own.
- `net_delay_most`: the most `auto` picks (2, or 3 on a display of 120 Hz or more).
- `net_prediction`: how many frames a side plays ahead of the other's input (8).
- `net_saving`: `limited`, the default, saves the last frame with both sides' input known, and every fourth frame
  as it's played, which becomes the one to go back to if its inputs come as guessed. So nothing runs again only to
  save, and a correction goes back a few frames more than it must. `full` saves every frame, so a correction goes
  back only as far as the wrong guess. If either side asks for limited, both use it.
- `net_mode = delay`: Delay, with no rollback (NETPLAY's PLAY sets it too). Both sides then wait for
  each other's input every frame. It suits steady, short connections only.
- `net_port`: the host's port (7000), and the joining side's own (any, by default).
- `net_lobby`, `net_challenges`, `net_direct`: the lobby's server, whether idle players there may challenge you, and
  its CONNECTION (`on` is DIRECT).
- `net_stats`: what a match shows at the top of the picture: `off`, `names`, `ping` (names and ping) or `all`.
- `net_open = on`: the host takes a hello from the internet without the room code's key, for an address shared
  some other way.
- `net_relay`: the relay a host hosts through (above), `off` by default.
- `net_stun`: the STUN server that tells the host its public address for the room code, as `NAME:PORT`. The
  default is Google's public one (`stun.l.google.com:19302`). Any other STUN server works; `off` asks none, and
  then there is no room code (join by address).

### While playing

- Nothing pauses a session: P and F1 don't hold the game. F1's menu opens over it as the game goes on.
- If one side's game goes out of step with the other's, the match stops and says so. Each side then writes
  `desync.pads` (both players' buttons) and `desync.parts` (the game's last checked numbers) beside its settings:
  please send both sides' with a report. A test run plays the match again with `CFJ_PADS=desync.pads`.
- If the other side leaves or its input stops for too long, the match ends with the reason.
- The log (`cfj_us.log` and so on) ends each session with its numbers: frames, rollbacks, the ping, and any waits.
- At the end of a session, whichever side ended it, the game says how often the other side's input stalled (late
  0.1 s or more) and, when there were many, how often it paused briefly. A few are a network's; many, or long ones,
  are the marks of a lag switch.

### Safety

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

- Without a relay, the other player sees your address, and you theirs. A relay (the lobby's, or a host's own) hides
  each from the other, but the relay sees both. The lobby's relays only pass the sealed packets
  on, but its server also passes the two sides' codes, so you trust it as you would the host's own relay.
- Either player can leave, stall or lag a session; the counts at its end show the stalls.
- The room code's key is short enough to type: it keeps strangers out but is not a password. Someone on the path
  between the two players as they connect (or a relay) could find it from a hello and stand between them; a game's
  inputs are all there would be to see or change.
- Each side runs the whole game, so a player can read or change their own copy's memory. Two sides that differ
  stop at the next checksum.

### Testing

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

`test_net_turn` (a CMake target) checks the TURN client's hashes, and measures the ping through a TURN server when it's
given one. `CFJ_LOGIN_MS=12000` has a lobby match change its TURN login every 12 seconds instead of ten minutes.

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
