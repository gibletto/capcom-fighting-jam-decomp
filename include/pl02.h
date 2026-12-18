/* Chun-Li: the routines the shared player code calls through its tables, and her own work. */
#ifndef PL02_H
#define PL02_H

#include "player.h"

/* Her own work, in local_work. */
typedef struct {
    unsigned char hyaku_keep;   /* 0x0: set while the Hyakuretsukyaku keeps on */
    unsigned char unused1;      /* 0x1 */
    unsigned char move_step;    /* 0x2: the step of a throw or of the entrance */
    unsigned char unused2;      /* 0x3 */
    unsigned short kick_btn;    /* 0x4: the Hyakuretsukyaku's kick, by its button bit */
    unsigned short kick_on;     /* 0x6: the kicks held */
} PL02_WORK;

#define PL02_LW(pw) ((PL02_WORK *)(pw)->local_work)

void pl02_nage(PLW *pw);
void pl02_special(PLW *pw);
void em02_special(PLW *pw);
int em02_special_ck(PLW *pw);
void pl02_special_ck(PLW *pw);
void pl02_jatck_set(PLW *pw);
void pl02_atck(PLW *pw);
void pl02_appear(PLW *pw);
void pl02_win(PLW *pw);
void pl02_init(PLW *pw);

#endif
