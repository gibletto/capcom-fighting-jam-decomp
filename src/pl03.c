/* Guile: his throws, special moves and super combos, normal and jumping attacks, entrance and win pose. Each
   move is a run of steps picked by routine_3 from a table. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "scroll.h"
#include "camera.h"
#include "check.h"
#include "eft.h"
#include "set.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "pl03.h"
#include "pshl03.h"
#include "efct03.h"

static void pl03_jnagek3(PLW *pw);
static void pl03_jnagek2(PLW *pw);
static void pl03_jnagek1(PLW *pw);
static void pl03_jnage2(PLW *pw);
static void pl03_jnage1(PLW *pw);
static void pl03_jnage0(PLW *pw);

void pl03_init(PLW *pw)
{
    efct03_set(pw);
}

void pl03_win(PLW *pw)
{
    static void (*pl03_win_tbl[])(PLW *pw) = {
        pl03_win0, pl03_win1, pl03_win2, pl03_win3,
    };

    pl03_win_tbl[pw->routine_3](pw);
}

void pl03_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

void pl03_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl03_win2(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 0, pw->win_pause_no + 44);
}

void pl03_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl03_appear(PLW *pw)
{
    static void (*pl03_appear_tbl[])(PLW *pw) = {
        pl03_appear0, pl03_appear1, pl03_appear2,
    };

    pl03_appear_tbl[pw->routine_3](pw);
}

/* against himself the second player waits half a second */
void pl03_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 36);
}

/* a line of speech: a player picks it with the button held, the computer at random */
void pl03_appear1(PLW *pw)
{
    short rnd_no;

    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    pw->routine_3++;
    rnd_no = Rnd() & 1;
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
    case 2:
    case 4:
    default:
        pl_speech(pw, 0);
        break;
    case 1:
    case 3:
    case 5:
        pl_speech(pw, 1);
        break;
    }
    pl_char_move(pw);
}

void pl03_appear2(PLW *pw)
{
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

void pl03_atck(PLW *pw)
{
    static void (*pl03_np_tbl[])(PLW *pw) = {
        pl03_nml_p00, pl_atck_move,
    };
    static void (*pl03_nk_tbl[])(PLW *pw) = {
        pl03_nml_k00, pl_atck_move, pl03_nml_k02, pl03_nml_k03, pl_suki_move, pl03_nml_k05, pl03_nml_k06,
    };
    static void (*pl03_sp_tbl[])(PLW *pw) = {
        pl03_sit_p00, pl_atck_move,
    };
    static void (*pl03_sk_tbl[])(PLW *pw) = {
        pl03_sit_k00, pl_atck_move,
    };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl03_np_tbl[pw->routine_3](pw);
        } else {
            pl03_nk_tbl[pw->routine_3](pw);
        }
    } else {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl03_sp_tbl[pw->routine_3](pw);
        } else {
            pl03_sk_tbl[pw->routine_3](pw);
        }
    }
}

/* the punches, near and far, and forward with the heavy */
void pl03_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 56) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->em_target_dist < 56) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 30;
        } else if (pw->em_target_dist < 64) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the kicks, near and far; with the lever forward or back a hop, a step or a jumping kick */
void pl03_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->atck_lever & (KEY_FORWARD | KEY_BACK) && pw->code_ptr->pl_free != 1) {
            pw->routine_3 = 5;
            chr_no = 33;
            pw->jump_flag = 1;
            pw->rate_x = 0x40000;
            pw->rate_gx = 0;
            pw->rate_y = 0x60000;
            pw->rate_gy = -0x8000;
            rate_x_dir(pw);
            break;
        }
        if (pw->em_target_dist < 56) {
            chr_no = 6;
        } else {
            chr_no = 7;
        }
        pl_atck_nml(pw, chr_no);
        pw->sit_grd_req = 1;
        return;
    case 1:
        if (pw->atck_lever & (KEY_FORWARD | KEY_BACK)) {
            pw->routine_3 = 2;
            chr_no = 31;
            ef_jmp_set(pw);
            if (pw->atck_lever & KEY_FORWARD) {
                pw->rate_x = 0x30000;
                pw->rate_gx = -0x1800;
            } else {
                pw->rate_x = -0x30000;
                pw->rate_gx = 0x1800;
            }
            rate_x_dir(pw);
            pl_rate_add_x(pw);
        } else if (pw->em_target_dist < 56) {
            chr_no = 8;
        } else {
            pw->routine_3 = 2;
            pw->rate_x = 0;
            pw->rate_gx = 0;
            ef_jmp_set(pw);
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->atck_lever & (KEY_FORWARD | KEY_BACK) && pw->em_target_dist < 72) {
            pw->routine_3 = 2;
            pw->rate_x = 0;
            pw->rate_gx = 0;
            chr_no = 32;
            ef_jmp_set(pw);
        } else if (pw->em_target_dist < 56) {
            chr_no = 10;
        } else {
            pw->routine_3 = 3;
            pw->jump_flag = 1;
            ef_jmp_set(pw);
            pw->rate_x = 0x60000;
            pw->rate_gx = -0x1000;
            pw->rate_y = 0x20000;
            pw->rate_gy = -0x9C00;
            rate_x_dir(pw);
            pl_rate_add_x(pw);
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

void pl03_nml_k02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr01 == 0) {
            pl_rate_add_x(pw);
        }
        pl_char_move(pw);
        if (pw->trans.chr00) {
            pw->trans.chr00 = 0;
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
    }
}

