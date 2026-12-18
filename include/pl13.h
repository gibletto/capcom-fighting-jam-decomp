/* pl13: the routines the shared player code calls through its tables, and its own work. */
#ifndef PL13_H
#define PL13_H

#include "player.h"

/* Its own work, in local_work. */
typedef struct {
    unsigned char shake_req; /* 0x0: set by a catch in the air; the screen shakes when the opponent lands */
} PL13_WORK;

#define PL13_LW(pw) ((PL13_WORK *)(pw)->local_work)

void pl13_nage(PLW *pw);
void pl13_special(PLW *pw);
void em13_special(PLW *pw);
int em13_special_ck(PLW *pw);
void pl13_special_ck(PLW *pw);
void pl13_jatck_set(PLW *pw);
void pl13_atck(PLW *pw);
void pl13_appear(PLW *pw);
void pl13_win(PLW *pw);
void pl13_init(PLW *pw);

#endif
