/*
 * headless.c  The headless programs: N frames of the game, no screen and no sound (host_main.c's options). With
 * --host or --join (net_play.c), a netplay session's side at the game's rate, each side playing its own player's
 * half of the press list; with CFJ_NET_STRESS=N, GekkoNet's rollback check. With --frame-list FILE, the GPU
 * path's frame list written down rather than drawn (gpu_rec.c); with --gpu-null, drawn by a back end that draws
 * nothing, for the host side's costs (tools/speed_gate.sh).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

#include "gpu_draw.h"
#include "gpu_rec.h"
#include "gs_pipe.h"
#include "host.h"
#include "net_play.h"
#include "net_report.h"

static double now_ms(void)
{
    return host_clock_ns() / 1e6;
}

static void sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };

    nanosleep(&ts, NULL);
#endif
}

static NET_FRONT front = { now_ms, sleep_ms, NULL, NULL, NULL, NULL, NULL, 1, 0, 0, NULL, 0, 0, NULL };

/* the session's frames, paced at the game's rate (net_pace keeps the two sides together); the check's as fast as
   they run */
static int net_loop(void)
{
    double next = now_ms(), frame = 1001.0 / 60.0;
    int over;

    while (host_vsyncs < (unsigned)host_frames() && !net_over()) {
        HOST_INPUT in = { { 0, 0 }, 0, 0 };
        double t = now_ms();

        if (net_play() && t < next) {
            net_poll();
            if (next - t > 1.5) {
                sleep_ms(1);
            }
            continue;
        }
        host_presses();
        in.player[0] = host_pad[0].buttons;
        in.player[1] = host_pad[1].buttons;
        net_frame(&in, 1);
        next += frame * (1.0 + net_pace());
        if (t - next > 100) {
            next = t; /* (a stall: not made up all at once) */
        }
    }
    over = net_over();
    if (over) {
        host_log("netplay: over at vsync %u: %s", host_vsyncs, net_over_text());
    } else if (net_end_text()[0] != 0) {
        host_log("netplay: at the end: %s", net_end_text());
    }
    net_close();
    return !over;
}

int main(int argc, char **argv)
{
    const char *frame_list = NULL;
    int i, net, ok = 1, gpu_null = 0;

    net = net_args(&argc, argv);
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--frame-list") && i + 1 < argc) {
            frame_list = argv[++i];
        } else if (!strcmp(argv[i], "--gpu-null")) {
            gpu_null = 1;
        } else if (!host_option(argc, argv, &i)) {
            fprintf(stderr, "usage: %s --data DISC [--card fghtjam.zip] [--backup FILE] [--memcard FILE] [--frames N] [--press P]... "
                            "[--check N] [--shot V,V...] [--gs-dump] [--gs-plain] [--gs-renderer shadow] [--gs-threads N] [--gs-pipe on|off] [--gs-prof FILE] [--vu1 c|interp|check] "
                            "[--crtc sharp|merge] [--wav FILE] [--no-sound] [--stereo] [--log FILE] [--host [PORT] | --join IP:PORT] [--frame-list FILE | --gpu-null]\n", argv[0]);
            return 2;
        }
    }
    if (net && getenv("CFJ_NET_REPORT") != NULL) { /* a test's: each finished match's numbers in the log */
        front.fought = net_report_frame;
        net_report_begin();
    }
    if (net && !net_start(&front)) {
        return 1;
    }
    if (frame_list != NULL) {
        gpu_gs_start(gpu_rec_start(frame_list));
    } else if (gpu_null) {
        gpu_gs_start(&gpu_null_api);
    }
    host_start();
    if (net) {
        ok = net_loop();
    } else {
        while (host_vsyncs < (unsigned)host_frames() && host_frame()) {
        }
    }
    gs_pipe_stop(); /* (the GS side's thread done before its counts are read and the frame list closed) */
    if (frame_list != NULL || gpu_null) {
        gpu_gs_report();
    }
    if (frame_list != NULL) {
        gpu_rec_end();
    }
    host_end();
    return ok ? 0 : 1;
}
