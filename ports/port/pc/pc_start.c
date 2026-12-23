/*
 * pc_start.c  The PC's versions: each a binary of its own (cfj_arcade, cfj_us, cfj_jp, cfj_eu) beside the launcher
 * (cfj); the one cfj.cfg's version names run, or the start screen's choice; a relaunch for F1's VERSION and RESTART
 * with the window's place kept. Each version's binary is the native renderer's (NATIVE.md); cfj.cfg's renderer exact
 * or soft runs the exact renderer's instead, from an exact folder (the package's and a build's), which shares this
 * folder's cfj.cfg, data and saves.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef _WIN32
#include <windows.h>
#endif

#include "host.h"
#include "pc_front.h"
#include "update_check.h"

#ifdef _WIN32
#define EXE ".exe"
#else
#define EXE ""
#endif

static char base[1024];

/* the renderer this program was built with (CMake's CFJ_RENDER; the launcher's is the native one's folder) */
#ifdef CFJ_PC_RENDER
static const int this_exact = sizeof CFJ_PC_RENDER == sizeof "exact" && CFJ_PC_RENDER[0] == 'e';
#else
static const int this_exact = 0;
#endif

/* the PC's own settings in cfj.cfg, after those every platform reads */
static const FRONT_SETTING pc_settings[] = {
    { "renderer", "gpu",
      "What draws the picture: gpu (the graphics card through SDL_GPU: Vulkan, else Direct3D 12) or gl (OpenGL\n"
      "3.3); or the exact renderer, the PS2's GS emulated (slower, the reference): exact (drawn by the graphics card)\n"
      "or soft (by the CPU), from the package's exact folder (F1's RENDERER sets it too, from the next start)" },
    { "gpu_driver", "vulkan", "The GPU renderer's driver: vulkan or direct3d12" },
    { "resolution", "auto",
      "The GPU renderers' internal resolution: 1 to 8 times the PS2's pixels each way, or auto (the least that fills\n"
      "the window's height)" },
    { "scale", "fit",
      "Scaling: fit (as large as fits, at 4:3), integer (the largest whole multiple of 640 by 480 that fits) or\n"
      "stretch (the whole window) (F1's SCALE sets it too)" },
    { "filter", "smooth",
      "The picture's filter as it's scaled: smooth, sharp (the nearest pixel) or pixel (sharp, its edges smoothed)\n"
      "(F1's FILTER sets it too)" },
    { "crtc", "sharp",
      "The soft renderer's picture: sharp (the main read circuit, as PCSX2 shows it) or merge (the two circuits\n"
      "blended as the game asks, the console's softer picture against flicker) (F1's CRTC sets it too)" },
    { "fullscreen", "off", "Full screen: on or off (F11 or Alt+Enter, and F1's FULL SCREEN, set it too)" },
    { "window", "",
      "The window's place and size as X, Y, WIDTH, HEIGHT, kept as it's left (and across F1's VERSION and\n"
      "RESTART); empty for the middle of the screen" },
    { "vsync", "auto",
      "Each picture shown at a refresh: auto (off only where the display is slower than the game), on, or off" },
    { "audio_device", "default",
      "The sound's output: default (the system's), or an output by its name (F1's OUTPUT sets it too)" },
    { "update_check", "on",
      "Whether a newer release is out: on or off. At most once a day, at the start, it asks GitHub for the latest\n"
      "release's version (GitHub sees your IP address); a newer one shows in F1, nothing is downloaded" },
    { "update_remind", "on",
      "The note at the start when a newer release is out: on or off (F1's REMIND ME sets it too)" },
    { "net_mode", "rollback",
      "Netplay (docs/NETPLAY.md): rollback, or delay (delay-based: steady, short connections only) (F1's NETPLAY\n"
      "PLAY sets it too)" },
    { "net_delay", "auto",
      "Netplay's input delay: auto (from the ping), auto_delay (more delay, fewer rollbacks), auto_rollback (the\n"
      "reverse), or 0 to 10 frames (F1's NETPLAY DELAY sets it too)" },
    { "net_lobby", "https://decomp-lobby.com",
      "The online lobby's server (PLAY ONLINE on F1's NETPLAY page). It's only contacted once you open the lobby" },
    { "net_challenges", "on",
      "In the lobby without hosting: other players can challenge you (on), or you show as busy (off)" },
    { "net_direct", "off",
      "The lobby's matches go through its relay, which keeps your IP address from the other player (off). On: straight\n"
      "to the other player, when they have it on too. The ping can be lower, and you can see each other's IP address" },
    { "net_stats", "all",
      "At the top of a match: off, names, ping (names and ping), or all: the frames rolled back (R) and the input\n"
      "delay (D) too (F1's NETPLAY sets it too)" },
};

