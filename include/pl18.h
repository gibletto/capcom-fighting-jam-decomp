/* Anakaris: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL18_H
#define PL18_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    char air_jump;          /* 0x00: set while it may jump once more in the air */
    unsigned char float_no; /* 0x01: the step of its float, in a jump straight up */
    short float_timer;      /* 0x02: the frames it may float on */
    int dash_x;             /* 0x04 */
    WORK *ef_wk[4];         /* 0x08: the effects a move keeps track of */
    char win_no;            /* 0x18 */
    char win_free;          /* 0x19 */
    char sp7_flag;          /* 0x1A */
} PL18_WORK;

#define PL18_LW(pw) ((PL18_WORK *)(pw)->local_work)

void pl18_dash8(PLW *pw);
void pl18_dash7(PLW *pw);
void pl18_dash6(PLW *pw);
void pl18_dash5(PLW *pw);
void pl18_dash4(PLW *pw);
void pl18_dash3(PLW *pw);
void pl18_dash2(PLW *pw);
void pl18_dash1(PLW *pw);
void pl18_dash0(PLW *pw);
void pl18_dash(PLW *pw);
void pl18_nage(PLW *pw);
void pl18_special(PLW *pw);
void em18_special(PLW *pw);
int em18_special_ck(PLW *pw);
void pl18_special_ck(PLW *pw);
void pl18_jatck_set(PLW *pw);
void pl18_atck(PLW *pw);
void pl18_appear(PLW *pw);
void pl18_win(PLW *pw);
void pl18_init(PLW *pw);

#endif
