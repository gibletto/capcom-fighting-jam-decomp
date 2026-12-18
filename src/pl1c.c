/* pl1c: win pose, entrance, normal and jumping attacks, special moves and super combos, and throws. Each move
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
#include "pl1c.h"

static void pl1c_win0(PLW *pw);
static void pl1c_win1(PLW *pw);
static void pl1c_win2(PLW *pw);
static void pl1c_win3(PLW *pw);
static void pl1c_appear0(PLW *pw);
static void pl1c_appear1(PLW *pw);
static void pl1c_nml_p00(PLW *pw);
static void pl1c_nml_p02(PLW *pw);
static void pl1c_nml_k00(PLW *pw);
static void pl1c_sit_p00(PLW *pw);
static void pl1c_sit_k00(PLW *pw);
static void pl1c_sit_k02(PLW *pw);
static void pl1c_jatck00(PLW *pw);
static int com_sp5(PLW *pw);
static int com_sp4(PLW *pw);
static int com_sp3(PLW *pw);
static int com_sp2(PLW *pw);
static int com_sp0(PLW *pw);
static int com_sp8(PLW *pw);
static int com_provoke(PLW *pw);
static int cmd_gc1c_p_ck(PLW *pw);
static int cmd_gc1c_k_ck(PLW *pw);
static int com_u_guard(PLW *pw);
static void pl1c_sp0(PLW *pw);
static void pl1c_sp00(PLW *pw);
static void pl1c_sp01(PLW *pw);
static void pl1c_sp02(PLW *pw);
static void pl1c_sp03(PLW *pw);
static void pl1c_sp2(PLW *pw);
static void pl1c_sp20(PLW *pw);
static void pl1c_sp21(PLW *pw);
static void pl1c_sp3(PLW *pw);
static void pl1c_sp30(PLW *pw);
static void pl1c_sp31(PLW *pw);
static void pl1c_sp32(PLW *pw);
static void pl1c_sp33(PLW *pw);
static void pl1c_sp34(PLW *pw);
static void pl1c_sp35(PLW *pw);
static void pl1c_sp36(PLW *pw);
static void pl1c_sp4(PLW *pw);
static void pl1c_sp40(PLW *pw);
static void pl1c_sp41(PLW *pw);
static void pl1c_sp42(PLW *pw);
static void pl1c_sp43(PLW *pw);
static void pl1c_sp44(PLW *pw);
static void pl1c_sp5(PLW *pw);
static void pl1c_sp50(PLW *pw);
static void pl1c_sp51(PLW *pw);
static void pl1c_sp52(PLW *pw);
static void pl1c_sp53(PLW *pw);
static void pl1c_sp54(PLW *pw);
static void pl1c_sp55(PLW *pw);
static void pl1c_sp56(PLW *pw);
static void pl1c_sp57(PLW *pw);
static void pl1c_sp58(PLW *pw);
static void pl1c_sp59(PLW *pw);
static void pl1c_sp5a(PLW *pw);
static void pl1c_sp5b(PLW *pw);
static void pl1c_sp6(PLW *pw);
static void pl1c_sp60(PLW *pw);
static void pl1c_sp61(PLW *pw);
static void pl1c_sp8(PLW *pw);
static void pl1c_sp80(PLW *pw);
static void pl1c_sp81(PLW *pw);
static void pl1c_sp82(PLW *pw);
static void pl1c_sp83(PLW *pw);
static void pl1c_sp84(PLW *pw);
static void pl1c_sp9(PLW *pw);
static void pl1c_sp90(PLW *pw);
static void pl1c_nage0(PLW *pw);
static void pl1c_nage1(PLW *pw);
static void pl1c_nage2(PLW *pw);
static void pl1c_jnage0(PLW *pw);
static void pl1c_jnage1(PLW *pw);

void pl1c_init(PLW *pw)
{
    pw->blade_use = 1;
}

/* The win pose */