/* the folder of the native renderer's programs and the launcher: this program's, or for the exact renderer's in
   an exact folder, the one above it */
static const char *programs_folder(void)
{
    static char folder[1024];
    const char *b = SDL_GetBasePath();
    size_t n;

    snprintf(folder, sizeof folder, "%s", b != NULL ? b : "");
    n = strlen(folder);
    if (this_exact && n >= 6 && strncmp(folder + n - 6, "exact", 5) == 0 &&
        (folder[n - 1] == '/' || folder[n - 1] == '\\') && (n == 6 || folder[n - 7] == '/' || folder[n - 7] == '\\')) {
        folder[n - 6] = 0;
    }
    return folder;
}

const char *front_base(void)
{
    if (base[0] == 0) {
        const char *appimage = getenv("APPIMAGE");
        const char *slash = appimage != NULL ? strrchr(appimage, '/') : NULL;

        if (slash != NULL) {
            /* an AppImage runs from a mount of its own: the folder that holds it */
            snprintf(base, sizeof base, "%.*s", (int)(slash + 1 - appimage), appimage);
        } else {
            snprintf(base, sizeof base, "%s", programs_folder());
        }
    }
    return base;
}

/* ---- the window's place: cfj.cfg's window (X, Y, WIDTH, HEIGHT) and fullscreen, the same for the start screen
   and every version, so a relaunch opens where the last window was ---- */

void front_place(SDL_Window *window)
{
    const char *v = config_get("window");
    SDL_Rect r, bounds;
    SDL_DisplayID *displays;
    int i, n = 0, seen = 0;

    if (v != NULL && sscanf(v, "%d , %d , %d , %d", &r.x, &r.y, &r.w, &r.h) == 4 && r.w >= 160 && r.h >= 120 &&
        r.w <= 16384 && r.h <= 16384) {
        /* only where a display still is */
        displays = SDL_GetDisplays(&n);
        for (i = 0; displays != NULL && i < n && !seen; i++) {
            seen = SDL_GetDisplayUsableBounds(displays[i], &bounds) && SDL_HasRectIntersection(&r, &bounds);
        }
        SDL_free(displays);
        if (seen) {
            SDL_SetWindowSize(window, r.w, r.h);
            SDL_SetWindowPosition(window, r.x, r.y);
        }
    }
    if (config_flag("fullscreen", "on", "off", 0) && !front_test_run) {
        SDL_SetWindowFullscreen(window, true);
    }
    SDL_ShowWindow(window);
}

void front_keep_place(SDL_Window *window)
{
    char v[64];
    int x, y, w, h;

    if (window == NULL || (SDL_GetWindowFlags(window) &
                           (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN))) {
        return; /* the window as it was last left in a window */
    }
    if (SDL_GetWindowPosition(window, &x, &y) && SDL_GetWindowSize(window, &w, &h)) {
        snprintf(v, sizeof v, "%d, %d, %d, %d", x, y, w, h);
        if (config_get("window") == NULL || strcmp(config_get("window"), v) != 0) {
            config_set("window", v);
        }
    }
}

/* ---- the versions ---- */

/* a file or folder there (access, not stat: a 32-bit stat fails on a disc image over 2 GB) */
static int is_there(const char *path)
{
    return path != NULL && path[0] != 0 && access(path, 0) == 0;
}

/* this run's --renderer, if given */
static const char *run_renderer;

/* whether the renderer asked for (--renderer, else cfj.cfg's) is the exact renderer's: exact, or soft (its picture
   drawn by the CPU) */
static int want_exact(void)
{
    const char *v = run_renderer != NULL ? run_renderer : config_get("renderer");

    return v != NULL && (strcmp(v, "exact") == 0 || strcmp(v, "soft") == 0);
}

/* a version's program of the exact renderer, if exact, else of the native one, in the programs' folder (in an
   AppImage, its mount, not beside the AppImage): 1 if it's there */
static int binary_of(int program, int exact, char *buf, size_t size)
{
    const char *f = programs_folder(), *name = front_programs[program].name;

    if (exact) {
        snprintf(buf, size, "%sexact/cfj_%s" EXE, f, name);
        return is_there(buf);
    }
    snprintf(buf, size, "%scfj_%s" EXE, f, name);
    return is_there(buf);
}

/* a version's program: the renderer's cfj.cfg asks for, else the native one's */
static const char *binary(int program, char *buf, size_t size)
{
    if (!want_exact() || !binary_of(program, 1, buf, size)) {
        binary_of(program, 0, buf, size);
    }
    return buf;
}

