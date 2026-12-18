/* Karin: win pose, entrance, normal and jumping attacks, special moves and super combos, and throws. Each move
   is a run of steps picked by routine_3 from a table. */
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
#include "pl14.h"

static void pl14_win0(PLW *pw);
static void pl14_win1(PLW *pw);
static void pl14_win2(PLW *pw);
static void pl14_win3(PLW *pw);
static void pl14_appear0(PLW *pw);
static void pl14_appear1(PLW *pw);
static void pl14_appear2(PLW *pw);
static void pl14_nml_p00(PLW *pw);
static void pl14_nml_k00(PLW *pw);
static void pl14_nml_k02(PLW *pw);
static void pl14_nml_k03(PLW *pw);
static void pl14_sit_p00(PLW *pw);
static void pl14_sit_k00(PLW *pw);
static void pl14_jatck00(PLW *pw);
static void pl14_sp0(PLW *pw);
static void pl14_sp00(PLW *pw);
static void pl14_sp01(PLW *pw);
static void pl14_sp02(PLW *pw);
static void pl14_sp2(PLW *pw);
static void pl14_sp20(PLW *pw);
static void pl14_sp21(PLW *pw);
static void pl14_sp22(PLW *pw);
static void pl14_sp23(PLW *pw);
static void pl14_sp24(PLW *pw);
static void pl14_sp3(PLW *pw);
static void pl14_sp30(PLW *pw);
static void pl14_sp31(PLW *pw);
static void pl14_sp4(PLW *pw);
static void pl14_sp40(PLW *pw);
static void pl14_sp41(PLW *pw);
static void pl14_sp5(PLW *pw);
static void pl14_sp50(PLW *pw);
static void pl14_sp51(PLW *pw);
static void pl14_sp52(PLW *pw);
static void pl14_sp6(PLW *pw);
static void pl14_sp60(PLW *pw);
static void pl14_sp61(PLW *pw);
static void pl14_sp62(PLW *pw);
static void pl14_sp7(PLW *pw);
static void pl14_sp70(PLW *pw);
static void pl14_sp71(PLW *pw);
static void pl14_sp9(PLW *pw);
static void pl14_sp90(PLW *pw);
static void pl14_sp91(PLW *pw);
static void pl14_sp92(PLW *pw);
static void pl14_sp93(PLW *pw);
static void pl14_sp94(PLW *pw);
static void pl14_sp95(PLW *pw);
static void pl14_spa(PLW *pw);
static void pl14_spa0(PLW *pw);
static void pl14_spa1(PLW *pw);
static void pl14_spa2(PLW *pw);
static void pl14_spa3(PLW *pw);
static void pl14_spb(PLW *pw);
static void pl14_spb0(PLW *pw);
static void pl14_spb1(PLW *pw);
static void pl14_spb2(PLW *pw);
static void pl14_spb3(PLW *pw);
static void pl14_spb4(PLW *pw);
static void pl14_spb5(PLW *pw);
static void pl14_spc(PLW *pw);
static void pl14_spc0(PLW *pw);
static void pl14_spc1(PLW *pw);
static void pl14_spc2(PLW *pw);
static void pl14_spe(PLW *pw);
static void pl14_spe0(PLW *pw);
static void pl14_nage0(PLW *pw);
static void pl14_nage1(PLW *pw);
static void pl14_nage2(PLW *pw);
static void pl14_nage3(PLW *pw);
static void pl14_nage4(PLW *pw);
static void pl14_hiza0(PLW *pw);
static void pl14_hiza1(PLW *pw);
static void pl14_jnage0(PLW *pw);
static void pl14_jnage1(PLW *pw);
static void pl14_jnage2(PLW *pw);
static void pl14_jnage3(PLW *pw);
static void pl14_jnage4(PLW *pw);

