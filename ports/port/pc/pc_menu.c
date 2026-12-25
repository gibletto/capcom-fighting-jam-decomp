/*
 * pc_menu.c  F1's menu on the PC (port/front/menu.c): the PC's rows (the renderer, the scaling, the filter, the
 * CRTC, full screen, vsync, the sound's output; the version, the memory card, the arcade's test menu; NETPLAY's
 * sessions (pc_net.c) and their settings), the keys, the controllers and the mouse as the
 * menu's buttons and pointer, and a control set from a key, a button or a stick
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "menu.h"
#include "menu_look.h"
#include "menu_words.h"
#include "net_code.h"
#include "net_opts.h"
#include "net_play.h"
#include "pc_audio.h"
#include "pc_front.h"
#include "pc_input.h"
#include "pc_menu.h"
#include "snd.h"
#include "update_check.h"

/* the arcade's names for the buttons, the PS2's on the PS2's versions */
static const char *const labels[2][ACTIONS] = {
    { "UP", "DOWN", "LEFT", "RIGHT", "LIGHT PUNCH", "MEDIUM PUNCH", "HEAVY PUNCH", "LIGHT KICK", "MEDIUM KICK",
      "HEAVY KICK", "L1", "L2", "START", "COIN" },
    { "UP", "DOWN", "LEFT", "RIGHT", "SQUARE", "TRIANGLE", "R1", "CROSS", "CIRCLE", "R2", "L1", "L2", "START",
      "SELECT" },
};

static const char *const scales[] = { "fit", "integer", "stretch" };
static const char *const filters[] = { "smooth", "sharp", "pixel" };
static const char *const crtcs[] = { "sharp", "merge" };
static const char *const syncs[] = { "auto", "on", "off" };
static const char *const renderers[] = { "gpu", "gl", "exact", "soft" };
static const char *const resolutions[] = { "auto", "1", "2", "3", "4", "5", "6", "7", "8" };
static const char *const sounds[] = { "on", "off" };
static const char *const stereos[] = { "off", "on" };
static const char *const net_modes[] = { "rollback", "delay" };
static const char *const net_delays[] = { "auto", "auto_delay", "auto_rollback", "0", "1", "2", "3", "4", "5", "6",
                                          "7", "8", "9", "10" };

static const char *const net_shows[] = { "all", "ping", "names", "off" };

enum {
    ROW_RENDERER, ROW_RESOLUTION, ROW_SCALE, ROW_FILTER, ROW_CRTC, ROW_FULL, ROW_VSYNC, ROW_SOUND, ROW_OUTPUT,
    ROW_STEREO, ROW_VOLUME, ROW_VERSION, ROW_CARD, ROW_TEST, ROW_RESTART, ROW_UPDATE, ROW_CHECK, ROW_DONE, ROW_EXIT, ROW_WORDS,
    ROW_ONLINE, ROW_HOST, ROW_JOIN_LAN, ROW_JOIN_COPIED, ROW_PEER, ROW_PING, ROW_CODE, ROW_LEAVE, ROW_NET_MODE, ROW_NET_DELAY,
    ROW_NET_STATS
};

