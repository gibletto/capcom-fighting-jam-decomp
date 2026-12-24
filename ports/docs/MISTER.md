# Capcom Fighting Jam on the MiSTer

This runs the arcade game and the three PlayStation 2 versions (the US one, Capcom Fighting Evolution, and the
Japanese and European ones, all at 60 Hz) on the MiSTer's ARM CPU, with the Pinedra GPU core drawing the picture.
Install Pinedra GPU first (release 20261207 or later). It isn't part of this package, and you don't need any other
core.

- Pinedra GPU: [download and install it](https://www.patreon.com/pinedragpu/posts/pinedra-gpu-for-175129847) as its
  author describes on [Patreon](https://www.patreon.com/pinedragpu).

Fights run at full speed, with time to spare (Speed, below). The only frames held on screen come as a round
starts and loads. Where a frame is dropped, the sound can break up with it. The slow frames when a fight or
a screen loads mostly come in silence, and the sound is buffered more deeply through silence to cover them.

## Installing

Copy `cfj-mister-VERSION.tar.gz` and `cfj_setup.sh` into `/media/fat/Scripts`, then run `cfj_setup` from the
MiSTer's Scripts menu. It tells you which Pinedra it found, puts the game's files in place, adds a section to
MiSTer.ini if it isn't there yet (below) and tells you which game data it found. It shows the version installed and
where newer releases are. If the game is running (an install over the network), it loads MiSTer's menu first, which
ends it.

- `cfj_update` (in the Scripts menu once it's installed) asks GitHub for the newest release and, when it's newer
  than yours, downloads it into `games/cfj/.update` over HTTPS, checks that it's signed with the project's release
  key (`games/cfj/bin/cfj_verify`) and installs it. A download that isn't signed with that key is never installed.
  Every release, from the first public one, is signed.
  The MiSTer needs the network, and the right date for GitHub's certificate (MiSTer sets it from the network).
  `cfj_setup.sh --update --force` installs the newest release even when it's yours already, or older.
- Every package is checked before anything is written: it may only hold the files listed below, never your
  settings, saves, logs or game data, and anything else in it refuses the whole package.
- Run `cfj_setup` again to update from a newer package you copied there, and after you update Pinedra.
- `cfj_setup.sh --uninstall` removes everything except your game data, saves and settings.

Apart from MiSTer.ini, it only writes these:

    /media/fat/MiSTer_CFJ                       the MiSTer main that starts the game on Pinedra's core
    /media/fat/_Other/CFJ Arcade (Pinedra).mgl  the menu entries
    /media/fat/_Other/CFJ US (Pinedra).mgl
    /media/fat/_Other/CFJ JP (Pinedra).mgl
    /media/fat/_Other/CFJ EU (Pinedra).mgl
    /media/fat/Scripts/cfj_setup.sh
    /media/fat/Scripts/cfj_update.sh
    /media/fat/games/cfj/                       the game (cfj-pinedra, bin/), this README, licenses/, logs/

## MiSTer.ini

The setup script adds these two lines at the end of `/media/fat/MiSTer.ini` when it doesn't have them, after keeping
a copy of the file beside it as `MiSTer.ini.cfj-DATE-TIME`:

    [CFJ Pinedra]
    main=MiSTer_CFJ

They tell the MiSTer to run `MiSTer_CFJ` instead of its usual main program when you pick one of the game's menu
entries, and only then: every other core keeps the usual one. Settings of MiSTer's for the game alone (such as
`vsync_adjust`, below) go under them. `cfj_setup.sh --uninstall` takes the section out again, with what you put
under it, after another copy.

## The game's data

No game data comes with it. You need one or more of these, in `games/cfj` on the SD card:

| version | menu entry | data |
|---|---|---|
| arcade | CFJ Arcade (Pinedra) | `games/cfj/arcade/`: MAME's `jam1-dvd0.chd` (the DVD), or an image of it (`.iso`), and MAME's `fghtjam.zip` (the security card) |
| US | CFJ US (Pinedra) | `games/cfj/us/`: your US disc (SLUS-20950) |
| Japanese | CFJ JP (Pinedra) | `games/cfj/jp/`: your Japanese disc (SLPM-65794) |
| European | CFJ EU (Pinedra) | `games/cfj/eu/`: your European disc (SLES-52854) |

A disc is an image, `.iso`, `.bin` or `.img`, or the disc's files copied into the folder (from the disc, or from
its image opened with 7-Zip). To keep them somewhere else, set `arcade_data`, `arcade_card`, `us_data`, `jp_data`
or `eu_data` in `games/cfj/cfj.cfg` (a path from `games/cfj`, or one from `/`). If the data is missing, the game says so and goes back to the menu, and
`games/cfj/logs/last-run.log` has the details.

## Controls

Set the buttons once in the OSD (System, Define joystick buttons), like for any core. It asks for a PlayStation 2
pad's buttons in order: Cross, Circle, Square, Triangle, L1, R1, L2, R2, Select, Start, L3, R3, then Menu, which
opens the game's menu (below). A pad you haven't set up yet has B as Cross, A as Circle, Y as Square, X as
Triangle, L and R as L1 and R1, and Select and Start.

On the arcade the pad's buttons are the cabinet's: Square, Triangle and R1 the light, medium and heavy punch, Cross,
Circle and R2 the kicks, Select a coin. The game's menu (CONTROLS) shows each one by its arcade name and can move
them. The first pad is player 1's, the second player 2's.

## The game's menu

Open it with the Menu button, or with **Game menu** at the end of the OSD's page (F12 or your pad's OSD button). The
game waits while it's open. Up and down choose, left and right change, L1 and R1 turn the page, Cross selects, Circle
goes back, and Menu closes it.

