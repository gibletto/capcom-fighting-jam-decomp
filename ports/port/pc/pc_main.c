/*
 * pc_main.c  A version's program on the PC (SDL3): the game in a window, its picture scaled to it, its sound, and the
 * front end (pc_front.h: F1's menu, the controls, cfj.cfg). The launcher (pc_launch.c) starts the one cfj.cfg names.
 *
 *   cfj_arcade [--data DVD] [--card fghtjam.zip] [--renderer gpu|gl|soft] [--resolution auto|N] [--hidden]
 *              [host options...]
 *   cfj_us [--data DISC] [--renderer gpu|gl|soft] [--resolution auto|N] [--hidden] [host options...]
 *
 * The renderer: gpu, the frame's draws drawn by the GPU through SDL_GPU (port/gpu; Vulkan, then Direct3D 12); gl,
 * the same through OpenGL 3.3; or, in the exact renderer's program (CMake's CFJ_RENDER, NATIVE.md), soft, the
 * reference renderer's picture (exact, the exact program's gpu). gpu unless cfj.cfg's renderer or --renderer says
 * otherwise; where it can't be had, gl, then soft. cfj.cfg's exact or soft starts the exact program (pc_start.c). The GPU renderers draw at an internal resolution
 * (--resolution, or cfj.cfg's resolution, which F1 changes): N times the PS2's pixels each way (1 to 8), or auto,
 * enough for the window's height; their shots (--shot, F12) are at it. --frames N ends the run after N frames, and
 * --hidden never shows the window nor reads the gamepads (tests). Without --data the paths come from cfj.cfg beside
 * the program (arcade_data, arcade_card, us_data...), or the start screen asks. The log goes to cfj_NAME.log there
 * unless --log names another.
 *
 * Netplay (port/net, pc_net.c): --host [PORT], or --join CODE|IP:PORT or a cfj://join/ link, connects before the
 * game's first frame; the menu's and the lobby's sessions start the game again. A session then runs the frames, each
 * side on its own pad 1, and nothing pauses the game. When it's over the player's own game starts again.
 */

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gpu_gl.h"
#include "gpu_gl1.h"
#include "gpu_gs.h"
#include "gpu_sdl.h"
#include "host.h"
#include "lobby.h"
#include "pad_fix.h"
#include "pc_audio.h"
#include "pc_front.h"
#include "pc_menu.h"
#include "pc_net.h"
#include "pc_netpage.h"
#include "pc_save.h"
#include "snd.h"

#ifdef CFJ_ARCADE
#define PROGRAM "arcade"
#define FRONT FRONT_ARCADE
#elif defined(CFJ_JP)
#define PROGRAM "jp"
#define FRONT FRONT_JP
#elif defined(CFJ_EU)
#define PROGRAM "eu"
#define FRONT FRONT_EU
#else
#define PROGRAM "us"
#define FRONT FRONT_US
#endif
#define TITLE (front_programs[FRONT].title)

#define FRAME_HZ 59.94 /* NTSC's field rate, the board's and the PS2's */
#define PIC_MAX 1024

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static int tex_w, tex_h;
static SDL_GPUDevice *gpu;          /* the GPU renderer's, or NULL */
static SDL_GLContext glc;           /* the OpenGL renderer's, or NULL */
static int gl1;                     /* the OpenGL 1 back end (gpu_gl1.c, the MiSTer's) on it, for tests */
static SDL_GPUTexture *gpu_wrapped; /* the target the picture's texture wraps */
static char base[1024]; /* the program's folder, with its separator */
static int resolution = -1; /* --resolution's: 1 to 8, 0 for auto, -1 for cfj.cfg's (F1's) */
static int picture_h = 448; /* the game's picture's height in the PS2's pixels, as last shown */

static const char *config(const char *key);

/* The timer paces the game; vsync only times each present to a refresh, so that a picture never tears. A display
   slower than the game's rate (a 50 Hz TV) would hold the game back, so there it's off. cfj.cfg's vsync = on or off
   decides it instead */
static int vsync_on = -1;

static void set_vsync(void)
{
    const char *want = config("vsync");
    const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    int hz = m != NULL ? (int)(m->refresh_rate + 0.5f) : 0, on;

    if (want != NULL && (strcmp(want, "on") == 0 || strcmp(want, "off") == 0)) {
        on = strcmp(want, "on") == 0;
    } else {
        on = !(hz > 0 && hz < FRAME_HZ - 0.5);
    }
    if (on != vsync_on) {
        if (glc != NULL ? !SDL_GL_SetSwapInterval(on) : !SDL_SetRenderVSync(renderer, on)) {
            host_log("pacing: vsync not set (%s)", SDL_GetError());
        }
        vsync_on = on;
        host_log("pacing: a timer at %.2f Hz, vsync %s (the display at %d Hz%s)", FRAME_HZ, on ? "on" : "off", hz,
                 want != NULL ? ", as cfj.cfg says" : "");
    }
}