int front_built(int program)
{
    char path[1100];

    if (program == front_program) {
        return 1;
    }
    return program >= 0 && program < FRONT_PROGRAMS && is_there(binary(program, path, sizeof path));
}

int front_found(int program)
{
    char key[32], path[1100];
    const char *v;

    if (program < 0 || program >= FRONT_PROGRAMS) {
        return 0;
    }
    snprintf(key, sizeof key, "%s_data", front_programs[program].name);
    v = config_get(key);
    if (v == NULL || !is_there(front_path(v, path, sizeof path))) {
        return 0;
    }
    v = config_get("arcade_card");
    return program != FRONT_ARCADE || (v != NULL && is_there(front_path(v, path, sizeof path)));
}

/* this run's options, for a relaunch (a copy: net_args takes its own out of argv after) */
#define RUN_ARGS_MOST 64
static int run_argc;
static char *run_argv[RUN_ARGS_MOST + 1];
static int relaunch = -1;
static const char *extra[2]; /* an option added, and its value */

/* a netplay option (--host PORT, --join IP:PORT, --net off): one added in place of this run's, all of which go */
static int net_option(const char *a)
{
    return !strcmp(a, "--host") || !strcmp(a, "--join") || !strcmp(a, "--net");
}

/* this run's option i, NULL when the relaunch leaves it out (with its value: i + 1 too) */
static const char *kept_option(int i)
{
    if (extra[0] != NULL && net_option(extra[0])) {
        if (net_option(run_argv[i])) {
            return NULL;
        }
        if (i > 1 && net_option(run_argv[i - 1]) &&
            (strcmp(run_argv[i - 1], "--host") != 0 || (run_argv[i][0] >= '0' && run_argv[i][0] <= '9'))) {
            return NULL; /* its value (--host's port may be left out, as net_args takes it) */
        }
    }
    return run_argv[i];
}

int front_relaunch(int program)
{
    if (front_test_run || !front_built(program)) {
        return 0;
    }
    relaunch = program;
    return 1;
}

int front_relaunch_with(int program, const char *option, const char *value)
{
    static char copy[1100];

    if (!front_relaunch(program)) {
        return 0;
    }
    snprintf(copy, sizeof copy, "%s", value);
    extra[0] = option;
    extra[1] = copy;
    return 1;
}

#ifdef _WIN32
/* an option as Windows' C runtime splits a command line again: quoted where it has a space or a quote */
static void quote(char *out, size_t size, const char *arg)
{
    size_t n = 0;
    int slashes = 0;

    if (arg[0] != 0 && strpbrk(arg, " \t\"") == NULL) {
        snprintf(out, size, "%s", arg);
        return;
    }
    if (n + 1 < size) {
        out[n++] = '"';
    }
    for (; *arg != 0 && n + 4 < size; arg++) {
        if (*arg == '\\') {
            slashes++;
        } else if (*arg == '"') {
            for (; slashes >= 0 && n + 4 < size; slashes--) {
                out[n++] = '\\';
            }
            slashes = 0;
        } else {
            slashes = 0;
        }
        out[n++] = *arg;
    }
    for (; slashes > 0 && n + 2 < size; slashes--) {
        out[n++] = '\\';
    }
    out[n++] = '"';
    out[n] = 0;
}
#endif

