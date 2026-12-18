/* Alex's routines that the shared player code calls through its tables. */
#ifndef PL1A_H
#define PL1A_H

#include "player.h"

void pl1a_lev4_nage11(PLW *pw);
void pl1a_lev4_nage10(PLW *pw);
void pl1a_lev4_nage02(PLW *pw);
void pl1a_lev4_nage01(PLW *pw);
void pl1a_lev4_nage00(PLW *pw);
void pl1a_nage(PLW *pw);
void pl1a_special(PLW *pw);
void em1a_special(PLW *pw);
int em1a_special_ck(PLW *pw);
void pl1a_special_ck(PLW *pw);
void pl1a_jatck_set(PLW *pw);
void pl1a_atck(PLW *pw);
void pl1a_appear(PLW *pw);
void pl1a_win(PLW *pw);
void pl1a_init(void);

#endif
