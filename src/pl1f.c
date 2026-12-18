/* Felicia: its wins, entrance, normal and special moves, super and throws. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "check.h"
#include "eft.h"
#include "scroll.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "pl1f.h"
#include "pshl1f.h"
#include "pshl1f_phm.h"
#include "pls1f.h"
#include "efct1f.h"

static void pl1f_win0(PLW *pw);
static void pl1f_win1(PLW *pw);
static void pl1f_win2(PLW *pw);
static void pl1f_win3(PLW *pw);
static void pl1f_appear0(PLW *pw);
static void pl1f_appear1(PLW *pw);
static void pl1f_nml_p00(PLW *pw);
static void pl1f_nml_k00(PLW *pw);
static void pl1f_sit_p00(PLW *pw);
static void pl1f_sit_k00(PLW *pw);
static void pl1f_jatck00(PLW *pw);
static int cmd_oiuchi_ck(PLW *pw);
static int cmd_tt_ck(PLW *pw);
static int cmd_phm_ck(PLW *pw);
static void pl1f_sp0(PLW *pw);
static void pl1f_sp00(PLW *pw);
static void pl1f_sp01(PLW *pw);
static void pl1f_sp02(PLW *pw);
static void pl1f_sp1(PLW *pw);
static void pl1f_sp10(PLW *pw);
static void pl1f_sp11(PLW *pw);
static void pl1f_sp12(PLW *pw);
static void pl1f_sp13(PLW *pw);
static void pl1f_sp14(PLW *pw);
static void pl1f_sp15(PLW *pw);
static void pl1f_sp2(PLW *pw);
static void pl1f_sp20(PLW *pw);
static void pl1f_sp21(PLW *pw);
static void pl1f_sp22(PLW *pw);
static void pl1f_sp23(PLW *pw);
static void pl1f_sp24(PLW *pw);
static void pl1f_sp25(PLW *pw);
static void pl1f_sp3(PLW *pw);
static void pl1f_sp30(PLW *pw);
static void pl1f_sp31(PLW *pw);
static void pl1f_sp32(PLW *pw);
static void pl1f_sp33(PLW *pw);
static void pl1f_sp4(PLW *pw);
static void pl1f_sp40(PLW *pw);
static void pl1f_sp41(PLW *pw);
static void pl1f_sp42(PLW *pw);
static void pl1f_sp43(PLW *pw);
static void pl1f_sp44(PLW *pw);
static void pl1f_sp45(PLW *pw);
static void pl1f_sp46(PLW *pw);
static void pl1f_sp5(PLW *pw);
static void pl1f_sp50(PLW *pw);
static void pl1f_sp51(PLW *pw);
static void pl1f_sp52(PLW *pw);
static void pl1f_sp53(PLW *pw);
static void pl1f_sp54(PLW *pw);
static void pl1f_sp55(PLW *pw);
static void pl1f_sp6(PLW *pw);
static void pl1f_sp60(PLW *pw);
static void pl1f_sp61(PLW *pw);
static void pl1f_sp62(PLW *pw);
static void pl1f_sp63(PLW *pw);
static void pl1f_sp64(PLW *pw);
static void pl1f_sp65(PLW *pw);
static void pl1f_sp66(PLW *pw);
static void pl1f_sp7(PLW *pw);
static void pl1f_sp70(PLW *pw);
static void pl1f_sp71(PLW *pw);
static void pl1f_sp8(PLW *pw);
static void pl1f_sp80(PLW *pw);
static void pl1f_sp81(PLW *pw);
static void pl1f_sp82(PLW *pw);
static void pl1f_sp83(PLW *pw);
static void pl1f_sp84(PLW *pw);
static void pl1f_sp85(PLW *pw);
static void pl1f_sp86(PLW *pw);
static void pl1f_sp87(PLW *pw);
static void pl1f_spa(PLW *pw);
static void pl1f_spa0(PLW *pw);
static void pl1f_spa1(PLW *pw);
static void pl1f_spb(PLW *pw);
static void pl1f_spb0(PLW *pw);
static void pl1f_spb2(PLW *pw);
static void pl1f_spb3(PLW *pw);
static void pl1f_spb4(PLW *pw);
static void pl1f_spb5(PLW *pw);
static void pl1f_pnage0(PLW *pw);
static void pl1f_pnage1(PLW *pw);
static void pl1f_pnage2(PLW *pw);
static void pl1f_pnage3(PLW *pw);
static void pl1f_knage0(PLW *pw);
static void pl1f_knage1(PLW *pw);
static void pl1f_knage2(PLW *pw);
static void pl1f_knage3(PLW *pw);
static void pl1f_knage4(PLW *pw);
static void pl1f_knage5(PLW *pw);
static void pl1f_jnage0(PLW *pw);
static void pl1f_jnage1(PLW *pw);
static void pl1f_jnage2(PLW *pw);

void pl1f_init(PLW *pw)
{
    pw->blade_use = 1;
    efct1f_set(pw);
}

void pl1f_win(PLW *pw)
{
    static void (*pl1f_win_tbl[4])(PLW *) = { pl1f_win0, pl1f_win1, pl1f_win2, pl1f_win3 };

    pl1f_win_tbl[pw->routine_3](pw);
}

static void pl1f_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl1f_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

/* The pose by the win's kind; the first three face the screen's middle. */
static void pl1f_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };
    unsigned char win_no;

    pw->routine_3++;
    win_no = win_chr_tbl[pw->win_pause_no];
    switch (win_no) {
    case 1:
    case 2:
        if (pw->disp_pos.xx.w.h > scroll_work.pos.xx.w.h) {
            pw->chr_dir = 1;
        } else {
            pw->chr_dir = 0;
        }
        break;
    }
    pl_char_set(pw, 0, win_no + 44);
}

static void pl1f_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl1f_appear(PLW *pw)
{
    static void (*pl1f_appear_tbl[2])(PLW *) = { pl1f_appear0, pl1f_appear1 };

    pl1f_appear_tbl[pw->routine_3](pw);
}

/* The entrance: the button held picks it, or a coin toss for the computer or for none. */
static void pl1f_appear0(PLW *pw)
{
    short rnd_no;
    PLW *em = pw->vs_player;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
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
    case 3:
    default:
        pl_char_set(pw, 0, 36);
        break;
    case 1:
    case 4:
        pl_char_set(pw, 0, 84);
        break;
    case 2:
    case 5:
        pl_char_set(pw, 0, 81);
        break;
    }
}

