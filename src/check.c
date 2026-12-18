/* The hit checks: attacks against fighters and shots, the damage, guards and parries they lead to, and the super
   gauge. */
#include "check.h"
#include "camera.h"
#include "chrdef.h"
#include "eft.h"
#include "key.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "pldef.h"
#include "pl22.h"
#include "pl14.h"
#include "nando.h"
#include "plsub1.h"
#include "pls13.h"
#include "system.h"
#include "sysdemo.h"
#include "q_sound.h"
#include "softdip.h"
#include "sub0.h"

#pragma inline_depth(2)

/* x percent of a, as a short */
#define PERCENT(a, x) ((short)((a) * (x) / 100))

/* code_ptr->guard_hit from 4 is a counter of the frame: the switches over it count those from 0 */
#define ATEMI(guard_hit) ((guard_hit) - 4)

HIT_ST keep_p1;
HIT_ST keep_p2;
unsigned char atemi_ok_flag;
char dm_calc_flag;
short dm_buff;
char check_use_rnd;
unsigned char atck_hit_keeper;
char auto_grd_timer[2];
short grd_at_buff;
short grd_at_org;
char kezuri_checker[2];
char blocking_shell_checker[2];

/* the hit stop of each hs_kind: the attacker's and the fighter hit's, then the same for a guard */
unsigned char hs_timer_tbl[144] = {
    0, 0, 0, 0,  1, 1, 1, 1,  2, 2, 2, 2,  3, 3, 3, 3,
    4, 4, 4, 4,  5, 5, 5, 5,  6, 6, 6, 6,  7, 7, 7, 7,
    8, 8, 8, 8,  9, 9, 9, 9,  10, 10, 10, 10,  11, 11, 11, 11,
    12, 12, 12, 12,  13, 13, 13, 13,  14, 14, 14, 14,  15, 15, 15, 15,
    16, 16, 16, 16,  17, 17, 17, 17,  18, 18, 18, 18,  19, 19, 19, 19,
    20, 20, 20, 20,  21, 21, 21, 21,  22, 22, 22, 22,  23, 23, 23, 23,
    24, 24, 24, 24,  25, 25, 25, 25,  26, 26, 26, 26,  27, 27, 27, 27,
    28, 28, 28, 28,  29, 29, 29, 29,  30, 30, 30, 30,  31, 31, 31, 31,
    2, 2, 4, 4,  0, 0, 31, 31,  0, 12, 0, 12,  0, 14, 14, 14,
};

static int grd_enable_ck(PLW *pw, PLW *em, ATCK_TBL *at_tbl);
static void kezuri_calc(PLW *at_pw, ATCK_TBL *atck_ad);
static void pshl_ros_reflect(HITW *work1, HITW *work2);
static void pshl_uri_reflect(HITW *work1, HITW *work2);
static void pshl_damage(HITW *work);
static inline void dm_calc_die(PLW *pw);

/* the fighter can be hit: it is on, not grabbed, not invincible nor stunned, and its frame has a body */
static inline int pl_hit_ok_ck(PLW *pw)
{
    if (pw->be_flag == 1 && pw->catch_flag == 0 && pw->muteki_flag == 0 && pw->ori_muteki_timer == 0
        && pw->muteki_timer == 0 && pw->hit_muteki_timer == 0 && pw->pl_piyo_flag == 0 && pw->code_ptr->hit_no) {
        return 1;
    }
    return 0;
}

/* two shots that clash are both spent */
static inline void pshl_clash(HITW *work1, HITW *work2)
{
    pshl_damage(work1);
    pshl_damage(work2);
    pl_setoff_sd(work1);
}

/* a light normal attack from the air doesn't push back the fighter it hits */
static inline void dm_set_h_back(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;
    PLW *em = pw->vs_player;

    if (pw->damage_back < 3 && at_tbl->waz_kind == WAZA_NORMAL && em->jump_flag) {
        pw->damage_back = 0;
    }
}

/* the attacker of a hit that is guarded learns it, and so does a shot's fighter */
static inline void hit_flag_set(PLW *at_pw, PLW *ck_pw)
{
    PLW *mw = at_pw->master_add;
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;

    if (ck_pw->damage_type == -1) {
        at_pw->hit_flag = -1;
        if (at_pw->chain_no != 0xFF) {
            if (at_tbl->waz_kind == WAZA_SUPER) {
                mw->shl_hit_flag = -2;
            } else {
                mw->shl_hit_flag = -1;
            }
        }
    }
}

/* the boxes of the fighter that an attack hit are none yet */
static inline void dist_init(PLW *pw)
{
    pw->head_dist = 0xFFFF;
    pw->body_dist = 0xFFFF;
    pw->foot_dist = 0xFFFF;
    pw->head_x0 = 0xFFFF;
    pw->head_y0 = 0xFFFF;
    pw->body_x0 = 0xFFFF;
    pw->body_y0 = 0xFFFF;
    pw->foot_x0 = 0xFFFF;
    pw->foot_y0 = 0xFFFF;
}

/* the fighters' attacks against each other */
static inline void player_check(void)
{
    pl_ck_sub(&player_work[0], &player_work[1]);
    pl_ck_sub(&player_work[1], &player_work[0]);
    hit_checker(&player_work[0], &player_work[1]);
}

/* each fighter's state before the hits, unless it is already hit */
static inline void hit_check_sub(PLW *pw1, PLW *pw2)
{
    if (pw1->routine_1 != 1 && pw1->routine_1 != 3) {
        keep_p1.routine_1 = pw1->routine_1;
        keep_p1.routine_2 = pw1->routine_2;
        keep_p1.routine_3 = pw1->routine_3;
        keep_p1.atck_level = pw1->atck_level;
        keep_p1.atck_hit = pw1->code_ptr->atck_hit;
    }
    if (pw2->routine_1 != 1 && pw2->routine_1 != 3) {
        keep_p2.routine_1 = pw2->routine_1;
        keep_p2.routine_2 = pw2->routine_2;
        keep_p2.routine_3 = pw2->routine_3;
        keep_p2.atck_level = pw2->atck_level;
        keep_p2.atck_hit = pw2->code_ptr->atck_hit;
    }
}

/* The hit checks of the frame: the shots against each other, the fighters, then the shots against the
   fighters. */
void check(void)
{
    player_work[0].hit_adrs_buff = 0;
    player_work[1].hit_adrs_buff = 0;
    player_work[0].hit_pl_buff = 0;
    player_work[1].hit_pl_buff = 0;
    player_work[0].counter_flag = 0;
    player_work[1].counter_flag = 0;
    player_work[0].shl_hit_dm = 0;
    player_work[1].shl_hit_dm = 0;
    kezuri_checker[0] = 0;
    kezuri_checker[1] = 0;
    check_use_rnd = Rnd() & 0x1F;
    if (Sys->guard_type[0] == 0) {
        auto_grd_timer[0] = 0;
    }
    if (Sys->guard_type[1] == 0) {
        auto_grd_timer[1] = 0;
    }
    if (player_work[0].pl_special_req == 0 && player_work[1].pl_special_req == 0) {
        if (player_work[0].gc_grv_flag == 0) {
            if (Sys->guard_type[0] == 2) {
                auto_grd_timer[0] = 2;
            }
        } else if (Sys->guard_type[0] == 2) {
            auto_grd_timer[0] = 2;
        } else if (player_work[0].pl_enemy_flag == 0 && Sys->training == 0) {
            auto_grd_timer[0] = 2;
        }
        if (player_work[1].gc_grv_flag == 0) {
            if (Sys->guard_type[1] == 2) {
                auto_grd_timer[1] = 2;
            }
        } else if (Sys->guard_type[1] == 2) {
            auto_grd_timer[1] = 2;
        } else if (player_work[1].pl_enemy_flag == 0 && Sys->training == 0) {
            auto_grd_timer[1] = 2;
        }
        if (auto_grd_timer[0]) {
            auto_grd_timer[0]--;
        }
        if (auto_grd_timer[1]) {
            auto_grd_timer[1]--;
        }
        dist_init(&player_work[0]);
        dist_init(&player_work[1]);
        pshl_pshl_check();
        dist_init(&player_work[0]);
        dist_init(&player_work[1]);
        player_check();
        dist_init(&player_work[0]);
        dist_init(&player_work[1]);
        pshl_pl_check();
    }
}

/* at_pw's attack against ck_pw's head, body and feet: each box it hits, and how near. */
void pl_ck_sub(PLW *at_pw, PLW *ck_pw)
{
    ATCK_TBL *atck_ptr = &at_pw->atck_tbl_ptr[at_pw->code_ptr->atck_hit];
    short d0;

    at_pw->atari_ok_bit = 0;
    if (ck_pw->jump_flag && ck_pw->aerial_timer == 0 && atck_ptr->max_combo < ck_pw->tobi_dm_cnt
        && at_pw->oricom_flag == 0) {
        return;
    }
    if (at_pw->be_flag != 1) {
        return;
    }
    if (at_pw->no_hit_flag) {
        return;
    }
    if (at_pw->catch_flag) {
        return;
    }
    if (pl_hit_ok_ck(ck_pw) != 1) {
        return;
    }
    if (at_pw->oiuchi_flag == 0 && ck_pw->code_ptr->guard_hit == -1) {
        return;
    }
    if (at_pw->oiuchi_flag == 1 && ck_pw->code_ptr->guard_hit != -1) {
        return;
    }
    if (at_pw->code_ptr->atck_hit) {
        if (at_pw->chain_no != 0xFF || ck_pw->hit_type != atck_ptr->atck_typ) {
            if (ck_pw->pat_tbl_ptr->head != 0) {
                if (hit_range_ck(at_pw, ck_pw, atck_ptr, &ck_pw->head_tbl_ptr[ck_pw->pat_tbl_ptr->head]) == 1) {
                    at_pw->atari_ok_bit += 1;
                    ck_pw->head_x0 = ck_pw->hit_mark_x0;
                    ck_pw->head_x1 = ck_pw->hit_mark_x1;
                    d0 = ck_pw->hit_mark_x0 - ck_pw->hit_mark_x1;
                    if (d0 < 0) {
                        d0 = -d0;
                    }
                    ck_pw->head_dist = d0;
                    ck_pw->head_y0 = ck_pw->hit_mark_y0;
                    ck_pw->head_y1 = ck_pw->hit_mark_y1;
                    d0 = ck_pw->hit_mark_y0 - ck_pw->hit_mark_y1;
                    if (d0 < 0) {
                        d0 = -d0;
                    }
                    ck_pw->head_dist = ck_pw->head_dist + d0;
                }
            }
            if (ck_pw->pat_tbl_ptr->body != 0) {
                if (hit_range_ck(at_pw, ck_pw, atck_ptr, &ck_pw->body_tbl_ptr[ck_pw->pat_tbl_ptr->body]) == 1) {
                    at_pw->atari_ok_bit += 2;
                    ck_pw->body_x0 = ck_pw->hit_mark_x0;
                    ck_pw->body_x1 = ck_pw->hit_mark_x1;
                    d0 = ck_pw->hit_mark_x0 - ck_pw->hit_mark_x1;
                    if (d0 < 0) {
                        d0 = -d0;
                    }
                    ck_pw->body_dist = d0;
                    ck_pw->body_y0 = ck_pw->hit_mark_y0;
                    ck_pw->body_y1 = ck_pw->hit_mark_y1;
                    d0 = ck_pw->hit_mark_y0 - ck_pw->hit_mark_y1;
                    if (d0 < 0) {
                        d0 = -d0;
                    }
                    ck_pw->body_dist = ck_pw->body_dist + d0;
                }
            }
            if (ck_pw->pat_tbl_ptr->foot != 0) {
                if (hit_range_ck(at_pw, ck_pw, atck_ptr, &ck_pw->foot_tbl_ptr[ck_pw->pat_tbl_ptr->foot]) == 1) {
                    at_pw->atari_ok_bit += 4;
                    ck_pw->foot_x0 = ck_pw->hit_mark_x0;
                    ck_pw->foot_x1 = ck_pw->hit_mark_x1;
                    d0 = ck_pw->hit_mark_x0 - ck_pw->hit_mark_x1;
                    if (d0 < 0) {
                        d0 = -d0;
                    }
                    ck_pw->foot_dist = d0;
                    ck_pw->foot_y0 = ck_pw->hit_mark_y0;
                    ck_pw->foot_y1 = ck_pw->hit_mark_y1;
                    d0 = ck_pw->hit_mark_y0 - ck_pw->hit_mark_y1;
                    if (d0 < 0) {
                        d0 = -d0;
                    }
                    ck_pw->foot_dist = ck_pw->foot_dist + d0;
                }
            }
            if (at_pw->atari_ok_bit) {
                ck_pw->hit_adrs_buff = atck_ptr;
                ck_pw->hit_pl_buff = (unsigned int *)at_pw;
            }
        }
    }
    if (_isdip(0, 6)) {
        /* a debug DIP switch: every attack hits, for no damage */
        at_pw->atari_ok_bit++;
        ck_pw->damage_new = 0;
        ck_pw->hit_adrs_buff = &at_pw->atck_tbl_ptr[1];
        ck_pw->hit_pl_buff = (unsigned int *)at_pw;
    }
}

