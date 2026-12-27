/*
 * pc_net.c  The PC's side of the netplay (pc_net.h): the session's clock, the screens while it connects and when it
 * ends (pc_netpage.c), and the lobby's match, whose two sides meet through the lobby
 */

#include <stdio.h>
#include <string.h>

#include "front.h"
#include "host.h"
#include "lobby.h"
#include "menu.h"
#include "net_report.h"
#include "pc_front.h"
#include "pc_input.h"
#include "pc_net.h"
#include "pc_netpage.h"

static SDL_Window *win;
static void (*show)(void);
static int quit_asked;
static int redraw;
enum { PAGE_NONE, PAGE_CONNECTING, PAGE_SAID };
static int page;
static const char *said_text;
static int said_back;
static double lobby_from; /* when the lobby's match began to connect */
static int lobby_late;    /* its screen says it is taking long */
static int in_match;      /* the title names the match: a code that comes late doesn't change it */

static double now(void)
{
    return (double)SDL_GetPerformanceCounter() * 1000.0 / (double)SDL_GetPerformanceFrequency();
}

static void wait_ms(int ms)
{
    SDL_Delay((Uint32)ms);
}

void pc_net_window(SDL_Window *window, void (*present)(void))
{
    win = window;
    show = present;
}

int pc_net_page(uint32_t *frame, int w, int h)
{
    if (page == PAGE_CONNECTING) {
        netpage_connecting_draw(frame, w, h);
    } else if (page == PAGE_SAID) {
        netpage_said_draw(frame, w, h, said_text, said_back);
    }
    return page != PAGE_NONE;
}

static void draw_page(int which)
{
    if (redraw) {
        page = which;
        show();
        page = PAGE_NONE;
        redraw = 0;
    }
}

static char their_code[24];
static int their_port, their_got; /* 1 when their code has come, -1 when the meeting failed */
static int again;                 /* the lobby gave another way to connect: from the start */
static int starting;              /* in net_start */

/* a lobby's match: this side's code told, and the host's way opened to the joiner's. Their code comes only once, so
   it's kept. Below 0 when the meeting failed */
static int meet(void)
{
    int got = lobby_meet_tick(now(), net_code(), net_port(), their_code, &their_port);

    if (got > 0 && lobby_meet_host() && strcmp(their_code, "NONE") != 0) {
        net_open_way(their_code);
    }
    if (got != 0) {
        their_got = got;
    }
    if (lobby_meet_moved()) {
        again = 1;
        their_got = got < 0 ? got : 0;
    }
    if (lobby_from == 0) {
        lobby_from = now();
    }
    redraw |= got != 0;
    return got;
}

int pc_net_waited(void)
{
    return lobby_from != 0 && lobby_meet_slow(now() - lobby_from);
}

/* drawn again only when something changed: a frame shown waits for the display, which the ping would count */
static int waiting(void)
{
    SDL_Event e;

    if (lobby_meeting()) {
        static int asks;
        int got;

        redraw |= asks != lobby_meet_asks();
        asks = lobby_meet_asks();
        got = meet();
        if (again && starting) {
            return 0;
        }
        if (got < 0 && lobby_meet_host()) {
            pc_net_said(lobby_note(), 1);
            return 0;
        }
        redraw |= !lobby_late && pc_net_waited();
        lobby_late = pc_net_waited();
    }
    while (SDL_PollEvent(&e)) {
        input_event(&e); /* the controllers found at the start come as events */
        if (e.type == SDL_EVENT_QUIT) {
            quit_asked = 1;
            return 0;
        }
        if (front_test_run ? e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE
                           : !netpage_connecting_event(&e)) {
            return 0;
        }
        redraw |= e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
                  (e.type >= SDL_EVENT_WINDOW_FIRST && e.type <= SDL_EVENT_WINDOW_LAST);
    }
    if (!front_test_run) {
        draw_page(PAGE_CONNECTING);
    }
    return 1;
}

static void title(const char *text)
{
    char with[80];

    if (in_match) {
        return;
    }
    in_match = strstr(text, ": netplay") != NULL;
    if (lobby_meeting() && !in_match) {
        /* connecting: who it is, not the codes and addresses */
        snprintf(with, sizeof with, "%s: connecting to %s", front_programs[front_program].title, lobby_meet_name());
        text = with;
    }
    if (win != NULL) {
        SDL_SetWindowTitle(win, text);
    }
    redraw = 1;
}

void pc_net_said(const char *text, int back)
{
    host_log("netplay: %s", text);
    if (front_test_run || quit_asked) {
        return;
    }
    said_text = text;
    said_back = back;
    redraw = 1;
    for (;;) {
        SDL_Event e;

        while (SDL_PollEvent(&e)) {
            input_event(&e);
            if (e.type == SDL_EVENT_QUIT) {
                quit_asked = 1;
                return;
            }
            if (netpage_said_event(&e)) {
                return;
            }
            redraw |= e.type >= SDL_EVENT_WINDOW_FIRST && e.type <= SDL_EVENT_WINDOW_LAST;
        }
        draw_page(PAGE_SAID);
        SDL_Delay(10);
    }
}

