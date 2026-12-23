/*
 * pc_front.c  What pc_main.c calls of the front end: the game's data from cfj.cfg, the sound's settings, the events
 * (F1's menu, F2 the arcade's test switch and 9 its service button, F11 and Alt+Enter full screen), the controls each
 * frame, the picture's place and filter, and the menu's layer over the picture
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gs.h"
#include "host.h"
#include "menu_look.h"
#include "osc.h"
#include "pc_audio.h"
#include "pc_front.h"
#include "pc_input.h"
#include "pc_layer_gl.h"
#include "pc_menu.h"
#include "pc_net.h"
#include "pc_netpage.h"
#include "snd.h"
#include "net_play.h"
#include "net_stats.h"
#include "update_check.h"

enum { LAYER_W = 640, LAYER_H = 480, TEST_FRAMES = 10 };

static SDL_Window *window;
static SDL_Renderer *renderer;   /* NULL: OpenGL */
static int renderer_kind;
static SDL_Texture *layer;       /* the menu's, over an SDL renderer's picture */
static uint32_t layer_px[LAYER_W * LAYER_H];
static int test_frames;          /* the test switch held from F1's TEST MENU */
static int volume = 100;
static int scale_mode, filter_mode; /* cfj.cfg's scale and filter, as read */
static int resolution;               /* cfj.cfg's resolution, 0 for auto */

void front_data_options(void)
{
    static char data[1100], card[1100];
    char key[32];
    const char *v;
    char *opt[3];
    int k;

    if (front_program < 0) {
        return;
    }
    snprintf(key, sizeof key, "%s_data", front_programs[front_program].name);
    v = config_get(key);
    if (v == NULL) {
        host_fatal("No game data: cfj.cfg beside the program has no \"%s = <path>\" line (PLAYING.md says what it "
                   "names), or give --data.", key);
    }
    front_path(v, data, sizeof data);
    opt[0] = "";
    opt[1] = "--data";
    opt[2] = data;
    k = 1;
    host_option(3, opt, &k);
    if (front_program == FRONT_ARCADE) {
        v = config_get("arcade_card");
        if (v == NULL) {
            host_fatal("No security card: cfj.cfg has no \"arcade_card = <path to fghtjam.zip>\" line.");
        }
        front_path(v, card, sizeof card);
        opt[1] = "--card";
        opt[2] = card;
        k = 1;
        host_option(3, opt, &k);
    }
}

void front_sound_start(void)
{
    static const char *const words[] = { "on", "off" };
    const char *v = config_get("volume");

    if (config_word("sound", words, 2) == words[1]) {
        snd_disable();
    }
    if (config_flag("stereo", "on", "off", 0)) {
        snd_force_stereo(1);
    }
    volume = v != NULL ? atoi(v) : 100;
    volume = volume < 0 ? 0 : volume > 100 ? 100 : volume;
    pc_audio_open(volume, config_get("audio_device"));
}

void front_settings_changed(void)
{
    static const char *const scales[] = { "fit", "integer", "stretch" };
    static const char *const filters[] = { "smooth", "sharp", "pixel" };
    static const char *const crtcs[] = { "sharp", "merge" };
    const char *v;
    int i;

    v = config_word("scale", scales, 3);
    for (i = 0; i < 3 && v != scales[i]; i++) {
    }
    scale_mode = i;
    v = config_word("filter", filters, 3);
    for (i = 0; i < 3 && v != filters[i]; i++) {
    }
    filter_mode = i;
    gs_crtc_merge = config_word("crtc", crtcs, 2) == crtcs[1];
    v = config_get("resolution");
    resolution = v != NULL ? atoi(v) : 0; /* auto: 0 */
    resolution = resolution < 0 ? 0 : resolution > 8 ? 8 : resolution;
}

int front_resolution(void)
{
    return resolution;
}

void front_window(SDL_Window *w, SDL_Renderer *r, int kind)
{
    window = w;
    renderer = r;
    renderer_kind = kind;
    if (renderer != NULL && layer == NULL) {
        layer = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LAYER_W, LAYER_H);
        if (layer != NULL) {
            SDL_SetTextureBlendMode(layer, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(layer, SDL_SCALEMODE_LINEAR);
        }
    }
    SDL_SetWindowTitle(window, front_programs[front_program].title);
    front_settings_changed();
    pc_menu_init();
    input_init();
    if (!front_hidden) {
        front_place(window);
    }
    if (!front_test_run) {
        update_tidy();
        update_start();
        osc_init();
    }
}

