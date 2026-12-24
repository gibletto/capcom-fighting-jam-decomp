/*
 * mister_menu.c  The MiSTer's menu (port/front/menu.c) in the picture's place, opened by the pad's Menu button or
 * the OSD's Game menu line: the MiSTer's rows (the sound, stereo and the volume, the picture's filter; the arcade's test
 * menu, a restart and the way out), the pads as the menu's buttons, and the controls, each player's set from the
 * buttons the OSD defines (the wrapper's, cfj_joy_shm.h) and kept in cfj.cfg. The game waits while it's open. Its
 * look is menu.c's full one, at 640 by 448.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfj_joy_shm.h"
#include "front.h"
#include "host.h"
#include "menu.h"
#include "menu_look.h"
#include "menu_words.h"
#include "mister_audio.h"
#include "mister_lobby.h"
#include "mister_menu.h"
#include "mister_net.h"
#include "snd.h"

#define W 640
#define H 448
#define TEST_FRAMES 6  /* the test switch held this long */
#define HOLD_FRAMES 30 /* START or SELECT held this long while capturing finishes or skips */

/* ---- the controls: each action's buttons, of the OSD's ---- */

static const char *const buttons[] = {
    "RIGHT", "LEFT", "DOWN", "UP", "CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2", "SELECT",
    "START", "L3", "R3",
};
#define BUTTONS ((int)(sizeof buttons / sizeof buttons[0]))
#define B(x) (1u << CFJ_JOY_##x)

/* the actions: a DUALSHOCK 2's (on the arcade, its switches: namco_host.c), as the PC's */
static const struct {
    const char *name;
    uint16_t bit;
    uint32_t keys; /* the default: the button of the same name */
} actions[MISTER_ACTIONS] = {
    { "up", HOST_PAD_UP, B(UP) },
    { "down", HOST_PAD_DOWN, B(DOWN) },
    { "left", HOST_PAD_LEFT, B(LEFT) },
    { "right", HOST_PAD_RIGHT, B(RIGHT) },
    { "square", HOST_PAD_SQUARE, B(SQUARE) },
    { "triangle", HOST_PAD_TRIANGLE, B(TRIANGLE) },
    { "r1", HOST_PAD_R1, B(R1) },
    { "cross", HOST_PAD_CROSS, B(CROSS) },
    { "circle", HOST_PAD_CIRCLE, B(CIRCLE) },
    { "r2", HOST_PAD_R2, B(R2) },
    { "l1", HOST_PAD_L1, B(L1) },
    { "l2", HOST_PAD_L2, B(L2) },
    { "start", HOST_PAD_START, B(START) },
    { "select", HOST_PAD_SELECT, B(SELECT) },
};

/* the arcade's names for them, the PS2's on the PS2's version */
static const char *const labels[2][MISTER_ACTIONS] = {
    { "UP", "DOWN", "LEFT", "RIGHT", "LIGHT PUNCH", "MEDIUM PUNCH", "HEAVY PUNCH", "LIGHT KICK", "MEDIUM KICK",
      "HEAVY KICK", "L1", "L2", "START", "COIN" },
    { "UP", "DOWN", "LEFT", "RIGHT", "SQUARE", "TRIANGLE", "R1", "CROSS", "CIRCLE", "R2", "L1", "L2", "START",
      "SELECT" },
};

static uint32_t bound_keys[2][MISTER_ACTIONS];

static void key_name(int pl, int a, char *buf, size_t size)
{
    snprintf(buf, size, "mister p%d %s", pl + 1, actions[a].name);
}

static void controls_load(void)
{
    int pl, a, b;

    for (pl = 0; pl < 2; pl++) {
        for (a = 0; a < MISTER_ACTIONS; a++) {
            char key[32];
            const char *v;

            key_name(pl, a, key, sizeof key);
            v = config_get(key);
            bound_keys[pl][a] = actions[a].keys;
            if (v == NULL) {
                continue;
            }
            bound_keys[pl][a] = 0;
            /* the buttons' names, split at commas */
            while (*v != 0) {
                size_t n = strcspn(v, ",");

                for (b = 0; b < BUTTONS; b++) {
                    if (strlen(buttons[b]) == n && strncmp(v, buttons[b], n) == 0) {
                        bound_keys[pl][a] |= 1u << b;
                    }
                }
                v += n;
                v += strspn(v, ", ");
            }
        }
    }
}

