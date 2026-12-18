/* Hauzer: win pose, entrance, normal and jumping attacks, special moves and super combos, and throw. Each move
   is a run of steps picked by routine_3 from a table. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "camera.h"
#include "check.h"
#include "eft.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "set.h"
#include "pl10.h"
#include "pshl10.h"
#include "efct16.h"

static void pl10_win0(PLW *pw);
static void pl10_win1(PLW *pw);
static void pl10_win2(PLW *pw);
static void pl10_win3(PLW *pw);
static void pl10_appear0(PLW *pw);
static void pl10_appear1(PLW *pw);
static void pl10_nml_p00(PLW *pw);
static void pl10_nml_p02(PLW *pw);
static void pl10_nml_k00(PLW *pw);
static void pl10_sit_p00(PLW *pw);
static void pl10_sit_k00(PLW *pw);
static void pl10_jatck00(PLW *pw);
static int com_sp1(PLW *pw);
static int com_sp3(PLW *pw);
static int com_sp0(PLW *pw);
static int com_sp2(PLW *pw);
static int com_sp6(PLW *pw);
static int com_sp5(PLW *pw);
static int com_provoke(PLW *pw);
static int cmd_gc10_ck(PLW *pw);
static int com_u_guard(PLW *pw);
static void pl10_sp0(PLW *pw);
static void pl10_sp00(PLW *pw);
static void pl10_sp01(PLW *pw);
static void pl10_sp1(PLW *pw);
static void pl10_sp10(PLW *pw);
static void pl10_sp11(PLW *pw);
static void pl10_sp12(PLW *pw);
static void pl10_sp13(PLW *pw);
static void pl10_sp14(PLW *pw);
static void pl10_sp2(PLW *pw);
static void pl10_sp20(PLW *pw);
static void pl10_sp21(PLW *pw);
static void pl10_sp22(PLW *pw);
static void pl10_sp23(PLW *pw);
static void pl10_sp3(PLW *pw);
static void pl10_sp30(PLW *pw);
static void pl10_sp31(PLW *pw);
static void pl10_sp32(PLW *pw);
static void pl10_sp33(PLW *pw);
static void pl10_sp34(PLW *pw);
static void pl10_sp35(PLW *pw);
static void pl10_sp36(PLW *pw);
static void pl10_sp37(PLW *pw);
static void pl10_sp38(PLW *pw);
static void pl10_sp39(PLW *pw);
static void pl10_sp3a(PLW *pw);
static void pl10_sp3b(PLW *pw);
static void pl10_sp4(PLW *pw);
static void pl10_sp40(PLW *pw);
static void pl10_sp5(PLW *pw);
static void pl10_sp50(PLW *pw);
static void pl10_sp51(PLW *pw);
static void pl10_sp52(PLW *pw);
static void pl10_sp53(PLW *pw);
static void pl10_sp54(PLW *pw);
static void pl10_sp55(PLW *pw);
static void pl10_sp6(PLW *pw);
static void pl10_sp60(PLW *pw);
static void pl10_sp61(PLW *pw);
static void pl10_sp62(PLW *pw);
static void pl10_sp63(PLW *pw);
static void pl10_sp64(PLW *pw);
static void pl10_sp65(PLW *pw);
static void pl10_sp7(PLW *pw);
static void pl10_sp70(PLW *pw);
static void pl10_sp71(PLW *pw);
static void pl10_nage0(PLW *pw);
static void pl10_nage1(PLW *pw);
static void pl10_nage2(PLW *pw);

void pl10_init(PLW *pw)
{
    efct10_set(pw);
}

/* The win pose */

void pl10_win(PLW *pw)
{
    static void (*pl10_win_tbl[4])(PLW *) = { pl10_win0, pl10_win1, pl10_win2, pl10_win3 };

    pl10_win_tbl[pw->routine_3](pw);
}

static void pl10_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl10_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl10_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl10_win3(PLW *pw)
{
    score_wait_wait(pw);
}