static void pl1f_appear1(PLW *pw)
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

void pl1f_atck(PLW *pw)
{
    static void (*pl1f_np_tbl[2])(PLW *) = { pl1f_nml_p00, pl_atck_move };
    static void (*pl1f_nk_tbl[2])(PLW *) = { pl1f_nml_k00, pl_atck_move };
    static void (*pl1f_sp_tbl[2])(PLW *) = { pl1f_sit_p00, pl_atck_move };
    static void (*pl1f_sk_tbl[2])(PLW *) = { pl1f_sit_k00, pl_atck_move };
    static void (*pl1f_jatck_tbl[1])(PLW *) = { pl1f_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl1f_np_tbl[pw->routine_3](pw);
        } else {
            pl1f_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl1f_sp_tbl[pw->routine_3](pw);
        } else {
            pl1f_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl1f_jatck_tbl[pw->routine_3](pw);
    }
}

/* The standing punches: near or far by the distance. */
static void pl1f_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 36) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->em_target_dist < 36) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->em_target_dist < 32) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* The standing kicks: near or far by the distance. The near light kick can be blocked low into. */
static void pl1f_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 36) {
            pl_atck_nml(pw, 6);
            pw->sit_grd_req = 1;
            return;
        }
        chr_no = 7;
        break;
    case 1:
        if (pw->em_target_dist < 36) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->em_target_dist < 36) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl1f_sit_p00(PLW *pw)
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

static void pl1f_sit_k00(PLW *pw)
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

static void pl1f_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* The jumping attacks: straight up or sideways (dir). */
void pl1f_jatck_set(PLW *pw)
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

/* special move 5, the super: 632146P with two punches */
inline static int cmd_super_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    cw->pl_sw_flag = 1;
    if (cmd_632146p_check(pw, cw) == 1 && cmd_PP_check(pw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 4: 63214K */
inline static int cmd_63214k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    cw->pl_sw_flag = 1;
    if (cmd_63214k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_kick(pw, cw);
        if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

/* special move 3: 623P */
inline static int cmd_623p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    cw->pl_sw_flag = 1;
    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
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

/* special move 2: 421K */
inline static int cmd_421k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    cw->pl_sw_flag = 1;
    if (cmd_421k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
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

/* special move 1: 236P */
inline static int cmd_236p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    cw->pl_sw_flag = 1;
    if (cmd_236p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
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

/* special move 10: 236K */
inline static int cmd_236k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[10];

    cw->pl_sw_flag = 1;
    if (cmd_236k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 10;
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

/* special move 0: 22K with two kicks, while the super gauge is under 240 */
inline static int cmd_22k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    cw->pl_sw_flag = 1;
    if (pw->sp_gauge < 240 && cmd_22k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1 && cmd_KK_check(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        return 1;
    }
    return 0;
}

/* special move 11, the taunt */
inline static int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 11;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

void pl1f_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_super_ck(pw)) {
            return;
        }
        if (cmd_phm_ck(pw)) {
            return;
        }
        if (cmd_63214k_ck(pw)) {
            return;
        }
        if (cmd_623p_ck(pw)) {
            return;
        }
        if (cmd_421k_ck(pw)) {
            return;
        }
        if (cmd_236p_ck(pw)) {
            return;
        }
        if (cmd_236k_ck(pw)) {
            return;
        }
        if (cmd_22k_ck(pw)) {
            return;
        }
        if (cmd_tt_ck(pw)) {
            return;
        }
        if (cmd_oiuchi_ck(pw)) {
            return;
        }
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
    cmd_gc1f_ck(pw);
}

/* the guard cancel: 421K while guarding */
int cmd_gc1f_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    cw->pl_sw_flag = 1;
    if (pw->gc_atck_flag == 1 && cmd_421k_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_gc_set(pw);
        pl_sp_kick(pw, cw);
        if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

/* Whether the computer may use special move pl_sp_kind now. */
int em1f_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_sp_kind) {
    case 0:
        pw->pl_atck_flag = 0;
        if (pw->sp_gauge < 240) {
            return 1;
        }
        break;
    case 4:
    case 11:
        pw->pl_atck_flag = 0;
    case 1:
    case 2:
    case 3:
    case 10:
        em_es_checker(pw);
        return 1;
    case 5:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 6:
        if (pw->pl_shl_cnt == 0 && pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 7:
    case 8:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 9:
        return 0;
    }
    return 0;
}

/* special move 6, the phantoms' super: 632146K with two kicks, with none of its shots out. The kicks held set its
   strength. */
static int cmd_phm_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    cw->pl_sw_flag = 1;
    if (cmd_632146k_check(pw, cw) == 1 && cmd_KK_check(pw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 &&
        super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        switch (pw->atck_lever & KEY_KICK) {
        case KEY_LK | KEY_MK:
        default:
            pw->atck_level = 0;
            break;
        case KEY_LK | KEY_HK:
            pw->atck_level = 1;
            break;
        case KEY_MK | KEY_HK:
        case KEY_KICK:
            pw->atck_level = 2;
            break;
        }
        return 1;
    }
    return 0;
}

/* special move 7: 22P */
static int cmd_tt_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    cw->pl_sw_flag = 1;
    if (cmd_22p_check(pw, cw) == 1 && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 7;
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

/* special move 8, the hit on the downed: up and a kick */
static int cmd_oiuchi_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    cw->pl_sw_flag = 1;
    if (pw->pl_sw_buff.new & KEY_UP && pw->pl_sw_buff.on & KEY_KICK && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 8;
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

void em1f_special(PLW *pw)
{
    pl1f_special(pw);
}

/* inlined into em1f_special, and kept whole for the special-move table in pldef; kind 9 is 2 again */
#pragma auto_inline on
void pl1f_special(PLW *pw)
{
    static void (*pl1f_sp_tbl[12])(PLW *) = {
        pl1f_sp0, pl1f_sp1, pl1f_sp2, pl1f_sp3, pl1f_sp4, pl1f_sp5,
        pl1f_sp6, pl1f_sp7, pl1f_sp8, pl1f_sp2, pl1f_spa, pl1f_spb,
    };

    pl1f_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* special move 0: charging the super gauge while two kicks are held */
static void pl1f_sp0(PLW *pw)
{
    static void (*pl1f_sp0_tbl[3])(PLW *) = { pl1f_sp00, pl1f_sp01, pl1f_sp02 };

    pl1f_sp0_tbl[pw->routine_3](pw);
}

/* The computer charges for a random time, timer1. */
static void pl1f_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 3;
    pw->timer1 = 0;
    if (pw->pl_enemy_flag) {
        pw->timer1 = (Rnd() & 31) * 16;
    }
    pw->sp_gauge_ptr = 0;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 4);
}

/* whether the charge goes on: two kicks held, or for the computer its time left with the opponent not close */
inline static int charge_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0) {
        if ((pw->pl_sw_buff.new & (KEY_LK | KEY_MK)) == (KEY_LK | KEY_MK)) {
            return 1;
        }
        if ((pw->pl_sw_buff.new & (KEY_LK | KEY_HK)) == (KEY_LK | KEY_HK)) {
            return 1;
        }
        if ((pw->pl_sw_buff.new & (KEY_MK | KEY_HK)) == (KEY_MK | KEY_HK)) {
            return 1;
        }
    } else if (--pw->timer1 >= 0 && pw->em_target_dist > 64) {
        return 1;
    }
    return 0;
}

/* Every timer0 frames the gauge gains a point; the wait shortens as the charge goes on. It stops at 240, or when a
   demo's time is up. */
static void pl1f_sp01(PLW *pw)
{
    short sp_gauge_tbl[16] = { 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3 };

    pl_char_move(pw);
    if (pw->sp_gauge < 240 && !(Sys->game_demo_flag && Sys->here_busy_flag && Sys->time_over_flag) &&
        charge_ck(pw) == 1) {
        if (--pw->timer0 == 0) {
            pw->sp_gauge_ptr++;
            if (pw->sp_gauge_ptr == 16) {
                pw->sp_gauge_ptr = 15;
            }
            pw->timer0 = sp_gauge_tbl[pw->sp_gauge_ptr];
            super_add(pw, 1);
        }
        return;
    }
    pw->routine_3++;
    pl_char_set(pw, 2, 5);
}

static void pl1f_sp02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 1: a rush forward that speeds up to a cap; a punch follows it up */
static void pl1f_sp1(PLW *pw)
{
    static void (*pl1f_sp1_tbl[6])(PLW *) = { pl1f_sp10, pl1f_sp11, pl1f_sp12, pl1f_sp13, pl1f_sp14, pl1f_sp15 };

    pl1f_sp1_tbl[pw->routine_3](pw);
}

/* timer1 is how many hits it takes before it bounces off */
static void pl1f_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 30;
    pw->hit_flag = 0;
    pw->chain_sw_buff = 0;
    pw->rate_x = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -27, 29, 0);
    } else {
        super_add(pw, 4);
    }
    switch (pw->atck_level) {
    case 0:
        pw->timer1 = 1;
        pw->rate_gx = 0x10000;
        PL1F_LW(pw)->rate_x_max = 0x80000;
        break;
    case 1:
        pw->timer1 = 1;
        pw->rate_gx = 0x10000;
        PL1F_LW(pw)->rate_x_max = 0xA0000;
        break;
    case 2:
        pw->timer1 = 1;
        pw->rate_gx = 0x10000;
        PL1F_LW(pw)->rate_x_max = 0xC0000;
        break;
    case 3:
        pw->timer1 = 4;
        pw->rate_gx = 0x18000;
        PL1F_LW(pw)->rate_x_max = 0xE0000;
        break;
    }
    pl_char_set(pw, 2, pw->atck_level * 4 + 6);
}

