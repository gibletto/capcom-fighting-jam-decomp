/* The defaults a new memory card save starts from. */
#ifndef CARDINIT_H
#define CARDINIT_H

#include "player.h"
#include "system.h"

extern OPTION_WORK option_init_tbl;
extern int use_player_init_tbl[2]; /* the fighters that can be picked, a bit each */
extern int col_player_init_tbl[2];
extern RANK_WORK ranking_init_tbl[3][11]; /* the rankings' defaults */

#endif
