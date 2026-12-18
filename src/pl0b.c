/* Sakura: her wins, entrance, normal and special moves and throws. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "check.h"
#include "eft.h"
#include "set.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "sub0.h"
#include "pl0b.h"
#include "pshl0b.h"
#include "efct0b.h"

static void pl0b_win0(PLW *pw);
static void pl0b_win1(PLW *pw);
static void pl0b_win2(PLW *pw);
static void pl0b_win3(PLW *pw);
static void win_0000(PLW *pw);
static void win_1000(PLW *pw);
static void win_2000(PLW *pw);
static void pl0b_appear0(PLW *pw);
static void pl0b_appear1(PLW *pw);
static void pl0b_nml_p00(PLW *pw);
static void pl0b_nml_k00(PLW *pw);
static void pl0b_nml_k01(PLW *pw);
static void pl0b_sit_p00(PLW *pw);
static void pl0b_sit_k00(PLW *pw);
static void pl0b_sp0(PLW *pw);
static void pl0b_sp00(PLW *pw);
static void pl0b_sp01(PLW *pw);
static void pl0b_sp02(PLW *pw);
static void pl0b_sp1(PLW *pw);
static void pl0b_sp10(PLW *pw);
static void pl0b_sp11(PLW *pw);
static void pl0b_sp12(PLW *pw);
static void pl0b_sp13(PLW *pw);
static void pl0b_sp2(PLW *pw);
static void pl0b_sp20(PLW *pw);
static void pl0b_sp21(PLW *pw);
static void pl0b_sp22(PLW *pw);
static void pl0b_sp23(PLW *pw);
static void pl0b_sp3(PLW *pw);
static void pl0b_sp30(PLW *pw);
static void pl0b_sp4(PLW *pw);
static void pl0b_sp40(PLW *pw);
static void pl0b_sp41(PLW *pw);
static void pl0b_sp5(PLW *pw);
static void pl0b_sp50(PLW *pw);
static void pl0b_sp51(PLW *pw);
static void pl0b_sp52(PLW *pw);
static void pl0b_sp53(PLW *pw);
static void pl0b_sp6(PLW *pw);
static void pl0b_sp60(PLW *pw);
static void pl0b_sp61(PLW *pw);
static void pl0b_sp62(PLW *pw);
static void pl0b_sp63(PLW *pw);
static void pl0b_sp64(PLW *pw);
static void pl0b_sp65(PLW *pw);
static void pl0b_sp7(PLW *pw);
static void pl0b_sp70(PLW *pw);
static void pl0b_sp71(PLW *pw);
static void pl0b_sp72(PLW *pw);
static void pl0b_sp73(PLW *pw);
static void pl0b_sp74(PLW *pw);
static void pl0b_sp8(PLW *pw);
static void pl0b_sp80(PLW *pw);
static void pl0b_sp81(PLW *pw);
static void pl0b_sp82(PLW *pw);
static void pl0b_sp9(PLW *pw);
static void pl0b_sp90(PLW *pw);
static void pl0b_sp91(PLW *pw);
static void pl0b_sp92(PLW *pw);
static void pl0b_spa(PLW *pw);
static void pl0b_spa0(PLW *pw);
static void pl0b_spa1(PLW *pw);
static void pl0b_spa2(PLW *pw);
static void pl0b_spa3(PLW *pw);
static void pl0b_spb(PLW *pw);
static void pl0b_spb0(PLW *pw);
static void pl0b_spb1(PLW *pw);
static void pl0b_spb2(PLW *pw);
static void pl0b_spc(PLW *pw);
static void pl0b_spc0(PLW *pw);
static void pl0b_spc1(PLW *pw);
static void pl0b_spc2(PLW *pw);
static void pl0b_spc3(PLW *pw);
static void pl0b_spd(PLW *pw);
static void pl0b_spd0(PLW *pw);
static void pl0b_spd1(PLW *pw);
static void pl0b_spd2(PLW *pw);
static void pl0b_spd3(PLW *pw);
static void pl0b_spe(PLW *pw);
static void pl0b_spe0(PLW *pw);
static void pl0b_spe1(PLW *pw);
static void pl0b_spe2(PLW *pw);
static void pl0b_spe3(PLW *pw);
static void pl0b_spe4(PLW *pw);
static void pl0b_spe5(PLW *pw);
static void pl0b_spe6(PLW *pw);
static void pl0b_spe7(PLW *pw);
static void pl0b_spe8(PLW *pw);
static void pl0b_spe9(PLW *pw);
static void pl0b_spea(PLW *pw);
static void pl0b_spf(PLW *pw);
static void pl0b_spf0(PLW *pw);
static void pl0b_spf1(PLW *pw);
static void pl0b_nage00(PLW *pw);
static void pl0b_nage01(PLW *pw);
static void pl0b_nage02(PLW *pw);
static void pl0b_nage03(PLW *pw);
static void pl0b_nage04(PLW *pw);
static void pl0b_nage05(PLW *pw);
static void pl0b_nage06(PLW *pw);
static void pl0b_nage10(PLW *pw);
static void pl0b_nage11(PLW *pw);
static void pl0b_nage12(PLW *pw);
static void pl0b_nage13(PLW *pw);

void pl0b_init(PLW *pw)
{
    efct0b_set(pw);
}

void pl0b_win(PLW *pw)
{
    static void (*pl0b_win_tbl[4])(PLW *) = { pl0b_win0, pl0b_win1, pl0b_win2, pl0b_win3 };

    pl0b_win_tbl[pw->routine_3](pw);
}

static void pl0b_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
    PL0B_LW(pw)->win_step = 0;
}

static void pl0b_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl0b_win2(PLW *pw)
{
    pw->routine_3++;
}

static void pl0b_win3(PLW *pw)
{
    static void (*win3_jp[6])(PLW *) = { win_0000, win_1000, win_2000, win_1000, win_1000, win_1000 };

    win3_jp[pw->win_pause_no](pw);
}

/* The first pose ends in one of two at random. */
static void win_0000(PLW *pw)
{
    switch (PL0B_LW(pw)->win_step) {
    case 0:
        PL0B_LW(pw)->win_step++;
        pw->timer0 = 30;
        pl_char_set(pw, 0, 44);
        break;
    case 1:
        if (pw->trans.seq_type < 0) {
            if (Rnd() & 1) {
                pl_char_set(pw, 0, 88);
            } else {
                pl_char_set(pw, 0, 89);
            }
        } else {
            pl_char_move(pw);
        }
        if (pw->timer0 == 0) {
            score_wait_set(pw);
        } else {
            pw->timer0--;
        }
        break;
    }
}

