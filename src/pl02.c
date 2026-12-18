/* Chun-Li: her win pose, entrance, normal and jumping attacks, special moves and super combos, and throws.
   Each move is a run of steps picked by routine_3 from a table. */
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
#include "pl02.h"
#include "pshl02.h"
#include "efct02.h"

static void pl02_win0(PLW *pw);
static void pl02_win1(PLW *pw);
static void pl02_win2(PLW *pw);
static void pl02_win3(PLW *pw);
static void pl02_app_int(PLW *pw);
static void pl02_app_mov(PLW *pw);
static void type00_app(PLW *pw);
static void pl02_nml_p00(PLW *pw);
static void pl02_nml_k00(PLW *pw);
static void pl02_nml_k02(PLW *pw);
static void pl02_nml_k03(PLW *pw);
static void pl02_nml_k04(PLW *pw);
static void pl02_nml_k05(PLW *pw);
static void pl02_nml_k06(PLW *pw);
static void pl02_sit_p00(PLW *pw);
static void pl02_sit_k00(PLW *pw);
static void pl02_sit_k02(PLW *pw);
static void pl02_sit_k03(PLW *pw);
static void pl02_jatck00(PLW *pw);
static void pl02_jatck01(PLW *pw);
static void pl02_jatck02(PLW *pw);
static int com_houyoku(PLW *pw);
static int com_kikous(PLW *pw);
static int com_hazan(PLW *pw);
static int com_kikou(PLW *pw);
static int com_spin_k(PLW *pw);
static int com_hyaku(PLW *pw);
static int com_provoke(PLW *pw);
static int cmd_gc02_ck(PLW *pw);
static void pl02_sp0(PLW *pw);
static void pl02_sp00(PLW *pw);
static void pl02_sp01(PLW *pw);
static void pl02_sp02(PLW *pw);
static void pl02_sp03(PLW *pw);
static void pl02_sp1(PLW *pw);
static void pl02_sp10(PLW *pw);
static void pl02_sp11(PLW *pw);
static void pl02_sp12(PLW *pw);
static void pl02_sp2(PLW *pw);
static void pl02_sp20(PLW *pw);
static void pl02_sp21(PLW *pw);
static void pl02_sp3(PLW *pw);
static void pl02_sp30(PLW *pw);
static void pl02_sp31(PLW *pw);
static void pl02_sp32(PLW *pw);
static void pl02_sp33(PLW *pw);
static void pl02_sp34(PLW *pw);
static void pl02_sp35(PLW *pw);
static void pl02_sp36(PLW *pw);
static void pl02_sp4(PLW *pw);
static void pl02_sp40(PLW *pw);
static void pl02_sp41(PLW *pw);
static void pl02_sp42(PLW *pw);
static void pl02_sp5(PLW *pw);
static void pl02_sp50(PLW *pw);
static void pl02_sp51(PLW *pw);
static void pl02_sp52(PLW *pw);
static void pl02_sp53(PLW *pw);
static void pl02_sp54(PLW *pw);
static void pl02_sp55(PLW *pw);
static void pl02_sp6(PLW *pw);
static void pl02_sp60(PLW *pw);
static void pl02_sp7(PLW *pw);
static void pl02_sp70(PLW *pw);
static void pl02_sp71(PLW *pw);
static void pl02_nage_int(PLW *pw);
static void pl02_nage_mov(PLW *pw);
static void nage_koshu(PLW *pw);
static void koshu_mv00(PLW *pw);
static void nage_ryusei(PLW *pw);
static void ryusei_mv00(PLW *pw);
static void ryusei_mv01(PLW *pw);
static void nage_gyaku(PLW *pw);
static void gyaku_mv00(PLW *pw);

void pl02_init(PLW *pw)
{
    efct02_set(pw);
}

/* The win pose */

void pl02_win(PLW *pw)
{
    static void (*pl02_win_tbl[4])(PLW *) = { pl02_win0, pl02_win1, pl02_win2, pl02_win3 };

    pl02_win_tbl[pw->routine_3](pw);
}

static void pl02_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl02_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl02_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl02_win3(PLW *pw)
{
    score_wait_wait(pw);
}

/* The entrance */

void pl02_appear(PLW *pw)
{
    static void (*pl02_appear_tbl[2])(PLW *) = { pl02_app_int, pl02_app_mov };

    pl02_appear_tbl[pw->routine_3](pw);
}

