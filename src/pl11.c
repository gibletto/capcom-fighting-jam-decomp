/* Hydron: win pose, entrance, normal and jumping attacks, special moves and super combos, and throw. Each move
   is a run of steps picked by routine_3 from a table. */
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
#include "set.h"
#include "pl11.h"
#include "pshl11.h"
#include "efct11.h"
#include "pl11_sk.h"

static void pl11_win0(PLW *pw);
static void pl11_win1(PLW *pw);
static void pl11_win2(PLW *pw);
static void pl11_win3(PLW *pw);
static void pl11_appear0(PLW *pw);
static void pl11_appear1(PLW *pw);
static void pl11_appear2(PLW *pw);
static void pl11_nml_p00(PLW *pw);
static void pl11_nml_k00(PLW *pw);
static void pl11_sit_p00(PLW *pw);
static void pl11_sit_k00(PLW *pw);
static void pl11_jatck00(PLW *pw);
static int com_sp2(PLW *pw);
static int com_sp3(PLW *pw);
static int com_sp0(PLW *pw);
static int com_sp4(PLW *pw);
static int com_sp5(PLW *pw);
static int com_sp6(PLW *pw);
static int cmd_senpu_ck(PLW *pw);
static int com_spa(PLW *pw);
static int com_sp9(PLW *pw);
static int com_provoke(PLW *pw);
static int cmd_gc11_ck(PLW *pw);
static int com_u_guard(PLW *pw);
static void pl11_sp0(PLW *pw);
static void pl11_sp00(PLW *pw);
static void pl11_sp01(PLW *pw);
static void pl11_sp02(PLW *pw);
static void pl11_sp03(PLW *pw);
static void pl11_sp1(PLW *pw);
static void pl11_sp10(PLW *pw);
static void pl11_sp11(PLW *pw);
static void pl11_sp12(PLW *pw);
static void pl11_sp2(PLW *pw);
static void pl11_sp20(PLW *pw);
static void pl11_sp21(PLW *pw);
static void pl11_sp22(PLW *pw);
static void pl11_sp23(PLW *pw);
static void pl11_sp3(PLW *pw);
static void pl11_sp30(PLW *pw);
static void pl11_sp31(PLW *pw);
static void pl11_sp32(PLW *pw);
static void pl11_sp33(PLW *pw);
static void pl11_sp34(PLW *pw);
static void pl11_sp35(PLW *pw);
static void pl11_sp36(PLW *pw);
static void pl11_sp4(PLW *pw);
static void pl11_sp40(PLW *pw);
static void pl11_sp41(PLW *pw);
static void pl11_sp5(PLW *pw);
static void pl11_sp50(PLW *pw);
static void pl11_sp51(PLW *pw);
static void pl11_sp52(PLW *pw);
static void pl11_sp7(PLW *pw);
static void pl11_sp70(PLW *pw);
static void pl11_sp8(PLW *pw);
static void pl11_sp80(PLW *pw);
static void pl11_sp9(PLW *pw);
static void pl11_sp90(PLW *pw);
static void pl11_sp91(PLW *pw);
static void pl11_sp92(PLW *pw);
static void pl11_sp93(PLW *pw);
static void pl11_spa(PLW *pw);
static void pl11_spa0(PLW *pw);
static void pl11_spb(PLW *pw);
static void pl11_spb0(PLW *pw);
static void pl11_spb1(PLW *pw);
static void pl11_nage0(PLW *pw);
static void pl11_nage1(PLW *pw);
static void pl11_nage2(PLW *pw);
static void pl11_hiza0(PLW *pw);
static void pl11_hiza1(PLW *pw);
static void pl11_hiza2(PLW *pw);

void pl11_init(PLW *pw)
{
    pw->blade_use = 1;
    efct11_set(pw);
    pl11_sk_set(pw);
}

/* The win pose */

void pl11_win(PLW *pw)
{
    static void (*pl11_win_tbl[4])(PLW *) = { pl11_win0, pl11_win1, pl11_win2, pl11_win3 };

    pl11_win_tbl[pw->routine_3](pw);
}

static void pl11_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl11_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl11_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl11_win3(PLW *pw)
{
    score_wait_wait(pw);
}

