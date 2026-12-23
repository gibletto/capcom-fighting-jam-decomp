/*
 * pc_screen.c  The front end's own screens, before the game's window: which version to play (its data found here
 * with a file dialog when cfj.cfg doesn't name it), and why the game can't start. Drawn at 640 by 480 in menu_look.c's
 * look, in a window of their own; the keys, a controller or the mouse work them, never a system box, which a
 * controller can't answer
 */

#include <stdio.h>
#include <string.h>

#include "host.h"
#include "logo.h"
#include "menu_font.h"
#include "menu_look.h"
#include "pc_front.h"

enum { W = 640, H = 480, ROW_X0 = 56, ROW_X1 = W - 56, ROW_H = 64, ROW_GAP = 10, PADS = 4 };

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static uint32_t frame[W * H];
static SDL_Gamepad *pads[PADS];

static int screen_open(void)
{
    if (win != NULL) {
        return 1;
    }
    win = SDL_CreateWindow("Capcom Fighting Jam", 960, 720,
                           SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN);
    if (win == NULL) {
        host_log("screen: no window (%s)", SDL_GetError());
        return 0;
    }
    ren = SDL_CreateRenderer(win, NULL);
    if (ren != NULL) {
        SDL_SetRenderLogicalPresentation(ren, W, H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    }
    if (tex == NULL) {
        host_log("screen: no renderer (%s)", SDL_GetError());
        start_close();
        return 0;
    }
    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
    front_place(win);
    return 1;
}

void start_close(void)
{
    int i;

    for (i = 0; i < PADS; i++) {
        if (pads[i] != NULL) {
            SDL_CloseGamepad(pads[i]);
            pads[i] = NULL;
        }
    }
    if (tex != NULL) {
        SDL_DestroyTexture(tex);
        tex = NULL;
    }
    if (ren != NULL) {
        SDL_DestroyRenderer(ren);
        ren = NULL;
    }
    if (win != NULL) {
        front_keep_place(win);
        SDL_DestroyWindow(win);
        win = NULL;
    }
}

static void show(void)
{
    SDL_UpdateTexture(tex, NULL, frame, W * 4);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    SDL_RenderTexture(ren, tex, NULL, NULL);
    SDL_RenderPresent(ren);
}

static void text(int x, int y, const char *s, uint32_t color, int scale)
{
    menu_text(frame, W, H, x, y, s, color, scale);
}

static void centred(int y, const char *s, uint32_t color, int scale)
{
    text((W - ((int)strlen(s) * 6 - 1) * scale) / 2, y, s, color, scale);
}

/* text broken at spaces into lines of at most cols, from y; the y below it */
static int wrapped(int x, int y, int cols, const char *s, uint32_t color)
{
    char line[128];

    while (*s != 0) {
        int n = (int)strcspn(s, "\n");

        if (n > cols) {
            for (n = cols; n > 0 && s[n] != ' '; n--) {
            }
            n = n > 0 ? n : cols;
        }
        snprintf(line, sizeof line, "%.*s", n, s);
        text(x, y, line, color, 2);
        y += 20;
        s += n;
        s += *s == ' ' || *s == '\n';
    }
    return y;
}

/* the ground: the menus' tint, the logo */
static void ground(const char *under)
{
    int i;

    for (i = 0; i < W * H; i++) {
        frame[i] = LOOK_TINT;
    }
    for (i = 0; i < LOGO_W * LOGO_H; i++) {
        uint32_t *p = &frame[(6 + i / LOGO_W) * W + (W - LOGO_W) / 2 + i % LOGO_W], c = logo_pixels[i], a = c >> 24;
        uint32_t rb = (c & 0xFF00FF) * a + (*p & 0xFF00FF) * (255 - a), g = (c & 0xFF00) * a + (*p & 0xFF00) * (255 - a);

        *p = 0xFF000000 | (rb >> 8 & 0xFF00FF) | (g >> 8 & 0xFF00);
    }
    if (under != NULL) {
        centred(112, under, LOOK_LABEL, 2);
    }
}

static void hint(const char *s)
{
    look_hint(frame, W, H, (W - (int)strlen(s) * 12) / 2, H - 30, s, 2);
}

enum { NAV_NONE, NAV_UP, NAV_DOWN, NAV_OK, NAV_FIND, NAV_BACK, NAV_POINT, NAV_CLICK, NAV_QUIT, NAV_OTHER };

/* an event as a screen's move: the arrows, the d-pad or the left stick; Enter, Space, A or Start; F or Y; Escape, B
   or Back; the mouse, at *x, *y in the screen's 640 by 480 */
static int nav(SDL_Event *e, int *x, int *y)
{
    static int stick;
    int i;

    switch (e->type) {
    case SDL_EVENT_QUIT:
        return NAV_QUIT;
    case SDL_EVENT_GAMEPAD_ADDED:
        for (i = 0; i < PADS && pads[i] != NULL; i++) {
        }
        if (i < PADS) {
            pads[i] = SDL_OpenGamepad(e->gdevice.which);
        }
        return NAV_NONE;
    case SDL_EVENT_KEY_DOWN:
        if (e->key.repeat && e->key.key != SDLK_UP && e->key.key != SDLK_DOWN) {
            return NAV_NONE;
        }
        switch (e->key.key) {
        case SDLK_UP:
        case SDLK_LEFT:
            return NAV_UP;
        case SDLK_DOWN:
        case SDLK_RIGHT:
            return NAV_DOWN;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
        case SDLK_SPACE:
            return NAV_OK;
        case SDLK_F:
            return NAV_FIND;
        case SDLK_ESCAPE:
            return NAV_BACK;
        default:
            return NAV_OTHER;
        }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        switch (e->gbutton.button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            return NAV_UP;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            return NAV_DOWN;
        case SDL_GAMEPAD_BUTTON_SOUTH:
        case SDL_GAMEPAD_BUTTON_START:
            return NAV_OK;
        case SDL_GAMEPAD_BUTTON_NORTH:
            return NAV_FIND;
        case SDL_GAMEPAD_BUTTON_EAST:
        case SDL_GAMEPAD_BUTTON_BACK:
            return NAV_BACK;
        default:
            return NAV_OTHER;
        }
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
            int way = e->gaxis.value > 24000 ? 1 : e->gaxis.value < -24000 ? -1 : 0, was = stick;

            stick = way;
            return way != 0 && way != was ? (way < 0 ? NAV_UP : NAV_DOWN) : NAV_NONE;
        }
        return NAV_NONE;
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        SDL_ConvertEventToRenderCoordinates(ren, e);
        if (e->type == SDL_EVENT_MOUSE_MOTION) {
            *x = (int)e->motion.x;
            *y = (int)e->motion.y;
            return NAV_POINT;
        }
        *x = (int)e->button.x;
        *y = (int)e->button.y;
        return e->button.button == SDL_BUTTON_LEFT ? NAV_CLICK : NAV_OTHER;
    default:
        return NAV_NONE;
    }
}

