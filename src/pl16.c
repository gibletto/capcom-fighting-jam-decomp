/* Demitri: win pose, entrance, normal and jumping attacks, special moves and super combos, throws, dash and
   getting up. Each move is a run of steps picked by routine_3 from a table. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "check.h"
#include "eft.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "pl16.h"
#include "pshl16.h"
#include "pls16.h"
#include "efct16.h"
#include "set05.h"

static void pl16_win0(PLW *pw);
static void pl16_win1(PLW *pw);
static void pl16_win2(PLW *pw);
static void pl16_win3(PLW *pw);
static void pl16_appear0(PLW *pw);
static void pl16_appear1(PLW *pw);
static void pl16_nml_p00(PLW *pw);
static void pl16_nml_k00(PLW *pw);
static void pl16_sit_p00(PLW *pw);
static void pl16_sit_k00(PLW *pw);
static void pl16_jatck00(PLW *pw);
static int cmd_chaos_ck(PLW *pw);
static int cmd_ride_ck(PLW *pw);
static int cmd_cradle_ck(PLW *pw);
static int cmd_spin_ck(PLW *pw);
static void pl16_sp0(PLW *pw);
static void pl16_sp00(PLW *pw);
static void pl16_sp01(PLW *pw);
static void pl16_sp02(PLW *pw);
static void pl16_sp03(PLW *pw);
static void pl16_sp04(PLW *pw);
static void pl16_sp1(PLW *pw);
static void pl16_sp10(PLW *pw);
static void pl16_sp11(PLW *pw);
static void pl16_sp12(PLW *pw);
static void pl16_sp13(PLW *pw);
static void pl16_sp14(PLW *pw);
static void pl16_sp2(PLW *pw);
static void pl16_sp20(PLW *pw);
static void pl16_sp21(PLW *pw);
static void pl16_sp22(PLW *pw);
static void pl16_sp23(PLW *pw);
static void pl16_sp24(PLW *pw);
static void pl16_sp25(PLW *pw);
static void pl16_sp3(PLW *pw);
static void pl16_sp30(PLW *pw);
static void pl16_sp31(PLW *pw);
static void pl16_sp32(PLW *pw);
static void pl16_sp33(PLW *pw);
static void pl16_sp4(PLW *pw);
static void pl16_sp40(PLW *pw);
static void pl16_sp41(PLW *pw);
static void pl16_sp42(PLW *pw);
static void pl16_sp43(PLW *pw);
static void pl16_sp44(PLW *pw);
static void pl16_sp45(PLW *pw);
static void pl16_sp46(PLW *pw);
static void pl16_sp5(PLW *pw);
static void pl16_sp50(PLW *pw);
static void pl16_sp51(PLW *pw);
static void pl16_sp52(PLW *pw);
static void pl16_sp53(PLW *pw);
static void pl16_sp54(PLW *pw);
static void pl16_sp55(PLW *pw);
static void pl16_sp6(PLW *pw);
static void pl16_sp60(PLW *pw);
static void pl16_sp61(PLW *pw);
static void pl16_sp62(PLW *pw);
static void pl16_sp63(PLW *pw);
static void pl16_sp7(PLW *pw);
static void pl16_sp70(PLW *pw);
static void pl16_sp71(PLW *pw);
static void pl16_sp72(PLW *pw);
static void pl16_sp8(PLW *pw);
static void pl16_sp80(PLW *pw);
static void pl16_sp81(PLW *pw);
static void pl16_sp82(PLW *pw);
static void pl16_spa(PLW *pw);
static void pl16_spa0(PLW *pw);
static void pl16_spb(PLW *pw);
static void pl16_spb0(PLW *pw);
static void pl16_spb1(PLW *pw);
static void pl16_spb2(PLW *pw);
static void pl16_spb3(PLW *pw);
static void pl16_spb4(PLW *pw);
static void pl16_spb5(PLW *pw);
static void pl16_nage0(PLW *pw);
static void pl16_nage1(PLW *pw);
static void pl16_nage2(PLW *pw);
static void pl16_nage3(PLW *pw);
static void pl16_nage4(PLW *pw);
static void pl16_hiza0(PLW *pw);
static void pl16_hiza1(PLW *pw);
static void pl16_jnage0(PLW *pw);
void pl16_dash0(PLW *pw);
void pl16_dash1(PLW *pw);
void pl16_dash2(PLW *pw);
void pl16_oki0(PLW *pw);
void pl16_oki1(PLW *pw);
void pl16_oki2(PLW *pw);

void pl16_init(PLW *pw)
{
    pw->color_flag = 1;
    PL16_LW(pw)->redash = 0;
    efct16_set(pw);
}

/* The win pose */

