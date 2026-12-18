/* The options menus' shared sounds. */
#ifndef OP_MODE_H
#define OP_MODE_H

extern char op_his_clear;         /* set once the rankings have been cleared */
extern char game_option_buff[11]; /* the game options page's settings */

/* the side is passed but not used */
void cs_snd_can(int pl);
void cs_snd_ok(int pl);
void cs_snd_cur4(int pl);
void cs_snd_cur3(int pl);
void cs_snd_cur2(int pl);
void cs_snd_cur(int pl);

unsigned short op_swdata(void); /* the joined pads' new presses and repeats */
int shot_ng_ck_no_snd(void);    /* cancel pressed, with no sound */
int shot_ng_ck(void);
int shot_ok_ck_no_snd(void);    /* OK pressed, with no sound */
int shot_ok_ck(void);
void option_menu_return(void);  /* back to the option menu's list */
void OptionModeMain(void);

#endif
