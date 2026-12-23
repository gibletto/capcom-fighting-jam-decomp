/*
 * mister_menu.h  The MiSTer's menu over the picture and its controls (mister_menu.c, over port/front/menu.c)
 */

#ifndef MISTER_MENU_H
#define MISTER_MENU_H

#include <stdint.h>

enum { MISTER_ACTIONS = 14 };

/* the menu's asks the front end acts on */
enum { MISTER_GO_ON, MISTER_RESTART, MISTER_EXIT };

/* after config_start: the rows, the volume and the controls from cfj.cfg */
void mister_menu_init(void);
/* player pl's pad (the wrapper's buttons, CFJ_JOY_* bits) through the controls */
uint16_t mister_controls_read(int pl, uint32_t held);
/* a frame's buttons (player 1's and 2's, CFJ_JOY_* bits) and whether the menu was asked for (the pad's Menu
   button, or the OSD's): 1 while the menu is open, the game waiting */
int mister_menu_input(const uint32_t held[2], int asked);
/* MISTER_RESTART or MISTER_EXIT once chosen, else MISTER_GO_ON */
int mister_menu_go(void);
/* the netplay session chosen (mister_net.h's MISTER_NET_HOST or MISTER_NET_JOIN_LAN), once; else 0 */
int mister_menu_session(void);
/* the menu's frame, 640 by 448, while it's open; else NULL */
const uint32_t *mister_menu_frame(void);
/* the volume set (and kept in cfj.cfg); the filter and stereo taken again from cfj.cfg (the OSD's settings page) */
void mister_menu_set_volume(int percent);
void mister_menu_refresh(void);
/* the volume, 0 to 100; the picture filtered linearly (cfj.cfg's filter) */
int mister_menu_volume(void);
int mister_menu_linear(void);

#endif