static void pl02_app_int(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    PL02_LW(pw)->move_step = 0;
    pw->type = 0;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl02_app_mov(pw);
}

/* inlined into pl02_app_int, and kept whole as well */
#pragma auto_inline on
static void pl02_app_mov(PLW *pw)
{
    static void (*app_move_tbl[1])(PLW *) = { type00_app };

    app_move_tbl[pw->type](pw);
}
#pragma auto_inline reset

static void type00_app(PLW *pw)
{
    short rnd_no;

    if (PL02_LW(pw)->move_step == 0) {
        PL02_LW(pw)->move_step++;
        pl_char_set(pw, 0, 36);
        return;
    }
    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        rnd_no = Rnd() % 3;
        if (pw->pl_enemy_flag == 0) {
            if (SW_BUTTON(pw) & KEY_LP) {
                rnd_no = 0;
            } else if (SW_BUTTON(pw) & KEY_MP) {
                rnd_no = 1;
            } else if (SW_BUTTON(pw) & KEY_HP) {
                rnd_no = 2;
            } else if (SW_BUTTON(pw) & KEY_LK) {
                rnd_no = 3;
            } else if (SW_BUTTON(pw) & KEY_MK) {
                rnd_no = 4;
            } else if (SW_BUTTON(pw) & KEY_HK) {
                rnd_no = 5;
            }
        }
        switch (rnd_no) {
        case 0:
        case 3:
        default:
            CpSnd_pl_vo_Req(pw, 0x22);
            break;
        case 1:
        case 4:
            CpSnd_pl_vo_Req(pw, 0x1D);
            break;
        case 2:
        case 5:
            CpSnd_pl_vo_Req(pw, 0x1E);
            break;
        }
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->pl_appear_end = 0;
        pl_char_set(pw, 0, 0);
    }
}

/* The normal attacks */

void pl02_atck(PLW *pw)
{
    static void (*pl02_np_tbl[2])(PLW *) = { pl02_nml_p00, pl_atck_move };
    static void (*pl02_nk_tbl[7])(PLW *) = { pl02_nml_k00, pl_atck_move, pl02_nml_k02, pl02_nml_k03, pl02_nml_k04, pl02_nml_k05, pl02_nml_k06 };
    static void (*pl02_sp_tbl[2])(PLW *) = { pl02_sit_p00, pl_atck_move };
    static void (*pl02_sk_tbl[4])(PLW *) = { pl02_sit_k00, pl_atck_move, pl02_sit_k02, pl02_sit_k03 };
    static void (*pl02_jatck_tbl[3])(PLW *) = { pl02_jatck00, pl02_jatck01, pl02_jatck02 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl02_np_tbl[pw->routine_3](pw);
        } else {
            pl02_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl02_sp_tbl[pw->routine_3](pw);
        } else {
            pl02_sk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 2) {
        pl02_jatck_tbl[pw->routine_3](pw);
    }
}

/* the punches, near and far, and back with the medium and heavy */
static void pl02_nml_p00(PLW *pw)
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
        if (pw->atck_lever & KEY_BACK) {
            chr_no = 40;
        } else if (pw->em_target_dist < 44) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_BACK) {
            chr_no = 39;
        } else if (pw->em_target_dist < 64) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the kicks, near and far; forward with the medium, and forward with the heavy, which moves */
static void pl02_nml_k00(PLW *pw)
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
        pl_atck_nml(pw, chr_no);
        pw->sit_grd_req = 1;
        return;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 30;
        } else if (pw->em_target_dist < 56) {
            pw->routine_3 = 6;
            chr_no = 8;
            pw->timer0 = 0;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 4;
            pw->rate_x = 0x60000;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = 0;
            rate_x_dir(pw);
            chr_no = 38;
        } else if (pw->em_target_dist < 60) {
            pw->routine_3 = 5;
            chr_no = 10;
            pw->sjump_flag = 0;
        } else {
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl02_nml_k02(PLW *pw)
{
    pl_atck_move(pw);
    if (pw->pl_enemy_flag == 0) {
        if (pw->chain_sw_buff & KEY_LK) {
            pw->timer0 = 1;
        }
        if (pw->trans.chr01) {
            if (pw->timer0) {
                pw->timer0 = 0;
                pw->routine_3++;
                pl_atck_nml(pw, 35);
            } else {
                pw->routine_3 = 1;
            }
        }
    }
}

/* the far light kick, again while the button is pressed */
static void pl02_nml_k03(PLW *pw)
{
    pl_atck_move(pw);
    if (pw->pl_enemy_flag == 0) {
        if (pw->chain_sw_buff & KEY_LK) {
            pw->timer0 = 1;
        }
        if (pw->trans.chr01) {
            pw->routine_3 = 1;
            if (pw->timer0) {
                pl_atck_nml(pw, 36);
            }
        }
    }
}

static void pl02_nml_k04(PLW *pw)
{
    pl_atck_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pl_rate_add_x(pw);
    }
}