/* Both fighters' hits: the one hit, or both, each by the other. */
void hit_checker(PLW *pw1, PLW *pw2)
{
    hit_check_sub(pw1, pw2);
    if (pw1->be_flag == 1 && pw2->be_flag == 1) {
        if (pw1->hit_adrs_buff) {
            if (pw2->hit_adrs_buff) {
                switch ((char)(pw1->pl_stand_flag + pw2->pl_stand_flag * 2)) {
                case 0:
                case 3:
                default:
                    dm_data_set(pw1, pw2);
                    dm_data_set(pw2, pw1);
                    finish_checker(pw1, pw2);
                    finish_checker(pw2, pw1);
                    break;
                case 1:
                    dm_data_set(pw1, pw2);
                    finish_checker(pw1, pw2);
                    break;
                case 2:
                    dm_data_set(pw2, pw1);
                    finish_checker(pw2, pw1);
                    break;
                }
            } else {
                dm_data_set(pw2, pw1);
                finish_checker(pw2, pw1);
            }
        } else if (pw2->hit_adrs_buff) {
            dm_data_set(pw1, pw2);
            finish_checker(pw1, pw2);
        }
    }
}

/* ck_pw's knockout: how its winner finished it, and the finishes that change the round's end. */
void finish_checker(PLW *at_pw, PLW *ck_pw)
{
    PLW *em;
    PLW *pw = at_pw;
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;

    if (ck_pw->damage_new < 0 && ck_pw->pl_dead_vc == 1) {
        ck_pw->pl_dead_vc = 2;
        if (at_pw->chain_no != 0xFF) {
            pw = at_pw->master_add;
            em = pw->vs_player;
            em->ref_finish_kind = 0;
            if (at_pw->reflect_flag) {
                if (pw->pl_game_type == 4) {
                    em->ref_finish_kind = 1;
                }
                if (pw->pl_game_type == 2) {
                    em->ref_finish_kind = 2;
                }
                if (pw->pl_game_type == 3) {
                    em->ref_finish_kind = 3;
                }
                if (pw->pl_game_type == 0) {
                    em->ref_finish_kind = 4;
                }
                if (pw->pl_game_type == 1) {
                    em->ref_finish_kind = 5;
                }
                pw = em;
            }
        } else {
            at_pw->ref_finish_kind = 0;
        }
        pw->finish_kind = at_tbl->waz_kind;
        if (pw->finish_kind == WAZA_NODEATH) {
            pw->finish_kind = WAZA_SPECIAL;
        }
        if (pw->finish_kind == WAZA_SUPER) {
            Sys->akebono_type = 1;
        }
        if (pw->pl_type == PL_ANAKARIS) {
            if (pw->finish_kind == WAZA_SUPER || pw->finish_kind == WAZA_SUPER2) {
                pw->local_work[25] = 1;
            } else {
                pw->local_work[25] = 0;
            }
        }
        if (at_pw->oricom_flag) {
            pw->finish_kind = 4;
            Sys->akebono_type = 2;
        }
        if (pw->pl_type == PL_SHIN_GOUKI && pw->pl_sp_kind == 11 && pw->routine_2 == 8 && pw->routine_3 == 6) {
            Sys->akebono_type = 3;
        }
        if (pw->pl_type == PL_INGRID && pw->pl_sp_kind == 9 && pw->routine_2 == 8 && pw->routine_3 >= 4) {
            Sys->akebono_type = 4;
        }
    }
}

/* at_pw's attack lands on ck_pw: unless a counter guard took it, its damage, hit stop and reaction. */
void dm_data_set(PLW *at_pw, PLW *ck_pw)
{
    atemi_ok_flag = 0;
    damage_set(at_pw, ck_pw);
    if (atemi_ok_flag == 0) {
        calc_main(at_pw, ck_pw);
        hs_timer_set(at_pw, ck_pw);
        shl_slow_ck(at_pw, ck_pw);
        shock_set(at_pw, ck_pw);
        hit_flag_set(at_pw, ck_pw);
        score_set(ck_pw);
    }
    hit_mark_set(ck_pw);
    sp_point_set(ck_pw);
}

/* A hit that isn't guarded scores 100 points for each of the attack's power, outside a versus game.
   Inlined in dm_data_set. */
#pragma auto_inline on
void score_set(PLW *ck_pw)
{
    PLW *at_pw = ck_pw->vs_player;
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;

    if (Sys->vs_flag == 0 && at_tbl->atck_pow && ck_pw->damage_type != -1) {
        at_pw->score += (at_tbl->atck_pow & 0x7F) * 100;
    }
}
#pragma auto_inline reset

/* The mark goes on the box of ck_pw that was hit nearest: the head, the body or the feet. */
void hit_mark_set(PLW *ck_pw)
{
    if (ck_pw->body_dist > ck_pw->head_dist) {
        if (ck_pw->foot_dist > ck_pw->head_dist) {
            ck_pw->hit_mark_x0 = ck_pw->head_x0;
            ck_pw->hit_mark_x1 = ck_pw->head_x1;
            ck_pw->hit_mark_y0 = ck_pw->head_y0;
            ck_pw->hit_mark_y1 = ck_pw->head_y1;
            hit_mark_sub(ck_pw);
        } else {
            ck_pw->hit_mark_x0 = ck_pw->foot_x0;
            ck_pw->hit_mark_x1 = ck_pw->foot_x1;
            ck_pw->hit_mark_y0 = ck_pw->foot_y0;
            ck_pw->hit_mark_y1 = ck_pw->foot_y1;
            hit_mark_sub(ck_pw);
        }
    } else if (ck_pw->body_dist < ck_pw->foot_dist) {
        ck_pw->hit_mark_x0 = ck_pw->body_x0;
        ck_pw->hit_mark_x1 = ck_pw->body_x1;
        ck_pw->hit_mark_y0 = ck_pw->body_y0;
        ck_pw->hit_mark_y1 = ck_pw->body_y1;
        hit_mark_sub(ck_pw);
    } else {
        ck_pw->hit_mark_x0 = ck_pw->foot_x0;
        ck_pw->hit_mark_x1 = ck_pw->foot_x1;
        ck_pw->hit_mark_y0 = ck_pw->foot_y0;
        ck_pw->hit_mark_y1 = ck_pw->foot_y1;
        hit_mark_sub(ck_pw);
    }
    ck_pw->pl_dm_cnt++;
}

/* The screen shakes, and the hit or guard mark and sound go up halfway between the boxes' crossing. */
void hit_mark_sub(PLW *ck_pw)
{
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;
    short y;

    if (at_tbl->quake_kind >= 0) {
        cam_shake_set(at_tbl->quake_kind);
    }
    y = ck_pw->hit_mark_y1 + (ck_pw->hit_mark_y0 - ck_pw->hit_mark_y1) / 2;
    ck_pw->grd_hit_mark_x = ck_pw->hit_mark_x1 + (ck_pw->hit_mark_x0 - ck_pw->hit_mark_x1) / 2;
    ck_pw->grd_hit_mark_y = y;
    if (atemi_ok_flag == 0) {
        if (ck_pw->damage_type < 0) {
            if (at_tbl->hmk_kind >= 0) {
                ef_guard_set(ck_pw);
            }
            pl_guard_sd(ck_pw);
        } else {
            if (at_tbl->hmk_kind >= 0) {
                ef_hit_set(ck_pw);
            }
            if (at_tbl->sound_No != -1) {
                pl_hit_tbl_sd(ck_pw, at_tbl->sound_No);
            }
        }
    }
}

/* A shot's hit: the shot's fighter and ck_pw learn it, a super's apart. */
void shl_slow_ck(PLW *at_pw, PLW *ck_pw)
{
    PLW *pl = at_pw->master_add;
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;

    if (at_pw->chain_no != 0xFF) {
        ck_pw->shl_hit_dm = 1;
        if (at_tbl->waz_kind == WAZA_SUPER) {
            pl->shl_hit_flag = 2;
            ck_pw->shl_hit_flag = -2;
        } else {
            pl->shl_hit_flag = 1;
            ck_pw->shl_hit_flag = -1;
        }
        return;
    }
}

/* The hit stop of both fighters, by the attack's hs_kind: the hit's or the guard's. Halved for an original combo. */
void hs_timer_set(PLW *at_pw, PLW *ck_pw)
{
    unsigned char d1;
    unsigned char *hs_ptr;

    if (ck_pw->hit_adrs_buff->hs_kind >= 0) {
        if (ck_pw->damage_type != -1) {
            hs_ptr = &hs_timer_tbl[ck_pw->hit_adrs_buff->hs_kind * 4];
        } else {
            hs_ptr = &hs_timer_tbl[ck_pw->hit_adrs_buff->hs_kind * 4 + 2];
        }
        d1 = hs_ptr[1];
        at_pw->hs_timer = hs_ptr[0];
        ck_pw->hs_timer = d1;
    } else {
        at_pw->hs_timer = 0;
        ck_pw->hs_timer = 0;
    }
    if (at_pw->oricom_flag) {
        at_pw->hs_timer = at_pw->hs_timer / 2;
        ck_pw->hs_timer = ck_pw->hs_timer / 2;
    }
}

/* The hit lands on ck_pw: the combo, a counter hit, the stun, then the damage reaction by the attack's
   dmg_kind, another one in the air or stunned, or the knockout. */