static const char *bound(int pl, int a, char *buf, size_t size)
{
    size_t n = 0;
    int b;

    buf[0] = 0;
    for (b = 0; b < BUTTONS && n < size; b++) {
        if (bound_keys[pl][a] & (1u << b)) {
            n += (size_t)snprintf(buf + n, size - n, "%s%s", n > 0 ? ", " : "", buttons[b]);
        }
    }
    return buf;
}

static void controls_save(void)
{
    int pl, a;

    for (pl = 0; pl < 2; pl++) {
        for (a = 0; a < MISTER_ACTIONS; a++) {
            char key[32], value[200];
            const char *now;

            key_name(pl, a, key, sizeof key);
            now = config_get(key);
            if (bound_keys[pl][a] == actions[a].keys && now == NULL) {
                continue;
            }
            bound(pl, a, value, sizeof value);
            if (value[0] == 0) {
                snprintf(value, sizeof value, "none");
            }
            if (now == NULL || strcmp(now, value) != 0) {
                config_set(key, value);
            }
        }
    }
}

uint16_t mister_controls_read(int pl, uint32_t held)
{
    uint16_t pad = 0;
    int a;

    for (a = 0; a < MISTER_ACTIONS; a++) {
        if (held & bound_keys[pl][a]) {
            pad |= actions[a].bit;
        }
    }
    return pad;
}

/* ---- the rows ---- */

static const char *const sounds[] = { "on", "off" };
static const char *const stereos[] = { "off", "on" };
static const char *const filters[] = { "linear", "nearest" };
static const char *const net_modes[] = { "rollback", "delay" };
static const char *const net_delays[] = { "auto", "auto_delay", "auto_rollback", "0", "1", "2", "3", "4", "5", "6",
                                          "7", "8", "9", "10" };
static const char *const net_shows[] = { "all", "ping", "names", "off" };

enum { ROW_SOUND, ROW_STEREO, ROW_VOLUME, ROW_FILTER, ROW_WORDS, ROW_TEST, ROW_RESTART, ROW_EXIT, ROW_LOBBY, ROW_HOST,
       ROW_JOIN_LAN, ROW_NET_MODE, ROW_NET_DELAY, ROW_NET_STATS };
enum { ASK_TEST = 1, ASK_RESTART, ASK_EXIT, ASK_LOBBY, ASK_HOST, ASK_JOIN_LAN };

#define WORDS(w) w, (int)(sizeof w / sizeof w[0])
static const MENU_ROW rows[] = {
    { ROW_FILTER, MENU_PAGE_DISPLAY, "FILTER", "SCREEN", LOOK_SCREEN, "filter", WORDS(filters) },
    { ROW_SOUND, MENU_PAGE_SOUND, "SOUND*", "SOUND", LOOK_SOUND, "sound", WORDS(sounds), MENU_NEXT_START },
    { ROW_STEREO, MENU_PAGE_SOUND, "STEREO", NULL, 0, "stereo", WORDS(stereos) },
    { ROW_VOLUME, MENU_PAGE_SOUND, "VOLUME", NULL, 0, NULL, NULL, 0, MENU_METER },
    { ROW_WORDS, MENU_PAGE_SETTINGS, words_row, "", LOOK_GAME },
    { ROW_TEST, MENU_PAGE_SETTINGS, "TEST MENU", "GAME", LOOK_GAME, NULL, NULL, 0, MENU_DO, ASK_TEST },
    { ROW_RESTART, MENU_PAGE_SETTINGS, "RESTART THE GAME", NULL, 0, NULL, NULL, 0, MENU_DO, ASK_RESTART },
    { ROW_EXIT, MENU_PAGE_SETTINGS, "EXIT THE GAME", NULL, 0, NULL, NULL, 0, MENU_DO, ASK_EXIT },
    { ROW_LOBBY, MENU_PAGE_NETPLAY, "PLAY ONLINE", "PLAY", LOOK_NETPLAY, NULL, NULL, 0, MENU_DO, ASK_LOBBY },
    { ROW_HOST, MENU_PAGE_NETPLAY, "HOST", NULL, 0, NULL, NULL, 0, MENU_DO, ASK_HOST },
    { ROW_JOIN_LAN, MENU_PAGE_NETPLAY, "JOIN LAN", NULL, 0, NULL, NULL, 0, MENU_DO, ASK_JOIN_LAN },
    { ROW_NET_MODE, MENU_PAGE_NETPLAY, "PLAY", "NEXT SESSION", LOOK_NETPLAY, "net_mode", WORDS(net_modes) },
    { ROW_NET_DELAY, MENU_PAGE_NETPLAY, "DELAY", NULL, 0, "net_delay", WORDS(net_delays) },
    { ROW_NET_STATS, MENU_PAGE_NETPLAY, "SHOW STATS", NULL, 0, "net_stats", WORDS(net_shows) },
};