void pl16_win(PLW *pw)
{
    static void (*pl16_win_tbl[4])(PLW *) = { pl16_win0, pl16_win1, pl16_win2, pl16_win3 };

    pl16_win_tbl[pw->routine_3](pw);
}

static void pl16_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl16_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl16_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl16_win3(PLW *pw)
{
    score_wait_wait(pw);
}

/* The entrance */

void pl16_appear(PLW *pw)
{
    static void (*pl16_appear_tbl[2])(PLW *) = { pl16_appear0, pl16_appear1 };

    pl16_appear_tbl[pw->routine_3](pw);
}

static void pl16_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 80);
}

static void pl16_appear1(PLW *pw)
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

void pl16_atck(PLW *pw)
{
    static void (*pl16_np_tbl[2])(PLW *) = { pl16_nml_p00, pl_atck_move };
    static void (*pl16_nk_tbl[2])(PLW *) = { pl16_nml_k00, pl_atck_move };
    static void (*pl16_sp_tbl[2])(PLW *) = { pl16_sit_p00, pl_atck_move };
    static void (*pl16_sk_tbl[2])(PLW *) = { pl16_sit_k00, pl_atck_move };
    static void (*pl16_jatck_tbl[1])(PLW *) = { pl16_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl16_np_tbl[pw->routine_3](pw);
        } else {
            pl16_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl16_sp_tbl[pw->routine_3](pw);
        } else {
            pl16_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl16_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches: near or far by the distance to the opponent */
static void pl16_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 28) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->em_target_dist < 32) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->em_target_dist < 36) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the standing kicks: near or far by the distance to the opponent */
static void pl16_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 40) {
            chr_no = 6;
        } else {
            chr_no = 7;
        }
        pw->sit_grd_req = 1;
        pl_atck_nml(pw, chr_no);
        return;
    case 1:
        if (pw->em_target_dist < 52) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->em_target_dist < 60) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl16_sit_p00(PLW *pw)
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

static void pl16_sit_k00(PLW *pw)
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

static void pl16_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* The jumping attacks */

void pl16_jatck_set(PLW *pw)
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

/* The commands, each starting its move. Started from a dash, a move keeps the dash's facing. */

/* notes whether it is dashing, the normal routine 9 */
static inline void pl16_dash_ck(PLW *pw)
{
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 9) {
        PL16_LW(pw)->in_dash = 1;
    } else {
        PL16_LW(pw)->in_dash = 0;
    }
}