/* ---- the file dialog: SDL's, answered on another thread maybe; the screen kept drawn meanwhile ---- */

static SDL_AtomicInt asked;   /* 1 while the dialog is open */
static char picked[1024];

static void SDLCALL dialog_done(void *user, const char *const *files, int filter)
{
    (void)user;
    (void)filter;
    picked[0] = 0;
    if (files != NULL && files[0] != NULL) {
        snprintf(picked, sizeof picked, "%s", files[0]);
    } else if (files == NULL) {
        host_log("screen: no file dialog (%s)", SDL_GetError());
    }
    SDL_SetAtomicInt(&asked, 0);
}

/* a file chosen in SDL's dialog, as its path, or NULL; what to choose said on the screen meanwhile */
static const char *ask_file(const char *what, const SDL_DialogFileFilter *filters, int n)
{
    SDL_Event e;

    ground(NULL);
    wrapped(ROW_X0, 160, (ROW_X1 - ROW_X0) / 12, what, LOOK_VALUE);
    hint("CHOOSE IT IN THE WINDOW THAT OPENED");
    show();
    picked[0] = 0;
    SDL_SetAtomicInt(&asked, 1);
    SDL_ShowOpenFileDialog(dialog_done, NULL, win, filters, n, front_base(), false);
    while (SDL_GetAtomicInt(&asked)) {
        while (SDL_PollEvent(&e)) {
        }
        show();
        SDL_Delay(16);
    }
    return picked[0] != 0 ? picked : NULL;
}

