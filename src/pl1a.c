/* Alex: his throws, special moves and super combos, normal and jumping attacks, entrance and win pose. Each
   move is a run of steps picked by routine_3 from a table. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "camera.h"
#include "check.h"
#include "eft.h"
#include "set.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "pl1a.h"

static void pl1a_win0(PLW *pw);
static void pl1a_win1(PLW *pw);
static void pl1a_win2(PLW *pw);
static void pl1a_win3(PLW *pw);
static void pl1a_appear0(PLW *pw);
static void pl1a_appear1(PLW *pw);
static void pl1a_nml_p00(PLW *pw);
static void pl1a_nml_p02(PLW *pw);
static void pl1a_nml_k00(PLW *pw);
static void pl1a_sit_p00(PLW *pw);
static void pl1a_sit_p02(PLW *pw);
static void pl1a_sit_k00(PLW *pw);
static void pl1a_sit_k02(PLW *pw);
static void pl1a_jatck00(PLW *pw);
static void pl1a_jatck01(PLW *pw);
static void pl1a_jatck02(PLW *pw);
static void pl1a_sp0(PLW *pw);
static void pl1a_sp00(PLW *pw);
static void pl1a_sp01(PLW *pw);
static void pl1a_sp02(PLW *pw);
static void pl1a_sp03(PLW *pw);
static void pl1a_sp1(PLW *pw);
static void pl1a_sp10(PLW *pw);
static void pl1a_sp11(PLW *pw);
static void pl1a_sp12(PLW *pw);
static void pl1a_sp13(PLW *pw);
static void pl1a_sp2(PLW *pw);
static void pl1a_sp20(PLW *pw);
static void pl1a_sp3(PLW *pw);
static void pl1a_sp30(PLW *pw);
static void pl1a_sp31(PLW *pw);
static void pl1a_sp32(PLW *pw);
static void pl1a_sp33(PLW *pw);
static void pl1a_sp4(PLW *pw);
static void pl1a_sp40(PLW *pw);
static void pl1a_sp41(PLW *pw);
static void pl1a_sp42(PLW *pw);
static void pl1a_sp43(PLW *pw);
static void pl1a_sp44(PLW *pw);
static void pl1a_sp45(PLW *pw);
static void pl1a_sp46(PLW *pw);
static void pl1a_sp5(PLW *pw);
static void pl1a_sp50(PLW *pw);
static void pl1a_sp51(PLW *pw);
static void pl1a_sp52(PLW *pw);
static void pl1a_sp53(PLW *pw);
static void pl1a_sp54(PLW *pw);
static void pl1a_sp55(PLW *pw);
static void pl1a_sp56(PLW *pw);
static void pl1a_sp6(PLW *pw);
static void pl1a_sp60(PLW *pw);
static void pl1a_sp61(PLW *pw);
static void pl1a_sp62(PLW *pw);
static void pl1a_sp63(PLW *pw);
static void pl1a_sp64(PLW *pw);
static void pl1a_sp65(PLW *pw);
static void pl1a_sp66(PLW *pw);
static void pl1a_sp67(PLW *pw);
static void pl1a_sp68(PLW *pw);
static void pl1a_sp69(PLW *pw);
static void pl1a_sp6a(PLW *pw);
static void pl1a_sp7(PLW *pw);
static void pl1a_sp70(PLW *pw);
static void pl1a_sp71(PLW *pw);
static void pl1a_sp72(PLW *pw);
static void pl1a_sp73(PLW *pw);
static void pl1a_sp74(PLW *pw);
static void pl1a_sp75(PLW *pw);
static void pl1a_sp76(PLW *pw);
static void pl1a_sp8(PLW *pw);
static void pl1a_sp80(PLW *pw);
static void pl1a_sp81(PLW *pw);
static void pl1a_sp82(PLW *pw);
static void pl1a_sp83(PLW *pw);
static void pl1a_sp84(PLW *pw);
static void pl1a_sp85(PLW *pw);
static void pl1a_sp86(PLW *pw);
static void pl1a_nage0(PLW *pw);
static void pl1a_nage1(PLW *pw);
static void pl1a_nage2(PLW *pw);
static void pl1a_jnage0(PLW *pw);
static void pl1a_jnage1(PLW *pw);

void pl1a_init(void)
{
}

void pl1a_win(PLW *pw)
{
    static void (*pl1a_win_tbl[])(PLW *) = {
        pl1a_win0,
        pl1a_win1,
        pl1a_win2,
        pl1a_win3,
    };

    pl1a_win_tbl[pw->routine_3](pw);
}

static void pl1a_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl1a_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl1a_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl1a_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl1a_appear(PLW *pw)
{
    static void (*pl1a_appear_tbl[])(PLW *) = {
        pl1a_appear0,
        pl1a_appear1,
    };

    pl1a_appear_tbl[pw->routine_3](pw);
}

/* against himself the second player waits half a second */
static void pl1a_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 36);
}

