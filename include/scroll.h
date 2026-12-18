/* The scroll: where the stage's view is and how it moves. */
#ifndef SCROLL_H
#define SCROLL_H

#include "work.h"

typedef struct _scroll_w_ {
    unsigned char r_no[4];    /* 0x00 */
    POSITION pos;             /* 0x04 */
    POSITION speed;           /* 0x10 */
    POSITION rate;            /* 0x1C */
    Vec3 pos_f;               /* 0x28 */
    short limit_l;            /* 0x34 */
    short limit_r;            /* 0x36 */
    short limit_u;            /* 0x38 */
    short limit_d;            /* 0x3A */
    char st_r_no_0;           /* 0x3C */
    char st_r_no_1;           /* 0x3D */
    char st_r_no_2;           /* 0x3E */
    char st_r_no_3;           /* 0x3F */
    short timer0;             /* 0x40 */
    short timer1;             /* 0x42 */
    unsigned int timer2;      /* 0x44 */
    float ang_timer0;         /* 0x48 */
    unsigned char shake_type; /* 0x4C */
    char shake_idx;           /* 0x4D */
    short pl_limit_l;         /* 0x4E */
    short pl_limit_r;         /* 0x50 */
    short shake_x;            /* 0x52 */
    short shake_y;            /* 0x54 */
    char free00;              /* 0x56 */
    char free01;              /* 0x57 */
    short shake_timer0;       /* 0x58 */
    short shake_timer1;       /* 0x5A */
    int free[20];             /* 0x5C */
} SCROLL_W;

extern SCROLL_W scroll_work;

void ScrollMainMove(void);
void ScrollInit(void);
#endif
