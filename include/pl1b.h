/* Urien: the routines the shared player code calls through its tables. */
#ifndef PL1B_H
#define PL1B_H

#include "player.h"

void pl1b_nage(PLW *pw);
void pl1b_special(PLW *pw);
void em1b_special(PLW *pw);
int em1b_special_ck(PLW *pw);
void pl1b_special_ck(PLW *pw);
void pl1b_jatck_set(PLW *pw);
void pl1b_atck(PLW *pw);
void pl1b_appear(PLW *pw);
void pl1b_win(PLW *pw);
void pl1b_init(void);

#endif