static void win_1000(PLW *pw)
{
    switch (PL0B_LW(pw)->win_step) {
    case 0:
        PL0B_LW(pw)->win_step++;
        pl_char_set(pw, 0, pw->win_pause_no + 44);
        break;
    case 1:
        score_wait_wait(pw);
        break;
    }
}

/* The third pose throws the part (efct0b_set2) at the animation's mark. */
static void win_2000(PLW *pw)
{
    switch (PL0B_LW(pw)->win_step) {
    case 0:
        PL0B_LW(pw)->win_step++;
        pl_char_set(pw, 0, pw->win_pause_no + 44);
        break;
    case 1:
        pl_char_move(pw);
        if (pw->trans.chr01) {
            PL0B_LW(pw)->win_step++;
            pw->trans.chr01 = 0;
            efct0b_set2(pw);
        }
        break;
    case 2:
        score_wait_wait(pw);
        break;
    }
}

void pl0b_appear(PLW *pw)
{
    static void (*pl0b_appear_tbl[2])(PLW *) = { pl0b_appear0, pl0b_appear1 };

    pl0b_appear_tbl[pw->routine_3](pw);
}

/* In a mirror match the second player waits half a second; against Ryu and Karin the entrance differs. */
static void pl0b_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    if (em->pl_type == PL_RYU) {
        pl_char_set(pw, 0, 86);
    } else if (em->pl_type == PL_KARIN) {
        pl_char_set(pw, 0, 82);
    } else {
        pl_char_set(pw, 0, 36);
    }
}

static void pl0b_appear1(PLW *pw)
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

void pl0b_atck(PLW *pw)
{
    static void (*pl0b_np_tbl[2])(PLW *) = { pl0b_nml_p00, pl_atck_move };
    static void (*pl0b_nk_tbl[2])(PLW *) = { pl0b_nml_k00, pl0b_nml_k01 };
    static void (*pl0b_sp_tbl[2])(PLW *) = { pl0b_sit_p00, pl_atck_move };
    static void (*pl0b_sk_tbl[2])(PLW *) = { pl0b_sit_k00, pl_atck_move };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl0b_np_tbl[pw->routine_3](pw);
        } else {
            pl0b_nk_tbl[pw->routine_3](pw);
        }
    } else {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl0b_sp_tbl[pw->routine_3](pw);
        } else {
            pl0b_sk_tbl[pw->routine_3](pw);
        }
    }
}

/* The standing punches: near or far by the distance. */
static void pl0b_nml_p00(PLW *pw)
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
        if (pw->em_target_dist < 68) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* The standing kicks: near or far by the distance; the medium with the lever forward steps in. The near light
   kick can be blocked low into. */
static void pl0b_nml_k00(PLW *pw)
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
        } else if (pw->em_target_dist < 48) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->em_target_dist < 54) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* The step forward moves it 2 a frame while the animation marks it. */
static void pl0b_nml_k01(PLW *pw)
{
    if (pw->trans.chr01) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 2;
        } else {
            pw->disp_pos.xx.w.h -= 2;
        }
    }
    pl_atck_move(pw);
}

static void pl0b_sit_p00(PLW *pw)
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

static void pl0b_sit_k00(PLW *pw)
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