/* A punch follows a hit up (sp12); the last hit, or a hit without one, bounces it off (sp14). It stops after timer0
   frames (sp13). */
static void pl1f_sp11(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        if (pw->hit_flag) {
            pw->dir = pw->hit_flag;
            pw->hit_flag = 0;
            if (pw->pl_enemy_flag == 0) {
                if (pw->chain_sw_buff & KEY_PUNCH) {
                    pw->routine_3++;
                    pl_char_set(pw, 2, pw->atck_level * 4 + 7);
                    return;
                }
            } else {
                pw->routine_3++;
                pl_char_set(pw, 2, pw->atck_level * 4 + 7);
                return;
            }
            if (--pw->timer1 <= 0) {
                pw->routine_3 = 4;
                pw->jump_flag = 1;
                if (pw->dir == 1) {
                    pw->rate_x = 0xC000;
                } else {
                    pw->rate_x = 0;
                }
                if (pw->chr_dir) {
                    pw->rate_x = -pw->rate_x;
                }
                pw->rate_gx = 0;
                pw->rate_y = 0xC0000;
                pw->rate_gy = -0xE000;
                rate_x_dir(pw);
                pl_char_set(pw, 2, pw->atck_level * 4 + 8);
                return;
            }
        } else {
            if (pw->pl_enemy_flag == 0 && pw->pl_sw_buff.on & KEY_PUNCH) {
                pw->routine_3++;
                pl_char_set(pw, 2, pw->atck_level * 4 + 7);
                return;
            }
            if (--pw->timer0 <= 0) {
                pw->routine_3 = 5;
                pl_char_set(pw, 2, pw->atck_level * 4 + 9);
                return;
            }
            if (PL1F_LW(pw)->rate_x_max < pw->rate_x) {
                pw->rate_x = PL1F_LW(pw)->rate_x_max;
            }
            if (pw->chr_dir) {
                pw->disp_pos.xx.l += pw->rate_x;
            } else {
                pw->disp_pos.xx.l -= pw->rate_x;
            }
            pw->rate_x += pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

/* the follow-up: a leap, by the strength */
static void pl1f_sp12(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_gx = -0x5800;
        pw->rate_gy = -0x8000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x40000;
            pw->rate_y = 0x60000;
            break;
        case 1:
            pw->rate_x = 0x60000;
            pw->rate_y = 0x80000;
            break;
        case 2:
            pw->rate_x = 0x78000;
            pw->rate_y = 0xA0000;
            break;
        case 3:
            pw->rate_x = 0x90000;
            pw->rate_y = 0xC0000;
            break;
        }
    }
    pl_char_move(pw);
}

