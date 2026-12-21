/*
 * pc_front.h  The PC's front end (port/pc) over the shared one (port/front: cfj.cfg, the versions' table): the
 * versions' programs (pc_start.c), the start screen (pc_screen.c), and what pc_main.c calls each frame (pc_front.c):
 * the F1 menu, the controls, the picture's place and filter
 */

#ifndef PC_FRONT_H
#define PC_FRONT_H

#include <SDL3/SDL.h>

#include "front.h"

/* ---- pc_start.c: the versions, each a program of its own, cfj_NAME beside the launcher ---- */

/* the window shown at cfj.cfg's place and size, full screen if it says so */
void front_place(SDL_Window *window);
/* the window's place and size kept in cfj.cfg (not while it's full screen, maximised or minimised) */
void front_keep_place(SDL_Window *window);
/* the version's binary is beside this one */
int front_built(int program);
/* cfj.cfg names the version's data, and it's there (the arcade's card too) */
int front_found(int program);
/* run program's binary in place of this one, with this run's options (when it ends: front_end); 0 if it can't be */
int front_relaunch(int program);
/* the same, with option and its value added (a netplay option in place of this run's) */
int front_relaunch_with(int program, const char *option, const char *value);
/* at the very end, after SDL_Quit: the program front_relaunch asked for started */
void front_end(void);
/* this binary's start: argc, argv as main has them (--arcade, --us, --jp or --eu pick the version and are taken
   out); cfj.cfg read; the launcher runs the version cfj.cfg names, or asks on the start screen; a program without its
   data asks for it there. 1: this binary plays now; 0: it ends here (another started, or the player quit) */
int front_start(int *argc, char **argv);
/* the data's options for host_option (--data, and the arcade's --card), from cfj.cfg */
void front_data_options(void);

/* ---- pc_screen.c: the front end's own screens, in a window of its own before the game's ---- */

/* which version to play: a FRONT_, or -1 to quit. The ones without data let the player find it (a file dialog) */
int start_choose(int current);
/* why the game can't start, until a key, a button or a click */
void start_stop(const char *text);
/* the screens' window closed, before the game opens its own */
void start_close(void);

/* ---- pc_front.c: what pc_main.c calls ---- */

/* a hidden window (--hidden, tests): no gamepads read, and the window never shown */
extern int front_hidden;
/* the game's window and its renderer (an SDL renderer, or NULL for OpenGL; kind a RENDERER_ of pc_menu.h), once
   they're made: the controls, the settings, the update check and OSC started */
void front_window(SDL_Window *window, SDL_Renderer *renderer, int kind);
/* the sound's settings: sound, stereo, volume and the output */
void front_sound_start(void);
/* an event for the front end (F1's menu, the test and service keys, the controllers): 1 when it took it */
int front_event(const SDL_Event *e);
/* the game held: F1's menu is open */
int front_paused(void);
/* the pads and the cabinet's buttons for the frame (host_pad, host_cabinet) */
void front_input(void);
/* where the picture goes in a window ww by wh: cfj.cfg's scale (fit, integer or stretch) */
SDL_FRect front_fit(int ww, int wh);
/* the GPU renderers' internal resolution: cfj.cfg's (1 to 8, F1's RESOLUTION), or 0 for auto */
int front_resolution(void);
/* the picture's filter: cfj.cfg's filter (smooth, sharp or pixel) as SDL's scale mode */
SDL_ScaleMode front_filter(void);
/* F1's menu over the picture, before the present */
void front_overlay(void);
/* after each frame of the game: OSC's state */
void front_frame(void);
/* the end: controls saved, OSC closed */
void front_close(void);

#endif
