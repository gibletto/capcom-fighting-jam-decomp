/*
 * main_mister.c  The MiSTer's front end, on its GPU core's driver: the window, the pads and the sound through the
 * driver's SDL2, the GS's batches drawn by its OpenGL 1.4 (gpu_gl1.c).
 *
 *   cfj_mister_us [--data DISC] [--window WxH] [--filter linear|nearest] [--menu-test V]
 *                 [host options...]
 *   cfj_mister_arcade [--data DVD] [--card fghtjam.zip] ...   (cfj_mister_jp and cfj_mister_eu as the US's)
 *
 * The files are in CFJ_HOME (/media/fat/games/cfj/ when not set): cfj.cfg, the saves (cfj_memcard1.ps2,
 * cfj_backup.bin) and the log in logs/. The sound goes to the core through SDL (mister_audio.c). The data is --data,
 * else cfj.cfg's us_data (jp_data, eu_data) or arcade_data, else what's in us/, jp/, eu/ or arcade/ (jam1-dvd0.chd
 * first). The pads are
 * the wrapper's (MiSTer_CFJ, its shared page CFJ_JOY_SHM: the buttons as the OSD defines them), else SDL's game
 * controllers (a test over ssh): the first two players' DUALSHOCK 2s (on the arcade, its switches, Select a coin),
 * through the menu's controls. The menu (mister_menu.c) opens from the pad's Menu button (a controller's Guide) or the
 * OSD's Game menu. A run with --frames ends there and saves nothing. The program ends at SDL's quit (the driver's when
 * another core is loaded), the menu's EXIT THE GAME, or Start and Select held together for two seconds; the menu's
 * RESTART THE GAME or the OSD's ends it with CFJ_RESTART_EXIT, for the wrapper to start it again. No data found: exit
 * 11 (the US disc), 12 (the arcade's), 13 (the Japanese disc) or 14 (the European), for the wrapper to say so.
 * The game's thread runs real-time alone on the first CPU, the sound's real-time on the second, and the log and the
 * saves are written there by threads of their own (mister_sched.c, mister_log.c, mister_save.c): nothing else takes
 * the game's CPU from it, and it never waits on the card.
 */

#define _FILE_OFFSET_BITS 64 /* stat on a disc's image, which passes 2 GB */

#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <SDL.h>

#include "front.h"
#include "gpu_gl1.h"
#include "gpu_gs.h"
#include "gs.h"
#include "host.h"
#include "lobby.h"
#include "cfj_joy_shm.h"
#include "menu.h"
#include "mister_audio.h"
#include "mister_frames.h"
#include "mister_hold.h"
#include "mister_lobby.h"
#include "mister_movie.h"
#include "mister_log.h"
#include "menu_font.h"
#include "mister_menu.h"
#include "mister_net.h"
#include "mister_osd.h"
#include "net_play.h"
#include "mister_save.h"
#include "mister_sched.h"
#include "mister_watch.h"
#include "prof.h"

/* each version's name, data folder and exit for its data missing */
#ifdef CFJ_ARCADE
#define PROGRAM "arcade"
#define FRONT_PROGRAM_ID FRONT_ARCADE
#define NO_DATA_EXIT 12
#elif defined(CFJ_JP)
#define PROGRAM "jp"
#define FRONT_PROGRAM_ID FRONT_JP
#define NO_DATA_EXIT 13
#elif defined(CFJ_EU)
#define PROGRAM "eu"
#define FRONT_PROGRAM_ID FRONT_EU
#define NO_DATA_EXIT 14
#else
#define PROGRAM "us"
#define FRONT_PROGRAM_ID FRONT_US
#define NO_DATA_EXIT 11
#endif

#define FRAME_H 448 /* the picture's lines, the menu's too */

static char home[512];
static SDL_Window *window;
static SDL_GLContext glc;
static SDL_GameController *pads[2];
static int window_w = 640, window_h = 480, filter_given = -1;
static int menu_test = -1;        /* --menu-test's frame */
static const char *volatile window_shot; /* the window written here after the next present (--menu-test's) */
static const char *shot_path;     /* CFJ_WINDOW_SHOT, a test's: SIGUSR1 writes the window there */
static volatile CfjJoyShm *joy; /* the wrapper's page, or NULL */
static uint32_t menu_seen, restart_seen, lobby_seen; /* its asks seen: those before this start's are the last run's */

