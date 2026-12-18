/* Guy: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL12_H
#define PL12_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    char nage_req; /* set by 6-8-4 punch during the knee throw: it ends in the throw instead */
} PL12_WORK;

#define PL12_LW(pw) ((PL12_WORK *)(pw)->local_work)

void pl12_nage(PLW *pw);
void pl12_sp1_move(PLW *pw);
void pl12_special(PLW *pw);
void em12_special(PLW *pw);
int em12_special_ck(PLW *pw);
void pl12_special_ck(PLW *pw);
void pl12_jatck_set(PLW *pw);
void pl12_atck(PLW *pw);
void pl12_appear(PLW *pw);
void pl12_win(PLW *pw);
void pl12_init(PLW *pw);

#endif
