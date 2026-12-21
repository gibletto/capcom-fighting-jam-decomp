/*
 * pc_net.c  The PC's side of the netplay (port/net/net_play.c): its clock, the window's title while it connects, and
 * why a session couldn't start or ended, in a message box (not in a test run's, nor a hidden window's)
 */

#include <stdio.h>

#include <SDL3/SDL.h>

#include "front.h"
#include "host.h"
#include "pc_front.h"
#include "pc_net.h"

static SDL_Window *win;
static int quit_asked;

static double now(void)
{
    return (double)SDL_GetPerformanceCounter() * 1000.0 / (double)SDL_GetPerformanceFrequency();
}

static void wait_ms(int ms)
{
    SDL_Delay((Uint32)ms);
}

/* while it connects: escape or closing the window gives up */
static int waiting(void)
{
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) {
            quit_asked = 1;
            return 0;
        }
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE) {
            return 0;
        }
    }
    return 1;
}

static void title(const char *text)
{
    if (win != NULL) {
        SDL_SetWindowTitle(win, text);
    }
}

void pc_net_said(const char *text)
{
    host_log("netplay: %s", text);
    if (!front_test_run && !front_hidden) { /* (nothing on the screen from a hidden window's tests) */
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, front_programs[front_program].title, text, win);
    }
}

static NET_FRONT front = { now, wait_ms, waiting, title, pc_net_said, NULL, NULL, 1, 0, 0, NULL, 0 };

int pc_net_connect(SDL_Window *window)
{
    const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));

    win = window;
    front.screen_hz = m != NULL ? m->refresh_rate : 0;
    return net_start(&front);
}

int pc_net_quit_asked(void)
{
    return quit_asked;
}

int pc_net_restart(const char *option, const char *value)
{
    SDL_Event quit = { SDL_EVENT_QUIT };

    if (!front_relaunch_with(front_program, option, value)) {
        return 0;
    }
    host_log("netplay: the game started again with %s %s", option, value);
    SDL_PushEvent(&quit);
    return 1;
}