void front_end(void)
{
    char path[1100];
#ifndef _WIN32
    char flag[16] = ""; /* the version's, for the launcher */
#endif
    int i;

    if (relaunch < 0) {
        return;
    }
    binary(relaunch, path, sizeof path);
#if !defined(_WIN32) && defined(CFJ_PC_RENDER) /* (not the launcher, which updates nothing) */
    if (update_status(NULL, NULL) == UPDATE_READY) {
        snprintf(path, sizeof path, "%s", update_image()); /* the new AppImage, not the old one's program */
        snprintf(flag, sizeof flag, "--%s", front_programs[relaunch].name);
    }
#endif
    host_log("relaunch: %s", path);
#ifdef _WIN32
    {
        static char line[8192];
        char one[1200];
        size_t n = 0;
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;

        quote(one, sizeof one, path);
        n += snprintf(line + n, sizeof line - n, "%s", one);
        for (i = 1; i < run_argc + 2 && n < sizeof line; i++) {
            const char *a = i < run_argc ? kept_option(i) : extra[i - run_argc];

            if (a != NULL) {
                quote(one, sizeof one, a);
                n += snprintf(line + n, sizeof line - n, " %s", one);
            }
        }
        memset(&si, 0, sizeof si);
        si.cb = sizeof si;
        if (n >= sizeof line || !CreateProcessA(path, line, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            host_log("relaunch: %s didn't start (error %lu)", path, (unsigned long)GetLastError());
            return;
        }
        CloseHandle(pi.hThread);
        if (front_test_run) {
            WaitForSingleObject(pi.hProcess, INFINITE); /* (a test's harness waits on this one) */
        }
        CloseHandle(pi.hProcess);
    }
#else
    {
        char **args = malloc(sizeof *args * (size_t)(run_argc + 4));
        int n = 1;

        if (args == NULL) {
            return;
        }
        args[0] = path;
        if (flag[0] != 0) {
            args[n++] = flag;
        }
        for (i = 1; i < run_argc; i++) {
            if (kept_option(i) != NULL) {
                args[n++] = run_argv[i];
            }
        }
        if (extra[0] != NULL) {
            args[n++] = (char *)extra[0];
            args[n++] = (char *)extra[1];
        }
        args[n] = NULL;
        execv(path, args);
        host_log("relaunch: %s didn't start", path);
        free(args);
    }
#endif
}

int front_start(int *argc, char **argv)
{
    int i, j, p, flag = -1, want = -1, given = 0, hidden = 0;
    const char *v;

    for (i = j = 1; i < *argc; i++) {
        for (p = 0; p < FRONT_PROGRAMS; p++) {
            if (argv[i][0] == '-' && argv[i][1] == '-' && strcmp(argv[i] + 2, front_programs[p].name) == 0) {
                flag = p;
                break;
            }
        }
        if (p < FRONT_PROGRAMS) {
            continue; /* the version's flag, for this binary only */
        }
        front_test_run |= strcmp(argv[i], "--frames") == 0 || strcmp(argv[i], "--test-run") == 0;
        given |= strcmp(argv[i], "--data") == 0;
        if (strcmp(argv[i], "--renderer") == 0 && i + 1 < *argc) {
            run_renderer = argv[i + 1];
        }
        hidden |= strcmp(argv[i], "--hidden") == 0;
        argv[j++] = argv[i];
    }
    *argc = j;
    argv[j] = NULL;
    for (run_argc = 0; run_argc < *argc && run_argc < RUN_ARGS_MOST; run_argc++) {
        run_argv[run_argc] = argv[run_argc];
    }
    config_start(pc_settings, (int)(sizeof pc_settings / sizeof pc_settings[0]));
    if ((flag < 0 || flag == front_program) && front_program >= 0 && !this_exact && want_exact()) {
        char path[1100];

        /* the exact renderer's program of this version, where it's asked for and there (a test run too) */
        if (binary_of(front_program, 1, path, sizeof path)) {
            relaunch = front_program;
            return 0;
        }
        host_log("renderer: no exact renderer in this copy (an exact folder): the native one draws");
    }
    if (flag >= 0 && flag != front_program) {
        if (front_built(flag)) {
            relaunch = flag; /* (a test run too: the launcher passes it on) */
            return 0;
        }
        host_log("%s: no cfj_%s beside this one", argv[0], front_programs[flag].name);
        if (!front_test_run) {
            start_stop("That version isn't built in this copy.");
        }
        return 0;
    }
    if (front_test_run) {
        if (front_program < 0) {
            host_log("%s: a test run names its version (--arcade, --us, --jp or --eu)", argv[0]);
        }
        return front_program >= 0; /* (the launcher alone: nothing to test) */
    }
    if (front_program >= 0 && (given || front_found(front_program))) {
        return 1;
    }
    v = config_get("version");
    for (p = 0; v != NULL && p < FRONT_PROGRAMS; p++) {
        if (strcmp(v, front_programs[p].name) == 0) {
            want = p;
        }
    }
    if (front_program < 0) {
        int found = 0, last = -1;

        for (p = 0; p < FRONT_PROGRAMS; p++) {
            if (front_built(p) && front_found(p)) {
                found++;
                last = p;
            }
        }
        if (want >= 0 && front_built(want) && front_found(want)) {
            return front_relaunch(want), 0;
        }
        if (want < 0 && found == 1) {
            return front_relaunch(last), 0;
        }
    }
    if (hidden) {
        host_log("%s: no start screen in a hidden window's run: give --data, or the version and data cfj.cfg names",
                 argv[0]);
        return 0;
    }
    p = start_choose(front_program >= 0 ? front_program : want);
    start_close();
    if (p < 0) {
        host_log("start screen: closed without a version");
        return 0;
    }
    config_set("version", front_programs[p].name);
    if (p == front_program) {
        return 1;
    }
    if (!front_relaunch(p)) {
        start_stop("That version isn't built in this copy.");
    }
    return 0;
}