/* the MiSTer's own settings in cfj.cfg (the controls' are written as they're set) */
static const FRONT_SETTING mister_settings[] = {
    { "filter", "linear", "The picture's filter: linear (smooth) or nearest (sharp pixels)" },
    { "rate", "59.94",
      "Frames a second, 57 to 61: the game's speed and the analog output's refresh (HDMI follows only with\n"
      "vsync_adjust in MiSTer.ini's [CFJ Pinedra]; README.md, \"Speed\")" },
    { "vsync", "on", "off: the game keeps its own time at the rate, not the screen's (for a CRT when HDMI doesn't follow)" },
    { "vrr", "off", "on: for a TV with variable refresh (FreeSync) on HDMI, each frame shown as soon as it's ready" },
    { "crop", "0",
      "Lines cut off the picture's top and bottom (0 to 112), so HDMI shows the rest bigger; from the next start.\n"
      "Leave it at 0 on a CRT, where it stretches the picture taller" },
    { "log", "on", "off: no logs written (logs/), the old ones left as they are" },
    { "catch_up", "on",
      "on: a frame shown late (a busy scene) is made up at the next, one frame run without its picture, so the game\n"
      "and its sound keep their speed; off: the game slows there instead. Never in netplay, which keeps its own pace" },
    { "net_delay", "auto",
      "Netplay's input delay, in frames: auto (from the ping) or 1 to 6; the OSD's Netplay page sets it" },
    { "net_lobby", "https://decomp-lobby.com",
      "The online lobby's server (PLAY ONLINE in the pause menu). It's only contacted once you open the lobby" },
    { "net_challenges", "on",
      "In the lobby without hosting: other players can challenge you (on), or you show as busy (off)" },
    { "net_direct", "off",
      "The lobby's matches go through its relay, which keeps your IP address from the other player (off). On: straight\n"
      "to the other player, when they have it on too. The ping can be lower, and you can see each other's IP address" },
    { "net_stats", "all",
      "At the top of a match: off, names, ping (names and ping), or all: the frames rolled back (R) and the input\n"
      "delay (D) too (the pause menu's NETPLAY sets it too)" },
    { "net_mode", "rollback",
      "Netplay's way: rollback (a late input corrected by running frames again) or delay (both sides wait for each\n"
      "other's input every frame: for steady, short connections)" },
    { "net_port", "7000",
      "Netplay's UDP port when hosting: for players from the internet, the router passes it on to the MiSTer" },
};

/* the speed (cfj.cfg's rate, vsync, vrr; env.txt's PND_SCAN_HZ and PND_VRR first) and the crop */
static double pace_hz = 59.94; /* the rate */
static int own_pace;           /* 1: the game paced by its own clock, not the swap's wait for the screen */
static int crop, window_given;

/* catch_up: the vblanks a frame was late by, owed and made up one a turn by a frame run undrawn (its sound played)
   before the turn's own; a frame late by more than CATCH_UP_MOST (a load, a stall) isn't made up. Offline only: in
   netplay the extra frames put this side ahead of the session, deepening the corrections that made it late */
#define CATCH_UP_MOST 2
static int catch_up;
static unsigned owed, caught;
static uint64_t shown_at;

static double display_hz(void);

/* the vblanks owed after a picture shown at t: those past the one it should have taken */
static void catch_up_owe(uint64_t t)
{
    double period = 1e9 / display_hz(), late = shown_at != 0 ? (t - shown_at) / period - 1.0 : 0;

    shown_at = t;
    if (late >= 0.5 && late < CATCH_UP_MOST + 0.5) {
        owed += (unsigned)(late + 0.5);
        owed = owed > CATCH_UP_MOST ? CATCH_UP_MOST : owed;
    }
}

const char *front_base(void)
{
    return home;
}

/* the data when cfj.cfg names none: the arcade's DVD as MAME has it in arcade/, else the first disc image in the
   version's folder (us/, jp/, eu/, arcade/), else that folder as a PS2 disc's files when its program is there; NULL
   for none (the folder the setup makes stays empty until the player fills it) */
static const char *find_data(char *buf, size_t size)
{
    char path[600];
    DIR *d;
    struct dirent *e;
    int files = 0;
#ifdef CFJ_ARCADE
    struct stat st;

    if (stat(front_path("arcade/jam1-dvd0.chd", buf, size), &st) == 0) {
        return buf;
    }
#endif
    front_path(PROGRAM, path, sizeof path);
    if ((d = opendir(path)) == NULL) {
        return NULL;
    }
    while ((e = readdir(d)) != NULL) {
        const char *dot = strrchr(e->d_name, '.');

        if (dot != NULL && (!strcasecmp(dot, ".chd") || !strcasecmp(dot, ".iso") || !strcasecmp(dot, ".bin") ||
                            !strcasecmp(dot, ".img"))) {
            snprintf(buf, size, "%s/%s", path, e->d_name);
            closedir(d);
            return buf;
        }
#ifdef CFJ_DISC_PROGRAM
        files |= !strcasecmp(e->d_name, CFJ_DISC_PROGRAM);
#endif
    }
    closedir(d);
    if (!files) {
        return NULL;
    }
    snprintf(buf, size, "%s", path);
    return buf;
}

/* the wrapper's exits for data it can't find: NO_DATA_EXIT, the version's */
static void need(const char *path, const char *what)
{
    struct stat st;

    if (path == NULL || stat(path, &st) != 0) {
        host_log("No %s in %s%s: put it in %s" PROGRAM "/, or name it in %scfj.cfg.", what,
                 path != NULL ? path : home, path != NULL ? "" : PROGRAM "/", home, home);
        exit(NO_DATA_EXIT);
    }
}

static void show_fatal(const char *message)
{
    (void)message; /* (on the log; the screen has no text of its own yet) */
}

