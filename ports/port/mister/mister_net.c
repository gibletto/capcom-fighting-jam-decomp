/*
 * mister_net.c  The MiSTer's side of the netplay (port/net/net_play.c), started by MiSTer_CFJ's Netplay page with
 * --host or --join. Rollback, or delay-based with cfj.cfg's net_mode = delay. The frames go at the display's rate:
 * one a vsync, with the frames a correction runs again in the same vsync (output off). A side can run few in a
 * frame, so auto's delay keeps corrections within 3 frames where the ping allows (rollback_most); saves go through
 * the undo log, so every frame is saved (full saving). Delay-based, the picture is shown again while the session
 * waits for the other side. Now and then a frame is left out when this side's clock runs ahead of the other's
 * (net_step). The polls stay on the game's thread, after the frame and again after the picture: the second CPU is
 * the GPU driver's thread's, and a poll waiting behind it there comes later than one here.
 *
 * The OSD shows what the session does through the wrapper's page (net_state, net_text, net_code, net_ping), and why
 * it couldn't start or ended as a note.
 *
 * A lobby's match, or a session from the game's menu, begins and ends inside the program (mister_net_match): the
 * game is started again with it, and again after it. A match's two sides meet through the lobby (port/net/lobby.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "host.h"
#include "lobby.h"
#include "mister_lobby.h"
#include "mister_net.h"
#include "net_play.h"
#include "net_report.h"

static volatile CfjJoyShm *page;
static uint32_t cancel_seen;
static double step;
static unsigned left_out;
static int held;

static double now_ms(void)
{
    return host_clock_ns() / 1e6;
}

static void sleep_ms(int ms)
{
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };

    nanosleep(&ts, NULL);
}

static void say(const char *text)
{
    if (page != NULL) {
        snprintf((char *)page->net_text, sizeof page->net_text, "%s", text);
        __atomic_add_fetch(&page->net_serial, 1, __ATOMIC_RELEASE);
    }
}

static void note(const char *text)
{
    if (page != NULL) {
        snprintf((char *)page->note, sizeof page->note, "%s", text);
        __atomic_add_fetch(&page->note_serial, 1, __ATOMIC_RELEASE);
    }
}

int mister_net_leave_asked(void)
{
    int asked = page != NULL && page->net_cancel != cancel_seen;

    if (asked) {
        cancel_seen = page->net_cancel;
    }
    return asked;
}

/* a session begun inside the program: the pads and the picture of the connecting screen */
static int inside; /* MISTER_NET_* */
static int (*match_pads)(uint32_t held[2]);
static void (*match_show)(const uint32_t *frame);
static double match_from;
static int starting; /* in net_start */
static int again;    /* the lobby gave another way to connect: from the start */

static int connecting(int first)
{
    const uint32_t *frame;
    uint32_t held[2];

    if (!match_pads(held) || mister_net_leave_asked() ||
        !mister_lobby_connecting(held, first, lobby_meet_slow(now_ms() - match_from), &frame)) {
        return 0;
    }
    if (frame != NULL) {
        match_show(frame);
    }
    return 1;
}

/* this side's code told, and the host's way opened to the joiner's. 1 when their code came, -1 when they never will */
static int meet(char theirs[24], int *port)
{
    int got = lobby_meet_tick(now_ms(), net_code(), net_port(), theirs, port);

    if (got > 0 && lobby_meet_host() && strcmp(theirs, "NONE") != 0) {
        net_open_way(theirs);
    }
    again |= lobby_meet_moved();
    return got;
}

static int match_waiting(void)
{
    char theirs[24];
    int port;

    if ((meet(theirs, &port) < 0 && lobby_meet_host()) || (again && starting)) {
        return 0;
    }
    return connecting(0);
}

/* while it connects: the room code once there is one; the OSD's Leave gives up */
static int waiting(void)
{
    if (lobby_meeting()) {
        return match_waiting();
    }
    if (inside) {
        return connecting(0);
    }
    if (page == NULL) {
        return 1;
    }
    if (strcmp((const char *)page->net_code, net_code()) != 0) {
        snprintf((char *)page->net_code, sizeof page->net_code, "%s", net_code());
        __atomic_add_fetch(&page->net_serial, 1, __ATOMIC_RELEASE);
    }
    return page->net_cancel == cancel_seen;
}

static void title(const char *text)
{
    say(text);
}

static void tell(const char *text)
{
    host_log("netplay: %s", text);
    if (lobby_meeting()) {
        lobby_say(text);
        return;
    }
    say(text);
    note(text);
}

/* rollback (cfj.cfg's net_mode = delay for delay-based), corrections kept to 3 frames (the ARM runs few in one) */
static NET_FRONT front = { now_ms, sleep_ms, waiting, title, tell, NULL, NULL, 0, 0, 0, NULL, 0, 3 };

/* 1 it runs, 0 it doesn't, -1 the TURN service failed and the lobby gives another way */
int mister_net_start(volatile CfjJoyShm *p, double display_hz, void (*set_rate)(double hz))
{
    int ok;

    page = p != NULL && p->version >= 4 ? p : NULL;
    if (page != NULL) {
        cancel_seen = page->net_cancel;
        page->net_ping = -1;
        page->net_code[0] = 0;
        page->net_state = CFJ_NET_CONNECTING;
    }
    front.rate = display_hz;
    front.screen_hz = display_hz;
    front.set_rate = display_hz > 0 ? NULL : set_rate;
    host_log("netplay: %s", display_hz > 0 ? "at the display's rate" : "this program pacing itself");
    starting = 1;
    ok = net_start(&front);
    starting = 0;
    if (!ok && (again || (net_way_lost() && lobby_meet_fall()))) {
        return -1;
    }
    if (!ok && net_way_lost()) {
        tell("Netplay: the relay didn't answer.");
    }
    if (page != NULL) {
        page->net_state = ok ? CFJ_NET_PLAYING : CFJ_NET_OFF;
        if (ok) {
            say(net_hosting() ? "Playing as player 1" : "Playing as player 2");
        }
    }
    return ok;
}