#define WORDS(w) w, (int)(sizeof w / sizeof w[0])
static const MENU_ROW rows[] = {
    { ROW_RENDERER, MENU_PAGE_DISPLAY, "RENDERER*", "SCREEN", LOOK_SCREEN, "renderer", WORDS(renderers),
      MENU_NEXT_START },
    { ROW_RESOLUTION, MENU_PAGE_DISPLAY, "RESOLUTION", NULL, 0, "resolution", WORDS(resolutions) },
    { ROW_SCALE, MENU_PAGE_DISPLAY, "SCALE", NULL, 0, "scale", WORDS(scales) },
    { ROW_FILTER, MENU_PAGE_DISPLAY, "FILTER", NULL, 0, "filter", WORDS(filters) },
    { ROW_CRTC, MENU_PAGE_DISPLAY, "CRTC", NULL, 0, "crtc", WORDS(crtcs) },
    { ROW_FULL, MENU_PAGE_DISPLAY, "FULL SCREEN" },
    { ROW_VSYNC, MENU_PAGE_DISPLAY, "VSYNC*", NULL, 0, "vsync", WORDS(syncs), MENU_NEXT_START },
    { ROW_SOUND, MENU_PAGE_SOUND, "SOUND*", "SOUND", LOOK_SOUND, "sound", WORDS(sounds), MENU_NEXT_START },
    { ROW_OUTPUT, MENU_PAGE_SOUND, "OUTPUT" },
    { ROW_STEREO, MENU_PAGE_SOUND, "STEREO", NULL, 0, "stereo", WORDS(stereos) },
    { ROW_VOLUME, MENU_PAGE_SOUND, "VOLUME", NULL, 0, NULL, NULL, 0, MENU_METER },
    { ROW_WORDS, MENU_PAGE_SETTINGS, words_row, "", LOOK_GAME },
    { ROW_VERSION, MENU_PAGE_SETTINGS, "VERSION*", "GAME", LOOK_GAME, NULL, NULL, 0, MENU_NEXT_START },
    { ROW_CARD, MENU_PAGE_SETTINGS, "MEMORY CARD", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_CARD },
    { ROW_TEST, MENU_PAGE_SETTINGS, "TEST MENU", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_TEST },
    { ROW_RESTART, MENU_PAGE_SETTINGS, "RESTART THE GAME", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_RESTART },
    { ROW_UPDATE, MENU_PAGE_SETTINGS, "REMIND ME", "UPDATES", LOOK_UPDATE, NULL, NULL, 0, 0, 0,
      "WHEN THERE'S A NEW VERSION" },
    { ROW_CHECK, MENU_PAGE_SETTINGS, "CHECK NOW", NULL, 0, NULL, NULL, 0, MENU_DO | MENU_CHECK },
    { ROW_DONE, MENU_PAGE_SETTINGS, "DONE", "", LOOK_UPDATE, NULL, NULL, 0, MENU_DO, MENU_ASK_DONE },
    { ROW_EXIT, MENU_PAGE_SETTINGS, "EXIT THE GAME", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_EXIT },
    /* NETPLAY: a session to begin, or the one playing */
    { ROW_ONLINE, MENU_PAGE_NETPLAY, "PLAY ONLINE", "PLAY", LOOK_NETPLAY, NULL, NULL, 0, MENU_DO, MENU_ASK_LOBBY },
    { ROW_HOST, MENU_PAGE_NETPLAY, "HOST", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_HOST },
    { ROW_JOIN_LAN, MENU_PAGE_NETPLAY, "JOIN LAN", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_JOIN_LAN },
    { ROW_JOIN_COPIED, MENU_PAGE_NETPLAY, "JOIN COPIED", NULL, 0, NULL, NULL, 0, MENU_DO,
      MENU_ASK_JOIN_COPIED },
    { ROW_PEER, MENU_PAGE_NETPLAY, "PLAYING", "SESSION", LOOK_NETPLAY, NULL, NULL, 0, MENU_SHOWN },
    { ROW_PING, MENU_PAGE_NETPLAY, "PING", NULL, 0, NULL, NULL, 0, MENU_SHOWN },
    { ROW_CODE, MENU_PAGE_NETPLAY, "ROOM CODE", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_COPY_CODE },
    { ROW_LEAVE, MENU_PAGE_NETPLAY, "LEAVE THE SESSION", NULL, 0, NULL, NULL, 0, MENU_DO, MENU_ASK_LEAVE },
    { ROW_NET_MODE, MENU_PAGE_NETPLAY, "PLAY", "NEXT SESSION", LOOK_NETPLAY, "net_mode", WORDS(net_modes) },
    { ROW_NET_DELAY, MENU_PAGE_NETPLAY, "DELAY", NULL, 0, "net_delay", WORDS(net_delays) },
    { ROW_NET_STATS, MENU_PAGE_NETPLAY, "SHOW STATS", NULL, 0, "net_stats", WORDS(net_shows) },
};