/* the forward slide of the chain's moves, by the strength of the button */
inline static void rekka_rate_set(PLW *pw)
{
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x30000;
        pw->rate_gx = -0x1000;
        break;
    case 1:
        pw->rate_x = 0x40000;
        pw->rate_gx = -0x1800;
        break;
    case 2:
        pw->rate_x = 0x50000;
        pw->rate_gx = -0x2000;
        break;
    }
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
}

/* whether the next move was asked for inside the cancel window */
inline static void rekka_input_set(PLW *pw)
{
    PL14_LW(pw)->rekka_input = 0;
    if (pw->trans.chr00) {
        PL14_LW(pw)->rekka_input++;
    }
}

/* a punch pressed in time asks for the follow-up hit */
inline static void follow_punch_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (PL14_LW(pw)->follow_req == 0 && pw->pl_enemy_flag == 0 && pw->pl_sp_buff.on & (KEY_LP | KEY_MP | KEY_HP)) {
        PL14_LW(pw)->follow_req = 1;
        rekka_input_set(pw);
        pl_sp_punch(pw, cw);
    }
}

/* the slide kept from the move before, slowing until it stops */
inline static void slide_move(PLW *pw)
{
    if (pw->rate_x) {
        pw->disp_pos.xx.l += pw->rate_x;
        pw->rate_x += pw->rate_gx;
        if ((pw->rate_gx <= 0 && pw->rate_x <= 0) || (pw->rate_gx >= 0 && pw->rate_x >= 0)) {
            pw->rate_gx = 0;
            pw->rate_x = 0;
        }
    }
}

void pl14_init(void)
{
}

void pl14_win(PLW *pw)
{
    static void (*pl14_win_tbl[4])(PLW *) = { pl14_win0, pl14_win1, pl14_win2, pl14_win3 };

    pl14_win_tbl[pw->routine_3](pw);
}

static void pl14_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl14_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl14_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl14_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl14_appear(PLW *pw)
{
    static void (*pl14_appear_tbl[3])(PLW *) = { pl14_appear0, pl14_appear1, pl14_appear2 };

    pl14_appear_tbl[pw->routine_3](pw);
}

/* in a mirror match the second player waits half a second */
static void pl14_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer0 = 6;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 36);
}

static void pl14_appear1(PLW *pw)
{
    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (--pw->timer0 <= 0) {
            pw->routine_3++;
            pl_char_set(pw, 0, 80);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_appear2(PLW *pw)
{
    if (Sys->wait_appear_flag) {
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

void pl14_atck(PLW *pw)
{
    static void (*pl14_np_tbl[2])(PLW *) = { pl14_nml_p00, pl_atck_move };
    static void (*pl14_nk_tbl[4])(PLW *) = { pl14_nml_k00, pl_atck_move, pl14_nml_k02, pl14_nml_k03 };
    static void (*pl14_sp_tbl[2])(PLW *) = { pl14_sit_p00, pl_atck_move };
    static void (*pl14_sk_tbl[2])(PLW *) = { pl14_sit_k00, pl_atck_move };
    static void (*pl14_jatck_tbl[1])(PLW *) = { pl14_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl14_np_tbl[pw->routine_3](pw);
        } else {
            pl14_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl14_sp_tbl[pw->routine_3](pw);
        } else {
            pl14_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl14_jatck_tbl[pw->routine_3](pw);
    }
}

/* the punches, near and far */
static void pl14_nml_p00(PLW *pw)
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
        if (pw->em_target_dist < 32) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->em_target_dist < 88) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the kicks, near and far; the medium with the lever forward is a hop forward */
static void pl14_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 32) {
            chr_no = 6;
        } else {
            chr_no = 7;
        }
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            pw->jump_flag = 0;
            pw->rate_x = 0x10000;
            pw->rate_gx = 0;
            if (pw->chr_dir == 0) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
            chr_no = 30;
        } else if (pw->em_target_dist < 64) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->em_target_dist < 88) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl14_nml_k02(PLW *pw)
{
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        pw->jump_flag = 0;
    } else if (pw->trans.chr01 == 1) {
        pw->jump_flag = 1;
    }
    pl_char_move(pw);
    pl_at_mv_x(pw);
    pl_rate_add_x(pw);
}

