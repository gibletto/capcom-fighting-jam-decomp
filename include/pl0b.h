/* Sakura: the routines the shared player code calls through its tables. */
#ifndef PL0B_H
#define PL0B_H

#include "player.h"

/* Her own work, in local_work. */
typedef struct {
    unsigned char shot_btn_flag;  /* 0x0: the shot's button pressed again while it is drawn back */
    unsigned char unused1;        /* 0x1 */
    unsigned char shot_level;     /* 0x2: the shot's size, 0 to 2 */
    unsigned char shot_end_flag;  /* 0x3: set by the shot held at its hands once the shot's animation ends */
    unsigned char next_flag;      /* 0x4: 214K goes on into sp_kind 11 on landing */
    unsigned char unused2;        /* 0x5 */
    unsigned char win_step;       /* 0x6: the step of a win pose */
    unsigned char kick_hit_cnt;   /* 0x7: the dive kick's hits */
    unsigned char unused3;        /* 0x8 */
    unsigned char unused4;        /* 0x9: only ever cleared, when her throw starts */
    unsigned char punch_flag;     /* 0xA: 623K came down with a punch */
} PL0B_WORK;

#define PL0B_LW(pw) ((PL0B_WORK *)(pw)->local_work)

void pl0b_nage(PLW *pw);
void pl0b_special(PLW *pw);
void em0b_special(PLW *pw);
int em0b_special_ck(PLW *pw);
void pl0b_special_ck(PLW *pw);
void pl0b_jatck_set(PLW *pw);
void pl0b_atck(PLW *pw);
void pl0b_appear(PLW *pw);
void pl0b_win(PLW *pw);
void pl0b_init(PLW *pw);

#endif