/* the near heavy kick: on a hit, into a jump */
static void pl02_nml_k05(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_atck_move(pw);
    if (pw->hit_flag && pw->sjump_flag == 1) {
        em->tobi_dm_cnt = 0;
        pw->jump_flag = 1;
        pl_jump_set(pw);
    }
}

/* the forward heavy kick: again while the medium kick is pressed */
static void pl02_nml_k06(PLW *pw)
{
    pl_atck_move(pw);
    if (pw->pl_enemy_flag == 0 && pw->trans.chr01) {
        pw->routine_3 = 1;
        if (pw->pl_sw_buff.new & KEY_MK) {
            pl_atck_nml(pw, 41);
        }
    }
}

static void pl02_sit_p00(PLW *pw)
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
        pl_atck_nml(pw, 14);
        break;
    }
}

static void pl02_sit_k00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 15);
        break;
    case 1:
        pl_atck_nml(pw, 16);
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            pw->jump_flag = 1;
            pw->pl_stand_flag = 0;
            pw->rate_x = 0x30000;
            pw->rate_gx = 0;
            pw->rate_y = 0xA0000;
            pw->rate_gy = -0x8000;
            rate_x_dir(pw);
            pl_atck_nml(pw, 31);
        } else {
            pl_atck_nml(pw, 17);
        }
        break;
    }
}

/* the flip from the crouching heavy kick: she lands facing the other way */
static void pl02_sit_k02(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->pl_stand_flag = 0;
        pw->routine_3++;
        pw->chr_dir ^= 1;
        pl_char_set(pw, 3, 34);
    }
}

static void pl02_sit_k03(PLW *pw)
{
    pw->pl_stand_flag = 0;
    pl_suki_move(pw);
}

/* The jumping attacks */

void pl02_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->atck_level == 1 && pw->atck_kind && (pw->atck_lever & KEY_LEVER) == KEY_DOWN) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        pw->jatck_shot = 0;
        pl_atck_nml(pw, 32);
        return;
    }
    if (pw->atck_level == 2 && pw->dir && pw->atck_kind == 0 && (pw->atck_lever & KEY_LEVER) == KEY_DOWN) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 1;
        pw->timer0 = 0;
        pl_atck_nml(pw, 20);
        return;
    }
    if (pw->atck_level == 2 && pw->dir && pw->atck_kind == 0) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 1;
        pw->timer0 = 0;
        pl_atck_nml(pw, 26);
        return;
    }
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

/* the stomp: on a hit, a bounce back up, away from the corner */
static void pl02_jatck00(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_jump_sub(pw);
    if (pw->hit_flag) {
        pw->rate_x = -0x40000;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        if (em->pl_kabe_flag || pw->pl_kabe_flag) {
            if (pw->rate_x < 0) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
            if (pw->disp_pos.xx.w.h > 0) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
        }
        pw->dir = 1;
        if (pw->chr_dir) {
            if (pw->rate_x < 0) {
                pw->dir = -1;
            }
        } else if (pw->rate_x > 0) {
            pw->dir = -1;
        }
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 3;
        pw->routine_3 = 1;
    }
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* the heavy punch after the stomp, once the button is pressed */
static void pl02_jatck01(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->pl_enemy_flag == 0 && pw->trans.chr00) {
        if (pw->pl_sw_buff.on & KEY_HP || pw->chain_sw_buff & KEY_HP) {
            pw->routine_3++;
            pl_atck_nml(pw, 33);
            return;
        }
    }
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl02_jatck02(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* The commands, each starting its move */

void pl02_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (com_houyoku(pw)) {
            return;
        }
        if (com_kikous(pw)) {
            return;
        }
        if (com_hazan(pw)) {
            return;
        }
        if (com_kikou(pw)) {
            return;
        }
        if (com_spin_k(pw)) {
            return;
        }
        if (com_hyaku(pw)) {
            return;
        }
    }
    if (com_provoke(pw)) {
        return;
    }
    if (cmd_gc02_ck(pw)) {
        return;
    }
}