/* The entrance */

void pl10_appear(PLW *pw)
{
    static void (*pl10_appear_tbl[2])(PLW *) = { pl10_appear0, pl10_appear1 };

    pl10_appear_tbl[pw->routine_3](pw);
}

static void pl10_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 36);
}

static void pl10_appear1(PLW *pw)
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

/* The normal attacks */

void pl10_atck(PLW *pw)
{
    static void (*pl10_np_tbl[3])(PLW *) = { pl10_nml_p00, pl_atck_move, pl10_nml_p02 };
    static void (*pl10_nk_tbl[2])(PLW *) = { pl10_nml_k00, pl_atck_move };
    static void (*pl10_sp_tbl[2])(PLW *) = { pl10_sit_p00, pl_atck_move };
    static void (*pl10_sk_tbl[2])(PLW *) = { pl10_sit_k00, pl_atck_move };
    static void (*pl10_jatck_tbl[1])(PLW *) = { pl10_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl10_np_tbl[pw->routine_3](pw);
        } else {
            pl10_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl10_sp_tbl[pw->routine_3](pw);
        } else {
            pl10_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl10_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches, near or far by the distance to the opponent; forward and the medium punch is its own move */
static void pl10_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, pw->em_target_dist < 32 ? 0 : 1);
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            chr_no = 30;
        } else if (pw->em_target_dist < 44) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        pl_atck_nml(pw, chr_no);
        break;
    case 2:
        pl_atck_nml(pw, pw->em_target_dist < 58 ? 4 : 5);
        pw->atemi_disable = 1;
        break;
    }
}

/* forward and the medium punch: from chr00 it steps forward */
static void pl10_nml_p02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr00) {
            pw->rate_x = 0x40000;
            pw->rate_gx = 0;
            rate_x_dir(pw);
            pl_rate_add_x(pw);
        }
        pl_char_move(pw);
    }
}

/* the standing kicks: near or far by the distance to the opponent */
static void pl10_nml_k00(PLW *pw)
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
        break;
    case 1:
        if (pw->em_target_dist < 48) {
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

static void pl10_sit_p00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 12);
        pw->atemi_disable = 1;
        break;
    case 1:
        pl_atck_nml(pw, 13);
        break;
    case 2:
        pl_atck_nml(pw, 14);
        pw->atemi_disable = 1;
        break;
    }
}

static void pl10_sit_k00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 15);
        pw->atemi_disable = 1;
        break;
    case 1:
        pl_atck_nml(pw, 16);
        break;
    case 2:
        pl_atck_nml(pw, 17);
        break;
    }
}

/* the jumping heavy punch: at chr00 it bounces off as half a jump back */
static void pl10_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pw->dir = -1;
        pw->rate_x = pw->jp_rate_ptr->b_rate_x >> 1;
        pw->rate_gx = pw->jp_rate_ptr->b_rate_gx;
        pw->rate_y = pw->jp_rate_ptr->b_rate_y >> 1;
        pw->rate_gy = pw->jp_rate_ptr->b_rate_gy;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* The jumping attacks */

void pl10_jatck_set(PLW *pw)
{
    /* the heavy punch is its own move, at half the jump's speed */
    if (pw->atck_level == 2 && pw->atck_kind == 0) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        pw->rate_x >>= 1;
        pw->rate_gx >>= 1;
        pw->rate_y >>= 1;
        pw->rate_gy >>= 1;
        if (pw->dir == 0) {
            pl_atck_nml(pw, 20);
        } else {
            pl_atck_nml(pw, 26);
        }
        pw->atemi_disable = 1;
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
    } else {
        if (pw->atck_kind == 0) {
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
}

/* The commands, each starting its move */

void pl10_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (com_sp1(pw)) {
            return;
        }
        if (com_sp3(pw)) {
            return;
        }
        if (com_sp0(pw)) {
            return;
        }
        if (com_sp2(pw)) {
            return;
        }
        if (com_sp6(pw)) {
            return;
        }
        if (com_sp5(pw)) {
            return;
        }
    }
    if (com_provoke(pw)) {
        return;
    }
    if (cmd_gc10_ck(pw)) {
        return;
    }
    if (com_u_guard(pw)) {
        return;
    }
}

