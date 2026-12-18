/* Felicia: the routines the shared player code calls through its tables. */
#ifndef PL1F_H
#define PL1F_H

#include "player.h"

/* Her own work, in local_work. */
typedef struct {
    int rate_x_max;         /* 0x0: the rushes' top speed */
    int rate_y_max;         /* 0x4: special move 2 sets it with rate_x_max; nothing reads it */
    char phm_cue;           /* 0x8: the super's cue to its phantoms: 1 come on, -1 strike, 0 turn back */
    char phm_start;         /* 0x9: 1 the super's opener hit and its phantoms set off, -1 it missed */
    char phm_end;           /* 0xA: -1 once its last phantom has gone */
    char phm_miss;          /* 0xB: a phantom landed without hitting */
    char shot_step;         /* 0xC: its shot's step: held, flying, landed */
} PL1F_WORK;

#define PL1F_LW(pw) ((PL1F_WORK *)(pw)->local_work)

void pl1f_oki6(PLW *pw);
void pl1f_oki5(PLW *pw);
void pl1f_oki4(PLW *pw);
void pl1f_oki3(PLW *pw);
void pl1f_oki2(PLW *pw);
void pl1f_oki1(PLW *pw);
void pl1f_oki0(PLW *pw);
void pl1f_oki(PLW *pw);
void pl1f_dash4(PLW *pw);
void pl1f_dash3(PLW *pw);
void pl1f_dash2(PLW *pw);
void pl1f_dash1(PLW *pw);
void pl1f_dash0(PLW *pw);
void pl1f_dash(PLW *pw);
void pl1f_nage(PLW *pw);
void pl1f_special(PLW *pw);
void em1f_special(PLW *pw);
int em1f_special_ck(PLW *pw);
int cmd_gc1f_ck(PLW *pw);
void pl1f_special_ck(PLW *pw);
void pl1f_jatck_set(PLW *pw);
void pl1f_atck(PLW *pw);
void pl1f_appear(PLW *pw);
void pl1f_win(PLW *pw);
void pl1f_init(PLW *pw);

#endif