/* The entrance: it drops in from above */

void pl11_appear(PLW *pw)
{
    static void (*pl11_appear_tbl[3])(PLW *) = { pl11_appear0, pl11_appear1, pl11_appear2 };

    pl11_appear_tbl[pw->routine_3](pw);
}

static void pl11_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->jump_flag = 1;
    pw->scr_stop_req = 1;
    pw->disp_pos.yy.w.h += 248;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = -0x30000;
    pw->rate_gy = 0;
    pl_char_set(pw, 0, 36);
}

static void pl11_appear1(PLW *pw)
{
    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pl_char_set(pw, 0, 80);
    } else {
        pl_char_move(pw);
    }
}

static void pl11_appear2(PLW *pw)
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

/* The normal attacks */

void pl11_atck(PLW *pw)
{
    static void (*pl11_np_tbl[2])(PLW *) = { pl11_nml_p00, pl_atck_move };
    static void (*pl11_nk_tbl[2])(PLW *) = { pl11_nml_k00, pl_atck_move };
    static void (*pl11_sp_tbl[2])(PLW *) = { pl11_sit_p00, pl_atck_move };
    static void (*pl11_sk_tbl[2])(PLW *) = { pl11_sit_k00, pl_atck_move };
    static void (*pl11_jatck_tbl[1])(PLW *) = { pl11_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl11_np_tbl[pw->routine_3](pw);
        } else {
            pl11_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl11_sp_tbl[pw->routine_3](pw);
        } else {
            pl11_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl11_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches: near or far by the distance to the opponent */
static void pl11_nml_p00(PLW *pw)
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
        if (pw->em_target_dist < 58) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the standing kicks: near or far by the distance to the opponent */
static void pl11_nml_k00(PLW *pw)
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

static void pl11_sit_p00(PLW *pw)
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

static void pl11_sit_k00(PLW *pw)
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
    pw->sit_grd_req = 1;
}

static void pl11_jatck00(PLW *pw)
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

void pl11_jatck_set(PLW *pw)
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

/* The commands, each starting its move */

void pl11_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (com_sp2(pw)) {
            return;
        }
        if (com_sp3(pw)) {
            return;
        }
        if (com_sp0(pw)) {
            return;
        }
        if (com_sp4(pw)) {
            return;
        }
        if (com_sp5(pw)) {
            return;
        }
        if (com_sp6(pw)) {
            return;
        }
        if (cmd_senpu_ck(pw)) {
            return;
        }
        if (com_spa(pw)) {
            return;
        }
        if (com_sp9(pw)) {
            return;
        }
    }
    if (com_provoke(pw)) {
        return;
    }
    if (cmd_gc11_ck(pw)) {
        return;
    }
    if (com_u_guard(pw)) {
        return;
    }
}

