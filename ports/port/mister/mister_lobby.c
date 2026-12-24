/*
 * mister_lobby.c  The online lobby on the MiSTer: its screens (port/front/lobby_view.c) worked with the pads over the
 * stopped game, the screen while a match connects, and the names and ping at the top of a match
 */

#include <stdio.h>
#include <string.h>

#include "cfj_joy_shm.h"
#include "gpu_gl1.h"
#include "host.h"
#include "lobby.h"
#include "lobby_view.h"
#include "menu_font.h"
#include "menu_look.h"
#include "menu_words.h"
#include "mister_lobby.h"
#include "mister_menu.h"
#include "net_play.h"
#include "net_stats.h"

#define B(x) (1u << CFJ_JOY_##x)

enum { W = 640, H = 448, REPEAT_FROM_MS = 350, REPEAT_MS = 90, STATS_FRAMES = 30, PAGE_FRAMES = 10 };

static uint32_t page[W * H];
static int up, page_due; /* frames until the lobby's page is drawn again */

static double ms(void)
{
    return host_clock_ns() / 1e6;
}

/* The pads as presses: what went down since the last call, a held direction again and again. The first call only
   notes what's held, so a button from the game doesn't answer for the player. */
static uint32_t last[2] = { ~0u, ~0u };
static double again_at;

static uint32_t presses(const uint32_t held[2], int again, uint32_t down[2])
{
    const uint32_t ways = B(UP) | B(DOWN) | B(LEFT) | B(RIGHT);
    uint32_t all = held[0] | held[1], now;

    down[0] = held[0] & ~last[0];
    down[1] = held[1] & ~last[1];
    now = down[0] | down[1];
    if (now & ways) {
        again_at = ms() + REPEAT_FROM_MS;
    } else if (again && (all & ways) != 0 && ms() >= again_at) {
        now |= all & ways;
        again_at = ms() + REPEAT_MS;
    }
    last[0] = held[0];
    last[1] = held[1];
    return now;
}

static void forget_presses(void)
{
    last[0] = last[1] = ~0u;
}

void mister_lobby_open(void)
{
    if (!up) {
        up = 1;
        page_due = 0;
        forget_presses();
        lobby_view_open();
    }
}

void mister_lobby_close(void)
{
    up = 0;
}

int mister_lobby_up(void)
{
    return up;
}

int mister_lobby_input(const uint32_t held[2])
{
    int moves = lobby_view_moves();
    uint32_t down[2], p = presses(held, !moves, down);

    if (p != 0 && moves) {
        /* a private lobby's combo is in the players' own buttons */
        uint32_t move = mister_controls_read(0, down[0]) | mister_controls_read(1, down[1]);

        if (move != 0) {
            lobby_view_move(move);
        }
    } else if (p & B(SQUARE)) {
        words_turn();
    } else if (p != 0) {
        up = lobby_view_act((p & B(UP)) != 0, (p & B(DOWN)) != 0, (p & B(LEFT)) != 0, (p & B(RIGHT)) != 0,
                            (p & (B(CROSS) | B(START))) != 0, (p & (B(CIRCLE) | B(MENU))) != 0);
    }
    if (p != 0) {
        page_due = 0;
    }
    return up;
}

const uint32_t *mister_lobby_frame(int *fresh)
{
    /* at once for a button, a few times a second for the list: each picture costs most of a frame */
    *fresh = --page_due < 0;
    if (*fresh) {
        page_due = PAGE_FRAMES - 1;
        memset(page, 0, sizeof page);
        lobby_view_draw(page, W, H, ms());
    }
    return page;
}

static void line(int y, const char *s, uint32_t color, int scale)
{
    menu_text(page, W, H, (W - menu_width(s, scale)) / 2, y, s, color, scale);
}

/* a session of the menu's: what it does, and this side's code for the other player */
static void draw_own(void)
{
    line(140, tr(net_doing()), LOOK_VALUE, 2);
    if (net_code()[0] != 0) {
        line(190, tr(net_hosting() ? "YOUR CODE" : "YOUR CODE, IF THE HOST ASKS"), LOOK_WORD, 2);
        line(216, net_code(), LOOK_PICK, 3);
    } else if (net_hosting()) {
        line(190, tr("GETTING YOUR CODE..."), LOOK_WORD, 2);
    }
}

/* drawn only when it changes: a picture shown waits for the display, which the ping would count */
int mister_lobby_connecting(const uint32_t held[2], int first, int late, const uint32_t **frame)
{
    static int was;
    int now = late | (net_other_version() ? 2 : 0) | (net_code()[0] != 0 ? 4 : 0) | (net_doing()[0] != 0 ? 8 : 0);
    uint32_t p, down[2];

    *frame = NULL;
    if (first) {
        forget_presses();
        was = -1;
    }
    p = presses(held, 1, down);
    if (lobby_meet_asks()) {
        if (!lobby_view_ask_act((p & (B(UP) | B(DOWN))) != 0, (p & (B(CROSS) | B(START))) != 0,
                                (p & B(CIRCLE)) != 0)) {
            return 0;
        }
        if (p != 0 || was != 16 + lobby_meet_asks()) {
            was = 16 + lobby_meet_asks();
            memset(page, 0, sizeof page);
            lobby_view_ask_draw(page, W, H);
            *frame = page;
        }
        return 1;
    }
    if (p & B(CIRCLE)) {
        return 0;
    }
    if (now != was) {
        was = now;
        memset(page, 0, sizeof page);
        look_back(page, W, H);
        if (lobby_meeting()) {
            line(170, tr("CONNECTING TO"), LOOK_VALUE, 2);
            line(206, lobby_meet_name(), LOOK_PICK, 4);
        } else {
            draw_own();
        }
        if (now & 2) {
            line(270, tr("BOTH NEED THE SAME RELEASE"), LOOK_WARN, 2);
        } else if ((now & 1) && lobby_meeting() && lobby_meet_direct()) {
            line(270, tr("STILL TRYING. SOME ROUTERS BLOCK DIRECT PLAY."), LOOK_WORD, 2);
            line(300, tr("THE RELAY CAN HELP: CANCEL, THEN PLAY BY RELAY."), LOOK_PICK, 2);
        } else if ((now & 1) && lobby_meeting()) {
            line(270, tr("STILL TRYING. SOME ROUTERS BLOCK THIS"), LOOK_WORD, 2);
        }
        look_hint(page, W, H, 32, H - 28, "CIRCLE CANCEL", 2);
        *frame = page;
    }
    return 1;
}

void mister_lobby_stats(void)
{
    static uint32_t px[STATS_W * STATS_H];
    static unsigned n;
    static int on;

    if (!net_stats_shown()) {
        if (on) {
            gpu_gl1_over(NULL, 0, 0, 0, 0);
        }
        on = 0;
        return;
    }
    if (on && ++n % STATS_FRAMES != 0) {
        return;
    }
    if (net_stats_read() || !on) {
        net_stats_paint(px, 1, STATS_GAP);
        gpu_gl1_over(px, STATS_X, STATS_Y * H / 480, STATS_W, STATS_H);
    }
    on = 1;
}
