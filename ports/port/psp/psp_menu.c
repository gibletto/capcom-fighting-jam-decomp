/*
 * psp_menu.c  The PSP's menu (port/front/menu.c) over the picture, opened by SELECT and START together: the PSP's
 * rows (the renderer, the picture's scale, the sound and its volume; the arcade's test menu, the way out), the
 * buttons as the menu's, and the controls, each set from a PSP button and kept in cfj.cfg. The game waits while it's
 * open. Its look is menu.c's half one, the screen being 480 by 272.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pspctrl.h>
#include <pspkernel.h>
#include <psputility.h>

#include "front.h"
#include "host.h"
#include "menu.h"
#include "menu_look.h"
#include "menu_words.h"
#include "psp_audio.h"
#include "psp_menu.h"
#include "psp_video.h"

#define TEST_FRAMES 6 /* the test switch held this long */
#define HOLD_US 500000 /* START or SELECT held this long while capturing: finish, skip */

/* the analogue stick's directions, as buttons of their own (above the PSP's) */
enum { STICK_UP = 1u << 28, STICK_DOWN = 1u << 29, STICK_LEFT = 1u << 30, STICK_RIGHT = 1u << 31 };

/* ---- the controls: each action's PSP buttons ---- */

typedef struct {
    const char *name; /* cfj.cfg's word, the menu's too */
    unsigned key;
} BUTTON;

static const BUTTON buttons[] = {
    { "CROSS", PSP_CTRL_CROSS },     { "CIRCLE", PSP_CTRL_CIRCLE },     { "SQUARE", PSP_CTRL_SQUARE },
    { "TRIANGLE", PSP_CTRL_TRIANGLE }, { "L", PSP_CTRL_LTRIGGER },      { "R", PSP_CTRL_RTRIGGER },
    { "START", PSP_CTRL_START },     { "SELECT", PSP_CTRL_SELECT },     { "UP", PSP_CTRL_UP },
    { "DOWN", PSP_CTRL_DOWN },       { "LEFT", PSP_CTRL_LEFT },         { "RIGHT", PSP_CTRL_RIGHT },
    { "STICK UP", STICK_UP },        { "STICK DOWN", STICK_DOWN },      { "STICK LEFT", STICK_LEFT },
    { "STICK RIGHT", STICK_RIGHT },
};
#define BUTTONS ((int)(sizeof buttons / sizeof buttons[0]))

/* the actions: a DUALSHOCK 2's (on the arcade, its switches: namco_host.c), as the PC's. The defaults: the face
   buttons as they are, R and L the third punch and kick (R1, R2), the stick as the directions */
static const struct {
    const char *name;
    uint16_t bit;
    unsigned keys; /* the default */
} actions[PSP_ACTIONS] = {
    { "up", HOST_PAD_UP, PSP_CTRL_UP | STICK_UP },
    { "down", HOST_PAD_DOWN, PSP_CTRL_DOWN | STICK_DOWN },
    { "left", HOST_PAD_LEFT, PSP_CTRL_LEFT | STICK_LEFT },
    { "right", HOST_PAD_RIGHT, PSP_CTRL_RIGHT | STICK_RIGHT },
    { "square", HOST_PAD_SQUARE, PSP_CTRL_SQUARE },
    { "triangle", HOST_PAD_TRIANGLE, PSP_CTRL_TRIANGLE },
    { "r1", HOST_PAD_R1, PSP_CTRL_RTRIGGER },
    { "cross", HOST_PAD_CROSS, PSP_CTRL_CROSS },
    { "circle", HOST_PAD_CIRCLE, PSP_CTRL_CIRCLE },
    { "r2", HOST_PAD_R2, PSP_CTRL_LTRIGGER },
    { "l1", HOST_PAD_L1, 0 },
    { "l2", HOST_PAD_L2, 0 },
    { "start", HOST_PAD_START, PSP_CTRL_START },
    { "select", HOST_PAD_SELECT, PSP_CTRL_SELECT },
};

/* the arcade's names for them, the PS2's on the PS2's version */
static const char *const labels[2][PSP_ACTIONS] = {
    { "UP", "DOWN", "LEFT", "RIGHT", "LIGHT PUNCH", "MEDIUM PUNCH", "HEAVY PUNCH", "LIGHT KICK", "MEDIUM KICK",
      "HEAVY KICK", "L1", "L2", "START", "COIN" },
    { "UP", "DOWN", "LEFT", "RIGHT", "SQUARE", "TRIANGLE", "R1", "CROSS", "CIRCLE", "R2", "L1", "L2", "START",
      "SELECT" },
};

static unsigned bound_keys[PSP_ACTIONS];

static void key_name(int a, char *buf, size_t size)
{
    snprintf(buf, size, "psp %s", actions[a].name);
}