/* moves it forward by rate_x, slowing by rate_gx to a stop */
inline static void rush_move(PLW *pw)
{
    if (pw->chr_dir) {
        pw->disp_pos.xx.l += pw->rate_x;
    } else {
        pw->disp_pos.xx.l -= pw->rate_x;
    }
    pw->rate_x += pw->rate_gx;
    if (pw->rate_x <= 0) {
        pw->rate_x = 0;
        pw->rate_gx = 0;
    }
}

static void pl1f_sp13(PLW *pw)
{
    rush_move(pw);
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level * 4 + 9);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp14(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level * 4 + 9);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp15(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special moves 2 and 9: a leap straight up that comes down in an arc forward; a hit on the way down bounces it */
static void pl1f_sp2(PLW *pw)
{
    static void (*pl1f_sp2_tbl[6])(PLW *) = { pl1f_sp20, pl1f_sp21, pl1f_sp22, pl1f_sp23, pl1f_sp24, pl1f_sp25 };

    pl1f_sp2_tbl[pw->routine_3](pw);
}

static void pl1f_sp20(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 8, 57, 0);
    } else {
        super_add(pw, 4);
    }
    pw->hit_flag = 0;
    pw->no_hit_back = 1;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->timer0 = 0;
    switch (pw->atck_level) {
    case 0:
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x9000;
        break;
    case 1:
        pw->rate_y = 0x90000;
        pw->rate_gy = -0x9000;
        break;
    case 2:
        pw->rate_y = 0xB8000;
        pw->rate_gy = -0xB000;
        break;
    case 3:
        pw->rate_y = 0xE0000;
        pw->rate_gy = -0xF800;
        break;
    }
    if (pw->pl_sp_kind == 2) {
        pl_char_set(pw, 2, pw->atck_level * 4 + 22);
    } else {
        pl_char_set(pw, 2, pw->atck_level + 38);
    }
}

static void pl1f_sp21(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
    }
    pl_char_move(pw);
}

/* at the top it turns down and forward */
static void pl1f_sp22(PLW *pw)
{
    rush_move(pw);
    pl_rate_add_y(pw);
    if (pw->rate_y <= 0) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pw->no_hit_back = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x38000;
            pw->rate_gx = 0x5900;
            pw->rate_y = -0x1C000;
            pw->rate_gy = -0x2E00;
            break;
        case 1:
            pw->rate_x = 0x40000;
            pw->rate_gx = 0x6600;
            pw->rate_y = -0x20000;
            pw->rate_gy = -0x3300;
            break;
        case 2:
            pw->rate_x = 0x48000;
            pw->rate_gx = 0x7300;
            pw->rate_y = -0x24000;
            pw->rate_gy = -0x3A00;
            break;
        case 3:
            pw->rate_x = 0x40000;
            pw->rate_gx = 0x7300;
            pw->rate_y = -0x1E000;
            pw->rate_gy = -0x3A00;
            break;
        }
        PL1F_LW(pw)->rate_x_max = pw->rate_x * 2;
        PL1F_LW(pw)->rate_y_max = pw->rate_y * 2;
        pl_char_set(pw, 2, pw->atck_level * 4 + 23);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp23(PLW *pw)
{
    rush_move(pw);
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 5;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level * 4 + 25);
    } else if (pw->hit_flag) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pl_char_set(pw, 2, pw->atck_level * 4 + 24);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp24(PLW *pw)
{
    rush_move(pw);
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level * 4 + 25);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp25(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 3: a hop; at the strongest it throws its shot, else it raises a burst (pls1f) */
static void pl1f_sp3(PLW *pw)
{
    static void (*pl1f_sp3_tbl[4])(PLW *) = { pl1f_sp30, pl1f_sp31, pl1f_sp32, pl1f_sp33 };

    pl1f_sp3_tbl[pw->routine_3](pw);
}

static void pl1f_sp30(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        pshl1f_set(pw, 0);
        pw->pl_shl_cnt++;
        especial_calc(pw);
        ef_vesex_set(pw, -9, 53, 0);
    } else {
        pls1f_set(pw, 0);
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level * 2 + 58);
}

/* The animation's chr00 steps it back. */
static void pl1f_sp31(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->timer0 = 12;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x40000;
            pw->rate_gx = -0x800;
            pw->rate_y = 0;
            pw->rate_gy = 0;
            break;
        case 1:
            pw->rate_x = 0x48000;
            pw->rate_gx = -0x200;
            pw->rate_y = 0x30000;
            pw->rate_gy = -0x4000;
            break;
        case 2:
            pw->rate_x = 0x78000;
            pw->rate_gx = -0x800;
            pw->rate_y = 0x40000;
            pw->rate_gy = -0x4000;
            break;
        case 3:
            pw->rate_x = 0x10000;
            pw->rate_gx = 0;
            pw->rate_y = 0x70000;
            pw->rate_gy = -0x4000;
            break;
        }
    }
    pl_char_move(pw);
    if (pw->trans.chr00) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h -= pw->trans.chr00;
        } else {
            pw->disp_pos.xx.w.h += pw->trans.chr00;
        }
        pw->trans.chr00 = 0;
    }
}

/* The weakest stays on the ground for timer0 frames; the others land. */
static void pl1f_sp32(PLW *pw)
{
    short next = 0;

    rush_move(pw);
    if (pw->atck_level) {
        pl_rate_add_y(pw);
        if (land_pos_ck(pw) == 1) {
            next++;
        }
    } else if (--pw->timer0 <= 0) {
        next++;
    }
    if (next) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level * 2 + 59);
    } else {
        pl_char_move(pw);
    }
}

/* The animation's chr00 steps it forward. */
static void pl1f_sp33(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    pl_char_move(pw);
    if (pw->trans.chr00) {
        if (pw->chr_dir == 0) {
            pw->disp_pos.xx.w.h -= pw->trans.chr00;
        } else {
            pw->disp_pos.xx.w.h += pw->trans.chr00;
        }
        pw->trans.chr00 = 0;
    }
}