/* the pads: SDL's game controllers by their players, opened as they come */
static void open_pads(void)
{
    int i, n = SDL_NumJoysticks();

    for (i = 0; i < n; i++) {
        int pl;

        if (!SDL_IsGameController(i)) {
            continue;
        }
        pl = SDL_JoystickGetDevicePlayerIndex(i) >= 0 ? SDL_JoystickGetDevicePlayerIndex(i) : i;
        if (pl < 2 && pads[pl] == NULL) {
            pads[pl] = SDL_GameControllerOpen(i);
            if (pads[pl] != NULL) {
                host_log("pad: player %d's is %s", pl + 1, SDL_GameControllerName(pads[pl]));
            }
        }
    }
}

/* a controller's buttons as the wrapper's (CFJ_JOY_* bits): its places as the DUALSHOCK 2's, Guide the menu */
static uint32_t read_pad(SDL_GameController *c)
{
#define J(x) (1u << CFJ_JOY_##x)
    static const struct {
        SDL_GameControllerButton b;
        uint32_t bit;
    } map[] = {
        { SDL_CONTROLLER_BUTTON_DPAD_UP, J(UP) },        { SDL_CONTROLLER_BUTTON_DPAD_DOWN, J(DOWN) },
        { SDL_CONTROLLER_BUTTON_DPAD_LEFT, J(LEFT) },    { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, J(RIGHT) },
        { SDL_CONTROLLER_BUTTON_X, J(SQUARE) },          { SDL_CONTROLLER_BUTTON_Y, J(TRIANGLE) },
        { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, J(R1) },  { SDL_CONTROLLER_BUTTON_A, J(CROSS) },
        { SDL_CONTROLLER_BUTTON_B, J(CIRCLE) },          { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, J(L1) },
        { SDL_CONTROLLER_BUTTON_START, J(START) },       { SDL_CONTROLLER_BUTTON_BACK, J(SELECT) },
        { SDL_CONTROLLER_BUTTON_LEFTSTICK, J(L3) },      { SDL_CONTROLLER_BUTTON_RIGHTSTICK, J(R3) },
        { SDL_CONTROLLER_BUTTON_GUIDE, J(MENU) },
    };
    uint32_t b = 0;
    int i, x, y;

    if (c == NULL) {
        return 0;
    }
    for (i = 0; i < (int)(sizeof map / sizeof map[0]); i++) {
        if (SDL_GameControllerGetButton(c, map[i].b)) {
            b |= map[i].bit;
        }
    }
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16384) {
        b |= J(R2);
    }
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16384) {
        b |= J(L2);
    }
    x = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX);
    y = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY);
    b |= (x < -16384 ? J(LEFT) : 0) | (x > 16384 ? J(RIGHT) : 0);
    b |= (y < -16384 ? J(UP) : 0) | (y > 16384 ? J(DOWN) : 0);
    return b;
#undef J
}

/* CFJ_TEST_STALL=vsync:ms,...: a test's slow frames, the game's thread held that long after those vsyncs' frames */
static void test_stall(void)
{
    static int count = -1;
    static unsigned at[16], ms[16];
    int i;

    if (count < 0) {
        const char *s = getenv("CFJ_TEST_STALL");

        count = 0;
        while (s != NULL && count < 16 && sscanf(s, "%u:%u", &at[count], &ms[count]) == 2) {
            count++;
            s = strchr(s, ',');
            s = s != NULL ? s + 1 : NULL;
        }
    }
    for (i = 0; i < count; i++) {
        if (at[i] == host_vsyncs) {
            struct timespec t = { (time_t)(ms[i] / 1000), (long)(ms[i] % 1000) * 1000000L };

            host_log("test: vsync %u held %u ms", host_vsyncs, ms[i]);
            nanosleep(&t, NULL);
        }
    }
}

/* --menu-test: the menu opened, each page's frame written (and the window with the first), then closed; 1 while it
   runs */
static int menu_test_step(int frame)
{
    static const char *const names[] = { "menu_1.bmp", "menu_2.bmp", "menu_3.bmp", "menu_4.bmp", "menu_5.bmp" };
    int k = frame - menu_test;
    const uint32_t *f;

    if (menu_test < 0 || k < 0 || k > MENU_PAGES) {
        return 0;
    }
    if (k == 0) {
        menu_open(0);
        return 1;
    }
    if ((f = mister_menu_frame()) != NULL) {
        uint32_t *rgb = malloc(640 * 448 * 4);

        if (rgb != NULL) {
            memcpy(rgb, f, 640 * 448 * 4);
            host_write_bmp(names[k - 1], rgb, 640, 448);
            free(rgb);
        }
    }
    if (k == 1) {
        window_shot = "menu_window.bmp";
    }
    if (k < MENU_PAGES) {
        menu_button(MENU_PAGE_ON);
    } else {
        menu_close();
    }
    return 1;
}