/* Senretsukyaku */
inline static int com_houyoku(PLW *pw)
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

/* Kikoushou */
inline static int com_kikous(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_236236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* Hazanshu */
inline static int com_hazan(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (cmd_63214k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 7;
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

/* Kikouken */
inline static int com_kikou(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_41236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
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

/* the Spinning Bird Kick, from down held */
inline static int com_spin_k(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (chg_28k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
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

/* Hyakuretsukyaku, from the kicks pressed fast */
inline static int com_hyaku(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (rapid_k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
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
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        return 1;
    }
    return 0;
}

/* the guard cancel: checked, but it starts nothing */
inline static int cmd_gc02_ck(PLW *pw)
{
    if (pw->gc_atck_flag == 1 && cmd_gc_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        return 1;
    }
    return 0;
}

/* Whether the computer's special move can go on. */
int em02_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 1:
        pw->pl_atck_flag = 0;
        return 0;
    case 0:
    case 7:
        if (pw->jump_flag == 0) {
            pw->atck_level = Rnd() & 3;
            em_es_checker(pw);
            return 1;
        }
        break;
    case 4:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 2:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            pw->atck_level = Rnd() & 3;
            em_es_checker(pw);
            return 1;
        }
        break;
    case 5:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 3:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    }
    return 0;
}

void em02_special(PLW *pw)
{
    pl02_special(pw);
}

/* inlined into em02_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl02_special(PLW *pw)
{
    static void (*pl02_sp_tbl[8])(PLW *) = { pl02_sp0, pl02_sp1, pl02_sp2, pl02_sp3, pl02_sp4, pl02_sp5, pl02_sp6, pl02_sp7 };

    pl02_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* the Spinning Bird Kick: up, across while its time runs, and down */
static void pl02_sp0(PLW *pw)
{
    static void (*pl02_sp0_tbl[4])(PLW *) = { pl02_sp00, pl02_sp01, pl02_sp02, pl02_sp03 };

    pl02_sp0_tbl[pw->routine_3](pw);
}

static void pl02_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    pw->super_cancel_disable = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 40);
        ef_sp33_set(pw, 1, 55);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 4);
    }
    pl_at_mv_x(pw);
}

static void pl02_sp01(PLW *pw)
{
    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        if (pw->atck_level == 3) {
            pw->timer0 = 2;
            pw->rate_x = 0;
            pl_char_set(pw, 2, 41);
        } else {
            pw->timer0 = pw->atck_level + 2;
            pw->rate_x = 0x38000;
            pl_char_set(pw, 2, pw->atck_level + 7);
        }
        pw->rate_gx = 0;
    }
}

static void pl02_sp02(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_dir_x(pw);
    if (pw->trans.seq_type < 0 && --pw->timer0 <= 0) {
        pw->routine_3++;
        land_pos_set(pw);
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 42);
            pw->rate_x = 0;
        } else {
            pl_char_set(pw, 2, pw->atck_level + 10);
            pw->rate_x = 0x20000;
        }
        pl_at_mv_x(pw);
    }
}

static void pl02_sp03(PLW *pw)
{
    pl_rate_dir_x(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        pl_at_mv_x(pw);
    }
}

/* the taunt: one of three, by the button or at random */
static void pl02_sp1(PLW *pw)
{
    static void (*pl02_sp1_tbl[4])(PLW *) = { pl02_sp10, pl02_sp11, pl02_sp12, pl_suki_move };

    pl02_sp1_tbl[pw->routine_3](pw);
}

static void pl02_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 52);
}