/* special move 4 */
static inline int cmd_round1_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    cw->pl_sw_flag = 1;
    if (round1_p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->dir = 0;
        if (PL16_LW(pw)->in_dash == 0) {
            pw->dir++;
            pw->chr_dir = pw->pl_chr_dir;
        }
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 3 */
static inline int cmd_ab6ee_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    cw->pl_sw_flag = 1;
    if (btn_ab6ee_check(pw, cw) == 1 && super_ck(pw) == 1 && pl_btn_ck(pw) == 1) {
        pw->pl_sp_kind = 3;
        if (PL16_LW(pw)->in_dash == 0) {
            pw->chr_dir = pw->pl_chr_dir;
        }
        pl_super_set(pw);
        pw->pl_atck_flag = 0;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 6 */
static inline int cmd_263k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    cw->pl_sw_flag = 1;
    if (cmd_263k_check(pw, cw) == 1 && cmd_KK_check(pw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pw->pl_sp_kind = 6;
        if (PL16_LW(pw)->in_dash == 0) {
            pw->chr_dir = pw->pl_chr_dir;
        }
        pl_super_set(pw);
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 11 */
static inline int cmd_263p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[11];

    cw->pl_sw_flag = 1;
    if (cmd_263p_check(pw, cw) == 1 && cmd_PP_check(pw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 11;
        pw->pl_atck_flag = 0;
        pw->atck_level = 2;
        if (PL16_LW(pw)->in_dash == 0) {
            pw->chr_dir = pw->pl_chr_dir;
        }
        pl_com_all_clr(pw);
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 10;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* With loca_flag set, super combo 11 is left out and special move 4 comes before super combo 3. */
void pl16_special_ck(PLW *pw)
{
    pl16_dash_ck(pw);
    if (pw->gc_grv_flag == 0) {
        if (Sys->loca_flag) {
            if (cmd_round1_p_ck(pw)) {
                return;
            }
            if (cmd_ab6ee_ck(pw)) {
                return;
            }
            if (cmd_263k_ck(pw)) {
                return;
            }
            if (cmd_cradle_ck(pw)) {
                return;
            }
            if (cmd_chaos_ck(pw)) {
                return;
            }
            if (cmd_spin_ck(pw)) {
                return;
            }
            if (cmd_ride_ck(pw)) {
                return;
            }
        } else {
            if (cmd_ab6ee_ck(pw)) {
                return;
            }
            if (cmd_round1_p_ck(pw)) {
                return;
            }
            if (cmd_263p_ck(pw)) {
                return;
            }
            if (cmd_263k_ck(pw)) {
                return;
            }
            if (cmd_cradle_ck(pw)) {
                return;
            }
            if (cmd_chaos_ck(pw)) {
                return;
            }
            if (cmd_spin_ck(pw)) {
                return;
            }
            if (cmd_ride_ck(pw)) {
                return;
            }
        }
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
    if (cmd_gc16_ck(pw)) {
        return;
    }
}

/* the guard cancel */
int cmd_gc16_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    cw->pl_sw_flag = 1;
    if (pw->gc_atck_flag == 1 && cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_gc_set(pw);
        pl_sp_punch(pw, cw);
        if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

int em16_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl16_dash_ck(pw);
    switch (pw->pl_sp_kind) {
    case 0:
    case 1:
        if (pw->jump_flag == 0) {
            if (PL16_LW(pw)->in_dash) {
                pw->pl_sp_kind = 1;
            } else {
                pw->pl_sp_kind = 0;
            }
            em_es_checker(pw);
            return 1;
        }
        break;
    case 7:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 8:
        if (pw->jump_flag && pw->pl_shl_cnt == 0 && pw->land_pos + 56 <= pw->disp_pos.yy.w.h) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 11:
        pw->pl_atck_flag = 0;
        if (Sys->loca_flag) {
            return 0;
        }
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 3:
        pw->pl_atck_flag = 0;
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 6:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 2:
        em_es_checker(pw);
        return 1;
    case 4:
        pw->dir = 0;
    case 10:
        pw->pl_atck_flag = 0;
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 5:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            em_es_checker(pw);
            return 1;
        }
        break;
    }
    return 0;
}

/* special moves 7 on the ground and 8 in the air, the type 0 and 1 shots: one at a time, and in the air only
   high enough */
static int cmd_chaos_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    cw->pl_sw_flag = 1;
    if (cmd_236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 7;
                if (PL16_LW(pw)->in_dash == 0) {
                    pw->chr_dir = pw->pl_chr_dir;
                }
                pw->pl_atck_flag = 1;
                pl_sp_punch(pw, cw);
                if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
                    pw->atck_level = 3;
                    pw->routine_2 = 11;
                }
                return 1;
            }
        } else if (pw->land_pos + 56 <= pw->disp_pos.yy.w.h && pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 8;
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

/* special move 5: up and a kick, while the opponent is down */
static int cmd_ride_ck(PLW *pw)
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

/* special move 0, or 1 from a dash */
static int cmd_cradle_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    cw->pl_sw_flag = 1;
    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        if (PL16_LW(pw)->in_dash) {
            pw->pl_sp_kind = 1;
        } else {
            pw->pl_sp_kind = 0;
            pw->chr_dir = pw->pl_chr_dir;
        }
        pl_special_set(pw);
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

/* special move 2, on the ground or in the air */
static int cmd_spin_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    cw->pl_sw_flag = 1;
    if (cmd_214k_check(pw, cw) == 1) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pw->pl_sp_kind = 2;
                if (PL16_LW(pw)->in_dash == 0) {
                    pw->chr_dir = pw->pl_chr_dir;
                }
                pl_special_set(pw);
                pw->pl_atck_flag = 1;
                pl_sp_kick(pw, cw);
                if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
                    pw->atck_level = 3;
                    pw->routine_2 = 11;
                }
                return 1;
            }
        } else if (pl_sp_ok_ck2(pw) == 1) {
            pw->pl_sp_kind = 2;
            pl_special_set(pw);
            pw->pl_atck_flag = 1;
            pl_sp_kick(pw, cw);
            if (cmd_KK_check(pw) == 1 && especial_ck(pw) == 1) {
                pw->atck_level = 3;
                pw->routine_2 = 11;
            }
            return 1;
        }
    }
    return 0;
}

void em16_special(PLW *pw)
{
    pl16_special(pw);
}

