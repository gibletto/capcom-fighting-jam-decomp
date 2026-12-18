/* Kenji: the routines the shared player code calls through its tables. */
#ifndef PL1D_H
#define PL1D_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    char air_jump; /* 0x0: the jumps left in the air; the shared jump code spends them */
} PL1D_WORK;

#define PL1D_LW(pw) ((PL1D_WORK *)(pw)->local_work)

void pl1d_nage(PLW *pw);
void pl1d_special(PLW *pw);
void em1d_special(PLW *pw);
int em1d_special_ck(PLW *pw);
void pl1d_special_ck(PLW *pw);
void pl1d_jatck_set(PLW *pw);
void pl1d_atck(PLW *pw);
void pl1d_appear(PLW *pw);
void pl1d_win(PLW *pw);
void pl1d_init(PLW *pw);

#endif