int front_renderer(void)
{
    return renderer_kind;
}

int front_is_fullscreen(void)
{
    return (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
}

void front_fullscreen(int on)
{
    SDL_SetWindowFullscreen(window, on != 0);
    config_set("fullscreen", on ? "on" : "off");
}

int front_volume(void)
{
    return volume;
}

void front_volume_set(int percent)
{
    volume = percent;
    pc_audio_volume(percent);
}

/* ---- the card: a PCSX2 card chosen in a file dialog, copied over ours at a restart (--import-card) ---- */

static SDL_AtomicInt card_asked;
static char card_picked[1024];

static void SDLCALL card_done(void *user, const char *const *files, int filter)
{
    (void)user;
    (void)filter;
    if (files != NULL && files[0] != NULL) {
        snprintf(card_picked, sizeof card_picked, "%s", files[0]);
    }
    SDL_SetAtomicInt(&card_asked, 2);
}

static void card_ask(void)
{
    static const SDL_DialogFileFilter cards[] = { { "PS2 memory cards (.ps2)", "ps2;bin" }, { "All files", "*" } };

    card_picked[0] = 0;
    SDL_SetAtomicInt(&card_asked, 1);
    SDL_ShowOpenFileDialog(card_done, NULL, window, cards, 2, NULL, false);
}

/* the card chosen: the game restarted with it copied over its own */
static void card_check(void)
{
    if (SDL_GetAtomicInt(&card_asked) != 2) {
        return;
    }
    SDL_SetAtomicInt(&card_asked, 0);
    if (card_picked[0] != 0 && front_relaunch_with(front_program, "--import-card", card_picked)) {
        SDL_Event quit = { SDL_EVENT_QUIT };

        host_log("card: %s, copied over the game's at the restart", card_picked);
        SDL_PushEvent(&quit);
    }
}

/* ---- events ---- */

/* a mouse event's place in the layer's 640 by 480 over the picture */
static void to_layer(SDL_Event *e)
{
    int ww, wh, pw, ph;
    float *x, *y;
    SDL_FRect r;

    if (e->type == SDL_EVENT_MOUSE_MOTION) {
        x = &e->motion.x;
        y = &e->motion.y;
    } else if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN || e->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        x = &e->button.x;
        y = &e->button.y;
    } else {
        return;
    }
    SDL_GetWindowSize(window, &ww, &wh);
    SDL_GetWindowSizeInPixels(window, &pw, &ph);
    r = front_fit(pw, ph);
    if (ww <= 0 || wh <= 0 || r.w <= 0 || r.h <= 0) {
        return;
    }
    *x = (*x * pw / ww - r.x) * LAYER_W / r.w;
    *y = (*y * ph / wh - r.y) * LAYER_H / r.h;
}

int front_hidden;

/* the menu, or the lobby's screen over it, on the clear layer */
static void layer_draw(void)
{
    if (netpage_up()) {
        netpage_draw(layer_px, LAYER_W, LAYER_H);
    } else {
        menu_draw(layer_px, LAYER_W, LAYER_H);
    }
}

/* F12 with the menu open: the menu (its layer, the picture behind left out), as cfj_PROGRAM_menu_NNN.bmp beside
   the program */
static void menu_shot(void)
{
    static int shots;
    char name[64], path[1100];
    SDL_Surface *s = SDL_CreateSurfaceFrom(LAYER_W, LAYER_H, SDL_PIXELFORMAT_XRGB8888, layer_px, LAYER_W * 4);

    memset(layer_px, 0, sizeof layer_px); /* (drawn here too: a hidden run draws no layer) */
    layer_draw();
    snprintf(name, sizeof name, "cfj_%s_menu_%03d.bmp", front_programs[front_program].name, shots++);
    front_path(name, path, sizeof path);
    host_log("%s %s", s != NULL && SDL_SaveBMP(s, path) ? "shot" : "no picture for", path);
    SDL_DestroySurface(s);
}