static void pl14_nml_k03(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sit_p00(PLW *pw)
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

static void pl14_sit_k00(PLW *pw)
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

static void pl14_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

void pl14_jatck_set(PLW *pw)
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

inline static int cmd_super_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[10];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 10;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_super_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[11];

    if (cmd_236236k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 11;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_round1_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    if (round1_k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_2369k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_2369k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_421p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (cmd_421p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_623p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_623k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_623k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_41236p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (cmd_41236p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_236p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_236p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_214p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pw->atck_kind = 0;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_214k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_214k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pw->atck_kind = 1;
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the guard cancel, punch */
inline static int cmd_gc_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[12];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 12;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

/* the guard cancel, kick */
inline static int cmd_gc_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[13];

    if (pw->gc_atck_flag == 1 && cmd_412k_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 13;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

/* the taunt */
inline static int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 14;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

void pl14_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_super_p_ck(pw)) {
            return;
        }
        if (cmd_super_k_ck(pw)) {
            return;
        }
        if (cmd_round1_ck(pw)) {
            return;
        }
        if (cmd_2369k_ck(pw)) {
            return;
        }
        if (cmd_421p_ck(pw)) {
            return;
        }
        if (cmd_623p_ck(pw)) {
            return;
        }
        if (cmd_623k_ck(pw)) {
            return;
        }
        if (cmd_41236p_ck(pw)) {
            return;
        }
        if (cmd_236p_ck(pw)) {
            return;
        }
        if (cmd_214p_ck(pw)) {
            return;
        }
        if (cmd_214k_ck(pw)) {
            return;
        }
        if (cmd_gc_p_ck(pw)) {
            return;
        }
        if (cmd_gc_k_ck(pw)) {
            return;
        }
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
}

/* whether the computer may go on with the move it chose; a chain starts afresh */
int em14_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 0:
    case 1:
    case 9:
    case 14:
        pw->pl_atck_flag = 0;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 12:
    case 13:
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        return 1;
    case 10:
    case 11:
        PL14_LW(pw)->rekka_flag = 0;
        PL14_LW(pw)->rekka_type = 0;
        return em_super_ck(pw);
    }
    return 0;
}

void em14_special(PLW *pw)
{
    pl14_special(pw);
}

/* inlined into em14_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl14_special(PLW *pw)
{
    static void (*pl14_sp_tbl[15])(PLW *) = {
        pl14_sp0, pl14_sp0, pl14_sp2, pl14_sp3, pl14_sp4, pl14_sp5, pl14_sp6, pl14_sp7,
        pl14_sp5, pl14_sp9, pl14_spa, pl14_spb, pl14_spc, pl14_spc, pl14_spe,
    };

    pl14_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

static void pl14_sp0(PLW *pw)
{
    static void (*pl14_sp0_tbl[3])(PLW *) = { pl14_sp00, pl14_sp01, pl14_sp02 };

    pl14_sp0_tbl[pw->routine_3](pw);
}

static void pl14_sp00(PLW *pw)
{
    pw->routine_3++;
    if (PL14_LW(pw)->rekka_flag) {
        super_add(pw, 1);
    } else {
        super_add(pw, 4);
    }
    if (pw->pl_sp_kind == 0) {
        pl_char_set(pw, 2, 15);
    } else {
        pl_char_set(pw, 2, 16);
    }
}

/* the move itself; a chained one keeps sliding */
static void pl14_sp01(PLW *pw)
{
    if (PL14_LW(pw)->rekka_flag) {
        slide_move(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -43, 54);
        if (pw->pl_sp_kind == 0) {
            catch_out(pw, 52);
        } else {
            catch_out(pw, 99);
        }
        pw->hit_flag = 1;
    }
}

/* the counter: it caught the opponent's attack */
void pl14_atemi_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_special_set(pw);
    pw->routine_3 = 2;
    pw->pl_atck_flag = 1;
    pw->hs_timer2 = 8;
    em->hs_timer2 = 16;
    pl_guard_sd(em);
    pl_catch_sd(pw);
    if (pw->pl_sp_kind == 0) {
        pl_char_set(pw, 2, 63);
    } else {
        pl_char_set(pw, 2, 64);
    }
    super_add(pw, 4);
    switch (Rnd() & 3) {
    case 0:
        CpSnd_pl_vo_Req(pw, 29);
        break;
    case 1:
        CpSnd_pl_vo_Req(pw, 30);
        break;
    case 2:
        CpSnd_pl_vo_Req(pw, 31);
        break;
    case 3:
        CpSnd_pl_vo_Req(pw, 33);
        break;
    }
}

static void pl14_sp2(PLW *pw)
{
    static void (*pl14_sp2_tbl[5])(PLW *) = { pl14_sp20, pl14_sp21, pl14_sp22, pl14_sp23, pl14_sp24 };

    pl14_sp2_tbl[pw->routine_3](pw);
}

static void pl14_sp20(PLW *pw)
{
    pw->routine_3++;
    if (PL14_LW(pw)->rekka_flag) {
        super_add(pw, 1);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 30);
}

static void pl14_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        return;
    }
    pw->routine_3++;
    pw->jump_flag = 1;
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x30000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0xA800;
        break;
    case 1:
        pw->rate_x = 0x58000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x9800;
        break;
    case 2:
        pw->rate_x = 0x80000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x8800;
        break;
    }
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
}

