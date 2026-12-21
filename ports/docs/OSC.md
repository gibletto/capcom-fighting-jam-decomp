# OSC output: the fight's state

The PC and Linux programs can send what's happening in the fight over the network as
[OSC](https://opensoundcontrol.stanford.edu/) messages, for scoreboards, stage lights and visuals. It only reads
the game, so it changes nothing there, and it's off until it's told where to send.

## Turning it on

In `cfj.cfg`:

```
osc = scoreboard-pc:9000      # HOST or HOST:PORT (9000 if none); off by default
```

Or set `CFJ_OSC=HOST:PORT` in the environment. Once it starts, the log says `osc: sending to ...`. A test run
(`--frames`) sends nothing.

## The messages

It sends over UDP: one OSC bundle each frame something changes, and once a second otherwise, so a receiver that
starts late catches up. A bundle fits in one packet.

| Address                | Type | Meaning                                                  |
|------------------------|------|----------------------------------------------------------|
| `/cfj/frame`           | i    | the frames sent on since the start                       |
| `/cfj/mode`            | s    | the version: `arcade`, `us`, `jp` or `eu`                |
| `/cfj/active`          | i    | 1 while both fighters are in play                        |
| `/cfj/p1/health`       | f    | vitality / its maximum, 0 to 1                           |
| `/cfj/p1/vital`        | i    | vitality, as the game keeps it                           |
| `/cfj/p1/char`         | i    | the character, as the game numbers them (`include/player.h`) |
| `/cfj/p1/name`         | s    | its name (`Ryu`)                                         |
| `/cfj/p1/super`        | i    | the super gauge                                          |
| `/cfj/p1/stun`         | f    | stun / the stun that dizzies, 0 to 1                     |
| `/cfj/p1/rounds`       | i    | rounds won                                               |
| `/cfj/p1/ko`           | i    | 1 once beaten                                            |
| `/cfj/p1/active`       | i    | 1 while this fighter is in play                          |
| `/cfj/p2/...`          |      | the same for player 2                                    |
| `/cfj/time`            | i    | the clock                                                |
| `/cfj/round/no`        | i    | the round, from 0                                        |
| `/cfj/round/timeover`  | i    | 1 when the clock ran out                                 |
| `/cfj/round/winner`    | i    | the side that won the round, 0 or 1, or -1               |
| `/cfj/training`        | i    | 1 in training                                            |

The players and the round are only sent while `/cfj/active` is 1.

## How it reads the game

`port/game/host_fight.c` copies the values above out of the game's own data (`player_work`, `Sys`) after each
frame, in whichever version runs; `port/front/osc.c` sends them. On Linux it sends from a thread of its own, so the
game never waits on the network; a bundle the network can't take is dropped.
