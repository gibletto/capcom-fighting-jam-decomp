/* Karin: the routines the shared player code calls through its tables. */
#ifndef PL14_H
#define PL14_H

#include "player.h"

/* Her own work, in local_work. */
typedef struct {
    char rekka_flag;  /* 0x0: the move running was chained on from another */
    char rekka_type;  /* 0x1: the move asked for next: 1 to 8, 0 for none */
    char follow_req;  /* 0x2: a punch was pressed for the follow-up hit */
    char rekka_input; /* 0x3: the next move was asked for while the cancel window was open */
} PL14_WORK;

#define PL14_LW(pw) ((PL14_WORK *)(pw)->local_work)

void pl14_nage(PLW *pw);
void rekka_com_set(PLW *pw);
void rekka_com_ck(PLW *pw);
void pl14_atemi_set(PLW *pw);
void pl14_special(PLW *pw);
void em14_special(PLW *pw);
int em14_special_ck(PLW *pw);
void pl14_special_ck(PLW *pw);
void pl14_jatck_set(PLW *pw);
void pl14_atck(PLW *pw);
void pl14_appear(PLW *pw);
void pl14_win(PLW *pw);
void pl14_init(void);

#endif