void pl03_nml_k03(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y < 0 && land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
        pl_char_move(pw);
    }
}

void pl03_nml_k05(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (pw->rate_y < 0 && land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->timer0 = 7;
        pl_char_set(pw, 0, 17);
    }
}

/* crouched a moment after the landing */
void pl03_nml_k06(PLW *pw)
{
    if (--pw->timer0 == 0) {
        pl_to_sit(pw);
    }
}

void pl03_sit_p00(PLW *pw)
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

void pl03_sit_k00(PLW *pw)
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
        pl_atck_nml(pw, 17);
        break;
    }
}

void pl03_jatck_set(PLW *pw)
{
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

/* the Somersault Strike: the move starts but the checks after it still run */
inline static int cmd_strike_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (chg_1318k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 0;
    }
    return 0;
}

/* the Crossfire Blitz */
inline static int cmd_blitz_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (chg_4646k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the Somersault Kick */
inline static int cmd_somersault_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (chg_28k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the Sonic Boom, one on the screen at a time */
inline static int cmd_sonic_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (chg_46p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the taunt */
inline static int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel */
inline static int cmd_gc03_ck(PLW *pw)
{
    if (pw->gc_atck_flag == 1 && cmd_gc_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

void pl03_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_strike_ck(pw)) {
            return;
        }
        if (cmd_blitz_ck(pw)) {
            return;
        }
        if (cmd_somersault_ck(pw)) {
            return;
        }
        if (cmd_sonic_ck(pw)) {
            return;
        }
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
    if (cmd_gc03_ck(pw)) {
        return;
    }
}

/* whether the computer may go on with the move it chose: the Sonic Hurricane becomes the Crossfire Blitz */
int em03_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 5:
        pw->pl_sp_kind = 3;
    case 2:
    case 3:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 4:
        pw->pl_atck_flag = 0;
    case 0:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 1:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

void em03_special(PLW *pw)
{
    pl03_special(pw);
}

/* inlined into em03_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl03_special(PLW *pw)
{
    static void (*pl03_sp_tbl[])(PLW *pw) = {
        pl03_sp0, pl03_sp1, pl03_sp2, pl03_sp3, pl03_sp4, pl03_sp5, pl03_sp6,
    };

    pl03_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

void pl03_sp0(PLW *pw)
{
    static void (*pl03_sp0_tbl[])(PLW *pw) = {
        pl03_sp00, pl03_sp01, pl03_sp02, pl03_sp03,
    };

    pl03_sp0_tbl[pw->routine_3](pw);
}

/* the Somersault Kick */
void pl03_sp00(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pw->jump_flag = 1;
    ef_jmp_set(pw);
    switch (pw->atck_level) {
    case 0:
        pw->rate_y = 0x80000;
        break;
    case 1:
        pw->rate_y = 0x90000;
        break;
    case 2:
        pw->rate_y = 0xA0000;
        break;
    }
    pw->rate_x = 0x18000;
    pw->rate_gx = 0;
    pw->rate_gy = -0x6000;
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level * 2 + 11);
}

void pl03_sp01(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
    }
    pl_char_move(pw);
}

/* in the air the animation moves Guile up and down */
void pl03_sp02(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, pw->atck_level * 2 + 12);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr00) {
            pw->trans.chr00 = 0;
            pw->disp_pos.yy.w.h -= 32;
        }
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
            pw->disp_pos.yy.w.h += 32;
        }
    }
}