static void pl1a_appear1(PLW *pw)
{
    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->pl_appear_end = 0;
        pl_char_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

void pl1a_atck(PLW *pw)
{
    static void (*pl1a_np_tbl[])(PLW *) = {
        pl1a_nml_p00,
        pl_atck_move,
        pl1a_nml_p02,
    };
    static void (*pl1a_nk_tbl[])(PLW *) = {
        pl1a_nml_k00,
        pl_atck_move,
    };
    static void (*pl1a_sp_tbl[])(PLW *) = {
        pl1a_sit_p00,
        pl_atck_move,
        pl1a_sit_p02,
    };
    static void (*pl1a_sk_tbl[])(PLW *) = {
        pl1a_sit_k00,
        pl_atck_move,
        pl1a_sit_k02,
    };
    static void (*pl1a_jatck_tbl[])(PLW *) = {
        pl1a_jatck00,
        pl1a_jatck01,
        pl1a_jatck02,
    };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl1a_np_tbl[pw->routine_3](pw);
        } else {
            pl1a_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl1a_sp_tbl[pw->routine_3](pw);
        } else {
            pl1a_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl1a_jatck_tbl[pw->routine_3](pw);
    }
}

static void pl1a_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 32) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 30;
        } else if (pw->em_target_dist < 46) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 31;
        } else if (pw->atck_lever & KEY_BACK) {
            pw->routine_3 = 2;
            pw->hit_flag = 0;
            chr_no = 32;
        } else if (pw->em_target_dist < 56) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* back + heavy punch: a hit turns into a throw unless the opponent is stunned or in the air, or in the demo */
static void pl1a_nml_p02(PLW *pw)
{
    PLW *em = pw->vs_player;
    int d0;

    if (pw->hit_flag == 1) {
        pw->hit_flag = 0;
        d0 = 0;
        if (em->pl_piyo_flag || em->jump_flag || Sys->game_demo_flag) {
            d0++;
        }
        if (d0 == 0) {
            ok_catch(pw);
            pl_nage_set(pw);
            if (pw->dir == 0) {
                pw->atck_status = 2;
                pl_char_set(pw, 2, 48);
            } else {
                pw->atck_status = 3;
                pw->timer1 = 7;
                pw->timer0 = 0;
                pl_char_set(pw, 2, 49);
            }
            return;
        }
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
    pw->dir = 0;
    if (pw->chr_dir == em->chr_dir) {
        pw->dir++;
    }
}

static void pl1a_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 48) {
            chr_no = 6;
        } else {
            chr_no = 7;
        }
        pw->sit_grd_req = 1;
        pl_atck_nml(pw, chr_no);
        return;
    case 1:
        if (pw->em_target_dist < 72) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->em_target_dist < 52) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl1a_sit_p00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 12);
        break;
    case 1:
        pl_atck_nml(pw, 13);
        break;
    case 2:
        pw->routine_3 = 2;
        pl_atck_nml(pw, 14);
        break;
    }
}