static int volume = 100, linear = 1;
static int test_frames;
static int go = MISTER_GO_ON;
static int session; /* MISTER_NET_* asked for */

static int arcade(void)
{
    return front_program == FRONT_ARCADE;
}

static int visible(int id)
{
    return id != ROW_TEST || arcade();
}

static const char *value(int id, char *buf, size_t size)
{
    if (id == ROW_VOLUME) {
        snprintf(buf, size, "%3d", volume); /* three wide, so the meter after it stays put */
        return buf;
    }
    if (id == ROW_WORDS) {
        return words_own(words_japanese());
    }
    if (id == ROW_LOBBY) {
        return "FIND SOMEONE TO PLAY";
    }
    if (id == ROW_HOST) {
        return "THEY JOIN WITH YOUR CODE";
    }
    if (id == ROW_JOIN_LAN) {
        return "THE FIRST HOST ON THIS NETWORK";
    }
    if (id == ROW_STEREO) {
        return config_word("stereo", stereos, 2) == stereos[1] ? "always" : "as the game says";
    }
    return NULL;
}

static void set_volume(int v)
{
    char text[8];

    volume = v < 0 ? 0 : v > 100 ? 100 : v;
    mister_audio_volume(volume);
    snprintf(text, sizeof text, "%d", volume);
    config_set("volume", text);
}

static void turn(int id, int way)
{
    if (id == ROW_VOLUME) {
        set_volume((volume + 2) / 5 * 5 + way * 5);
    } else if (id == ROW_WORDS) {
        words_turn();
    }
}

static void changed(int id)
{
    if (id == ROW_FILTER) {
        linear = config_word("filter", filters, 2) == filters[0];
    } else if (id == ROW_STEREO) {
        snd_force_stereo(config_word("stereo", stereos, 2) == stereos[1]);
    }
}

static void reset(int id)
{
    if (id == ROW_VOLUME) {
        set_volume(100);
    }
}

static int level(int id)
{
    return id == ROW_VOLUME ? volume : 0;
}

static const char *label(int a)
{
    return labels[!arcade()][a];
}

static const char *pad(int pl)
{
    (void)pl;
    return "AS THE OSD DEFINES IT";
}

/* a control capturing: the next button pressed is the row's; START held a moment finishes, SELECT held skips */
static int capture_pl, capture_row = -1;
static uint32_t held_key;
static int held_frames;

static void capture(int pl, int a)
{
    capture_pl = pl;
    capture_row = a;
    held_key = 0;
}

static const char *capture_text(void)
{
    int holding = held_key != 0 && held_frames >= HOLD_FRAMES;

    return holding && held_key == B(START)    ? "FINISH"
           : holding && held_key == B(SELECT) ? "SKIP"
                                              : "PRESS A BUTTON";
}

static void defaults(int pl, int a)
{
    bound_keys[pl][a] = actions[a].keys;
}

static void closed(void)
{
    controls_save();
}

static const MENU_HOOKS hooks = {
    rows, (int)(sizeof rows / sizeof rows[0]), visible, NULL, NULL, value, turn, changed, reset, NULL, level,
    2, MISTER_ACTIONS, label, bound, pad, capture, capture_text, defaults, closed,
    { "UP/DOWN CHOOSE  LEFT/RIGHT CHANGE  L1/R1 PAGE", "CROSS SELECT   CIRCLE DONE",
      "UP/DOWN CHOOSE  LEFT/RIGHT PLAYER  L1/R1 PAGE", "CROSS SET FROM HERE  TRIANGLE RESET  CIRCLE DONE",
      "EACH CONTROL IN TURN, DOWN TO THE LAST", "SKIP: HOLD SELECT   FINISH: HOLD START" },
    NULL, NULL, NULL, NULL,
};