/* inlined into em16_special, and kept whole for the move table */
#pragma auto_inline on
void pl16_special(PLW *pw)
{
    static void (*pl16_sp_tbl[12])(PLW *) = {
        pl16_sp0, pl16_sp1, pl16_sp2, pl16_sp3, pl16_sp4, pl16_sp5,
        pl16_sp6, pl16_sp7, pl16_sp8, pl16_sp0, pl16_spa, pl16_spb,
    };

    pl16_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* The special moves and super combos */

/* special moves 0 and 9, the guard cancel: a rising strike */
static void pl16_sp0(PLW *pw)
{
    static void (*pl16_sp0_tbl[5])(PLW *) = { pl16_sp00, pl16_sp01, pl16_sp02, pl16_sp03, pl16_sp04 };

    pl16_sp0_tbl[pw->routine_3](pw);
}

static void pl16_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -23, 62, 0);
    } else {
        super_add(pw, 4);
    }
    if (pw->pl_sp_kind == 0) {
        pl_char_set(pw, 2, pw->atck_level + 8);
    } else {
        pl_char_set(pw, 2, pw->atck_level + 51);
    }
    if (pw->pl_sp_kind != 9) {
        pw->muteki_timer = 6;
    }
}

static void pl16_sp01(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_gy = -0x4000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_y = 0x48000;
            break;
        case 1:
            pw->rate_y = 0x54000;
            break;
        case 2:
            pw->rate_y = 0x60000;
            break;
        case 3:
            pw->rate_y = 0x60000;
            break;
        }
    }
    pl_char_move(pw);
}

static void pl16_sp02(PLW *pw)
{
    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        if (pw->pl_sp_kind == 0) {
            pl_char_set(pw, 2, 12);
        } else {
            pl_char_set(pw, 2, 55);
        }
    }
}

static void pl16_sp03(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        if (pw->pl_sp_kind == 0) {
            pl_char_set(pw, 2, 13);
        } else {
            pl_char_set(pw, 2, 56);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl16_sp04(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 1: the rising strike from a dash, which goes forward */
static void pl16_sp1(PLW *pw)
{
    static void (*pl16_sp1_tbl[5])(PLW *) = { pl16_sp10, pl16_sp11, pl16_sp12, pl16_sp13, pl16_sp14 };

    pl16_sp1_tbl[pw->routine_3](pw);
}

static void pl16_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    pw->muteki_timer = 6;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -23, 62, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 14);
}

static void pl16_sp11(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_gy = -0x4000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x20000;
            pw->rate_gx = -0x800;
            pw->rate_y = 0x48000;
            break;
        case 1:
            pw->rate_x = 0x38000;
            pw->rate_gx = -0x1000;
            pw->rate_y = 0x50000;
            break;
        case 2:
            pw->rate_x = 0x50000;
            pw->rate_gx = -0x1A00;
            pw->rate_y = 0x58000;
            break;
        case 3:
            pw->rate_x = 0x50000;
            pw->rate_gx = -0x1A00;
            pw->rate_y = 0x58000;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

static void pl16_sp12(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 18);
    }
}

static void pl16_sp13(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 19);
    } else {
        pl_char_move(pw);
    }
}

static void pl16_sp14(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 2: it vanishes in a flash, comes back above and ahead by the strength, and drops; a hit springs
   it back off */
static void pl16_sp2(PLW *pw)
{
    static void (*pl16_sp2_tbl[6])(PLW *) = { pl16_sp20, pl16_sp21, pl16_sp22, pl16_sp23, pl16_sp24, pl16_sp25 };

    pl16_sp2_tbl[pw->routine_3](pw);
}

static void pl16_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 50);
        ef_vesex_set(pw, 0, 69, 0);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, 20);
    }
}

static void pl16_sp21(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 3;
    }
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pls16_set(pw, 0);
        pl_smoke_sd(pw);
    }
    pl_char_move(pw);
}

/* gone from the screen, it moves ahead and up */
static void pl16_sp22(PLW *pw)
{
    short pos;

    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->in_screen = 0;
        pw->muteki_flag = 1;
        pw->jump_flag = 1;
        pw->timer0 = 3;
        pw->hit_flag = 0;
        switch (pw->atck_level) {
        case 0:
            pos = 0;
            break;
        case 1:
        case 3:
            pos = 96;
            break;
        case 2:
            pos = 192;
            break;
        }
        if (pw->chr_dir == 0) {
            pos = -pos;
        }
        pw->disp_pos.xx.w.h += pos;
        pw->disp_pos.yy.w.h = pw->land_pos + 96;
    }
    pl_char_move(pw);
}