void pl03_sp03(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    }
    pl_char_move(pw);
}

void pl03_sp1(PLW *pw)
{
    static void (*pl03_sp1_tbl[])(PLW *pw) = {
        pl03_sp10, pl03_sp11, pl_suki_move,
    };

    pl03_sp1_tbl[pw->routine_3](pw);
}

/* the Sonic Boom */
void pl03_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->pl_guard_req = 1;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 8);
}

void pl03_sp11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl03_00_set(pw, 0);
    }
}

void pl03_sp2(PLW *pw)
{
    static void (*pl03_sp2_tbl[])(PLW *pw) = {
        pl03_sp20, pl03_sp21, pl03_sp22, pl03_sp23, pl03_sp24,
        pl03_sp25, pl03_sp26, pl03_sp27, pl03_sp28, pl03_sp29,
    };

    pw->routine_2 = 8;
    pl03_sp2_tbl[pw->routine_3](pw);
}

/* the Somersault Strike */
void pl03_sp20(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level + 23);
}

void pl03_sp21(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -10, 101);
    }
    pl_char_move(pw);
}

void pl03_sp22(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 >= 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

/* the second somersault only at the heavy level */
void pl03_sp23(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        if (pw->atck_level != 2) {
            pw->routine_3 = 6;
        }
        pw->rate_x = 0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x50000;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
        pl_rate_add_x(pw);
        pw->jump_flag = 1;
    }
    pl_char_move(pw);
}

void pl03_sp24(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 26);
    } else {
        pl_char_move(pw);
    }
}

void pl03_sp25(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->rate_x = 0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x50000;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
        pl_rate_add_x(pw);
    }
    pl_char_move(pw);
}

void pl03_sp26(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y < 0 && land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, pw->atck_level + 27);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

void pl03_sp27(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x18000;
            break;
        case 1:
            pw->rate_x = 0x20000;
            break;
        case 2:
            pw->rate_x = 0x28000;
            break;
        }
        pw->rate_gx = 0;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x6000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

void pl03_sp28(PLW *pw)
{
    if (pw->rate_y > 0) {
        pw->rate_gy = -0x8000;
    }
    pl_rate_add_x(pw);
    pl_rate_add_y(pw);
    if (pw->rate_y < 0 && land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, pw->atck_level + 30);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

void pl03_sp29(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    }
    pl_char_move(pw);
}

void pl03_sp3(PLW *pw)
{
    static void (*pl03_sp3_tbl[])(PLW *pw) = {
        pl03_sp30, pl03_sp31, pl03_sp32, pl03_sp33, pl03_sp34, pl_suki_move,
    };

    pw->routine_2 = 8;
    pl03_sp3_tbl[pw->routine_3](pw);
}

/* the Crossfire Blitz */
void pl03_sp30(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level + 37);
}

void pl03_sp31(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -6, 91);
    }
    pl_char_move(pw);
}

void pl03_sp32(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        if (pw->chr_dir) {
            pw->rate_x = 0x30000;
        } else {
            pw->rate_x = -0x30000;
        }
        pw->rate_y = 0;
        pw->rate_gx = 0;
        pw->rate_gy = 0;
        ef_smoke_attack_set(pw, 16);
    }
}

void pl03_sp33(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        pl_jump_sub(pw);
    }
}

void pl03_sp34(PLW *pw)
{
    pl_char_move(pw);
}

void pl03_sp4(PLW *pw)
{
    static void (*pl03_sp4_tbl[])(PLW *pw) = {
        pl03_sp40, pl_suki_move,
    };

    pl03_sp4_tbl[pw->routine_3](pw);
}

/* the taunt */
void pl03_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    if ((Rnd() & 1) == 0) {
        CpSnd_pl_vo_Req(pw, 16);
    } else {
        CpSnd_pl_vo_Req(pw, 17);
    }
    pl_char_set(pw, 2, 17);
}

void pl03_sp5(PLW *pw)
{
    static void (*pl03_sp5_tbl[])(PLW *pw) = {
        pl03_sp50, pl03_sp51, pl03_sp52, pl03_sp53, pl03_sp54, pl_suki_move,
    };

    pw->routine_2 = 8;
    pl03_sp5_tbl[pw->routine_3](pw);
}