/* special move 4: a grab that carries the opponent up and slams them down */
static void pl1f_sp4(PLW *pw)
{
    static void (*pl1f_sp4_tbl[7])(PLW *) = { pl1f_sp40, pl1f_sp41, pl1f_sp42, pl1f_sp43, pl1f_sp44, pl1f_sp45, pl1f_sp46 };

    pl1f_sp4_tbl[pw->routine_3](pw);
}

static void pl1f_sp40(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -45, 58, 0);
    }
    pl_char_set(pw, 2, 50);
}

/* The animation's chr01 is the grab; missed, it plays out (sp42). */
static void pl1f_sp41(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (catch_check(pw, 44) == 1) {
            pw->routine_3 = 3;
            if (pw->atck_level != 3) {
                super_add(pw, 8);
            }
            ok_catch(pw);
            pw->scr_stop_req = 1;
            pw->jump_flag = 1;
            pl_char_move(pw);
            catch_hosei1(pw);
            pl_catch_sd(pw);
        } else {
            pw->routine_3++;
            pl_char_set(pw, 2, 51);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp42(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp43(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 53);
        } else {
            pl_char_set(pw, 2, 52);
        }
    } else {
        pl_char_move(pw);
    }
    catch_hosei1(pw);
}

/* The animation's chr01 above 0 deals the damage; below 0 they land, 100 pixels on. */
static void pl1f_sp44(PLW *pw)
{
    if (pw->trans.chr01 > 0) {
        pw->trans.chr01 = 0;
        if (pw->atck_level == 3) {
            catch_dm_calc(pw, 47);
        } else {
            catch_dm_calc(pw, 46);
        }
    }
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->scr_stop_req = 0;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 100;
        } else {
            pw->disp_pos.xx.w.h -= 100;
        }
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        catch_hosei0(pw);
    } else {
        catch_hosei1(pw);
    }
}

static void pl1f_sp45(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pw->atck_level == 3) {
            catch_out(pw, 45);
        } else {
            catch_out(pw, 44);
        }
    }
    pl_char_move(pw);
    catch_hosei0(pw);
}

static void pl1f_sp46(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 5, the super: a rush; a hit lands it beside the opponent for a flurry, then a leap */
static void pl1f_sp5(PLW *pw)
{
    static void (*pl1f_sp5_tbl[6])(PLW *) = { pl1f_sp50, pl1f_sp51, pl1f_sp52, pl1f_sp53, pl1f_sp54, pl1f_sp55 };

    pw->routine_2 = 8;
    pl1f_sp5_tbl[pw->routine_3](pw);
}

static void pl1f_sp50(PLW *pw)
{
    pw->routine_3++;
    pw->muteki_timer = 8;
    pw->hit_flag = 0;
    pw->timer0 = 40;
    pw->rate_x = 0x50000;
    pw->rate_gx = 0xC000;
    PL1F_LW(pw)->rate_x_max = 0xD0000;
    combo_calc(pw);
    pl_char_set(pw, 2, 54);
    ef_vesex_set(pw, -27, 29, 1);
}

/* A hit puts it 56 pixels in front of the opponent; a blocked one bounces it off (sp54). It stops after timer0
   frames (sp53). The animation's chr00 steps it 32 pixels. */
static void pl1f_sp51(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01 == 0) {
        if (pw->hit_flag) {
            if (pw->hit_flag > 0) {
                pw->routine_3++;
                pw->hit_flag = 0;
                pw->chr_dir = pw->pl_chr_dir;
                if (pw->chr_dir) {
                    pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h - 56;
                } else {
                    pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h + 56;
                }
                land_pos_set(em);
                pl_char_set(pw, 2, 55);
            } else {
                pw->routine_3 = 3;
                pw->jump_flag = 1;
                pw->rate_x = 0;
                pw->rate_gx = 0;
                pw->rate_y = 0xC0000;
                pw->rate_gy = -0xE000;
                rate_x_dir(pw);
                pl_char_set(pw, 2, 56);
            }
        } else if (--pw->timer0 <= 0) {
            pw->routine_3 = 5;
            pl_char_set(pw, 2, 57);
        } else {
            if (PL1F_LW(pw)->rate_x_max < pw->rate_x) {
                pw->rate_x = PL1F_LW(pw)->rate_x_max;
            }
            if (pw->chr_dir) {
                pw->disp_pos.xx.l += pw->rate_x;
            } else {
                pw->disp_pos.xx.l -= pw->rate_x;
            }
            pw->rate_x += pw->rate_gx;
        }
    }
    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 32;
        } else {
            pw->disp_pos.xx.w.h -= 32;
        }
    }
}

/* the flurry; with no hit it ends at the animation's mark, else it leaps */
static void pl1f_sp52(PLW *pw)
{
    if (pw->hit_flag == 0 && pw->trans.chr01 < 0) {
        pl_to_normal(pw);
        return;
    }
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x80000;
        pw->rate_gx = -0x5800;
        pw->rate_y = 0xB0000;
        pw->rate_gy = -0x8000;
    }
    pl_char_move(pw);
}

/* The animation's chr00 shifts it: 1 a little back and up, else higher up. */
static void pl1f_sp53(PLW *pw)
{
    rush_move(pw);
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 5;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 57);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr00) {
            if (pw->trans.chr00 == 1) {
                if (pw->chr_dir == 0) {
                    pw->disp_pos.xx.w.h += 4;
                } else {
                    pw->disp_pos.xx.w.h -= 4;
                }
                pw->disp_pos.yy.w.h += 20;
            } else {
                pw->disp_pos.yy.w.h += 38;
            }
            pw->trans.chr00 = 0;
        }
    }
}

static void pl1f_sp54(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 57);
    }
}

static void pl1f_sp55(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 6, the phantoms' super: an opening shot; a hit sends its four phantoms (pshl1f_phm) in */
static void pl1f_sp6(PLW *pw)
{
    static void (*pl1f_sp6_tbl[7])(PLW *) = { pl1f_sp60, pl1f_sp61, pl1f_sp62, pl1f_sp63, pl1f_sp64, pl1f_sp65, pl1f_sp66 };

    pw->routine_2 = 8;
    pl1f_sp6_tbl[pw->routine_3](pw);
}

/* The computer picks the weakest or the strongest. */
static void pl1f_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->scr_stop_req = 1;
    PL1F_LW(pw)->phm_cue = 0;
    PL1F_LW(pw)->phm_start = 0;
    PL1F_LW(pw)->phm_end = 0;
    PL1F_LW(pw)->phm_miss = 0;
    pw->shl_hit_flag = 0;
    pw->timer0 = 64;
    if (pw->pl_enemy_flag) {
        if (Rnd() & 1) {
            pw->atck_level = 0;
        } else {
            pw->atck_level = 2;
        }
    }
    pshl1f_phm_set(pw, 0);
    pshl1f_phm_set(pw, 1);
    pshl1f_phm_set(pw, 2);
    pshl1f_phm_set(pw, 3);
    combo_calc(pw);
    pl_char_set(pw, 2, 66);
    ef_vesex_set(pw, 11, 70, 1);
}