static void pl16_sp23(PLW *pw)
{
    if (pw->timer0) {
        pw->timer0--;
    } else {
        pw->routine_3++;
        pw->in_screen = 1;
        pw->timer0 = 8;
        pw->timer1 = 3;
        pw->muteki_flag = 0;
        pw->rate_x = 0x58000;
        pw->rate_gx = 0;
        pw->rate_y = -0x50000;
        pw->rate_gy = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 23);
        } else {
            pl_char_set(pw, 2, 22);
        }
    }
}

/* Dropping: it waits timer0 frames first. Short of the EX version, timer1 hits make it spring back. */
static void pl16_sp24(PLW *pw)
{
    if (pw->timer0) {
        pw->timer0--;
    } else {
        pl_rate_add(pw);
        if (land_pos_ck(pw) == 1) {
            pw->jump_flag = 0;
            pl_land_sd(pw);
            land_pos_set(pw);
            ef_gr_set(pw, 0, 0);
            pl_to_normal(pw);
            return;
        }
    }
    if (pw->atck_level != 3 && pw->hit_flag) {
        pw->hit_flag = 0;
        if (--pw->timer1 <= 0) {
            pw->routine_3++;
            pw->rate_x >>= 2;
            pw->rate_x = -pw->rate_x;
            pw->rate_y = -pw->rate_y;
            pw->rate_gy = -0x5400;
            pl_char_set(pw, 2, 24);
            return;
        }
    }
    pl_char_move(pw);
}

static void pl16_sp25(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    }
}

/* super combo 3: a rush that catches */
static void pl16_sp3(PLW *pw)
{
    static void (*pl16_sp3_tbl[4])(PLW *) = { pl16_sp30, pl16_sp31, pl16_sp32, pl16_sp33 };

    pw->routine_2 = 8;
    pl16_sp3_tbl[pw->routine_3](pw);
}

static void pl16_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 30;
    pw->rate_x = 0x30000;
    pw->rate_gx = 0;
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
    combo_calc(pw);
    pl_char_set(pw, 2, 25);
    ef_vesex_set(pw, 0, 112, 1);
}

static void pl16_sp31(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (--pw->timer0 <= 0) {
        pl_to_normal(pw);
    } else if (catch_check(pw, 75) == 1) {
        pw->routine_3++;
        ok_catch(pw);
        pw->jump_flag = 1;
        pl_char_move(pw);
        pl_catch_sd(pw);
        pl_char_set(pw, 2, 26);
    }
}

/* the hold: a hit each time the animation asks, with the hit's number from chr00 */
static void pl16_sp32(PLW *pw)
{
    if (pw->trans.chr00) {
        ef_phit_set(pw, -36, 94);
        catch_dm_calc3(pw, pw->trans.chr00);
        pw->trans.chr00 = 0;
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 76);
    }
    pl_char_move(pw);
    catch_hosei0(pw);
}

static void pl16_sp33(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 4: a grab that leaps up with the opponent and slams it down */
static void pl16_sp4(PLW *pw)
{
    static void (*pl16_sp4_tbl[7])(PLW *) = {
        pl16_sp40, pl16_sp41, pl16_sp42, pl16_sp43, pl16_sp44, pl16_sp45, pl16_sp46,
    };

    pl16_sp4_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl16_sp40(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        ef_vesex_set(pw, -25, 76, 0);
        especial_calc(pw);
    }
    pl_char_set(pw, 2, 32);
}

static void pl16_sp41(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 33);
    } else if (pw->trans.chr01 == 0 && catch_check(pw, 62) == 1) {
        pw->routine_3 = 3;
        if (pw->atck_level != 3) {
            super_add(pw, 8);
        }
        ok_catch(pw);
        pw->jump_flag = 1;
        pl_char_move(pw);
        pl_catch_sd(pw);
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 36);
        } else {
            pl_char_set(pw, 2, 34);
        }
    }
    pl_char_move(pw);
}

static void pl16_sp42(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl16_sp43(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_y = 0xC0000;
        pw->rate_gy = -0x8000;
    }
    pl_char_move(pw);
}

static void pl16_sp44(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_hit_set(em, 0, 0);
        pw->rate_x = -0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x32000;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        pl_char_set(pw, 2, 35);
    } else {
        pl_char_move(pw);
    }
}