/* The jumping attacks: straight up (dir 0) or forward. */
void pl0b_jatck_set(PLW *pw)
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

/* whether the computer may go on with the move it chose */
int em0b_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 5:
        if (pw->pl_shl_cnt) {
            break;
        }
        return em_super_ck(pw);
    case 6:
    case 7:
        return em_super_ck(pw);
    case 0:
    case 10:
        if (pw->pl_shl_cnt == 0) {
            pw->pl_sp_kind = 0;
            return 1;
        }
        break;
    case 4:
        if (pw->jump_flag) {
            return 1;
        }
        break;
    case 11:
        return 0;
    case 3:
        return 0;
    case 1:
    case 2:
    case 14:
        return 1;
    case 12:
        if (pw->jump_flag && pw->disp_pos.yy.w.h + pw->land_pos > (pw->rate_y < 0 ? 88 : 64)) {
            return 1;
        }
        break;
    }
    return 0;
}

/* the first super combo, with no shot out */
inline static int cmd_super_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_super_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (cmd_236236k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_super_k2_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (cmd_214214k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_623p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the shot, while none of its own is out */
inline static int cmd_236p_ck(PLW *pw)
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

inline static int cmd_623k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[14];

    if (cmd_623k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 14;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_214k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_214k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* 214K in the air */
inline static int cmd_j214k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_214k_check(pw, cw) == 1 && pw->jump_flag && pl_sp_ok_ck2(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* 236K in the air, high enough above the ground: 64, or 88 on the way down */
inline static int cmd_j236k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[12];
    int y;

    if (cmd_236k_check(pw, cw) == 1 && pw->jump_flag) {
        y = 64;
        if (pw->rate_y < 0) {
            y = 88;
        }
        if (pw->disp_pos.yy.w.h + pw->land_pos > y && pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 12;
            pw->pl_atck_flag = 1;
            pl_sp_kick(pw, cw);
            return 1;
        }
    }
    return 0;
}

/* the taunt */
inline static int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->pl_atck_flag = 1;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel, punch */
inline static int cmd_gc_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[13];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 13;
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
    COM_WORK *cw = &pw->command_work[15];

    if (pw->gc_atck_flag == 1 && cmd_412k_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 15;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

void pl0b_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_super_p_ck(pw)) {
            return;
        }
        if (cmd_super_k_ck(pw)) {
            return;
        }
        if (cmd_super_k2_ck(pw)) {
            return;
        }
        if (cmd_623p_ck(pw)) {
            return;
        }
        if (cmd_236p_ck(pw)) {
            return;
        }
        if (cmd_623k_ck(pw)) {
            return;
        }
        if (cmd_214k_ck(pw)) {
            return;
        }
        if (cmd_j214k_ck(pw)) {
            return;
        }
        if (cmd_j236k_ck(pw)) {
            return;
        }
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
    if (cmd_gc_p_ck(pw)) {
        return;
    }
    if (cmd_gc_k_ck(pw)) {
        return;
    }
}

/* inlined into em0b_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl0b_special(PLW *pw)
{
    static void (*pl0b_sp_tbl[16])(PLW *) = {
        pl0b_sp0, pl0b_sp1, pl0b_sp2, pl0b_sp3, pl0b_sp4, pl0b_sp5, pl0b_sp6, pl0b_sp7,
        pl0b_sp8, pl0b_sp9, pl0b_spa, pl0b_spb, pl0b_spc, pl0b_spd, pl0b_spe, pl0b_spf,
    };

    pl0b_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

void em0b_special(PLW *pw)
{
    pl0b_special(pw);
}

/* the shot (236P): its size grows while its button is pressed again */
static void pl0b_sp0(PLW *pw)
{
    static void (*pl0b_sp0_tbl[4])(PLW *) = { pl0b_sp00, pl0b_sp01, pl0b_sp02, pl_suki_move };

    pl0b_sp0_tbl[pw->routine_3](pw);
}

static void pl0b_sp00(PLW *pw)
{
    pw->routine_3++;
    PL0B_LW(pw)->shot_btn_flag = 0;
    PL0B_LW(pw)->shot_level = 0;
    super_add(pw, 4);
    pl_char_set(pw, 2, 14);
}

/* the button of each strength */
static unsigned short sp01_tbl[3] = { KEY_LP, KEY_MP, KEY_HP };

static void pl0b_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        if (PL0B_LW(pw)->shot_btn_flag) {
            PL0B_LW(pw)->shot_btn_flag = 0;
            if (PL0B_LW(pw)->shot_level != 2) {
                PL0B_LW(pw)->shot_level++;
                pl_char_set(pw, 2, PL0B_LW(pw)->shot_level + 15);
                return;
            }
        }
        pw->routine_3++;
        pw->pl_guard_req = 1;
        pw->atck_level = PL0B_LW(pw)->shot_level;
        pl_char_set(pw, 2, pw->atck_level + 18);
    } else if (sp01_tbl[pw->atck_level] & pw->pl_sp_buff.on) {
        PL0B_LW(pw)->shot_btn_flag = 1;
    }
}