/* through the relay, or directly: known once both sides are at the meeting */
static int find_way(void)
{
    const char *relay, *ticket;
    int way;

    while ((way = lobby_meet_way(&relay, &ticket)) == 0) {
        if (!match_waiting()) {
            return 0;
        }
        sleep_ms(5);
    }
    again = 0;
    return way == 1 || (way == 2 && net_lane(relay, ticket));
}

/* the joiner has nothing to join till the host's code comes; a host with no code can still be found on this network */
static int find_host(void)
{
    char theirs[24], to[32], *args[4] = { "", "--join", to, NULL };
    int port = 0, got, n = 3;

    while ((got = meet(theirs, &port)) == 0) {
        if (again) {
            return -1;
        }
        if (!connecting(0)) {
            return 0;
        }
        sleep_ms(5);
    }
    if (got < 0) {
        return 0;
    }
    if (strcmp(theirs, "NONE") == 0) {
        snprintf(to, sizeof to, "lan:%d", port);
    } else {
        snprintf(to, sizeof to, "%s/%d", theirs, port);
    }
    net_args(&n, args);
    return 1;
}

int mister_net_inside(void)
{
    return inside;
}

static int try_match(int kind, volatile CfjJoyShm *p, double display_hz, void (*set_rate)(double hz))
{
    char *host[] = { "", "--host", NULL }, *lan[] = { "", "--join", "lan", NULL };
    int n = 2, three = 3, found;

    if (kind == MISTER_NET_LOBBY && !find_way()) {
        return 0;
    }
    if (kind == MISTER_NET_JOIN_LAN) {
        net_args(&three, lan);
    } else if (kind == MISTER_NET_HOST) {
        net_args(&n, host);
    } else if (lobby_meet_host()) {
        net_port_told();
        net_args(&n, host);
    } else if ((found = find_host()) <= 0) {
        return found;
    }
    return mister_net_start(p, display_hz, set_rate);
}

int mister_net_match(int kind, volatile CfjJoyShm *p, double display_hz, void (*set_rate)(double hz),
                     int (*pads)(uint32_t held[2]), void (*show)(const uint32_t *frame))
{
    int ok;

    page = p != NULL && p->version >= 4 ? p : NULL;
    if (page != NULL) {
        cancel_seen = page->net_cancel;
    }
    inside = kind;
    match_pads = pads;
    match_show = show;
    match_from = now_ms();
    again = 0;
    step = 0;
    left_out = 0;
    front.fought = kind == MISTER_NET_LOBBY ? net_report_frame : NULL;
    net_report_begin();
    if (!connecting(1)) {
        return 0;
    }
    while ((ok = try_match(kind, p, display_hz, set_rate)) < 0) {
        net_close();
    }
    return ok;
}

int mister_net_frame(int test_run)
{
    HOST_INPUT in = { { 0, 0 }, 0, 0 };
    double s;

    if (test_run) {
        host_presses();
    }
    in.player[0] = host_pad[0].buttons;
    in.player[1] = host_pad[1].buttons;
    /* ahead of the other side by its clock (not by a stall): a frame left out, at each whole one; behind, the other
       side leaves one out (this side doesn't catch up) */
    s = net_step();
    step = s == 0 ? 0 : step + s < -1.0 ? -1.0 : step + s;
    if (step >= 1.0) {
        step -= 1.0;
        left_out++;
        held = 1;
        net_keep_presses(&in);
        net_poll();
        return 0;
    }
    if (!net_frame(&in, test_run)) {
        net_keep_presses(&in);
        held = net_wait_holds();
        net_poll();
        return 0;
    }
    held = 0;
    net_poll();
    return 1;
}

int mister_net_held(void)
{
    return held;
}

void mister_net_show(void)
{
    net_poll(); /* (what came in while the picture was shown) */
    if (page != NULL) {
        page->net_ping = net_ping();
    }
    mister_lobby_stats();
}

void mister_net_end(void)
{
    int lobby = lobby_meeting();
    char said[256] = "";

    if (lobby && net_over() && strncmp(net_over_text(), NET_LEFT, strlen(NET_LEFT)) == 0) {
        snprintf(said, sizeof said, "%s left the match", lobby_meet_name());
    } else if (net_on()) {
        snprintf(said, sizeof said, "%s", net_end_text());
    }

    if (left_out != 0) {
        host_log("netplay: %u frames left out for this side's clock", left_out);
    }
    if (said[0] != 0) {
        tell(said);
    }
    if (page != NULL) {
        page->net_state = CFJ_NET_OFF;
        page->net_code[0] = 0;
    }
    lobby_meet_cut(); /* why it ended goes into the file before the goodbye, which takes a moment */
    net_close();
    mister_lobby_stats();
    if (inside) {
        inside = 0;
        net_game_back();
        front.fought = NULL;
    }
    if (lobby) {
        lobby_meet_end();
        lobby_open(); /* (it opens again where it was) */
        if (said[0] != 0) {
            lobby_say(said);
        }
    }
}
