/* Shin Akuma: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL2D_H
#define PL2D_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    unsigned char ashura_flag;  /* 0x0: set as the Ashura Senkuu starts */
    unsigned char ko_mute_flag; /* 0x1: while set, the opponent's KO makes no sound */
} PL2D_WORK;

#define PL2D_LW(pw) ((PL2D_WORK *)(pw)->local_work)

void pl2d_nage(PLW *pw);
void pl2d_special(PLW *pw);
void em2d_special(PLW *pw);
int em2d_special_ck(PLW *pw);
void pl2d_special_ck(PLW *pw);
void pl2d_jatck_set(PLW *pw);
void pl2d_atck(PLW *pw);
void pl2d_appear(PLW *pw);
void pl2d_win(PLW *pw);
void pl2d_init(PLW *pw);

#endif