static void pl0b_sp02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        CpSnd_pl_vo_Req(pw, 40);
        pw->pl_shl_cnt++;
        pshl0b_set(pw, 0);
    }
}

/* 623P: a rising uppercut */
static void pl0b_sp1(PLW *pw)
{
    static void (*pl0b_sp1_tbl[4])(PLW *) = { pl0b_sp10, pl0b_sp11, pl0b_sp12, pl0b_sp13 };

    pl0b_sp1_tbl[pw->routine_3](pw);
}

static void pl0b_sp10(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pw->rate_x = 0x60000;
    pw->rate_gx = 0;
    pw->rate_gy = -0x6000;
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 10);
}

/* it runs in, then jumps at the animation's mark, higher by strength */
static void pl0b_sp11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pl_rate_add_x(pw);
    } else if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        pw->rate_x = 0x18000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x6000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_y = 0x50000;
            break;
        case 1:
            pw->rate_y = 0x60000;
            break;
        case 2:
            pw->rate_y = 0x78000;
            break;
        }
        rate_x_dir(pw);
    }
}

/* it falls slower once past the top */
static void pl0b_sp12(PLW *pw)
{
    if (pw->rate_y < 0) {
        pw->rate_gy = -0x5000;
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 13);
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

static void pl0b_sp13(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* 214K: a hop of spinning kicks, which goes on into sp_kind 11 on landing */
static void pl0b_sp2(PLW *pw)
{
    static void (*pl0b_sp2_tbl[4])(PLW *) = { pl0b_sp20, pl0b_sp21, pl0b_sp22, pl0b_sp23 };

    pl0b_sp2_tbl[pw->routine_3](pw);
}

static void pl0b_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    super_add(pw, 4);
    PL0B_LW(pw)->next_flag = 0;
    pl_char_set(pw, 2, pw->atck_level + 85);
}

static void pl0b_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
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
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
}

/* On landing it goes on into sp_kind 11: next_flag is set whatever the guard-cancel check finds. */
static void pl0b_sp22(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        if (pw->gc_grv_flag && pw->gc_kind_keep != 0xFFFF) {
            PL0B_LW(pw)->next_flag = 1;
        }
        PL0B_LW(pw)->next_flag = 1;
        if (PL0B_LW(pw)->next_flag) {
            pl_special_set(pw);
            pw->pl_sp_kind = 11;
        } else {
            pl_char_set(pw, 2, 24);
        }
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

static void pl0b_sp23(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the taunt */
static void pl0b_sp3(PLW *pw)
{
    static void (*pl0b_sp3_tbl[2])(PLW *) = { pl0b_sp30, pl_suki_move };

    pl0b_sp3_tbl[pw->routine_3](pw);
}

static void pl0b_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 9);
}

/* 214K in the air */
static void pl0b_sp4(PLW *pw)
{
    static void (*pl0b_sp4_tbl[3])(PLW *) = { pl0b_sp40, pl0b_sp41, pl0b_sp23 };

    pl0b_sp4_tbl[pw->routine_3](pw);
}

/* It floats if still rising high enough, and drifts forward faster by strength; going back (dir < 0) halves
   the jump's speed first. */
static void pl0b_sp40(PLW *pw)
{
    int work;

    pw->routine_3++;
    super_add(pw, 4);
    pw->pl_stand_flag = 0;
    if (pw->rate_y >= 0 && pw->disp_pos.yy.w.h - pw->land_pos > 40) {
        pw->rate_gy = -0x2800;
    }
    switch (pw->atck_level) {
    case 0:
        work = 0xC000;
        break;
    case 1:
        work = 0x14000;
        break;
    case 2:
        work = 0x1C000;
        break;
    }
    if (pw->dir < 0) {
        pw->rate_x /= 2;
    }
    if (pw->chr_dir) {
        if (pw->rate_x < 0) {
            work = -work;
        }
    } else if (pw->rate_x <= 0) {
        work = -work;
    }
    pw->rate_x += work;
    pw->rate_gx = 0;
    pl_char_set(pw, 2, 47);
}

static void pl0b_sp41(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 48);
    } else {
        pl_char_move(pw);
    }
}

/* the first super combo: a large shot, which hits more than once */
static void pl0b_sp5(PLW *pw)
{
    static void (*pl0b_sp5_tbl[5])(PLW *) = { pl0b_sp50, pl0b_sp51, pl0b_sp52, pl0b_sp53, pl_suki_move };

    pw->routine_2 = 8;
    pl0b_sp5_tbl[pw->routine_3](pw);
}

static void pl0b_sp50(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 28);
}

/* the screen stops for a second at the animation's mark */
static void pl0b_sp51(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->timer0 = 60;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 18, 63);
    }
    pl_char_move(pw);
}