static void controls_load(void)
{
    int a, b;

    for (a = 0; a < PSP_ACTIONS; a++) {
        char key[32];
        const char *v;

        key_name(a, key, sizeof key);
        v = config_get(key);
        bound_keys[a] = actions[a].keys;
        if (v == NULL) {
            continue;
        }
        bound_keys[a] = 0;
        /* the buttons' names, split at commas */
        while (*v != 0) {
            size_t n = strcspn(v, ",");

            for (b = 0; b < BUTTONS; b++) {
                if (strlen(buttons[b].name) == n && strncmp(v, buttons[b].name, n) == 0) {
                    bound_keys[a] |= buttons[b].key;
                }
            }
            v += n;
            v += strspn(v, ", ");
        }
    }
}

static const char *bound(int pl, int a, char *buf, size_t size)
{
    size_t n = 0;
    int b;

    (void)pl;
    buf[0] = 0;
    for (b = 0; b < BUTTONS && n < size; b++) {
        if (bound_keys[a] & buttons[b].key) {
            n += (size_t)snprintf(buf + n, size - n, "%s%s", n > 0 ? ", " : "", buttons[b].name);
        }
    }
    return buf;
}

static void controls_save(void)
{
    int a;

    for (a = 0; a < PSP_ACTIONS; a++) {
        char key[32], value[200];
        const char *now;

        key_name(a, key, sizeof key);
        now = config_get(key);
        if (bound_keys[a] == actions[a].keys && now == NULL) {
            continue;
        }
        bound(0, a, value, sizeof value);
        if (value[0] == 0) {
            snprintf(value, sizeof value, "none");
        }
        if (now == NULL || strcmp(now, value) != 0) {
            config_set(key, value);
        }
    }
}

/* the buttons held, the stick's directions among them */
static unsigned held_keys(const SceCtrlData *pad)
{
    unsigned k = pad->Buttons & 0xFFFF;

    k |= pad->Lx < 64 ? STICK_LEFT : pad->Lx > 192 ? STICK_RIGHT : 0;
    k |= pad->Ly < 64 ? STICK_UP : pad->Ly > 192 ? STICK_DOWN : 0;
    return k;
}

/* ---- the rows ---- */

static const char *const renderers[] = { "gu", "soft" };
static const char *const scales[] = { "aspect", "stretch" };
static const char *const sounds[] = { "on", "off" };

enum { ROW_RENDERER, ROW_SCALE, ROW_SOUND, ROW_VOLUME, ROW_WORDS, ROW_TEST, ROW_EXIT };
enum { ASK_TEST = 1, ASK_EXIT };

#define WORDS(w) w, (int)(sizeof w / sizeof w[0])
static const MENU_ROW rows[] = {
    { ROW_RENDERER, MENU_PAGE_DISPLAY, "RENDERER*", "SCREEN", LOOK_SCREEN, "renderer", WORDS(renderers),
      MENU_NEXT_START },
    { ROW_SCALE, MENU_PAGE_DISPLAY, "SCALE*", NULL, 0, "scale", WORDS(scales), MENU_NEXT_START },
    { ROW_SOUND, MENU_PAGE_SOUND, "SOUND*", "SOUND", LOOK_SOUND, "sound", WORDS(sounds), MENU_NEXT_START },
    { ROW_VOLUME, MENU_PAGE_SOUND, "VOLUME", NULL, 0, NULL, NULL, 0, MENU_METER },
    { ROW_WORDS, MENU_PAGE_SETTINGS, words_row, "", LOOK_GAME },
    { ROW_TEST, MENU_PAGE_SETTINGS, "TEST MENU", "GAME", LOOK_GAME, NULL, NULL, 0, MENU_DO, ASK_TEST },
    { ROW_EXIT, MENU_PAGE_SETTINGS, "EXIT THE GAME", NULL, 0, NULL, NULL, 0, MENU_DO, ASK_EXIT },
};

static int volume = 100;
static int test_frames;
static int exit_asked;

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
    if (id == ROW_WORDS) {
        return words_own(words_japanese());
    }
    if (id == ROW_VOLUME) {
        snprintf(buf, size, "%3d", volume); /* three wide, so the meter after it stays put */
        return buf;
    }
    return NULL;
}

static void set_volume(int v)
{
    char text[8];

    volume = v < 0 ? 0 : v > 100 ? 100 : v;
    psp_audio_volume(volume);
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
    return "PSP";
}

/* a control capturing: the next button pressed is the row's; START held a moment finishes, SELECT held skips */
static int capture_row = -1;
static unsigned held_key;
static SceInt64 held_at;

static void capture(int pl, int a)
{
    (void)pl;
    capture_row = a;
    held_key = 0;
}

static const char *capture_text(void)
{
    int holding = held_key != 0 && sceKernelGetSystemTimeWide() - held_at >= HOLD_US;

    return holding && held_key == PSP_CTRL_START    ? "FINISH"
           : holding && held_key == PSP_CTRL_SELECT ? "SKIP"
                                                     : "PRESS A BUTTON";
}