static void pl1a_sit_p02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
        return;
    }
    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        ef_jmp_set(pw);
    }
    if (pw->trans.chr01 == 2) {
        pw->trans.chr01 = 0;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl1a_sit_k00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pw->routine_3 = 2;
        pl_atck_nml(pw, 15);
        break;
    case 1:
        pl_atck_nml(pw, 16);
        break;
    case 2:
        pl_atck_nml(pw, 17);
        break;
    }
}

/* after a hit, crouching medium or heavy kick with the lever down chains again */
static void pl1a_sit_k02(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else if (pw->pl_enemy_flag == 0 && pw->hit_flag) {
        if (pw->chain_sw_buff) {
            lev = pw->chain_sw_buff;
            pw->chain_sw_buff = 0;
        } else {
            lev = pw->pl_sw_buff.on;
        }
        if ((lev & KEY_HK) && (pw->pl_sw_buff.new & KEY_DOWN)) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pl_atck_nml(pw, 36);
        } else if ((lev & KEY_MK) && (pw->pl_sw_buff.new & KEY_DOWN)) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pl_atck_nml(pw, 35);
        }
    }
}

static void pl1a_jatck00(PLW *pw)
{
    pw->routine_3++;
    pw->rate_y = -0x40000;
    if (pw->chr_dir) {
        pw->rate_x = 0x80000;
    } else {
        pw->rate_x = -0x80000;
    }
    pw->rate_gx = 0;
    pw->rate_gy = 0;
    pl1a_jatck01(pw);
}

#pragma auto_inline on
static void pl1a_jatck01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
    }
    if (pw->land_pos > pw->disp_pos.yy.w.h + 48) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 3, 34);
    }
}
#pragma auto_inline reset

static void pl1a_jatck02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pl_rate_add_x(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* down + heavy punch well above the ground is the diving chop (pl1a_jatck00 to 02) */
void pl1a_jatck_set(PLW *pw)
{
    if (pw->atck_level == 2 && pw->atck_kind == 0 && pw->dir != -1 && (pw->atck_lever & KEY_DOWN) &&
        pw->land_pos + 48 < pw->disp_pos.yy.w.h) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        pl_char_set(pw, 3, 33);
        return;
    }
    pw->routine_3 = 3;
    if (pw->dir == 0) {
        if (pw->atck_kind == 0) {
            switch (pw->atck_level) {
            case 0:
                pl_atck_nml(pw, 18);
                break;
            case 1:
                pl_atck_nml(pw, 19);
                break;
            case 2:
                pl_atck_nml(pw, 20);
                break;
            }
        } else {
            switch (pw->atck_level) {
            case 0:
                pl_atck_nml(pw, 21);
                break;
            case 1:
                pl_atck_nml(pw, 22);
                break;
            case 2:
                pl_atck_nml(pw, 23);
                break;
            }
        }
    } else if (pw->atck_kind == 0) {
        switch (pw->atck_level) {
        case 0:
            pl_atck_nml(pw, 24);
            break;
        case 1:
            pl_atck_nml(pw, 25);
            break;
        case 2:
            pl_atck_nml(pw, 26);
            break;
        }
    } else {
        switch (pw->atck_level) {
        case 0:
            pl_atck_nml(pw, 27);
            break;
        case 1:
            pl_atck_nml(pw, 28);
            break;
        case 2:
            pl_atck_nml(pw, 29);
            break;
        }
    }
}