void no_guard_set(PLW *at_pw, PLW *ck_pw)
{
    static void (*dm_set_nml_jmp[])() = {
        dm_set_nml,    dm_set_nml,    dm_set_nml,     dm_set_head0,   dm_set_head1,  dm_set_head2,
        dm_set_body0,  dm_set_body1,  dm_set_body2,   dm_set_sit0,    dm_set_sit1,   dm_set_sit2,
        dm_set_tobi,   dm_set_down,   dm_set_ashi,    dm_set_dkihon,  dm_set_hbokki, dm_set_bbokki,
        dm_set_dkihon, dm_set_kihon,  dm_set_kihon,   dm_set_fdown,   dm_set_kihon,  dm_set_kihon,
        dm_set_pdown,  dm_set_dkihon, dm_set_guru,    dm_set_dkihon,  dm_set_dkihon, dm_set_dkihon,
        dm_set_sleep,  dm_set_dkihon, dm_set_ne,      dm_set_down,    dm_set_down,   dm_set_kihon,
        dm_set_kihon,  dm_set_poison, dm_set_nml,     dm_set_ranbu,   dm_set_kihon,  dm_set_kihon,
        dm_set_poidown, dm_set_vec,   dm_set_vec,     dm_set_vec,     dm_set_vec,    dm_set_vec,
        dm_set_land,   dm_set_seiou,  dm_set_sd,      dm_set_sd_tobi, dm_set_turn,   dm_set_magic,
        dm_set_magic,  dm_set_magic,  dm_set_kihon,   dm_set_kihon,   dm_set_idown,
    };
    static void (*dm_set_jmp_jmp[])() = {
        dm_set_tobi,    dm_set_tobi,    dm_set_tobi,    dm_set_tobi,   dm_set_tobi,   dm_set_tobi,
        dm_set_tobi,    dm_set_tobi,    dm_set_tobi,    dm_set_tobi,   dm_set_tobi,   dm_set_tobi,
        dm_set_tobi,    dm_set_down,    dm_set_ashi,    dm_set_down,   dm_set_down,   dm_set_down,
        dm_set_dkihon,  dm_set_fdown,   dm_set_fdown,   dm_set_fdown,  dm_set_pdown,  dm_set_pdown,
        dm_set_pdown,   dm_set_dkihon,  dm_set_guru,    dm_set_edown,  dm_set_dkihon, dm_set_down,
        dm_set_sleep,   dm_set_dkihon,  dm_set_ne,      dm_set_down,   dm_set_down,   dm_set_edown,
        dm_set_edown,   dm_set_poison,  dm_set_down,    dm_set_ranbu,  dm_set_poidown, dm_set_poidown,
        dm_set_poidown, dm_set_vec,     dm_set_vec,     dm_set_vec,    dm_set_vec,    dm_set_vec,
        dm_set_land,    dm_set_guru,    dm_set_sd,      dm_set_sd_tobi, dm_set_down,  dm_set_magic,
        dm_set_magic,   dm_set_magic,   dm_set_idown,   dm_set_idown,  dm_set_idown,
    };
    PLW *pl_w = at_pw;
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;

    if (at_pw->chain_no != 0xFF) {
        pl_w = at_pw->master_add;
    }
    if (Sys->first_attack == 0) {
        Sys->first_attack = ck_pw->atari_flag + 1;
        if (pl_w->pl_enemy_flag) {
            pl_w->vs_player->first_atck_cnt++;
        }
    }
    dm_cnt_calc(pl_w, ck_pw);
    ck_pw->pl_damage_flag = 1;
    ck_pw->reversal_ok = 0;
    if (ck_pw->pl_atck_flag && ck_pw->zip_adrs->zip3 >= 0) {
        ck_pw->counter_flag = 1;
        ck_pw->counter_req = 1;
        pl_counter_sd(ck_pw);
    }
    if (ck_pw->keep_r_no1 == 0 && ck_pw->keep_r_no2 == 9) {
        ck_pw->counter_flag = 1;
        ck_pw->counter_req = 1;
        pl_counter_sd(ck_pw);
    }
    if (ck_pw->counter_flag == 0) {
        switch (Sys->counter_ok[ck_pw->pl_id]) {
        case 2:
            if (Rnd() & 1) {
                break;
            }
        case 1:
            if (ck_pw->keep_r_no1 == 1 || ck_pw->keep_r_no1 == 3) {
                break;
            }
            ck_pw->counter_flag = 1;
            ck_pw->counter_req = 1;
            pl_counter_sd(ck_pw);
        case 0:
            break;
        }
    }
    piyo_calc(ck_pw);
    if (ck_pw->damage_new < 0) {
        dm_calc_die(ck_pw);
        return;
    }
    ck_pw->down_esc_disable = at_tbl->down_esc;
    if (at_tbl->slow_type) {
        slow_time_set(ck_pw, at_tbl->slow_type);
    }
    if (at_tbl->waz_kind == WAZA_SUPER) {
        ck_pw->down_esc_disable = 1;
        Vib_req(ck_pw->pl_id, 5);
    }
    if (at_tbl->waz_kind == WAZA_SUPER2) {
        ck_pw->down_esc_disable = 1;
        Vib_req(ck_pw->pl_id, 5);
    }
    if (at_tbl->waz_kind == WAZA_SPECIAL) {
        Vib_req(ck_pw->pl_id, 4);
    }
    if (at_tbl->waz_kind == WAZA_NODEATH) {
        Vib_req(ck_pw->pl_id, 4);
    }
    if (at_tbl->waz_kind == WAZA_NORMAL) {
        Vib_req(ck_pw->pl_id, 3);
    }
    ck_pw->damage_type = at_tbl->dmg_kind;
    if (ck_pw->pl_sd_flag && ck_pw->damage_type != 50) {
        ck_pw->damage_type = 51;
    }
    if (ck_pw->pl_piyo_flag || ck_pw->jump_flag) {
        dm_set_jmp_jmp[ck_pw->damage_type](ck_pw, at_tbl);
    } else {
        dm_set_nml_jmp[ck_pw->damage_type](ck_pw, at_tbl);
    }
    if (ck_pw->damage_type == 12) {
        if (ck_pw->pl_dead_vc == 0) {
            pl_dm0_sd(ck_pw);
        }
    } else if (ck_pw->pl_down_flag) {
        if (ck_pw->pl_dead_vc == 0) {
            pl_dm0_sd(ck_pw);
        }
    } else {
        pl_dm1_sd(ck_pw);
    }
}

/* pw is knocked out: the attack's knockout reaction, and the slowdown */
static inline void dm_calc_die(PLW *pw)
{
    static void (*dm_set_die_jmp[])(PLW *) = {
        dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,
        dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,
        dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,     dm_set_die,
        dm_set_dkihon,  dm_set_fdown,   dm_set_fdown,   dm_set_fdown,   dm_set_pdown,   dm_set_pdown,
        dm_set_pdown,   dm_set_dkihon,  dm_set_guru,    dm_set_edown,   dm_set_dkihon,  dm_set_dkihon,
        dm_set_sleep,   dm_set_dkihon,  dm_set_ne,      dm_set_die,     dm_set_die,     dm_set_edown,
        dm_set_edown,   dm_set_pdown,   dm_set_down,    dm_set_down,    dm_set_poidown, dm_set_poidown,
        dm_set_poidown, dm_set_vec,     dm_set_vec,     dm_set_vec,     dm_set_vec,     dm_set_vec,
        dm_set_die,     dm_set_seiou,   dm_set_die,     dm_set_die,     dm_set_down,    dm_set_magic,
        dm_set_magic,   dm_set_magic,   dm_set_idown,   dm_set_idown,   dm_set_idown,
    };
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    Vib_req(pw->pl_id, 5);
    pw->pl_down_flag = 1;
    pw->pl_damage_flag = 1;
    pw->damage_type = at_tbl->dmg_kind;
    if (at_tbl->slow_type) {
        slow_time_set(pw, at_tbl->slow_type);
    }
    dm_set_die_jmp[pw->damage_type](pw);
    pl_die1_sd(pw);
}

/* A normal hit: to the head or the body, whichever is nearer, by the attack's strength. */
void dm_set_nml(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    if (pw->head_dist < pw->body_dist) {
        if (at_tbl->dmg_kind == 0) {
            dm_set_head0(pw);
        } else if (at_tbl->dmg_kind == 1) {
            dm_set_head1(pw);
        } else {
            dm_set_head2(pw);
        }
    } else if (at_tbl->dmg_kind == 0) {
        dm_set_body0(pw);
    } else if (at_tbl->dmg_kind == 1) {
        dm_set_body1(pw);
    } else {
        dm_set_body2(pw);
    }
}

/* Inlined in dm_set_nml, as are the two after it. */
#pragma auto_inline on
/* A light hit to the head, or to a crouching fighter. */
void dm_set_head0(PLW *pw)
{
    if (pw->pl_stand_flag == 0) {
        pw->damage_type = 3;
        dm_set_h_back(pw);
    } else {
        pw->damage_type = 9;
        dm_set_h_back(pw);
    }
}

/* A medium hit to the head, or to a crouching fighter. */
void dm_set_head1(PLW *pw)
{
    if (pw->pl_stand_flag == 0) {
        pw->damage_type = 4;
        dm_set_h_back(pw);
    } else {
        pw->damage_type = 10;
        dm_set_h_back(pw);
    }
}

/* A heavy hit to the head, or to a crouching fighter. */
void dm_set_head2(PLW *pw)
{
    if (pw->pl_stand_flag == 0) {
        pw->damage_type = 5;
        dm_set_h_back(pw);
    } else {
        pw->damage_type = 11;
        dm_set_h_back(pw);
    }
}
#pragma auto_inline reset

void dm_set_turn(PLW *pw)
{
    pw->damage_type = 52;
    dm_set_h_back(pw);
}

/* Inlined in dm_set_nml, as are the two after it. */
#pragma auto_inline on
/* A light hit to the body, or to a crouching fighter. */
void dm_set_body0(PLW *pw)
{
    if (pw->pl_stand_flag == 0) {
        pw->damage_type = 6;
        dm_set_h_back(pw);
    } else {
        pw->damage_type = 9;
        dm_set_h_back(pw);
    }
}

/* A medium hit to the body, or to a crouching fighter. */
void dm_set_body1(PLW *pw)
{
    if (pw->pl_stand_flag == 0) {
        pw->damage_type = 7;
        dm_set_h_back(pw);
    } else {
        pw->damage_type = 10;
        dm_set_h_back(pw);
    }
}

/* A heavy hit to the body, or to a crouching fighter. */
void dm_set_body2(PLW *pw)
{
    if (pw->pl_stand_flag == 0) {
        pw->damage_type = 8;
        dm_set_h_back(pw);
    } else {
        pw->damage_type = 11;
        dm_set_h_back(pw);
    }
}
#pragma auto_inline reset

void dm_set_sit0(PLW *pw)
{
    pw->damage_type = 9;
    dm_set_h_back(pw);
}

void dm_set_sit1(PLW *pw)
{
    pw->damage_type = 10;
    dm_set_h_back(pw);
}

void dm_set_sit2(PLW *pw)
{
    pw->damage_type = 11;
    dm_set_h_back(pw);
}

/* A hit in the air: a juggle, or knocked down by a special, a knockout or a stun. */
void dm_set_tobi(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    if (pw->vs_player->oricom_flag == 0) {
        pw->pl_down_flag = 0;
    }
    if (pw->pl_piyo_flag || at_tbl->waz_kind != WAZA_NORMAL || pw->damage_new < 0 || pw->pl_down_flag) {
        pw->pl_down_flag = 1;
        pw->damage_type = 13;
    } else {
        pw->damage_type = 12;
    }
}

void dm_set_down(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 13;
}

void dm_set_vec(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    pw->pl_down_flag = 1;
    pw->damage_type = at_tbl->dmg_kind;
}

void dm_set_ashi(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    pw->pl_down_flag = 1;
    pw->damage_type = at_tbl->dmg_kind;
}

void dm_set_hbokki(PLW *pw)
{
    pw->pl_stand_flag = 0;
    pw->damage_type = 5;
}

void dm_set_seiou(PLW *pw)
{
    pw->pl_stand_flag = 0;
    pw->damage_type = 49;
}

void dm_set_bbokki(PLW *pw)
{
    pw->pl_stand_flag = 0;
    pw->damage_type = 8;
}

void dm_set_kihon(PLW *pw)
{
    pw->damage_type = pw->hit_adrs_buff->dmg_kind;
}

void dm_set_poison(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    pw->pl_stand_flag = 0;
    pw->poison_dm_flag = 1;
    pw->muteki_timer = 2;
    pw->tobi_dm_cnt = 0;
    pw->damage_type = at_tbl->dmg_kind;
}

void dm_set_guru(PLW *pw)
{
    pl_spin_sd(pw);
    dm_set_dkihon(pw);
    pw->damage_type = 26;
}

/* A knockdown by the attack's own dmg_kind. Inlined in dm_set_guru. */
#pragma auto_inline on
void dm_set_dkihon(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    pw->pl_down_flag = 1;
    pw->damage_type = at_tbl->dmg_kind;
}
#pragma auto_inline reset

void dm_set_fdown(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 21;
}

void dm_set_pdown(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 24;
}

void dm_set_edown(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 27;
}

void dm_set_idown(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 58;
}

void dm_set_poidown(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 42;
}

void dm_set_die(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 13;
}

void dm_set_sleep(PLW *pw)
{
    pw->damage_type = 30;
    pw->jump_flag = 0;
    pw->pl_down_flag = 1;
    land_pos_set(pw);
}

