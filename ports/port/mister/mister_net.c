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
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "host.h"
#include "mister_net.h"
#include "net_play.h"

static volatile CfjJoyShm *page;
static uint32_t cancel_seen;
static double step;
static unsigned left_out;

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

/* while it connects: the room code once there is one; the OSD's Leave gives up */
static int waiting(void)
{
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
    say(text);
    note(text);
}

/* rollback (cfj.cfg's net_mode = delay for delay-based), corrections kept to 3 frames (the ARM runs few in one) */
static NET_FRONT front = { now_ms, sleep_ms, waiting, title, tell, NULL, NULL, 0, 0, 0, NULL, 0, 3 };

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
    ok = net_start(&front);
    if (page != NULL) {
        page->net_state = ok ? CFJ_NET_PLAYING : CFJ_NET_OFF;
        if (ok) {
            say(net_hosting() ? "Playing as player 1" : "Playing as player 2");
        }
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
        net_keep_presses(&in);
        net_poll();
        return 0;
    }
    if (!net_frame(&in, test_run)) {
        net_keep_presses(&in);
        net_poll();
        return 0;
    }
    net_poll();
    return 1;
}

void mister_net_show(void)
{
    net_poll(); /* (what came in while the picture was shown) */
    if (page != NULL) {
        page->net_ping = net_ping();
    }
}

void mister_net_end(void)
{
    const char *said = net_end_text();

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
    net_close();
}
