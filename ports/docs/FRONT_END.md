# The front end, for maintainers

## Where it is

- `port/front/` is the part every platform shares, in plain C with no SDL:
  - `front.h`, `front_config.c`: cfj.cfg (read, the template, a setting changed in place through
    `host_save_file`) and the versions' table;
  - `menu.c`: the in-game menu (CONTROLS, SETTINGS, DISPLAY, SOUND, NETPLAY where the platform has rows for it, the
    update note), worked by logical buttons (`menu_button`) and a pointer (`menu_point`, `menu_wheel`: a mouse or
    a touch screen), drawn into the platform's ARGB buffer of any size: the full look from 640x448, the half
    below it (320x240 for the 3DS's bottom screen, 480x272 for the PSP). Its rows and their values come from the
    platform (`MENU_HOOKS`): a row with a cfj.cfg key turns through its words by itself, the rest through the
    hooks; `visible` leaves a row out on a platform, `off` dims it. A control is captured by the platform's input
    (`menu_capturing`, `menu_captured`). It allocates nothing and reads no files;
  - `menu_font.c`, `menu_look.c`: the menus' font and look, at full size or half (`look_scale`);
  - `osc.c`: the fight's state over UDP (`docs/OSC.md`), read through `port/game/host_fight.c`.
- `port/pc/` is the PC's and Linux's, on SDL3:
  - `pc_start.c`: the versions as programs of their own, the relaunch, the window's place, and the PC's own
    settings;
  - `pc_screen.c`: the start screen;
  - `menu_words.c`: the menus' words in Japanese, found by their English. After changing one, run
    `port/tools/menu_font_ja.py` with M+'s `mplus_j10r.bdf`: it writes `menu_font_ja.inc`, the letters they use.
  - `pc_menu.c`, `pc_input.c`: the PC's rows and hooks for F1's menu, its keys, controllers and mouse as the
    menu's buttons and pointer, and the controls;
  - `pc_front.c`: what `pc_main.c` calls each frame;
  - `pad_fix.c`: Windows, before SDL starts: keeps SDL from freezing as it opens a DirectInput pad with rumble;
  - `pc_launch.c`: the launcher, `cfj`;
  - `update_check.c`: the release check, and `update_install.c`: UPDATE NOW, a release's package downloaded, checked
    against the release key and swapped in.

A platform gives `front_base()`, the folder cfj.cfg and the saves live in. It calls `config_start(own, n)` with
the settings of its own (`FRONT_SETTING`: key, default, note). The template lists the shared settings first, then
the platform's. A setting in its own table shows in the platform's cfj.cfg only.

On the PC each version is a binary of its own, because each is its own build of the decomp with clashing symbols.
`front_program` says which one runs. The launcher (`front_program` -1) runs the one cfj.cfg's `version` names.
F1's VERSION and RESTART relaunch: CreateProcess on Windows, execv on Linux, after `SDL_Quit`. The window opens
hidden and is shown at cfj.cfg's `window` and `fullscreen` (`front_place`). Its place is kept on closing
(`front_keep_place`), so a relaunch opens where the last window was.

## Test runs

A run with `--frames` is a test. It reads cfj.cfg but writes nothing, shows no start screen, asks nothing, and
starts no update check or OSC, so its output depends on its options alone. The launcher with a version's flag
(`cfj --us --frames 900 ...`) passes the test on to that version's program, as a player's run would; the
AppImage is tested that way.

## Driving a window in a test

Input for a test goes to the program's own window only (PostMessage of WM_KEYDOWN and WM_KEYUP), never as the
system's input. SDL 3.4 reads the keyboard through raw input on Windows, which takes no posted messages. Set
`SDL_WINDOWS_RAW_KEYBOARD=0` in the test's environment; the programs need no change for it. Capture the window
(PrintWindow) a few seconds after it opens. A capture while SDL is still opening the gamepads (DirectInput) has
hung it once.