void dm_set_ne(PLW *pw)
{
    pw->damage_type = 32;
    pw->jump_flag = 0;
    pw->pl_down_flag = 1;
    land_pos_set(pw);
}

void dm_set_ranbu(PLW *pw)
{
    pw->damage_type = pw->hit_adrs_buff->dmg_kind;
}

void dm_set_land(PLW *pw)
{
    pw->jump_flag = 0;
    pw->pl_stand_flag = 0;
    pw->pl_down_flag = 0;
    land_pos_set(pw);
    pw->damage_type = 8;
    dm_set_h_back(pw);
}

void dm_set_magic(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;

    pw->jump_flag = 0;
    pw->pl_stand_flag = 0;
    pw->pl_down_flag = 0;
    land_pos_set(pw);
    pw->damage_type = at_tbl->dmg_kind;
}

void dm_set_sd(PLW *pw)
{
#ifdef TARGET_PS2
    PLW *em = pw->vs_player;

#endif
    pw->pl_down_flag = 1;
    pw->muteki_flag = 1;
    pw->damage_type = 50;
    pw->pl_sd_flag = 1;
#ifdef TARGET_PS2
    pw->loca_sabaki_chr = 11;
    if (em->pl_enemy_flag == 0 && (em->pl_sw_buff.new & KEY_BUTTON) == (KEY_LP | KEY_LK)) {
        pw->loca_sabaki_chr = 0;
    }
    if (Sys->loca_flag) {
        pw->loca_sabaki_chr = 11;
    }
#endif
}

void dm_set_sd_tobi(PLW *pw)
{
    pw->pl_down_flag = 1;
    pw->damage_type = 51;
    pw->pl_sd_flag = 1;
}

/* The game slows for a finishing hit, by its slow_type. Inlined in no_guard_set and dm_calc_die. */
#pragma auto_inline on
void slow_time_set(PLW *pw, char slow_type)
{
    switch (slow_type) {
    case 0:
        if (pw->guard_buff == 0) {
            Sys->slow_timer0 = 30;
            Sys->slow_timer1 = 60;
            Sys->slow_timer2 = 5;
        } else {
            Sys->slow_timer0 = 30;
            Sys->slow_timer1 = 5;
            Sys->slow_timer2 = 5;
        }
        break;
    case 1:
        Sys->slow_timer0 = 20;
        Sys->slow_timer1 = 3;
        Sys->slow_timer2 = 3;
        break;
    }
}
#pragma auto_inline reset

/* The stun the hit adds: its piyo_pnt, or by the attack's strength, more for a counter hit. Stunned at
   pl_piyo_max, which then rises. */
void piyo_calc(PLW *pw)
{
    ATCK_TBL *at_tbl = pw->hit_adrs_buff;
    PLW *em = pw->vs_player;
    short piyo_buff;

    if (at_tbl->piyo_pnt == -1) {
        return;
    }
    if (pw->pl_sd_flag) {
        return;
    }
    if (em->pl_game_type == 3) {
        return;
    }
    if (pw->pl_enemy_flag && pw->pl_type == PL_PYRON) {
        return;
    }
    if (pw->damage_new < 0) {
        return;
    }
    piyo_buff = at_tbl->piyo_pnt & 0x7F;
    if (piyo_buff == 0 && !(at_tbl->atck_pow & 0x80)) {
        switch (at_tbl->waz_kind) {
        case WAZA_NORMAL:
        case WAZA_SPECIAL:
            piyo_buff = at_tbl->atck_pow & 0x7F;
            if (piyo_buff) {
                piyo_buff -= 2;
                if (piyo_buff <= 0) {
                    piyo_buff = 1;
                }
            }
            break;
        case WAZA_NODEATH:
        case WAZA_SUPER:
        case WAZA_SUPER2:
            piyo_buff = 0;
            break;
        }
    }
    if (pw->counter_flag) {
        piyo_buff = (unsigned char)(piyo_buff * 120 / 100);
    }
    if (em->oricom_flag) {
        return;
    }
    if (em->no_piyo_flag) {
        return;
    }
    if (em->chain_flag) {
        return;
    }
    if (pw->piyo_dis_flag) {
        return;
    }
    if (at_tbl->piyo_pnt < 0) {
        piyo_buff += (short)(Rnd() % 30 - 15);
    }
    pw->pl_piyo_pnt = pw->pl_piyo_pnt + piyo_buff;
    if (pw->pl_piyo_pnt >= pw->pl_piyo_max) {
        pw->pl_piyo_flag = 1;
        pw->pl_piyo_max += 15;
        if (pw->pl_piyo_max > 120) {
            pw->pl_piyo_max = 120;
        }
        pw->pl_piyo_ctr = 0;
        pw->pl_piyo_pnt = 0;
        pw->ukemi_disable = 1;
        pw->down_esc_disable = 1;
        pw->piyo_dis_flag = 1;
    }
}

/* The hits of ck_pw's combo, and at_pw's longest. Inlined in no_guard_set. */
#pragma auto_inline on
void dm_cnt_calc(PLW *at_pw, PLW *ck_pw)
{
    if (ck_pw->dm_dm_cnt == 100) {
        return;
    }
    if (ck_pw->dm_dm_cnt == 0 || ck_pw->damage_type == -1) {
        vital_total[ck_pw->pl_id] = 0;
    }
    if (ck_pw->dm_dm_cnt == 0) {
        atck_hit_keeper = 0xFF;
    }
    ck_pw->dm_dm_cnt++;
    combo_nando(ck_pw);
    if (at_pw->combo_max_cnt < ck_pw->dm_dm_cnt) {
        at_pw->combo_max_cnt = ck_pw->dm_dm_cnt;
    }
}
#pragma auto_inline reset

/* at_pw's attack meets ck_pw: a block, a counter of ck_pw's guard frame, a guard or the hit. */
void damage_set(PLW *at_pw, PLW *ck_pw)
{
    PLW *pl_w = at_pw;
    ATCK_TBL *atck_ad = ck_pw->hit_adrs_buff;
    char blocking_buff;

    ck_pw->guard_buff = 0;
    if (ck_pw->pl_id == 0) {
        keep_p1.guard_buff = 0;
    } else {
        keep_p2.guard_buff = 0;
    }
    ck_pw->reversal_ok = 0;
    grd_at_buff = 0;
    grd_at_org = 0;
    hit_keeper[ck_pw->atari_flag] = atck_ad;
    blocking_shell_checker[ck_pw->pl_id] = 0;
    if (at_pw->chain_no == 0xFF) {
        ck_pw->hit_type = atck_ad->atck_typ & 0x7F;
    } else {
        pl_w = at_pw->master_add;
        blocking_shell_checker[ck_pw->pl_id] = 1;
    }
    ck_pw->keep_r_no1 = ck_pw->routine_1;
    ck_pw->keep_r_no2 = ck_pw->routine_2;
    ck_pw->keep_r_no3 = ck_pw->routine_3;
    blocking_buff = blocking_ok_ck(ck_pw, atck_ad);
    if (blocking_buff) {
        blocking_set(ck_pw, at_pw, blocking_buff);
        return;
    }
    if (pl_w->atemi_disable == 0) {
        switch (ATEMI(ck_pw->code_ptr->guard_hit)) {
        case ATEMI(4):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && (at_pw->atari_ok_bit & 1) && atck_ad->waz_kind != WAZA_SUPER) {
                atemi_ok_flag++;
                ck_pw->grd_hit_mark_x = ck_pw->hit_mark_x1 + (ck_pw->hit_mark_x0 - ck_pw->hit_mark_x1) / 2;
                ck_pw->grd_hit_mark_y = ck_pw->hit_mark_y1 + (ck_pw->hit_mark_y0 - ck_pw->hit_mark_y1) / 2;
                ck_pw->hs_timer = 0;
                ck_pw->hit_flag = -1;
                at_pw->hs_timer2 = 16;
                ef_gcancel_set(ck_pw);
                return;
            }
            break;
        case ATEMI(7):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit && at_pw == ck_pw->vs_player
                && !(atck_ad->grd_kind & 1)) {
                atemi_ok_flag++;
                ck_pw->atemi_req = 1;
                ck_pw->muteki_flag = 1;
                pl14_atemi_set(ck_pw);
                return;
            }
            break;
        case ATEMI(8):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit) {
                u_grd_special(at_pw, ck_pw, atck_ad);
                return;
            }
            break;
        case ATEMI(9):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit && at_pw == ck_pw->vs_player
                && (atck_ad->grd_kind & 1)) {
                atemi_ok_flag++;
                ck_pw->atemi_req = 1;
                ck_pw->muteki_flag = 1;
                pl14_atemi_set(ck_pw);
                return;
            }
            break;
        case ATEMI(10):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw == ck_pw->vs_player
                && (at_pw->atari_ok_bit & (1 << ck_pw->atck_level)) && atck_ad->waz_kind != WAZA_SUPER) {
                atemi_ok_flag++;
                ck_pw->muteki_flag = 1;
                return;
            }
            break;
        case ATEMI(17):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit && at_pw == ck_pw->vs_player
                && !(atck_ad->grd_kind & 1)) {
                atemi_ok_flag++;
                ck_pw->atemi_req = 1;
                ck_pw->routine_3++;
                ck_pw->muteki_flag = 1;
                pl_guard_sd(ck_pw);
                return;
            }
            break;
        case ATEMI(18):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit && at_pw == ck_pw->vs_player
                && (atck_ad->grd_kind & 1)) {
                atemi_ok_flag++;
                ck_pw->atemi_req = 1;
                ck_pw->routine_3++;
                ck_pw->muteki_flag = 1;
                pl_guard_sd(ck_pw);
                return;
            }
            break;
        case ATEMI(19):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit && at_pw == ck_pw->vs_player
                && !(atck_ad->grd_kind & 1)) {
                atemi_ok_flag++;
                ck_pw->atemi_req = 1;
                ck_pw->muteki_flag = 1;
                pl22_atemi_set(ck_pw);
                return;
            }
            break;
        case ATEMI(20):
            if (ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit && at_pw == ck_pw->vs_player
                && (atck_ad->grd_kind & 1)) {
                atemi_ok_flag++;
                ck_pw->atemi_req = 1;
                ck_pw->muteki_flag = 1;
                pl22_atemi_set(ck_pw);
                return;
            }
            break;
        case ATEMI(5):
        case ATEMI(6):
        case ATEMI(11):
        case ATEMI(12):
        case ATEMI(13):
        case ATEMI(14):
        case ATEMI(15):
        case ATEMI(16):
            break;
        }
    } else if (ck_pw->code_ptr->guard_hit == 8 && ck_pw->chr_dir == ck_pw->pl_chr_dir && at_pw->atari_ok_bit) {
        u_grd_special(at_pw, ck_pw, atck_ad);
        return;
    }
    at_pw->hit_flag = 1;
    ck_pw->shl_hit_flag = 0;
    ck_pw->guard_buff = 0;
    if (ck_pw->pl_id == 0) {
        keep_p1.guard_buff = 0;
    } else {
        keep_p2.guard_buff = 0;
    }
    ck_pw->pl_piyo_ctr = pl_piyo_ctr_tbl[ck_pw->pl_type];
    ck_pw->pl_piyo_ctr = 180;
    ck_pw->catch_dm_flag = 0;
    if (ck_pw->pl_piyo_flag) {
        ck_pw->pl_piyo_flag = 0;
    }
    ck_pw->damage_vec = atck_ad->atck_vec;
    ck_pw->pl_sleep_timer = atck_ad->sleep_pnt;
    ck_pw->damage_back = atck_ad->hit_back;
    if (ck_pw->aerial_timer == 0) {
        ck_pw->aerial_timer = atck_ad->aerial_time;
    }
    ck_pw->routine_0 = 1;
    ck_pw->routine_1 = 1;
    ck_pw->routine_2 = 0;
    ck_pw->routine_3 = 0;
    if (ck_pw->code_ptr->guard_hit < 0 || ck_pw->code_ptr->guard_hit >= 4 || ck_pw->grd_disable) {
        no_guard_set(at_pw, ck_pw);
        shl_slow_ck(at_pw, ck_pw);
        shock_set(at_pw, ck_pw);
        hit_flag_set(at_pw, ck_pw);
    } else if (grd_enable_ck(ck_pw, at_pw, atck_ad) == 1) {
        auto_grd_time_set(ck_pw);
        vital_total[ck_pw->pl_id] = 0;
        Vib_req(ck_pw->pl_id, 2);
        ck_pw->guard_buff = 1;
        if (ck_pw->pl_id == 0) {
            keep_p1.guard_buff = 1;
        } else {
            keep_p2.guard_buff = 1;
        }
        ck_pw->damage_type = -1;
    } else {
        no_guard_set(at_pw, ck_pw);
        shl_slow_ck(at_pw, ck_pw);
        shock_set(at_pw, ck_pw);
        hit_flag_set(at_pw, ck_pw);
    }
}