static void pl14_sp22(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 33);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp23(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        land_pos_set(pw);
        pl_rate_clr(pw);
        pl_char_set(pw, 2, pw->atck_level + 36);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp24(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp3(PLW *pw)
{
    static void (*pl14_sp3_tbl[2])(PLW *) = { pl14_sp30, pl14_sp31 };

    pl14_sp3_tbl[pw->routine_3](pw);
}

static void pl14_sp30(PLW *pw)
{
    pw->routine_3++;
    PL14_LW(pw)->rekka_type = 0;
    pw->jump_flag = 1;
    pw->hit_flag = 0;
    if (PL14_LW(pw)->rekka_flag) {
        super_add(pw, 1);
    } else {
        super_add(pw, 4);
    }
    rekka_rate_set(pw);
    pl_char_set(pw, 2, pw->atck_level + 27);
}

static void pl14_sp31(PLW *pw)
{
    slide_move(pw);
    if (pw->trans.chr00) {
        pw->jump_flag = 0;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp4(PLW *pw)
{
    static void (*pl14_sp4_tbl[2])(PLW *) = { pl14_sp40, pl14_sp41 };

    pl14_sp4_tbl[pw->routine_3](pw);
}

static void pl14_sp40(PLW *pw)
{
    pw->routine_3++;
    PL14_LW(pw)->rekka_type = 0;
    if (PL14_LW(pw)->rekka_flag) {
        super_add(pw, 1);
        pl_char_set(pw, 2, pw->atck_level + 72);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 24);
    }
}

static void pl14_sp41(PLW *pw)
{
    pl_char_move(pw);
    if (PL14_LW(pw)->rekka_flag) {
        slide_move(pw);
    }
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        ef_gr_hit_set(pw, -80, 0);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

static void pl14_sp5(PLW *pw)
{
    static void (*pl14_sp5_tbl[4])(PLW *) = { pl14_sp50, pl14_sp51, pl14_sp51, pl14_sp52 };

    pl14_sp5_tbl[pw->routine_3](pw);
}

static void pl14_sp50(PLW *pw)
{
    pw->routine_3++;
    PL14_LW(pw)->rekka_type = 0;
    pw->timer0 = (char)(Rnd() & 15);
    rekka_rate_set(pw);
    super_add(pw, 4);
    if (pw->pl_sp_kind == 5) {
        pl_char_set(pw, 2, pw->atck_level + 18);
    } else {
        pl_char_set(pw, 2, pw->atck_level + 65);
    }
}

/* the punches of the chain, each one able to call the next */
static void pl14_sp51(PLW *pw)
{
    rekka_com_ck(pw);
    pl_char_move(pw);
    if (PL14_LW(pw)->rekka_flag) {
        slide_move(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
    if (pw->trans.chr01) {
        rekka_com_set(pw);
    }
    slide_move(pw);
}

static void pl14_sp52(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        slide_move(pw);
    }
}

/* the next move of a chain: a player asks with a button and the lever, the computer at random */
void rekka_com_ck(PLW *pw)
{
    unsigned char rekka_type_tbl[32] = {
        1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 1, 8,
        4, 4, 4, 5, 5, 5, 1, 8, 6, 6, 6, 7, 7, 7, 1, 8,
    };
    unsigned short shotkeep;

    if (PL14_LW(pw)->rekka_type) {
        return;
    }
    if (pw->pl_enemy_flag) {
        if (--pw->timer0 <= 0) {
            pw->timer0 = (char)(Rnd() & 15);
            if (Rnd() & 15) {
                PL14_LW(pw)->rekka_type = rekka_type_tbl[Rnd() & 31];
                rekka_input_set(pw);
            }
        }
        return;
    }
    shotkeep = pw->pl_sp_buff.on & (KEY_LK | KEY_MK | KEY_HK | KEY_LP | KEY_MP | KEY_HP);
    if (shotkeep) {
        if (shotkeep & (KEY_LP | KEY_MP | KEY_HP)) {
            if ((pw->atck_lever & KEY_LEVER) == KEY_BACK) {
                PL14_LW(pw)->rekka_type = 4;
            } else if ((pw->atck_lever & KEY_LEVER) == KEY_FORWARD) {
                PL14_LW(pw)->rekka_type = 2;
            } else if ((pw->atck_lever & KEY_LEVER) == (KEY_DOWN | KEY_FORWARD)) {
                PL14_LW(pw)->rekka_type = 6;
            } else {
                PL14_LW(pw)->rekka_type = 1;
            }
            rekka_input_set(pw);
            if (shotkeep & KEY_HP) {
                pw->atck_level = 2;
            } else if (shotkeep & KEY_MP) {
                pw->atck_level = 1;
            } else {
                pw->atck_level = 0;
            }
        } else if (shotkeep & (KEY_LK | KEY_MK | KEY_HK)) {
            if ((pw->atck_lever & KEY_LEVER) == KEY_BACK) {
                PL14_LW(pw)->rekka_type = 5;
            } else if ((pw->atck_lever & KEY_LEVER) == KEY_UP) {
                PL14_LW(pw)->rekka_type = 7;
            } else if ((pw->atck_lever & KEY_LEVER) == KEY_DOWN) {
                PL14_LW(pw)->rekka_type = 8;
            } else {
                PL14_LW(pw)->rekka_type = 3;
            }
            rekka_input_set(pw);
            if (shotkeep & KEY_HK) {
                pw->atck_level = 2;
            } else if (shotkeep & KEY_MK) {
                pw->atck_level = 1;
            } else {
                pw->atck_level = 0;
            }
        }
    }
}

/* start the move asked for next */
void rekka_com_set(PLW *pw)
{
    if (PL14_LW(pw)->rekka_input == 0 && pw->trans.chr01 < 0) {
        return;
    }
    switch (PL14_LW(pw)->rekka_type) {
    case 1:
        PL14_LW(pw)->rekka_type = 0;
        if (pw->routine_3 != 2) {
            PL14_LW(pw)->rekka_flag = 1;
            pw->routine_3++;
            super_add(pw, 1);
            if ((pw->atck_lever & KEY_LEVER) == KEY_DOWN) {
                pw->pl_sp_kind = 8;
            } else {
                pw->pl_sp_kind = 5;
            }
            rekka_rate_set(pw);
            if (pw->pl_sp_kind == 5) {
                pl_char_set(pw, 2, pw->atck_level + 21);
            } else {
                pl_char_set(pw, 2, pw->atck_level + 68);
            }
            break;
        }
    case 2:
        PL14_LW(pw)->rekka_flag = 1;
        pw->pl_sp_kind = 4;
        pl_special_set(pw);
        pw->pl_atck_flag = 1;
        rekka_rate_set(pw);
        break;
    case 3:
        PL14_LW(pw)->rekka_flag = 1;
        pw->pl_sp_kind = 3;
        pl_special_set(pw);
        pw->pl_atck_flag = 1;
        break;
    case 4:
        PL14_LW(pw)->rekka_flag = 1;
        pw->pl_sp_kind = 0;
        pl_special_set(pw);
        pw->pl_atck_flag = 0;
        pw->rate_x >>= 2;
        pw->rate_gx >>= 2;
        break;
    case 5:
        PL14_LW(pw)->rekka_flag = 1;
        pw->pl_sp_kind = 1;
        pl_special_set(pw);
        pw->pl_atck_flag = 0;
        pw->rate_x >>= 2;
        pw->rate_gx >>= 2;
        break;
    case 6:
        PL14_LW(pw)->rekka_flag = 1;
        pw->pl_sp_kind = 6;
        pl_special_set(pw);
        pw->pl_atck_flag = 1;
        break;
    case 7:
        PL14_LW(pw)->rekka_flag = 1;
        pw->pl_sp_kind = 2;
        pl_special_set(pw);
        pw->pl_atck_flag = 1;
        break;
    case 8:
        PL14_LW(pw)->rekka_flag = 1;
        pw->pl_sp_kind = 7;
        pl_special_set(pw);
        pw->pl_atck_flag = 1;
        break;
    }
}

static void pl14_sp6(PLW *pw)
{
    static void (*pl14_sp6_tbl[3])(PLW *) = { pl14_sp60, pl14_sp61, pl14_sp62 };

    pl14_sp6_tbl[pw->routine_3](pw);
}

static void pl14_sp60(PLW *pw)
{
    pw->routine_3++;
    PL14_LW(pw)->follow_req = 0;
    rekka_rate_set(pw);
    if (PL14_LW(pw)->rekka_flag) {
        super_add(pw, 1);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 42);
}

static void pl14_sp61(PLW *pw)
{
    follow_punch_ck(pw);
    slide_move(pw);
    if (PL14_LW(pw)->follow_req && pw->trans.chr01) {
        if (pw->trans.chr01 > 0 || (pw->trans.chr01 < 0 && PL14_LW(pw)->rekka_input)) {
            pw->routine_3++;
            PL14_LW(pw)->follow_req = 0;
            super_add(pw, 1);
            rekka_rate_set(pw);
            pl_char_set(pw, 2, pw->atck_level + 45);
        }
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp62(PLW *pw)
{
    slide_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp7(PLW *pw)
{
    static void (*pl14_sp7_tbl[2])(PLW *) = { pl14_sp70, pl14_sp71 };

    pl14_sp7_tbl[pw->routine_3](pw);
}

static void pl14_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 1;
    PL14_LW(pw)->rekka_type = 0;
    rekka_rate_set(pw);
    super_add(pw, 1);
    pl_char_set(pw, 2, pw->atck_level + 60);
}

static void pl14_sp71(PLW *pw)
{
    slide_move(pw);
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    }
}

/* the command grab: the steps run with the opponent held */
static void pl14_sp9(PLW *pw)
{
    static void (*pl14_sp9_tbl[6])(PLW *) = { pl14_sp90, pl14_sp91, pl14_sp92, pl14_sp93, pl14_sp94, pl14_sp95 };

    pl14_sp9_tbl[pw->routine_3](pw);
    if (pw->trans.chr00) {
        catch_hosei1(pw);
    } else {
        catch_hosei0(pw);
    }
}

static void pl14_sp90(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 0);
}

static void pl14_sp91(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (catch_check(pw, pw->atck_level + 101) == 1) {
            pw->routine_3 = 3;
            pw->timer0 = (pw->atck_level + 1) * 2;
            ok_catch(pw);
            super_add(pw, 8);
            pl_catch_sd(pw);
            pl_char_set(pw, 2, 39);
        } else {
            pl_char_set(pw, 2, 1);
            CpSnd_pl_vo_Req(pw, 14);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp92(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* a hit at each mark of the animation, as many as the strength gives */
static void pl14_sp93(PLW *pw)
{
    if (pw->trans.chr01 < 0) {
        if (pw->timer0 == 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 40);
        }
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->timer0--;
        ef_phit_set(pw, -46, 70);
        catch_dm_calc(pw, 100);
    }
    pl_char_move(pw);
}

static void pl14_sp94(PLW *pw)
{
    PLW *em;

    if (pw->trans.chr01) {
        em = pw->vs_player;
        pw->routine_3++;
        catch_out(pw, pw->atck_level + 101);
        pw->hit_flag = 1;
        ef_gr_set(em, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_sp95(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the first super combo */
static void pl14_spa(PLW *pw)
{
    static void (*pl14_spa_tbl[4])(PLW *) = { pl14_spa0, pl14_spa1, pl14_spa2, pl14_spa3 };

    pw->routine_2 = 8;
    pl14_spa_tbl[pw->routine_3](pw);
}

static void pl14_spa0(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pw->rate_x = 0x38000;
    pw->rate_gx = -0x1800;
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 48);
}

static void pl14_spa1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 0, 56);
    }
    pl_char_move(pw);
}

static void pl14_spa2(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
    pl_char_move(pw);
}

static void pl14_spa3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->rate_x = 0x38000;
        pw->rate_gx = -0x1800;
        rate_x_dir(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        slide_move(pw);
    }
}

/* the second super combo */
static void pl14_spb(PLW *pw)
{
    static void (*pl14_spb_tbl[6])(PLW *) = { pl14_spb0, pl14_spb1, pl14_spb2, pl14_spb3, pl14_spb4, pl14_spb5 };

    pw->routine_2 = 8;
    pl14_spb_tbl[pw->routine_3](pw);
}

static void pl14_spb0(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level + 54);
}

static void pl14_spb1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -38, 57);
    }
    pl_char_move(pw);
}

static void pl14_spb2(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        pw->jump_flag = 1;
        super_time_set(pw);
        pw->rate_y = 0x70000;
        pw->rate_gy = -0x4800;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x30000;
            pw->rate_gx = -0x800;
            break;
        case 1:
            pw->rate_x = 0x40000;
            pw->rate_gx = -0x1000;
            break;
        case 2:
            pw->rate_x = 0x50000;
            pw->rate_gx = -0x2000;
            break;
        }
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl14_spb3(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
    }
}

static void pl14_spb4(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 57);
    }
}