/* The opener hit: the phantoms set off and the opponent is put on the ground. It missed, or a phantom did: they
   go, and it waits for the last to end. */
static void pl1f_sp61(PLW *pw)
{
    PLW *em = pw->vs_player;
    short phm_miss = 0;

    if (pw->shl_hit_flag) {
        if (!(Sys->game_demo_flag && Sys->here_busy_flag && Sys->time_over_flag)) {
            if (pw->shl_hit_flag > 0) {
                pw->routine_3++;
                PL1F_LW(pw)->phm_start = 1;
                pw->timer0 = 23;
                pl_char_set(pw, 2, 67);
                em->disp_pos.yy.w.h = em->land_pos;
                return;
            }
            phm_miss++;
        } else {
            phm_miss++;
        }
    }
    if (PL1F_LW(pw)->phm_miss || phm_miss) {
        if (phm_miss) {
            CpSnd_pl_vo_Req(pw, 0x24);
            pw->pl_atck_flag = 0;
        }
        pw->routine_3 = 6;
        PL1F_LW(pw)->phm_start = -1;
    }
    if (PL1F_LW(pw)->phm_end) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp62(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        PL1F_LW(pw)->phm_cue = 1;
        pw->timer0 = 60;
        pw->timer1 = 12;
        pls1f_noroi_set(pw);
        pl_smoke_sd(em);
    }
}

/* the marks about the opponent every 12 frames, then the strike cue */
static void pl1f_sp63(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        PL1F_LW(pw)->phm_cue = -1;
        pw->timer0 = 24;
        pl_char_set(pw, 2, 68);
        pls1f_noroi_set(pw);
    } else {
        pl_char_move(pw);
        if (--pw->timer1 <= 0) {
            pw->timer1 = 12;
            pls1f_noroi_set(pw);
        }
    }
}

static void pl1f_sp64(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        catch_out(pw, 103);
        PL1F_LW(pw)->phm_cue = 0;
    }
}

static void pl1f_sp65(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp66(PLW *pw)
{
    if (PL1F_LW(pw)->phm_end) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 7: a hit on the downed opponent */
static void pl1f_sp7(PLW *pw)
{
    static void (*pl1f_sp7_tbl[2])(PLW *) = { pl1f_sp70, pl1f_sp71 };

    pl1f_sp7_tbl[pw->routine_3](pw);
}

static void pl1f_sp70(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 43);
        ef_vesex_set(pw, -44, 7, 0);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, 42);
    }
}

static void pl1f_sp71(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 8: a leap onto the downed opponent; the strongest bounces and comes down again */
static void pl1f_sp8(PLW *pw)
{
    static void (*pl1f_sp8_tbl[8])(PLW *) = {
        pl1f_sp80, pl1f_sp81, pl1f_sp82, pl1f_sp83, pl1f_sp84, pl1f_sp85, pl1f_sp86, pl1f_sp87,
    };

    pl1f_sp8_tbl[pw->routine_3](pw);
}

static void pl1f_sp80(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 45);
        ef_vesex_set(pw, -8, 61, 0);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, 44);
    }
}

/* the leap: far enough to land 40 pixels past the opponent's distance in 32 frames' worth */
static void pl1f_sp81(PLW *pw)
{
    int pos;

    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->hit_flag = 0;
        pos = (pw->em_target_dist + 40) << 16;
        pos >>= 5;
        if (pw->chr_dir == 0) {
            pos = -pos;
        }
        pw->rate_x = pos;
        pw->rate_gx = 0;
        pw->rate_y = 0xD0000;
        pw->rate_gy = -0xD000;
    } else {
        pl_char_move(pw);
    }
}

/* A hit puts it just above the opponent. */
static void pl1f_sp82(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->hit_flag) {
        pw->routine_3++;
        pw->hs_timer = 10;
        pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        pw->disp_pos.yy.w.h = em->disp_pos.yy.w.h + 16;
        pl_char_set(pw, 2, 46);
    } else {
        pl_rate_add(pw);
        pl_char_move(pw);
        if (land_pos_ck(pw) == 1) {
            land_pos_set(pw);
            pw->jump_flag = 0;
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
            pl_to_normal(pw);
        }
    }
}

/* leaping away and back to the ground (sp87) */
inline static void sp8_leap_off(PLW *pw)
{
    pw->routine_3 = 7;
    pw->rate_x = 0x60000;
    pw->rate_gx = -0x1000;
    rate_x_dir(pw);
    pw->rate_y = 0x90000;
    pw->rate_gy = -0x8000;
    pl_char_set(pw, 2, 49);
}

/* The strongest bounces up for a second hit, unless time is up; the others leap away. */
static void pl1f_sp83(PLW *pw)
{
    if (pw->atck_level == 3) {
        if (Sys->time_over_flag) {
            sp8_leap_off(pw);
        } else {
            pw->routine_3++;
            pw->hit_flag = 0;
            pw->rate_x = 0;
            pw->rate_gx = 0;
            pw->rate_y = 0x60000;
            pw->rate_gy = -0x8000;
            if (pw->chr_dir) {
                pw->disp_pos.xx.w.h -= 16;
            } else {
                pw->disp_pos.xx.w.h += 16;
            }
            pl_char_set(pw, 2, 47);
        }
    } else {
        sp8_leap_off(pw);
    }
}

static void pl1f_sp84(PLW *pw)
{
    if (pw->hit_flag) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->disp_pos.yy.w.h += 16;
        pw->timer0 = 18;
        pw->hs_timer = 10;
    } else {
        pl_rate_add(pw);
        pl_char_move(pw);
        if (land_pos_ck(pw) == 1) {
            land_pos_set(pw);
            pw->jump_flag = 0;
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
            pl_to_normal(pw);
        }
    }
}

