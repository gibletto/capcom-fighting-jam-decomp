/* The computer's guard and jump-attack checks. */
#ifndef ENEMY_H
#define ENEMY_H

#include "player.h"

int em_delta_ck(PLW *pw);
void em_guard_set(PLW *pw);
int em_guard_sub(PLW *pw);
int em_guard_ck(PLW *pw);
int em_jatck_ck(PLW *pw);

#endif
