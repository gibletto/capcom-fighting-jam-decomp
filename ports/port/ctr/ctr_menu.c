/*
 * ctr_menu.c  The 3DS's menu (port/front/menu.c) on the bottom screen, opened by touching it: the 3DS's rows (the
 * renderer, the picture's scale, the sound and its volume; the arcade's test menu, the way out), the buttons and the
 * touch screen as the menu's buttons and pointer, and the controls, each set from a 3DS button and kept in cfj.cfg.
 * The game waits while it's open. Its look is menu.c's half one, the bottom screen being 320 by 240.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <3ds.h>

#include "ctr_audio.h"
#include "ctr_menu.h"
#include "ctr_video.h"
#include "front.h"
#include "host.h"
#include "menu.h"
#include "menu_look.h"
#include "menu_words.h"

#define W 320
#define H 240
#define TEST_FRAMES 6 /* the test switch held this long */

/* ---- the controls: each action's 3DS buttons ---- */

typedef struct {
    const char *name; /* cfj.cfg's word, the menu's too */
    u32 key;
} BUTTON;

static const BUTTON buttons[] = {
    { "A", KEY_A },           { "B", KEY_B },           { "X", KEY_X },           { "Y", KEY_Y },
    { "L", KEY_L },           { "R", KEY_R },           { "ZL", KEY_ZL },         { "ZR", KEY_ZR },
    { "START", KEY_START },   { "SELECT", KEY_SELECT }, { "D-UP", KEY_DUP },      { "D-DOWN", KEY_DDOWN },
    { "D-LEFT", KEY_DLEFT },  { "D-RIGHT", KEY_DRIGHT }, { "PAD UP", KEY_CPAD_UP }, { "PAD DOWN", KEY_CPAD_DOWN },
    { "PAD LEFT", KEY_CPAD_LEFT }, { "PAD RIGHT", KEY_CPAD_RIGHT }, { "STICK UP", KEY_CSTICK_UP },
    { "STICK DOWN", KEY_CSTICK_DOWN }, { "STICK LEFT", KEY_CSTICK_LEFT }, { "STICK RIGHT", KEY_CSTICK_RIGHT },
};
#define BUTTONS ((int)(sizeof buttons / sizeof buttons[0]))

/* the actions: a DUALSHOCK 2's (on the arcade, its switches: namco_host.c), as the PC's */
static const struct {
    const char *name;
    uint16_t bit;
    u32 keys; /* the default */
} actions[CTR_ACTIONS] = {
    { "up", HOST_PAD_UP, KEY_DUP | KEY_CPAD_UP },
    { "down", HOST_PAD_DOWN, KEY_DDOWN | KEY_CPAD_DOWN },
    { "left", HOST_PAD_LEFT, KEY_DLEFT | KEY_CPAD_LEFT },
    { "right", HOST_PAD_RIGHT, KEY_DRIGHT | KEY_CPAD_RIGHT },
    { "square", HOST_PAD_SQUARE, KEY_Y },
    { "triangle", HOST_PAD_TRIANGLE, KEY_X },
    { "r1", HOST_PAD_R1, KEY_R },
    { "cross", HOST_PAD_CROSS, KEY_B },
    { "circle", HOST_PAD_CIRCLE, KEY_A },
    { "r2", HOST_PAD_R2, KEY_ZR },
    { "l1", HOST_PAD_L1, KEY_L },
    { "l2", HOST_PAD_L2, KEY_ZL },
    { "start", HOST_PAD_START, KEY_START },
    { "select", HOST_PAD_SELECT, KEY_SELECT },
};

/* the arcade's names for them, the PS2's on the PS2's version */
static const char *const labels[2][CTR_ACTIONS] = {
    { "UP", "DOWN", "LEFT", "RIGHT", "LIGHT PUNCH", "MEDIUM PUNCH", "HEAVY PUNCH", "LIGHT KICK", "MEDIUM KICK",
      "HEAVY KICK", "L1", "L2", "START", "COIN" },
    { "UP", "DOWN", "LEFT", "RIGHT", "SQUARE", "TRIANGLE", "R1", "CROSS", "CIRCLE", "R2", "L1", "L2", "START",
      "SELECT" },
};