static void pl1f_sp85(PLW *pw)
{
    if (Sys->time_over_flag) {
        sp8_leap_off(pw);
    } else if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 48);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_sp86(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = 0x70000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0xA000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl1f_sp87(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    }
}

/* special move 10: an attack that can't be thrown back */
static void pl1f_spa(PLW *pw)
{
    static void (*pl1f_spa_tbl[2])(PLW *) = { pl1f_spa0, pl1f_spa1 };

    pl1f_spa_tbl[pw->routine_3](pw);
}

static void pl1f_spa0(PLW *pw)
{
    pw->routine_3++;
    pw->atemi_disable = 1;
    pw->no_hit_back = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 72);
        ef_vesex_set(pw, -39, 25, 0);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 69);
    }
}

static void pl1f_spa1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 11: a grab and throw in reach, except at a location test; otherwise a taunt */
static void pl1f_spb(PLW *pw)
{
    static void (*pl1f_spb_tbl[6])(PLW *) = { pl1f_spb0, pl_suki_move, pl1f_spb2, pl1f_spb3, pl1f_spb4, pl1f_spb5 };

    pl1f_spb_tbl[pw->routine_3](pw);
}

/* The taunt's animation is picked by the button; the computer's is always the first. */
static void pl1f_spb0(PLW *pw)
{
    short rnd_no;
    short lever;

    if (catch_check(pw, 104) == 1 && Sys->loca_flag == 0) {
        pw->routine_3 = 2;
        pl_char_set(pw, 2, 75);
    } else {
        pw->routine_3++;
        pw->pl_atck_flag = 0;
        pw->pl_stand_flag = 0;
        Rnd();
        rnd_no = 0;
        if (pw->pl_enemy_flag == 0) {
            lever = pw->pl_sw_buff.new & KEY_BUTTON;
            if (lever & KEY_LP) {
                rnd_no = 0;
            } else if (lever & KEY_MP) {
                rnd_no = 1;
            } else if (lever & KEY_HP) {
                rnd_no = 2;
            } else if (lever & KEY_LK) {
                rnd_no = 3;
            } else if (lever & KEY_MK) {
                rnd_no = 4;
            } else if (lever & KEY_HK) {
                rnd_no = 5;
            }
        }
        switch (rnd_no) {
        case 0:
        case 2:
        case 4:
        default:
            pl_char_set(pw, 2, 73);
            break;
        case 1:
        case 3:
        case 5:
            pl_char_set(pw, 2, 74);
            break;
        }
    }
}

static void pl1f_spb2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (catch_check(pw, 104) == 1) {
            pw->routine_3++;
            ok_catch(pw);
            pl_catch_sd(pw);
            catch_hosei1(pw);
        } else {
            pw->routine_3 = 1;
            pl_char_set(pw, 2, 51);
        }
    }
}

static void pl1f_spb3(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_char_set(pw, 2, 76);
        catch_hosei1(pw);
    } else {
        pl_char_move(pw);
        catch_hosei1(pw);
    }
}

/* At the animation's mark it springs back off the opponent and lets them go. */
static void pl1f_spb4(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    catch_hosei1(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = -0x70000;
        pw->rate_gx = 0x5000;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0xB800;
        rate_x_dir(pw);
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h -= 32;
        } else {
            pw->disp_pos.xx.w.h += 32;
        }
        pw->disp_pos.yy.w.h += 24;
        pl_char_set(em, 0, 0);
        pw->catch_flag = 0;
        em->catch_flag = 0;
        em->pl_damage_flag = 0;
        em->pl_stand_flag = 0;
        em->routine_0 = 1;
        em->routine_1 = 0;
        em->routine_2 = 0;
        em->routine_3 = 1;
    }
}

static void pl1f_spb5(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    }
}

/* the throws: on the ground by punch (pnage) or by kick (knage), and in the air (jnage) */
void pl1f_nage(PLW *pw)
{
    static void (*pl1f_jnage_tbl[3])(PLW *) = { pl1f_jnage0, pl1f_jnage1, pl1f_jnage2 };
    static void (*pl1f_pnage_tbl[4])(PLW *) = { pl1f_pnage0, pl1f_pnage1, pl1f_pnage2, pl1f_pnage3 };
    static void (*pl1f_knage_tbl[6])(PLW *) = {
        pl1f_knage0, pl1f_knage1, pl1f_knage2, pl1f_knage3, pl1f_knage4, pl1f_knage5,
    };

    if (pw->atck_status == 0) {
        if (pw->nage_status == 1) {
            pl1f_pnage_tbl[pw->routine_3](pw);
            catch_hosei1(pw);
        } else {
            pl1f_knage_tbl[pw->routine_3](pw);
            catch_hosei0(pw);
        }
    } else {
        pl1f_jnage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    }
}

static void pl1f_pnage0(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 0);
    pw->timer = 90;
    pw->timer0 = 0;
    pw->timer1 = 0;
}

/* hits at each of the animation's marks until the opponent is out or breaks free */
static void pl1f_pnage1(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        ef_phit_set(pw, -61, 58);
        catch_dm_calc3(pw, pw->trans.chr01 + 38);
        ef_phit_set(pw, -72, 65);
        if (em->damage_new <= 0 || pw->timer1 != 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 1);
            em->catch_out_flag = 0;
        }
        pw->trans.chr01 = 0;
    }
    pl_furi_check(pw);
    if (pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
}

static void pl1f_pnage2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x40000;
        pw->rate_gx = -0x500;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0xB800;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
            pw->disp_pos.xx.w.h -= 32;
        } else {
            pw->disp_pos.xx.w.h += 32;
        }
        pw->disp_pos.yy.w.h += 24;
        catch_out(pw, 38);
    }
}

static void pl1f_pnage3(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_land_set(pw);
    } else {
        pl_char_move(pw);
    }
}

/* it turns round first */
static void pl1f_knage0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir ^= 1;
    pl1f_knage1(pw);
}

/* inlined into knage0 */
#pragma auto_inline on
static void pl1f_knage1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->rate_x = 0x60000;
        pw->rate_gx = 0;
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x4000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
        }
        pl_char_set(pw, 2, 2);
    } else {
        pl_char_move(pw);
    }
}
#pragma auto_inline reset