- CONTROLS: each player's buttons for each of the game's controls. Cross on a line sets it and those below it in
  turn (hold Select to skip one, Start to finish), Triangle puts a line back to its default.
- SETTINGS: LANGUAGE, TEST MENU (on the arcade: its own test program), RESTART THE GAME and EXIT THE GAME.
- DISPLAY: FILTER, smooth (linear) or sharp pixels (nearest).
- SOUND: SOUND (from the next start), STEREO (always stereo, even where the game is set to mono, as the arcade is
  from the factory) and VOLUME.

The menu and the lobby are in English or Japanese: Square changes the language, on any page. It's kept in `cfj.cfg`
(`menu_language`: `en` or `ja`). The OSD's own page stays in English.

## The OSD's lines

The game adds these at the end of the OSD's page (F12 or your pad's OSD button):

- **Pause** holds the game, with PAUSED over its picture and the sound off, until you pick **Resume** on the same
  line.
- **Game menu** opens the game's menu (above).
- **Game settings**: the volume, always stereo and the filter, which change at once, then those marked `*`, which
  take effect at the next start: the sound, the rate, vsync, VRR (variable refresh), crop and the log (Settings and
  The picture, below). Left and right change a line. A changed `*` line shows "(new)" until **Restart to take the
  changes** at the bottom starts the game again with them. They're kept in `cfj.cfg`.
- **Netplay**, below.
- **Restart the game** starts just the game again, not the MiSTer. In a netplay session it leaves the session.

Pause and the game's menu aren't there in a netplay session: the other player's game goes on.

## Netplay

Two players over a network, against another MiSTer or a PC running the same release and the same version of the
game (US, JP, EU or arcade). On the OSD's **Netplay** page:

- **Play online:** the online lobby, over the game: the players there now, and who is hosting. The first time it
  shows a code and a web address to sign in with, on a phone or a computer. `NETPLAY.md` describes the lobby.
- **Host a game:** the game starts again and waits for the other player. The page, and a message on the screen,
  show a code for the other player.
- **Join on this network:** joins a game hosted on your own network.
- **Join with a code:** the host's code, a character at a time: up and down change it, left and right move along,
  Select joins.
- **Join ADDRESS** shows when `cfj.cfg` has `net_join = ADDRESS:PORT` (another machine's address), and joins it.
- **Input delay:** auto (set from the ping as the match starts) or 1 to 6 frames.
- **Leave** ends the session, or stops waiting. After a match from the lobby you are back in the lobby.

The game's own menu has a NETPLAY page too, with PLAY ONLINE, HOST and JOIN LAN, how the next session plays (PLAY,
rollback or delay-based, and DELAY) and what a match shows at the top of the picture (SHOW STATS). The two set the
same things: use either. Joining with a code is on the OSD only.

Both sides start a fresh game, as a new console finds it: your saves aren't read or written in a session, and your
own game comes back when it ends. Play uses rollback: when the other player's buttons come late, the game guesses
them and, if it guessed wrong, runs the frames since again within the next one. With auto delay, a long ping gets
a little more delay so that a correction never runs more than three frames again. `net_mode = delay` in `cfj.cfg`
plays delay-based instead: each frame waits for the other player's buttons, which suits steady, short connections
only; keep the delay at auto then, or raise it if the game stutters. A host on the internet may need its
router to pass UDP port 7000 (`net_port` in `cfj.cfg`) on to the MiSTer. The connection is encrypted, and over the
internet only someone with your code can join.

Rollback is exact: both games stay the same frame for frame. On the MiSTer its corrections still drop pictures now
and then; that's being worked on.

## Settings

Everything the menu sets is kept in `games/cfj/cfj.cfg`, which the game writes on its first start with every
setting commented out and a note on each. To change one by hand, remove the `#` at the start of its line and set
the value. The game's own settings (difficulty and the rest) are in its options or the arcade's test program, and
are saved with the game: the memory card (`cfj_memcard1.ps2`, one for the three PlayStation 2 versions, as a
PlayStation 2's card holds each one's save apart) and the arcade's backup memory (`cfj_backup.bin`).

`log = off` writes no logs (the files in `games/cfj/logs`) and leaves the old ones as they are; the saves and
settings are still saved. Turn it back on before you report a problem. The picture's settings, `rate`, `vsync`,
`vrr` and `crop`, are below.