/* ck_pw guards at_pw's attack atck_ad with a special guard, which counters. */
void u_grd_special(PLW *at_pw, PLW *ck_pw, ATCK_TBL *atck_ad)
{
    atemi_ok_flag++;
    ck_pw->grd_hit_mark_x = ck_pw->hit_mark_x1 + (ck_pw->hit_mark_x0 - ck_pw->hit_mark_x1) / 2;
    ck_pw->grd_hit_mark_y = ck_pw->hit_mark_y1 + (ck_pw->hit_mark_y0 - ck_pw->hit_mark_y1) / 2;
    ck_pw->hs_timer = 0;
    ck_pw->hit_flag = -1;
    at_pw->hs_timer2 = 16;
    a_grd_set(ck_pw);
    ck_pw->pl_blk_flag = -1;
    ck_pw->routine_0 = 1;
    ck_pw->routine_1 = 0;
    ck_pw->routine_2 = 17;
    ck_pw->routine_3 = 3;
    atemi_ok_flag++;
    ck_pw->atemi_req = 1;
    ck_pw->timer0 = 40;
    ck_pw->timer1 = 0;
    pl_char_set(ck_pw, 0, 76);
    ck_pw->hs_timer2 = 8;
    at_pw->hs_timer2 = 16;
    pl_u_guard_sd(ck_pw);
    ck_pw->hit_back_timer = 0;
    ck_pw->damage_back = atck_ad->hit_back;
    shock_set(at_pw, ck_pw);
    dm_set_h_back(ck_pw);
}

/* The auto guard of the guard type 1 holds for a second. Inlined in damage_set. */
#pragma auto_inline on
void auto_grd_time_set(PLW *pw)
{
    if (Sys->guard_type[pw->pl_id] == 1) {
        auto_grd_timer[pw->atari_flag] = 60;
    }
}
#pragma auto_inline reset

/* Whether pw guards em's attack at_tbl: the attack's frame and the guard's way (its guard_hit) against the
   attack's grd_kind, an auto guard by the guard type, and an air guard where it is allowed. */
static int grd_enable_ck(PLW *pw, PLW *em, ATCK_TBL *at_tbl)
{
    char guard_hit = pw->code_ptr->guard_hit;
    char grd_kind = at_tbl->grd_kind;

    if (pw->damage_new < 0) {
        return 0;
    }
    if (pw->grd_disable) {
        return 0;
    }
    if (pw->oricom_flag) {
        return 0;
    }
    if (pw->pl_damage_flag) {
        return 0;
    }
    if (Sys->guard_type[pw->pl_id] == 12) {
        return 0;
    }
    if (pw->pl_enemy_flag == 0 && pw->jump_flag == 0) {
        switch (guard_hit) {
        case 1:
        case 2:
            pw->chr_dir = pw->pl_chr_dir;
            if (!(pw->pl_sw_buff.new & KEY_DOWN)) {
                pw->pl_stand_flag = 0;
                pl_char_set(pw, 0, 22);
            } else {
                pw->pl_stand_flag = 1;
                pl_char_set(pw, 0, 25);
            }
            guard_hit = pw->code_ptr->guard_hit;
            break;
        }
    }
    pw->gc_1st = 0;
    if (Sys->guard_type[pw->pl_id] || pw->gc_grv_flag == 1) {
        if (pw->jump_flag) {
            if ((pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3 && pw->sjump_flag != -1
                 && (pw->keep_r_no3 == 1 || pw->keep_r_no3 == 4 || pw->keep_r_no3 == 5 || pw->keep_r_no3 == 6))
                || pw->keep_r_no2 == 13 || (pw->keep_r_no1 == 1 && pw->damage_type == -1)) {
                if (pw->air_guard_flag == 0) {
                    return 0;
                }
                if (at_tbl->waz_kind == WAZA_SUPER) {
                    return 0;
                }
                if (at_tbl->air_grd_dis) {
                    return 0;
                }
                if (em->chain_no == 0xFF) {
                    if (em->jump_flag == 0) {
                        return 0;
                    }
                    if (em->gauge_type == 0) {
                        return 0;
                    }
                }
                switch (Sys->guard_type[pw->pl_id]) {
                case 0:
                case 1:
                case 2:
                case 4:
                case 5:
                case 12:
                    break;
                case 3:
                case 6:
                    if (Rnd() & 1) {
                        break;
                    }
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                    auto_grd_timer[pw->pl_id] = 1;
                    break;
                }
                if (auto_grd_timer[pw->atari_flag]) {
                    return 1;
                }
            }
        } else if ((pw->keep_r_no1 == 0
                    && (pw->keep_r_no2 == 0 || pw->keep_r_no2 == 1 || pw->keep_r_no2 == 2 || pw->keep_r_no2 == 4
                        || pw->keep_r_no2 == 13 || pw->keep_r_no2 == 6))
                   || (pw->keep_r_no1 == 1 && pw->damage_type == -1) || (pw->keep_r_no1 == 1 && pw->keep_r_no2 == 2)) {
            switch (Sys->guard_type[pw->pl_id]) {
            case 0:
            case 1:
            case 2:
            case 4:
            case 5:
            case 12:
                break;
            case 3:
            case 6:
                if (Rnd() & 1) {
                    break;
                }
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
                auto_grd_timer[pw->pl_id] = 1;
                break;
            }
            if (auto_grd_timer[pw->atari_flag]) {
                if (!(grd_kind & 1)) {
                    pw->pl_stand_flag = 0;
                    pl_char_set(pw, 1, 12);
                    return 1;
                }
                if (!(grd_kind & 2)) {
                    pw->pl_stand_flag = 1;
                    pl_char_set(pw, 1, 15);
                    return 1;
                }
            }
        }
    }
    switch (guard_hit) {
    case 0:
        if (pw->jump_flag
            && ((pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3 && pw->sjump_flag != -1
                 && (pw->keep_r_no3 == 1 || pw->keep_r_no3 == 4 || pw->keep_r_no3 == 5 || pw->keep_r_no3 == 6))
                || (pw->keep_r_no1 == 1 && pw->damage_type == -1))) {
            if (pw->pl_enemy_flag == 0) {
                if (!(pw->pl_sp_buff.new & KEY_BACK)) {
                    return 0;
                }
            } else if ((Rnd() & 0x3F) >= pw->pl_nando) {
                return 0;
            }
            if (pw->air_guard_flag == 0) {
                return 0;
            }
            if (at_tbl->waz_kind == WAZA_SUPER) {
                return 0;
            }
            if (at_tbl->air_grd_dis) {
                return 0;
            }
            if (em->chain_no == 0xFF) {
                if (em->jump_flag == 0) {
                    return 0;
                }
                if (em->gauge_type == 0) {
                    return 0;
                }
            }
            return 1;
        }
        return 0;
    case 1:
        if (grd_kind & 1) {
            return 0;
        }
        break;
    case 2:
        if (grd_kind & 2) {
            return 0;
        }
        break;
    case 3:
        if (pw->air_guard_flag == 0) {
            return 0;
        }
        if (pw->jump_flag) {
            if (at_tbl->waz_kind == WAZA_SUPER) {
                return 0;
            }
            if (at_tbl->air_grd_dis) {
                return 0;
            }
            if (em->chain_no != 0xFF) {
                return 1;
            }
            if (em->jump_flag == 0) {
                return 0;
            }
            if (em->gauge_type == 0) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    return 1;
}

/* Whether pw blocks the attack at_tbl: 1 high, 2 low, 3 in the air, 0 not. A fighter that can block always
   does after a block, else the CPU by its pl_nando and the player by the timers of its block input. */
char blocking_ok_ck(PLW *pw, ATCK_TBL *at_tbl)
{
    int checker;
    char blk_kind = at_tbl->blk_kind;
    PLW *em = pw->vs_player;

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 != 5 && pw->routine_2 != 7 && pw->routine_2 != 8
        && pw->routine_2 != 9 && pw->routine_2 != 19 && pw->routine_2 != 10 && pw->routine_2 != 17
        && pw->routine_2 != 14 && pw->routine_2 != 11 && pw->routine_2 != 18 && pw->routine_2 != 12) {
        pw->gc_1st = 0;
        if (pw->blocking_flag == 1) {
            switch (Sys->guard_type[pw->pl_id]) {
            case 0:
            case 1:
            case 2:
            case 3:
                break;
            case 4:
                pw->block_extra = 1;
                break;
            case 5:
            case 6:
                if (Rnd() & 1) {
                    pw->block_extra = 1;
                }
                break;
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
                break;
            }
        }
        if (pw->oricom_flag) {
            return 0;
        }
        if (Sys->game_demo_flag || Sys->time_over_flag || pw->win_flag || pw->pl_dead_vc || em->pl_dead_vc
            || pw->oricom_flag || Sys->here_busy_flag) {
            return 0;
        }
        if (pw->block_extra) {
            if (pw->jump_flag == 0) {
                if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3) {
                    if (pw->keep_r_no3 == 2) {
                        if (pw->timer) {
                            return 0;
                        }
                    } else {
                        return 0;
                    }
                }
                if (!(blk_kind & 1)) {
                    return 1;
                }
                if (!(blk_kind & 2)) {
                    return 2;
                }
            } else if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3
                       && (pw->keep_r_no3 == 1 || pw->keep_r_no3 == 4 || pw->keep_r_no3 == 5 || pw->keep_r_no3 == 6)) {
                if (pw->sjump_flag != -1 && !(blk_kind & 4)) {
                    return 3;
                }
            } else if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 13 && !(blk_kind & 4)) {
                return 3;
            }
        }
        if (pw->blocking_flag == 0) {
            return 0;
        }
        checker = Rnd() & 0x7F;
        if (at_tbl->waz_kind == WAZA_SUPER) {
            checker = 0x7F;
        }
        if (pw->pl_nando >= 30) {
            checker = Rnd() & 0x3F;
        }
        if (blocking_shell_checker[pw->pl_id]) {
            checker -= 16;
            if (checker <= 0) {
                checker = 0;
            }
        }
        if (pw->pl_enemy_flag) {
            if (checker < pw->pl_nando) {
                if (pw->jump_flag == 0) {
                    if (pw->jump_flag == 0) {
                        if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3) {
                            if (pw->keep_r_no3 == 2) {
                                if (pw->timer) {
                                    return 0;
                                }
                            } else {
                                return 0;
                            }
                        }
                        if (!(blk_kind & 1)) {
                            return 1;
                        }
                        if (!(blk_kind & 2)) {
                            return 2;
                        }
                    }
                } else if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3
                           && (pw->keep_r_no3 == 1 || pw->keep_r_no3 == 4 || pw->keep_r_no3 == 5
                               || pw->keep_r_no3 == 6)) {
                    if (pw->sjump_flag != -1 && !(blk_kind & 4)) {
                        return 3;
                    }
                } else if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 13 && !(blk_kind & 4)) {
                    return 3;
                }
            }
            return 0;
        }
        if (pw->jump_flag == 0) {
            if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3) {
                if (pw->keep_r_no3 == 2) {
                    if (pw->timer) {
                        return 0;
                    }
                } else {
                    return 0;
                }
            }
            if (pw->block_f_timer && !(blk_kind & 1)) {
                return 1;
            }
            if (pw->block_d_timer && !(blk_kind & 2)) {
                return 2;
            }
        } else if (pw->block_j_timer) {
            if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 3
                && (pw->keep_r_no3 == 1 || pw->keep_r_no3 == 4 || pw->keep_r_no3 == 5 || pw->keep_r_no3 == 6)) {
                if (pw->sjump_flag != -1 && !(blk_kind & 4)) {
                    return 3;
                }
            } else if (pw->keep_r_no1 == 0 && pw->keep_r_no2 == 13 && !(blk_kind & 4)) {
                return 3;
            }
        }
    }
    return 0;
}