int pc_net_quit_asked(void)
{
    return quit_asked;
}

static void say_error(const char *text)
{
    lobby_meet_leave();
    pc_net_said(text, 1);
}

static NET_FRONT front = { now, wait_ms, waiting, title, say_error, NULL, NULL, 1, 0, 0, NULL, 0 };

/* the lobby's match: how the two connect, and for the joiner where; 0 when they can't, or the player gave up, -1 when
   the lobby gives another way */
static int find_match(void)
{
    const char *relay, *ticket;
    char to[32], *args[4] = { "", "--join", to, NULL };
    int way, n = 3;

    while ((way = lobby_meet_way(&relay, &ticket)) == 0) {
        if (!waiting()) {
            return 0;
        }
        SDL_Delay(5);
    }
    again = 0;
    if (way < 0 || (way == 2 && !net_lane(relay, ticket))) {
        pc_net_said(lobby_note(), 1);
        return 0;
    }
    if (lobby_meet_host()) {
        net_port_told();
        return 1;
    }
    /* the joiner has nothing to join till the host's code comes */
    while (their_got == 0) {
        if (!waiting()) {
            return 0;
        }
        if (again) {
            return -1;
        }
        SDL_Delay(5);
    }
    if (their_got < 0) {
        pc_net_said(lobby_note(), 1);
        return 0;
    }
    /* a host with no code can still be found on this network */
    if (strcmp(their_code, "NONE") == 0) {
        snprintf(to, sizeof to, "lan:%d", their_port);
    } else {
        snprintf(to, sizeof to, "%s/%d", their_code, their_port);
    }
    net_args(&n, args);
    return 1;
}

/* one try at the session: 1 it runs, 0 it's given up, -1 the TURN service failed and the lobby gives another way */
static int try_connect(void)
{
    int ok;

    their_got = again = 0;
    if (lobby_meeting() && (ok = find_match()) <= 0) {
        return ok;
    }
    starting = 1;
    ok = net_start(&front);
    starting = 0;
    if (!ok && (again || (net_way_lost() && lobby_meet_fall()))) {
        return -1;
    }
    if (!ok && net_way_lost()) {
        say_error("Netplay: the relay didn't answer.");
    }
    return ok;
}

int pc_net_connect(void)
{
    const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
    int ok;

    redraw = 1;
    netpage_connecting_fresh();
    front.screen_hz = m != NULL ? m->refresh_rate : 0;
    front.fought = lobby_meeting() ? net_report_frame : NULL;
    net_report_begin();
    while ((ok = try_connect()) < 0) {
        char *host[] = { "", "--host", NULL };
        int two = 2;

        net_close();
        if (lobby_meet_host()) {
            net_args(&two, host); /* the joiner's place is set in find_match */
        }
    }
    return ok;
}

static int asked, leave;
static char ask_option[8], ask_value[64];

void pc_net_ask(const char *option, const char *value)
{
    asked = 1;
    snprintf(ask_option, sizeof ask_option, "%s", option != NULL ? option : "");
    snprintf(ask_value, sizeof ask_value, "%s", value != NULL ? value : "");
}

int pc_net_asked(void)
{
    int was = asked;

    asked = 0;
    return was;
}

int pc_net_begin(void)
{
    char *args[] = { "", ask_option, ask_value, NULL }, *host[] = { "", "--host", NULL, NULL };
    char *lan[] = { "", "--join", "lan", NULL };
    int n = 3, two = 2;

    if (ask_option[0] != 0) {
        lobby_close();
        net_args(&n, args);
    } else if (lobby_meet_host()) {
        net_args(&two, host);
    } else {
        net_args(&n, lan); /* the joiner's place is set in find_match */
    }
    return pc_net_connect();
}

int pc_net_left_lobby(void)
{
    return lobby_meeting() && net_over() && strncmp(net_over_text(), NET_LEFT, strlen(NET_LEFT)) == 0;
}

int pc_net_end(void)
{
    int lobby = lobby_meeting();

    lobby_meet_cut(); /* why it ended goes into the file before the goodbye, which takes a moment */
    net_close();
    net_game_back();
    lobby_meet_end();
    if (!lobby) {
        lobby_close(); /* after its own match, the lobby opens again where it was */
    }
    lobby_from = 0;
    lobby_late = 0;
    in_match = 0;
    return lobby;
}

void pc_net_leave(void)
{
    leave = 1;
}

int pc_net_leaving(void)
{
    int was = leave;

    leave = 0;
    return was;
}

void pc_net_turn(void)
{
    int state = lobby_state();

    if (net_on()) {
        if (state == LOBBY_MATCHED) {
            lobby_tick((double)SDL_GetTicks()); /* what the others do, for the lobby afterwards */
        }
        return;
    }
    if (state == LOBBY_OFF) {
        return;
    }
    lobby_tick((double)SDL_GetTicks());
    if (lobby_asked() != NULL && !netpage_up() && !menu_capturing()) {
        if (menu_active()) {
            menu_close();
        }
        netpage_open(0);
    }
    if (lobby_state() == LOBBY_MATCHED) {
        pc_net_ask(NULL, NULL);
    }
}