static void show_fatal(const char *message)
{
    if (!front_hidden) { /* (a hidden window's tests have the log) */
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITLE, message, window);
    }
}

/* the log opened before anything can stop the start, so every early end says why: --log's file, else
   cfj_PROGRAM.log beside the program; and --hidden noted, for show_fatal */
static void open_log(int argc, char **argv)
{
    static char path[1100];
    char *opt[] = { "", "--log", path };
    int i, k = 1;

    snprintf(path, sizeof path, "%scfj_%s.log", base, PROGRAM);
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--log") && i + 1 < argc) {
            snprintf(path, sizeof path, "%s", argv[++i]);
        } else if (!strcmp(argv[i], "--hidden")) {
            front_hidden = 1;
        }
    }
    host_option(3, opt, &k);
}

/* cfj.cfg's value for key, or NULL */
static const char *config(const char *key)
{
    return config_get(key);
}

/* the pads for the frame (pc_input.c; select is the arcade's coin, namco_host.c) */
static void set_input(void)
{
    front_input();
}

/* where the picture goes in the window: cfj.cfg's scale */
static SDL_FRect fit(void)
{
    int ww, wh;

    if (glc != NULL) {
        SDL_GetWindowSizeInPixels(window, &ww, &wh);
    } else {
        SDL_GetRenderOutputSize(renderer, &ww, &wh);
    }
    return front_fit(ww, wh);
}

/* the GPU renderers' internal resolution for a picture h pixels high in the window: the setting's, or (auto) the
   least that fills it */
static void set_resolution(float h)
{
    int want = resolution >= 0 ? resolution : front_resolution();
    int k = want > 0 ? want : (int)((h + picture_h - 1) / picture_h), was = gpu_gs_scale();

    k = k < 1 ? 1 : k > 8 ? 8 : k;
    if (k != was) {
        gpu_gs_set_scale(k);
        host_log("gpu: internal resolution %dx", k);
    }
}

/* the picture, scaled into the window, the rest black: the GPU's target as it is, or the reference renderer's read
   out; F1's menu over it */
static void present(void)
{
    static uint32_t pic[PIC_MAX * PIC_MAX];
    SDL_FRect dst;
    int w, h;

    if (glc != NULL) {
        SDL_GetWindowSizeInPixels(window, &w, &h);
        dst = fit();
        set_resolution(dst.h);
        if (gl1) {
            gpu_gl1_present(w, h, (int)dst.x, (int)dst.y, (int)dst.w, (int)dst.h,
                            front_filter() == SDL_SCALEMODE_LINEAR);
            SDL_GL_SwapWindow(window);
            return;
        }
        gpu_gl_nearest = front_filter() != SDL_SCALEMODE_LINEAR;
        gpu_gl_present(w, h, dst.x, dst.y, dst.w, dst.h);
        front_overlay();
        SDL_GL_SwapWindow(window);
        return;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (gpu != NULL) {
        set_resolution(fit().h);
        SDL_GPUTexture *t = gpu_sdl_picture(&w, &h);

        if (t != NULL) {
            picture_h = h / gpu_gs_scale();
            if (texture == NULL || t != gpu_wrapped) {
                SDL_PropertiesID props = SDL_CreateProperties();

                if (texture != NULL) {
                    SDL_DestroyTexture(texture);
                }
                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_ABGR8888);
                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STATIC);
                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, w);
                SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, h);
                SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, t);
                texture = SDL_CreateTextureWithProperties(renderer, props);
                SDL_DestroyProperties(props);
                gpu_wrapped = t;
                if (texture != NULL) {
                    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE); /* (the frame's alpha isn't shown) */
                }
            }
            if (texture != NULL) {
                SDL_SetTextureScaleMode(texture, front_filter());
                dst = fit();
                SDL_RenderTexture(renderer, texture, NULL, &dst);
            }
        }
    } else if (gs_host_picture(pic, PIC_MAX, PIC_MAX, &w, &h)) {
        if (texture == NULL || w != tex_w || h != tex_h) {
            if (texture != NULL) {
                SDL_DestroyTexture(texture);
            }
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
            tex_w = w;
            tex_h = h;
        }
        SDL_UpdateTexture(texture, NULL, pic, w * 4);
        SDL_SetTextureScaleMode(texture, front_filter());
        dst = fit();
        SDL_RenderTexture(renderer, texture, NULL, &dst);
    }
    front_overlay();
    SDL_RenderPresent(renderer);
}

