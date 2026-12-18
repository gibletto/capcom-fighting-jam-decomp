/* chrdef: the tables shared by all the fighters. */
#ifndef CHRDEF_H
#define CHRDEF_H

#include "player.h"

/* the frames an attack can be cancelled into another and into a special, by its move's seq_type */
extern const char cancel_cnt_tbl[16][2];

/* each character's rates (chrdefXX.c), which the rate tables point at */
extern const int pl00_jump_rate[12], pl00_walk_rate[2], pl00_dash_rate[8], pl00_escape_rate[2], pl00_run_rate[1];
extern const int pl02_jump_rate[12], pl02_walk_rate[2], pl02_dash_rate[8], pl02_escape_rate[2], pl02_run_rate[1];
extern const int pl03_jump_rate[12], pl03_walk_rate[2], pl03_dash_rate[8], pl03_escape_rate[2], pl03_run_rate[1];
extern const int pl04_jump_rate[12], pl04_walk_rate[2], pl04_dash_rate[8], pl04_escape_rate[2], pl04_run_rate[1];
extern const int pl0a_jump_rate[12], pl0a_walk_rate[2], pl0a_dash_rate[8], pl0a_escape_rate[2], pl0a_run_rate[1];
extern const int pl0b_jump_rate[12], pl0b_walk_rate[2], pl0b_dash_rate[8], pl0b_escape_rate[2], pl0b_run_rate[1];
extern const int pl10_jump_rate[12], pl10_walk_rate[2], pl10_dash_rate[8], pl10_escape_rate[2], pl10_run_rate[1];
extern const int pl11_jump_rate[12], pl11_walk_rate[2], pl11_dash_rate[8], pl11_escape_rate[2], pl11_run_rate[1];
extern const int pl12_jump_rate[12], pl12_walk_rate[2], pl12_dash_rate[8], pl12_escape_rate[2], pl12_run_rate[1];
extern const int pl13_jump_rate[12], pl13_walk_rate[2], pl13_dash_rate[8], pl13_escape_rate[2], pl13_run_rate[1];
extern const int pl14_jump_rate[12], pl14_walk_rate[2], pl14_dash_rate[8], pl14_escape_rate[2], pl14_run_rate[1];
extern const int pl15_jump_rate[12], pl15_walk_rate[2], pl15_dash_rate[8], pl15_escape_rate[2], pl15_run_rate[1];
extern const int pl16_jump_rate[12], pl16_walk_rate[2], pl16_dash_rate[8], pl16_escape_rate[2], pl16_run_rate[1];
extern const int pl18_jump_rate[12], pl18_walk_rate[2], pl18_dash_rate[8], pl18_escape_rate[2], pl18_run_rate[1];
extern const int pl19_jump_rate[12], pl19_walk_rate[2], pl19_dash_rate[8], pl19_escape_rate[2], pl19_run_rate[1];
extern const int pl1a_jump_rate[12], pl1a_walk_rate[2], pl1a_dash_rate[8], pl1a_escape_rate[2], pl1a_run_rate[1];
extern const int pl1b_jump_rate[12], pl1b_walk_rate[2], pl1b_dash_rate[8], pl1b_escape_rate[2], pl1b_run_rate[1];
extern const int pl1c_jump_rate[12], pl1c_walk_rate[2], pl1c_dash_rate[8], pl1c_escape_rate[2], pl1c_run_rate[1];
extern const int pl1d_jump_rate[12], pl1d_walk_rate[2], pl1d_dash_rate[8], pl1d_escape_rate[2], pl1d_run_rate[1];
extern const int pl1f_jump_rate[12], pl1f_walk_rate[2], pl1f_dash_rate[8], pl1f_escape_rate[2], pl1f_run_rate[1];
extern const int pl22_jump_rate[12], pl22_walk_rate[2], pl22_dash_rate[8], pl22_escape_rate[2], pl22_run_rate[1];
extern const int pl2c_jump_rate[12], pl2c_walk_rate[2], pl2c_dash_rate[8], pl2c_escape_rate[2], pl2c_run_rate[1];
extern const int pl2d_jump_rate[12], pl2d_walk_rate[2], pl2d_dash_rate[8], pl2d_escape_rate[2], pl2d_run_rate[1];

/* each character's rates (JUMP_RATE, WALK_RATE, ...), by pl_type */
extern const unsigned int jump_rate_tbl[PL_MAX];
extern const unsigned int walk_rate_tbl[PL_MAX];
extern const unsigned int dash_rate_tbl[PL_MAX];
extern const unsigned int escape_rate_tbl[PL_MAX];
extern const unsigned int run_rate_tbl[PL_MAX];

/* where each side's fighter starts a round */
extern const POSITION pl_init_pos_tbl[2];

/* the pushback after a hit: hit_back_kind picks, by the hit and damage_back, one of hit_back_tbl's tables of
   steps (short), one a frame */
extern const char hit_back_kind[144];
extern const short *const hit_back_tbl[54];

/* the speeds of a fighter knocked into the air: dm_bound_tbl picks, by damage_vec, a row of dm_vector_tbl
   (rate_x, rate_gx, rate_y, rate_gy) */
extern const unsigned char dm_bound_tbl[292];
extern const int dm_vector_tbl[584];

/* how far a fighter shakes in the hit stop, by hs_timer */
extern const short pl_yure_tbl[128];

/* an attack's damage, in hundredths: 32 levels of the attack (its atck_pow) by the attacker's pl_nando */
extern const unsigned char atck_level_tbl[4096];

#endif