static void pl0b_sp52(PLW *pw)
{
    pw->timer0--;
    if (pw->timer0 <= 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
        pl_char_set(pw, 2, 29);
    } else {
        pl_char_move(pw);
    }
}

static void pl0b_sp53(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl0b_set(pw, pw->atck_level + 1);
        pw->pl_shl_cnt++;
    }
}

/* the second super combo: a dash into rising kicks */
static void pl0b_sp6(PLW *pw)
{
    static void (*pl0b_sp6_tbl[7])(PLW *) = { pl0b_sp60, pl0b_sp61, pl0b_sp62, pl0b_sp63, pl0b_sp64, pl0b_sp65, pl0b_sp23 };

    pw->routine_2 = 8;
    pl0b_sp6_tbl[pw->routine_3](pw);
}

static void pl0b_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0x80000;
    pw->rate_gx = -0x8000;
    rate_x_dir(pw);
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level + 30);
}

static void pl0b_sp61(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 15, 68);
        ef_smoke_attack_set(pw, 16);
    }
    pl_char_move(pw);
}

/* the speed of the rise by strength: x, y */
static int sp62_tbl[3][2] = {
    { 0x80000, 0x80000 },
    { 0x90000, 0x90000 },
    { 0xA0000, 0xA0000 },
};

/* the forward speed, whichever way it faces */
inline static int fwd_rate_x(PLW *pw)
{
    if (pw->chr_dir) {
        return pw->rate_x;
    }
    return -pw->rate_x;
}

/* It dashes, starting again at each mark (2), till the animation ends, when it rises; it stops if the dash
   slows to nothing. */
static void pl0b_sp62(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        pw->rate_gx = -0x6000;
        pw->rate_gy = -0x6000;
        pw->rate_x = sp62_tbl[pw->atck_level][0];
        pw->rate_y = sp62_tbl[pw->atck_level][1];
        rate_x_dir(pw);
        return;
    }
    if (pw->trans.chr01 == 2) {
        pw->trans.chr01 = 0;
        pw->rate_x = 0x80000;
        pw->rate_gx = -0x6000;
        rate_x_dir(pw);
    }
    if (pw->trans.chr01 == 0) {
        if (pw->pl_special_req) {
            pw->pl_special_req = 0;
            super_time_set(pw);
        }
        pl_rate_add_x(pw);
        if (fwd_rate_x(pw) < 0) {
            pw->rate_x = pw->rate_gx = 0;
        }
    }
}

static void pl0b_sp63(PLW *pw)
{
    if (fwd_rate_x(pw) < 0) {
        pw->routine_3++;
        pw->rate_x = pw->rate_gx = 0;
    } else {
        if (pw->trans.chr01 == 0) {
            pw->jump_flag = 1;
            pl_rate_add_y(pw);
        }
        pl_rate_add_x(pw);
    }
    pl_char_move(pw);
}

static void pl0b_sp64(PLW *pw)
{
    pl_rate_add_y(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl0b_sp65(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->pl_atck_flag = 0;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_move(pw);
    } else if (pw->trans.chr01 == 0) {
        pl_char_move(pw);
    }
}

/* the third super combo: a crouching rush */
static void pl0b_sp7(PLW *pw)
{
    static void (*pl0b_sp7_tbl[5])(PLW *) = { pl0b_sp70, pl0b_sp71, pl0b_sp72, pl0b_sp73, pl0b_sp74 };

    pw->routine_2 = 8;
    pl0b_sp7_tbl[pw->routine_3](pw);
}

static void pl0b_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 1;
    pw->sit_grd_req = 1;
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level + 33);
}

static void pl0b_sp71(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 24, 12);
    }
}

static void pl0b_sp72(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->rate_x = 0x30000;
        pw->rate_gx = 0;
        ef_smoke_attack_set(pw, 16);
    }
}

static void pl0b_sp73(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->rate_gx = -0x4000;
    }
    if (pw->rate_x >= 0) {
        pl_rate_dir_x(pw);
    }
}

/* the animation moves it by chr00 */
static void pl0b_sp74(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += pw->trans.chr00;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr00;
        }
        pw->trans.chr00 = 0;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->rate_x >= 0) {
        pl_rate_dir_x(pw);
    }
}

/* a dive kick, which bounces back up when it hits */
static void pl0b_sp8(PLW *pw)
{
    static void (*pl0b_sp8_tbl[4])(PLW *) = { pl0b_sp80, pl0b_sp81, pl0b_sp82, pl_suki_move };

    pl0b_sp8_tbl[pw->routine_3](pw);
}

static void pl0b_sp80(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x48000;
        break;
    case 1:
        pw->rate_x = 0x60000;
        break;
    case 2:
        pw->rate_x = 0x78000;
        break;
    }
    pw->rate_gx = 0;
    pw->rate_y = -0x50000;
    pw->rate_gy = 0;
    rate_x_dir(pw);
    pl_rate_add(pw);
    pl_char_set(pw, 2, pw->atck_level + 82);
}

