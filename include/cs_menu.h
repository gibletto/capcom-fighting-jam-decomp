/* The menus' controller checks. */
#ifndef CS_MENU_H
#define CS_MENU_H

#ifdef TARGET_PS2
extern unsigned char se_vol_tbl[8]; /* the option menu's sound effect volumes */
void cs_mdl_init(unsigned char no);
void demo_exit_sub(void);
#endif

int joy_ok_ck_each(char id);
int joy_cancel_ck_each(char id);
void MainMenu(void); /* the arcade's title, until a player starts */

#endif
