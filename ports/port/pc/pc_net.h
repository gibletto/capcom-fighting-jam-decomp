/*
 * pc_net.h  The PC's side of the netplay (pc_net.c, on port/net/net_play.c)
 */

#ifndef PC_NET_H
#define PC_NET_H

#include <SDL3/SDL.h>

#include "net_play.h"

/* before the game starts: the other side found, and its settings agreed (0: it gave up, or couldn't) */
int pc_net_connect(SDL_Window *window);
/* why a session couldn't start or ended, for the player */
void pc_net_said(const char *text);
/* the window was closed while it connected */
int pc_net_quit_asked(void);
/* a session from the menu: the program started again, as both sides' games must start, with --host PORT, --join
   IP:PORT or --net off (none) in place of this run's netplay options; the window closes. 0 if it can't (a test run) */
int pc_net_restart(const char *option, const char *value);

#endif
