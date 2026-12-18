/* Afterimages: the copies that trail a fighter through some moves. */
#ifndef SET05_H
#define SET05_H

#include "player.h"

/* one frame of a fighter's recorded state, in a ring its afterimages replay */
typedef struct _pl_bak_data_ {
    short pos_x;                 /* 0x0 */
    short pos_y;                 /* 0x2 */
    short pno;                   /* 0x4 */
    short chr_dir;               /* 0x6 */
    unsigned short turnang;      /* 0x8 */
    struct _pl_bak_data_ *next;  /* 0xC */
} PL_BAK_DATA;

extern PL_BAK_DATA *pl_bak_ptr[2][2];
extern PL_BAK_DATA pl_bak_tbl[2][24];

void ef_zanzo_set(PLW *pl_w, int type);

#endif