void pl1c_win(PLW *pw)
{
    static void (*pl1c_win_tbl[4])(PLW *) = { pl1c_win0, pl1c_win1, pl1c_win2, pl1c_win3 };

    pl1c_win_tbl[pw->routine_3](pw);
}

static void pl1c_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl1c_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl1c_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl1c_win3(PLW *pw)
{
    score_wait_wait(pw);
}

/* The entrance */

void pl1c_appear(PLW *pw)
{
    static void (*pl1c_appear_tbl[2])(PLW *) = { pl1c_appear0, pl1c_appear1 };

    pl1c_appear_tbl[pw->routine_3](pw);
}

static void pl1c_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 36);
}

static void pl1c_appear1(PLW *pw)
{
    short rnd_no;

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
            CpSnd_pl_vo_Req(pw, 0x24);
            break;
        case 1:
        case 4:
            CpSnd_pl_vo_Req(pw, 0x1E);
            break;
        case 2:
        case 5:
            CpSnd_pl_vo_Req(pw, 0x1F);
            break;
        }
    }
}

/* The normal attacks */

void pl1c_atck(PLW *pw)
{
    static void (*pl1c_np_tbl[3])(PLW *) = { pl1c_nml_p00, pl_atck_move, pl1c_nml_p02 };
    static void (*pl1c_nk_tbl[2])(PLW *) = { pl1c_nml_k00, pl_atck_move };
    static void (*pl1c_sp_tbl[2])(PLW *) = { pl1c_sit_p00, pl_atck_move };
    static void (*pl1c_sk_tbl[3])(PLW *) = { pl1c_sit_k00, pl_atck_move, pl1c_sit_k02 };
    static void (*pl1c_jatck_tbl[1])(PLW *) = { pl1c_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl1c_np_tbl[pw->routine_3](pw);
        } else {
            pl1c_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl1c_sp_tbl[pw->routine_3](pw);
        } else {
            pl1c_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl1c_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches: near or far by the distance to the opponent */
static void pl1c_nml_p00(PLW *pw)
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
        if (pw->em_target_dist < 44) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        pw->routine_3 = 2;
        if (pw->em_target_dist < 58) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the heavy punch: chains into its follow-up */
static void pl1c_nml_p02(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->pl_enemy_flag == 0 && pw->trans.chr01) {
        if (pw->chain_sw_buff) {
            lev = pw->chain_sw_buff;
            pw->chain_sw_buff = 0;
        } else {
            lev = pw->pl_sw_buff.on;
        }
        if (lev & KEY_HP) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pl_char_set(pw, 3, 30);
        }
    }
}

/* the standing kicks: near or far by the distance to the opponent */
static void pl1c_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 44) {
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

static void pl1c_sit_p00(PLW *pw)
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

static void pl1c_sit_k00(PLW *pw)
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
        pw->routine_3 = 2;
        pl_atck_nml(pw, 17);
        break;
    }
}

/* the heavy kick, crouching: chains into its follow-up */
static void pl1c_sit_k02(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->pl_enemy_flag == 0 && pw->trans.chr01) {
        if (pw->chain_sw_buff) {
            lev = pw->chain_sw_buff;
            pw->chain_sw_buff = 0;
        } else {
            lev = pw->pl_sw_buff.on;
        }
        if (lev & KEY_HK) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pl_char_set(pw, 3, 31);
        }
    }
}

static void pl1c_jatck00(PLW *pw)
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

void pl1c_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->atck_kind == 1) {
        if (pw->atck_lever & KEY_DOWN) {
            switch (pw->atck_level) {
            case 1:
                pl_atck_nml(pw, 33);
                return;
            case 2:
                pl_atck_nml(pw, 34);
                return;
            }
        }
    } else if (pw->atck_lever & KEY_UP && pw->atck_level == 1) {
        pl_atck_nml(pw, 32);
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

void pl1c_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (com_sp5(pw)) {
            return;
        }
        if (com_sp4(pw)) {
            return;
        }
        if (com_sp3(pw)) {
            return;
        }
        if (com_sp2(pw)) {
            return;
        }
        if (com_sp0(pw)) {
            return;
        }
        if (com_sp8(pw)) {
            return;
        }
    }
    if (com_provoke(pw)) {
        return;
    }
    if (cmd_gc1c_p_ck(pw)) {
        return;
    }
    if (cmd_gc1c_k_ck(pw)) {
        return;
    }
    if (com_u_guard(pw)) {
        return;
    }
}

