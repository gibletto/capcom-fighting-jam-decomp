/* The hit checks, and the super gauge. */
#ifndef CHECK_H
#define CHECK_H

#include "player.h"

/* the state of one hit, kept for the score */
typedef struct {
    unsigned char routine_1;  /* 0x0 */
    unsigned char routine_2;  /* 0x1 */
    unsigned char routine_3;  /* 0x2 */
    unsigned char atck_level; /* 0x3 */
    unsigned char atck_hit;   /* 0x4 */
    unsigned char guard_buff; /* 0x5 */
} HIT_ST;

extern HIT_ST keep_p2;
extern HIT_ST keep_p1;

int hit_range_ck2(HITW *work1, HITW *work2, HIT_RANGE *range1, HIT_RANGE *range2);
int hit_range_ck(PLW *at_pw, PLW *ck_pw, ATCK_TBL *atck, HIT_RANGE *range);
void oshi_check(PLW *pw1, PLW *pw2);
void pshl_pl_hit(HITW *work, PLW *em);
void pshl_pl_check(void);
void pshl_vs_sub(HITW *work1, HITW *work2);
void pshl_pshl_check(void);
void oshi_move(void);
void super_add(PLW *pw, short super_buff);
void super_calc(PLW *pw, short super_buff);
void damage_point_set(PLW *pw, short super_buff);
void sp_point_set(PLW *ck_pw);
void total_calc(PLW *ck_pw, ATCK_TBL *atck_ad);
void atck_calc(PLW *at_pw);
void def_calc(PLW *ck_pw);
void calc_main(PLW *at_pw, PLW *ck_pw);
void shock_set(PLW *at_pw, PLW *ck_pw);
void blocking_set(PLW *ck_pw, PLW *at_pw, unsigned char block_kind);
char blocking_ok_ck(PLW *pw, ATCK_TBL *at_tbl);
void auto_grd_time_set(PLW *pw);
void u_grd_special(PLW *at_pw, PLW *ck_pw, ATCK_TBL *atck_ad);
void damage_set(PLW *at_pw, PLW *ck_pw);
void dm_cnt_calc(PLW *at_pw, PLW *ck_pw);
void piyo_calc(PLW *pw);
void slow_time_set(PLW *pw, char slow_type);
void dm_set_sd_tobi(PLW *pw);
void dm_set_sd(PLW *pw);
void dm_set_magic(PLW *pw);
void dm_set_land(PLW *pw);
void dm_set_ranbu(PLW *pw);
void dm_set_ne(PLW *pw);
void dm_set_sleep(PLW *pw);
void dm_set_die(PLW *pw);
void dm_set_poidown(PLW *pw);
void dm_set_idown(PLW *pw);
void dm_set_edown(PLW *pw);
void dm_set_pdown(PLW *pw);
void dm_set_fdown(PLW *pw);
void dm_set_dkihon(PLW *pw);
void dm_set_guru(PLW *pw);
void dm_set_poison(PLW *pw);
void dm_set_kihon(PLW *pw);
void dm_set_bbokki(PLW *pw);
void dm_set_seiou(PLW *pw);
void dm_set_hbokki(PLW *pw);
void dm_set_ashi(PLW *pw);
void dm_set_vec(PLW *pw);
void dm_set_down(PLW *pw);
void dm_set_tobi(PLW *pw);
void dm_set_sit2(PLW *pw);
void dm_set_sit1(PLW *pw);
void dm_set_sit0(PLW *pw);
void dm_set_body2(PLW *pw);
void dm_set_body1(PLW *pw);
void dm_set_body0(PLW *pw);
void dm_set_turn(PLW *pw);
void dm_set_head2(PLW *pw);
void dm_set_head1(PLW *pw);
void dm_set_head0(PLW *pw);
void dm_set_nml(PLW *pw);
void no_guard_set(PLW *at_pw, PLW *ck_pw);
void hs_timer_set(PLW *at_pw, PLW *ck_pw);
void shl_slow_ck(PLW *at_pw, PLW *ck_pw);
void hit_mark_sub(PLW *ck_pw);
void hit_mark_set(PLW *ck_pw);
void score_set(PLW *ck_pw);
void dm_data_set(PLW *at_pw, PLW *ck_pw);
void finish_checker(PLW *at_pw, PLW *ck_pw);
void hit_checker(PLW *pw1, PLW *pw2);
void pl_ck_sub(PLW *at_pw, PLW *ck_pw);
void check(void);

#endif