/* super combo 1, at war level 1 or more, with no shot out */
inline static int com_sp1(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 && pw->war_level > 0
        && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 3 */
inline static int com_sp3(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_236236k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 0, the shot: one at a time */
inline static int com_sp0(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 2 */
inline static int com_sp2(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_236k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 6, down charged then up and a kick */
inline static int com_sp6(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (chg_28k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 5, up and a kick: an attack on a downed opponent */
inline static int com_sp5(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (pw->pl_sw_buff.new & KEY_UP && pw->pl_sw_buff.on & (KEY_LK | KEY_MK | KEY_HK) && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the taunt */
inline static int com_provoke(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 7;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel */
inline static int cmd_gc10_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_uc_ok_ck(pw) == 1) {
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

/* the universal guard: two heavy buttons */
inline static int com_u_guard(PLW *pw)
{
    if (cmd_HH_check(pw) == 1 && pl_sp_ok_ck4(pw) == 1) {
        pl_u_guard_set(pw);
        return 1;
    }
    return 0;
}

/* Whether the computer's special move can go on. */
int em10_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_sp_kind) {
    case 0:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return 1;
        }
        break;
    case 7:
        pw->pl_atck_flag = 0;
    case 2:
    case 6:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 1:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0 && pw->war_level > 0) {
            return em_super_ck(pw);
        }
        break;
    case 3:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 5:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            return 1;
        }
        break;
    }
    return 0;
}

void em10_special(PLW *pw)
{
    pl10_special(pw);
}

/* inlined into em10_special, and kept whole for the move table */
#pragma auto_inline on
void pl10_special(PLW *pw)
{
    static void (*pl10_sp_tbl[8])(PLW *) = {
        pl10_sp0, pl10_sp1, pl10_sp2, pl10_sp3, pl10_sp4, pl10_sp5, pl10_sp6, pl10_sp7,
    };

    pl10_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* The special moves and super combos */

static void pl10_sp0(PLW *pw)
{
    static void (*pl10_sp0_tbl[3])(PLW *) = { pl10_sp00, pl10_sp01, pl_suki_move };

    pl10_sp0_tbl[pw->routine_3](pw);
}

static void pl10_sp00(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level);
}

static void pl10_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl10_set(pw, 0);
        pw->pl_shl_cnt++;
    }
}

static void pl10_sp1(PLW *pw)
{
    static void (*pl10_sp1_tbl[5])(PLW *) = { pl10_sp10, pl10_sp11, pl10_sp12, pl10_sp13, pl10_sp14 };

    pw->routine_2 = 8;
    pl10_sp1_tbl[pw->routine_3](pw);
}

static void pl10_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->atemi_disable = 1;
    combo_calc(pw);
    pl_char_set(pw, 2, 3);
}

static void pl10_sp11(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, -48, 160);
    }
    pl_char_move(pw);
}

static void pl10_sp12(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        pw->hit_flag = 0;
        pw->no_hit_back = 1;
        pw->timer = 5;
        pw->timer0 = 68;
        pw->timer1 = 34;
        pw->rate_x = -0x20000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        shl_super_time_set(pw);
    }
}

/* the hits counted in timer; it ends after timer0, or as the opponent is beaten */
static void pl10_sp13(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->hit_flag) {
        pw->hit_flag = 0;
        if (pw->timer && --pw->timer <= 0) {
            pw->no_hit_flag = 1;
        }
    }
    if (--pw->timer0 < 0 || em->damage_new < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 4);
    } else {
        if (pw->timer1) {
            pw->timer1--;
            pl_rate_add_x(pw);
            if (pw->timer1 == 0) {
                pw->rate_x = 0;
            }
        }
        pl_char_move(pw);
    }
}