static void pl02_sp11(PLW *pw)
{
    short rnd_no;

    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        rnd_no = Rnd() % 3;
        if (pw->pl_enemy_flag == 0) {
            if (SW_BUTTON(pw) & KEY_LP) {
                rnd_no = 0;
            } else if (SW_BUTTON(pw) & KEY_MP) {
                rnd_no = 1;
            } else if (SW_BUTTON(pw) & KEY_HP) {
                rnd_no = 2;
            } else if (SW_BUTTON(pw) & KEY_LK) {
                rnd_no = 3;
            } else if (SW_BUTTON(pw) & KEY_MK) {
                rnd_no = 4;
            } else if (SW_BUTTON(pw) & KEY_HK) {
                rnd_no = 5;
            }
        }
        switch (rnd_no) {
        case 0:
        case 3:
        default:
            pl_char_set(pw, 2, 53);
            break;
        case 1:
        case 4:
            pl_char_set(pw, 2, 54);
            break;
        case 2:
        case 5:
            pl_char_set(pw, 2, 55);
            break;
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl02_sp12(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 56);
    } else {
        pl_char_move(pw);
    }
}

/* the Kikouken */
static void pl02_sp2(PLW *pw)
{
    static void (*pl02_sp2_tbl[3])(PLW *) = { pl02_sp20, pl02_sp21, pl_suki_move };

    pl02_sp2_tbl[pw->routine_3](pw);
}

static void pl02_sp20(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 43);
        ef_sp33_set(pw, -27, 62);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 13);
    }
}

static void pl02_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl02_set(pw, 0, 0);
    }
}

/* the Senretsukyaku: kicks, then a rush forward, and on a hit up into a jump */
static void pl02_sp3(PLW *pw)
{
    static void (*pl02_sp3_tbl[7])(PLW *) = { pl02_sp30, pl02_sp31, pl02_sp32, pl02_sp33, pl02_sp34, pl02_sp35, pl02_sp36 };

    pw->routine_2 = 8;
    pl02_sp3_tbl[pw->routine_3](pw);
}

static void pl02_sp30(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, pw->atck_level + 34);
    combo_calc(pw);
}

static void pl02_sp31(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -41, 14);
    }
}

static void pl02_sp32(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

static void pl02_sp33(PLW *pw)
{
    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.chr01 == 2) {
        pw->routine_3++;
        pw->timer0 = pw->atck_level + 4;
        pw->rate_x = 0xC0000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
    }
}

static void pl02_sp34(PLW *pw)
{
    pl_rate_add_x(pw);
    if (--pw->timer0 <= 0 || pw->pl_oshi_flag) {
        pw->routine_3++;
        pl_char_move(pw);
    }
}

static void pl02_sp35(PLW *pw)
{
    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.chr01 == 1) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pw->sjump_flag = 0;
        pl_com_clr(&pw->sys_com_work[2]);
    }
}

static void pl02_sp36(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
    if (pw->hit_flag == 1 && pw->sjump_flag == 1) {
        em->tobi_dm_cnt = 0;
        pw->jump_flag = 1;
        pl_jump_set(pw);
    }
}

/* the Hyakuretsukyaku: it goes on while the kicks are pressed, at the speed of the last kick pressed */
static void pl02_sp4(PLW *pw)
{
    static void (*pl02_sp4_tbl[4])(PLW *) = { pl02_sp40, pl02_sp41, pl02_sp42, pl_suki_move };

    pl02_sp4_tbl[pw->routine_3](pw);
}

static void pl02_sp40(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 17);
}

static void pl02_sp41(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        PL02_LW(pw)->hyaku_keep = 0;
        switch (pw->atck_level) {
        case 0:
            pw->timer0 = 16;
            PL02_LW(pw)->kick_btn = KEY_LK;
            break;
        case 1:
            pw->timer0 = 12;
            PL02_LW(pw)->kick_btn = KEY_MK;
            break;
        case 2:
            pw->timer0 = 8;
            PL02_LW(pw)->kick_btn = KEY_HK;
            break;
        }
    }
}