static int arcade(void)
{
    return front_program == FRONT_ARCADE;
}

/* ---- the rows' hooks ---- */

/* the version cfj.cfg starts: those built in turn */
static int version(void)
{
    const char *v = config_get("version");
    int p;

    for (p = 0; v != NULL && p < FRONT_PROGRAMS; p++) {
        if (strcmp(v, front_programs[p].name) == 0) {
            return p;
        }
    }
    return front_program;
}

static void change_version(int way)
{
    int p = version(), i;

    for (i = 0; i < FRONT_PROGRAMS; i++) {
        p = (p + way + FRONT_PROGRAMS) % FRONT_PROGRAMS;
        if (front_built(p)) {
            break;
        }
    }
    config_set("version", front_programs[p].name);
}

/* the sound's output: the default, then each output SDL lists, by its name */
static const char *output(void)
{
    const char *name = config_get("audio_device");

    return name != NULL ? name : "default";
}

static void change_output(int way)
{
    int n = pc_audio_outputs(), i, now = -1;

    for (i = 0; i < n; i++) {
        if (strcmp(output(), pc_audio_output(i)) == 0) {
            now = i;
        }
    }
    now = (now + 1 + way + n + 1) % (n + 1) - 1; /* -1, the default */
    config_set("audio_device", now < 0 ? "default" : pc_audio_output(now));
    pc_audio_use(now < 0 ? NULL : pc_audio_output(now));
}

static void change_volume(int way)
{
    int v = (front_volume() + 2) / 5 * 5 + way * 5;
    char text[8];

    v = v < 0 ? 0 : v > 100 ? 100 : v;
    front_volume_set(v);
    snprintf(text, sizeof text, "%d", v);
    config_set("volume", text);
}

/* ---- NETPLAY ---- */

/* the host's port: net_port's, as net_play.c takes it */
static int host_port(void)
{
    const char *v = config_get("net_port");
    int p = v != NULL ? atoi(v) : 0;

    return p >= 1 && p <= 65535 ? p : 7000;
}

/* an IPv4 address and port as net_play.c joins one */
static int ip_port(const char *t)
{
    unsigned a, b, c, d, port;
    char end;

    return sscanf(t, "%u.%u.%u.%u:%u%c", &a, &b, &c, &d, &port, &end) == 5 && a < 256 && b < 256 && c < 256 &&
           d < 256 && port >= 1 && port <= 65535;
}

const char *pc_menu_copied(void)
{
    static char text[64];
    static Uint64 read_at;
    char *clip;
    uint32_t ip;
    uint16_t port;
    size_t i = 0, n;

    if (read_at != 0 && SDL_GetTicks() - read_at < 250) {
        return text; /* (read again a few times a second: the menu asks each frame) */
    }
    read_at = SDL_GetTicks();
    clip = SDL_HasClipboardText() ? SDL_GetClipboardText() : NULL;
    text[0] = 0;
    if (clip != NULL) {
        for (; clip[i] == ' ' || clip[i] == '\t' || clip[i] == '\r' || clip[i] == '\n'; i++) {
        }
        snprintf(text, sizeof text, "%s", clip + i);
        for (n = strlen(text); n > 0 && (text[n - 1] == ' ' || text[n - 1] == '\t' || text[n - 1] == '\r' ||
                                         text[n - 1] == '\n');
             n--) {
            text[n - 1] = 0;
        }
        SDL_free(clip);
    }
    if (!code_read(text, &ip, &port, NULL) && !ip_port(text)) {
        text[0] = 0;
    }
    return text;
}

/* the rows to start a session, or those of the one playing; the update's check in a build with a version */
static int visible(int id)
{
    if (id == ROW_CHECK) {
        return update_can_ask();
    }
    if (id == ROW_ONLINE || id == ROW_HOST || id == ROW_JOIN_LAN || id == ROW_JOIN_COPIED) {
        return !net_on();
    }
    if (id == ROW_PEER || id == ROW_PING || id == ROW_LEAVE) {
        return net_play();
    }
    if (id == ROW_CODE) {
        return net_play() && net_hosting() && net_code()[0] != 0;
    }
    return 1;
}