/* the OpenGL renderer: a 3.3 core context on a window made for it */
static int open_gl(void)
{
    SDL_DestroyWindow(window);
    window = SDL_CreateWindow(TITLE, 960, 720,
                              SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_OPENGL |
                                  SDL_WINDOW_HIDDEN);
    if (window == NULL) {
        host_fatal("SDL_CreateWindow: %s", SDL_GetError());
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, gl1 ? 2 : 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, gl1 ? 1 : 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        gl1 ? SDL_GL_CONTEXT_PROFILE_COMPATIBILITY : SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    glc = SDL_GL_CreateContext(window);
    if (glc == NULL) {
        host_log("renderer: no gl (%s)", SDL_GetError());
        return 0;
    }
    if (gl1 ? !gpu_gl1_start((void *(*)(const char *))SDL_GL_GetProcAddress) : !gpu_gl_start()) {
        SDL_GL_DestroyContext(glc);
        glc = NULL;
        host_log("renderer: no gl");
        return 0;
    }
    host_log("renderer: %s", gl1 ? "gl1" : "gl");
    return 1;
}

/* the renderer: the GPU's (SDL_GPU's device, Vulkan first, then SDL's choice (Direct3D 12 on Windows), or
   cfj.cfg's gpu_driver first, and SDL's renderer on it to show the picture); else OpenGL 3.3's; else SDL's own
   with the reference renderer's picture */
static void open_renderer(const char *want)
{
    const char *drivers[2] = { "vulkan", NULL };
    int i;

    if (config("gpu_driver") != NULL) {
        static char driver[64];

        snprintf(driver, sizeof driver, "%s", config("gpu_driver"));
        drivers[0] = driver;
    }
    gl1 = want != NULL && strcmp(want, "gl1") == 0;
    if (want == NULL || (strcmp(want, "soft") != 0 && strcmp(want, "gl") != 0 && !gl1)) {
        for (i = 0; i < 2 && renderer == NULL; i++) {
            gpu = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXBC | SDL_GPU_SHADERFORMAT_SPIRV, false, drivers[i]);
            if (gpu == NULL) {
                continue;
            }
            renderer = SDL_CreateGPURenderer(gpu, window);
            if (renderer == NULL || !gpu_sdl_start(gpu)) {
                if (renderer != NULL) {
                    SDL_DestroyRenderer(renderer);
                    renderer = NULL;
                }
                SDL_DestroyGPUDevice(gpu);
                gpu = NULL;
            }
        }
        if (gpu != NULL) {
            host_log("renderer: gpu (SDL_GPU's %s)", SDL_GetGPUDeviceDriver(gpu));
            return;
        }
        host_log("renderer: no gpu (%s)", SDL_GetError());
    }
    if ((want == NULL || strcmp(want, "soft") != 0) && open_gl()) {
        return;
    }
#ifdef _WIN32
    /* Direct3D 11 (Direct3D 9 holds a windowed present with vsync for several refreshes) */
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");
#endif
    renderer = SDL_CreateRenderer(window, NULL);
    if (renderer == NULL) {
        SDL_ResetHint(SDL_HINT_RENDER_DRIVER);
        renderer = SDL_CreateRenderer(window, NULL);
    }
    if (renderer == NULL) {
        host_fatal("SDL_CreateRenderer: %s", SDL_GetError());
    }
    host_log("renderer: soft (SDL's %s)", SDL_GetRendererName(renderer));
}

/* the session over or left: the player's own game again, with the lobby over it when the match was the lobby's. 0 when
   the program ends */
static int session_end(void)
{
    char left[64] = "", said[256] = "";
    int lobby;

    if (front_test_run) {
        return 0;
    }
    if (pc_net_left_lobby()) {
        snprintf(left, sizeof left, "%s left the match", lobby_meet_name());
    } else {
        snprintf(said, sizeof said, "%s", net_end_text());
    }
    lobby = pc_net_end(); /* before the message waits for a key: the other side isn't left waiting too */
    if (said[0] != 0) {
        pc_net_said(said, 1);
    }
    if (pc_net_quit_asked() || !host_restart()) {
        return 0;
    }
    if (lobby) {
        netpage_open(0);
        lobby_say(left);
    }
    return 1;
}

/* the match a screen asked for: the other side found, and the game started again with it. Given up or refused, the
   game goes on from where it was */