/* the wrapper's page, when it gives one (CFJ_JOY_SHM) */
static void joy_open(void)
{
    const char *path = getenv("CFJ_JOY_SHM");
    int fd;
    void *p;

    if (path == NULL || *path == 0 || (fd = open(path, O_RDWR)) < 0) {
        return;
    }
    p = mmap(NULL, sizeof(CfjJoyShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (p == MAP_FAILED || ((CfjJoyShm *)p)->magic != CFJ_JOY_SHM_MAGIC ||
        ((CfjJoyShm *)p)->version < 1 || ((CfjJoyShm *)p)->version > CFJ_JOY_SHM_VERSION) {
        host_log("pads: %s isn't the wrapper's page", path);
        return;
    }
    joy = p;
    menu_seen = joy->menu_asked;
    restart_seen = joy->restart_asked;
    lobby_seen = joy->version >= 5 ? joy->lobby_asked : 0;
    host_log("pads: the wrapper's (%s)", path);
}

/* the buttons held, each player's as the wrapper's (CFJ_JOY_* bits); 0 when the program should end */
static int read_held(uint32_t held[2])
{
    SDL_Event e;
    int pl;

    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            return 0;
        }
        if (e.type == SDL_CONTROLLERDEVICEADDED && joy == NULL) {
            open_pads();
        }
    }
    for (pl = 0; pl < 2; pl++) {
        held[pl] = joy != NULL ? joy->joy_mask[pl] : read_pad(pads[pl]);
    }
    return 1;
}

/* the wrapper's pad turns so far, for the frame record (a version 2 page's; MISTER_FRAMES_NO_PADS without) */
static uint32_t joy_turns(void)
{
    return joy != NULL && joy->version >= 2 ? joy->pad_turns : MISTER_FRAMES_NO_PADS;
}

/* the events and the pads for the frame: 0 when the program should end; *paused while the menu's open (1), the OSD's
   Pause holds the game (2) or the lobby's open (3) */
static int poll(int test_run, int *paused)
{
    static unsigned quit_held;
    static uint32_t menu_held[2];
    uint32_t held[2];
    int pl, asked = 0, hold;

    if (!read_held(held)) {
        return 0;
    }
    for (pl = 0; pl < 2; pl++) {
        if (net_on()) {
            held[pl] &= ~(1u << CFJ_JOY_MENU); /* (a session doesn't wait: no menu, no pause) */
        }
    }
    if (joy != NULL && joy->version >= 5 && joy->lobby_asked != lobby_seen) {
        lobby_seen = joy->lobby_asked;
        if (host_can_restart && !net_on()) {
            menu_close();
            mister_lobby_open();
        }
    }
    if (joy != NULL) {
        asked = joy->menu_asked != menu_seen;
        menu_seen = joy->menu_asked;
        if (joy->restart_asked != restart_seen) {
            restart_seen = joy->restart_asked;
            return -1;
        }
    }
    hold = mister_osd_poll() && !net_on();
    if (mister_lobby_up()) {
        *paused = mister_lobby_input(held) ? 3 : 0;
        if (*paused == 0) {
            menu_held[0] = held[0]; /* (the button that left it isn't the game's) */
            menu_held[1] = held[1];
        }
    } else {
        *paused = !test_run && mister_menu_input(held, asked && !net_on());
        if (mister_lobby_up()) { /* (PLAY ONLINE) */
            *paused = 3;
        }
    }
    if (joy != NULL) {
        joy->menu_state = *paused != 0;
    }
    if (!*paused && hold && !test_run) {
        *paused = 2; /* (the OSD's Pause: the game held, the menu not open) */
    }
    mister_osd_held(*paused == 2);
    for (pl = 0; pl < 2; pl++) {
        /* buttons held as the menu closes stay out of the game until they're let go */
        menu_held[pl] = *paused ? held[pl] : menu_held[pl] & held[pl];
        if (!test_run) {
            host_pad[pl].buttons = *paused ? 0 : mister_controls_read(pl, held[pl] & ~menu_held[pl]);
        }
    }
    quit_held = !*paused && (held[0] & (1u << CFJ_JOY_START)) && (held[0] & (1u << CFJ_JOY_SELECT)) ? quit_held + 1
                                                                                                     : 0;
    if (mister_menu_go() != MISTER_GO_ON) {
        return mister_menu_go() == MISTER_RESTART ? -1 : 0;
    }
    return quit_held < 120;
}

/* netplay: the rate both sides agreed, when this program paces itself (vsync = off) */
static void set_pace(double hz)
{
    host_log("netplay: %.4f frames a second, the two sides' rate", hz);
    pace_hz = hz;
}

/* the display's refresh, which the swap waits for: the video output's, as the wrapper reads it (HDMI's 60 Hz when
   vsync_adjust leaves it alone), else the rate asked for */
static double display_hz(void)
{
    return joy != NULL && joy->version >= 4 && joy->video_mhz >= 40000 && joy->video_mhz <= 80000
               ? joy->video_mhz / 1000.0
               : pace_hz;
}

/* The OSD's Pause: the picture it stopped on read back from the window once, PAUSED across it, shown in the
   picture's place until it ends (as the menu's frame is) */
static uint32_t *pause_pic;
static int pause_grab; /* 1: the next present reads the picture back */