static void pl10_sp14(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_sp2(PLW *pw)
{
    static void (*pl10_sp2_tbl[4])(PLW *) = { pl10_sp20, pl10_sp21, pl10_sp22, pl10_sp23 };

    pl10_sp2_tbl[pw->routine_3](pw);
}

static void pl10_sp20(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 5);
}

/* the rush: its time and hits by strength */
static void pl10_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pw->rate_x = 0xB0000;
        pw->rate_gx = 0;
        switch (pw->atck_level) {
        case 0:
            pw->timer0 = 6;
            pw->timer1 = 2;
            break;
        case 1:
            pw->timer0 = 12;
            pw->timer1 = 3;
            break;
        case 2:
            pw->timer0 = 22;
            pw->timer1 = 4;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl10_sp22(PLW *pw)
{
    if (pw->hit_flag) {
        pw->hit_flag = 0;
        if (pw->timer1 && --pw->timer1 <= 0) {
            pw->no_hit_flag = 1;
        }
    }
    pl_rate_add_x(pw);
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
        pl_char_set(pw, 2, pw->atck_level + 8);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_sp23(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

static void pl10_sp3(PLW *pw)
{
    static void (*pl10_sp3_tbl[12])(PLW *) = {
        pl10_sp30, pl10_sp31, pl10_sp32, pl10_sp33, pl10_sp34, pl10_sp35,
        pl10_sp36, pl10_sp37, pl10_sp38, pl10_sp39, pl10_sp3a, pl10_sp3b,
    };

    pw->routine_2 = 8;
    pl10_sp3_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl10_sp30(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 11);
}

static void pl10_sp31(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, -48, 160);
    }
    pl_char_move(pw);
}

static void pl10_sp32(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        pw->hit_flag = 0;
        pw->timer0 = 22;
        pw->timer1 = 4;
        pw->rate_x = 0xB0000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        shl_super_time_set(pw);
    }
}

/* the rush: it ends after its time, or after its hits */
static void pl10_sp33(PLW *pw)
{
    if (pw->hit_flag) {
        pw->hit_flag = 0;
        pw->timer1--;
    }
    pl_rate_add_x(pw);
    if (--pw->timer0 <= 0 || pw->timer1 <= 0) {
        pw->routine_3++;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
        pw->hit_flag = 0;
        pl_char_set(pw, 2, 12);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_sp34(PLW *pw)
{
    if (pw->hit_flag == 1) {
        pw->routine_3++;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_rate_add_x(pw);
        if (pw->rate_x == 0) {
            pw->rate_gx = 0;
        }
        pl_char_move(pw);
    }
}

static void pl10_sp35(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 17);
    } else {
        pl_rate_add_x(pw);
        if (pw->rate_x == 0) {
            pw->rate_gx = 0;
        }
        pl_char_move(pw);
    }
}

static void pl10_sp36(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->timer0 = 0;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0x78000;
        pw->rate_gy = -0x5000;
        rate_x_dir(pw);
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    } else {
        pl_char_move(pw);
    }
}

/* rising: timer0 marks the opponent caught on the way */
static void pl10_sp37(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->timer0 == 0 && dm_catch_check1(pw, 36)) {
        ok_catch(pw);
        pl_catch_sd(pw);
        pw->timer0 = 1;
    }
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
    }
}

static void pl10_sp38(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        if (pw->timer0 == 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 19);
        } else {
            pw->routine_3 = 10;
            pl_char_set(pw, 2, 18);
        }
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl10_sp39(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

static void pl10_sp3a(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 36);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_sp3b(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 80;
        } else {
            pw->disp_pos.xx.w.h -= 80;
        }
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_sp4(PLW *pw)
{
    static void (*pl10_sp4_tbl[2])(PLW *) = { pl10_sp40, pl_suki_move };

    pl10_sp4_tbl[pw->routine_3](pw);
}

static void pl10_sp40(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 13);
}