void mister_menu_init(void)
{
    const char *v = config_get("volume");

    volume = v != NULL ? atoi(v) : 100;
    volume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    changed(ROW_FILTER);
    if (config_word("sound", sounds, 2) == sounds[1]) {
        snd_disable();
    }
    if (config_word("stereo", stereos, 2) == stereos[1]) {
        snd_force_stereo(1);
    }
    controls_load();
    words_offer(0);
    menu_init(&hooks);
}

void mister_menu_set_volume(int percent)
{
    set_volume(percent);
}

void mister_menu_refresh(void)
{
    changed(ROW_FILTER);
    changed(ROW_STEREO);
}

int mister_menu_linear(void)
{
    return linear;
}

int mister_menu_volume(void)
{
    return volume;
}

/* ---- the pads ---- */

/* the button let go while capturing: set as the row's, or (START or SELECT held a moment) finished or skipped */
static void capture_up(uint32_t key)
{
    int a, long_ = held_frames >= HOLD_FRAMES;

    if (long_ && key == B(START)) {
        menu_capture_end();
        capture_row = -1;
        return;
    }
    if (!(long_ && key == B(SELECT))) {
        for (a = 0; a < MISTER_ACTIONS; a++) {
            bound_keys[capture_pl][a] &= ~key; /* a button is one action's */
        }
        bound_keys[capture_pl][capture_row] = key;
    }
    capture_row++;
    menu_captured();
}

int mister_menu_input(const uint32_t held[2], int asked)
{
    static const struct {
        uint32_t key;
        int button;
    } nav[] = {
        { B(UP), MENU_UP },     { B(DOWN), MENU_DOWN },       { B(LEFT), MENU_LEFT },        { B(RIGHT), MENU_RIGHT },
        { B(CROSS), MENU_OK },  { B(CIRCLE), MENU_BACK },     { B(TRIANGLE), MENU_RESET },   { B(L1), MENU_PAGE_BACK },
        { B(R1), MENU_PAGE_ON },  { B(SQUARE), MENU_LANGUAGE },
    };
    static uint32_t was[2];
    uint32_t down[2], up[2];
    size_t i;
    int pl;

    for (pl = 0; pl < 2; pl++) {
        down[pl] = held[pl] & ~was[pl];
        up[pl] = was[pl] & ~held[pl];
        was[pl] = held[pl];
    }
    if (test_frames > 0) {
        test_frames--;
    }
    host_cabinet = test_frames > 0 ? HOST_CAB_TEST : 0;
    if (!menu_active()) {
        if (asked || ((down[0] | down[1]) & B(MENU))) {
            menu_open((down[1] & B(MENU)) && !(down[0] & B(MENU)) ? 1 : 0);
            return 1;
        }
        return 0;
    }
    if ((down[0] | down[1]) & B(MENU)) {
        menu_close();
    } else if (menu_capturing()) {
        uint32_t mine_down = down[capture_pl] & ((1u << BUTTONS) - 1), mine_up = up[capture_pl];

        if (held_key != 0) {
            held_frames++;
        }
        if (held_key != 0 && (mine_up & held_key)) {
            uint32_t k = held_key;

            held_key = 0;
            capture_up(k);
        } else if (held_key == 0 && mine_down != 0) {
            held_key = mine_down & -mine_down; /* the lowest, if two at once */
            held_frames = 0;
        }
    } else {
        for (i = 0; i < sizeof nav / sizeof nav[0]; i++) {
            if ((down[0] | down[1]) & nav[i].key) {
                menu_button(nav[i].button);
            }
        }
    }
    switch (menu_take_ask()) {
    case ASK_TEST:
        test_frames = TEST_FRAMES;
        break;
    case ASK_RESTART:
        go = MISTER_RESTART;
        break;
    case ASK_EXIT:
        go = MISTER_EXIT;
        break;
    case ASK_LOBBY:
        mister_lobby_open();
        break;
    case ASK_HOST:
        session = MISTER_NET_HOST;
        break;
    case ASK_JOIN_LAN:
        session = MISTER_NET_JOIN_LAN;
        break;
    }
    return menu_active();
}

int mister_menu_go(void)
{
    return go;
}

int mister_menu_session(void)
{
    int was = session;

    session = 0;
    return was;
}

/* ---- the frame ---- */

static uint32_t frame[W * H];

const uint32_t *mister_menu_frame(void)
{
    if (!menu_active()) {
        return NULL;
    }
    memset(frame, 0, sizeof frame);
    menu_draw(frame, W, H);
    return frame;
}