static void pause_take(int dx, int dy, int dw, int dh)
{
    uint32_t *win = malloc((size_t)window_w * window_h * 4);
    int x, y;

    pause_grab = 0;
    if (pause_pic == NULL) {
        pause_pic = malloc(640 * FRAME_H * 4);
    }
    if (win == NULL || pause_pic == NULL || !gpu_gl1_read_window(window_w, window_h, win)) {
        free(win);
        free(pause_pic);
        pause_pic = NULL; /* (the picture as it is, without PAUSED) */
        return;
    }
    for (y = 0; y < FRAME_H; y++) {
        int wy = dy + y * dh / FRAME_H;

        for (x = 0; x < 640; x++) {
            int wx = dx + x * dw / 640;

            pause_pic[y * 640 + x] = wy >= 0 && wy < window_h && wx >= 0 && wx < window_w
                                         ? win[(size_t)wy * window_w + wx] : 0xFF000000u;
        }
    }
    free(win);
    menu_paused(pause_pic, 640, FRAME_H);
}

/* the frame in the picture's place while held: none on the first (the picture once more, read back) */
static const uint32_t *pause_frame(int held)
{
    static int was;

    if (!held) {
        was = 0;
        return NULL;
    }
    if (!was) {
        was = 1;
        pause_grab = 1;
        return NULL;
    }
    return pause_grab ? NULL : pause_pic;
}

static uint64_t mono_ns(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

/* a picture left up, not swapped (gpu_gl1_present's 2): the swap's wait for the screen kept, a refresh from the last */
static uint64_t swapped_at;
static volatile uint32_t swaps; /* (the frame record's: the driver's frame that shows a row's picture) */

/* netplay's refreshes given up while the picture stays up, which the next swap waits for besides its own: waited for by
   the clock alone the driver's queue empties, the swaps after come back sooner and the frame is made up again */
static int hold;

static void wait_refresh(void)
{
    uint64_t period = (uint64_t)(1e9 / display_hz()), now = mono_ns();
    struct timespec t;

    swapped_at = swapped_at == 0 || now > swapped_at + 2 * period ? now : swapped_at + period;
    if (swapped_at > now) {
        t.tv_sec = (time_t)(swapped_at / 1000000000u);
        t.tv_nsec = (long)(swapped_at % 1000000000u);
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL) == EINTR) {
        }
    }
}

/* the picture (or the menu): the 448 lines as a 4:3 screen showed them, one to one in the middle of its 480 (16
   black lines above and below), the 640 by 480 fitted to the window (which the driver draws smaller for a CRT's
   visible area). With crop= the window is the picture's lines less those cut, the picture at its full width */
static void present(void)
{
    int cw = window_w, ch = window_w * 3 / 4, dh, r;

    if (ch > window_h && !crop) {
        ch = window_h;
        cw = window_h * 4 / 3;
    }
    dh = ch * FRAME_H / 480;
    if (pause_grab || window_shot != NULL) {
        gpu_gl1_want_picture();
    }
    r = gpu_gl1_present(window_w, window_h, (window_w - cw) / 2, (window_h - dh) / 2, cw, dh,
                        filter_given >= 0 ? filter_given : mister_menu_linear());
    if (r == 2) { /* (drawn into the window directly, and nothing new: the last picture stays up) */
        if (!own_pace) {
            if (net_on() && mister_net_held() && hold < 3) {
                hold++;
                SDL_GL_SetSwapInterval(1 + hold);
            }
            wait_refresh();
        }
        return;
    }
    if (pause_grab) {
        pause_take((window_w - cw) / 2, (window_h - dh) / 2, cw, dh);
    }
    if (window_shot != NULL) {
        uint32_t *pic = malloc((size_t)window_w * window_h * 4);

        if (pic != NULL && gpu_gl1_read_window(window_w, window_h, pic)) {
            host_write_bmp(window_shot, pic, window_w, window_h);
        }
        free(pic);
        window_shot = NULL;
    }
    SDL_GL_SwapWindow(window);
    if (hold > 0) {
        hold = 0;
        SDL_GL_SetSwapInterval(1);
    }
    swapped_at = mono_ns();
    swaps++;
}

static void *gl_proc(const char *name)
{
    return SDL_GL_GetProcAddress(name);
}

/* the GL context and the back end, on the game's thread, which draws: the driver takes every GL call from the
   thread that made its context */
static void gl_open(void)
{
    glc = SDL_GL_CreateContext(window);
    if (glc == NULL) {
        host_fatal("SDL_GL_CreateContext: %s", SDL_GetError());
    }
    SDL_GL_GetDrawableSize(window, &window_w, &window_h);
    SDL_GL_SetSwapInterval(own_pace ? 0 : 1);
    if (!gpu_gl1_start(gl_proc)) {
        host_fatal("The GPU's OpenGL can't draw the game.");
    }
    {
        /* the ARM's clock, as the driver set it (PND_CPU_MHZ), for the log: from the GL library SDL loaded, by
           dlsym (a GL's GetProcAddress may give a pointer for any name) */
        void *lib = dlopen("libGL.so.1", RTLD_LAZY | RTLD_NOLOAD);
        int (*cpu_mhz)(void) = lib != NULL ? (int (*)(void))dlsym(lib, "pnd_gl_cpu_mhz") : NULL;

        if (cpu_mhz != NULL) {
            host_log("cpu: %d MHz", cpu_mhz());
        }
        if (lib != NULL) {
            dlclose(lib);
        }
    }
}

