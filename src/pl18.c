/* Anakaris: the fighter's entrance, wins, normal and jump attacks, commands, special moves, throws and dashes. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "camera.h"
#include "scroll.h"
#include "plsub0.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "eft.h"
#include "check.h"
#include "set.h"
#include "pls18.h"
#include "pshl18.h"
#include "efct18.h"
#include "pl18_jk.h"
#include "pl18_win.h"
#include "pl18.h"

static void pl18_win0(PLW *pw);
static void pl18_win1(PLW *pw);
static void pl18_win2(PLW *pw);
static void pl18_win3(PLW *pw);
static void pl18_appear0(PLW *pw);
static void pl18_appear1(PLW *pw);
static void pl18_appear2(PLW *pw);
static void pl18_nml_p00(PLW *pw);
static void pl18_nml_k00(PLW *pw);
static void pl18_nml_k02(PLW *pw);
static void pl18_nml_k03(PLW *pw);
static void pl18_sit_p00(PLW *pw);
static void pl18_sit_k00(PLW *pw);
static void pl18_jatck00(PLW *pw);
static int cmd_drop_ck(PLW *pw);
static int cmd_magic_ck(PLW *pw);
static int cmd_hitsugi_ck(PLW *pw);
static int cmd_oiuchi_ck(PLW *pw);
static void pl18_sp0(PLW *pw);
static void pl18_sp00(PLW *pw);
static void pl18_sp01(PLW *pw);
static void pl18_sp1(PLW *pw);
static void pl18_sp10(PLW *pw);
static void pl18_sp11(PLW *pw);
static void pl18_sp12(PLW *pw);
static void pl18_sp13(PLW *pw);
static void pl18_sp2(PLW *pw);
static void pl18_sp20(PLW *pw);
static void pl18_sp21(PLW *pw);
static void pl18_sp22(PLW *pw);
static void pl18_sp23(PLW *pw);
static void pl18_sp24(PLW *pw);
static void pl18_sp25(PLW *pw);
static void pl18_sp26(PLW *pw);
static void pl18_sp27(PLW *pw);
static void pl18_sp28(PLW *pw);
static void pl18_sp29(PLW *pw);
static void pl18_sp2a(PLW *pw);
static void pl18_sp2b(PLW *pw);
static void pl18_sp2c(PLW *pw);
static void pl18_sp2d(PLW *pw);
static void pl18_sp2e(PLW *pw);
static void pl18_sp3(PLW *pw);
static void pl18_sp30(PLW *pw);
static void pl18_sp31(PLW *pw);
static void pl18_sp32(PLW *pw);
static void pl18_sp33(PLW *pw);
static void pl18_sp34(PLW *pw);
static void pl18_sp35(PLW *pw);
static void pl18_sp36(PLW *pw);
static void pl18_sp37(PLW *pw);
static void pl18_sp38(PLW *pw);
static void pl18_sp4(PLW *pw);
static void pl18_sp40(PLW *pw);
static void pl18_sp41(PLW *pw);
static void pl18_sp42(PLW *pw);
static void pl18_sp43(PLW *pw);
static void pl18_sp44(PLW *pw);
static void pl18_sp45(PLW *pw);
static void pl18_sp46(PLW *pw);
static void pl18_sp47(PLW *pw);
static void pl18_sp48(PLW *pw);
static void pl18_sp5(PLW *pw);
static void pl18_sp50(PLW *pw);
static void pl18_sp51(PLW *pw);
static void pl18_sp52(PLW *pw);
static void pl18_sp53(PLW *pw);
static void pl18_sp54(PLW *pw);
static void pl18_sp55(PLW *pw);
static void pl18_sp56(PLW *pw);
static void pl18_sp57(PLW *pw);
static void pl18_sp6(PLW *pw);
static void pl18_sp60(PLW *pw);
static void pl18_sp61(PLW *pw);
static void pl18_sp7(PLW *pw);
static void pl18_sp70(PLW *pw);
static void pl18_sp71(PLW *pw);
static void pl18_sp72(PLW *pw);

void pl18_init(PLW *pw)
{
    pl18_jk_set(pw);
    efct18_set(pw);
    PL18_LW(pw)->win_no = 0;
    PL18_LW(pw)->sp7_flag = 0;
}

void pl18_win(PLW *pw)
{
    static void (*pl18_win_tbl[4])(PLW *) = {
        pl18_win0,
        pl18_win1,
        pl18_win2,
        pl18_win3,
    };

    pl18_win_tbl[pw->routine_3](pw);
}

static void pl18_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl18_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
        pl18_win_set(pw);
    }
    pl_char_move(pw);
}

static void pl18_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 0, 1, 2 };
    short win_no;

    pw->routine_3++;
    win_no = win_chr_tbl[pw->win_pause_no];
    if (PL18_LW(pw)->win_free) {
        win_no += 3;
    }
    if (PL18_LW(pw)->win_no) {
        pl_char_set(pw, 0, 88);
    } else {
        pl_char_set(pw, 0, win_no + 44);
    }
}

static void pl18_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl18_appear(PLW *pw)
{
    static void (*pl18_appear_tbl[3])(PLW *) = {
        pl18_appear0,
        pl18_appear1,
        pl18_appear2,
    };

    pl18_appear_tbl[pw->routine_3](pw);
}

/* It drops in from 248 above; in a mirror match the second side waits a moment. */
static void pl18_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->routine_3++;
    pw->scr_stop_req = 1;
    pw->jump_flag = 1;
    pw->disp_pos.yy.w.h += 248;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = -0x30000;
    pw->rate_gy = 0;
    pl_char_set(pw, 0, 36);
}

static void pl18_appear1(PLW *pw)
{
    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_move(pw);
    }
}

static void pl18_appear2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->scr_stop_req = 0;
        pw->pl_appear_end = 0;
        pl_char_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