/* the Hyper Bomb */
static inline int cmd_hyper_bomb_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (round1_p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Boomerang Raid */
static inline int cmd_boomerang_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Stun Gun Headbutt */
static inline int cmd_headbutt_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (cmd_214214p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Power Bomb */
static inline int cmd_power_bomb_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_63214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Slash Elbow; with two kicks and the gauge, the EX version */
static inline int cmd_slash_elbow_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (chg_46k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

/* the Air Stampede; with two kicks and the gauge, the EX version */
static inline int cmd_stampede_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (chg_28k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

/* the Flash Chop; with two punches and the gauge, the EX version */
static inline int cmd_flash_chop_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_236p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

/* the Air Knee Smash; with two kicks and the gauge, the EX version */
static inline int cmd_knee_smash_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_623k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

void pl1a_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_hyper_bomb_ck(pw)) {
            return;
        }
        if (cmd_boomerang_ck(pw)) {
            return;
        }
        if (cmd_headbutt_ck(pw)) {
            return;
        }
        if (cmd_power_bomb_ck(pw)) {
            return;
        }
        if (cmd_slash_elbow_ck(pw)) {
            return;
        }
        if (cmd_stampede_ck(pw)) {
            return;
        }
        if (cmd_flash_chop_ck(pw)) {
            return;
        }
        if (cmd_knee_smash_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
}

int em1a_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 2:
        pw->pl_atck_flag = 0;
        return 1;
    case 5:
        pw->pl_atck_flag = 0;
    case 0:
    case 1:
    case 3:
    case 4:
        pw->atck_level = Rnd() & 3;
        em_es_checker(pw);
        return 1;
    case 6:
    case 8:
        pw->pl_atck_flag = 0;
    case 7:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    }
    return 0;
}

void em1a_special(PLW *pw)
{
    pl1a_special(pw);
}

#pragma auto_inline on
void pl1a_special(PLW *pw)
{
    static void (*pl1a_sp_tbl[])(PLW *) = {
        pl1a_sp0,
        pl1a_sp1,
        pl1a_sp2,
        pl1a_sp3,
        pl1a_sp4,
        pl1a_sp5,
        pl1a_sp6,
        pl1a_sp7,
        pl1a_sp8,
    };

    pl1a_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

static void pl1a_sp0(PLW *pw)
{
    static void (*pl1a_sp0_tbl[])(PLW *) = {
        pl1a_sp00,
        pl1a_sp01,
        pl1a_sp02,
        pl1a_sp03,
    };

    pl1a_sp0_tbl[pw->routine_3](pw);
}

static void pl1a_sp00(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, 46, 56);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 4);
}

static void pl1a_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->hit_flag = 0;
        switch (pw->atck_level) {
        case 0:
            pw->super_cancel_disable = 1;
            pw->rate_x = 0x40000;
            break;
        case 1:
            pw->rate_x = 0x60000;
            break;
        case 2:
        case 3:
            pw->rate_x = 0x80000;
            break;
        }
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl1a_sp02(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
    }
}

static void pl1a_sp03(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp1(PLW *pw)
{
    static void (*pl1a_sp1_tbl[])(PLW *) = {
        pl1a_sp10,
        pl1a_sp11,
        pl1a_sp12,
        pl1a_sp13,
    };

    pl1a_sp1_tbl[pw->routine_3](pw);
}

static void pl1a_sp10(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, -26, 56);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 8);
}

static void pl1a_sp11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->hit_flag = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x60000;
            break;
        case 1:
            pw->rate_x = 0x90000;
            break;
        case 2:
        case 3:
            pw->rate_x = 0xC0000;
            break;
        }
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl1a_sp12(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
    }
}

static void pl1a_sp13(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp2(PLW *pw)
{
    static void (*pl1a_sp2_tbl[])(PLW *) = {
        pl1a_sp20,
        pl_suki_move,
    };

    pl1a_sp2_tbl[pw->routine_3](pw);
}

static void pl1a_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 3);
}

static void pl1a_sp3(PLW *pw)
{
    static void (*pl1a_sp3_tbl[])(PLW *) = {
        pl1a_sp30,
        pl1a_sp31,
        pl1a_sp32,
        pl1a_sp33,
    };

    pl1a_sp3_tbl[pw->routine_3](pw);
}