void pl03_sp50(PLW *pw)
{
    pw->routine_3++;
    pw->pl_guard_req = 1;
    pw->atck_level = 2;
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level + 20);
}

void pl03_sp51(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -12, 61);
    }
    pl_char_move(pw);
}

void pl03_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        ef_smoke_attack_set(pw, 16);
    }
}

void pl03_sp53(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl03_00_set(pw, 1);
    }
}

/* the Sonic Hurricane: on until the shot has gone */
void pl03_sp54(PLW *pw)
{
    pl_char_move(pw);
    if (pw->pl_shl_adrs == 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 40);
    }
}

void pl03_sp6(PLW *pw)
{
    static void (*pl03_sp6_tbl[])(PLW *pw) = {
        pl03_sp60, pl_suki_move,
    };

    pl03_sp6_tbl[pw->routine_3](pw);
}

void pl03_sp60(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 33);
}

void pl03_nage(PLW *pw)
{
    static void (*pl03_nage_tbl[])(PLW *pw) = {
        pl03_nage0, pl03_nage1, pl03_nage2, pl03_nage3, pl03_nage4, pl03_nage5, pl_suki_move,
    };
    static void (*pl03_jnage_tbl[])(PLW *pw) = {
        pl03_jnage0, pl03_jnage1, pl03_jnage2,
    };
    static void (*pl03_jnage_tbl_k[])(PLW *pw) = {
        pl03_jnage0, pl03_jnagek1, pl03_jnagek2, pl03_jnagek3, pl_suki_move,
    };

    if (pw->atck_status) {
        if (pw->nage_status == 0) {
            pl03_jnage_tbl[pw->routine_3](pw);
        } else {
            pl03_jnage_tbl_k[pw->routine_3](pw);
        }
        catch_hosei0(pw);
    } else {
        pl03_nage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    }
}

void pl03_nage0(PLW *pw)
{
    if (pw->nage_status == 0) {
        pw->routine_3 = 2;
        pl_char_set(pw, 2, 0);
        pw->chr_dir ^= 1;
    } else if (pw->nage_status == 1) {
        pw->routine_3 = 4;
        pl_char_set(pw, 2, 1);
    }
}

void pl03_nage1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl03_nage2(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 80);
    }
    pl_char_move(pw);
}

void pl03_nage3(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl03_nage4(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_dm_calc(pw, 82);
        pw->scr_stop_req = 0;
        cam_shake_set(0);
        ef_sp_gr_hit_set(pw, -112, 0);
    }
    pl_char_move(pw);
}

void pl03_nage5(PLW *pw)
{
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        catch_out(pw, 81);
    }
    pl_char_move(pw);
}

/* the throws in the air: the computer turns to the middle of the stage, a player by holding back */
static void pl03_jnage0(PLW *pw)
{
    pw->routine_3++;
    if (pw->nage_status == 0) {
        pl_char_set(pw, 2, 2);
    } else {
        pl_char_set(pw, 2, 3);
    }
    if (pw->pl_enemy_flag) {
        if (pw->chr_dir) {
            if (pw->disp_pos.xx.w.h > scroll_work.pos.xx.w.h) {
                pw->chr_dir = 0;
            }
        } else if (pw->disp_pos.xx.w.h < scroll_work.pos.xx.w.h) {
            pw->chr_dir = 1;
        }
    } else if (pw->pl_sp_buff.new & KEY_BACK) {
        pw->chr_dir ^= 1;
    }
    pl_char_move(pw);
}

static void pl03_jnage1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 83);
    }
    pl_char_move(pw);
}

static void pl03_jnage2(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_sit(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl03_jnagek1(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->rate_gx = 0;
        pw->rate_x = 0;
        pw->rate_y = 0;
    }
    pl_char_move(pw);
}

/* the throw in the air with a kick: down together onto the floor */
static void pl03_jnagek2(PLW *pw)
{
    pl_rate_add_y(pw);
    if (pw->rate_y < 0 && land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pl_land_sd(pw);
        land_pos_set(pw);
        pw->jump_flag = 0;
        catch_dm_calc(pw, 86);
        catch_dm_calc(pw, 85);
        pl_char_set(pw, 2, 4);
        ef_phit_set(pw, -21, 72);
        ef_sp_gr_hit_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

static void pl03_jnagek3(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 84);
    }
    pl_char_move(pw);
}