/* On the ground an attack's slide stops once its speed and its slowing point the same way. */
void pl18_atck(PLW *pw)
{
    static void (*pl18_np_tbl[2])(PLW *) = { pl18_nml_p00, pl_atck_move };
    static void (*pl18_nk_tbl[4])(PLW *) = { pl18_nml_k00, pl_atck_move, pl18_nml_k02, pl18_nml_k03 };
    static void (*pl18_sp_tbl[2])(PLW *) = { pl18_sit_p00, pl_atck_move };
    static void (*pl18_sk_tbl[2])(PLW *) = { pl18_sit_k00, pl_atck_move };
    static void (*pl18_jatck_tbl[1])(PLW *) = { pl18_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl18_np_tbl[pw->routine_3](pw);
        } else {
            pl18_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl18_sp_tbl[pw->routine_3](pw);
        } else {
            pl18_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl18_jatck_tbl[pw->routine_3](pw);
    }
    if (pw->atck_status == 0 || pw->atck_status == 1) {
        pl_rate_add_x(pw);
        if (pw->rate_x > 0) {
            if (pw->rate_gx > 0) {
                pw->rate_x = 0;
                pw->rate_gx = 0;
            }
        } else if (pw->rate_gx < 0) {
            pw->rate_x = 0;
            pw->rate_gx = 0;
        }
    }
}

/* the punches, near or far */
static void pl18_nml_p00(PLW *pw)
{
    int chr_no;

    pw->rate_x = 0;
    pw->rate_gx = 0;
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
        if (pw->em_target_dist < 50) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->em_target_dist < 58) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* The kicks, near or far. With the lever held the medium kick is another (nml_k02); the heavy kick hops, forward
   or back as the lever is held. */
static void pl18_nml_k00(PLW *pw)
{
    int chr_no;

    pw->rate_x = 0;
    pw->rate_gx = 0;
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
        break;
    case 1:
        if (pw->atck_lever & (KEY_FORWARD | KEY_BACK)) {
            pw->routine_3 = 2;
            chr_no = 36;
        } else if (pw->em_target_dist < 48) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        pl_atck_nml(pw, chr_no);
        break;
    case 2:
        pw->routine_3 = 3;
        if (pw->chain_disable == 0) {
            if (pw->atck_lever & (KEY_FORWARD | KEY_BACK)) {
                if (pw->atck_lever & KEY_FORWARD) {
                    pw->rate_x = 0x10000;
                    pw->rate_gx = -0x300;
                } else {
                    pw->rate_x = -0x10000;
                    pw->rate_gx = 0x300;
                }
            }
            if (pw->chr_dir == 0) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
        }
        pw->rate_y = 0;
        pw->rate_gy = -0x3000;
        if (pw->em_target_dist < 52) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        pl_atck_nml(pw, chr_no);
        break;
    }
}