static void speed_settings(void)
{
    const char *hz = getenv("PND_SCAN_HZ"), *v = getenv("PND_VRR");
    int vrr;

    if (hz != NULL && atof(hz) >= 47.0 && atof(hz) <= 63.0) {
        pace_hz = atof(hz);
    } else {
        char text[16];

        hz = config_get("rate");
        pace_hz = hz != NULL && atof(hz) >= 57.0 && atof(hz) <= 61.0 ? atof(hz) : 59.94;
        snprintf(text, sizeof text, "%.4f", pace_hz);
        setenv("PND_SCAN_HZ", text, 1); /* (the driver's analog refresh) */
    }
    vrr = v != NULL ? atoi(v) != 0 : config_flag("vrr", "on", "off", 0);
    if (vrr) {
        setenv("PND_VRR", "1", 0);
    }
    own_pace = vrr || !config_flag("vsync", "on", "off", 1);
    v = getenv("CFJ_CATCH_UP");
    catch_up = v != NULL ? atoi(v) != 0 : config_flag("catch_up", "on", "off", 1);
    v = config_get("crop");
    crop = v != NULL ? atoi(v) : 0;
    crop = crop < 0 ? 0 : crop > FRAME_H / 4 ? FRAME_H / 4 : crop;
    if (crop && !window_given) {
        window_h = FRAME_H - 2 * crop;
    } else {
        crop = 0;
    }
    host_log("speed: %.4f frames a second, %s%s%s", pace_hz, own_pace ? "the game's own clock" : "the screen's",
             vrr ? ", variable refresh" : "", crop ? "; crop" : "");
    if (crop) {
        host_log("crop: %d lines cut at the top and the bottom, %dx%d", crop, window_w, window_h);
    }
}

/* with vsync = off (or vrr = on): the frame begun at its time by the game's own clock, a frame of the rate after the
   last; one far behind (a load) starts the count again rather than racing to catch up */
static void pace(void)
{
    static uint64_t next;
    struct timespec t;
    uint64_t now, period = (uint64_t)(1e9 / pace_hz);

    clock_gettime(CLOCK_MONOTONIC, &t);
    now = (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
    next = next == 0 || now > next + 2 * period ? now + period : next + period;
    if (next > now) {
        t.tv_sec = (time_t)(next / 1000000000u);
        t.tv_nsec = (long)(next % 1000000000u);
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL) == EINTR) {
        }
    }
}

/* ---- the online lobby (port/net/lobby.c) and its matches, begun and ended without leaving the program ---- */

static double alone_hz; /* the rate to go back to after a match */

static void show_page(const uint32_t *page)
{
    gpu_gl1_frame(page, 640, 448);
    present();
}

/* the lobby's match, or what follows it, in the game's place: the game started again */
static int game_again(int match)
{
    mister_save_wait();
    mister_movie_hold(match);
    if (own_pace) {
        pace_hz = match ? pace_hz : alone_hz;
        mister_audio_pace(pace_hz);
    }
    return host_restart();
}

/* once a turn: what the others do, a player asking for a match, and the match (or the menu's session) to begin or
   end. 0: the program is to end */
static int lobby_turn(void)
{
    int in_match = net_on() && mister_net_inside(), kind = net_on() ? 0 : mister_menu_session(), lobby;

    if (lobby_state() == LOBBY_OFF && !in_match && kind == 0) {
        return 1;
    }
    if (kind != 0) {
        lobby_close();
    } else if (!in_match || lobby_meeting()) {
        lobby_tick(host_clock_ns() / 1e6);
    }
    lobby = lobby_meeting();
    if (in_match) {
        if (!net_over() && !mister_net_leave_asked()) {
            return 1;
        }
        mister_net_end();
        if (!game_again(0)) {
            return 0;
        }
        if (lobby) {
            mister_lobby_open();
        }
        return 1;
    }
    if (net_on() || (kind == 0 && lobby_state() != LOBBY_MATCHED)) {
        if (!net_on() && lobby_asked() != NULL && !mister_lobby_up() && !menu_capturing()) {
            if (menu_active()) {
                menu_close();
            }
            mister_lobby_open();
        }
        return 1;
    }
    mister_lobby_close();
    if (menu_active()) {
        menu_close();
    }
    alone_hz = pace_hz;
    kind = kind != 0 ? kind : MISTER_NET_LOBBY;
    if (mister_net_match(kind, joy, own_pace ? 0 : display_hz(), set_pace, read_held, show_page)) {
        return game_again(1);
    }
    /* given up or refused: the game goes on from where it was, the lobby over it if it came from there */
    mister_net_end();
    pace_hz = alone_hz;
    if (lobby) {
        mister_lobby_open();
    }
    return 1;
}

static void shot_asked(int sig)
{
    (void)sig;
    window_shot = shot_path;
}