static u32 bound_keys[CTR_ACTIONS];

static void key_name(int a, char *buf, size_t size)
{
    snprintf(buf, size, "3ds %s", actions[a].name);
}

void ctr_controls_load(void)
{
    int a, b;

    for (a = 0; a < CTR_ACTIONS; a++) {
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

    for (a = 0; a < CTR_ACTIONS; a++) {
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

uint16_t ctr_controls_read(u32 held)
{
    uint16_t pad = 0;
    int a;

    for (a = 0; a < CTR_ACTIONS; a++) {
        if (held & bound_keys[a]) {
            pad |= actions[a].bit;
        }
    }
    return pad;
}

/* ---- the rows ---- */

static const char *const renderers[] = { "gpu", "soft" };
static const char *const scales[] = { "fit", "stretch" };
static const char *const sounds[] = { "on", "off" };

enum { ROW_RENDERER, ROW_SCALE, ROW_SOUND, ROW_VOLUME, ROW_WORDS, ROW_TEST, ROW_EXIT };
enum { ASK_TEST = 1, ASK_EXIT };

#define WORDS(w) w, (int)(sizeof w / sizeof w[0])
static const MENU_ROW rows[] = {
    { ROW_RENDERER, MENU_PAGE_DISPLAY, "RENDERER*", "SCREEN", LOOK_SCREEN, "renderer", WORDS(renderers),
      MENU_NEXT_START },
    { ROW_SCALE, MENU_PAGE_DISPLAY, "SCALE", NULL, 0, "scale", WORDS(scales) },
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
    if (id == ROW_RENDERER) {
        return !strcmp(host_render, "exact"); /* (the soft picture is GS memory's: a native program has the GPU's only) */
    }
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
    ctr_audio_volume(volume);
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
    if (id == ROW_SCALE) {
        ctr_video_scale(config_word("scale", scales, 2) == scales[1] ? CTR_SCALE_STRETCH : CTR_SCALE_ASPECT);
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
    return "3DS";
}

/* a control capturing: the next button pressed is the row's; START held a moment finishes, SELECT held skips */
enum { HOLD_TICKS = 500 * (SYSCLOCK_ARM11 / 1000) };
static int capture_row = -1;
static u32 held_key;
static u64 held_at;

static void capture(int pl, int a)
{
    (void)pl;
    capture_row = a;
    held_key = 0;
}

static const char *capture_text(void)
{
    int holding = held_key != 0 && svcGetSystemTick() - held_at >= HOLD_TICKS;

    return holding && held_key == KEY_START ? "FINISH" : holding && held_key == KEY_SELECT ? "SKIP" : "PRESS A BUTTON";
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
    rows, (int)(sizeof rows / sizeof rows[0]), visible, NULL, NULL, value, turn, changed, reset, NULL, level,
    1, CTR_ACTIONS, label, bound, pad, capture, capture_text, defaults, closed,
    { "UP/DOWN CHOOSE  LEFT/RIGHT CHANGE  L/R PAGE", "A SELECT   B DONE",
      "UP/DOWN CHOOSE  L/R PAGE", "A SET FROM HERE   Y DEFAULT   B DONE",
      "EACH CONTROL IN TURN, DOWN TO THE LAST", "SKIP: HOLD SELECT   FINISH: HOLD START" },
    NULL, NULL, NULL, NULL,
};

/* the 3DS's own language is Japanese */
static int system_japanese(void)
{
    u8 lang = CFG_LANGUAGE_EN;

    if (R_SUCCEEDED(cfguInit())) {
        if (R_FAILED(CFGU_GetSystemLanguage(&lang))) {
            lang = CFG_LANGUAGE_EN;
        }
        cfguExit();
    }
    return lang == CFG_LANGUAGE_JP;
}

void ctr_menu_init(void)
{
    const char *v = config_get("volume");

    volume = v != NULL ? atoi(v) : 100;
    volume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    ctr_audio_volume(volume);
    ctr_controls_load();
    words_offer(system_japanese());
    menu_init(&hooks);
}

/* ---- the buttons and the touch screen ---- */

/* the button let go while capturing: set as the row's, or (START or SELECT held a moment) finished or skipped */
static void capture_up(u32 key)
{
    int a, long_ = svcGetSystemTick() - held_at >= HOLD_TICKS;

    if (long_ && key == KEY_START) {
        menu_capture_end();
        capture_row = -1;
        return;
    }
    if (!(long_ && key == KEY_SELECT)) {
        for (a = 0; a < CTR_ACTIONS; a++) {
            bound_keys[a] &= ~key; /* a button is one action's */
        }
        bound_keys[capture_row] = key;
    }
    capture_row++;
    menu_captured();
}

int ctr_menu_input(u32 down, u32 up, u32 held)
{
    static const struct {
        u32 key;
        int button;
    } nav[] = {
        { KEY_DUP | KEY_CPAD_UP, MENU_UP },       { KEY_DDOWN | KEY_CPAD_DOWN, MENU_DOWN },
        { KEY_DLEFT | KEY_CPAD_LEFT, MENU_LEFT }, { KEY_DRIGHT | KEY_CPAD_RIGHT, MENU_RIGHT },
        { KEY_A, MENU_OK },                       { KEY_B, MENU_BACK },
        { KEY_Y, MENU_RESET },                    { KEY_L, MENU_PAGE_BACK },
        { KEY_R, MENU_PAGE_ON },                  { KEY_X, MENU_LANGUAGE },
    };
    touchPosition t;
    size_t i;

    if (test_frames > 0) {
        test_frames--;
    }
    host_cabinet = test_frames > 0 ? HOST_CAB_TEST : 0;
    if (!menu_active()) {
        if (down & KEY_TOUCH) {
            menu_open(0);
            return 1;
        }
        return 0;
    }
    hidTouchRead(&t);
    if (held & KEY_TOUCH) {
        menu_point(t.px, t.py, (down & KEY_TOUCH) ? 1 : 0);
    }
    if (menu_capturing()) {
        u32 game_keys = 0;
        int b;

        for (b = 0; b < BUTTONS; b++) {
            game_keys |= buttons[b].key;
        }
        if (held_key != 0 && (up & held_key)) {
            u32 k = held_key;

            held_key = 0;
            capture_up(k);
        } else if (held_key == 0 && (down & game_keys)) {
            held_key = down & game_keys & -(down & game_keys); /* the lowest, if two at once */
            held_at = svcGetSystemTick();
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
    return menu_active();
}

int ctr_menu_exit_asked(void)
{
    return exit_asked;
}

/* ---- the bottom screen ---- */

static uint32_t frame[W * H];
static int shown; /* the menu on the bottom screen now */

void ctr_menu_draw(void)
{
    u16 *fb;
    int x, y;

    if (!menu_active()) {
        if (shown) {
            shown = 0;
            consoleClear(); /* the log's screen again */
        }
        return;
    }
    memset(frame, 0, sizeof frame);
    menu_draw(frame, W, H);
    /* RGB565, the screen's columns from the bottom up */
    fb = (u16 *)gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    for (x = 0; x < W; x++) {
        u16 *col = fb + x * H;

        for (y = 0; y < H; y++) {
            uint32_t c = frame[y * W + x];

            col[H - 1 - y] = (u16)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F));
        }
    }
    gfxFlushBuffers();
    shown = 1;
}

int ctr_menu_shot(const char *path)
{
    if (!menu_active()) {
        return 0;
    }
    return host_write_bmp(path, frame, W, H);
}