## The picture

The game draws 640 by 448, as on the PlayStation 2, and shows it one to one in the middle of a 640 by 480 screen,
with 16 black lines above and below, as a 4:3 TV showed it. At 15 kHz the analog output sends it as 480 lines
interlaced, the PlayStation 2's own picture. On HDMI the MiSTer scales the 640 by 480 to its video mode.

The analog video settings are yours, as for Pinedra's other games: Pinedra Collection's Settings, Display has the
analog output (31 or 15 kHz), the 15 kHz lines (automatic, which keeps the game's 480 lines interlaced; interlaced;
or progressive, 240 lines that leave out every second one) and the flicker filter for interlace (off, light or
full). The Video page of MiSTer's menu (F12) while the game runs has the picture's position and the CRT's visible
area, which shows the picture smaller, saved for "CFJ Pinedra" apart from the other cores. For a 15 kHz CRT the game
can also be drawn in 240 lines without interlace, no flicker but only every second line: `crt_240p=1` in
`pinedra/settings/cfj.cfg`, where Pinedra Collection keeps a game's own settings, or `PND_240P=1` in `env.txt`.

`crop = 24` in `cfj.cfg` cuts that many lines (up to 112) off the picture's top and bottom, and the 16 black lines
with them, so the rest fills more of an HDMI screen. It applies from the next start, and the game's menu is cut the
same way. Leave it off on a CRT, where it stretches the picture taller instead.

### Speed

The game runs at 59.94 frames a second, the PlayStation 2's own rate for these versions, and the analog output
refreshes at the same rate, so no frame is repeated or dropped. To change it, set `rate` in `cfj.cfg`, any rate from
57 to 61; the sound keeps up, its pitch with the speed.

A frame has 16.7 ms. The game's own work takes about 3.9 ms of it in a fight and 2.9 ms on the character select, at the
ARM's default 1000 MHz with the sound on (measured on the arcade version). Netplay adds the frames it runs again:
about 7.2 ms a frame against a PC at 127 ms ping, where 2 frames in 1,179 came late.

The game waits for the screen before each frame (vsync). HDMI follows the game's rate only with `vsync_adjust=1` or
`vsync_adjust=2` in MiSTer.ini's `[CFJ Pinedra]` section (MiSTer's own setting: see its documentation); without that,
HDMI runs at 60 Hz, and the game, waiting for it even with no cable plugged in, runs at 60 too, so a CRT on the
analog output sees a frame repeated now and then. To fix that, pick one:

- `vsync_adjust=1` (or `2`) under `[CFJ Pinedra]` in MiSTer.ini: HDMI follows the game
- `vsync = off` in `cfj.cfg`: the game keeps its own time at its rate
- `vrr = on` in `cfj.cfg`, for a TV with variable refresh (FreeSync) on HDMI: each frame shown as soon as it's ready

A frame the game takes too long over (a busy scene) is shown a refresh late. With `catch_up = on`, the default,
the game makes it up at the next refresh, running one frame without drawing it, so the game and its sound keep
their speed and only that picture is held. A frame late by more than two refreshes (a load) isn't made up.
`catch_up = off` lets the game slow down there instead. Netplay never makes frames up: the session keeps the pace
of both sides, and extra frames would only put this side ahead and deepen its corrections.

`games/cfj/env.txt`, `NAME=value` a line, sets Pinedra's own options for this game, over `cfj.cfg`'s:

- `PND_240P=1`: for a 15 kHz CRT, draw the game in 240 lines without interlace
- `PND_SAFE=90`: the CRT's visible area for this game, 50 to 99 percent, in place of the Video page's
- `PND_CPU_MHZ=800`: run the ARM at its usual 800 MHz. The game runs it at 1000 MHz by default, an overclock that
  not every board takes. If the MiSTer freezes when the game starts, yours doesn't: turn the MiSTer off and on, and
  add this line.

## Lurches and dropped frames

The game needs nearly all of one of the ARM's two cores. Anything else that takes that core at the wrong moment
makes it miss frames: a short hitch, or a lurch when it lasts. Causes known on the MiSTer:

- Hybrid Ports
- older versions of Zaparoo and of Pinedra: update them
- some Bluetooth pads, keyboards and adapters: a wired pad, or the pad's own USB receiver, avoids it

`games/cfj/logs/last-run.log` lists, at the start, the input devices, the USB devices and the programs running
(names and ids only, no addresses), and for each burst of late frames a `late:` line with what else ran then. If you
see lurches, a report with that file helps.

## When something goes wrong

The game's log of its last start is `games/cfj/logs/last-run.log` (the one before is `prev-run.log`), and the
MiSTer main's is `games/cfj/logs/wrapper.log`. A report with them helps.

## Licenses

The game is under the license in `games/cfj/licenses/LICENSE.txt`, with the libraries it uses listed in
`licenses/`. `MiSTer_CFJ` is a build of the MiSTer's own main program under the GNU AGPL 3.0, and its source and
patches are in `licenses/MiSTer_CFJ/`.
