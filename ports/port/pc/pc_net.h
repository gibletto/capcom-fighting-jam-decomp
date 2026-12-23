/*
 * pc_net.h  The PC's side of the netplay (pc_net.c, on port/net/net_play.c) and of the online lobby (port/net/lobby.c):
 * a session begun and ended while the program runs, the game started again for each
 */

#ifndef PC_NET_H
#define PC_NET_H

#include <SDL3/SDL.h>
#include <stdint.h>

#include "net_play.h"

/* the window, and what shows the picture in it with front_overlay's layer over it */
void pc_net_window(SDL_Window *window, void (*present)(void));
/* this run's --host or --join, before the first frame: the other side found, and its settings agreed (0: it gave up,
   or couldn't) */
int pc_net_connect(void);
/* a session asked for by a screen: --host PORT or --join WHERE, or NULL for the lobby's match; pc_net_asked is 1 once,
   and pc_net_begin then finds the other side (0: it gave up, or couldn't) */
void pc_net_ask(const char *option, const char *value);
int pc_net_asked(void);
int pc_net_begin(void);
/* the session put away, over or not: 1 when it was the lobby's */
int pc_net_end(void);
/* the menu's LEAVE THE SESSION, once */
void pc_net_leave(void);
int pc_net_leaving(void);
/* it was the lobby's, and the other player left it */
int pc_net_left_lobby(void);
/* the lobby kept going, each turn of the main loop: its screen opened over the game for a player who asks to play, its
   match asked for */
void pc_net_turn(void);
/* text for the player, until it's read; back: the game goes on after it. Only in the log in a test run */
void pc_net_said(const char *text, int back);
/* the lobby's match has taken long to connect */
int pc_net_waited(void);
/* the window was closed while one of these screens was up */
int pc_net_quit_asked(void);
/* the screen up now drawn into the frame, all of it: 0 for none */
int pc_net_page(uint32_t *frame, int w, int h);

#endif