/* the test menu the arcade's; the card the PS2's; a join with nothing copied */
static int off(int id)
{
    return (id == ROW_TEST && !arcade()) || (id == ROW_CARD && arcade()) ||
           (id == ROW_JOIN_COPIED && pc_menu_copied()[0] == 0);
}

static const char *name(int id)
{
    if (id == ROW_CHECK) {
        return update_newer() != NULL ? "UPDATE NOW" : NULL;
    }
    return id == ROW_RESTART && menu_changes_waiting() ? "RESTART TO TAKE THE CHANGES" : NULL;
}

/* beside CHECK NOW: how the check went */
static const char *check_said(char *buf, size_t size)
{
    int st = update_asked();

    if (st == UPDATE_ASKING) {
        return "CHECKING...";
    }
    if (update_newer() != NULL) {
        snprintf(buf, size, tr("%s IS OUT"), update_newer());
        return buf;
    }
    return st == UPDATE_CHECKED ? "YOU HAVE THE LATEST" : st == UPDATE_UNKNOWN ? "COULDN'T CHECK" : NULL;
}

static const char *value(int id, char *buf, size_t size)
{
    switch (id) {
    case ROW_RESOLUTION: {
        const char *v = config_word("resolution", resolutions, 9);

        snprintf(buf, size, "%s%s%s", tr(v), v == resolutions[0] ? "" : "x",
                 front_renderer() == RENDERER_SOFT ? tr("  (GPU AND GL)") : "");
        return buf;
    }
    case ROW_CRTC:
        snprintf(buf, size, "%s%s", tr(config_word("crtc", crtcs, 2)),
                 front_renderer() == RENDERER_SOFT ? "" : tr("  (SOFT ONLY)"));
        return buf;
    case ROW_FULL:
        return front_is_fullscreen() ? "on" : "off";
    case ROW_OUTPUT:
        return output();
    case ROW_STEREO:
        return config_word("stereo", stereos, 2) == stereos[1] ? "always" : "as the game says";
    case ROW_VOLUME:
        snprintf(buf, size, "%3d", front_volume()); /* three wide, so the meter after it stays put */
        return buf;
    case ROW_VERSION:
        return tr_in("edition", front_programs[version()].label);
    case ROW_WORDS:
        return words_own(words_japanese());
    case ROW_CARD:
        return off(id) ? "(PS2 ONLY)" : "IMPORT A PCSX2 CARD...";
    case ROW_TEST:
        return off(id) ? "F2  (ARCADE ONLY)" : "F2   SERVICE: 9";
    case ROW_UPDATE:
        return update_remind() ? "on" : "off";
    case ROW_CHECK:
        return check_said(buf, size);
    case ROW_ONLINE:
        return "FIND SOMEONE TO PLAY";
    case ROW_NET_STATS:
        return net_opt_stats_name();
    case ROW_HOST:
        snprintf(buf, size, tr("ON PORT %d"), host_port());
        return buf;
    case ROW_JOIN_LAN:
        return "THE FIRST HOST ON THIS NETWORK";
    case ROW_JOIN_COPIED:
        return off(id) ? "COPY THE HOST'S CODE OR IP:PORT" : pc_menu_copied();
    case ROW_PEER:
        snprintf(buf, size, tr(net_hosting() ? "HOSTING, %s" : "JOINED, %s"),
                 net_peer()[0] != 0 ? net_peer() : tr("WAITING"));
        return buf;
    case ROW_PING:
        if (net_ping() >= 0) {
            snprintf(buf, size, tr("%d MS, DELAY %d, %s"), net_ping(), net_delay(),
                     tr(net_lockstep() ? "DELAY-BASED" : "ROLLBACK"));
        } else {
            snprintf(buf, size, "-");
        }
        return buf;
    case ROW_CODE:
        snprintf(buf, size, tr("%s   COPY"), net_code());
        return buf;
    }
    return NULL;
}

