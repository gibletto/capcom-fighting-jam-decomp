/* The defaults a new memory card save starts from: the options, the fighters to pick from, and the rankings. */
#include "cardinit.h"

#define PL_NONE 48 /* no fighter in that place of a team */
#define RANK_NAME(a, b, c) { (a) - 'A', (b) - 'A', (c) - 'A', NAME_SPACE } /* a name by its letters' numbers */

OPTION_WORK option_init_tbl = {
    2, 2, 1, 2, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 4, 4, /* nando .. se_level */
    0.0f, 0.0f, 0,                                  /* adjust_x, adjust_y, screen_size */
    0, 0, 0, 0,                                     /* key_cfg_flag .. secret_stage */
    { { 0, 1, 2, 3, 4, 5, 6, 7 }, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    1, 1, /* round_1p, round_2p */
};

#ifdef TARGET_PS2
int use_player_init_tbl[2] = { 0x1FF7FF, 0 }; /* Ingrid, the select grid's place 22, starts locked */
#else
int use_player_init_tbl[2] = { 0x5FF7FF, 0 };
#endif

int col_player_init_tbl[2];

/* the score, win and survival rankings' defaults */
RANK_WORK ranking_init_tbl[3][11] = {
    {
        { { 25, 19, PL_NONE, PL_NONE }, 0, 3, 0, 0, RANK_NAME('J', 'E', 'D'), 100000, 0, 0, 0, 1 },
        { { 18, 27, PL_NONE, PL_NONE }, 0, 1, 0, 0, RANK_NAME('G', 'U', 'Y'), 90000, 0, 0, 0, 0 },
        { { 4, 2, PL_NONE, PL_NONE }, 0, 0, 0, 0, RANK_NAME('Z', 'A', 'N'), 80000, 0, 0, 0, 1 },
        { { 44, 22, PL_NONE, PL_NONE }, 0, 2, 0, 0, RANK_NAME('Y', 'U', 'N'), 70000, 0, 0, 0, 0 },
        { { 17, 3, PL_NONE, PL_NONE }, 0, 4, 0, 0, RANK_NAME('N', 'O', 'L'), 60000, 0, 0, 0, 1 },
        { { 26, 20, PL_NONE, PL_NONE }, 0, 2, 0, 0, RANK_NAME('A', 'L', 'E'), 50000, 0, 0, 0, 0 },
        { { 29, 10, PL_NONE, PL_NONE }, 0, 4, 0, 0, RANK_NAME('M', 'U', 'K'), 40000, 0, 0, 0, 1 },
        { { 31, 16, PL_NONE, PL_NONE }, 0, 3, 0, 0, RANK_NAME('F', 'E', 'L'), 30000, 0, 0, 0, 0 },
        { { 0, 24, PL_NONE, PL_NONE }, 0, 0, 0, 0, RANK_NAME('R', 'Y', 'U'), 20000, 0, 0, 0, 1 },
        { { 11, 28, PL_NONE, PL_NONE }, 0, 1, 0, 0, RANK_NAME('S', 'A', 'K'), 10000, 0, 0, 0, 0 },
        { { 25, 20, PL_NONE, PL_NONE }, 0, 3, 0, 0, RANK_NAME('H', 'R', 'D'), 0, 0, 0, 0, 1 },
    },
    {
        { { 20, 18, PL_NONE, PL_NONE }, 0, 1, 10, 0, RANK_NAME('K', 'A', 'R'), 0, 0, 0, 0, 0 },
        { { 22, 25, PL_NONE, PL_NONE }, 0, 3, 9, 0, RANK_NAME('D', 'E', 'M'), 0, 0, 0, 0, 1 },
        { { 10, 11, PL_NONE, PL_NONE }, 0, 0, 8, 0, RANK_NAME('V', 'E', 'G'), 0, 0, 0, 0, 0 },
        { { 24, 17, PL_NONE, PL_NONE }, 0, 3, 7, 0, RANK_NAME('A', 'N', 'A'), 0, 0, 0, 0, 1 },
        { { 3, 0, PL_NONE, PL_NONE }, 0, 0, 6, 0, RANK_NAME('G', 'U', 'I'), 0, 0, 0, 0, 0 },
        { { 28, 4, PL_NONE, PL_NONE }, 0, 4, 5, 0, RANK_NAME('L', 'E', 'O'), 0, 0, 0, 0, 1 },
        { { 19, 29, PL_NONE, PL_NONE }, 0, 1, 4, 0, RANK_NAME('R', 'O', 'S'), 0, 0, 0, 0, 0 },
        { { 27, 26, PL_NONE, PL_NONE }, 0, 2, 3, 0, RANK_NAME('U', 'R', 'I'), 0, 0, 0, 0, 1 },
        { { 2, 31, PL_NONE, PL_NONE }, 0, 2, 2, 0, RANK_NAME('C', 'H', 'U'), 0, 0, 0, 0, 0 },
        { { 16, 44, PL_NONE, PL_NONE }, 0, 0, 1, 0, RANK_NAME('H', 'A', 'U'), 0, 0, 0, 0, 1 },
        { { 25, 20, PL_NONE, PL_NONE }, 0, 3, 0, 0, RANK_NAME('H', 'R', 'D'), 0, 0, 0, 0, 0 },
    },
    {
        { { 44, PL_NONE, PL_NONE, PL_NONE }, 0, 2, 10, 0, RANK_NAME('Y', 'U', 'N'), 200000, 30000, 0, 10, 1 },
        { { 25, PL_NONE, PL_NONE, PL_NONE }, 0, 3, 9, 0, RANK_NAME('J', 'E', 'D'), 90000, 27000, 0, 9, 0 },
        { { 4, PL_NONE, PL_NONE, PL_NONE }, 0, 0, 8, 0, RANK_NAME('Z', 'A', 'N'), 80000, 24000, 0, 8, 1 },
        { { 20, PL_NONE, PL_NONE, PL_NONE }, 0, 1, 7, 0, RANK_NAME('K', 'A', 'R'), 70000, 21000, 0, 7, 0 },
        { { 16, PL_NONE, PL_NONE, PL_NONE }, 0, 4, 6, 0, RANK_NAME('H', 'A', 'U'), 60000, 18000, 0, 6, 1 },
        { { 11, PL_NONE, PL_NONE, PL_NONE }, 0, 1, 5, 0, RANK_NAME('S', 'A', 'K'), 50000, 15000, 0, 5, 0 },
        { { 2, PL_NONE, PL_NONE, PL_NONE }, 0, 2, 4, 0, RANK_NAME('C', 'H', 'U'), 40000, 12000, 0, 4, 1 },
        { { 29, PL_NONE, PL_NONE, PL_NONE }, 0, 4, 3, 0, RANK_NAME('M', 'U', 'K'), 30000, 9000, 0, 3, 0 },
        { { 3, PL_NONE, PL_NONE, PL_NONE }, 0, 0, 2, 0, RANK_NAME('G', 'U', 'I'), 20000, 6000, 0, 2, 1 },
        { { 18, PL_NONE, PL_NONE, PL_NONE }, 0, 1, 1, 0, RANK_NAME('G', 'U', 'Y'), 10000, 3000, 0, 1, 0 },
        { { 25, PL_NONE, PL_NONE, PL_NONE }, 0, 3, 0, 0, RANK_NAME('H', 'R', 'D'), 0, 0, 0, 0, 1 },
    },
};
