/* The character select. */
#ifndef SEL_H
#define SEL_H

#include "player.h"

/* a cursor's place on the select grid */
typedef struct {
    char x; /* 0x0 */
    char y; /* 0x1 */
} CUR_POS;

/* a side's choices on the select screen */
typedef struct {
    char now;               /* 0x0 */
    char ok;                /* 0x1 */
    short ctr;              /* 0x2 */
    short tim;              /* 0x4 */
    short max;              /* 0x6 */
    char sel[2];            /* 0x8 */
    char col[2];            /* 0xA */
    char num;               /* 0xC */
    unsigned char rnd_flg;  /* 0xD */
    unsigned short rnd_cnt; /* 0xE */
} PL_SEL_WORK;

extern unsigned char pl_new_id_tbl[PL_MAX];
extern char sel_chr_ok[4];
extern unsigned char key_cng_flag;
extern PL_SEL_WORK pl_sel_wk[2];
extern CUR_POS cur_pos_wk[2];
extern unsigned char disable_request;

void back_mdl_init(unsigned char type);
int pl_sel_type(PLW *pw);
int SelectMainMove(void);

#endif
