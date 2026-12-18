/* Ingrid: the routines the shared player code calls through its tables, and her own work. */
#ifndef PL22_H
#define PL22_H

#include "player.h"

/* Her own work, in local_work: the countdowns between the flashes of pls22_set on the fighter and on the
   opponent during some moves. */
typedef struct {
    signed char flash_timer;    /* 0x0 */
    signed char em_flash_timer; /* 0x1 */
} PL22_WORK;

#define PL22_LW(pw) ((PL22_WORK *)(pw)->local_work)

void pl22_nage(PLW *pw);
void pl22_atemi_set(PLW *pw);
void pl22_special(PLW *pw);
void em22_special(PLW *pw);
int em22_special_ck(PLW *pw);
void pl22_special_ck(PLW *pw);
void pl22_jatck_set(PLW *pw);
void pl22_atck(PLW *pw);
void pl22_appear(PLW *pw);
void pl22_win(PLW *pw);
void pl22_init(PLW *pw);

#endif
