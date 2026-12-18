/* Pyron: the routines the shared player code calls through its tables. */
#ifndef PL15_H
#define PL15_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    char wait;    /* 0x0: frames left before the super's next step */
    char add_cnt; /* 0x1: the super's extra presses, 0 to 3 */
} PL15_WORK;

#define PL15_LW(pw) ((PL15_WORK *)(pw)->local_work)

void pl15_lost(PLW *pw);
void pl15_dash2(PLW *pw);
void pl15_dash1(PLW *pw);
void pl15_dash0(PLW *pw);
void pl15_dash(PLW *pw);
void pl15_nage(PLW *pw);
void pl15_special(PLW *pw);
void em15_special(PLW *pw);
int em15_special_ck(PLW *pw);
int cmd_gc15_ck(PLW *pw);
void pl15_special_ck(PLW *pw);
void pl15_jatck_set(PLW *pw);
void pl15_atck(PLW *pw);
void pl15_appear(PLW *pw);
void pl15_win(PLW *pw);
void pl15_init(PLW *pw);

#endif