static void pl1a_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->super_cancel_disable = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, -22, 65);
    } else {
        if (pw->pl_enemy_flag) {
            if (pw->em_target_dist < 72) {
                pw->atck_level = 0;
            } else if (pw->em_target_dist < 136) {
                pw->atck_level = 1;
            } else {
                pw->atck_level = 2;
            }
        }
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 12);
}

static void pl1a_sp31(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x20000;
            break;
        case 1:
            pw->rate_x = 0x40000;
            break;
        case 2:
            pw->rate_x = 0x60000;
            break;
        case 3:
            pw->rate_x = (pw->em_target_dist << 16) / 32;
            break;
        }
        pw->rate_gx = 0;
        pw->rate_y = 0x66000;
        pw->rate_gy = -0x6600;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl1a_sp32(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        pw->pl_atck_flag = 0;
        ef_gr_hit_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 16);
    }
}

static void pl1a_sp33(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp4(PLW *pw)
{
    static void (*pl1a_sp4_tbl[])(PLW *) = {
        pl1a_sp40,
        pl1a_sp41,
        pl1a_sp42,
        pl1a_sp43,
        pl1a_sp44,
        pl1a_sp45,
        pl1a_sp46,
    };

    pl1a_sp4_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl1a_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->super_cancel_disable = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, -32, 45);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 20);
}

static void pl1a_sp41(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->hit_flag = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x20000;
            break;
        case 1:
            pw->rate_x = 0x40000;
            break;
        case 2:
        case 3:
            pw->rate_x = 0x60000;
            break;
        }
        pw->rate_gx = 0;
        pw->rate_y = 0x72000;
        pw->rate_gy = -0x7000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl1a_sp42(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->hit_flag == 1) {
        pw->routine_3 = 5;
        ok_catch(pw);
        pl_catch_sd(pw);
        pl_char_set(pw, 2, pw->atck_level + 24);
        CpSnd_pl_vo_Req(pw, 8);
    } else if (pw->rate_y <= 0) {
        pw->routine_3++;
        pw->trans.chr_cnt = 1;
        pl_char_move(pw);
    }
}

static void pl1a_sp43(PLW *pw)
{
    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        pw->pl_atck_flag = 0;
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 17);
    }
}

static void pl1a_sp44(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp45(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        cam_shake_set(0);
        ef_gr_hit_set(em, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 28);
    }
}

static void pl1a_sp46(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_out(pw, 48);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp5(PLW *pw)
{
    static void (*pl1a_sp5_tbl[])(PLW *) = {
        pl1a_sp50,
        pl1a_sp51,
        pl1a_sp52,
        pl1a_sp53,
        pl1a_sp54,
        pl1a_sp55,
        pl1a_sp56,
    };

    pl1a_sp5_tbl[pw->routine_3](pw);
    if (pw->trans.pl_free != 0) {
        if (pw->chr_dir != 0) {
            pw->disp_pos.xx.w.h -= pw->trans.pl_free;
        } else {
            pw->disp_pos.xx.w.h += pw->trans.pl_free;
        }
        pw->trans.pl_free = 0;
    }
    catch_hosei0(pw);
}

static void pl1a_sp50(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, pw->atck_level + 32);
}

static void pl1a_sp51(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->dir = 0;
        if (pw->chr_dir == em->chr_dir) {
            pw->dir++;
        }
        if (catch_check(pw, pw->atck_level + 51) == 1) {
            pw->routine_3 = 2;
            ok_catch(pw);
            super_add(pw, 8);
            pl_char_move(pw);
            pl_catch_sd(pw);
            if (pw->dir == 0) {
                pl_char_set(pw, 2, pw->atck_level + 36);
            } else {
                pw->routine_3 = 4;
                pl_char_set(pw, 2, pw->atck_level + 40);
            }
        }
    }
}

static void pl1a_sp52(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        switch (pw->atck_level) {
        case 0:
            pw->rate_y = 0x80000;
            break;
        case 1:
            pw->rate_y = 0xA0000;
            break;
        case 2:
        default:
            pw->rate_y = 0xC0000;
            break;
        }
        pw->rate_x = 0x40000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl1a_sp53(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
    }
    pl_char_move(pw);
}