static void pl0b_sp81(PLW *pw)
{
    if (pw->hit_flag < 0) {
        pw->routine_3++;
        pw->rate_x = -0x8000;
        pw->rate_gx = 0;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
        pl_char_set(pw, 2, 76);
    } else {
        if (pw->trans.chr01) {
            pl_rate_add(pw);
            if (land_pos_ck(pw) == 1) {
                pw->routine_3 += 2;
                land_pos_set(pw);
                pw->jump_flag = 0;
                pl_land_sd(pw);
                ef_gr_set(pw, 0, 0);
                pl_char_set(pw, 0, 17);
            }
        }
        pl_char_move(pw);
    }
}

static void pl0b_sp82(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        pl_char_set(pw, 0, 17);
    }
}

/* a dashing punch */
static void pl0b_sp9(PLW *pw)
{
    static void (*pl0b_sp9_tbl[3])(PLW *) = { pl0b_sp90, pl0b_sp91, pl0b_sp92 };

    pl0b_sp9_tbl[pw->routine_3](pw);
}

static void pl0b_sp90(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pw->rate_x = 0x60000;
    pw->rate_gx = 0;
    pw->rate_gy = 0;
    pw->rate_y = 0;
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 74);
    ef_smoke_attack_set(pw, 16);
}

static void pl0b_sp91(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pl_rate_add_x(pw);
    } else if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->rate_x = 0x18000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
    }
}

static void pl0b_sp92(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_rate_add_x(pw);
    }
}

/* the shot held at its hands, till the shot's animation ends */
static void pl0b_spa(PLW *pw)
{
    static void (*pl0b_spa_tbl[5])(PLW *) = { pl0b_spa0, pl0b_spa1, pl0b_spa2, pl0b_spa3, pl_suki_move };

    pl0b_spa_tbl[pw->routine_3](pw);
}

static void pl0b_spa0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, 14);
}

static void pl0b_spa1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->pl_guard_req = 1;
        pl_char_set(pw, 2, pw->atck_level + 60);
    }
}

static void pl0b_spa2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        CpSnd_pl_vo_Req(pw, 40);
        pw->pl_shl_cnt++;
        PL0B_LW(pw)->shot_end_flag = 0;
        pshl0b_set(pw, 4);
    }
}

static void pl0b_spa3(PLW *pw)
{
    if (PL0B_LW(pw)->shot_end_flag) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 63);
    } else {
        pl_char_move(pw);
    }
}

/* what 214K goes on into on landing (sp_kind 11): a rising kick */
static void pl0b_spb(PLW *pw)
{
    static void (*pl0b_spb_tbl[4])(PLW *) = { pl0b_spb0, pl0b_spb1, pl0b_spb2, pl_suki_move };

    pl0b_spb_tbl[pw->routine_3](pw);
}

static void pl0b_spb0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 66);
    pw->sit_grd_req = 1;
}

static void pl0b_spb1(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 3;
        pw->jump_flag = 0;
        land_pos_set(pw);
    } else {
        pl_char_move(pw);
        if (pw->trans.seq_type < 0) {
            pw->routine_3++;
            pl_char_set(pw, 0, 51);
        }
    }
}

/* it lands crouching after the medium and heavy */
static void pl0b_spb2(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        if (pw->atck_level) {
            pl_to_sit(pw);
        } else {
            pl_to_normal(pw);
        }
    }
}

/* 236K in the air: a dive kick, which hits twice at most */
static void pl0b_spc(PLW *pw)
{
    static void (*pl0b_sp1_tbl[5])(PLW *) = { pl0b_spc0, pl0b_spc1, pl0b_spc2, pl0b_spc3, pl_suki_move };

    pl0b_sp1_tbl[pw->routine_3](pw);
}

static void pl0b_spc0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x34000;
        break;
    case 1:
        pw->rate_x = 0x42000;
        break;
    case 2:
        pw->rate_x = 0x50000;
        break;
    }
    pw->rate_gx = 0;
    pw->rate_y = -0x30000;
    pw->rate_gy = -0x6000;
    PL0B_LW(pw)->kick_hit_cnt = 0;
    pl_char_set(pw, 2, pw->atck_level + 82);
}

static void pl0b_spc1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pl_rate_dir(pw);
        if (land_pos_ck(pw) == 1) {
            pw->routine_3 += 2;
            pw->jump_flag = 0;
            land_pos_set(pw);
            pl_land_sd(pw);
            if (pw->hit_flag) {
                pl_char_set(pw, 2, 77);
            } else {
                pl_char_set(pw, 2, 78);
            }
        } else if (pw->hit_flag) {
            pw->hit_flag = 0;
            PL0B_LW(pw)->kick_hit_cnt++;
            if (PL0B_LW(pw)->kick_hit_cnt >= 2) {
                pw->no_hit_flag = 1;
            }
        }
    }
}

static void pl0b_spc2(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_dir(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        pl_char_set(pw, 0, 17);
    }
}