static void pl02_sp42(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->pl_enemy_flag == 0) {
        if (pw->gc_grv_flag == 0) {
            PL02_LW(pw)->kick_on = pw->pl_sp_buff.on & (KEY_LK | KEY_MK | KEY_HK);
        } else if (pw->gc_kind_keep == 4) {
            switch (pw->gc_lev_keep) {
            case 0:
                PL02_LW(pw)->kick_on = KEY_LK;
                break;
            case 1:
                PL02_LW(pw)->kick_on = KEY_MK;
                break;
            case 2:
                PL02_LW(pw)->kick_on = KEY_HK;
                break;
            }
        } else {
            PL02_LW(pw)->kick_on = 0;
        }
    }
    if (em->damage_new < 0 || pw->pl_enemy_flag || Sys->game_demo_flag || Sys->time_over_flag
        || Sys->here_busy_flag) {
        PL02_LW(pw)->kick_on = 0;
    }
    if (pw->pl_enemy_flag) {
        if (pw->trans.seq_type < 0) {
            pw->routine_3++;
            switch (PL02_LW(pw)->kick_btn) {
            case KEY_LK:
                pl_char_set(pw, 2, 23);
                break;
            case KEY_MK:
                pl_char_set(pw, 2, 24);
                break;
            case KEY_HK:
                pl_char_set(pw, 2, 25);
                break;
            }
        }
    } else {
        if (PL02_LW(pw)->kick_on == 0) {
            if (--pw->timer0 <= 0) {
                pw->routine_3++;
                switch (PL02_LW(pw)->kick_btn) {
                case KEY_LK:
                    pl_char_set(pw, 2, 23);
                    break;
                case KEY_MK:
                    pl_char_set(pw, 2, 24);
                    break;
                case KEY_HK:
                    pl_char_set(pw, 2, 25);
                    break;
                }
            }
        } else {
            pw->pl_rensya_flag = 1;
            PL02_LW(pw)->hyaku_keep = 1;
            if (pw->gc_grv_flag == 0) {
                if ((PL02_LW(pw)->kick_on & KEY_LK) == KEY_LK) {
                    pw->timer0 = 16;
                    PL02_LW(pw)->kick_btn = KEY_LK;
                }
                if ((PL02_LW(pw)->kick_on & KEY_MK) == KEY_MK) {
                    pw->timer0 = 14;
                    PL02_LW(pw)->kick_btn = KEY_MK;
                }
                if ((PL02_LW(pw)->kick_on & KEY_HK) == KEY_HK) {
                    pw->timer0 = 12;
                    PL02_LW(pw)->kick_btn = KEY_HK;
                }
            } else {
                switch (pw->gc_lev_keep) {
                case 0:
                    pw->timer0 = 16;
                    PL02_LW(pw)->kick_btn = KEY_LK;
                    break;
                case 1:
                    pw->timer0 = 14;
                    PL02_LW(pw)->kick_btn = KEY_MK;
                    break;
                case 2:
                default:
                    pw->timer0 = 12;
                    PL02_LW(pw)->kick_btn = KEY_HK;
                    break;
                }
            }
        }
        if (pw->trans.seq_type < 0 && PL02_LW(pw)->hyaku_keep) {
            PL02_LW(pw)->hyaku_keep = 0;
            switch (PL02_LW(pw)->kick_btn) {
            case KEY_LK:
                pl_char_set(pw, 2, 20);
                break;
            case KEY_MK:
                pl_char_set(pw, 2, 21);
                break;
            case KEY_HK:
                pl_char_set(pw, 2, 22);
                break;
            }
        }
    }
}

/* the Kikoushou: the burst at her hands */
static void pl02_sp5(PLW *pw)
{
    static void (*pl02_sp5_tbl[7])(PLW *) = { pl02_sp50, pl02_sp51, pl02_sp52, pl02_sp53, pl02_sp54, pl02_sp55, pl_suki_move };

    pw->routine_2 = 8;
    pl02_sp5_tbl[pw->routine_3](pw);
}

static void pl02_sp50(PLW *pw)
{
    pw->routine_3++;
    pw->atemi_disable = 1;
    pw->no_hit_back = 1;
    pl_char_set(pw, 2, 26);
    combo_calc(pw);
}

static void pl02_sp51(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 32, 104);
    }
}

static void pl02_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        super_time_set(pw);
        pw->pl_special_req = 0;
    }
}

static void pl02_sp53(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pshl02_set(pw, 1, 0);
        pl_char_set(pw, 2, 38);
    }
}

static void pl02_sp54(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pshl02_set(pw, 1, 0);
        pl_char_set(pw, 2, 39);
    } else if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pshl02_set(pw, 1, 0);
    }
}

static void pl02_sp55(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 33);
    } else if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pshl02_set(pw, 1, 0);
    }
}

/* the guard cancel, which no command here starts */
static void pl02_sp6(PLW *pw)
{
    static void (*pl02_sp6_tbl[2])(PLW *) = { pl02_sp60, pl_suki_move };

    pl02_sp6_tbl[pw->routine_3](pw);
}

