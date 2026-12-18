/* Hauzer: the routines the shared player code calls through its tables. */
#ifndef PL10_H
#define PL10_H

#include "player.h"

void pl10_nage(PLW *pw);
void pl10_special(PLW *pw);
void em10_special(PLW *pw);
int em10_special_ck(PLW *pw);
void pl10_special_ck(PLW *pw);
void pl10_jatck_set(PLW *pw);
void pl10_atck(PLW *pw);
void pl10_appear(PLW *pw);
void pl10_win(PLW *pw);
void pl10_init(PLW *pw);

#endif
