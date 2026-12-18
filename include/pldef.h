/* Each character's constants, indexed by pl_type. */
#ifndef PLDEF_H
#define PLDEF_H

#include "player.h"

extern const unsigned char game_type_tbl[PL_MAX];
extern const unsigned char pl_weight_tbl[PL_MAX];
extern const unsigned char pl_square_tbl[PL_MAX];
extern const unsigned char pl_delta_tbl[PL_MAX];
extern const unsigned char pl_sex_tbl[PL_MAX];
extern const short pl_vital_tbl[PL_MAX];
extern const unsigned char pl_piyo_tbl[PL_MAX];
extern const short pl_piyo_time_tbl[PL_MAX];
extern const short pl_piyo_ctr_tbl[PL_MAX];
extern const unsigned char nage_no_tbl[192];
extern const short pl_sd_dm_pos_tbl[96];
extern void (*pl_mv05_jmp[PL_MAX])(PLW *);
extern void (*pl_mv08_jmp[PL_MAX])(PLW *);
extern void (*pl_mv09_jmp[PL_MAX])(PLW *);
extern void (*pl_dm46_jmp[PL_MAX])(PLW *);
extern void (*pl_move2_jmp[PL_MAX])(PLW *);
extern void (*pl_move4_jmp[PL_MAX])(PLW *);
extern void (*pl_move5_jmp[PL_MAX])(PLW *);
extern void (*pl_move7_jmp[PL_MAX])(PLW *);
extern void (*pl_init_jmp[PL_MAX])();
extern void (*pl_jatck_jmp[PL_MAX])(PLW *);
extern void (*pl_sp_ck_jmp[PL_MAX])(PLW *);
extern void (*pl_sp_clr_jmp[PL_MAX])(PLW *);
extern const unsigned short *gc_sp_lnd[PL_MAX];
extern const unsigned short *gc_sp_jmp[PL_MAX];

#endif