static void pl0b_spc3(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the guard cancel, punch: the 623P without its strength */
static void pl0b_spd(PLW *pw)
{
    static void (*pl0b_spd_tbl[4])(PLW *) = { pl0b_spd0, pl0b_spd1, pl0b_spd2, pl0b_spd3 };

    pl0b_spd_tbl[pw->routine_3](pw);
}

static void pl0b_spd0(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0x60000;
    pw->rate_gx = 0;
    pw->rate_gy = -0x6000;
    rate_x_dir(pw);
    pl_char_set(pw, 2, 0);
}

static void pl0b_spd1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pl_rate_add_x(pw);
    } else if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        pw->rate_x = 0x18000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x6000;
        pw->rate_y = 0x50000;
        rate_x_dir(pw);
    }
}

static void pl0b_spd2(PLW *pw)
{
    if (pw->rate_y < 0) {
        pw->rate_gy = -0x5000;
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 1);
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

static void pl0b_spd3(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* 623K: a jump that comes down with a punch (a punch button, three times at most) or a stamp (a kick, before
   any punch and once timer0 is out); without a punch it lands and turns about */
static void pl0b_spe(PLW *pw)
{
    static void (*pl0b_spe_tbl[11])(PLW *) = {
        pl0b_spe0, pl0b_spe1, pl0b_spe2, pl0b_spe3, pl0b_spe4, pl0b_spe5,
        pl0b_spe6, pl0b_spe7, pl0b_spe8, pl0b_spe9, pl0b_spea,
    };

    pl0b_spe_tbl[pw->routine_3](pw);
}

static void pl0b_spe0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pw->timer0 = 10;
    pw->timer1 = 3;
    PL0B_LW(pw)->punch_flag = 0;
    pl_char_set(pw, 2, 36);
}

static void pl0b_spe1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        pw->rate_gx = 0;
        pw->rate_gy = -0x6000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x18000;
            pw->rate_y = 0x60000;
            break;
        case 1:
            pw->rate_x = 0x20000;
            pw->rate_y = 0x70000;
            break;
        case 2:
            pw->rate_x = 0x28000;
            pw->rate_y = 0x80000;
            break;
        }
        rate_x_dir(pw);
    }
}

/* on landing: after a punch it stands up, else it turns about and slides back */
inline static void pl0b_spe_land_set(PLW *pw)
{
    land_pos_set(pw);
    pw->jump_flag = 0;
    pl_land_sd(pw);
    ef_gr_set(pw, 0, 0);
    if (PL0B_LW(pw)->punch_flag) {
        pw->routine_3 = 3;
        pl_char_set(pw, 2, 39);
    } else {
        pw->routine_3 = 6;
        pw->chr_dir ^= 1;
        pw->rate_x = -0x20000;
        pw->rate_gx = 0x2000;
        rate_x_dir(pw);
        pl_char_set(pw, 2, 40);
    }
}

static void pl0b_spe2(PLW *pw)
{
    if (pw->timer1) {
        if (pw->pl_sp_buff.on & KEY_PUNCH) {
            PL0B_LW(pw)->punch_flag = 1;
            pw->timer1--;
            pw->routine_3 = 4;
        } else if (pw->timer0 == 0) {
            if (PL0B_LW(pw)->punch_flag == 0 && (pw->pl_sp_buff.on & KEY_KICK)) {
                pw->routine_3 = 9;
                pw->rate_x = 0;
                pw->rate_gx = 0;
                pw->rate_y = 0;
                pw->rate_gy = -0x5000;
                CpSnd_pl_vo_Req(pw, 7);
                pl_char_set(pw, 0, 51);
            }
        } else {
            pw->timer0--;
        }
    }
    if (pw->rate_y < 0) {
        pw->rate_gy = -0x5000;
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pl0b_spe_land_set(pw);
    } else {
        pl_rate_add_x(pw);
    }
}