static void pl1a_sp54(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_dm_calc(pw, pw->atck_level + 51);
        cam_shake_set(0);
        ef_gr_hit_set(em, 0, 0);
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        if (pw->dir == 0) {
            catch_out(pw, 86);
            pw->routine_3++;
            pw->jump_flag = 1;
            switch (pw->atck_level) {
            case 0:
                pw->rate_x = -0x38000;
                pw->rate_gx = 0;
                pw->rate_y = 0x60000;
                pw->rate_gy = -0x8000;
                break;
            case 1:
                pw->rate_x = -0x40000;
                pw->rate_gx = 0;
                pw->rate_y = 0x70000;
                pw->rate_gy = -0x8400;
                break;
            case 2:
                pw->rate_x = -0x48000;
                pw->rate_gx = 0;
                pw->rate_y = 0x80000;
                pw->rate_gy = -0x8800;
                break;
            }
            rate_x_dir(pw);
            pl_char_set(pw, 0, 20);
        } else {
            catch_out(pw, pw->atck_level + 55);
            ef_gr_hit_set(em, 0, 0);
        }
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp55(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 0, 17);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl1a_sp56(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp6(PLW *pw)
{
    static void (*pl1a_sp6_tbl[])(PLW *) = {
        pl1a_sp60,
        pl1a_sp61,
        pl1a_sp62,
        pl1a_sp63,
        pl1a_sp64,
        pl1a_sp65,
        pl1a_sp66,
        pl1a_sp67,
        pl1a_sp68,
        pl1a_sp69,
        pl1a_sp6a,
        pl1a_sp55,
        pl1a_sp56,
    };

    pw->routine_2 = 8;
    pl1a_sp6_tbl[pw->routine_3](pw);
    if (pw->trans.pl_free != 0) {
        if (pw->chr_dir != 0) {
            pw->disp_pos.xx.w.h -= pw->trans.pl_free;
        } else {
            pw->disp_pos.xx.w.h += pw->trans.pl_free;
        }
        pw->trans.pl_free = 0;
    }
    catch_hosei0(pw);
}

static void pl1a_sp60(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 44);
}

static void pl1a_sp61(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -40, 57);
    }
    pl_char_move(pw);
}

static void pl1a_sp62(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

static void pl1a_sp63(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pw->dir = 0;
        if (pw->chr_dir == em->chr_dir) {
            pw->dir++;
        }
        if (catch_check(pw, 59) == 1) {
            pw->routine_3++;
            ok_catch(pw);
            pl_char_move(pw);
            pl_catch_sd(pw);
            if (pw->dir == 0) {
                pl_char_set(pw, 2, 45);
            } else {
                pw->routine_3 = 9;
                pw->timer0 = 0;
                pl_char_set(pw, 2, 46);
            }
        }
    }
}

static void pl1a_sp64(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        cam_shake_set(0);
        ef_gr_hit_set(em, 0, 0);
        catch_dm_calc(pw, 60);
    }
    pl_char_move(pw);
}

static void pl1a_sp65(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        cam_shake_set(0);
        ef_gr_hit_set(em, 0, 0);
        catch_dm_calc(pw, 61);
    }
    pl_char_move(pw);
}

static void pl1a_sp66(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        pw->rate_y = 0xC0000;
        pw->rate_x = 0x40000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl1a_sp67(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
    }
    pl_char_move(pw);
}