/* super combo 2 */
inline static int com_sp2(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 3, at war level 1 or more */
inline static int com_sp3(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_214214k_check(pw, cw) == 1 && pw->war_level > 0 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 0 */
inline static int com_sp0(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_41236k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 4, the type 0 shot: one at a time */
inline static int com_sp4(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_41236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 5, the type 1 shot: three at most */
inline static int com_sp5(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_63214p_check(pw, cw) == 1 && PL11_LW(pw)->shot_cnt < 3 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 6, the type 1 shot with a kick: it floats on longer than move 5's */
inline static int com_sp6(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (cmd_63214k_check(pw, cw) == 1 && PL11_LW(pw)->shot_cnt < 3 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 10 */
inline static int com_spa(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[10];

    if (cmd_22p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 10;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 9, up and a kick: an attack on a downed opponent */
inline static int com_sp9(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    if (pw->pl_sw_buff.new & KEY_UP && pw->pl_sw_buff.on & KEY_KICK && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 9;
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
inline static int cmd_gc11_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_uc_ok_ck(pw) == 1) {
        pw->pl_sp_kind = 8;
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
int em11_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_sp_kind) {
    case 7:
        pw->pl_atck_flag = 0;
    case 0:
    case 1:
    case 10:
        return 1;
    case 4:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return 1;
        }
        break;
    case 5:
    case 6:
        if (pw->jump_flag == 0 && PL11_LW(pw)->shot_cnt < 3) {
            return 1;
        }
        break;
    case 9:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            return 1;
        }
        break;
    case 2:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 3:
        if (pw->war_level > 0 && pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 11:
        break;
    }
    return 0;
}

/* special move 1, forward, down, down-forward and a kick: on the ground as move 1, in the air as move 11 */
static int cmd_senpu_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_623k_check(pw, cw) == 1) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 1;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 1;
                pl_sp_kick(pw, cw);
                return 1;
            }
        } else if (pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 11;
            pw->chr_dir = pw->pl_chr_dir;
            pw->pl_atck_flag = 1;
            pl_sp_kick(pw, cw);
            return 1;
        }
    }
    return 0;
}

void em11_special(PLW *pw)
{
    pl11_special(pw);
}

/* inlined into em11_special, and kept whole for the move table */
#pragma auto_inline on
void pl11_special(PLW *pw)
{
    static void (*pl11_sp_tbl[12])(PLW *) = {
        pl11_sp0, pl11_sp1, pl11_sp2, pl11_sp3, pl11_sp4, pl11_sp5,
        pl11_sp5, pl11_sp7, pl11_sp8, pl11_sp9, pl11_spa, pl11_spb,
    };

    pl11_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* The special moves and super combos */

static void pl11_sp0(PLW *pw)
{
    static void (*pl11_sp0_tbl[4])(PLW *) = { pl11_sp00, pl11_sp01, pl11_sp02, pl11_sp03 };

    pl11_sp0_tbl[pw->routine_3](pw);
}

/* by strength: the rush's speed, its frames, and how many hits it can make */
static int sp51_rate_t[3] = { -0x30000, -0x50000, -0x70000 };
static short sp51_time_t[3] = { 32, 64, 96 };
static short sp51_hit_cnt_t[3] = { 1, 2, 3 };

static void pl11_sp00(PLW *pw)
{
    pw->routine_3++;
    pl_rate_clr(pw);
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 3);
}

static void pl11_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->no_hit_back = 1;
        pw->pl_oshi_flag = 0;
        pw->rate_x = sp51_rate_t[pw->atck_level];
        pw->rate_gx = 0;
        pw->timer0 = sp51_time_t[pw->atck_level];
        pw->timer1 = sp51_hit_cnt_t[pw->atck_level];
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
        }
    }
}

/* the rush, until its time runs out or it reaches the wall ahead; once its hits are used up it stops hitting */
static void pl11_sp02(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->hit_flag) {
        pw->hit_flag = 0;
        if (--pw->timer1 == 0) {
            pw->no_hit_flag = 1;
        }
    }
    if (pw->pl_kabe_flag - pw->chr_dir == 1 || pw->timer0-- == 0) {
        pw->routine_3++;
        pw->pl_oshi_flag = 1;
        pl_char_set(pw, 2, pw->atck_level + 6);
        if (pw->chr_dir) {
            pw->rate_gx = -pw->rate_gx;
        }
        return;
    }
}

static void pl11_sp03(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 = 0;
        pw->jump_flag = 0;
        ef_gr_set(pw, 0, 0);
        pl_rate_clr(pw);
        pl_land_sd(pw);
        land_pos_set(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

static void pl11_sp1(PLW *pw)
{
    static void (*pl11_sp1_tbl[4])(PLW *) = { pl11_sp10, pl11_sp11, pl11_sp12, pl_suki_move };

    pl11_sp1_tbl[pw->routine_3](pw);
}

static void pl11_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    super_add(pw, 4);
    pl_char_set(pw, 2, 9);
}

/* the leap, at chr01: higher by strength */
static void pl11_sp11(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        ef_jmp_set(pw);
        pw->trans.chr01 = 0;
        pw->rate_x = 0x38000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x6000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_y = 0x30000;
            break;
        case 1:
            pw->rate_y = 0x48000;
            break;
        case 2:
            pw->rate_y = 0x60000;
            break;
        }
        rate_x_dir(pw);
        pl_char_set(pw, 2, pw->atck_level + 10);
    } else {
        pl_char_move(pw);
    }
}