static void pl02_sp60(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 37);
}

/* the Hazanshu: a flip up and over, and a quake on landing */
static void pl02_sp7(PLW *pw)
{
    static void (*pl02_sp7_tbl[3])(PLW *) = { pl02_sp70, pl02_sp71, pl_suki_move };

    pl02_sp7_tbl[pw->routine_3](pw);
}

static void pl02_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->jump_flag = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, 30, 57);
    } else {
        super_add(pw, 4);
    }
    switch (pw->atck_level) {
    default:
        pw->rate_x = 0x2C859;
        pw->rate_gx = 0;
        pw->rate_y = 0x3FC00;
        pw->rate_gy = -0x6600;
        break;
    case 1:
        pw->rate_x = 0x3D70A;
        pw->rate_gx = 0;
        pw->rate_y = 0x4C800;
        pw->rate_gy = -0x6600;
        break;
    case 2:
        pw->rate_x = 0x44444;
        pw->rate_gx = 0;
        pw->rate_y = 0x59400;
        pw->rate_gy = -0x6600;
        break;
    case 3:
        pw->rate_x = 0x8000;
        pw->rate_gx = 0;
        pw->rate_y = 0xA0000;
        pw->rate_gy = -0xA000;
        break;
    }
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 44);
}

static void pl02_sp71(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        cam_shake_set(0);
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 48);
    } else {
        pl_char_move(pw);
    }
}

void pl02_nage(PLW *pw)
{
    static void (*pl02_nage_tbl[2])(PLW *) = { pl02_nage_int, pl02_nage_mov };

    pl02_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl02_nage_int(PLW *pw)
{
    pw->routine_3++;
    PL02_LW(pw)->move_step = 0;
    if (pw->atck_status == 0) {
        pw->type = 0;
        pl_char_set(pw, 2, 0);
    } else {
        pw->type = 1;
        pl_char_set(pw, 2, 1);
        if (pw->atck_lever & KEY_BACK) {
            pw->chr_dir ^= 1;
        }
    }
}

static void pl02_nage_mov(PLW *pw)
{
    static void (*pl02_nage_mov_tbl[3])(PLW *) = { nage_koshu, nage_ryusei, nage_gyaku };

    pl02_nage_mov_tbl[pw->type](pw);
}

/* the punch throw */
static void nage_koshu(PLW *pw)
{
    static void (*nage_koshu_tbl[1])(PLW *) = { koshu_mv00 };

    nage_koshu_tbl[PL02_LW(pw)->move_step](pw);
}

static void koshu_mv00(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00) {
        if (pw->chr_dir == 0) {
            pw->disp_pos.xx.w.h += pw->trans.chr00;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr00;
        }
        pw->trans.chr00 = 0;
    }
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->yusen_flag = 1;
        catch_out(pw, 81);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the kick throw: up, and a stamp on landing */
static void nage_ryusei(PLW *pw)
{
    static void (*nage_ryusei_tbl[2])(PLW *) = { ryusei_mv00, ryusei_mv01 };

    nage_ryusei_tbl[PL02_LW(pw)->move_step](pw);
}

static void ryusei_mv00(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
    }
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        if (pw->trans.seq_type < 0) {
            PL02_LW(pw)->move_step++;
            pw->jump_flag = 0;
            ef_gr_set(pw, 0, 0);
            pl_land_sd(pw);
            pl_char_set(pw, 2, 2);
        }
    }
}

static void ryusei_mv01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->catch_flag) {
        catch_out(pw, 83);
    }
    if (pw->trans.chr00) {
        if (pw->chr_dir == 0) {
            pw->disp_pos.xx.w.h += pw->trans.chr00;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr00;
        }
        pw->trans.chr00 = 0;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the throw from the air: away from her, and the opponent may not be thrown again at once */
static void nage_gyaku(PLW *pw)
{
    static void (*nage_gyaku_tbl[1])(PLW *) = { gyaku_mv00 };

    nage_gyaku_tbl[PL02_LW(pw)->move_step](pw);
    catch_hosei0(pw);
}

static void gyaku_mv00(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_out(pw, 82);
        em->catch_out_flag = 0;
    }
    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        em->muteki_flag = 1;
    }
}