static void pl18_nml_k02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the hop: trans.chr01 marks its rise (1), its jump effect (2) and its landing (3) */
static void pl18_nml_k03(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    pl_char_move(pw);
    pw->jump_flag = 0;
    if (pw->trans.chr01 == 1) {
        pw->jump_flag = 1;
    }
    if (pw->trans.chr01 == 2) {
        pw->trans.chr01 = 0;
        ef_jmp_set(pw);
    }
    if (pw->trans.chr01 == 3) {
        pw->trans.chr01 = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl18_sit_p00(PLW *pw)
{
    pw->rate_x = 0;
    pw->rate_gx = 0;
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

static void pl18_sit_k00(PLW *pw)
{
    pw->rate_x = 0;
    pw->rate_gx = 0;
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

/* it floats while trans.chr01 is set */
static void pl18_jatck00(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
    }
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* The jump attacks; a kick with the lever down in a jump forward or back is the dive, straight down or, with the
   lever forward too, slanting forward. */
void pl18_jatck_set(PLW *pw)
{
    if (pw->atck_kind && pw->dir && pw->atck_lever & KEY_DOWN) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        PL18_LW(pw)->air_jump = 0;
        if (pw->atck_lever & KEY_FORWARD) {
            pl_char_set(pw, 3, pw->atck_level + 33);
            pw->rate_x = 0x38000;
            pw->rate_gx = 0;
            pw->rate_y = -0x38000;
            pw->rate_gy = 0;
            if (pw->chr_dir == 0) {
                pw->rate_x = -pw->rate_x;
            }
        } else {
            pl_char_set(pw, 3, pw->atck_level + 30);
            pw->rate_x = 0;
            pw->rate_gx = 0;
            pw->rate_y = -0x40000;
            pw->rate_gy = 0;
        }
        return;
    }
    pw->routine_3 = 3;
    if (pw->dir == 0) {
        if (!pw->atck_kind) {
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
    } else if (!pw->atck_kind) {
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

/* The commands, each starting its move: an inline one's special move is named by its pl_sp_kind. The EX
   versions take both punches or both kicks. */

/* special move 3, a super: half circle forward from back and both kicks, with 160 of the gauge */
static inline int cmd_sp3_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    cw->pl_sw_flag = 1;
    if (cmd_41236k_check(pw, cw) == 1 && cmd_KK_check(pw) == 1 && pw->sp_gauge >= 160 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 0: back, forward and a punch */
static inline int cmd_sp0_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    cw->pl_sw_flag = 1;
    if (cmd_46p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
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

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 6;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* While the opponent's pl_sd_flag is set only special moves 0 and 1 are taken. */
void pl18_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->gc_grv_flag == 0) {
        if (em->pl_sd_flag == 0) {
            if (cmd_sp3_ck(pw)) {
                return;
            }
            if (cmd_drop_ck(pw)) {
                return;
            }
            if (cmd_sp0_ck(pw)) {
                return;
            }
            if (cmd_magic_ck(pw)) {
                return;
            }
            if (cmd_hitsugi_ck(pw)) {
                return;
            }
            if (cmd_oiuchi_ck(pw)) {
                return;
            }
        } else {
            if (cmd_sp0_ck(pw)) {
                return;
            }
            if (cmd_hitsugi_ck(pw)) {
                return;
            }
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
}

/* Whether the computer may go on with the move in pl_sp_kind: the supers on the ground, the shots with none of
   its own out, 5 on a downed opponent, 7 in the air once sp7_flag has run out. Kind 15 is 1. While the
   opponent's pl_sd_flag is set only 0, 1 and the taunt are taken. */
int em18_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (em->pl_sd_flag == 0) {
        switch (pw->pl_sp_kind) {
        case 15:
            pw->pl_sp_kind = 1;
        case 1:
            if (pw->pl_shl_cnt == 0) {
                em_es_checker(pw);
                return 1;
            }
            break;
        case 2:
            pw->pl_atck_flag = 0;
        case 0:
            if (pw->jump_flag == 0) {
                em_es_checker(pw);
                return 1;
            }
            break;
        case 6:
            pw->pl_atck_flag = 0;
            return 1;
        case 4:
            if (pw->pl_shl_cnt == 0) {
                return em_super_ck(pw);
            }
            break;
        case 3:
            pw->pl_atck_flag = 0;
            if (pw->jump_flag == 0 && em_super_ck(pw) == 1 && pw->sp_gauge >= 160) {
                return 1;
            }
            break;
        case 5:
            if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
                em_es_checker(pw);
                return 1;
            }
            break;
        case 7:
            if (PL18_LW(pw)->sp7_flag == 0) {
                if (pw->jump_flag == 1 && pw->pl_shl_cnt == 0) {
                    em_es_checker(pw);
                    return 1;
                }
            } else {
                PL18_LW(pw)->sp7_flag--;
            }
            break;
        }
    } else {
        switch (pw->pl_sp_kind) {
        case 15:
            pw->pl_sp_kind = 1;
        case 1:
            if (pw->pl_shl_cnt == 0) {
                em_es_checker(pw);
                return 1;
            }
            break;
        case 0:
            if (pw->jump_flag == 0) {
                em_es_checker(pw);
                return 1;
            }
            break;
        case 2:
        case 4:
        case 3:
        case 5:
        case 7:
            return 0;
        case 6:
            pw->pl_atck_flag = 0;
            return 1;
        }
    }
    return 0;
}

/* special move 2 on the ground and 7 in the air with none of its shots out: quarter circle forward and a
   punch */
static int cmd_drop_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    cw->pl_sw_flag = 1;
    if (cmd_236p_check(pw, cw) == 1) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 2;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 0;
                pl_sp_punch(pw, cw);
                if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
                    pw->atck_level = 3;
                    pw->routine_2 = 11;
                }
                return 1;
            }
        } else if (pw->pl_shl_cnt == 0 && pl_sp_ok_ck2(pw) == 1) {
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
    }
    return 0;
}

/* special move 4, a super, with none of its shots out */
static int cmd_magic_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    cw->pl_sw_flag = 1;
    if (btn_ea2db_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && super_ck(pw) == 1) {
        if (pw->jump_flag == 0) {
            if (pl_btn_ck(pw) == 1) {
                pl_super_set(pw);
                pw->pl_sp_kind = 4;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 1;
                pw->atck_level = 2;
                pl_com_all_clr(pw);
                return 1;
            }
        } else if (pl_btn_ck2(pw) == 1) {
            pl_super_set(pw);
            pw->pl_sp_kind = 4;
            pw->chr_dir = pw->pl_chr_dir;
            pw->pl_atck_flag = 1;
            pw->atck_level = 2;
            pl_com_all_clr(pw);
            return 1;
        }
    }
    return 0;
}

/* special move 1, the coffin, with none of its shots out: down twice and a punch or a kick */
static int cmd_hitsugi_ck(PLW *pw)
{
    COM_WORK *cwp = &pw->command_work[1];
    COM_WORK *cwk = &pw->command_work[15];

    cwp->pl_sw_flag = 1;
    cwk->pl_sw_flag = 1;
    if (cmd_22p_check(pw, cwp) == 1) {
        if (pw->pl_shl_cnt == 0) {
            if (pw->jump_flag == 0) {
                if (pl_sp_ok_ck(pw) == 1) {
                    pl_special_set(pw);
                    pw->pl_sp_kind = 1;
                    pw->chr_dir = pw->pl_chr_dir;
                    pw->pl_atck_flag = 1;
                    pl_sp_punch(pw, cwp);
                    pw->atck_kind = 0;
                    if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
                        pw->atck_level = 3;
                        pw->routine_2 = 11;
                    }
                    return 1;
                }
            } else if (pl_sp_ok_ck2(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 1;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 1;
                pl_sp_punch(pw, cwp);
                pw->atck_kind = 0;
                if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
                    pw->atck_level = 3;
                    pw->routine_2 = 11;
                }
                return 1;
            }
        }
    } else if (cmd_22k_check(pw, cwk) == 1 && pw->pl_shl_cnt == 0) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 1;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 1;
                pl_sp_kick(pw, cwk);
                pw->atck_kind = 1;
                if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
                    pw->atck_level = 3;
                    pw->routine_2 = 11;
                }
                return 1;
            }
        } else if (pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 1;
            pw->chr_dir = pw->pl_chr_dir;
            pw->pl_atck_flag = 1;
            pl_sp_kick(pw, cwk);
            pw->atck_kind = 1;
            if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
                pw->atck_level = 3;
                pw->routine_2 = 11;
            }
            return 1;
        }
    }
    return 0;
}

/* special move 5, the pursuit: up and a kick on a downed opponent */
static int cmd_oiuchi_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    cw->pl_sw_flag = 1;
    if (pw->pl_sw_buff.new & KEY_UP && pw->pl_sw_buff.on & KEY_KICK && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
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

void em18_special(PLW *pw)
{
    pl18_special(pw);
}

/* inlined into em18_special */
#pragma auto_inline on
void pl18_special(PLW *pw)
{
    static void (*pl18_sp_tbl[8])(PLW *) = {
        pl18_sp0, pl18_sp1, pl18_sp2, pl18_sp3, pl18_sp4, pl18_sp5, pl18_sp6, pl18_sp7,
    };

    pl18_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* special move 0 */
static void pl18_sp0(PLW *pw)
{
    static void (*pl18_sp0_tbl[2])(PLW *) = {
        pl18_sp00,
        pl18_sp01,
    };

    pl18_sp0_tbl[pw->routine_3](pw);
}

static void pl18_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -17, 83, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 1);
}

static void pl18_sp01(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 1, the coffin, dropped at the place timer1 picks by level, which the player may shift with the
   lever; the EX one drops eight in a row */
static void pl18_sp1(PLW *pw)
{
    static void (*pl18_sp1_tbl[4])(PLW *) = {
        pl18_sp10,
        pl18_sp11,
        pl18_sp12,
        pl18_sp13,
    };

    pl18_sp1_tbl[pw->routine_3](pw);
}

static void pl18_sp10(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    pw->timer1 = 0;
    switch (pw->atck_level) {
    case 0:
        pw->timer1 = 1;
        break;
    case 1:
        pw->timer1 = 3;
        break;
    case 2:
        pw->timer1 = 5;
        break;
    case 3:
        pw->timer1 = 7;
        break;
    }
    if (pw->atck_level == 3) {
        especial_calc(pw);
        if (pw->jump_flag == 0) {
            ef_vesex_set(pw, 8, 122, 0);
        } else {
            ef_vesex_set(pw, -10, 122, 0);
        }
    } else {
        super_add(pw, 4);
    }
    if (pw->jump_flag == 0) {
        chr_no = 9;
    } else {
        chr_no = 12;
    }
    if (pw->atck_level == 3) {
        pw->routine_3 = 3;
        pw->timer0 = 8;
        chr_no++;
    }
    pl_char_set(pw, 2, chr_no);
}

static void pl18_sp11(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        if (pw->pl_enemy_flag == 0 && pw->atck_lever & (KEY_FORWARD | KEY_BACK)) {
            if (pw->atck_lever & KEY_BACK) {
                pw->timer1--;
            } else {
                pw->timer1++;
            }
        }
        pshl18_hitsugi_set(pw, pw->timer1);
    }
    pl_char_move(pw);
}