static void pl11_sp12(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 14);
    } else {
        pl_char_move(pw);
    }
}

static void pl11_sp2(PLW *pw)
{
    static void (*pl11_sp2_tbl[5])(PLW *) = { pl11_sp20, pl11_sp21, pl11_sp22, pl11_sp23, pl_suki_move };

    pw->routine_2 = 8;
    pl11_sp2_tbl[pw->routine_3](pw);
}

static void pl11_sp20(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 15);
}

static void pl11_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, 2, 90);
    }
}

static void pl11_sp22(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->timer0 = 60;
        pw->timer1 = 10;
        pw->hit_flag = 0;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

/* the flurry: the player's buttons speed it up; it ends with its time or after ten hits */
static void pl11_sp23(PLW *pw)
{
    pl_char_move(pw);
    if (pw->pl_enemy_flag == 0) {
        if (pw->gc_grv_flag == 0) {
            if (pw->pl_sw_buff.trg & KEY_BUTTON) {
                pw->trans.chr_cnt = 1;
                pl_char_move(pw);
            }
        } else if (pw->atck_lever & KEY_BUTTON) {
            pw->trans.chr_cnt = 1;
            pl_char_move(pw);
        }
    }
    if (pw->hit_flag) {
        pw->hit_flag = 0;
        pw->timer1--;
    }
    pw->timer0--;
    if (pw->timer0 <= 0 || pw->timer1 == 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 16);
        pl_sd_stop(pw);
    }
}

static void pl11_sp3(PLW *pw)
{
    static void (*pl11_sp3_tbl[7])(PLW *) = {
        pl11_sp30, pl11_sp31, pl11_sp32, pl11_sp33, pl11_sp34, pl11_sp35, pl11_sp36,
    };

    pw->routine_2 = 8;
    pl11_sp3_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl11_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->hit_flag = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 17);
}

static void pl11_sp31(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, 8, 104);
    }
}

static void pl11_sp32(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

/* the grab: a hit at chr01 takes hold of the opponent */
static void pl11_sp33(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
    if (pw->hit_flag == 1 && pw->trans.chr01) {
        pw->routine_3++;
        ok_catch(pw);
        em->jump_flag = 0;
        em->pl_down_flag = 0;
        em->pl_stand_flag = 0;
        pw->muteki_flag = 1;
        pw->timer = 60;
        pw->timer0 = 0;
        pw->timer1 = 0;
        pl_char_set(pw, 2, 18);
    }
}

/* the hold: a hit each time the animation asks, until the opponent is out of vitality or struggles free */
static void pl11_sp34(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -266, 67);
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 51);
        } else {
            catch_dm_calc3(pw, 52);
        }
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pl_char_set(pw, 2, 19);
            return;
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    pl_char_move(pw);
}

static void pl11_sp35(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        catch_out(pw, 53);
    } else {
        pl_char_move(pw);
    }
}

static void pl11_sp36(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl11_sp4(PLW *pw)
{
    static void (*pl11_sp4_tbl[3])(PLW *) = { pl11_sp40, pl11_sp41, pl_suki_move };

    pl11_sp4_tbl[pw->routine_3](pw);
}

static void pl11_sp40(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 20);
}

static void pl11_sp41(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl11_set(pw, 0);
        pw->pl_shl_cnt++;
    }
}

static void pl11_sp5(PLW *pw)
{
    static void (*pl11_sp5_tbl[4])(PLW *) = { pl11_sp50, pl11_sp51, pl11_sp52, pl_suki_move };

    pl11_sp5_tbl[pw->routine_3](pw);
}

static void pl11_sp50(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, 23);
}

static void pl11_sp51(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 48;
        pshl11_set(pw, 1);
        PL11_LW(pw)->shot_cnt++;
    }
}

static void pl11_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 24);
    }
}

static void pl11_sp7(PLW *pw)
{
    static void (*pl11_sp7_tbl[2])(PLW *) = { pl11_sp70, pl_suki_move };

    pl11_sp7_tbl[pw->routine_3](pw);
}

/* the taunt */
static void pl11_sp70(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 25);
}