/* ck_pw blocks at_pw's attack: high, low or in the air by block_kind. */
void blocking_set(PLW *ck_pw, PLW *at_pw, unsigned char block_kind)
{
    short x;
    short y;

    atemi_ok_flag++;
    ck_pw->pl_blk_flag = 1;
    ck_pw->blocking_now = 1;
    ck_pw->chr_dir = ck_pw->pl_chr_dir;
    if (ck_pw->routine_1 == 0 && ck_pw->routine_2 == 3 && ck_pw->jump_flag && ck_pw->rate_y < 0) {
        ck_pw->rate_y = -ck_pw->rate_y;
        ck_pw->rate_y = ck_pw->rate_y / 10 * 3;
    }
    ck_pw->routine_0 = 1;
    ck_pw->routine_1 = 0;
    ck_pw->routine_2 = 13;
    ck_pw->routine_3 = 0;
    ck_pw->block_f_timer = 0;
    ck_pw->block_d_timer = 0;
    ck_pw->block_j_timer = 0;
    ck_pw->block_f_disable = 0;
    ck_pw->block_d_disable = 0;
    ck_pw->block_j_disable = 0;
    ck_pw->fdash_flag = 0;
    ck_pw->bdash_flag = 0;
    pl_com_clr(&ck_pw->sys_com_work[0]);
    pl_com_clr(&ck_pw->sys_com_work[1]);
    ck_pw->block_extra = 6;
    ck_pw->chain_sw_buff = 0;
    ck_pw->damage_type = 0;
    at_pw->hit_flag = -2;
    at_pw->shl_hit_flag = -1;
    if (at_pw->chain_no != 0xFF) {
        ck_pw->shl_hit_flag = -1;
    }
    ck_pw->timer = 18;
    at_pw->hs_timer2 = 22;
    switch (ck_pw->gauge_type) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
        super_calc(ck_pw, 5);
        break;
    case 1:
        if (ck_pw->oricom_flag == 0) {
            super_calc(ck_pw, 5);
        }
        break;
    }
    pl_block_vc(ck_pw);
    pl_block_sd(ck_pw);
    pl_char_set(ck_pw, 0, block_kind + 63);
    if (block_kind == 2) {
        ck_pw->pl_stand_flag = 1;
    } else {
        ck_pw->pl_stand_flag = 0;
    }
    x = ck_pw->hit_mark_x1 + (ck_pw->hit_mark_x0 - ck_pw->hit_mark_x1) / 2;
    y = ck_pw->hit_mark_y1 + (ck_pw->hit_mark_y0 - ck_pw->hit_mark_y1) / 2;
    ck_pw->grd_hit_mark_x = x;
    ck_pw->grd_hit_mark_y = y;
    ef_blocking_set(ck_pw, x, y);
}

/* The way ck_pw is knocked: away from at_pw, or by the attack's atck_dir. */
void shock_set(PLW *at_pw, PLW *ck_pw)
{
    ck_pw->shock = at_pw->chr_dir;
    if (ck_pw->hit_adrs_buff->atck_dir == 4) {
        if (at_pw->em_target_dist > 24) {
            ck_pw->damage_vec = 5;
        }
        if (at_pw->disp_pos.xx.w.h > ck_pw->disp_pos.xx.w.h) {
            ck_pw->shock = 0;
        } else {
            ck_pw->shock = 1;
        }
    } else if (ck_pw->hit_adrs_buff->atck_dir == 3) {
        if (at_pw->disp_pos.xx.w.h < ck_pw->disp_pos.xx.w.h) {
            ck_pw->shock = 0;
        } else {
            ck_pw->shock = 1;
        }
    } else if (ck_pw->hit_adrs_buff->atck_dir >= 0) {
        ck_pw->shock ^= ck_pw->hit_adrs_buff->atck_dir;
    } else if (at_pw->disp_pos.xx.w.h > ck_pw->disp_pos.xx.w.h) {
        ck_pw->shock = 0;
    } else {
        ck_pw->shock = 1;
    }
}

/* The damage at_pw's hit does ck_pw, by the attack, the combo, the war level and the vitality left, taken from
   ck_pw's vitality. A hit that takes the last of it knocks ck_pw out. */
void calc_main(PLW *at_pw, PLW *ck_pw)
{
    PLW *pl_w = at_pw;
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;
    short dm_calc_buff;

    if (Sys->time_over_flag) {
        return;
    }
    if (Sys->game_demo_flag) {
        return;
    }
    if (Sys->here_busy_flag) {
        return;
    }
    if (ck_pw->damage_new < 0) {
        return;
    }
    vital_buff0[ck_pw->pl_id] = 0;
    dm_calc_flag = 1;
    dm_buff = 0;
    if (at_pw->chain_no != 0xFF) {
        pl_w = at_pw->master_add;
    }
    dm_calc_buff = at_tbl->atck_pow & 0x7F;
    _isdip(0, 10); /* a debug DIP switch, read for nothing in this build */
    dm_calc_buff <<= 5;
    dm_calc_buff = atck_level_tbl[(short)(dm_calc_buff + pl_w->pl_nando)];
    dm_buff = dm_calc_buff * 100;
    if (at_tbl->waz_kind != WAZA_SUPER && dm_buff) {
        if (at_pw->oricom_flag) {
            dm_buff = dm_buff * (10 - ck_pw->dm_dm_cnt) / 10;
            if (atck_hit_keeper == at_pw->code_ptr->atck_hit) {
                atck_hit_keeper = at_pw->code_ptr->atck_hit;
                dm_buff /= 2;
            }
            if (dm_buff <= 100) {
                dm_buff = 100;
            }
        } else if (ck_pw->dm_dm_cnt > 2) {
            dm_buff = dm_buff * (24 - (ck_pw->dm_dm_cnt - 2)) / 24;
            if (dm_buff <= 100) {
                dm_buff = 100;
            }
        }
    }
    if (ck_pw->counter_flag) {
        dm_buff = PERCENT(dm_buff, 120);
    }
    switch (GAUGE(pl_w->gauge_type)) {
    case GAUGE(-1):
    case GAUGE(0):
    case GAUGE(1):
    case GAUGE(2):
    case GAUGE(3):
        break;
    case GAUGE(4):
        switch (pl_w->war_level) {
        case 0:
            switch (at_tbl->waz_kind) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                dm_buff = PERCENT(dm_buff, 90);
                break;
            }
            break;
        case 1:
            switch (at_tbl->waz_kind) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                dm_buff = PERCENT(dm_buff, 95);
                break;
            }
            break;
        case 2:
            break;
        case 3:
            switch (at_tbl->waz_kind) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                dm_buff = PERCENT(dm_buff, 105);
                break;
            }
            break;
        case 4:
            switch (at_tbl->waz_kind) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                dm_buff = PERCENT(dm_buff, 110);
                break;
            }
            break;
        case 5:
            switch (at_tbl->waz_kind) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                dm_buff = PERCENT(dm_buff, 115);
                break;
            }
            break;
        }
        break;
    case GAUGE(5):
        break;
    }
    if (dm_buff) {
        atck_calc(pl_w);
        def_calc(ck_pw);
        if (ck_pw->damage_type == -1) {
            kezuri_calc(pl_w, at_tbl);
        }
    }
    vital_buff0[ck_pw->pl_id] = dm_buff;
    total_calc(ck_pw, at_tbl);
    if (ck_pw->damage_new < 0 && ck_pw->catch_flag == 0) {
        ck_pw->damage_new = -1;
        ck_pw->damage_old = -1;
        ck_pw->routine_0 = 1;
        ck_pw->routine_1 = 1;
        ck_pw->routine_2 = 0;
        ck_pw->routine_3 = 0;
        if (kezuri_checker[ck_pw->pl_id]) {
            pl_w->kezuri_finish_flag = 1;
        }
        if (ck_pw->guard_buff == 0) {
            dm_calc_die(ck_pw);
        } else {
            no_guard_set(pl_w, ck_pw);
        }
    }
}

/* The damage through a guard: an eighth of it for an attack that chips, at least 100. */
static void kezuri_calc(PLW *at_pw, ATCK_TBL *atck_ad)
{
    PLW *em = at_pw->vs_player;

    if (at_pw->catch_flag == 0) {
        if (at_pw->pl_enemy_flag && at_pw->pl_type == PL_PYRON) {
            dm_buff /= 2;
            if (dm_buff <= 100) {
                dm_buff = 100;
            }
        } else if (atck_ad->kzri_flg) {
            if (dm_buff) {
                dm_buff = dm_buff / 8;
                if (dm_buff <= 100) {
                    dm_buff = 100;
                }
            }
        } else {
            dm_buff = 0;
        }
    }
    if (dm_buff) {
        kezuri_checker[em->pl_id] = 1;
    } else {
        kezuri_checker[em->pl_id] = 0;
    }
}

/* The defender's side of the damage: less when its vitality is low. */
void def_calc(PLW *ck_pw)
{
    if (ck_pw->damage_old <= PERCENT(ck_pw->damage_max, 5)) {
        dm_buff = PERCENT(dm_buff, 50);
    } else if (ck_pw->damage_old <= PERCENT(ck_pw->damage_max, 7)) {
        dm_buff = PERCENT(dm_buff, 55);
    } else if (ck_pw->damage_old <= PERCENT(ck_pw->damage_max, 10)) {
        dm_buff = PERCENT(dm_buff, 60);
    } else if (ck_pw->damage_old <= PERCENT(ck_pw->damage_max, 12)) {
        dm_buff = PERCENT(dm_buff, 65);
    } else if (ck_pw->damage_old <= PERCENT(ck_pw->damage_max, 15)) {
        dm_buff = PERCENT(dm_buff, 70);
    }
    if (dm_buff && dm_buff <= 100) {
        dm_buff = 100;
    }
}

/* The attacker's side of the damage: more when its vitality is low, and by the damage level set. */
void atck_calc(PLW *at_pw)
{
    if (at_pw->pl_type == PL_SHIN_GOUKI && at_pw->pl_enemy_flag) {
        dm_buff = PERCENT(dm_buff, 125);
    }
    if (at_pw->damage_old <= PERCENT(at_pw->damage_max, 10)) {
        dm_buff = PERCENT(dm_buff, 120);
    } else if (at_pw->damage_old <= PERCENT(at_pw->damage_max, 20)) {
        dm_buff = PERCENT(dm_buff, 115);
    } else if (at_pw->damage_old <= PERCENT(at_pw->damage_max, 30)) {
        dm_buff = PERCENT(dm_buff, 110);
    }
    switch (Sys->damage_level) {
    case 0:
        dm_buff = PERCENT(dm_buff, 80);
        break;
    case 1:
        dm_buff = dm_buff * 1;
        break;
    case 2:
        dm_buff = PERCENT(dm_buff, 120);
        break;
    case 3:
        dm_buff = PERCENT(dm_buff, 140);
        break;
    }
    if (at_pw->oricom_flag) {
        dm_buff = PERCENT(dm_buff, 80);
    }
    if (dm_buff && dm_buff <= 100) {
        dm_buff = 100;
    }
    if (dm_buff > 0x7FFF) {
        dm_buff = 0x7FFF;
    }
}