int main(int argc, char **argv)
{
    char log_path[600];
    const char *data = NULL, *s;
    int i, have_log = 0, frames_given = 0, exit_code = 0, loops = 0, left = 0, ran;
    uint64_t t_second, t_game = 0, t_shown = 0;
    unsigned frames_second = 0;

    s = getenv("CFJ_HOME");
    snprintf(home, sizeof home, "%s", s != NULL && *s ? s : "/media/fat/games/cfj/");
    if (home[strlen(home) - 1] != '/' && strlen(home) + 1 < sizeof home) {
        strcat(home, "/");
    }
    host_fatal_hook = show_fatal;
    front_program = FRONT_PROGRAM_ID;
    net_keep_path = front_path;
    net_args(&argc, argv); /* --host, --join: MiSTer_CFJ's Netplay page */
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--log")) {
            have_log = 1;
        }
        if (!strcmp(argv[i], "--frames") || !strcmp(argv[i], "--test-run")) {
            frames_given = 1;
        }
    }
    s = getenv("CFJ_LOG"); /* (the wrapper's, from cfj.cfg's log = off) */
    if (!have_log && (s == NULL || (strcmp(s, "off") != 0 && strcmp(s, "0") != 0))) {
        char *opt[] = { "", "--log", log_path };
        int k = 1;

        snprintf(log_path, sizeof log_path, "%slogs", home);
        mkdir(log_path, 0777);
        snprintf(log_path, sizeof log_path, "%slogs/cfj_%s.log", home, PROGRAM);
        host_option(3, opt, &k);
    }
    s = getenv("CFJ_PROF_FRAMES"); /* (a test's: each frame's parts in the prof dump) */
    if (s != NULL) {
        prof_frames((unsigned)atoi(s));
    }
    front_test_run = frames_given;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--data") && i + 1 < argc) {
            data = argv[i + 1];
        }
        if (!strcmp(argv[i], "--window") && i + 1 < argc) {
            if (sscanf(argv[++i], "%dx%d", &window_w, &window_h) != 2 || window_w < 320 || window_h < 240) {
                host_fatal("--window: WxH, at least 320x240");
            }
            window_given = 1;
        } else if (!strcmp(argv[i], "--menu-test") && i + 1 < argc) {
            menu_test = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--filter") && i + 1 < argc) {
            filter_given = strcmp(argv[++i], "nearest") != 0;
        } else if (!host_option(argc, argv, &i)) {
            host_fatal("%s: unknown option %s", argv[0], argv[i]);
        }
    }
    mister_log_start(); /* (the log's file open: --log's, or logs/'s) */
    config_start(mister_settings, (int)(sizeof mister_settings / sizeof mister_settings[0]));
    speed_settings();
    mister_menu_init();
    if (data == NULL) {
        static char data_copy[600];
        char *opt[] = { "", "--data", data_copy };
        int k = 1;

        data = config_get(PROGRAM "_data");
        data = data != NULL ? front_path(data, data_copy, sizeof data_copy) : find_data(data_copy, sizeof data_copy);
        need(data, "game data");
        host_option(3, opt, &k);
    }
#ifdef CFJ_ARCADE
    {
        static char card_copy[600];
        char *opt[] = { "", "--card", card_copy };
        int k = 1;

        s = config_get("arcade_card");
        need(front_path(s != NULL ? s : "arcade/fghtjam.zip", card_copy, sizeof card_copy), "security card");
        host_option(3, opt, &k);
    }