int front_event(const SDL_Event *e)
{
    SDL_Event m = *e;

    if (front_hidden && e->type >= SDL_EVENT_GAMEPAD_AXIS_MOTION && e->type < SDL_EVENT_FINGER_DOWN) {
        return 1; /* a hidden test run takes only its presses */
    }
    input_event(e);
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat &&
        (e->key.scancode == SDL_SCANCODE_F11 ||
         (e->key.scancode == SDL_SCANCODE_RETURN && (e->key.mod & SDL_KMOD_ALT)))) {
        front_fullscreen(!front_is_fullscreen());
        return 1;
    }
    to_layer(&m);
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && e->key.scancode == SDL_SCANCODE_F12 &&
        (menu_active() || netpage_up())) {
        menu_shot();
        return 1;
    }
    if (netpage_up()) {
        return netpage_event(&m);
    }
    if (menu_event(&m)) {
        switch (menu_take_ask()) {
        case MENU_ASK_TEST:
            test_frames = TEST_FRAMES;
            break;
        case MENU_ASK_CARD:
            card_ask();
            break;
        case MENU_ASK_EXIT: {
            SDL_Event quit = { SDL_EVENT_QUIT };

            SDL_PushEvent(&quit);
            break;
        }
        case MENU_ASK_HOST: {
            const char *v = config_get("net_port");
            char port[8];

            snprintf(port, sizeof port, "%d", v != NULL && atoi(v) >= 1 && atoi(v) <= 65535 ? atoi(v) : 7000);
            pc_net_ask("--host", port);
            break;
        }
        case MENU_ASK_JOIN_LAN:
            pc_net_ask("--join", "lan");
            break;
        case MENU_ASK_JOIN_COPIED:
            if (pc_menu_copied()[0] != 0) {
                pc_net_ask("--join", pc_menu_copied());
            }
            break;
        case MENU_ASK_COPY_CODE:
            SDL_SetClipboardText(net_code());
            break;
        case MENU_ASK_LEAVE:
            pc_net_leave();
            break;
        case MENU_ASK_LOBBY:
            netpage_open(1);
            break;
        case MENU_ASK_RESTART: {
            const char *v = config_get("version");
            int p, to = front_program;
            SDL_Event quit = { SDL_EVENT_QUIT };

            for (p = 0; v != NULL && p < FRONT_PROGRAMS; p++) {
                to = strcmp(v, front_programs[p].name) == 0 && front_built(p) ? p : to;
            }
            if (front_relaunch(to)) {
                SDL_PushEvent(&quit);
            }
            break;
        }
        }
        return 1;
    }
    return 0;
}

static int updated;

int front_paused(void)
{
    card_check();
    if (!front_test_run && !menu_active() && !netpage_up() && !net_on() && update_note_due()) {
        const char *now = getenv("CFJ_UPDATE_NOW"); /* (tests: UPDATE NOW picked) */

        menu_open_update(now != NULL && atoi(now) != 0);
    }
    if (!updated && update_status(NULL, NULL) == UPDATE_READY) {
        SDL_Event quit = { SDL_EVENT_QUIT };

        updated = 1; /* the new one is in: this one closes as ever, saves and all, then starts it */
        if (!front_relaunch(front_program)) {
            host_log("update: start the game again to play the new version");
        }
        SDL_PushEvent(&quit);
    }
    return menu_active() || netpage_up();
}

void front_input(void)
{
    const bool *keys = SDL_GetKeyboardState(NULL);
    uint16_t buttons[2];
    int test, i;

    input_read(buttons);
    for (i = 0; i < 2; i++) {
        host_pad[i].buttons = buttons[i];
    }
    /* F2 the test switch, 9 the service button: the arcade's */
    test = keys[SDL_SCANCODE_F2] || test_frames > 0;
    test_frames -= test_frames > 0;
    host_cabinet = (test ? HOST_CAB_TEST : 0) | (keys[SDL_SCANCODE_9] ? HOST_CAB_SERVICE : 0);
}

/* ---- the picture ---- */