/* program's data found with the dialogs and set in cfj.cfg: 1 when it's all there now */
static int find_data(int program)
{
    static const SDL_DialogFileFilter images[] = {
        { "Disc images (.iso, .bin, .chd)", "iso;bin;img;chd" },
        { "All files", "*" },
    };
    static const SDL_DialogFileFilter zips[] = { { "MAME's set (fghtjam.zip)", "zip" }, { "All files", "*" } };
    char key[32], what[300];
    const char *f;

    snprintf(what, sizeof what, "FIND %s.", front_programs[program].data);
    f = ask_file(what, images, 2);
    if (f == NULL) {
        return front_found(program);
    }
    snprintf(key, sizeof key, "%s_data", front_programs[program].name);
    config_set(key, f);
    if (program == FRONT_ARCADE) {
        f = ask_file("NOW FIND THE ARCADE'S SECURITY CARD: MAME'S FGHTJAM.ZIP.", zips, 2);
        if (f != NULL) {
            config_set("arcade_card", f);
        }
    }
    return front_found(program);
}

int start_choose(int current)
{
    int list[FRONT_PROGRAMS], n = 0, chosen = 0, i, mx = -1, my = -1;

    if (!screen_open()) {
        return -1;
    }
    for (i = 0; i < FRONT_PROGRAMS; i++) {
        if (front_built(i)) {
            chosen = i == current ? n : chosen;
            list[n++] = i;
        }
    }
    if (n == 0) {
        return -1;
    }
    if (current < 0) {
        for (i = n - 1; i >= 0; i--) {
            chosen = front_found(list[i]) ? i : chosen; /* the first with its data */
        }
    }
    for (;;) {
        SDL_Event e;
        int top = 150;

        ground("CHOOSE A VERSION");
        for (i = 0; i < n; i++) {
            const FRONT_PROGRAM *p = &front_programs[list[i]];
            int y = top + i * (ROW_H + ROW_GAP), on = i == chosen, found = front_found(list[i]);
            const char *state = found ? "READY" : "FIND THE DATA";

            if (on) {
                look_fill(frame, W, H, ROW_X0 + 2, y + 2, ROW_X1 - 2, y + ROW_H - 2, LOOK_GAME & 0xFFFFFFu, 48);
            }
            look_box(frame, W, H, ROW_X0, y, ROW_X1, y + ROW_H, on ? LOOK_GAME : LOOK_OFF, NULL);
            text(ROW_X0 + 20, y + 12, p->label, on ? LOOK_PICK : LOOK_LABEL, 3);
            text(ROW_X0 + 20, y + 40, p->note, on ? LOOK_VALUE : LOOK_ARROW, 2);
            text(ROW_X1 - 20 - ((int)strlen(state) * 12 - 2), y + 16, state, found ? LOOK_SOUND : LOOK_WARN, 2);
        }
        hint("ENTER/A PLAY  F/Y FIND THE DATA  ESC/B QUIT");
        show();
        if (!SDL_WaitEventTimeout(&e, 250)) {
            continue;
        }
        do {
            int at = -1, k = nav(&e, &mx, &my);

            for (i = 0; i < n; i++) {
                int y = top + i * (ROW_H + ROW_GAP);

                at = mx >= ROW_X0 && mx <= ROW_X1 && my >= y && my <= y + ROW_H ? i : at;
            }
            if (k == NAV_UP || k == NAV_DOWN) {
                chosen = (chosen + (k == NAV_UP ? n - 1 : 1)) % n;
            } else if (k == NAV_POINT && at >= 0) {
                chosen = at;
            } else if (k == NAV_FIND || k == NAV_OK || (k == NAV_CLICK && at >= 0)) {
                chosen = at >= 0 && k == NAV_CLICK ? at : chosen;
                if (k == NAV_FIND || !front_found(list[chosen])) {
                    find_data(list[chosen]);
                    mx = my = -1;
                    break; /* the dialog's events are gone: drawn again */
                }
                return list[chosen];
            } else if (k == NAV_BACK || k == NAV_QUIT) {
                return -1;
            }
        } while (SDL_PollEvent(&e));
    }
}

void start_stop(const char *why)
{
    char upper[1024];
    int i;

    host_log("%s", why);
    if (front_test_run || !screen_open()) {
        return;
    }
    for (i = 0; why[i] != 0 && i < (int)sizeof upper - 1; i++) {
        upper[i] = why[i] >= 'a' && why[i] <= 'z' ? why[i] - 'a' + 'A' : why[i];
    }
    upper[i] = 0;
    for (;;) {
        SDL_Event e;
        int x, y;

        ground(NULL);
        wrapped(ROW_X0, 160, (ROW_X1 - ROW_X0) / 12, upper, LOOK_VALUE);
        hint("PRESS ANY BUTTON TO QUIT");
        show();
        if (SDL_WaitEventTimeout(&e, 250)) {
            int k = nav(&e, &x, &y);

            if (k != NAV_NONE && k != NAV_POINT) {
                start_close();
                return;
            }
        }
    }
}
