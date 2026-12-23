/*
 * pc_menu.h  F1's menu on the PC (pc_menu.c, over port/front/menu.c)
 */

#ifndef PC_MENU_H
#define PC_MENU_H

#include <stdint.h>

#include <SDL3/SDL.h>

#include "menu.h"

/* the PC's rows and hooks for menu.c */
void pc_menu_init(void);
/* 1 when it took the event; the mouse's in the menu's 640 by 480 */
int menu_event(const SDL_Event *e);

/* what the menu asks of pc_front.c as it closes, once (menu_take_ask) */
enum {
    MENU_ASK_NONE, MENU_ASK_TEST, MENU_ASK_RESTART, MENU_ASK_CARD, MENU_ASK_EXIT, MENU_ASK_DONE,
    MENU_ASK_HOST, MENU_ASK_JOIN_LAN, MENU_ASK_JOIN_COPIED, MENU_ASK_COPY_CODE, MENU_ASK_LEAVE,
    MENU_ASK_LOBBY
};
/* the clipboard's room code or IP:PORT, for NETPLAY's join: "" for none */
const char *pc_menu_copied(void);

/* pc_front.c's, for the menu */
enum { RENDERER_SOFT, RENDERER_GL, RENDERER_GPU };
int front_renderer(void);        /* the one drawing now */
void front_fullscreen(int on);
int front_is_fullscreen(void);
void front_settings_changed(void); /* scale, filter, crtc, resolution: read again */
int front_volume(void);
void front_volume_set(int percent);

#endif