static void pl0b_spe3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* whether its attack meets a shot out */
inline static int pshl_vs_atck_ck(PLW *pw)
{
    HITW *ew;
    ATCK_TBL *atck;
    int head;

    if (pw->code_ptr->atck_hit) {
        atck = &pw->atck_tbl_ptr[pw->code_ptr->atck_hit];
        for (ew = Hitck_chain_top[0]; ew; ew = ew->work_next) {
            if (ew->in_screen && ew->muteki_flag == 0 && ew->be_flag == 1 && ew->routine_0 == 1) {
                head = ew->pat_tbl_ptr->head;
                if (head && hit_range_ck(pw, (PLW *)ew, atck, &ew->head_tbl_ptr[head]) == 1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* the punch: when it hits, or meets a shot, it bounces up */
static void pl0b_spe4(PLW *pw)
{
    pl_char_move(pw);
    if (pw->hit_flag == 0) {
        if (pshl_vs_atck_ck(pw) == 1) {
            pw->routine_3 = 8;
            pw->rate_y = 0x58000;
        }
    } else {
        pw->routine_3 = 8;
        pw->rate_y = 0x58000;
    }
    if (pw->rate_y < 0) {
        pw->rate_gy = -0x5000;
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pl0b_spe_land_set(pw);
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

static void pl0b_spe5(PLW *pw)
{
    pl_char_move(pw);
    if (pw->rate_y < 0) {
        pw->rate_gy = -0x5000;
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pl0b_spe_land_set(pw);
    } else {
        pl_rate_add_x(pw);
    }
}

/* it slides back till the slide turns */
static void pl0b_spe6(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add_x(pw);
        if (pw->rate_x * pw->rate_gx > 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 42);
        }
    }
}

static void pl0b_spe7(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->chr_dir = pw->pl_chr_dir;
        pl_to_normal(pw);
    }
}

/* the bounce after a punch: another punch follows while any are left */
static void pl0b_spe8(PLW *pw)
{
    pl_char_move(pw);
    if (pw->rate_y < 0) {
        pw->rate_gy = -0x5000;
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pl0b_spe_land_set(pw);
    } else {
        pl_rate_add_x(pw);
        if (pw->timer1) {
            pw->routine_3 = 2;
            pw->hit_flag = 0;
            pl_char_set(pw, 2, 46 - pw->timer1);
        }
    }
}

/* the stamp */
static void pl0b_spe9(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->timer0 = 5;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 17);
    }
}

static void pl0b_spea(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 <= 0) {
        pl_to_normal(pw);
    }
}

/* the guard cancel, kick */
static void pl0b_spf(PLW *pw)
{
    static void (*pl0b_spf_tbl[2])(PLW *) = { pl0b_spf0, pl0b_spf1 };

    pl0b_spf_tbl[pw->routine_3](pw);
}

static void pl0b_spf0(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 88);
}

static void pl0b_spf1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the throws: with nage_status 0 a leaping throw, else a hold that hits a few times before the throw */
void pl0b_nage(PLW *pw)
{
    static void (*pl0b_nage_tbl[8])(PLW *) = {
        pl0b_nage00, pl0b_nage01, pl0b_nage02, pl0b_nage03, pl0b_nage04, pl0b_nage05, pl0b_nage06, pl_suki_move,
    };
    static void (*pl0b_nage_tbl1[5])(PLW *) = { pl0b_nage10, pl0b_nage11, pl0b_nage12, pl0b_nage13, pl_suki_move };

    if (pw->nage_status == 0) {
        pl0b_nage_tbl1[pw->routine_3](pw);
    } else {
        pl0b_nage_tbl[pw->routine_3](pw);
    }
    catch_hosei1(pw);
}

static void pl0b_nage00(PLW *pw)
{
    pw->routine_3++;
    pw->timer = 180;
    pw->timer0 = 0;
    pw->timer1 = 0;
    pw->chr_dir = (pw->chr_dir + 1) & 1;
    pw->pl_chr_dir = (pw->pl_chr_dir + 1) & 1;
    PL0B_LW(pw)->unused4 = 0;
    pl_char_set(pw, 2, 2);
}

/* the hits (attack 3, then attack 2); it lets go when the opponent is out of vitality or has struggled free */
static void pl0b_nage01(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_furi_check(pw);
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 3);
        } else {
            catch_dm_calc3(pw, 2);
        }
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pw->jump_flag = 1;
            pl_char_set(pw, 2, 3);
            return;
        }
    }
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
}

static void pl0b_nage02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 4);
    } else {
        pl_char_move(pw);
    }
}

static void pl0b_nage03(PLW *pw)
{
    PLW *em;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        em = pw->vs_player;
        pw->routine_3++;
        pw->rate_x = pw->rate_gx = pw->rate_y = 0;
        pw->rate_gy = -0x6000;
        catch_out(pw, 1);
#ifndef TARGET_PS2
        Vib_req(pw->pl_id, 3);
#endif
        ef_phit_set(pw, 28, 70);
        if (em->pl_down_flag) {
            em->catch_dm_flag = 0;
        }
    }
}

static void pl0b_nage04(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 5);
    } else {
        pl_char_move(pw);
    }
}

static void pl0b_nage05(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl0b_nage06(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y < 0 && land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_to_normal(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        return;
    }
    pl_char_move(pw);
    pl_char_move(pw);
}

static void pl0b_nage10(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 6);
}

static void pl0b_nage11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->jump_flag = 1;
        ef_phit_set(pw, -72, 48);
        pw->rate_gx = 0;
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir == 0) {
            pw->rate_x = 0x36000;
        } else {
            pw->rate_x = -0x36000;
        }
        catch_out(pw, 5);
    }
}

static void pl0b_nage12(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->rate_y < 0 && pw->disp_pos.yy.w.h <= pw->land_pos + 80) {
        pw->routine_3++;
        pl_char_set(pw, 2, 7);
    }
}

static void pl0b_nage13(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 8);
    }
}