static void pl1f_knage2(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
    }
    pl_char_move(pw);
}

static void pl1f_knage3(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
        pw->timer0 = 0;
    }
    pl_char_move(pw);
}

static void pl1f_knage4(PLW *pw)
{
    if (pw->timer0 == 0) {
        pw->timer0 = 1;
        catch_out(pw, 41);
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 0, 17);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_knage5(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1f_jnage0(PLW *pw)
{
    pw->routine_3++;
}

/* At the animation's mark below 0 it drops away; above 0 the opponent is thrown. */
static void pl1f_jnage1(PLW *pw)
{
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = -0x7000;
        if (pw->chr_dir) {
            pw->rate_x = 0x20000;
            pw->disp_pos.xx.w.h += 26;
        } else {
            pw->rate_x = -0x20000;
            pw->disp_pos.xx.w.h -= 26;
        }
        pw->disp_pos.yy.w.h += 12;
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_out(pw, 42);
    }
    pl_char_move(pw);
}

static void pl1f_jnage2(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the hop forward or back */
void pl1f_dash(PLW *pw)
{
    static void (*pl1f_dash_tbl[5])(PLW *) = { pl1f_dash0, pl1f_dash1, pl1f_dash2, pl1f_dash3, pl1f_dash4 };

    pl1f_dash_tbl[pw->routine_3](pw);
}

void pl1f_dash0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    if (pw->dir == 1) {
        pw->rate_x = pw->dash_rate_ptr->f_rate_x;
        pw->rate_y = pw->dash_rate_ptr->f_rate_y;
        pw->rate_gx = pw->dash_rate_ptr->f_rate_gx;
        pw->rate_gy = pw->dash_rate_ptr->f_rate_gy;
        pl_fstep_sd(pw);
    } else {
        pw->rate_x = pw->dash_rate_ptr->b_rate_x;
        pw->rate_y = pw->dash_rate_ptr->b_rate_y;
        pw->rate_gx = pw->dash_rate_ptr->b_rate_gx;
        pw->rate_gy = pw->dash_rate_ptr->b_rate_gy;
        pl_bstep_sd(pw);
    }
    rate_x_dir(pw);
}

void pl1f_dash1(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->timer0 = 9;
        pw->timer1 = 0;
    }
    pl_char_move(pw);
}

/* After timer0 frames, the lever pushed against the hop drops it short, once (timer1). An air attack can be made
   out of it. */
void pl1f_dash2(PLW *pw)
{
    int d0;

    if (pw->timer0) {
        pw->timer0--;
    }
    d0 = 0;
    if (pw->dir == -1) {
        if (pw->pl_sw_buff.new & KEY_FORWARD) {
            d0++;
        }
    } else if (pw->pl_sw_buff.new & KEY_BACK) {
        d0++;
    }
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 34);
        } else {
            pl_char_set(pw, 0, 35);
        }
        if (pw->timer1) {
            pl_char_set(pw, 0, 83);
        }
    } else if (pw->pl_enemy_flag == 0 && d0 && pw->timer0 == 0 && pw->timer1 == 0) {
        pw->timer1++;
        pw->rate_gx += pw->rate_gx;
        pw->rate_y = 0;
        pw->rate_gy += pw->rate_gy;
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 82);
            return;
        }
    } else if (pw->pl_enemy_flag == 0 && pl_atck_ck(pw) == 1) {
        pl_jatck_set(pw);
        pw->chain_disable = 1;
        return;
    }
    pl_char_move(pw);
}

/* the landing from a hop dropped short */
void pl1f_dash3(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 83);
    }
    pl_char_move(pw);
}

/* At the end of the landing it stands, as after a jump. */
void pl1f_dash4(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 3;
        pw->routine_3 = 2;
        pw->pl_stand_flag = 0;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pw->chain_sw_buff = 0;
        pw->pl_touroku_flag = 0;
        pl_com_clr(&pw->sys_com_work[2]);
        pl_to_clr(pw);
        pl_land_sd(pw);
    }
}

/* getting up: on the spot, or rolling forward or back */
void pl1f_oki(PLW *pw)
{
    static void (*pl1f_oki_tbl[7])(PLW *) = {
        pl1f_oki0, pl1f_oki1, pl1f_oki2, pl1f_oki3, pl1f_oki4, pl1f_oki5, pl1f_oki6,
    };

    pl1f_oki_tbl[pw->down_trans_r_no](pw);
}

/* timer0 holds the roll's animation; on the spot it goes straight to the jump up (oki5). */
void pl1f_oki0(PLW *pw)
{
    pw->down_trans_r_no++;
    switch (pw->dir) {
    case 0:
    default:
        pw->down_trans_r_no = 5;
        pw->timer0 = 25;
        break;
    case 1:
        pw->rate_x = -0x60000;
        pw->timer0 = 49;
        break;
    case -1:
        pw->rate_x = 0x60000;
        pw->timer0 = 51;
        break;
    }
    pl_char_set(pw, 1, pw->timer0);
    pw->rate_gx = 0;
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
    }
}

/* the roll's two bounces (oki1 to oki4) */
void pl1f_oki1(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->down_trans_r_no++;
        pw->jump_flag = -1;
        pw->rate_y = 0x49249;
        pw->rate_gy = -0xA72F;
    }
    pl_char_move(pw);
}

void pl1f_oki2(PLW *pw)
{
    pl_jump_sub(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        pw->down_trans_r_no++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 1, pw->timer0 + 1);
    }
}

void pl1f_oki3(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->down_trans_r_no++;
        pw->jump_flag = -1;
        pw->rate_y = 0x49249;
        pw->rate_gy = -0xA72F;
    }
    pl_char_move(pw);
}

void pl1f_oki4(PLW *pw)
{
    pl_jump_sub(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        pw->down_trans_r_no++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 80);
    }
}

void pl1f_oki5(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->down_trans_r_no++;
        pw->jump_flag = -1;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0x55555;
        pw->rate_gy = -0x97B4;
    }
    pl_char_move(pw);
}

void pl1f_oki6(PLW *pw)
{
    pl_jump_sub(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_dm45_sub(pw);
    }
}