static void defaults(int pl, int a)
{
    (void)pl;
    bound_keys[a] = actions[a].keys;
}

static void closed(void)
{
    controls_save();
}

static const MENU_HOOKS hooks = {
    rows, (int)(sizeof rows / sizeof rows[0]), visible, NULL, NULL, value, turn, NULL, reset, NULL, level,
    1, PSP_ACTIONS, label, bound, pad, capture, capture_text, defaults, closed,
    { "UP/DOWN CHOOSE  LEFT/RIGHT CHANGE  L/R PAGE", "CROSS SELECT   CIRCLE DONE",
      "UP/DOWN CHOOSE  L/R PAGE", "CROSS SET FROM HERE   TRIANGLE DEFAULT   CIRCLE DONE",
      "EACH CONTROL IN TURN, DOWN TO THE LAST", "SKIP: HOLD SELECT   FINISH: HOLD START" },
    NULL, NULL, NULL, NULL,
};

void psp_menu_init(void)
{
    const char *v = config_get("volume");
    int lang;

    volume = v != NULL ? atoi(v) : 100;
    volume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    controls_load();
    if (sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &lang) != 0) {
        lang = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
    }
    words_offer(lang == PSP_SYSTEMPARAM_LANGUAGE_JAPANESE);
    menu_init(&hooks);
}

int psp_menu_volume(void)
{
    return volume;
}

/* ---- the buttons ---- */

/* the button let go while capturing: set as the row's, or (START or SELECT held a moment) finished or skipped */
static void capture_up(unsigned key)
{
    int a, long_ = sceKernelGetSystemTimeWide() - held_at >= HOLD_US;

    if (long_ && key == PSP_CTRL_START) {
        menu_capture_end();
        capture_row = -1;
        return;
    }
    if (!(long_ && key == PSP_CTRL_SELECT)) {
        for (a = 0; a < PSP_ACTIONS; a++) {
            bound_keys[a] &= ~key; /* a button is one action's */
        }
        bound_keys[capture_row] = key;
    }
    capture_row++;
    menu_captured();
}

uint16_t psp_menu_pad(void)
{
    static const struct {
        unsigned key;
        int button;
    } nav[] = {
        { PSP_CTRL_UP | STICK_UP, MENU_UP },       { PSP_CTRL_DOWN | STICK_DOWN, MENU_DOWN },
        { PSP_CTRL_LEFT | STICK_LEFT, MENU_LEFT }, { PSP_CTRL_RIGHT | STICK_RIGHT, MENU_RIGHT },
        { PSP_CTRL_CROSS, MENU_OK },               { PSP_CTRL_CIRCLE, MENU_BACK },
        { PSP_CTRL_TRIANGLE, MENU_RESET },         { PSP_CTRL_LTRIGGER, MENU_PAGE_BACK },
        { PSP_CTRL_RTRIGGER, MENU_PAGE_ON },
    };
    static unsigned was;
    SceCtrlData data;
    unsigned held, down, up;
    uint16_t out = 0;
    size_t i;
    int a;

    sceCtrlPeekBufferPositive(&data, 1);
    held = held_keys(&data);
    down = held & ~was;
    up = was & ~held;
    was = held;
    if (test_frames > 0) {
        test_frames--;
    }
    host_cabinet = test_frames > 0 ? HOST_CAB_TEST : 0;
    if (!menu_active()) {
        if ((held & (PSP_CTRL_SELECT | PSP_CTRL_START)) == (PSP_CTRL_SELECT | PSP_CTRL_START) &&
            (down & (PSP_CTRL_SELECT | PSP_CTRL_START))) {
            menu_open(0);
            return 0;
        }
        for (a = 0; a < PSP_ACTIONS; a++) {
            if (held & bound_keys[a]) {
                out |= actions[a].bit;
            }
        }
        return out;
    }
    if (menu_capturing()) {
        unsigned game_keys = 0;
        int b;

        for (b = 0; b < BUTTONS; b++) {
            game_keys |= buttons[b].key;
        }
        if (held_key != 0 && (up & held_key)) {
            unsigned k = held_key;

            held_key = 0;
            capture_up(k);
        } else if (held_key == 0 && (down & game_keys)) {
            held_key = down & game_keys & -(down & game_keys); /* the lowest, if two at once */
            held_at = sceKernelGetSystemTimeWide();
        }
    } else {
        for (i = 0; i < sizeof nav / sizeof nav[0]; i++) {
            if (down & nav[i].key) {
                menu_button(nav[i].button);
            }
        }
    }
    switch (menu_take_ask()) {
    case ASK_TEST:
        test_frames = TEST_FRAMES;
        break;
    case ASK_EXIT:
        exit_asked = 1;
        break;
    }
    return 0;
}

int psp_menu_exit_asked(void)
{
    return exit_asked;
}
