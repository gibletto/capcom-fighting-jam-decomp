/*
 * psp_menu.h  The PSP's menu over the picture and its controls (psp_menu.c, over port/front/menu.c)
 */

#ifndef PSP_MENU_H
#define PSP_MENU_H

#include <stdint.h>

enum { PSP_ACTIONS = 14 };

/* after config_start: the rows, the volume and the controls from cfj.cfg */
void psp_menu_init(void);
/* the volume (0 to 100) as cfj.cfg has it */
int psp_menu_volume(void);
/* a frame's buttons: the game's pad through the controls, or (the menu open, SELECT and START opening it) 0 */
uint16_t psp_menu_pad(void);
/* EXIT THE GAME was chosen */
int psp_menu_exit_asked(void);

#endif
