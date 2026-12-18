/* Each character's constants and routines, by pl_type; pl00's stand in for characters without their own. */
#include "pldef.h"
#include "gc_sp.h"
#include "pl00.h"
#include "pl02.h"
#include "pl03.h"
#include "pl04.h"
#include "pl0a.h"
#include "pl0b.h"
#include "pl10.h"
#include "pl11.h"
#include "pl12.h"
#include "pl13.h"
#include "pl14.h"
#include "pl15.h"
#include "pl16.h"
#include "pl18.h"
#include "pl19.h"
#include "pl1a.h"
#include "pl1b.h"
#include "pl1c.h"
#include "pl1d.h"
#include "pl1f.h"
#include "pl22.h"
#include "pl2c.h"
#include "pl2d.h"
#include "player.h"
#include "plsub1.h"

const unsigned char game_type_tbl[PL_MAX] = {
    0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 3, 1,
    4, 4, 1, 1, 1, 3, 3, 3, 3, 3, 2, 2, 4, 4, 1, 3,
    0, 1, 5, 1, 1, 1, 0, 0, 0, 0, 0, 0, 2, 6, 0, 1,
};

const unsigned char pl_weight_tbl[PL_MAX] = {
    0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

const unsigned char pl_square_tbl[PL_MAX] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

const unsigned char pl_delta_tbl[PL_MAX] = {
    0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

const unsigned char pl_sex_tbl[PL_MAX] = {
    0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0,
    0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

const short pl_vital_tbl[PL_MAX] = {
    14800, 14400, 14400, 13800, 15600, 14400, 14400, 15600,
    14400, 14400, 14800, 14000, 14400, 14400, 14400, 14400,
    15200, 14000, 14800, 14800, 14000, 14200, 13400, 14400,
    13400, 13000, 15600, 15200, 14400, 13600, 14400, 12600,
    14400, 14400, 13600, 14400, 14400, 14400, 14400, 14400,
    14400, 14400, 14400, 14400, 14000, 13200, 14400, 14400,
};

const unsigned char pl_piyo_tbl[PL_MAX] = {
    60, 60, 60, 60, 70, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    70, 60, 60, 60, 60, 60, 60, 60, 60, 60, 65, 60, 65, 60, 60, 55,
    60, 60, 55, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
};

const short pl_piyo_time_tbl[PL_MAX] = {
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
};

const short pl_piyo_ctr_tbl[PL_MAX] = {
    180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180,
    180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180,
    180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180, 180,
};

const unsigned char nage_no_tbl[192] = {
    62, 63, 0, 0, 0, 0, 0, 0, 81, 82, 83, 83, 80, 81, 83, 84,
    70, 71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 22, 23, 0, 0, 1, 5, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    21, 22, 0, 0, 31, 32, 0, 0, 91, 92, 94, 94, 52, 52, 63, 63,
    1, 27, 29, 31, 39, 39, 40, 40, 60, 60, 61, 61, 0, 0, 0, 0,
    0, 0, 0, 0, 33, 33, 0, 0, 21, 21, 0, 0, 21, 22, 0, 0,
    21, 21, 0, 0, 16, 17, 0, 0, 0, 0, 0, 0, 38, 41, 42, 42,
    0, 0, 0, 0, 0, 0, 0, 0, 31, 32, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    48, 49, 0, 0, 62, 63, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

const short pl_sd_dm_pos_tbl[96] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

void (*pl_mv05_jmp[PL_MAX])(PLW *) = {
    pl00_atck, pl00_atck, pl02_atck, pl03_atck,
    pl04_atck, pl00_atck, pl00_atck, pl00_atck,
    pl00_atck, pl00_atck, pl0a_atck, pl0b_atck,
    pl00_atck, pl00_atck, pl00_atck, pl00_atck,
    pl10_atck, pl11_atck, pl12_atck, pl13_atck,
    pl14_atck, pl15_atck, pl16_atck, pl00_atck,
    pl18_atck, pl19_atck, pl1a_atck, pl1b_atck,
    pl1c_atck, pl1d_atck, pl00_atck, pl1f_atck,
    pl00_atck, pl00_atck, pl22_atck, pl00_atck,
    pl00_atck, pl00_atck, pl00_atck, pl00_atck,
    pl00_atck, pl00_atck, pl00_atck, pl00_atck,
    pl2c_atck, pl2d_atck, pl00_atck, pl00_atck,
};

void (*pl_mv08_jmp[PL_MAX])(PLW *) = {
    pl00_special, pl00_special, pl02_special, pl03_special,
    pl04_special, pl00_special, pl00_special, pl00_special,
    pl00_special, pl00_special, pl0a_special, pl0b_special,
    pl00_special, pl00_special, pl00_special, pl00_special,
    pl10_special, pl11_special, pl12_special, pl13_special,
    pl14_special, pl15_special, pl16_special, pl00_special,
    pl18_special, pl19_special, pl1a_special, pl1b_special,
    pl1c_special, pl1d_special, pl00_special, pl1f_special,
    pl00_special, pl00_special, pl22_special, pl00_special,
    pl00_special, pl00_special, pl00_special, pl00_special,
    pl00_special, pl00_special, pl00_special, pl00_special,
    pl2c_special, pl2d_special, pl00_special, pl00_special,
};

void (*pl_mv09_jmp[PL_MAX])(PLW *) = {
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, pl15_dash, pl16_dash, rate_dash,
    pl18_dash, pl19_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, pl1f_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
    rate_dash, rate_dash, rate_dash, rate_dash,
};

void (*pl_dm46_jmp[PL_MAX])(PLW *) = {
    pl_dm45, pl_dm45, pl_dm45, pl_dm45,
    pl_dm45, pl_dm45, pl_dm45, pl_dm45,
    pl_dm45, pl_dm45, pl_dm45, pl_dm45,
    pl_dm45, pl_dm45, pl_dm45, pl_dm45,
    plxx_oki, plxx_oki, pl_dm45, pl_dm45,
    pl_dm45, plxx_oki, pl16_oki, plxx_oki,
    plxx_oki, plxx_oki, pl_dm45, pl_dm45,
    plxx_oki, plxx_oki, pl_dm45, pl1f_oki,
    pl_dm45, pl_dm45, plxx_oki, pl_dm45,
    pl_dm45, pl_dm45, pl_dm45, pl_dm45,
    pl_dm45, pl_dm45, pl_dm45, pl_dm45,
    pl_dm45, pl_dm45, pl_dm45, pl_dm45,
};

void (*pl_move2_jmp[PL_MAX])(PLW *) = {
    pl00_nage, pl00_nage, pl02_nage, pl03_nage,
    pl04_nage, pl00_nage, pl00_nage, pl00_nage,
    pl00_nage, pl00_nage, pl0a_nage, pl0b_nage,
    pl00_nage, pl00_nage, pl00_nage, pl00_nage,
    pl10_nage, pl11_nage, pl12_nage, pl13_nage,
    pl14_nage, pl15_nage, pl16_nage, pl00_nage,
    pl18_nage, pl19_nage, pl1a_nage, pl1b_nage,
    pl1c_nage, pl1d_nage, pl00_nage, pl1f_nage,
    pl00_nage, pl00_nage, pl22_nage, pl00_nage,
    pl00_nage, pl00_nage, pl00_nage, pl00_nage,
    pl00_nage, pl00_nage, pl00_nage, pl00_nage,
    pl2c_nage, pl2d_nage, pl00_nage, pl00_nage,
};

void (*pl_move4_jmp[PL_MAX])(PLW *) = {
    pl00_win, pl00_win, pl02_win, pl03_win,
    pl04_win, pl00_win, pl00_win, pl00_win,
    pl00_win, pl00_win, pl0a_win, pl0b_win,
    pl00_win, pl00_win, pl00_win, pl00_win,
    pl10_win, pl11_win, pl12_win, pl13_win,
    pl14_win, pl15_win, pl16_win, pl00_win,
    pl18_win, pl19_win, pl1a_win, pl1b_win,
    pl1c_win, pl1d_win, pl00_win, pl1f_win,
    pl00_win, pl00_win, pl22_win, pl00_win,
    pl00_win, pl00_win, pl00_win, pl00_win,
    pl00_win, pl00_win, pl00_win, pl00_win,
    pl2c_win, pl2d_win, pl00_win, pl00_win,
};

void (*pl_move5_jmp[PL_MAX])(PLW *) = {
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, pl15_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
    plxx_lost, plxx_lost, plxx_lost, plxx_lost,
};

void (*pl_move7_jmp[PL_MAX])(PLW *) = {
    pl00_appear, pl00_appear, pl02_appear, pl03_appear,
    pl04_appear, pl00_appear, pl00_appear, pl00_appear,
    pl00_appear, pl00_appear, pl0a_appear, pl0b_appear,
    pl00_appear, pl00_appear, pl00_appear, pl00_appear,
    pl10_appear, pl11_appear, pl12_appear, pl13_appear,
    pl14_appear, pl15_appear, pl16_appear, pl00_appear,
    pl18_appear, pl19_appear, pl1a_appear, pl1b_appear,
    pl1c_appear, pl1d_appear, pl00_appear, pl1f_appear,
    pl00_appear, pl00_appear, pl22_appear, pl00_appear,
    pl00_appear, pl00_appear, pl00_appear, pl00_appear,
    pl00_appear, pl00_appear, pl00_appear, pl00_appear,
    pl2c_appear, pl2d_appear, pl00_appear, pl00_appear,
};

void (*pl_init_jmp[PL_MAX])() = {
    pl00_init, pl00_init, pl02_init, pl03_init,
    pl04_init, pl00_init, pl00_init, pl00_init,
    pl00_init, pl00_init, pl0a_init, pl0b_init,
    pl00_init, pl00_init, pl00_init, pl00_init,
    pl10_init, pl11_init, pl12_init, pl13_init,
    pl14_init, pl15_init, pl16_init, pl00_init,
    pl18_init, pl19_init, pl1a_init, pl1b_init,
    pl1c_init, pl1d_init, pl00_init, pl1f_init,
    pl00_init, pl00_init, pl22_init, pl00_init,
    pl00_init, pl00_init, pl00_init, pl00_init,
    pl00_init, pl00_init, pl00_init, pl00_init,
    pl2c_init, pl2d_init, pl00_init, pl00_init,
};

void (*pl_jatck_jmp[PL_MAX])(PLW *) = {
    pl00_jatck_set, pl00_jatck_set, pl02_jatck_set, pl03_jatck_set,
    pl04_jatck_set, pl00_jatck_set, pl00_jatck_set, pl00_jatck_set,
    pl00_jatck_set, pl00_jatck_set, pl0a_jatck_set, pl0b_jatck_set,
    pl00_jatck_set, pl00_jatck_set, pl00_jatck_set, pl00_jatck_set,
    pl10_jatck_set, pl11_jatck_set, pl12_jatck_set, pl13_jatck_set,
    pl14_jatck_set, pl15_jatck_set, pl16_jatck_set, pl00_jatck_set,
    pl18_jatck_set, pl19_jatck_set, pl1a_jatck_set, pl1b_jatck_set,
    pl1c_jatck_set, pl1d_jatck_set, pl00_jatck_set, pl1f_jatck_set,
    pl00_jatck_set, pl00_jatck_set, pl22_jatck_set, pl00_jatck_set,
    pl00_jatck_set, pl00_jatck_set, pl00_jatck_set, pl00_jatck_set,
    pl00_jatck_set, pl00_jatck_set, pl00_jatck_set, pl00_jatck_set,
    pl2c_jatck_set, pl2d_jatck_set, pl00_jatck_set, pl00_jatck_set,
};

void (*pl_sp_ck_jmp[PL_MAX])(PLW *) = {
    pl00_special_ck, pl00_special_ck, pl02_special_ck, pl03_special_ck,
    pl04_special_ck, pl00_special_ck, pl00_special_ck, pl00_special_ck,
    pl00_special_ck, pl00_special_ck, pl0a_special_ck, pl0b_special_ck,
    pl00_special_ck, pl00_special_ck, pl00_special_ck, pl00_special_ck,
    pl10_special_ck, pl11_special_ck, pl12_special_ck, pl13_special_ck,
    pl14_special_ck, pl15_special_ck, pl16_special_ck, pl00_special_ck,
    pl18_special_ck, pl19_special_ck, pl1a_special_ck, pl1b_special_ck,
    pl1c_special_ck, pl1d_special_ck, pl00_special_ck, pl1f_special_ck,
    pl00_special_ck, pl00_special_ck, pl22_special_ck, pl00_special_ck,
    pl00_special_ck, pl00_special_ck, pl00_special_ck, pl00_special_ck,
    pl00_special_ck, pl00_special_ck, pl00_special_ck, pl00_special_ck,
    pl2c_special_ck, pl2d_special_ck, pl00_special_ck, pl00_special_ck,
};

void (*pl_sp_clr_jmp[PL_MAX])(PLW *) = {
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
    pl_command_clr, pl_command_clr, pl_command_clr, pl_command_clr,
};

const unsigned short *gc_sp_lnd[PL_MAX] = {
    pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl02_gc_sp_lnd, pl03_gc_sp_lnd,
    pl04_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd,
    pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl0a_gc_sp_lnd, pl0b_gc_sp_lnd,
    pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd,
    pl10_gc_sp_lnd, pl11_gc_sp_lnd, pl12_gc_sp_lnd, pl13_gc_sp_lnd,
    pl14_gc_sp_lnd, pl15_gc_sp_lnd, pl16_gc_sp_lnd, pl00_gc_sp_lnd,
    pl18_gc_sp_lnd, pl19_gc_sp_lnd, pl1a_gc_sp_lnd, pl1b_gc_sp_lnd,
    pl1c_gc_sp_lnd, pl1d_gc_sp_lnd, pl00_gc_sp_lnd, pl1f_gc_sp_lnd,
    pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl22_gc_sp_lnd, pl00_gc_sp_lnd,
    pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd,
    pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd,
    pl2c_gc_sp_lnd, pl2d_gc_sp_lnd, pl00_gc_sp_lnd, pl00_gc_sp_lnd,
};

const unsigned short *gc_sp_jmp[PL_MAX] = {
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
    none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp, none_gc_sp_jmp,
};