static void pl1a_sp68(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_gr_hit_set(pw, 0, 0);
        catch_dm_calc(pw, 62);
        cam_shake_set(1);
        ef_sp_gr_hit_set(em, 0, 0);
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        catch_out(pw, 59);
        pw->routine_3 = 11;
        pw->jump_flag = 1;
        pw->rate_x = -0x48000;
        pw->rate_gx = 0;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x8800;
        rate_x_dir(pw);
        pl_char_set(pw, 0, 20);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp69(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (pw->timer0 == 4) {
            pw->routine_3++;
            catch_out(pw, 67);
            CpSnd_pl_vo_Req(pw, 26);
            cam_shake_set(1);
            ef_sp_gr_hit_set(em, 0, 0);
            pl_char_set(pw, 2, 47);
        } else {
            cam_shake_set(0);
            ef_gr_hit_set(em, 0, 0);
            catch_dm_calc(pw, pw->timer0 + 63);
            CpSnd_pl_vo_Req(pw, 11);
            pw->timer0++;
        }
    }
    pl_char_move(pw);
}

static void pl1a_sp6a(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp7(PLW *pw)
{
    static void (*pl1a_sp7_tbl[])(PLW *) = {
        pl1a_sp70,
        pl1a_sp71,
        pl1a_sp72,
        pl1a_sp73,
        pl1a_sp74,
        pl1a_sp75,
        pl1a_sp76,
        pl1a_sp55,
        pl1a_sp56,
    };

    pw->routine_2 = 8;
    pl1a_sp7_tbl[pw->routine_3](pw);
    if (pw->trans.pl_free != 0) {
        if (pw->chr_dir != 0) {
            pw->disp_pos.xx.w.h -= pw->trans.pl_free;
        } else {
            pw->disp_pos.xx.w.h += pw->trans.pl_free;
        }
        pw->trans.pl_free = 0;
    }
    catch_hosei0(pw);
}

static void pl1a_sp70(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 51);
}

static void pl1a_sp71(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -40, 57);
    }
    pl_char_move(pw);
}

static void pl1a_sp72(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->rate_y = 0;
        pw->rate_x = 0x30000;
        pw->rate_gx = 0;
        pw->rate_gy = 0;
        rate_x_dir(pw);
    }
}

static void pl1a_sp73(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->rate_x = 0;
        pw->rate_gx = 0;
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pw->dir = 0;
        if (pw->chr_dir == em->chr_dir) {
            pw->dir++;
        }
        if (dm_catch_check(pw, 59) == 1) {
            pw->routine_3++;
            ok_catch(pw);
            pw->jump_flag = 1;
            pl_char_move(pw);
            pl_catch_sd(pw);
            CpSnd_pl_vo_Req(pw, 10);
            if (pw->dir == 0) {
                pl_char_set(pw, 2, 52);
            } else {
                pw->routine_3 = 6;
                pw->timer0 = 0;
                pl_char_set(pw, 2, 53);
            }
        }
    }
}

static void pl1a_sp74(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_y = 0xC0000;
        pw->rate_x = 0x40000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl1a_sp75(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
    }
    pl_char_move(pw);
}

static void pl1a_sp76(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_dm_calc(pw, 76);
        cam_shake_set(1);
        ef_sp_gr_hit_set(em, 0, 0);
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        if (pw->dir == 0) {
            catch_out(pw, 87);
            pw->routine_3 = 7;
            pw->jump_flag = 1;
            switch (pw->atck_level) {
            case 0:
                pw->rate_x = -0x38000;
                pw->rate_gx = 0;
                pw->rate_y = 0x60000;
                pw->rate_gy = -0x8000;
                break;
            case 1:
                pw->rate_x = -0x40000;
                pw->rate_gx = 0;
                pw->rate_y = 0x70000;
                pw->rate_gy = -0x8400;
                break;
            case 2:
                pw->rate_x = -0x48000;
                pw->rate_gx = 0;
                pw->rate_y = 0x80000;
                pw->rate_gy = -0x8800;
                break;
            }
            rate_x_dir(pw);
            pl_char_set(pw, 0, 20);
        } else {
            catch_out(pw, 77);
            cam_shake_set(1);
            ef_sp_gr_hit_set(em, 0, 0);
        }
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp8(PLW *pw)
{
    static void (*pl1a_sp8_tbl[])(PLW *) = {
        pl1a_sp80,
        pl1a_sp81,
        pl1a_sp82,
        pl1a_sp83,
        pl1a_sp84,
        pl1a_sp85,
        pl1a_sp86,
    };

    pw->routine_2 = 8;
    pl1a_sp8_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl1a_sp80(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    if (pw->pl_enemy_flag) {
        if (pw->em_target_dist < 88) {
            pw->atck_level = 0;
        } else if (pw->em_target_dist < 168) {
            pw->atck_level = 1;
        } else {
            pw->atck_level = 2;
        }
    }
    pl_char_set(pw, 2, 54);
}

static void pl1a_sp81(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -40, 57);
    }
    pl_char_move(pw);
}