static void pl18_sp12(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->jump_flag == 0) {
            pl_to_normal(pw);
        } else {
            pl_to_ochi(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

/* the EX one: a coffin each time trans.chr01 is set, each one place further on */
static void pl18_sp13(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pshl18_hitsugi_set(pw, pw->timer1);
        pw->timer1++;
        if (--pw->timer0 == 0) {
            pw->routine_3 = 2;
            if (pw->jump_flag == 0) {
                pl_char_set(pw, 2, 11);
            } else {
                pl_char_set(pw, 2, 14);
            }
            return;
        }
    }
    pl_char_move(pw);
}

/* Special move 2, the throw: two effects (ef_wk[0] and ef_wk[1], pls18 set 0) reach out ahead by level and catch
   an opponent standing on the ground at the first one's mark; they pull the opponent in and the fighter beats and
   throws them. The computer picks the level by distance; the EX one's effects sweep forward in a wave (sp29 on). */
static void pl18_sp2(PLW *pw)
{
    static void (*pl18_sp2_tbl[15])(PLW *) = {
        pl18_sp20, pl18_sp21, pl18_sp22, pl18_sp23, pl18_sp24, pl18_sp25, pl18_sp26, pl18_sp27,
        pl18_sp28, pl18_sp29, pl18_sp2a, pl18_sp2b, pl18_sp2c, pl18_sp2d, pl18_sp2e,
    };

    pl18_sp2_tbl[pw->routine_3](pw);
}

static void pl18_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    PL18_LW(pw)->ef_wk[0] = 0;
    PL18_LW(pw)->ef_wk[1] = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -35, 78, 0);
    } else if (pw->pl_enemy_flag) {
        if (pw->em_target_dist < 80) {
            pw->atck_level = 0;
        } else if (pw->em_target_dist < 136) {
            pw->atck_level = 1;
        } else {
            pw->atck_level = 2;
        }
    }
    pl_char_set(pw, 2, 18);
}

static void pl18_sp21(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->timer = 0;
        pls18_set(pw, 0);
        if (pw->atck_level == 3) {
            pw->routine_3 = 9;
            pw->timer0 = 15;
            pw->timer1 = 73;
            pw->rate_x = 0x26000;
            pw->rate_gx = 0;
            pw->rate_y = 0x80000;
            pw->rate_gy = -0x10000;
            rate_x_dir(pw);
        }
    }
    pl_char_move(pw);
}

/* the reach; if the effects are not out after a frame, a miss */
static void pl18_sp22(PLW *pw)
{
    WORK *wp;
    PLW *em;

    em = pw->vs_player;
    wp = PL18_LW(pw)->ef_wk[0];
    if (!wp) {
        if (pw->timer == 0) {
            pw->timer++;
            pl_char_move(pw);
        } else {
            pw->routine_3 = 3;
            pl_char_set(pw, 2, pw->atck_level + 19);
        }
        return;
    }
    if (wp->trans.chr01 && em->pl_stand_flag == 0 && em->jump_flag == 0 && ef_catch_ck(pw, wp, 37) == 1) {
        pw->routine_3 = 4;
        pw->timer0 = 11;
        pw->timer = 80;
        pw->timer1 = 0;
        ok_catch(pw);
        if (pw->atck_level != 3) {
            super_add(pw, 8);
        }
        pl_catch_sd(pw);
        pw->out_range_flag = 1;
        em->out_range_flag = 1;
        wp = PL18_LW(pw)->ef_wk[0];
        ef_char_set2(wp, pw, 20);
        ef_catch_hosei0(pw, wp);
        ef_char_set2(PL18_LW(pw)->ef_wk[1], pw, 25);
        pl_char_set(pw, 2, 23);
    } else if (pw->trans.seq_type < 0) {
        pw->routine_3 = 3;
        pl_char_set(pw, 2, pw->atck_level + 19);
    } else {
        ef_char_move(PL18_LW(pw)->ef_wk[0]);
        ef_char_move(PL18_LW(pw)->ef_wk[1]);
        pl_char_move(pw);
    }
}

/* the miss */
static void pl18_sp23(PLW *pw)
{
    WORK *wp;

    if (pw->trans.seq_type < 0) {
        wp = PL18_LW(pw)->ef_wk[0];
        if (wp) {
            wp->routine_0 = 2;
        }
        wp = PL18_LW(pw)->ef_wk[1];
        if (wp) {
            wp->routine_0 = 2;
        }
        pl_to_normal(pw);
    } else {
        wp = PL18_LW(pw)->ef_wk[0];
        if (wp) {
            ef_char_move(wp);
        }
        wp = PL18_LW(pw)->ef_wk[1];
        if (wp) {
            ef_char_move(wp);
        }
        pl_char_move(pw);
    }
}

/* the pull: the effects (and the opponent) close an eighth of the way to the fighter each frame for 6 frames,
   rate_x keeping their place */
static void pl18_sp24(PLW *pw)
{
    WORK *wp;

    if (--pw->timer0 < 0) {
        wp = PL18_LW(pw)->ef_wk[0];
        pw->routine_3++;
        pw->timer0 = 6;
        pw->rate_x = wp->disp_pos.xx.l;
        pw->rate_gx = (pw->disp_pos.xx.l - pw->rate_x) >> 3;
        wp->disp_pos.xx.l = pw->rate_x;
        ef_char_move(wp);
        ef_catch_hosei0(pw, wp);
        wp = PL18_LW(pw)->ef_wk[1];
        wp->disp_pos.xx.l = pw->rate_x;
        ef_char_move(wp);
    }
}