/* super combo 5, at war level 1 or more */
inline static int com_sp5(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (round2_p_check(pw, cw) == 1 && pw->war_level > 0 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 4 */
inline static int com_sp4(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 3, a throw */
inline static int com_sp3(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (round1_p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 2 */
inline static int com_sp2(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 0 */
inline static int com_sp0(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_236p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 8, up and a kick: an attack on a downed opponent */
inline static int com_sp8(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (pw->pl_sw_buff.new & KEY_UP && pw->pl_sw_buff.on & (KEY_LK | KEY_MK | KEY_HK) && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 8;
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
        pw->pl_sp_kind = 9;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancels, by punch and by kick */
inline static int cmd_gc1c_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_uc_ok_ck(pw) == 1) {
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

inline static int cmd_gc1c_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (pw->gc_atck_flag == 1 && cmd_412k_check(pw, cw) == 1 && pl_uc_ok_ck(pw) == 1) {
        pw->pl_sp_kind = 7;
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
int em1c_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_sp_kind) {
    case 4:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 5:
        pw->pl_atck_flag = 0;
        if (pw->war_level > 0 && pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 3:
    case 9:
        pw->pl_atck_flag = 0;
    case 0:
    case 1:
    case 2:
        return 1;
    case 6:
    case 7:
        return 0;
    case 8:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            return 1;
        }
        break;
    }
    return 0;
}

void em1c_special(PLW *pw)
{
    pl1c_special(pw);
}

/* inlined into em1c_special, and kept whole for the move table */
#pragma auto_inline on
void pl1c_special(PLW *pw)
{
    static void (*pl1c_sp_tbl[10])(PLW *) = {
        pl1c_sp0, pl1c_sp0, pl1c_sp2, pl1c_sp3, pl1c_sp4, pl1c_sp5, pl1c_sp6, pl1c_sp6, pl1c_sp8, pl1c_sp9,
    };

    pl1c_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* The special moves and super combos */

static void pl1c_sp0(PLW *pw)
{
    static void (*pl1c_sp0_tbl[4])(PLW *) = { pl1c_sp00, pl1c_sp01, pl1c_sp02, pl1c_sp03 };

    pl1c_sp0_tbl[pw->routine_3](pw);
}

static void pl1c_sp00(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    PL1C_LW(pw)->next_atck = 0;
    pl_char_set(pw, 2, 12);
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x20000;
        break;
    case 1:
        pw->rate_x = 0x30000;
        break;
    case 2:
        pw->rate_x = 0x40000;
        break;
    }
    pw->rate_gx = 0;
    rate_x_dir(pw);
}

static void pl1c_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pl_rate_add_x(pw);
    }
}

static void pl1c_sp02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pl_rate_add_x(pw);
        if (PL1C_LW(pw)->next_atck == 0) {
            if (pw->pl_enemy_flag == 0) {
                if (cmd_PP_check(pw) == 1) {
                    PL1C_LW(pw)->next_atck = 1;
                } else if (cmd_KK_check(pw) == 1) {
                    PL1C_LW(pw)->next_atck = 2;
                }
            } else {
                PL1C_LW(pw)->next_atck = Rnd() % 3 + 1;
            }
        }
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pw->routine_3++;
        switch (PL1C_LW(pw)->next_atck) {
        case 0:
        case 3:
            break;
        case 1:
            pl_char_set(pw, 2, pw->atck_level + 13);
            break;
        case 2:
            pl_char_set(pw, 2, pw->atck_level + 16);
            break;
        }
    }
}

static void pl1c_sp03(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_sp2(PLW *pw)
{
    static void (*pl1c_sp2_tbl[2])(PLW *) = { pl1c_sp20, pl1c_sp21 };

    pl1c_sp2_tbl[pw->routine_3](pw);
}

static void pl1c_sp20(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 7);
}

static void pl1c_sp21(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_sp3(PLW *pw)
{
    static void (*pl1c_sp3_tbl[7])(PLW *) = { pl1c_sp30, pl1c_sp31, pl1c_sp32, pl1c_sp33, pl1c_sp34, pl1c_sp35, pl1c_sp36 };

    pl1c_sp3_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl1c_sp30(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 3);
}

static void pl1c_sp31(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (catch_check(pw, pw->atck_level + 42) == 1) {
            pw->routine_3 = 2;
            ok_catch(pw);
            super_add(pw, 8);
            pw->jump_flag = 1;
            pl_char_move(pw);
            pl_catch_sd(pw);
            pl_char_set(pw, 2, 4);
        }
    }
}

static void pl1c_sp32(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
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
        pw->rate_gy = -0x8000;
    }
    pl_char_move(pw);
}

static void pl1c_sp33(PLW *pw)
{
    pl_rate_add_y(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_sp34(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pl_land_sd(pw);
        catch_dm_calc(pw, pw->atck_level + 42);
        ef_gr_hit_set(em, 0, 0);
        pw->rate_x = -0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x32000;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        pl_char_set(pw, 2, 5);
    }
}

static void pl1c_sp35(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        catch_out(pw, 84);
        pl_char_set(pw, 2, 6);
    }
    pl_char_move(pw);
}

static void pl1c_sp36(PLW *pw)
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

static void pl1c_sp4(PLW *pw)
{
    static void (*pl1c_sp4_tbl[5])(PLW *) = { pl1c_sp40, pl1c_sp41, pl1c_sp42, pl1c_sp43, pl1c_sp44 };

    pw->routine_2 = 8;
    pl1c_sp4_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl1c_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    combo_calc(pw);
    pl_char_set(pw, 2, 25);
}

static void pl1c_sp41(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, 42, 111);
    }
    pl_char_move(pw);
}

static void pl1c_sp42(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        pw->hit_flag = 0;
        pw->rate_x = 0x40000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        super_time_set(pw);
    }
}

