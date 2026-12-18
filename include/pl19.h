/* Jedah: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL19_H
#define PL19_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    int catch_x;           /* 0x00: where special move 3's grab is drawn */
    int ball_x;            /* 0x04: special move 5's thrown piece: where it is, */
    int ball_spd;          /* 0x08: its speed */
    int ball_acc;          /* 0x0C: and the change in its speed */
    WORK *ef_wk[4];        /* 0x10: the effects a move keeps track of */
    char dash_no;          /* 0x20: the step of its dashes */
    char sp4_free0;        /* 0x21 */
    char sp4_free1;        /* 0x22 */
    char spark_side;       /* 0x23: special move 4's sparks: set for about the fighter, clear for the opponent, */
    char spark_timer;      /* 0x24: and the frames to the next */
    char spear_no;         /* 0x25: special move 4's spears: the place the next comes from, */
    char spear_timer;      /* 0x26: the frames to the next */
    char hover_used;       /* 0x27: set once it has hovered, until it lands or dashes */
    char spear_hits;       /* 0x28: and how many have hit */
} PL19_WORK;

#define PL19_LW(pw) ((PL19_WORK *)(pw)->local_work)

void pl19_dash_ochi(PLW *pw);
void pl19_jdash3(PLW *pw);
void pl19_jdash2(PLW *pw);
void pl19_jdash1(PLW *pw);
void pl19_jdash0(PLW *pw);
void pl19_jdash(PLW *pw);
void pl19_bdash(PLW *pw);
void pl19_dash_atck(PLW *pw);
void pl19_fdash4(PLW *pw);
void pl19_fdash3(PLW *pw);
void pl19_fdash2(PLW *pw);
void pl19_fdash1(PLW *pw);
void pl19_fdash0(PLW *pw);
void pl19_fdash(PLW *pw);
void pl19_dash0(PLW *pw);
void pl19_dash(PLW *pw);
void pl19_nage(PLW *pw);
void pl19_sp4_enemy_move(PLW *pw);
void pl19_special(PLW *pw);
void em19_special(PLW *pw);
int em19_special_ck(PLW *pw);
int cmd_gc19_ck(PLW *pw);
void pl19_special_ck(PLW *pw);
void pl19_jatck_set(PLW *pw);
void pl19_atck(PLW *pw);
void pl19_appear(PLW *pw);
void pl19_win(PLW *pw);
void pl19_init(PLW *pw);

#endif