static void pl11_sp8(PLW *pw)
{
    static void (*pl11_sp8_tbl[2])(PLW *) = { pl11_sp80, pl_suki_move };

    pl11_sp8_tbl[pw->routine_3](pw);
}

/* the guard cancel */
static void pl11_sp80(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 26);
}

static void pl11_sp9(PLW *pw)
{
    static void (*pl11_sp9_tbl[5])(PLW *) = { pl11_sp90, pl11_sp91, pl11_sp92, pl11_sp93, pl_suki_move };

    pl11_sp9_tbl[pw->routine_3](pw);
}

static void pl11_sp90(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    super_add(pw, 4);
    pl_char_set(pw, 2, 27);
}

/* the leap onto the opponent: as far as it is away */
static void pl11_sp91(PLW *pw)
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
        pw->rate_gx = 0;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x8000;
    } else {
        pl_char_move(pw);
    }
}

/* a hit bounces it off the opponent */
static void pl11_sp92(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->hit_flag) {
        pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        pw->disp_pos.yy.w.h = em->disp_pos.yy.w.h;
        pw->routine_3 = 3;
        pw->rate_x = 0x60000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    } else {
        pl_rate_add(pw);
        pl_char_move(pw);
        if (land_pos_ck(pw) == 1) {
            pw->routine_3 = 4;
            pw->jump_flag = 0;
            pl_land_sd(pw);
            land_pos_set(pw);
            ef_gr_set(pw, 0, 0);
            pl_char_set(pw, 2, 28);
        }
    }
}

static void pl11_sp93(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 28);
    }
}

static void pl11_spa(PLW *pw)
{
    static void (*pl11_spa_tbl[2])(PLW *) = { pl11_spa0, pl_suki_move };

    pl11_spa_tbl[pw->routine_3](pw);
}

static void pl11_spa0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, 29);
}

/* move 11: the leap of move 1, started in the air */
static void pl11_spb(PLW *pw)
{
    static void (*pl11_spb_tbl[3])(PLW *) = { pl11_spb0, pl11_spb1, pl_suki_move };

    pl11_spb_tbl[pw->routine_3](pw);
}

static void pl11_spb0(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    super_add(pw, 4);
    pw->rate_x = 0x38000;
    pw->rate_gx = 0;
    pw->rate_gy = -0x6000;
    switch (pw->atck_level) {
    case 0:
        pw->rate_y = 0x30000;
        break;
    case 1:
        pw->rate_y = 0x48000;
        break;
    case 2:
        pw->rate_y = 0x60000;
        break;
    }
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 10);
}

static void pl11_spb1(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 14);
    } else {
        pl_char_move(pw);
    }
}

/* The throws: a toss, or with nage_status the knees */

void pl11_nage(PLW *pw)
{
    static void (*pl11_nage_tbl[6])(PLW *) = { pl11_nage0, pl11_nage1, pl11_nage2, pl11_hiza0, pl11_hiza1, pl11_hiza2 };

    pl11_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl11_nage0(PLW *pw)
{
    pw->routine_3++;
    if (pw->nage_status == 0) {
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 0);
    } else {
        pw->routine_3 = 3;
        pw->timer = 120;
        pw->timer0 = 0;
        pw->timer1 = 0;
        pl_char_set(pw, 2, 1);
    }
}

static void pl11_nage1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 31);
    } else {
        pl_char_move(pw);
    }
}

static void pl11_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the knees: each hit takes from the opponent's super gauge, until it is out of vitality or struggles free */
static void pl11_hiza0(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -184, 57);
        super_add(pw, 1);
        if (em->sp_gauge) {
            super_add(em, -1);
        }
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 33);
        } else {
            catch_dm_calc3(pw, 34);
        }
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            return;
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    pl_char_move(pw);
}

static void pl11_hiza1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -184, 57);
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 33);
        } else {
            catch_dm_calc3(pw, 34);
        }
        pl_char_set(pw, 2, 2);
    }
    pl_char_move(pw);
}

static void pl11_hiza2(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3 = 2;
        catch_out(pw, 32);
    } else {
        pl_char_move(pw);
    }
}