static void pl14_spb5(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the guard cancels */
static void pl14_spc(PLW *pw)
{
    static void (*pl14_spc_tbl[3])(PLW *) = { pl14_spc0, pl14_spc1, pl14_spc2 };

    pl14_spc_tbl[pw->routine_3](pw);
}

static void pl14_spc0(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 12);
}

static void pl14_spc1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->pl_sp_kind == 12) {
            pl_char_set(pw, 2, 13);
        } else {
            pl_char_set(pw, 2, 14);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_spc2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the taunt */
static void pl14_spe(PLW *pw)
{
    static void (*pl14_spe_tbl[2])(PLW *) = { pl14_spe0, pl_suki_move };

    pl14_spe_tbl[pw->routine_3](pw);
}

static void pl14_spe0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pw->timer0 = 8;
    pl_char_set(pw, 2, 75);
}

void pl14_nage(PLW *pw)
{
    static void (*pl14_nage_tbl[7])(PLW *) = {
        pl14_nage0, pl14_nage1, pl14_nage2, pl14_nage3, pl14_nage4, pl14_hiza0, pl14_hiza1,
    };
    static void (*pl14_jnage_tbl[5])(PLW *) = { pl14_jnage0, pl14_jnage1, pl14_jnage2, pl14_jnage3, pl14_jnage4 };

    if (pw->atck_status == 0) {
        pl14_nage_tbl[pw->routine_3](pw);
    } else {
        pl14_jnage_tbl[pw->routine_3](pw);
    }
    if (pw->trans.chr00) {
        catch_hosei1(pw);
    } else {
        catch_hosei0(pw);
    }
}