static void pl1c_sp43(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_sp44(PLW *pw)
{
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

static void pl1c_sp5(PLW *pw)
{
    static void (*pl1c_sp5_tbl[12])(PLW *) = {
        pl1c_sp50, pl1c_sp51, pl1c_sp52, pl1c_sp53, pl1c_sp54, pl1c_sp55,
        pl1c_sp56, pl1c_sp57, pl1c_sp58, pl1c_sp59, pl1c_sp5a, pl1c_sp5b,
    };

    pw->routine_2 = 8;
    pl1c_sp5_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl1c_sp50(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 19);
}

static void pl1c_sp51(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, -40, 57);
    }
    pl_char_move(pw);
}

static void pl1c_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->pl_special_req = 0;
        super_time_set(pw);
        if (catch_check(pw, 53) == 1) {
            pw->routine_3 = 4;
            ok_catch(pw);
            pw->jump_flag = 1;
            pl_char_move(pw);
            pl_catch_sd(pw);
            pl_char_set(pw, 2, 21);
        } else {
            pw->routine_3++;
            pl_char_set(pw, 2, 20);
        }
    }
}

static void pl1c_sp53(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_sp54(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x8000;
    }
    pl_char_move(pw);
}

static void pl1c_sp55(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        ef_gr_hit_set(em, 0, 0);
        CpSnd_cm_vo_Req(em, 0x34);
        catch_dm_calc(pw, 54);
        pl_char_set(pw, 2, 22);
    }
}

static void pl1c_sp56(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_y = 0xA0000;
        pw->rate_gy = -0x8000;
        pl_char_set(pw, 2, 24);
    }
    pl_char_move(pw);
}

