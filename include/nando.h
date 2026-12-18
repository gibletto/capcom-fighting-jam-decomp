/* The difficulty: points the fighters' moves add, which the computer opponent's level follows. */
#ifndef NANDO_H
#define NANDO_H

#include "player.h"

void oni_tbl_set(void);
void touroku_nando(PLW *pl_w);
void combo_nando(PLW *pl_w);
void atemi_nando(PLW *pl_w);
void super_nando(PLW *pl_w);
void special_nando(PLW *pl_w);
void nage_nando(PLW *pl_w);
void round_end_nando(void);
void cont_nando(PLW *pl_w);
void nando_move(void);
void round_nando(void);
void stage_nando(void);
void nando_init(void);

#endif