/* the throw, thrown the other way with the lever back, or the knee hold */
static void pl14_nage0(PLW *pw)
{
    if (pw->nage_status == 0) {
        pw->routine_3++;
        if (pw->atck_lever & KEY_BACK) {
            pw->nage_status++;
            pw->chr_dir = (pw->chr_dir + 1) & 1;
            pw->pl_chr_dir = (pw->pl_chr_dir + 1) & 1;
        }
        pl_char_set(pw, 2, 3);
    } else {
        pw->routine_3 = 5;
        pw->timer = 180;
        pw->timer0 = 0;
        pw->timer1 = 0;
        pl_char_set(pw, 2, 17);
    }
}

static void pl14_nage1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->nage_status == 0) {
            pl_char_set(pw, 2, 5);
        } else {
            pl_char_set(pw, 2, 8);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_nage2(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->nage_status == 0) {
            catch_dm_calc(pw, 2);
            pl_char_set(pw, 2, 7);
        } else {
            catch_dm_calc(pw, 28);
            pl_char_set(pw, 2, 10);
        }
        ef_gr_hit_set(em, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

static void pl14_nage3(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pw->nage_status == 0) {
            catch_out(pw, 1);
        } else {
            catch_out(pw, 27);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_nage4(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->nage_status == 1) {
            pw->chr_dir ^= 1;
        }
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the knees, one at each mark, until the opponent breaks free; the last one throws */
static void pl14_hiza0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -46, 70);
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pl_char_set(pw, 2, 71);
            catch_out(pw, 105);
            return;
        }
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 106);
        } else {
            catch_dm_calc3(pw, 106);
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
}

static void pl14_hiza1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the air throw, thrown the other way with the lever back */
static void pl14_jnage0(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->pl_enemy_flag == 0) {
            pw->nage_status = 0;
            if (pw->atck_lever & KEY_BACK) {
                pw->nage_status++;
            }
        }
        if (pw->nage_status) {
            pl_char_set(pw, 2, 8);
        } else {
            pl_char_set(pw, 2, 5);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_jnage1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->nage_status == 0) {
            pl_char_set(pw, 2, 6);
        } else {
            pl_char_set(pw, 2, 9);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_jnage2(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        if (pw->nage_status == 0) {
            PLW *em = pw->vs_player;

            catch_dm_calc(pw, 30);
            ef_gr_hit_set(em, 0, 0);
            pl_char_set(pw, 2, 7);
        } else {
            PLW *em = pw->vs_player;

            catch_dm_calc(pw, 32);
            ef_gr_hit_set(em, 0, 0);
            pl_char_set(pw, 2, 10);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_jnage3(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pw->nage_status == 0) {
            catch_out(pw, 29);
        } else {
            catch_out(pw, 31);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl14_jnage4(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->nage_status == 1) {
            pw->chr_dir ^= 1;
        }
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
