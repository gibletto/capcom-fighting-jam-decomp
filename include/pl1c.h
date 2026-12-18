/* pl1c: the routines the shared player code calls through its tables, and its own work. */
#ifndef PL1C_H
#define PL1C_H

#include "player.h"

/* Its own work, in local_work. */
typedef struct {
    unsigned char next_atck; /* 0x0: the follow-up asked for in special move 0: 1 by the punches, 2 by the kicks */
} PL1C_WORK;

#define PL1C_LW(pw) ((PL1C_WORK *)(pw)->local_work)

void pl1c_nage(PLW *pw);
void pl1c_special(PLW *pw);
void em1c_special(PLW *pw);
int em1c_special_ck(PLW *pw);
void pl1c_special_ck(PLW *pw);
void pl1c_jatck_set(PLW *pw);
void pl1c_atck(PLW *pw);
void pl1c_appear(PLW *pw);
void pl1c_win(PLW *pw);
void pl1c_init(PLW *pw);

#endif