static void pl16_sp45(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        if (pw->dir) {
            if (pw->atck_level == 3) {
                catch_out(pw, 85);
            } else {
                catch_out(pw, 62);
            }
        } else if (pw->atck_level == 3) {
            catch_out(pw, 97);
        } else {
            catch_out(pw, 96);
        }
    }
    pl_char_move(pw);
}

static void pl16_sp46(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 5: a leap onto the opponent on the ground; on a hit it springs back off, or for the EX version
   stays on it a while */
static void pl16_sp5(PLW *pw)
{
    static void (*pl16_sp5_tbl[6])(PLW *) = { pl16_sp50, pl16_sp51, pl16_sp52, pl16_sp53, pl16_sp54, pl16_sp55 };

    pl16_sp5_tbl[pw->routine_3](pw);
}

static void pl16_sp50(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 41);
        ef_vesex_set(pw, -6, 79, 0);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, 37);
    }
}

/* the leap reaches as far as the opponent */
static void pl16_sp51(PLW *pw)
{
    int pos;

    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pos = (pw->em_target_dist + 40) << 16 >> 5;
        if (pw->chr_dir == 0) {
            pos = -pos;
        }
        pw->rate_x = pos;
        PL16_LW(pw)->back_rate_x = -pos;
        pw->rate_gx = 0;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x8000;
    } else {
        pl_char_move(pw);
    }
}

static void pl16_sp52(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->hit_flag) {
        if (pw->atck_level == 3) {
            pw->routine_3 = 4;
            pw->timer0 = 10;
            pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
            pw->disp_pos.yy.w.h = em->disp_pos.yy.w.h + 16;
            pl_char_set(pw, 2, 39);
        } else {
            pw->routine_3++;
            pw->rate_x = PL16_LW(pw)->back_rate_x;
            pw->rate_y = -pw->rate_y;
            pl_char_set(pw, 2, 38);
        }
    } else {
        pl_rate_add(pw);
        pl_char_move(pw);
        if (land_pos_ck(pw) == 1) {
            pw->jump_flag = 0;
            pl_land_sd(pw);
            land_pos_set(pw);
            ef_gr_set(pw, 0, 0);
            pl_to_normal(pw);
        }
    }
}

static void pl16_sp53(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    }
}

static void pl16_sp54(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 40);
    } else {
        pl_char_move(pw);
    }
}

static void pl16_sp55(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3 = 3;
        pw->rate_x = PL16_LW(pw)->back_rate_x;
        pw->rate_y = -pw->rate_y;
        pl_char_set(pw, 2, 38);
    } else {
        pl_char_move(pw);
    }
}

/* super combo 6: the eight pieces of pshl16_db_set */
static void pl16_sp6(PLW *pw)
{
    static void (*pl16_sp6_tbl[4])(PLW *) = { pl16_sp60, pl16_sp61, pl16_sp62, pl16_sp63 };

    pw->routine_2 = 8;
    pl16_sp6_tbl[pw->routine_3](pw);
}

static void pl16_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->muteki_timer = 12;
    combo_calc(pw);
    pl_char_set(pw, 2, 27);
    ef_vesex_set(pw, 0, 100, 1);
}

static void pl16_sp61(PLW *pw)
{
    int i;

    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->timer0 = 80;
        for (i = 0; i < 8; i++) {
            pshl16_db_set(pw, i);
            pw->pl_shl_cnt++;
        }
    }
    pl_char_move(pw);
}

static void pl16_sp62(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 28);
    }
    pl_char_move(pw);
}

static void pl16_sp63(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        CpSnd_pl_vo_Req(pw, 46);
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 7: the type 0 shot */
static void pl16_sp7(PLW *pw)
{
    static void (*pl16_sp7_tbl[3])(PLW *) = { pl16_sp70, pl16_sp71, pl16_sp72 };

    pl16_sp7_tbl[pw->routine_3](pw);
}

static void pl16_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 2, 87, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level);
}

static void pl16_sp71(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pshl16_set(pw, 0)) {
            pw->pl_shl_cnt++;
        }
    }
    pl_char_move(pw);
}

static void pl16_sp72(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 8: the type 1 shot in the air; the jump all but stops, and the shot pushes it back */
static void pl16_sp8(PLW *pw)
{
    static void (*pl16_sp8_tbl[3])(PLW *) = { pl16_sp80, pl16_sp81, pl16_sp82 };

    pl16_sp8_tbl[pw->routine_3](pw);
}

static void pl16_sp80(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x >>= 3;
    pw->rate_gx >>= 3;
    pw->rate_y >>= 3;
    pw->rate_gy >>= 3;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -53, 69, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 4);
}