static void pl18_sp25(PLW *pw)
{
    pw->rate_x += pw->rate_gx;
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->timer0 = 3;
        PL18_LW(pw)->ef_wk[0]->routine_0 = 2;
        PL18_LW(pw)->ef_wk[1]->routine_0 = 2;
        pl_char_move(pw);
        catch_hosei0(pw);
    }
}

/* the beating, until the opponent is beaten or breaks free (timer1) at a frame marked trans.chr01 < 0 */
static void pl18_sp26(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        catch_dm_calc3(pw, 59);
        if ((em->damage_new <= 0 || pw->timer1) && pw->trans.chr01 < 0) {
            pw->routine_3++;
            pls18_set(pw, 1);
            pl_char_set(pw, 2, 24);
            pw->chr_dir ^= 1;
            catch_hosei0(pw);
            return;
        }
        pw->trans.chr01 = 0;
    }
    pl_furi_check(pw);
    if (pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    catch_hosei0(pw);
}

/* the throw; both fighters are then drawn in front of the effects */
static void pl18_sp27(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    catch_hosei0(pw);
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        catch_dm_calc3(pw, 60);
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        catch_out(pw, 37);
        pw->catch_prio_keep = 1;
        em->catch_prio_keep = 1;
        pw->pl_chr_prio = 2;
        em->pl_chr_prio = 1;
        ef_gr_hit_set(em, 0, 0);
    }
    ef_char_set2(PL18_LW(pw)->ef_wk[0], pw, pw->trans.chr01);
}

static void pl18_sp28(PLW *pw)
{
    PLW *em = pw->vs_player;
    WORK *wp = PL18_LW(pw)->ef_wk[0];

    em->catch_prio_keep = 1;
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        wp->routine_0 = 2;
        if (pw->pl_kabe_flag) {
            em->pl_oshi_prio = 1;
        }
        pl_to_normal(pw);
    } else {
        ef_char_set2(wp, pw, pw->trans.chr01);
    }
}

/* The EX reach: while trans.chr01 is set the effects sweep forward, one rising and falling every 15 frames and
   the other mirroring it, for 73 frames; they catch an opponent on the ground. */
static void pl18_sp29(PLW *pw)
{
    WORK *wp = PL18_LW(pw)->ef_wk[0];
    PLW *em = pw->vs_player;

    if (!wp) {
        if (pw->timer == 0) {
            pw->timer++;
            pl_char_move(pw);
        } else {
            pw->routine_3 = 3;
            pl_char_set(pw, 2, pw->atck_level + 19);
        }
        return;
    }
    if (wp->trans.chr01) {
        if (em->jump_flag == 0 && ef_catch_ck(pw, wp, 38) == 1) {
            pw->routine_3++;
            pw->scr_stop_req = 1;
            pw->out_range_flag = 1;
            pw->timer0 = 11;
            pw->timer = 120;
            pw->timer1 = 0;
            ok_catch(pw);
            pl_catch_sd(pw);
            wp = PL18_LW(pw)->ef_wk[0];
            wp->disp_pos.yy.w.h = pw->land_pos;
            pw->rate_x = wp->disp_pos.xx.l;
            ef_char_set2(wp, pw, 20);
            ef_catch_hosei0(pw, wp);
            wp = PL18_LW(pw)->ef_wk[1];
            wp->disp_pos.yy.w.h = pw->land_pos;
            ef_char_set2(wp, pw, 25);
            pl_char_set(pw, 2, 25);
        } else if (--pw->timer1 < 0) {
            pw->routine_3 = 3;
            pl_char_set(pw, 2, pw->atck_level + 19);
        } else {
            wp = PL18_LW(pw)->ef_wk[0];
            wp->disp_pos.xx.l += pw->rate_x;
            wp->disp_pos.yy.l += pw->rate_y;
            ef_char_move(wp);
            wp = PL18_LW(pw)->ef_wk[1];
            wp->disp_pos.xx.l += pw->rate_x;
            wp->disp_pos.yy.l -= pw->rate_y;
            ef_char_move(wp);
            pw->rate_y += pw->rate_gy;
            if (--pw->timer0 < 0) {
                pw->timer0 = 15;
                pw->rate_gy = -pw->rate_gy;
            }
            pl_char_move(pw);
        }
    } else {
        ef_char_move(wp);
        ef_char_move(PL18_LW(pw)->ef_wk[1]);
        pl_char_move(pw);
    }
}

static void pl18_sp2a(PLW *pw)
{
    WORK *wp;

    if (--pw->timer0 < 0) {
        wp = PL18_LW(pw)->ef_wk[0];
        pw->routine_3++;
        pw->timer0 = 6;
        pw->rate_x = wp->disp_pos.xx.l;
        pw->rate_gx = (pw->disp_pos.xx.l - pw->rate_x) >> 3;
        wp->disp_pos.xx.l = pw->rate_x;
        ef_char_move(wp);
        ef_catch_hosei0(pw, wp);
        wp = PL18_LW(pw)->ef_wk[1];
        wp->disp_pos.xx.l = pw->rate_x;
        ef_char_move(wp);
    }
}

static void pl18_sp2b(PLW *pw)
{
    pw->rate_x += pw->rate_gx;
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->timer0 = 3;
        PL18_LW(pw)->ef_wk[0]->routine_0 = 2;
        PL18_LW(pw)->ef_wk[1]->routine_0 = 2;
        pl_char_move(pw);
        catch_hosei0(pw);
    }
}

/* the EX beating: as sp26, but it also ends after timer0 hits, and trans.chr00 marks a landing */
static void pl18_sp2c(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        catch_dm_calc3(pw, 61);
        if (em->damage_new <= 0 || pw->timer1 || --pw->timer0 < 0) {
            pw->routine_3++;
            pls18_set(pw, 1);
            pl_char_set(pw, 2, 26);
            catch_hosei0(pw);
            return;
        }
        pw->trans.chr01 = 0;
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
    pl_furi_check(pw);
    if (pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    catch_hosei0(pw);
}

static void pl18_sp2d(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    catch_hosei0(pw);
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        catch_dm_calc3(pw, 62);
        ef_gr_hit_set(em, 0, 0);
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 38);
        pw->catch_prio_keep = 1;
        em->catch_prio_keep = 1;
        pw->pl_chr_prio = 2;
        em->pl_chr_prio = 1;
        ef_gr_hit_set(em, 0, 0);
    }
}

