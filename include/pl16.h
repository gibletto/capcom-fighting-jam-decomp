/* Demitri: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL16_H
#define PL16_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    int back_rate_x;       /* 0x0: the speed special move 5 springs back off the opponent at */
    unsigned char redash;  /* 0x4: set when a dash runs into another, which leaves no afterimage */
    unsigned char in_dash; /* 0x5: set while it dashes; a move started then keeps its facing */
} PL16_WORK;

#define PL16_LW(pw) ((PL16_WORK *)(pw)->local_work)

void pl16_oki(PLW *pw);
void pl16_dash(PLW *pw);
void pl16_nage(PLW *pw);
void pl16_special(PLW *pw);
void em16_special(PLW *pw);
int em16_special_ck(PLW *pw);
int cmd_gc16_ck(PLW *pw);
void pl16_special_ck(PLW *pw);
void pl16_jatck_set(PLW *pw);
void pl16_atck(PLW *pw);
void pl16_appear(PLW *pw);
void pl16_win(PLW *pw);
void pl16_init(PLW *pw);

#endif