static void turn(int id, int way)
{
    switch (id) {
    case ROW_FULL:
        front_fullscreen(!front_is_fullscreen());
        break;
    case ROW_OUTPUT:
        change_output(way);
        break;
    case ROW_VOLUME:
        change_volume(way);
        break;
    case ROW_VERSION:
        change_version(way);
        break;
    case ROW_WORDS:
        words_turn();
        break;
    case ROW_UPDATE:
        update_remind_set(!update_remind());
        break;
    case ROW_CHECK:
        update_ask();
        break;
    }
}

static void changed(int id)
{
    if (id == ROW_RESOLUTION || id == ROW_SCALE || id == ROW_FILTER || id == ROW_CRTC) {
        front_settings_changed();
    } else if (id == ROW_STEREO) {
        snd_force_stereo(config_word("stereo", stereos, 2) == stereos[1]);
    }
}

static void reset(int id)
{
    if (id == ROW_VOLUME) {
        front_volume_set(100);
        config_set("volume", "100");
    }
}

static int is_new(int id)
{
    return id == ROW_VERSION && version() != front_program;
}

static int level(int id)
{
    return id == ROW_VOLUME ? front_volume() : 0;
}

/* ---- CONTROLS' hooks ---- */

static const char *label(int a)
{
    return labels[!arcade()][a];
}

/* a controller's buttons by their usual names */
static const char *shown(const BINDING *b, char *buf, size_t size)
{
    static const char *const buttons[SDL_GAMEPAD_BUTTON_COUNT] = {
        "A", "B", "X", "Y", "BACK", "GUIDE", "START", "L STICK", "R STICK", "LB", "RB", "D-UP", "D-DOWN", "D-LEFT",
        "D-RIGHT",
    };
    static const char *const axes[SDL_GAMEPAD_AXIS_COUNT][2] = {
        { "STICK LEFT", "STICK RIGHT" }, { "STICK UP", "STICK DOWN" },     { "R STICK LEFT", "R STICK RIGHT" },
        { "R STICK UP", "R STICK DOWN" }, { "LT", "LT" }, { "RT", "RT" },
    };

    if (b->type == BIND_KEY) {
        snprintf(buf, size, "%s", SDL_GetScancodeName(b->code));
    } else if (b->type == BIND_BUTTON && b->code < SDL_GAMEPAD_BUTTON_COUNT && buttons[b->code] != NULL) {
        snprintf(buf, size, "PAD %s", buttons[b->code]);
    } else if (b->type == BIND_AXIS && b->code < SDL_GAMEPAD_AXIS_COUNT) {
        snprintf(buf, size, "PAD %s", axes[b->code][b->dir > 0]);
    } else {
        binding_name(b, buf, size);
    }
    return buf;
}

static const char *bound(int pl, int a, char *buf, size_t size)
{
    char one[60];
    size_t n = 0;
    int i;

    buf[0] = 0;
    for (i = 0; i < MAX_BINDINGS && bindings[pl][a][i].type != BIND_NONE && n < size; i++) {
        n += (size_t)snprintf(buf + n, size - n, "%s%s", i > 0 ? ", " : "",
                              shown(&bindings[pl][a][i], one, sizeof one));
    }
    return buf;
}

static const char *pad(int pl)
{
    SDL_Gamepad *g = input_pad(pl);

    return g != NULL ? SDL_GetGamepadName(g) : NULL;
}

/* a control capturing: a pad's button is set as it's let go. Start or Back held a moment turns the row into FINISH
   or SKIP; a stick or trigger just set, the next waits for it to come back */
enum { HOLD_MS = 500 };
static int held = -1; /* the button down, not yet set */
static Uint64 held_at;
static int axis_held = -1;
static int capture_pl, capture_row;

static void capture(int pl, int a)
{
    capture_pl = pl;
    capture_row = a;
    held = -1;
    axis_held = -1;
}

static const char *capture_text(void)
{
    int holding = held >= 0 && SDL_GetTicks() - held_at >= HOLD_MS;

    return holding && held == SDL_GAMEPAD_BUTTON_START  ? "FINISH"
           : holding && held == SDL_GAMEPAD_BUTTON_BACK ? "SKIP"
                                                        : "PRESS A KEY OR BUTTON";
}