/* against the wall it is pushed ahead of the opponent */
static void pl18_sp2e(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if ((pw->dir == 0 && pw->pl_kabe_flag == 1) || (pw->dir == 1 && pw->pl_kabe_flag == 2)) {
            pw->pl_oshi_prio = 1;
        }
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* Special move 3, a super: an effect (pls18 set 6) catches the opponent and flings them up; they come down onto
   the fighter's other side and are thrown to the ground. */
static void pl18_sp3(PLW *pw)
{
    static void (*pl18_sp3_tbl[9])(PLW *) = {
        pl18_sp30, pl18_sp31, pl18_sp32, pl18_sp33, pl18_sp34, pl18_sp35, pl18_sp36, pl18_sp37, pl18_sp38,
    };

    pw->routine_2 = 8;
    pl18_sp3_tbl[pw->routine_3](pw);
}

static void pl18_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->dir = 0;
    combo_calc(pw);
    combo_calc(pw);
    pl_char_set(pw, 2, 15);
    ef_vesex_set(pw, -17, 89, 1);
}

static void pl18_sp31(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->timer1 = 0;
        pls18_set(pw, 6);
        pw->timer0 = 91;
    }
}

/* the catch; if the effect is not out after a frame, or it misses within timer0, a miss */
static void pl18_sp32(PLW *pw)
{
    PLW *em = pw->vs_player;
    WORK *wp = PL18_LW(pw)->ef_wk[0];

    if (!wp) {
        if (pw->timer1 == 0) {
            pw->timer1++;
            pl_char_move(pw);
        } else {
            pw->routine_3++;
            pw->dir = -1;
            pl_char_set(pw, 2, 16);
        }
        return;
    }
    ef_char_move(wp);
    if (wp->trans.chr01 && ef_catch_ck(pw, wp, 39) == 1) {
        pw->routine_3 = 4;
        pw->timer0 = 39;
        pw->timer1 = 0;
        pw->muteki_flag = 1;
        pw->muteki_timer = -1;
        ok_catch(pw);
        em->disp_pos.yy.w.h += 32;
        em->chr_dir ^= 1;
        em->rate_x = 0x10000;
        em->rate_y = 0x20000;
        em->rate_gx = 0;
        em->rate_gy = 0;
        if (wp->disp_pos.xx.w.h < em->disp_pos.xx.w.h) {
            em->rate_x = -em->rate_x;
        }
        pl_char_set(em, 1, 3);
        CpSnd_wk_vo_Req(wp, 47);
    } else if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->dir = -1;
        pl_char_set(pw, 2, 16);
    } else {
        pl_char_move(pw);
    }
}

static void pl18_sp33(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the opponent drifts to the effect's place and is held there */
static void pl18_sp34(PLW *pw)
{
    short posx;
    PLW *em = pw->vs_player;
    WORK *wp = PL18_LW(pw)->ef_wk[0];

    if (pw->timer1 == 0) {
        pw->timer1++;
        pl_char_set(em, 1, 26);
    }
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->timer0 = 30;
        em->disp_pos.xx.w.h = wp->disp_pos.xx.w.h;
    }
    ef_char_move(wp);
    pl_char_move(pw);
    pl_rate_add(em);
    if (em->rate_x) {
        posx = em->disp_pos.xx.w.h - wp->disp_pos.xx.w.h;
        if (posx < 0) {
            posx = -posx;
        }
        if (posx < 5) {
            em->rate_x = 0;
            em->disp_pos.xx.w.h = wp->disp_pos.xx.w.h;
        }
    }
    pl_char_move(em);
}

/* the fling */
static void pl18_sp35(PLW *pw)
{
    PLW *em = pw->vs_player;
    WORK *wp = PL18_LW(pw)->ef_wk[0];

    if (--pw->timer0 < 0) {
        pw->routine_3++;
        em->disp_pos.xx.w.h = wp->disp_pos.xx.w.h;
        em->rate_x = 0;
        em->rate_y = -0x20000;
        em->rate_gx = 0;
        em->rate_gy = -0x8000;
        pl_char_set(em, 1, 23);
        ef_char_set2(wp, pw, 30);
        ef_char_set2(PL18_LW(pw)->ef_wk[1], pw, 31);
    } else {
        ef_char_move(wp);
        pl_char_move(em);
    }
    pl_char_move(pw);
}

/* once the opponent is 136 above the floor it falls from 216 above */
static void pl18_sp36(PLW *pw)
{
    PLW *em = pw->vs_player;
    WORK *wp = PL18_LW(pw)->ef_wk[0];

    pl_rate_add(em);
    pl_char_move(em);
    if (land_pos_ck2(em, 136) == 1) {
        pw->routine_3++;
        pw->muteki_flag = 0;
        pw->muteki_timer = 0;
        pw->timer0 = 0;
        em->rate_x = 0;
        em->rate_y = -0x20000;
        em->rate_gx = 0;
        em->rate_gy = -0x8000;
        em->disp_pos.yy.w.h = pw->land_pos + 216;
        pl_char_set(em, 1, 42);
        pw->dir = -1;
        pl_char_set(pw, 2, 17);
    } else {
        ef_char_move(wp);
        ef_char_move(PL18_LW(pw)->ef_wk[1]);
        pl_char_move(pw);
    }
}

/* the landing */
static void pl18_sp37(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (--pw->timer0 < 0) {
        pl_rate_add(em);
        pl_char_move(em);
        if (land_pos_ck(em) == 1) {
            pw->routine_3++;
            pw->timer0 = 32;
            cam_shake_set(0);
            land_pos_set(em);
            pl_char_set(em, 1, 20);
            catch_out(pw, 39);
            CpSnd_cm_vo_Req(em, 52);
            ef_gr_hit_set(em, 0, 0);
        }
    }
}

