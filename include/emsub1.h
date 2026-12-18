/* The computer's moves. */
#ifndef EMSUB1_H
#define EMSUB1_H

#include "player.h"

void em_init_yu(void);
int em_special_set(PLW *pl_w);
void enemy_reset(PLW *pl_w);
void em_eye_set(PLW *pl_w);
int em_eye_ck(PLW *pl_w);
void enemy_read(PLW *pl_w);

#endif