static void take(const BINDING *b)
{
    input_set(capture_pl, capture_row, b);
    capture_row++;
    menu_captured();
}

static void skip(void)
{
    capture_row++;
    menu_captured();
}

/* a button let go: set, or (Start or Back held a moment) finished or skipped */
static void button_up(int button)
{
    BINDING b = { BIND_BUTTON, 0, 0 };
    int long_ = SDL_GetTicks() - held_at >= HOLD_MS;

    if (button != held) {
        return;
    }
    held = -1;
    if (long_ && button == SDL_GAMEPAD_BUTTON_START) {
        menu_capture_end();
    } else if (long_ && button == SDL_GAMEPAD_BUTTON_BACK) {
        skip();
    } else {
        b.code = button;
        take(&b);
    }
}

static void defaults(int pl, int a)
{
    input_defaults(pl, a);
}

static void closed(void)
{
    input_save(0);
    input_save(1);
}

static const MENU_HOOKS hooks = {
    rows, (int)(sizeof rows / sizeof rows[0]), visible, off, name, value, turn, changed, reset, is_new, level,
    2, ACTIONS, label, bound, pad, capture, capture_text, defaults, closed,
    { "UP/DOWN CHOOSE  LEFT/RIGHT CHANGE  TAB/LB/RB PAGE", "ENTER/A SELECT   ESC/B DONE",
      "UP/DOWN CHOOSE  LEFT/RIGHT PLAYER  TAB/LB/RB PAGE", "ENTER/A SET FROM HERE   DEL/X DEFAULT   ESC/B DONE",
      "EACH CONTROL IN TURN, DOWN TO THE LAST", "SKIP F2/HOLD BACK   FINISH ESC/HOLD START" },
    update_newer, update_this, update_open, NULL,
};

static void remind_off(void)
{
    update_remind_set(0);
}

/* the computer's first language is Japanese */
static int system_japanese(void)
{
    SDL_Locale **l = SDL_GetPreferredLocales(NULL);
    int ja = l != NULL && l[0] != NULL && strcmp(l[0]->language, "ja") == 0;

    SDL_free(l);
    return ja;
}

void pc_menu_init(void)
{
    static MENU_HOOKS h;

    words_offer(!front_test_run && system_japanese());
    h = hooks;
    h.remind_off = remind_off;
    h.cannot = update_cannot;
    h.install = update_install;
    h.install_status = update_status; /* (UPDATE_* are MENU_UPDATE_*'s numbers) */
    h.install_stop = update_stop;
    menu_init(&h);
}

/* ---- the events ---- */

static int nav_axis[2];

/* a control capturing: a key, a button let go, or a stick or trigger pushed far */
static void capture_event(const SDL_Event *e)
{
    BINDING b = { BIND_NONE, 0, 0 };

    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
        SDL_Scancode k = e->key.scancode;

        if (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1) {
            menu_capture_end(); /* finished: what's set stays */
            return;
        }
        if (k == SDL_SCANCODE_F2) {
            skip(); /* skipped: this one as it was */
            return;
        }
        b.type = BIND_KEY;
        b.code = k;
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        if (held >= 0) {
            button_up(held); /* two at once: the first as if let go */
        }
        if (menu_capturing()) {
            held = e->gbutton.button;
            held_at = SDL_GetTicks();
        }
        return;
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
        button_up(e->gbutton.button);
        return;
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && e->gaxis.axis == axis_held) {
        if (e->gaxis.value < 8000 && e->gaxis.value > -8000) {
            axis_held = -1;
        }
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && (e->gaxis.value > 24000 || e->gaxis.value < -24000)) {
        b.type = BIND_AXIS;
        b.code = e->gaxis.axis;
        b.dir = e->gaxis.value < 0 ? -1 : 1;
        axis_held = e->gaxis.axis;
    }
    if (b.type != BIND_NONE) {
        take(&b);
    }
}