static void pl18_sp38(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* Special move 4, a super: shots (pshl18 magic, types 0 to 3) one after another, each once the last has hit;
   a win with it ends in the special win pose. */
static void pl18_sp4(PLW *pw)
{
    static void (*pl18_sp4_tbl[9])(PLW *) = {
        pl18_sp40, pl18_sp41, pl18_sp42, pl18_sp43, pl18_sp44, pl18_sp45, pl18_sp46, pl18_sp47, pl18_sp48,
    };

    pw->routine_2 = 8;
    pl18_sp4_tbl[pw->routine_3](pw);
}

static void pl18_sp40(PLW *pw)
{
    pw->routine_3++;
    PL18_LW(pw)->win_no = 0;
    combo_calc(pw);
    if (pw->jump_flag) {
        pl_char_set(pw, 2, 40);
        ef_vesex_set(pw, -12, 112, 1);
    } else {
        pw->muteki_timer = 8;
        pl_char_set(pw, 2, 37);
        ef_vesex_set(pw, -23, 112, 1);
    }
}

static void pl18_sp41(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->timer0 = 96;
        pw->timer1 = 0;
        pshl18_magic_set(pw, 0);
    } else {
        pl_char_move(pw);
    }
}

static inline void pl18_sp4_end(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->jump_flag) {
        pl_char_set(pw, 2, 42);
    } else {
        pl_char_set(pw, 2, 39);
    }
}

/* Waits on the first shot. If it is not out after a frame, the move ends; on a hit the next one follows. Once it
   is gone or bursting, the move ends when timer0 runs out. */
static void pl18_sp42(PLW *pw)
{
    HITW *wp = pw->pl_shl_adrs;

    pw->timer0--;
    if (wp == 0) {
        if (pw->timer1 == 0) {
            pw->timer1++;
        } else {
            pl18_sp4_end(pw);
        }
        return;
    }
    if (pw->shl_hit_flag > 0) {
        pw->routine_3 = 4;
        pw->timer0 = 49;
        pw->muteki_flag = 1;
    } else if (pw->pl_shl_adrs == 0) {
        if (pw->timer0 < 0) {
            pl18_sp4_end(pw);
        }
    } else if (wp->routine_0 >= 2 && pw->timer0 < 0) {
        pl18_sp4_end(pw);
    }
}

static void pl18_sp43(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.seq_type < 0) {
        pw->muteki_flag = 0;
        pw->pl_atck_flag = 0;
        if (em->damage_new < 0) {
            PL18_LW(pw)->win_no = 1;
        }
        pw->pl_color_chg = 0;
        if (pw->jump_flag) {
            pl_to_ochi(pw);
        } else {
            pl_to_normal(pw);
        }
    } else {
        pl_char_move(pw);
        if (pw->jump_flag == 0 && pw->trans.chr01) {
            pw->trans.chr01 = 0;
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
    }
}

/* after timer0, the next shot at the animation's mark */
static void pl18_sp44(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->timer0 = 0;
        if (pw->trans.chr01) {
            pw->routine_3++;
            pw->trans.chr01 = 0;
            pw->timer0 = 96;
            pshl18_magic_set(pw, 1);
        } else {
            pl_char_move(pw);
        }
    }
}

/* the move ends unless the shot hits within timer0 */
static void pl18_sp45(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pl18_sp4_end(pw);
    } else if (pw->shl_hit_flag) {
        pw->routine_3++;
        pw->timer0 = 43;
    }
}

static void pl18_sp46(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->timer0 = 0;
        if (pw->trans.chr01) {
            pw->routine_3++;
            pw->trans.chr01 = 0;
            pw->timer0 = 96;
            pshl18_magic_set(pw, 2);
        } else {
            pl_char_move(pw);
        }
    }
}

static void pl18_sp47(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pl18_sp4_end(pw);
    } else if (pw->shl_hit_flag) {
        pw->routine_3++;
        pw->timer0 = 43;
    }
}

/* the last shot */
static void pl18_sp48(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->timer0 = 0;
        if (pw->trans.chr01) {
            pshl18_magic_set(pw, 3);
            pl18_sp4_end(pw);
        } else {
            pl_char_move(pw);
        }
    }
}

/* Special move 5, the pursuit on a downed opponent: the fighter appears above them and drops; on a hit it springs
   back, the EX one after a further attack with an effect (pls18 set 5, ef_wk[3]). */
static void pl18_sp5(PLW *pw)
{
    static void (*pl18_sp5_tbl[8])(PLW *) = {
        pl18_sp50, pl18_sp51, pl18_sp52, pl18_sp53, pl18_sp54, pl18_sp55, pl18_sp56, pl18_sp57,
    };

    pl18_sp5_tbl[pw->routine_3](pw);
}

static void pl18_sp50(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    pw->scr_stop_req = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 0, 88, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, 31);
}

/* the fighter vanishes, with effects at four places */
static void pl18_sp51(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pls18_set(pw, 3);
        pw->timer0 = 0;
        pls18_set(pw, 4);
        pw->timer0++;
        pls18_set(pw, 4);
        pw->timer0++;
        pls18_set(pw, 4);
        pw->timer0++;
        pls18_set(pw, 4);
    }
}

/* it appears 48 above the opponent */
static void pl18_sp52(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 3;
        pw->disp_pos = em->disp_pos;
        pw->disp_pos.yy.w.h += 48;
        pw->jump_flag = 1;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = -0x8000;
        pw->hit_flag = 0;
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 33);
        } else {
            pl_char_set(pw, 2, 32);
        }
    } else {
        pl_char_move(pw);
    }
}

static inline void pl18_sp5_back(PLW *pw)
{
    pw->routine_3 = 4;
    pw->jump_flag = 1;
    pw->rate_x = -0x20000;
    pw->rate_gx = 0;
    pw->rate_y = 0x8000;
    pw->rate_gy = -0xF00;
    rate_x_dir(pw);
    pl_char_set(pw, 2, 35);
}

