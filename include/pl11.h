/* Hydron: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL11_H
#define PL11_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    char shot_cnt;         /* 0x0: its type 1 shots out, three at most */
    char free_special_req; /* 0x1: the opponent's pl_special_req as the free_no effect last saw it */
    char efct_special_req; /* 0x2: the same, for the efct_no effect */
} PL11_WORK;

#define PL11_LW(pw) ((PL11_WORK *)(pw)->local_work)

void pl11_nage(PLW *pw);
void pl11_special(PLW *pw);
void em11_special(PLW *pw);
int em11_special_ck(PLW *pw);
void pl11_special_ck(PLW *pw);
void pl11_jatck_set(PLW *pw);
void pl11_atck(PLW *pw);
void pl11_appear(PLW *pw);
void pl11_win(PLW *pw);
void pl11_init(PLW *pw);

#endif