/* The damage dm_buff taken from the fighter's vitality, and counted for the round. */
void total_calc(PLW *ck_pw, ATCK_TBL *atck_ad)
{
    vital_buff0[ck_pw->pl_id] = dm_buff;
    if (Sys->game_status != PLAY_DEMO && Sys->life_type[ck_pw->pl_id] != 3) {
        ck_pw->damage_new = ck_pw->damage_new - vital_buff0[ck_pw->pl_id];
    }
    vital_total[ck_pw->pl_id] = vital_total[ck_pw->pl_id] + vital_buff0[ck_pw->pl_id];
    if (vital_total[ck_pw->pl_id] >= 0x7FFF || vital_total[ck_pw->pl_id] < 0) {
        vital_total[ck_pw->pl_id] = 0x7FFF;
    }
    if ((atck_ad->atck_pow & 0x80) || Sys->training) {
        if (ck_pw->damage_new < 0) {
            ck_pw->damage_new = 0;
        }
    }
    if (atck_ad->atck_pow == 0 && ck_pw->damage_new == 0) {
        ck_pw->damage_new = -1;
    }
    switch (Sys->life_type[ck_pw->pl_id]) {
    case 2:
    case 3:
    case 1:
        if (ck_pw->damage_new < 0) {
            ck_pw->damage_new = 0;
        }
        break;
    case 0:
        break;
    }
}

/* The super gauge each fighter gains from a hit: the attack's sp_point, or by its kind; the one hit gains half. */
void sp_point_set(PLW *ck_pw)
{
    PLW *at_pw = ck_pw->vs_player;
    ATCK_TBL *at_tbl = ck_pw->hit_adrs_buff;
    short super_buff;

    if (at_pw->damage_new < 0 || ck_pw->damage_new < 0) {
        return;
    }
    super_buff = at_tbl->sp_point;
    if (super_buff == 0) {
        switch (at_tbl->waz_kind) {
        case WAZA_NORMAL:
            if (ck_pw->damage_type == -1) {
                super_buff = 1;
            } else if (ck_pw->dm_dm_cnt == 1) {
                switch (at_pw->atck_level) {
                case 0:
                    super_buff = 2;
                    break;
                case 1:
                    super_buff = 4;
                    break;
                case 2:
                    super_buff = 6;
                    break;
                }
            } else {
                super_buff = 2;
            }
            break;
        case WAZA_SPECIAL:
            if (ck_pw->damage_type == -1) {
                super_buff = 1;
            } else if (ck_pw->dm_dm_cnt == 1) {
                super_buff = 4;
            } else {
                super_buff = 2;
            }
            break;
        case WAZA_SUPER:
        case WAZA_SUPER2:
        case WAZA_NODEATH:
            super_buff = 0;
            break;
        }
    } else if (super_buff == -1) {
        super_buff = 0;
    }
    super_add(at_pw, super_buff);
    if (ck_pw->routine_2 != 13 && ck_pw->routine_2 != 17) {
        super_add(ck_pw, (super_buff + 1) / 2);
    }
}

/* super_add, except while the fighter is grabbed */
void damage_point_set(PLW *pw, short super_buff)
{
    if (pw->routine_2 != 13 && pw->routine_2 != 17) {
        super_add(pw, super_buff);
    }
}

/* the same as super_add */
void super_calc(PLW *pw, short super_buff)
{
    PLW *em = pw->vs_player;

    if (Sys->time_over_flag) {
        return;
    }
    if (pw->win_flag) {
        return;
    }
    if (pw->pl_dead_vc) {
        return;
    }
    if (em->pl_dead_vc) {
        return;
    }
    if (pw->oricom_flag) {
        return;
    }
    if (Sys->here_busy_flag) {
        return;
    }
    if (super_buff > 0) {
        switch (GAUGE(pw->gauge_type)) {
        case GAUGE(0):
            if (pw->sp_gauge < 115) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 115) {
                    pw->sp_gauge = 115;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(1):
            if (pw->oricom_flag) {
                break;
            }
            if (pw->sp_gauge < 170) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 85 && pw->sp_gauge + super_buff >= 85) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 170) {
                    pw->sp_gauge = 170;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(2):
            if (pw->sp_gauge < 200) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 100 && pw->sp_gauge + super_buff >= 100) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 200) {
                    pw->sp_gauge = 200;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(3):
            if (pw->sp_gauge < 240) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 80 && pw->sp_gauge + super_buff >= 80) {
                    pl_gauge_max_sd(pw);
                }
                if (pw->sp_gauge < 160 && pw->sp_gauge + super_buff >= 160) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 240) {
                    pw->sp_gauge = 240;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(4):
            if (pw->sp_gauge < 180) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 90 && pw->sp_gauge + super_buff >= 90) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 180) {
                    pw->sp_gauge = 180;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(5):
            if (pw->sp_gauge < 210) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 70 && pw->sp_gauge + super_buff >= 70) {
                    pl_gauge_max_sd(pw);
                }
                if (pw->sp_gauge < 140 && pw->sp_gauge + super_buff >= 140) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 210) {
                    pw->sp_gauge = 210;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(-1):
            break;
        }
    } else {
        pw->sp_gauge = pw->sp_gauge + super_buff;
        if (pw->sp_gauge < 0) {
            pw->sp_gauge = 0;
        }
        if (super_buff && Sys->super_type[pw->pl_id]) {
            pw->super_rcv_time = 120;
        }
    }
}

/* The super gauge rises by super_buff up to the gauge type's full, with the sound at each level it reaches, or
   falls by it to empty. Nothing changes once the round is decided or in a custom combo. */
void super_add(PLW *pw, short super_buff)
{
    PLW *em = pw->vs_player;

    if (Sys->time_over_flag) {
        return;
    }
    if (pw->win_flag) {
        return;
    }
    if (pw->pl_dead_vc) {
        return;
    }
    if (em->pl_dead_vc) {
        return;
    }
    if (pw->oricom_flag) {
        return;
    }
    if (Sys->here_busy_flag) {
        return;
    }
    if (super_buff > 0) {
        switch (GAUGE(pw->gauge_type)) {
        case GAUGE(0):
            if (pw->sp_gauge < 115) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 115) {
                    pw->sp_gauge = 115;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(1):
            if (pw->oricom_flag) {
                break;
            }
            if (pw->sp_gauge < 170) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 85 && pw->sp_gauge + super_buff >= 85) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 170) {
                    pw->sp_gauge = 170;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(2):
            if (pw->sp_gauge < 200) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 100 && pw->sp_gauge + super_buff >= 100) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 200) {
                    pw->sp_gauge = 200;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(3):
            if (pw->sp_gauge < 240) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 80 && pw->sp_gauge + super_buff >= 80) {
                    pl_gauge_max_sd(pw);
                }
                if (pw->sp_gauge < 160 && pw->sp_gauge + super_buff >= 160) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 240) {
                    pw->sp_gauge = 240;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(4):
            if (pw->sp_gauge < 180) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 90 && pw->sp_gauge + super_buff >= 90) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 180) {
                    pw->sp_gauge = 180;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(5):
            if (pw->sp_gauge < 210) {
                if (super_buff == 0) {
                    super_buff = 1;
                }
                if (pw->sp_gauge < 70 && pw->sp_gauge + super_buff >= 70) {
                    pl_gauge_max_sd(pw);
                }
                if (pw->sp_gauge < 140 && pw->sp_gauge + super_buff >= 140) {
                    pl_gauge_max_sd(pw);
                }
                pw->sp_gauge = pw->sp_gauge + super_buff;
                if (pw->sp_gauge >= 210) {
                    pw->sp_gauge = 210;
                    pl_gauge_max_sd(pw);
                }
            }
            break;
        case GAUGE(-1):
            break;
        }
    } else {
        pw->sp_gauge = pw->sp_gauge + super_buff;
        if (pw->sp_gauge < 0) {
            pw->sp_gauge = 0;
        }
        if (super_buff && Sys->super_type[pw->pl_id]) {
            pw->super_rcv_time = 120;
        }
    }
}

/* The fighters' push boxes: the one with pl_oshi_prio, or the one against a wall facing out, pushes first. */
void oshi_move(void)
{
    player_work[0].pl_oshi_flag = 0;
    player_work[1].pl_oshi_flag = 0;
    if (player_work[0].pl_oshi_prio || player_work[1].pl_oshi_prio) {
        if (player_work[0].pl_oshi_prio) {
            oshi_check(&player_work[1], &player_work[0]);
        } else {
            oshi_check(&player_work[0], &player_work[1]);
        }
        player_work[0].pl_oshi_prio = 0;
        player_work[1].pl_oshi_prio = 0;
    } else if (player_work[0].pl_kabe_flag != 0) {
        if (player_work[0].pl_kabe_flag == 1) {
            if (player_work[0].chr_dir == 1) {
                oshi_check(&player_work[1], &player_work[0]);
            } else {
                oshi_check(&player_work[0], &player_work[1]);
            }
        } else if (player_work[0].chr_dir == 0) {
            oshi_check(&player_work[1], &player_work[0]);
        } else {
            oshi_check(&player_work[0], &player_work[1]);
        }
    } else if (player_work[1].pl_kabe_flag != 0) {
        if (player_work[1].pl_kabe_flag == 1) {
            if (player_work[1].chr_dir == 1) {
                oshi_check(&player_work[1], &player_work[0]);
            } else {
                oshi_check(&player_work[0], &player_work[1]);
            }
        } else if (player_work[1].chr_dir == 0) {
            oshi_check(&player_work[1], &player_work[0]);
        } else {
            oshi_check(&player_work[0], &player_work[1]);
        }
    } else {
        oshi_check(&player_work[0], &player_work[1]);
    }
}

/* Each shot against each shot of the other side. */
void pshl_pshl_check(void)
{
    HITW *work1;
    HITW *work2;

    for (work1 = Hitck_chain_top[0]; work1; work1 = work1->work_next) {
        if (work1->in_screen == 0) {
            continue;
        }
        for (work2 = Hitck_chain_top[0]; work2; work2 = work2->work_next) {
            if (work2->in_screen && work1 != work2 && work1->atari_flag != work2->atari_flag
                && (work1->muteki_flag == 0 || work2->muteki_flag == 0) && work1->be_flag == 1 && work2->be_flag == 1
                && work1->routine_0 == 1 && work2->routine_0 == 1 && work1->pat_tbl_ptr->head != 0
                && work2->pat_tbl_ptr->head != 0
                && hit_range_ck2(work1, work2, &work1->head_tbl_ptr[work1->pat_tbl_ptr->head],
                                 &work2->head_tbl_ptr[work2->pat_tbl_ptr->head])
                       == 1) {
                pshl_vs_sub(work1, work2);
            }
        }
    }
}

/* Two shots meet: one with a negative ros_ref_ok or uri_ref_ok turns back the other when the other's is 1,
   else both are spent. */
void pshl_vs_sub(HITW *work1, HITW *work2)
{
    if (work1->ros_ref_ok >= 0 && work2->ros_ref_ok >= 0 && work1->uri_ref_ok >= 0 && work2->uri_ref_ok >= 0) {
        pshl_clash(work1, work2);
    } else if (work1->ros_ref_ok < 0 && work2->ros_ref_ok < 0) {
        pshl_clash(work1, work2);
    } else if (work1->uri_ref_ok < 0 && work2->uri_ref_ok < 0) {
        pshl_clash(work1, work2);
    } else if ((work1->ros_ref_ok < 0 && work2->uri_ref_ok < 0) || (work1->uri_ref_ok < 0 && work2->ros_ref_ok < 0)) {
        pshl_clash(work1, work2);
    } else if (work1->ros_ref_ok < 0) {
        if (work2->ros_ref_ok == 1) {
            pshl_ros_reflect(work1, work2);
        } else {
            pshl_clash(work1, work2);
        }
    } else if (work2->ros_ref_ok < 0) {
        if (work1->ros_ref_ok == 1) {
            pshl_ros_reflect(work2, work1);
        } else {
            pshl_clash(work1, work2);
        }
    } else if (work1->uri_ref_ok < 0) {
        if (work2->uri_ref_ok == 1) {
            pshl_uri_reflect(work1, work2);
        } else {
            pshl_clash(work1, work2);
        }
    } else if (work2->uri_ref_ok < 0) {
        if (work1->uri_ref_ok == 1) {
            pshl_uri_reflect(work2, work1);
        } else {
            pshl_clash(work1, work2);
        }
    }
}