static void pl1c_sp57(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_hit_set(em, 0, 0);
        CpSnd_cm_vo_Req(em, 0x34);
        catch_dm_calc(pw, 55);
        pl_char_set(pw, 2, 22);
    }
}

static void pl1c_sp58(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_y = 0xE0000;
        pw->rate_gy = -0x8000;
        pl_char_set(pw, 2, 24);
    }
    pl_char_move(pw);
}

static void pl1c_sp59(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pl_land_sd(pw);
        land_pos_set(pw);
        catch_dm_calc(pw, 56);
        ef_sp_gr_hit_set(em, 0, 0);
        pw->rate_x = -0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x32000;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        CpSnd_cm_vo_Req(em, 0x35);
        pl_char_set(pw, 2, 22);
    }
}

static void pl1c_sp5a(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        catch_out(pw, 53);
        pl_char_set(pw, 2, 6);
    }
    pl_char_move(pw);
}

static void pl1c_sp5b(PLW *pw)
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

static void pl1c_sp6(PLW *pw)
{
    static void (*pl1c_sp6_tbl[2])(PLW *) = { pl1c_sp60, pl1c_sp61 };

    pl1c_sp6_tbl[pw->routine_3](pw);
}

static void pl1c_sp60(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    if (pw->pl_sp_kind == 6) {
        pl_char_set(pw, 2, 26);
    } else {
        pl_char_set(pw, 2, 27);
    }
}

static void pl1c_sp61(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_sp8(PLW *pw)
{
    static void (*pl1c_sp8_tbl[5])(PLW *) = { pl1c_sp80, pl1c_sp81, pl1c_sp82, pl1c_sp83, pl1c_sp84 };

    pl1c_sp8_tbl[pw->routine_3](pw);
}

static void pl1c_sp80(PLW *pw)
{
    int pos;

    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    super_add(pw, 4);
    pw->jump_flag = 1;
    pos = pw->em_target_dist << 16 >> 5;
    if (pw->chr_dir == 0) {
        pos = -pos;
    }
    pw->rate_x = pos;
    pw->rate_gx = 0;
    pw->rate_y = 0x80000;
    pw->rate_gy = -0x8000;
    pl_char_set(pw, 2, 0);
}

static void pl1c_sp81(PLW *pw)
{
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->hit_flag = 0;
    }
    pl_rate_add(pw);
    pl_char_move(pw);
}

static void pl1c_sp82(PLW *pw)
{
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 28);
    } else {
        pl_rate_add(pw);
        pl_char_move(pw);
    }
}

static void pl1c_sp83(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->hit_flag) {
        pw->hit_flag = 0;
        pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        pw->disp_pos.yy.w.h = em->disp_pos.yy.w.h;
    }
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x20000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x7000;
        pl_char_set(pw, 0, 19);
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_sp84(PLW *pw)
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

static void pl1c_sp9(PLW *pw)
{
    static void (*pl1c_sp9_tbl[2])(PLW *) = { pl1c_sp90, pl_suki_move };

    pl1c_sp9_tbl[pw->routine_3](pw);
}

static void pl1c_sp90(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 29);
}

/* The throws */

void pl1c_nage(PLW *pw)
{
    static void (*pl1c_nage_tbl[3])(PLW *) = { pl1c_nage0, pl1c_nage1, pl1c_nage2 };
    static void (*pl1c_jnage_tbl[2])(PLW *) = { pl1c_jnage0, pl1c_jnage1 };

    if (pw->atck_status == 0) {
        pl1c_nage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    } else {
        pl1c_jnage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    }
}

static void pl1c_nage0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir ^= 1;
    pl_char_set(pw, 2, 1);
}

static void pl1c_nage1(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        ef_gr_hit_set(em, 0, 0);
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 21);
        pw->catch_prio_keep = 1;
        em->catch_prio_keep = 1;
        pw->pl_chr_prio = 5;
        em->pl_chr_prio = 1;
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1c_jnage0(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 4);
    }
    pl_char_move(pw);
}

static void pl1c_jnage1(PLW *pw)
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