static void pl10_sp5(PLW *pw)
{
    static void (*pl10_sp5_tbl[6])(PLW *) = { pl10_sp50, pl10_sp51, pl10_sp52, pl10_sp53, pl10_sp54, pl10_sp55 };

    pl10_sp5_tbl[pw->routine_3](pw);
}

static void pl10_sp50(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    super_add(pw, 4);
    pl_char_set(pw, 0, 16);
}

static void pl10_sp51(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x40000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x7000;
        pl_char_set(pw, 0, 19);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_sp52(PLW *pw)
{
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 14);
        pw->hit_flag = 0;
    }
    pl_rate_add(pw);
    pl_char_move(pw);
}

static void pl10_sp53(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 15);
    } else {
        if (pw->hit_flag) {
            pw->hit_flag = 0;
            pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
            pw->disp_pos.yy.w.h = em->disp_pos.yy.w.h;
        }
        pl_rate_add(pw);
        pl_char_move(pw);
    }
}

static void pl10_sp54(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = -0x20000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x7000;
        pl_char_set(pw, 0, 20);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_sp55(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_to_normal(pw);
    }
}

static void pl10_sp6(PLW *pw)
{
    static void (*pl10_sp6_tbl[7])(PLW *) = { pl10_sp60, pl10_sp61, pl10_sp62, pl10_sp63, pl10_sp64, pl10_sp65, pl_suki_move };

    pl10_sp6_tbl[pw->routine_3](pw);
}

/* by strength: the leap's rate_x, rate_gx, rate_y and rate_gy */
static int sp1_rate_t[3][4] = {
    { 0xA0000, -0xA000, 0x40000, -0x1000 },
    { 0xC0000, -0xC000, 0x50000, -0x1000 },
    { 0x128000, -0x11000, 0x5C000, -0x1000 },
};

static void pl10_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = sp1_rate_t[pw->atck_level][0];
    pw->rate_gx = sp1_rate_t[pw->atck_level][1];
    pw->rate_y = sp1_rate_t[pw->atck_level][2];
    pw->rate_gy = sp1_rate_t[pw->atck_level][3];
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 20);
}

static void pl10_sp61(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        CpSnd_cm_vo_Req(pw, 0x3A);
    }
}

static void pl10_sp62(PLW *pw)
{
    pl_rate_dir(pw);
    pl_char_move(pw);
    if (pw->rate_x <= 0) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = -0x40000;
        pw->rate_gy = -0x4C00;
        pl_char_set(pw, 2, pw->atck_level + 29);
    }
}

static void pl10_sp63(PLW *pw)
{
    if (pw->trans.chr01 >= 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl10_sp64(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pl_char_set(pw, 2, pw->atck_level + 32);
    }
    if (pw->trans.chr01 == 0) {
        pl_char_move(pw);
    }
}

static void pl10_sp65(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
    pl_char_move(pw);
}

static void pl10_sp7(PLW *pw)
{
    static void (*pl10_sp7_tbl[2])(PLW *) = { pl10_sp70, pl10_sp71 };

    pl10_sp7_tbl[pw->routine_3](pw);
}

/* the taunt */
static void pl10_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pw->timer0 = 60;
    pl_char_set(pw, 2, 35);
}

static void pl10_sp71(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 <= 0) {
        pl_to_normal(pw);
    }
}

/* The throw */

void pl10_nage(PLW *pw)
{
    static void (*pl10_nage_tbl[3])(PLW *) = { pl10_nage0, pl10_nage1, pl10_nage2 };

    pl10_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl10_nage0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir ^= 1;
    pl_char_set(pw, 2, 16);
}

static void pl10_nage1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 21);
    } else {
        pl_char_move(pw);
    }
}

static void pl10_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 80;
        } else {
            pw->disp_pos.xx.w.h -= 80;
        }
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
