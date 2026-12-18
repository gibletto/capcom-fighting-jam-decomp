/* Zangief: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL04_H
#define PL04_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    unsigned char unused1[5];   /* 0x0 */
    unsigned char move_step;    /* 0x5: the step of the entrance or of a throw */
    unsigned char fall_se_flag; /* 0x6: set once a super's fall has made its sound */
} PL04_WORK;

#define PL04_LW(pw) ((PL04_WORK *)(pw)->local_work)

void pl04_nage(PLW *pw);
void pl04_special(PLW *pw);
void em04_special(PLW *pw);
int em04_special_ck(PLW *pw);
void pl04_special_ck(PLW *pw);
void pl04_jatck_set(PLW *pw);
void pl04_atck(PLW *pw);
void pl04_appear(PLW *pw);
void pl04_win(PLW *pw);
void pl04_init(PLW *pw);

#endif
