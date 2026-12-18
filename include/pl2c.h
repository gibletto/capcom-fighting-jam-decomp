/* Yun: the routines the shared player code calls through its tables. */
#ifndef PL2C_H
#define PL2C_H

#include "player.h"

void pl2c_nage(PLW *pw);
void pl2c_special(PLW *pw);
void em2c_special(PLW *pw);
int em2c_special_ck(PLW *pw);
void pl2c_special_ck(PLW *pw);
void pl2c_jatck_set(PLW *pw);
void pl2c_atck(PLW *pw);
void pl2c_appear(PLW *pw);
void pl2c_win(PLW *pw);
void pl2c_init(PLW *pw);

#endif