static void pl16_sp81(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pshl16_set(pw, 1)) {
            pw->pl_shl_cnt++;
        }
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x18000;
            break;
        case 1:
            pw->rate_x = 0x24000;
            break;
        case 2:
            pw->rate_x = 0x38000;
            break;
        case 3:
            pw->rate_x = 0x18000;
            break;
        }
        pw->rate_gx = 0;
        pw->rate_y = 0x20000;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

static void pl16_sp82(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the taunt */
static void pl16_spa(PLW *pw)
{
    static void (*pl16_spa_tbl[2])(PLW *) = { pl16_spa0, pl_suki_move };

    pl16_spa_tbl[pw->routine_3](pw);
}

static void pl16_spa0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 57);
}

/* super combo 11: a rush that catches; the opponent is held and struck with the burst of flashes, then thrown */
static void pl16_spb(PLW *pw)
{
    static void (*pl16_spb_tbl[6])(PLW *) = { pl16_spb0, pl16_spb1, pl16_spb2, pl16_spb3, pl16_spb4, pl16_spb5 };

    pw->routine_2 = 8;
    pl16_spb_tbl[pw->routine_3](pw);
}

static void pl16_spb0(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 34;
    pw->rate_x = 0x30000;
    pw->rate_gx = 0;
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
    combo_calc(pw);
    pl_char_set(pw, 2, 46);
    ef_vesex_set(pw, -19, 100, 1);
}

/* On the catch the opponent takes one of two poses: the rarer one one time in sixteen, or always with light
   and heavy punch and medium kick held. */
static void pl16_spb1(PLW *pw)
{
    PLW *em = pw->vs_player;
    int chr_no;

    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (--pw->timer0 <= 0) {
        pw->routine_3 = 5;
        pl_char_set(pw, 2, 47);
        pw->rate_x = 0;
        pw->rate_gx = 0;
    } else if (pw->trans.chr01 && catch_check(pw, 56) == 1) {
        pw->routine_3++;
        ok_catch(pw);
        em->pl_catch_prio = 1;
        pl_char_move(pw);
        pl_catch_sd(pw);
        pl_char_set(pw, 2, 49);
        pls16_set(pw, 1);
        pl_smoke_sd(em);
        if (pw->pl_enemy_flag == 0) {
            if (Rnd() & 15) {
                chr_no = 76;
            } else {
                chr_no = 77;
            }
            if ((pw->pl_sw_buff.new & KEY_BUTTON) == (KEY_LP | KEY_HP | KEY_MK)) {
                chr_no = 77;
            }
        } else {
            chr_no = 76;
        }
        pl_char_set(em, 1, chr_no);
        if (pw->chr_dir) {
            em->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + 64;
        } else {
            em->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - 64;
        }
    }
}

static void pl16_spb2(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_char_move(em);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
    }
}

static void pl16_spb3(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_char_move(em);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        gouki_mp_on();
        pw->routine_3++;
        pw->timer0 = 90;
    }
}

static void pl16_spb4(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        CpSnd_pl_vo_Req(em, 4);
    }
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pl_char_move(pw);
        em->pl_down_flag = 1;
        catch_out2(pw, 95);
        gouki_mp_off(em);
        pw->rate_x = -0x40000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
        pls16_set(pw, 1);
        pl_smoke_sd(em);
        pl_char_set(pw, 2, 58);
    }
}

static void pl16_spb5(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        pl_rate_add_x(pw);
    }
}

/* The throws: a leap and slam, on the ground or in the air; with nage_status set, a hold struck with knees
   (hiza) */

void pl16_nage(PLW *pw)
{
    static void (*pl16_nage_tbl[7])(PLW *) = {
        pl16_nage0, pl16_nage1, pl16_nage2, pl16_nage3, pl16_nage4, pl16_hiza0, pl16_hiza1,
    };
    static void (*pl16_jnage_tbl[4])(PLW *) = { pl16_jnage0, pl16_nage2, pl16_nage3, pl16_nage4 };

    if (pw->atck_status == 0) {
        pl16_nage_tbl[pw->routine_3](pw);
    } else {
        pl16_jnage_tbl[pw->routine_3](pw);
    }
    catch_hosei0(pw);
}

static void pl16_nage0(PLW *pw)
{
    if (pw->nage_status == 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 31);
    } else {
        pw->routine_3 = 5;
        pw->timer = 60;
        pw->timer0 = 0;
        pw->timer1 = 0;
        pl_char_set(pw, 2, 29);
    }
}