int menu_event(const SDL_Event *e)
{
    if (!menu_active()) {
        int pl;

        if (e->type == SDL_EVENT_KEY_DOWN && e->key.scancode == SDL_SCANCODE_F1 && !e->key.repeat) {
            menu_open(0);
            return 1;
        }
        if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && (pl = input_pad_player(e->gbutton.which)) >= 0 &&
            input_menu_combo(pl)) {
            menu_open(pl);
            return 1;
        }
        return 0;
    }
    if (e->type == SDL_EVENT_MOUSE_WHEEL) {
        menu_wheel(e->wheel.y > 0 ? 1 : e->wheel.y < 0 ? -1 : 0);
        return 1;
    }
    if (e->type == SDL_EVENT_MOUSE_MOTION) {
        menu_point((int)e->motion.x, (int)e->motion.y, 0);
        return 1;
    }
    if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (e->button.button == SDL_BUTTON_LEFT || e->button.button == SDL_BUTTON_RIGHT) {
            menu_point((int)e->button.x, (int)e->button.y, e->button.button == SDL_BUTTON_LEFT ? 1 : 2);
        }
        return 1;
    }
    if (menu_capturing()) {
        capture_event(e);
        return e->type != SDL_EVENT_QUIT;
    }
    if (e->type == SDL_EVENT_KEY_DOWN) {
        SDL_Scancode k = e->key.scancode;

        if (k == SDL_SCANCODE_TAB && !e->key.repeat) {
            menu_button((e->key.mod & SDL_KMOD_SHIFT) ? MENU_PAGE_BACK : MENU_PAGE_ON);
        } else if (k == SDL_SCANCODE_UP || k == SDL_SCANCODE_DOWN || k == SDL_SCANCODE_LEFT ||
                   k == SDL_SCANCODE_RIGHT) {
            menu_button(k == SDL_SCANCODE_UP ? MENU_UP : k == SDL_SCANCODE_DOWN ? MENU_DOWN
                        : k == SDL_SCANCODE_LEFT ? MENU_LEFT : MENU_RIGHT);
        } else if ((k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_KP_ENTER) && !e->key.repeat) {
            menu_button(MENU_OK);
        } else if (k == SDL_SCANCODE_DELETE || k == SDL_SCANCODE_BACKSPACE) {
            menu_button(MENU_RESET);
        } else if ((k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1) && !e->key.repeat) {
            menu_button(MENU_BACK);
        } else if (k == SDL_SCANCODE_F5 && !e->key.repeat) {
            menu_button(MENU_LANGUAGE);
        }
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        static const int buttons[][2] = {
            { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, MENU_PAGE_BACK }, { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, MENU_PAGE_ON },
            { SDL_GAMEPAD_BUTTON_DPAD_UP, MENU_UP },               { SDL_GAMEPAD_BUTTON_DPAD_DOWN, MENU_DOWN },
            { SDL_GAMEPAD_BUTTON_DPAD_LEFT, MENU_LEFT },           { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, MENU_RIGHT },
            { SDL_GAMEPAD_BUTTON_SOUTH, MENU_OK },                 { SDL_GAMEPAD_BUTTON_WEST, MENU_RESET },
            { SDL_GAMEPAD_BUTTON_EAST, MENU_BACK },                 { SDL_GAMEPAD_BUTTON_NORTH, MENU_LANGUAGE },
        };
        size_t i;

        for (i = 0; i < sizeof buttons / sizeof buttons[0]; i++) {
            if (e->gbutton.button == buttons[i][0]) {
                menu_button(buttons[i][1]);
            }
        }
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
               (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX || e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY)) {
        int way = e->gaxis.value > 24000 ? 1 : e->gaxis.value < -24000 ? -1 : 0;
        int y = e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY, *last = &nav_axis[y];

        if (way != *last && way != 0) {
            menu_button(y ? (way < 0 ? MENU_UP : MENU_DOWN) : (way < 0 ? MENU_LEFT : MENU_RIGHT));
        }
        *last = way;
    }
    return e->type != SDL_EVENT_QUIT;
}
