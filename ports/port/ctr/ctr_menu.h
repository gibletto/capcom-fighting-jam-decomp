/*
 * ctr_menu.h  The 3DS's menu on the bottom screen and its controls (ctr_menu.c, over port/front/menu.c)
 */

#ifndef CTR_MENU_H
#define CTR_MENU_H

#include <stdint.h>

#include <3ds.h>

enum { CTR_ACTIONS = 14 };

/* after config_start: the rows, the volume and the controls from cfj.cfg */
void ctr_menu_init(void);
/* the game's pad from the 3DS's buttons held, through the controls */
uint16_t ctr_controls_read(u32 held);
void ctr_controls_load(void);
/* a frame's buttons and touch (hidKeysDown, hidKeysUp, hidKeysHeld): 1 while the menu is open, the game waiting */
int ctr_menu_input(u32 down, u32 up, u32 held);
/* the bottom screen: the menu while it's open, else the log's */
void ctr_menu_draw(void);
/* EXIT THE GAME was chosen */
int ctr_menu_exit_asked(void);
/* the menu's last frame as a BMP (a test's), 0 when it's closed */
int ctr_menu_shot(const char *path);

#endif