SDL_FRect front_fit(int ww, int wh)
{
    SDL_FRect dst;

    if (scale_mode == 2) {
        dst.x = dst.y = 0;
        dst.w = (float)ww;
        dst.h = (float)wh;
        return dst;
    }
    if (scale_mode == 1 && ww >= 640 && wh >= 480) {
        int k = ww / 640 < wh / 480 ? ww / 640 : wh / 480;

        dst.w = (float)(640 * k);
        dst.h = (float)(480 * k);
    } else if (ww * 3 > wh * 4) {
        dst.h = (float)wh;
        dst.w = (float)(wh * 4 / 3);
    } else {
        dst.w = (float)ww;
        dst.h = (float)(ww * 3 / 4);
    }
    dst.x = (float)((ww - (int)dst.w) / 2);
    dst.y = (float)((wh - (int)dst.h) / 2);
    return dst;
}

SDL_ScaleMode front_filter(void)
{
    return filter_mode == 1 ? SDL_SCALEMODE_NEAREST : filter_mode == 2 ? SDL_SCALEMODE_PIXELART : SDL_SCALEMODE_LINEAR;
}

/* a match's names, ping, frames rolled back and delay (net_stats.c), drawn as large as the window needs, so the small
   letters stay sharp */
static void stats_draw(void)
{
    enum { MOST = 6 };
    static uint32_t px[STATS_W * STATS_H * MOST * MOST];
    static SDL_Texture *tex;
    static int made;
    static Uint64 next; /* when the numbers are next read */
    int ww, wh, k, fresh;
    SDL_FRect r;

    if (!net_stats_shown()) {
        return;
    }
    if (renderer == NULL) {
        SDL_GetWindowSizeInPixels(window, &ww, &wh);
    } else {
        SDL_GetRenderOutputSize(renderer, &ww, &wh);
    }
    r = front_fit(ww, wh);
    k = (int)SDL_ceilf(SDL_max(r.w / LAYER_W, r.h / LAYER_H) - 0.01f);
    k = k < 1 ? 1 : k > MOST ? MOST : k;
    fresh = k != made;
    if (fresh && tex != NULL) {
        SDL_DestroyTexture(tex);
        tex = NULL;
    }
    if (fresh && renderer != NULL) {
        tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, STATS_W * k, STATS_H * k);
        if (tex == NULL) {
            return;
        }
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    made = k;
    if (fresh || SDL_GetTicks() >= next) {
        next = SDL_GetTicks() + 500; /* twice a second, so the numbers can be read */
        if (net_stats_read() || fresh) {
            net_stats_paint(px, k, STATS_GAP);
            if (tex != NULL) {
                SDL_UpdateTexture(tex, NULL, px, STATS_W * k * 4);
            }
        }
    }
    r.x += STATS_X * r.w / LAYER_W;
    r.y += STATS_Y * r.h / LAYER_H;
    r.w = STATS_W * r.w / LAYER_W;
    r.h = STATS_H * r.h / LAYER_H;
    if (renderer == NULL) {
        layer_gl_draw(px, STATS_W * k, STATS_H * k, ww, wh, r.x, r.y, r.w, r.h);
    } else {
        SDL_RenderTexture(renderer, tex, NULL, &r);
    }
}

void front_overlay(void)
{
    int i, ww, wh, whole = pc_net_page(layer_px, LAYER_W, LAYER_H);
    SDL_FRect r;

    if (!whole) {
        stats_draw();
        if (!menu_active() && !netpage_up()) {
            return;
        }
        memset(layer_px, 0, sizeof layer_px);
        layer_draw();
        for (i = 0; i < LAYER_W * LAYER_H; i++) {
            layer_px[i] = layer_px[i] == 0xFF000000u ? LOOK_CLEAR : layer_px[i];
        }
    }
    if (renderer == NULL) {
        SDL_GetWindowSizeInPixels(window, &ww, &wh);
        r = front_fit(ww, wh);
        layer_gl_draw(layer_px, LAYER_W, LAYER_H, ww, wh, r.x, r.y, r.w, r.h);
        return;
    }
    if (layer != NULL) {
        SDL_GetRenderOutputSize(renderer, &ww, &wh);
        r = front_fit(ww, wh);
        SDL_UpdateTexture(layer, NULL, layer_px, LAYER_W * 4);
        SDL_RenderTexture(renderer, layer, NULL, &r);
    }
}

void front_frame(void)
{
    osc_update();
}

void front_close(void)
{
    if (menu_active()) {
        input_save(0);
        input_save(1);
    }
    osc_close();
    front_keep_place(window);
    if (layer != NULL) {
        SDL_DestroyTexture(layer);
        layer = NULL;
    }
}