/* the drop, after timer0 */
static void pl18_sp53(PLW *pw)
{
    if (--pw->timer0 < 0) {
        if (pw->hit_flag) {
            if (pw->atck_level == 3) {
                pw->routine_3 = 6;
                pw->timer0 = 16;
                pls18_set(pw, 5);
                pl_char_set(pw, 2, 34);
            } else {
                pl18_sp5_back(pw);
            }
        } else {
            pl_rate_add_y(pw);
            if (land_pos_ck(pw) == 1) {
                pw->routine_3 = 5;
                pw->jump_flag = 0;
                land_pos_set(pw);
                pl_land_sd(pw);
                ef_gr_set(pw, 0, 0);
                pl_char_set(pw, 2, 36);
            }
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl18_sp54(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

static void pl18_sp55(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the effect sits 128 above the fighter, or 116 while trans.chr00 is set */
static inline void pl18_sp5_efct_pos(PLW *pw, WORK *wp)
{
    short ofs;

    switch (pw->trans.chr00) {
    case 0:
        ofs = 128;
        break;
    default:
        ofs = 116;
        break;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + ofs;
}

/* the EX one: the effect sinks 8 a frame for timer0, then takes its place */
static void pl18_sp56(PLW *pw)
{
    WORK *wp = PL18_LW(pw)->ef_wk[3];

    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pl18_sp5_efct_pos(pw, wp);
    } else {
        wp->disp_pos.yy.w.h -= 8;
    }
}

static void pl18_sp57(PLW *pw)
{
    WORK *wp = PL18_LW(pw)->ef_wk[3];

    if (pw->trans.seq_type < 0) {
        wp->routine_1++;
        pl18_sp5_back(pw);
    } else {
        pl_char_move(pw);
        pl18_sp5_efct_pos(pw, wp);
    }
}

/* special move 6, the taunt */
static void pl18_sp6(PLW *pw)
{
    static void (*pl18_sp6_tbl[3])(PLW *) = {
        pl18_sp60,
        pl18_sp61,
        pl_suki_move,
    };

    pl18_sp6_tbl[pw->routine_3](pw);
}

static void pl18_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 7);
}

static void pl18_sp61(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 6);
    } else {
        pl_char_move(pw);
    }
}

/* Special move 7: shots (pshl18 sabaki) by level, three for the EX one. The computer waits sp7_flag frames
   before it uses it again. */
static void pl18_sp7(PLW *pw)
{
    static void (*pl18_sp7_tbl[3])(PLW *) = {
        pl18_sp70,
        pl18_sp71,
        pl18_sp72,
    };

    pl18_sp7_tbl[pw->routine_3](pw);
}

static void pl18_sp70(PLW *pw)
{
    pw->routine_3++;
    PL18_LW(pw)->sp7_flag = 120;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -30, 112, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 27);
}

static void pl18_sp71(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        if (pw->atck_level == 3) {
            pshl18_sabaki_set(pw, 3);
            pshl18_sabaki_set(pw, 4);
            pshl18_sabaki_set(pw, 5);
        } else {
            pshl18_sabaki_set(pw, pw->atck_level);
        }
    }
    pl_char_move(pw);
}

static void pl18_sp72(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_ochi(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl18_nage(PLW *pw)
{
    pl_to_normal(pw);
}

/* The dashes. A back dash against the wall instead vanishes and comes back at the screen's other side, facing
   the other way (dash4 on). */
void pl18_dash(PLW *pw)
{
    static void (*pl18_dash_tbl[9])(PLW *) = {
        pl18_dash0, pl18_dash1, pl18_dash2, pl18_dash3, pl18_dash4, pl18_dash5, pl18_dash6, pl18_dash7, pl18_dash8,
    };

    pl18_dash_tbl[pw->routine_3](pw);
}

void pl18_dash0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->timer0 = 3;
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
        if ((pw->chr_dir == 0 && pw->pl_kabe_flag == 2) || (pw->chr_dir == 1 && pw->pl_kabe_flag == 1)) {
            pw->routine_3 = 4;
            pw->scr_stop_req = 1;
            pw->out_range_flag = 1;
            pw->timer0 = 29;
            pw->muteki_flag = 1;
            pw->muteki_timer = -1;
            pl_char_set(pw, 2, 0);
        }
    }
    rate_x_dir(pw);
}

void pl18_dash1(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
    pl_rate_add_x(pw);
}

/* the stop, turning to face the opponent if need be */
static inline void pl18_dash_end(PLW *pw)
{
    pw->routine_3 = 3;
    if (pl_turn_ck(pw) == 1) {
        pl_to_normal(pw);
        pl_turn_set(pw);
    } else {
        pl_rune_sd(pw);
        pl_to_normal(pw);
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 34);
        } else {
            pl_char_set(pw, 0, 35);
        }
    }
}

/* The player may stop it with the lever pulled against it, or attack out of it, keeping its speed but slowing. */
void pl18_dash2(PLW *pw)
{
    short lever;

    if (pw->trans.seq_type < 0) {
        pl18_dash_end(pw);
    } else {
        if (pw->pl_enemy_flag == 0) {
            if (pw->dir == 1) {
                lever = KEY_BACK;
            } else {
                lever = KEY_FORWARD;
            }
            if (pw->pl_sw_buff.new & lever) {
                pl18_dash_end(pw);
            } else if (pl_atck_ck(pw) == 1) {
                PL18_LW(pw)->dash_x = pw->rate_x;
                pl_atck_set(pw);
                pw->chain_disable = 1;
                pl18_atck(pw);
                pw->cancel_cnt = 0;
                pw->sp_cancel_cnt = 0;
                pw->chain_disable = 1;
                pw->rate_x = PL18_LW(pw)->dash_x;
                if (pw->dir == 1) {
                    pw->rate_gx = -0x2400;
                } else {
                    pw->rate_gx = 0x1E00;
                }
                if (pw->chr_dir == 0) {
                    pw->rate_gx = -pw->rate_gx;
                }
            }
        }
        pl_char_move(pw);
        pl_rate_add_x(pw);
    }
}

void pl18_dash3(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->pl_stand_flag == 0) {
            pl_to_normal(pw);
        } else {
            pl_to_sit(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

void pl18_dash4(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->timer0 = 3;
    }
    pl_char_move(pw);
    pl_rate_add_x(pw);
}

void pl18_dash5(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->timer0 = 2;
        pw->chr_dir ^= 1;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 272;
        } else {
            pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 272;
        }
        pl_char_set(pw, 0, 32);
    }
}

void pl18_dash6(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->timer0 = 19;
    }
}

void pl18_dash7(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->scr_stop_req = 0;
        pw->out_range_flag = 0;
        pw->muteki_flag = 0;
        pw->muteki_timer = 0;
        pl18_dash_end(pw);
    } else {
        pl_char_move(pw);
        pl_rate_add_x(pw);
    }
}

void pl18_dash8(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->pl_stand_flag == 0) {
            pl_to_normal(pw);
        } else {
            pl_to_sit(pw);
        }
    } else {
        pl_char_move(pw);
        pl_rate_add_x(pw);
        if (pw->rate_x > 0) {
            if (pw->rate_gx > 0) {
                pw->rate_x = 0;
                pw->rate_gx = 0;
            }
        } else if (pw->rate_gx < 0) {
            pw->rate_x = 0;
            pw->rate_gx = 0;
        }
    }
}