static int session_begin(void)
{
    int lobby;

    if (menu_active()) {
        menu_close();
    }
    netpage_close();
    if (pc_net_begin()) {
        return host_restart();
    }
    lobby = pc_net_end();
    if (lobby && !pc_net_quit_asked()) {
        netpage_open(0);
    }
    return !pc_net_quit_asked();
}

int main(int argc, char **argv)
{
    int i, have_data = 0, have_frames = 0, paused = 0, running = 1, shots = 0, hidden = 0;
    const char *want_renderer = NULL, *want_resolution = NULL, *import_card = NULL;
    Uint64 freq, next, second, busy = 0, shown = 0;
    unsigned frames_second = 0;

    SDL_SetMainReady();
    snprintf(base, sizeof base, "%s", front_base());
    open_log(argc, argv);
    host_fatal_hook = show_fatal;
#ifdef _WIN32
    pad_fix();
#endif
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        host_fatal("SDL_Init: %s", SDL_GetError());
    }
    front_program = FRONT;
    if (!front_start(&argc, argv)) {
        SDL_Quit();
        front_end(); /* another version started, or the player quit */
        return 0;
    }
    net_keep_path = front_path;
    net_args(&argc, argv); /* --host, --join */
    for (i = 1; i < argc; i++) {
        have_data |= !strcmp(argv[i], "--data");
        have_frames |= !strcmp(argv[i], "--frames") || !strcmp(argv[i], "--test-run");
        if (!strcmp(argv[i], "--log") && i + 1 < argc) {
            i++; /* (open_log's) */
        } else if (!strcmp(argv[i], "--renderer") && i + 1 < argc) {
            want_renderer = argv[++i];
        } else if (!strcmp(argv[i], "--resolution") && i + 1 < argc) {
            want_resolution = argv[++i];
        } else if (!strcmp(argv[i], "--hidden")) {
            hidden = 1;
        } else if (!strcmp(argv[i], "--import-card") && i + 1 < argc) {
            import_card = argv[++i];
        } else if (!host_option(argc, argv, &i)) {
            host_fatal("%s: unknown option %s", argv[0], argv[i]);
        }
    }
    if (!have_data) {
        front_data_options();
    }

    window = SDL_CreateWindow(TITLE, 960, 720,
                              SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN);
    if (window == NULL) {
        host_fatal("SDL_CreateWindow: %s", SDL_GetError());
    }
    if (want_renderer == NULL) {
        want_renderer = config("renderer");
    }
    if (want_renderer != NULL && strcmp(want_renderer, "soft") == 0 && strcmp(host_render, "native") == 0) {
        host_log("renderer: soft is the exact renderer's picture, not this program's: gpu");
        want_renderer = NULL; /* (no exact folder to run it from: pc_start.c) */
    }
    open_renderer(gs_plain ? "soft" : want_renderer); /* (--gs-plain checks the reference renderer) */
    if (want_resolution != NULL) {
        resolution = strcmp(want_resolution, "auto") != 0 ? atoi(want_resolution) : 0;
    }
    set_vsync();
    front_hidden = hidden; /* (a test run takes only its presses) */
    front_window(window, glc != NULL ? NULL : renderer,
                 gpu != NULL ? RENDERER_GPU : glc != NULL ? RENDERER_GL : RENDERER_SOFT);
    if (gpu != NULL || glc != NULL) {
        gs_host_shot_hook = gpu_gs_shot;
        set_resolution(fit().h);
    }
    pc_save_start(base, config, have_frames, import_card);
    host_can_restart = 1;
    host_start();
    pc_net_window(window, present);
    if (!pc_net_connect()) { /* (a session's game starts as a new machine finds it: no card, no backup) */
        if (front_test_run || pc_net_quit_asked()) {
            net_close();
            lobby_meet_end();
            host_end();
            SDL_Quit();
            return pc_net_quit_asked() ? 0 : 1;
        }
        pc_net_end(); /* given up, or refused: the game alone */
    }
    front_sound_start();

    freq = SDL_GetPerformanceFrequency();
    next = SDL_GetPerformanceCounter();
    second = next;
    while (running) {
        SDL_Event e;
        Uint64 now;
        int ran = 0;

        while (SDL_PollEvent(&e)) {
            if (e.type != SDL_EVENT_QUIT && front_event(&e)) {
                continue; /* F1's menu, the controllers, full screen */
            }
            if (e.type == SDL_EVENT_QUIT) {
                running = 0;
            } else if (e.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED) {
                set_vsync(); /* moved to another display */
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                SDL_Scancode k = e.key.scancode;

                if (k == SDL_SCANCODE_ESCAPE) {
                    running = 0;
                } else if (k == SDL_SCANCODE_P && !net_on()) {
                    paused = !paused;
                    next = SDL_GetPerformanceCounter();
                } else if (k == SDL_SCANCODE_F12) {
                    char name[1100];

                    snprintf(name, sizeof name, "%scfj_%s_%03d.bmp", base, PROGRAM, shots++);
                    host_log("%s %s", gs_host_shot(name) ? "shot" : "no picture for", name);
                }
            }
        }
        if (!front_test_run && running) {
            pc_net_turn();
            if (pc_net_leaving() && net_on()) {
                running = session_end();
            } else if (pc_net_asked() && !net_on()) {
                paused = 0;
                running = session_begin();
            }
        }
        now = SDL_GetPerformanceCounter();
        /* the game's frames due now, two at most: a slow host runs slow rather than skipping */
        if (now > next && now - next > freq / 4) {
            next = now;
        }
        if (front_paused() && !net_on()) {
            next = now; /* F1's menu holds the game (not a netplay session's) */
        }
        while (((!paused && !front_paused()) || net_on()) && running && now >= next && ran < 2) {
            Uint64 t0 = SDL_GetPerformanceCounter();
            double slow;

            set_input();
            if (net_on()) {
                /* the session's frames: none when it waits for the other side, which it then polls */
                HOST_INPUT in = { { 0, 0 }, 0, 0 };

                if (front_test_run) {
                    host_presses();
                }
                in.player[0] = host_pad[0].buttons;
                in.player[1] = host_pad[1].buttons;
                if (!net_frame(&in, front_test_run)) {
                    net_keep_presses(&in);
                    running = !net_over() || session_end();
                    net_poll();
                    break;
                }
                running = (!net_over() || session_end()) && !(have_frames && host_vsyncs >= (unsigned)host_frames());
            } else if (!host_frame() || (have_frames && host_vsyncs >= (unsigned)host_frames())) {
                running = 0;
            }
            slow = net_on() ? net_pace() : 0.0;
            pc_audio_frame(slow);
            front_frame();
            busy += SDL_GetPerformanceCounter() - t0;
            frames_second++;
            next += (Uint64)(freq / FRAME_HZ * (1.0 + slow));
            if (slow > 0 && now > next) {
                next = now; /* ahead of the other side: nothing more to make up */
            }
            ran++;
        }
        if (ran != 0 || paused || front_paused()) {
            Uint64 t0 = SDL_GetPerformanceCounter();

            present();
            shown += SDL_GetPerformanceCounter() - t0;
        }
        now = SDL_GetPerformanceCounter();
        if (now - second >= freq) {
            char title[160];
            double secs = (double)(now - second) / freq;

            snprintf(title, sizeof title, "%s - %.1f fps, game and drawing %.1f ms a frame, picture %.1f ms%s", TITLE,
                     frames_second / secs, frames_second ? busy * 1000.0 / freq / frames_second : 0.0,
                     frames_second ? shown * 1000.0 / freq / frames_second : 0.0, paused ? " (paused)" : "");
            SDL_SetWindowTitle(window, title);
            host_log("vsync %u: %.1f fps, game and drawing %.2f ms a frame, picture %.2f ms", host_vsyncs,
                     frames_second / secs, frames_second ? busy * 1000.0 / freq / frames_second : 0.0,
                     frames_second ? shown * 1000.0 / freq / frames_second : 0.0);
            frames_second = 0;
            busy = shown = 0;
            second = now;
        }
        if (net_on() && running) {
            /* the other side's packets taken as they come, not a frame late */
            while (SDL_GetPerformanceCounter() + freq / 1000 < next) {
                net_poll();
                SDL_Delay(1);
            }
        } else if (!paused && next > now) {
            Uint64 wait_ms = (next - now) * 1000 / freq;

            if (wait_ms > 1) {
                SDL_Delay((Uint32)(wait_ms - 1));
            }
        } else if (paused || front_paused()) {
            SDL_Delay(15);
        }
    }
    if (net_on()) {
        const char *said = net_end_text();

        lobby_meet_cut(); /* into the file before the goodbye, which takes a moment */

        if (said[0] != 0) {
            host_log("netplay: %s", said);
        }
        net_close();
        lobby_meet_end(); /* the server hears why at the next start */
    }
    front_close();
    pc_audio_close();
    host_end();
    pc_save_flush();
    if (gl1) {
        gpu_gl1_report();
    } else if (gpu != NULL || glc != NULL) {
        gpu_gs_report();
    }
    SDL_Quit();
    front_end(); /* F1's restart, or another version */
    return 0;
}