#endif
    if (!front_test_run && !net_on()) { /* (a session's game starts as a new machine finds it) */
        static char card[600], backup[600];

        host_memcard_path = front_path("cfj_memcard1.ps2", card, sizeof card);
        host_backup_path = front_path("cfj_backup.bin", backup, sizeof backup);
        host_clock_live = 1;
        mister_save_start();
    }
    signal(SIGPIPE, SIG_IGN);
    shot_path = getenv("CFJ_WINDOW_SHOT");
    if (shot_path != NULL) {
        signal(SIGUSR1, shot_asked);
    }
    joy_open();
    mister_osd_open(joy);
    if (SDL_Init(joy != NULL ? SDL_INIT_VIDEO : SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        host_fatal("SDL_Init: %s", SDL_GetError());
    }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8); /* (the frame buffers' alpha, drawn straight into the window) */
    window = SDL_CreateWindow("Capcom Fighting Jam", 0, 0, window_w, window_h, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
    if (window == NULL) {
        host_fatal("SDL_CreateWindow: %s", SDL_GetError());
    }
    gs_host_shot_hook = gpu_gs_shot;
    if (joy == NULL) {
        open_pads();
    }
    if (net_on() && mister_net_start(joy, own_pace ? 0 : display_hz(), set_pace) <= 0) {
        net_close();
        SDL_DestroyWindow(window);
        SDL_Quit();
        return joy != NULL ? CFJ_RESTART_EXIT : 1; /* (the wrapper starts the player's own game again) */
    }
    if (host_gs_pipe) {
        host_log("--gs-pipe: not here (the game's thread draws)");
        host_gs_pipe = 0;
    }
    host_can_restart = !front_test_run && !net_on();
    host_start(); /* (draws nothing: the GL is opened after it) */
    mister_hold_start();
    /* (a session's movie, and a test's that loads or sums states, is the state's own; CFJ_MOVIE_AHEAD=0: a test's) */
    if (!net_on() && getenv("CFJ_MISPREDICT") == NULL && ((s = getenv("CFJ_MOVIE_AHEAD")) == NULL || atoi(s) != 0)) {
        mister_movie_start();
    }
    gl_open();
    host_log("window: %dx%d, SDL's %s video", window_w, window_h, SDL_GetCurrentVideoDriver());
    mister_audio_open(mister_menu_volume());
    if (own_pace) {
        mister_audio_pace(pace_hz);
    }
    mister_watch_start(); /* (its thread on the second CPU, started before the game's goes real-time) */
    /* the game's thread alone on the first CPU at a real-time priority (CFJ_GAME_FIFO, a test's: 0 for neither),
       once the threads that belong on the second have started (the driver's, the sound's) */
    if (mister_fifo("CFJ_GAME_FIFO", 10, "the game's thread")) {
        host_log("sched: the game's thread SCHED_FIFO, %s", mister_on_cpu(0) ? "on CPU 0" : "not kept on CPU 0");
    }
    t_second = host_clock_ns();
    mister_frames_open(t_second, joy_turns());
    for (;;) {
        uint64_t t0, t1, t2;
        int paused = 0, go = poll(front_test_run, &paused);

        paused |= menu_test_step(loops++);

        if (go <= 0) {
            exit_code = go < 0 ? CFJ_RESTART_EXIT : 0;
            break;
        }
        if (host_can_restart) {
            int was = net_on();

            if (!lobby_turn()) {
                break;
            }
            if (net_on() != was) {
                owed = 0;
                shown_at = 0;
                continue; /* (the pads read again: the lobby's up, or a match begins) */
            }
        }
        t0 = host_clock_ns();
        if (owed > 0 && !paused) {
            int made;

            owed--;
            host_draw_skip = 1;
            made = host_frame();
            host_draw_skip = 0;
            if (!made) {
                break; /* (the game's end) */
            }
            caught++;
            prof_in(PROF_SOUND);
            mister_audio_frame();
            prof_out(PROF_SOUND);
            if (frames_given && host_vsyncs >= (unsigned)host_frames()) {
                break;
            }
        }
        if (net_on()) {
            ran = mister_net_frame(front_test_run);
            left = !mister_net_inside() && mister_net_leave_asked();
            if (left || (net_over() && !mister_net_inside()) || (frames_given && host_vsyncs >= (unsigned)host_frames())) {
                break;
            }
        } else if (!paused && (!host_frame() || (frames_given && host_vsyncs >= (unsigned)host_frames()))) {
            break;
        } else {
            ran = !paused;
        }
        if (ran) {
            test_stall();
            prof_in(PROF_SOUND);
            mister_audio_frame();
            prof_out(PROF_SOUND);
        }
        t1 = host_clock_ns();
        if (paused == 3) {
            int fresh;
            const uint32_t *page = mister_lobby_frame(&fresh);

            if (fresh) {
                gpu_gl1_frame(page, 640, 448);
            } else {
                gpu_gl1_frame_again();
            }
        } else {
            gpu_gl1_frame(paused == 1 ? mister_menu_frame() : pause_frame(paused == 2), 640, 448);
        }
        prof_in(PROF_WAIT);
        present();
        prof_out(PROF_WAIT);
        t2 = host_clock_ns();
        if (catch_up && ran && !paused && !net_on()) {
            catch_up_owe(t2);
        } else {
            shown_at = 0;
        }
        mister_frames_row(t0, t1, t2, joy_turns(), swaps);
        mister_watch_frame(t2, paused);
        if (net_on()) {
            mister_net_show();
        }
        t_game += t1 - t0;
        t_shown += t2 - t1;
        frames_second++;
        if (t2 - t_second >= 1000000000u) {
            double secs = (t2 - t_second) / 1e9;

            host_log("vsync %u: %.1f fps, game and drawing %.2f ms a frame, picture and swap %.2f ms", host_vsyncs,
                     frames_second / secs, t_game / 1e6 / frames_second, t_shown / 1e6 / frames_second);
            frames_second = 0;
            t_game = t_shown = 0;
            t_second = t2;
        }
        if (own_pace) {
            pace();
        }
    }
    if (net_on()) {
        if ((net_over() || left) && joy != NULL) {
            exit_code = CFJ_RESTART_EXIT; /* (the player's own game again, after the session) */
        }
        lobby_meet_cut(); /* first of all, as a new core may cut the rest short */
        mister_net_end();
    }
    lobby_close();
    if (catch_up) {
        host_log("catch-up: %u frames run without their picture after turns that ended late (the swap past its vblank)",
                 caught);
    }
    mister_watch_end();
    mister_audio_close();
    mister_frames_close();
    disc_hold_report();
    host_end();
    mister_save_flush();
    gpu_gl1_report();
    host_log("exit after %u vsyncs", host_vsyncs);
    SDL_GL_DeleteContext(glc);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exit_code;
}