static void pl1a_sp82(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

static void pl1a_sp83(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x20000;
            break;
        case 1:
            pw->rate_x = 0x50000;
            break;
        case 2:
            pw->rate_x = 0x80000;
            break;
        }
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x6000;
        rate_x_dir(pw);
    }
}

static void pl1a_sp84(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->trans.chr01 && catch_check(pw, 78) == 1) {
        pw->routine_3 = 6;
        ok_catch(pw);
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        em->jump_flag = 0;
        pl_catch_sd(pw);
        pl_char_set(pw, 2, 56);
    } else if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        pw->pl_atck_flag = 0;
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 55);
    }
}

static void pl1a_sp85(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_sp86(PLW *pw)
{
    pl_char_move(pw);
    switch (pw->trans.chr01) {
    default:
        ef_psp_hit_set(pw, -66, 69);
        catch_dm_calc(pw, pw->trans.chr01);
        break;
    case -1:
        pw->routine_3 = 5;
        catch_out(pw, 82);
        break;
    case 0:
        break;
    }
    pw->trans.chr01 = 0;
}

void pl1a_nage(PLW *pw)
{
    static void (*pl1a_nage_tbl[])(PLW *) = {
        pl1a_nage0,
        pl1a_nage1,
        pl1a_nage2,
    };
    static void (*pl1a_jnage_tbl[])(PLW *) = {
        pl1a_jnage0,
        pl1a_jnage1,
    };
    static void (*pl1a_lev4_nage0_tbl[])(PLW *) = {
        pl1a_lev4_nage00,
        pl1a_lev4_nage01,
        pl1a_lev4_nage02,
    };
    static void (*pl1a_lev4_nage1_tbl[])(PLW *) = {
        pl1a_lev4_nage10,
        pl1a_lev4_nage11,
    };

    switch (pw->atck_status) {
    case 0:
        pl1a_nage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
        break;
    case 1:
        pl1a_jnage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
        break;
    case 2:
        pl1a_lev4_nage0_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
        break;
    case 3:
        pl1a_lev4_nage1_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
        break;
    }
}

static void pl1a_nage0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir ^= 1;
    pl_char_set(pw, 2, 2);
}

static void pl1a_nage1(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 21);
        ef_gr_hit_set(em, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

static void pl1a_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl1a_lev4_nage00(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 48);
}

void pl1a_lev4_nage01(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        ef_phit_set(pw, -46, 70);
        catch_out(pw, 68);
        land_pos_set(em);
    } else {
        pl_char_move(pw);
    }
}

void pl1a_lev4_nage02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl1a_lev4_nage10(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -19, 87);
        if (pw->timer0 == 0) {
            pw->timer0 = 1;
            catch_dm_calc3(pw, 69);
        } else {
            catch_dm_calc3(pw, 70);
        }
        pw->timer1--;
        if (em->damage_new <= 0 || pw->timer1 == 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 50);
        }
    }
}

void pl1a_lev4_nage11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_out(pw, 71);
        ef_phit_set(pw, -19, 87);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

static void pl1a_jnage0(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 4);
    }
    pl_char_move(pw);
}

static void pl1a_jnage1(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