static void pl16_nage1(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_y = 0xA0000;
        pw->rate_gy = -0x8000;
    }
    pl_char_move(pw);
}

static void pl16_nage2(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
        if (pw->atck_status == 0) {
            catch_dm_calc(pw, 60);
        } else {
            catch_dm_calc(pw, 61);
        }
        ef_gr_hit_set(em, 0, 0);
        pw->rate_x = -0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x32000;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

static void pl16_nage3(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        catch_out(pw, 70);
    }
    pl_char_move(pw);
}

static void pl16_nage4(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the hold: a hit each time the animation asks, until the opponent is out of vitality or struggles free */
static void pl16_hiza0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -36, 94);
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 58);
        } else {
            catch_dm_calc3(pw, 58);
        }
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pl_char_set(pw, 2, 30);
            return;
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
}

static void pl16_hiza1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_out(pw, 59);
    }
    pl_char_move(pw);
}

static void pl16_jnage0(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0x30000;
        pw->rate_gy = -0x8000;
    }
    pl_char_move(pw);
}

/* The dash, forward with dir 1: the first leaves an afterimage. Dashing again runs straight into the next. */

void pl16_dash(PLW *pw)
{
    static void (*pl16_dash_tbl[3])(PLW *) = { pl16_dash0, pl16_dash1, pl16_dash2 };

    pl16_dash_tbl[pw->routine_3](pw);
}

void pl16_dash0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->sp_ok_flag = 1;
    if (PL16_LW(pw)->redash == 0) {
        ef_zanzo_set(pw, 7);
    }
    PL16_LW(pw)->redash = 0;
    if (pw->dir == 1) {
        pw->rate_x = pw->dash_rate_ptr->f_rate_x;
        pw->rate_y = pw->dash_rate_ptr->f_rate_y;
        pw->rate_gx = pw->dash_rate_ptr->f_rate_gx;
        pw->rate_gy = pw->dash_rate_ptr->f_rate_gy;
    } else {
        pw->rate_x = pw->dash_rate_ptr->b_rate_x;
        pw->rate_y = pw->dash_rate_ptr->b_rate_y;
        pw->rate_gx = pw->dash_rate_ptr->b_rate_gx;
        pw->rate_gy = pw->dash_rate_ptr->b_rate_gy;
    }
    rate_x_dir(pw);
}

void pl16_dash1(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 11;
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 34);
        } else {
            pl_char_set(pw, 0, 35);
        }
    }
}

void pl16_dash2(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->fdash_flag == 1) {
        if (pw->chr_dir == pw->pl_chr_dir) {
            pl_fdash_set(pw);
        } else {
            pl_bdash_set(pw);
            pw->chr_dir = pw->pl_chr_dir;
        }
        PL16_LW(pw)->redash = 1;
    } else if (pw->bdash_flag == 1) {
        if (pw->chr_dir == pw->pl_chr_dir) {
            pl_bdash_set(pw);
        } else {
            pl_fdash_set(pw);
            pw->chr_dir = pw->pl_chr_dir;
        }
        pw->chr_dir = pw->pl_chr_dir;
        PL16_LW(pw)->redash = 1;
    } else if (--pw->timer0 <= 0) {
        pw->sp_ok_flag = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* Getting up: with dir 1 or -1 it springs up moving one way or the other, else straight up */

void pl16_oki(PLW *pw)
{
    static void (*pl16_oki_tbl[3])(PLW *) = { pl16_oki0, pl16_oki1, pl16_oki2 };

    pl16_oki_tbl[pw->down_trans_r_no](pw);
}

void pl16_oki0(PLW *pw)
{
    pw->down_trans_r_no++;
    switch (pw->dir) {
    case 0:
    default:
        pw->rate_y = 0x55555;
        pw->rate_gy = -0x97B4;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pl_char_set(pw, 1, 25);
        break;
    case 1:
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x5555;
        pw->rate_x = -0x60000;
        pw->rate_gx = 0;
        pl_char_set(pw, 1, 49);
        break;
    case -1:
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x5555;
        pw->rate_x = 0x60000;
        pw->rate_gx = 0;
        pl_char_set(pw, 1, 51);
        break;
    }
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
    }
}

void pl16_oki1(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->down_trans_r_no++;
        pw->jump_flag = -1;
    }
    pl_char_move(pw);
}

void pl16_oki2(PLW *pw)
{
    pl_jump_sub(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_dm45_sub(pw);
    }
}