/* work1 reflects work2: work2 flies back faster as its fighter's shot. */
static void pshl_ros_reflect(HITW *work1, HITW *work2)
{
    PLW *pw1 = (PLW *)work1->master_add;
    PLW *pw2 = pw1->vs_player;

    if (work1->ros_ref_ok == -1) {
        super_add(pw1, 25);
        pshl_damage(work1);
        pshl_damage(work2);
        pl_setoff_sd(work1);
        pls13_reflect_set(pw1, work2, 1);
        return;
    }
    pw1->pl_shl_cnt++;
    pw1->atemi_req = -1;
    pw2->pl_shl_cnt--;
    pw1->pl_shl_adrs = work2;
    if (pw2->pl_shl_adrs == work2) {
        pw2->pl_shl_adrs = 0;
    }
    work2->be_flag = 1;
    work2->routine_0 = 1;
    work2->routine_1 = 0;
    work2->routine_2 = 0;
    work2->routine_3 = 0;
    if (work1->ros_ref_ok == -2) {
        if (work2->rate_x == 0) {
            work2->rate_x = 0x48000;
            work2->rate_gx = 0;
            if (pw1->chr_dir == 0) {
                work2->rate_x = -work2->rate_x;
            }
        } else {
            work2->rate_x = -(work2->rate_x * 15 / 10);
            work2->rate_gx = -work2->rate_gx;
        }
        work2->rate_y = 0;
        work2->rate_gy = 0;
    } else {
        if (work2->rate_x == 0) {
            work2->rate_x = 0x48000;
            if (pw1->chr_dir == 0) {
                work2->rate_x = -work2->rate_x;
            }
        } else {
            work2->rate_x = -(work2->rate_x * 15 / 10);
        }
        work2->rate_gx = 0;
        work2->rate_y = 0x20000;
        work2->rate_gy = 0;
    }
    work2->atari_flag = work1->atari_flag;
    work2->chr_dir ^= 1;
    work2->reflect_flag ^= 1;
    work2->oricom_flag = work1->oricom_flag;
    pl_setoff_sd(work1);
    pshl_damage(work1);
    pls13_reflect_set(pw1, work2, 0);
}

/* work1 turns work2 back: work2 becomes its fighter's shot. */
static void pshl_uri_reflect(HITW *work1, HITW *work2)
{
    PLW *pw1 = (PLW *)work1->master_add;
    PLW *pw2 = pw1->vs_player;

    pw1->pl_shl_cnt++;
    pw1->atemi_req = -1;
    pw2->pl_shl_cnt--;
    pw1->pl_shl_adrs = work2;
    if (pw2->pl_shl_adrs == work2) {
        pw2->pl_shl_adrs = 0;
    }
    work2->be_flag = 1;
    work2->routine_0 = 1;
    work2->routine_1 = 0;
    work2->routine_2 = 0;
    work2->routine_3 = 0;
    if (work2->rate_x == 0) {
        work2->rate_x = 0x48000;
        work2->rate_gx = 0;
        if (pw1->chr_dir == 0) {
            work2->rate_x = -work2->rate_x;
        }
    } else {
        work2->rate_x = -work2->rate_x;
        work2->rate_gx = -work2->rate_gx;
    }
    work2->atari_flag = work1->atari_flag;
    work2->chr_dir ^= 1;
    work2->reflect_flag ^= 1;
    work2->oricom_flag = work1->oricom_flag;
    pl_setoff_sd(work1);
    pshl_damage(work1);
}

/* A shot has hit: it ends after its last hit. */
static void pshl_damage(HITW *work)
{
    work->be_flag++;
    if (work->shell_no_death == 0) {
        work->routine_0 = 1;
        work->routine_1 = 1;
        work->routine_2 = 0;
        work->routine_3 = 0;
        work->hit_flag = -2;
        if (--work->damage_new < 0 || work->fire_hadou_flag) {
            work->damage_new = -1;
            work->routine_0 = 2;
            work->routine_1 = 0;
            work->fire_hadou_flag = 0;
        }
    } else {
        work->hit_flag = -3;
        work->no_hit_flag = 1;
    }
}

/* Each shot against the fighter on the other side. */
void pshl_pl_check(void)
{
    HITW *work;
    PLW *em;

    for (work = Hitck_chain_top[0]; work; work = work->work_next) {
        if (work->in_screen && work->be_flag == 1 && work->no_hit_flag == 0 && work->routine_0 == 1) {
            em = work->atari_flag != 0 ? &player_work[0] : &player_work[1];
            if (em->atari_flag != work->atari_flag && pl_hit_ok_ck(em) == 1 && work->code_ptr->atck_hit) {
                work->atari_ok_bit = 0;
                pl_ck_sub((PLW *)work, em);
                if (work->atari_ok_bit) {
                    pshl_pl_hit(work, em);
                }
            }
        }
    }
}

/* A shot work has hit the fighter em: it counts the hit, and ends after its last. */
void pshl_pl_hit(HITW *work, PLW *em)
{
    dm_data_set((PLW *)work, em);
    finish_checker((PLW *)work, em);
    work->be_flag++;
    if (work->shell_no_death == 0) {
        work->routine_0 = 1;
        work->routine_1 = 1;
        work->routine_2 = 0;
        work->routine_3 = 0;
        if (--work->damage_new < 0) {
            work->routine_0 = 2;
            work->routine_1 = 0;
        }
    } else {
        if (em->guard_buff == 0) {
            if (em->pl_blk_flag == 1) {
                work->hit_flag = -2;
            } else if (em->pl_blk_flag == -1) {
                work->hit_flag = -1;
            } else {
                work->hit_flag = 1;
            }
        } else {
            work->hit_flag = -1;
        }
        work->no_hit_flag = 1;
    }
}

/* pw2 pushed out by len, away from the wall pw1 is against */
static inline void kabe_oshi_set(PLW *pw1, PLW *pw2, short len)
{
    if (pw1->pl_kabe_flag == 1) {
        pw2->disp_pos.xx.w.h += len;
    } else {
        pw2->disp_pos.xx.w.h -= len;
    }
}

/* both pushed out by half of len each, pw1 to the left unless dir says pw2 is on its left */
static inline void oshi_set(PLW *pw1, PLW *pw2, short len, unsigned char dir)
{
    short move1;
    short move2;

    len = len / 2;
    move2 = len;
    move1 = -move2;
    if (dir == 1 && pw1->disp_pos.xx.w.h >= pw2->disp_pos.xx.w.h) {
        move2 = -move2;
        move1 = -move1;
    }
    pw1->disp_pos.xx.w.h += move1;
    pw2->disp_pos.xx.w.h += move2;
}

/* The two fighters' push boxes keep them apart: a fighter against a wall pushes only the other. */
void oshi_check(PLW *pw1, PLW *pw2)
{
    short range_dx1;
    short range_dx2;
    short range_dy2;
    unsigned char neg_flag;
    unsigned char hit1 = pw1->pat_tbl_ptr->oshi;
    unsigned char hit2 = pw2->pat_tbl_ptr->oshi;
    HIT_RANGE range1 = pw1->oshi_tbl_ptr[hit1];
    HIT_RANGE range2 = pw2->oshi_tbl_ptr[hit2];

    if (hit1 == 0) {
        return;
    }
    if (hit2 == 0) {
        return;
    }
    if (pw1->catch_flag || pw2->catch_flag) {
        return;
    }
    if ((pw1->routine_0 == 1 && pw1->routine_1 == 2 && pw1->routine_2 == 3)
        || (pw2->routine_0 == 1 && pw2->routine_1 == 2 && pw2->routine_2 == 3)) {
        return;
    }
    range_dx1 = pw1->disp_pos.yy.w.h + range1.atari_dy;
    range_dy2 = pw2->disp_pos.yy.w.h + range2.atari_dy;
    range_dy2 -= range_dx1;
    if (range_dy2 < 0) {
        range_dy2 = -range_dy2;
    }
    range_dx2 = range1.atari_ly + range2.atari_ly;
    range_dy2 = range_dy2 - range_dx2;
    if (range_dy2 >= 0) {
        return;
    }
    range_dx1 = range1.atari_dx;
    if (pw1->chr_dir) {
        range_dx1 = -range_dx1;
    }
    range_dx1 += pw1->disp_pos.xx.w.h;
    range_dx2 = range2.atari_dx;
    if (pw2->chr_dir) {
        range_dx2 = -range_dx2;
    }
    range_dx2 += pw2->disp_pos.xx.w.h;
    range_dx2 -= range_dx1;
    if (range_dx2 < 0) {
        range_dx2 = -range_dx2;
        neg_flag = 1;
    } else {
        neg_flag = 0;
    }
    range_dy2 = range1.atari_lx + range2.atari_lx;
    range_dx2 -= range_dy2;
    if (range_dx2 > 0) {
        return;
    }
    pw1->pl_oshi_flag = 1;
    pw2->pl_oshi_flag = 1;
    range_dx2 = -range_dx2;
    if (pw1->pl_kabe_flag != 0) {
        if (pw2->pl_kabe_flag == 0) {
            kabe_oshi_set(pw1, pw2, range_dx2);
        } else {
            kabe_oshi_set(pw2, pw1, range_dx2);
        }
    } else if (pw2->pl_kabe_flag != 0) {
        kabe_oshi_set(pw2, pw1, range_dx2);
    } else {
        oshi_set(pw1, pw2, range_dx2, neg_flag);
    }
}

/* at_pw's attack atck meets ck_pw's box range; where they meet is kept in ck_pw's hit_mark */
int hit_range_ck(PLW *at_pw, PLW *ck_pw, ATCK_TBL *atck, HIT_RANGE *range)
{
    short d0 = atck->atari_dx;
    short d1;

    if (at_pw->chr_dir) {
        d0 = -d0;
    }
    d1 = range->atari_dx;
    if (ck_pw->chr_dir) {
        d1 = -d1;
    }
    d0 = d0 + at_pw->disp_pos.xx.w.h;
    d1 = d1 + ck_pw->disp_pos.xx.w.h;
    ck_pw->hit_mark_x0 = d0;
    ck_pw->hit_mark_x1 = d1;
    d1 = d1 - d0;
    if (d1 < 0) {
        d1 = -d1;
    }
    if ((unsigned short)(atck->atari_lx + range->atari_lx) >= (unsigned short)d1) {
        d0 = atck->atari_dy + at_pw->disp_pos.yy.w.h;
        d1 = range->atari_dy + ck_pw->disp_pos.yy.w.h;
        ck_pw->hit_mark_y0 = d0;
        ck_pw->hit_mark_y1 = d1;
        d1 = d1 - d0;
        if (d1 < 0) {
            d1 = -d1;
        }
        if ((unsigned short)(atck->atari_ly + range->atari_ly) >= (unsigned short)d1) {
            return 1;
        }
    }
    return 0;
}

/* range1 of work1 meets range2 of work2 */
int hit_range_ck2(HITW *work1, HITW *work2, HIT_RANGE *range1, HIT_RANGE *range2)
{
    short d0 = range1->atari_dx;
    short d1;

    if (work1->chr_dir) {
        d0 = -d0;
    }
    d1 = range2->atari_dx;
    if (work2->chr_dir) {
        d1 = -d1;
    }
    d0 = d0 + work1->disp_pos.xx.w.h;
    d1 = d1 + work2->disp_pos.xx.w.h;
    d1 = d1 - d0;
    if (d1 < 0) {
        d1 = -d1;
    }
    if ((unsigned short)(range1->atari_lx + range2->atari_lx >= (unsigned short)d1)) {
        d0 = range1->atari_dy + work1->disp_pos.yy.w.h;
        d1 = range2->atari_dy + work2->disp_pos.yy.w.h;
        d1 = d1 - d0;
        if (d1 < 0) {
            d1 = -d1;
        }
        if ((unsigned short)(range1->atari_ly + range2->atari_ly >= (unsigned short)d1)) {
            return 1;
        }
    }
    return 0;
}
