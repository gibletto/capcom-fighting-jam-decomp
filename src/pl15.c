/* Pyron: his wins, entrance, normal and special moves and throws. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "check.h"
#include "eft.h"
#include "scroll.h"
#include "camera.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "pl15.h"
#include "pshl15.h"
#include "pls15.h"
#include "efct16.h"

static void pl15_win0(PLW *pw);
static void pl15_win1(PLW *pw);
static void pl15_win2(PLW *pw);
static void pl15_win3(PLW *pw);
static void pl15_win4(PLW *pw);
static void pl15_appear0(PLW *pw);
static void pl15_appear1(PLW *pw);
static void pl15_appear2(PLW *pw);
static void pl15_nml_p00(PLW *pw);
static void pl15_nml_p02(PLW *pw);
static void pl15_nml_k00(PLW *pw);
static void pl15_sit_p00(PLW *pw);
static void pl15_sit_k00(PLW *pw);
static void pl15_sit_k02(PLW *pw);
static void pl15_jatck00(PLW *pw);
static void pl15_jatck01(PLW *pw);
static int cmd_warp0_ck(PLW *pw);
static int cmd_warp1_ck(PLW *pw);
static int cmd_stardust_ck(PLW *pw);
static int cmd_piller_ck(PLW *pw);
static int cmd_sol_ck(PLW *pw);
static int cmd_air_sol_ck(PLW *pw);
static int cmd_orb_ck(PLW *pw);
static void pl15_sp0(PLW *pw);
static void pl15_sp00(PLW *pw);
static void pl15_sp01(PLW *pw);
static void pl15_sp02(PLW *pw);
static void pl15_sp1(PLW *pw);
static void pl15_sp10(PLW *pw);
static void pl15_sp11(PLW *pw);
static void pl15_sp12(PLW *pw);
static void pl15_sp13(PLW *pw);
static void pl15_sp2(PLW *pw);
static void pl15_sp20(PLW *pw);
static void pl15_sp21(PLW *pw);
static void pl15_sp22(PLW *pw);
static void pl15_sp23(PLW *pw);
static void pl15_sp4(PLW *pw);
static void pl15_sp40(PLW *pw);
static void pl15_sp41(PLW *pw);
static void pl15_sp42(PLW *pw);
static void pl15_sp43(PLW *pw);
static void pl15_sp44(PLW *pw);
static void pl15_sp45(PLW *pw);
static void pl15_sp46(PLW *pw);
static void pl15_sp47(PLW *pw);
static void pl15_sp48(PLW *pw);
static void pl15_sp49(PLW *pw);
static void pl15_sp4a(PLW *pw);
static void pl15_sp4b(PLW *pw);
static void pl15_sp4c(PLW *pw);
static void pl15_sp4d(PLW *pw);
static void pl15_sp4e(PLW *pw);
static void pl15_sp4f(PLW *pw);
static void pl15_sp5(PLW *pw);
static void pl15_sp50(PLW *pw);
static void pl15_sp51(PLW *pw);
static void pl15_sp52(PLW *pw);
static void pl15_sp53(PLW *pw);
static void pl15_sp6(PLW *pw);
static void pl15_sp60(PLW *pw);
static void pl15_sp61(PLW *pw);
static void pl15_sp62(PLW *pw);
static void pl15_sp63(PLW *pw);
static void pl15_sp7(PLW *pw);
static void pl15_sp70(PLW *pw);
static void pl15_sp71(PLW *pw);
static void pl15_sp72(PLW *pw);
static void pl15_sp73(PLW *pw);
static void pl15_sp74(PLW *pw);
static void pl15_sp75(PLW *pw);
static void pl15_sp76(PLW *pw);
static void pl15_sp8(PLW *pw);
static void pl15_sp80(PLW *pw);
static void pl15_sp81(PLW *pw);
static void pl15_sp82(PLW *pw);
static void pl15_sp83(PLW *pw);
static void pl15_spa(PLW *pw);
static void pl15_spa0(PLW *pw);
static void pl15_spa1(PLW *pw);
static void pl15_spa2(PLW *pw);
static void pl15_spc(PLW *pw);
static void pl15_spc0(PLW *pw);
static void pl15_spc1(PLW *pw);
static void pl15_spc2(PLW *pw);
static void pl15_spc3(PLW *pw);
static void pl15_nage0(PLW *pw);
static void pl15_nage1(PLW *pw);
static void pl15_nage2(PLW *pw);
static void pl15_jnage0(PLW *pw);
static void pl15_jnage1(PLW *pw);
static void pl15_lost0(PLW *pw);
static void pl15_lost1(PLW *pw);
static void pl15_lost2(PLW *pw);
static void pl15_lost3(PLW *pw);
static void pl15_lost4(PLW *pw);

void pl15_init(PLW *pw)
{
    efct15_set(pw);
}

void pl15_win(PLW *pw)
{
    static void (*pl15_win_tbl[5])(PLW *) = { pl15_win0, pl15_win1, pl15_win2, pl15_win3, pl15_win4 };

    pl15_win_tbl[pw->routine_3](pw);
}

static void pl15_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl15_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

/* The pose by the win's kind; the second one ends with a fall (win4). */
static void pl15_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 0, 1, 0, 1 };
#ifdef TARGET_PS2
    PLW *em = pw->vs_player;
#endif
    short win_no;

    pw->routine_3++;
    win_no = win_chr_tbl[pw->win_pause_no];
#ifdef TARGET_PS2
    if (em->pl_type == PL_PYRON) {
        win_no = 1;
    }
#endif
    pl_char_set(pw, 0, win_no + 44);
    if (win_no == 1) {
        pw->routine_3 = 4;
        pw->rate_x = 0;
        pw->rate_y = 0;
        pw->rate_gx = 0;
        pw->rate_gy = 0x3000;
        pw->timer0 = 24;
    }
}

static void pl15_win3(PLW *pw)
{
    score_wait_wait(pw);
}

static void pl15_win4(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3 = 3;
        pl_char_set(pw, 0, 46);
        cam_shake_set(0);
    } else {
        pl_rate_add_y(pw);
        pl_char_move(pw);
    }
}

void pl15_appear(PLW *pw)
{
    static void (*pl15_appear_tbl[3])(PLW *) = { pl15_appear0, pl15_appear1, pl15_appear2 };

    pl15_appear_tbl[pw->routine_3](pw);
}

/* It drops in from above; in a mirror match the second player waits half a second. */
static void pl15_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->jump_flag = 1;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->disp_pos.yy.w.h = 176;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = -0x6800;
    pl_char_set(pw, 0, 36);
}

static void pl15_appear1(PLW *pw)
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
        pw->timer0 = 40;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 0, 80);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_appear2(PLW *pw)
{
    if (--pw->timer0 <= 0) {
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

void pl15_atck(PLW *pw)
{
    static void (*pl15_np_tbl[3])(PLW *) = { pl15_nml_p00, pl_atck_move, pl15_nml_p02 };
    static void (*pl15_nk_tbl[2])(PLW *) = { pl15_nml_k00, pl_atck_move };
    static void (*pl15_sp_tbl[2])(PLW *) = { pl15_sit_p00, pl_atck_move };
    static void (*pl15_sk_tbl[3])(PLW *) = { pl15_sit_k00, pl_atck_move, pl15_sit_k02 };
    static void (*pl15_jatck_tbl[2])(PLW *) = { pl15_jatck00, pl15_jatck01 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl15_np_tbl[pw->routine_3](pw);
        } else {
            pl15_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl15_sp_tbl[pw->routine_3](pw);
        } else {
            pl15_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl15_jatck_tbl[pw->routine_3](pw);
    }
}

/* The standing punches; with the lever forward they step in. */
static void pl15_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 1;
            pw->routine_3++;
            pw->rate_x = 0x30000;
            pw->rate_gx = 0;
            rate_x_dir(pw);
            pl_rate_add_x(pw);
        } else {
            chr_no = 0;
        }
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 3;
            pw->routine_3++;
            pw->rate_x = 0x40000;
            pw->rate_gx = 0;
            rate_x_dir(pw);
            pl_rate_add_x(pw);
        } else {
            chr_no = 2;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 5;
            pw->routine_3++;
            pw->rate_x = 0x50000;
            pw->rate_gx = 0;
            rate_x_dir(pw);
            pl_rate_add_x(pw);
        } else {
            chr_no = 4;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl15_nml_p02(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_atck_move(pw);
}

/* The standing kicks: near or far by the distance. */
static void pl15_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 42) {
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

static void pl15_sit_p00(PLW *pw)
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

/* The heavy one moves it along by its animation (sit_k02). */
static void pl15_sit_k00(PLW *pw)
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

static void pl15_sit_k02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else if (pw->trans.chr01 != 0) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += pw->trans.chr01;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr01;
        }
    }
}

/* The attack from above (jatck_set): it dives forward, and bounces back off a block. */
static void pl15_jatck00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x40000;
        pw->rate_y = -0x38000;
        break;
    case 1:
        pw->rate_x = 0x40000;
        pw->rate_y = -0x38000;
        break;
    case 2:
        pw->rate_x = 0x40000;
        pw->rate_y = -0x38000;
        break;
    }
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
    }
    pw->rate_gx = 0;
    pw->rate_gy = 0;
    pl15_jatck01(pw);
}

static void pl15_jatck01(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else if (pw->hit_flag == -1) {
        pw->rate_x = -0x1C000;
        pw->rate_y = 0x40000;
        pw->rate_gx = 0x600;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        pl_to_ochi(pw);
        pl_char_set(pw, 3, 33);
        pw->sp_cancel_cnt = pw->cancel_cnt = 127;
    }
}

/* A kick with the lever down, high enough above the ground, is an attack from above. */
void pl15_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->atck_kind == 0 && (pw->atck_lever & KEY_DOWN) && pw->land_pos + 40 < pw->disp_pos.yy.w.h) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        pl_char_set(pw, 3, pw->atck_level + 30);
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

inline static int cmd_623p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    cw->pl_sw_flag = 1;
    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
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

inline static int cmd_super_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    cw->pl_sw_flag = 1;
    if (cmd_41236p_check(pw, cw) == 1 && cmd_PP_check(pw) == 1 && pw->pl_shl_cnt == 0 && super_ck(pw) == 1 &&
        super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_super_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    cw->pl_sw_flag = 1;
    if (cmd_41236k_check(pw, cw) == 1 && cmd_KK_check(pw) == 1 && pw->pl_shl_cnt == 0 && super_ck(pw) == 1 &&
        super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_63214p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    cw->pl_sw_flag = 1;
    if (cmd_63214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

inline static int cmd_taunt_ck(PLW *pw)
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

void pl15_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_623p_ck(pw)) {
            return;
        }
        if (cmd_piller_ck(pw)) {
            return;
        }
        if (cmd_super_p_ck(pw)) {
            return;
        }
        if (cmd_super_k_ck(pw)) {
            return;
        }
        if (cmd_63214p_ck(pw)) {
            return;
        }
        if (cmd_sol_ck(pw)) {
            return;
        }
        if (cmd_air_sol_ck(pw)) {
            return;
        }
        if (cmd_orb_ck(pw)) {
            return;
        }
        if (cmd_warp0_ck(pw)) {
            return;
        }
        if (cmd_warp1_ck(pw)) {
            return;
        }
        if (cmd_stardust_ck(pw)) {
            return;
        }
    }
    if (cmd_gc15_ck(pw)) {
        return;
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
}

/* the guard cancel: 623P while guarding */
int cmd_gc15_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[11];

    cw->pl_sw_flag = 1;
    if (pw->gc_atck_flag == 1 && cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 11;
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

/* Whether the computer may use special move pl_sp_kind now; the warps take a random strength and direction. */
int em15_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_sp_kind) {
    case 6:
        if (pw->jump_flag && pw->pl_shl_cnt == 0) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 0:
        if (pw->jump_flag && pw->land_pos + 56 <= pw->disp_pos.yy.w.h) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 5:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 4:
        pw->pl_atck_flag = 0;
    case 1:
    case 11:
        if (pw->jump_flag == 0) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 2:
    case 3:
        pw->pl_atck_flag = 0;
        if (Rnd() & 1) {
            pw->pl_sp_kind = 2;
        } else {
            pw->pl_sp_kind = 3;
        }
        pw->atck_level = Rnd() % 3;
        return 1;
    case 10:
        pw->pl_atck_flag = 0;
        return 1;
    case 7:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 8:
    case 9:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 12:
        return em_super_ck(pw);
    }
    return 0;
}

/* 421P, on the ground or in the air */
static int cmd_warp0_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    cw->pl_sw_flag = 1;
    if (cmd_421p_check(pw, cw) == 1) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 2;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 0;
                pl_sp_punch(pw, cw);
                return 1;
            }
        } else if (pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 2;
            pw->chr_dir = pw->pl_chr_dir;
            pw->pl_atck_flag = 0;
            pl_sp_punch(pw, cw);
            return 1;
        }
    }
    return 0;
}

/* 421K, on the ground or in the air */
static int cmd_warp1_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    cw->pl_sw_flag = 1;
    if (cmd_421k_check(pw, cw) == 1) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 3;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 0;
                pl_sp_kick(pw, cw);
                return 1;
            }
        } else if (pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 3;
            pw->chr_dir = pw->pl_chr_dir;
            pw->pl_atck_flag = 0;
            pl_sp_kick(pw, cw);
            return 1;
        }
    }
    return 0;
}

/* up with a kick, on a downed opponent */
static int cmd_stardust_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    cw->pl_sw_flag = 1;
    if ((pw->pl_sw_buff.new & KEY_UP) && (pw->pl_sw_buff.on & KEY_KICK) && d_atck_ok_ck(pw) == 1) {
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

/* the super combo 623KK, on the ground or in the air */
static int cmd_piller_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[12];

    cw->pl_sw_flag = 1;
    if (cmd_623k_check(pw, cw) == 1 && cmd_KK_check(pw) == 1 && super_ck(pw) == 1) {
        if (pw->jump_flag == 0) {
            if (super_ok_ck(pw) == 1) {
                pl_super_set(pw);
                pw->pl_sp_kind = 12;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 1;
                combo_kick(pw, cw);
                return 1;
            }
        } else if (super_ok_ck2(pw) == 1) {
            pl_super_set(pw);
            pw->pl_sp_kind = 12;
            pw->chr_dir = pw->pl_chr_dir;
            pw->pl_atck_flag = 1;
            combo_kick(pw, cw);
            return 1;
        }
    }
    return 0;
}

/* 236P, when no shot of its is out */
static int cmd_sol_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    cw->pl_sw_flag = 1;
    if (cmd_236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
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

/* the same in the air */
static int cmd_air_sol_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    cw->pl_sw_flag = 1;
    if (cmd_896p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pw->jump_flag && pl_sp_ok_ck2(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 6;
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

/* 214K in the air, high enough */
static int cmd_orb_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    cw->pl_sw_flag = 1;
    if (cmd_214k_check(pw, cw) == 1 && pw->jump_flag && pw->land_pos + 56 <= pw->disp_pos.yy.w.h &&
        pl_sp_ok_ck2(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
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

void em15_special(PLW *pw)
{
    pl15_special(pw);
}

/* inlined into em15_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl15_special(PLW *pw)
{
    static void (*pl15_sp_tbl[13])(PLW *) = {
        pl15_sp0, pl15_sp1, pl15_sp2, pl15_sp2, pl15_sp4, pl15_sp5, pl15_sp6,
        pl15_sp7, pl15_sp8, pl15_sp8, pl15_spa, pl15_sp1, pl15_spc,
    };

    pl15_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* 214K in the air: a dash through the air by strength */
static void pl15_sp0(PLW *pw)
{
    static void (*pl15_sp0_tbl[4])(PLW *) = { pl15_sp00, pl15_sp01, pl15_sp02, pl_suki_move };

    pl15_sp0_tbl[pw->routine_3](pw);
}

static void pl15_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 0, 54, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 2);
}

static void pl15_sp01(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = -0x1800;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x60000;
            break;
        case 1:
            pw->rate_x = 0x80000;
            break;
        case 2:
            pw->rate_x = 0xA0000;
            break;
        case 3:
            pw->rate_x = 0x80000;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
    pl_char_move(pw);
}

static void pl15_sp02(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 3;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, 6);
    } else {
        pl_char_move(pw);
    }
}

/* 623P (and its guard cancel): a dash along the ground by strength */
static void pl15_sp1(PLW *pw)
{
    static void (*pl15_sp1_tbl[4])(PLW *) = { pl15_sp10, pl15_sp11, pl15_sp12, pl15_sp13 };

    pl15_sp1_tbl[pw->routine_3](pw);
}

static void pl15_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 6, 79, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 7);
}

static void pl15_sp11(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_gx = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0xB0000;
            pw->timer0 = 6;
            break;
        case 1:
            pw->rate_x = 0xB0000;
            pw->timer0 = 12;
            break;
        case 2:
            pw->rate_x = 0xB0000;
            pw->timer0 = 22;
            break;
        case 3:
            pw->rate_x = 0xD0000;
            pw->timer0 = 28;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

static void pl15_sp12(PLW *pw)
{
    pl_rate_add_x(pw);
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
        pl_char_set(pw, 2, pw->atck_level + 11);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_sp13(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

/* 421P and 421K: it vanishes and comes back at the left, the middle or the right of the view by strength, in the
   air for the punch; at the top strength, the player picks the place by the button pressed */
static void pl15_sp2(PLW *pw)
{
    static void (*pl15_sp2_tbl[4])(PLW *) = { pl15_sp20, pl15_sp21, pl15_sp22, pl15_sp23 };

    pl15_sp2_tbl[pw->routine_3](pw);
}

static void pl15_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 0, 53, 0);
    }
    pl_char_set(pw, 2, 23);
    pw->muteki_flag = 0;
}

static void pl15_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 12;
        pw->in_screen = 0;
    }
}

static void pl15_sp22(PLW *pw)
{
    if (--pw->timer0 > 0) {
        return;
    }
    pw->routine_3++;
    pw->in_screen = 1;
    switch (pw->atck_level) {
    case 0:
        pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 128;
        break;
    case 1:
        pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
        break;
    case 2:
        pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 128;
        break;
    case 3:
        if (pw->pl_enemy_flag) {
            switch (Rnd() & 3) {
            case 0:
                pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 128;
                break;
            case 1:
            default:
                pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
                break;
            case 2:
                pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 128;
                break;
            }
        } else {
            pls15_set(pw, 0);
            if (pw->pl_sw_buff.new & (KEY_HP | KEY_HK)) {
                pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 128;
            } else if (pw->pl_sw_buff.new & (KEY_MP | KEY_MK)) {
                pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
            } else {
                pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 128;
            }
        }
        break;
    }
    if (pw->pl_sp_kind == 2) {
        pw->jump_flag = 1;
        pw->disp_pos.yy.w.h = 128;
    } else {
        pw->jump_flag = 0;
        land_pos_set(pw);
    }
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 2, 24);
}

/* the punch's comes back in the air, and falls */
static void pl15_sp23(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->pl_sp_kind == 2) {
            pw->rate_x = 0;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x7000;
            pl_to_ochi(pw);
            pw->ori_cancel_disable = 0;
            pw->routine_3 = 1;
        } else {
            pl_to_normal(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

/* 63214P: a throw; it grabs, leaps up and slams the opponent down. At the top strength it slams them down twice
   more first, bouncing back once off a wall. */
static void pl15_sp4(PLW *pw)
{
    static void (*pl15_sp4_tbl[16])(PLW *) = {
        pl15_sp40, pl15_sp41, pl15_sp42, pl15_sp43, pl15_sp44, pl15_sp45, pl15_sp46, pl15_sp47,
        pl15_sp48, pl15_sp49, pl15_sp4a, pl15_sp4b, pl15_sp4c, pl15_sp4d, pl15_sp4e, pl15_sp4f,
    };

    pl15_sp4_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl15_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -65, 58, 0);
    }
    pl_char_set(pw, 0, 54);
}

static void pl15_sp41(PLW *pw)
{
    if (pw->trans.chr01) {
        if (catch_check(pw, pw->atck_level != 3 ? 41 : 42) == 1) {
            pw->routine_3 = 3;
            ok_catch(pw);
            pw->jump_flag = 1;
            pl_char_move(pw);
            pl_catch_sd(pw);
            if (pw->atck_level != 3) {
                super_add(pw, 8);
            }
        } else {
            pw->routine_3++;
            pl_char_set(pw, 0, 56);
        }
    }
    pl_char_move(pw);
}

static void pl15_sp42(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_sp43(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->atck_level == 3) {
            pw->routine_3 = 8;
        } else {
            pw->routine_3++;
        }
        pl_char_set(pw, 2, 25);
    }
    pl_char_move(pw);
}

static void pl15_sp44(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = -0x18000;
        pw->rate_gx = 0;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0x3800;
        pw->disp_pos.yy.w.h -= 8;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

static void pl15_sp45(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_x = -0x10000;
        pw->rate_gy = -0x1E000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
    pl_char_move(pw);
}

/* the slam: it lets go and bounces back */
static void pl15_sp46(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        catch_out(pw, 41);
        em->disp_pos.yy.w.h = em->land_pos;
        em->hs_timer = pw->hs_timer = 12;
        pw->rate_x = -0x1C000;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x5800;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
            pw->disp_pos.xx.w.h -= 64;
        } else {
            pw->disp_pos.xx.w.h += 64;
        }
        pl_char_set(pw, 2, 26);
    }
    pl_char_move(pw);
}

static void pl15_sp47(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_sp48(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->timer0 = 0;
        pw->rate_x = -0x40000;
        pw->rate_gx = 0;
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x3800;
        pw->disp_pos.yy.w.h -= 8;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

static void pl15_sp49(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_x = -0x30000;
        pw->rate_gy = -0x18000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
    pl_char_move(pw);
}

/* The first time it meets a wall (timer0 0), it turns back and rises a little. */
inline static void wall_bounce(PLW *pw)
{
    if (pw->timer0 == 0 && pw->pl_kabe_flag) {
        pw->rate_x = -pw->rate_x;
        pw->rate_y += 0x10000;
        pw->timer0 = 1;
    }
}

static void pl15_sp4a(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        catch_dm_calc(pw, 42);
        pw->rate_x = -0x40000;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x3800;
        pw->disp_pos.yy.w.h -= 8;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
            pw->rate_x = -pw->rate_x;
        }
        if (pw->timer0) {
            pw->rate_gx = -pw->rate_gx;
            pw->rate_x = -pw->rate_x;
        }
        em->hs_timer = pw->hs_timer = 8;
    }
    pl_char_move(pw);
    wall_bounce(pw);
}

static void pl15_sp4b(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_x = -0x30000;
        pw->rate_gy = -0x18000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        if (pw->timer0) {
            pw->rate_x = -pw->rate_x;
        }
    }
    pl_char_move(pw);
    wall_bounce(pw);
}

static void pl15_sp4c(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        catch_dm_calc(pw, 42);
        pw->rate_x = -0x40000;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0x3800;
        pw->disp_pos.yy.w.h -= 8;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        if (pw->timer0) {
            pw->rate_x = -pw->rate_x;
        }
        em->hs_timer = pw->hs_timer = 8;
    }
    pl_char_move(pw);
    wall_bounce(pw);
}

static void pl15_sp4d(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_x = -0x30000;
        pw->rate_gy = -0x18000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        if (pw->timer0) {
            pw->rate_x = -pw->rate_x;
        }
    }
    pl_char_move(pw);
    wall_bounce(pw);
}

static void pl15_sp4e(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        catch_out(pw, 43);
        em->disp_pos.yy.w.h = em->land_pos;
        em->hs_timer = pw->hs_timer = 12;
        pw->rate_x = -0x1C000;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x5800;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
            pw->disp_pos.xx.w.h -= 64;
        } else {
            pw->disp_pos.xx.w.h += 64;
        }
        pl_char_set(pw, 2, 26);
    }
    pl_char_move(pw);
    wall_bounce(pw);
}

static void pl15_sp4f(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* 236P: a shell along the ground */
static void pl15_sp5(PLW *pw)
{
    static void (*pl15_sp5_tbl[4])(PLW *) = { pl15_sp50, pl15_sp51, pl15_sp52, pl15_sp53 };

    pl15_sp5_tbl[pw->routine_3](pw);
}

static void pl15_sp50(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -7, 80, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 15);
}

/* it fires the shell and slides back from it */
static void pl15_sp51(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pshl15_set(pw, 0)) {
            pw->pl_shl_cnt++;
        }
        pw->rate_gx = -0x8000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x60000;
            break;
        case 1:
            pw->rate_x = 0x70000;
            break;
        case 2:
            pw->rate_x = 0x80000;
            break;
        case 3:
            pw->rate_x = 0x80000;
            break;
        }
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

static void pl15_sp52(PLW *pw)
{
    int xxx;

    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
    pl_rate_add_x(pw);
    xxx = pw->rate_x;
    if (pw->chr_dir) {
        xxx = -xxx;
    }
    if (xxx <= 0) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = 0;
    }
    pl_char_move(pw);
}

static void pl15_sp53(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* 236P in the air: a shell fired down at a slant; it then hops back and falls */
static void pl15_sp6(PLW *pw)
{
    static void (*pl15_sp6_tbl[4])(PLW *) = { pl15_sp60, pl15_sp61, pl15_sp62, pl15_sp63 };

    pl15_sp6_tbl[pw->routine_3](pw);
}

static void pl15_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x >>= 3;
    pw->rate_gx >>= 3;
    pw->rate_y >>= 3;
    pw->rate_gy >>= 3;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -56, 61, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 19);
}

static void pl15_sp61(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pshl15_set(pw, 1)) {
            pw->pl_shl_cnt++;
        }
    }
    pl_char_move(pw);
}

static void pl15_sp62(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0x30000;
    pw->rate_y = 0x48000;
    pw->rate_gy = -0x5000;
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
    }
    pl_char_move(pw);
}

static void pl15_sp63(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* up and kick: it jumps over the opponent and stamps down on them, more times at the top strength, then goes back to
   where it started */
static void pl15_sp7(PLW *pw)
{
    static void (*pl15_sp7_tbl[7])(PLW *) = {
        pl15_sp70, pl15_sp71, pl15_sp72, pl15_sp73, pl15_sp74, pl15_sp75, pl15_sp76,
    };

    pl15_sp7_tbl[pw->routine_3](pw);
}

static void pl15_sp70(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    pw->scr_stop_req = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 0, 53, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, 34);
}

/* it appears above the opponent; rate_x keeps where it started */
static void pl15_sp71(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = pw->disp_pos.xx.w.h;
        pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        pw->disp_pos.yy.w.h = pw->land_pos + 48;
        pw->rate_y = pw->rate_gy = 0;
        pl_char_set(pw, 2, 35);
    } else {
        pl_char_move(pw);
    }
}

/* timer0 is how many more stamps follow the first */
static void pl15_sp72(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->rate_gy = -0x8000;
        if (pw->atck_level != 3) {
            pw->timer0 = 1;
            pl_char_set(pw, 2, 32);
        } else {
            pw->timer0 = 4;
            pl_char_set(pw, 2, 33);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl15_sp73(PLW *pw)
{
    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (pw->hit_flag) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pw->disp_pos.yy.w.h = pw->land_pos + 8;
        pw->rate_y = pw->rate_gy = 0;
    } else if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 6;
        pw->scr_stop_req = 0;
        pw->no_hit_flag = 1;
    }
}

static void pl15_sp74(PLW *pw)
{
    pl_char_move(pw);
    if (pw->hit_flag) {
        pw->hit_flag = 0;
        pw->trans.chr_cnt = 1;
        if (--pw->timer0 < 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 35);
        }
    } else if (pw->atck_level == 3) {
        pw->disp_pos.yy.w.h -= 1;
    } else {
        pw->disp_pos.yy.w.h -= 2;
    }
}

static void pl15_sp75(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->disp_pos.xx.w.h = pw->rate_x;
        land_pos_set(pw);
        pl_char_set(pw, 2, 34);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_sp76(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->scr_stop_req = 0;
        pw->no_hit_flag = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the supers, 41236PP and 41236KK: a shower of stars in front of it. A press of the move's buttons as a wait ends
   adds stars and waits again, up to three times. */
static void pl15_sp8(PLW *pw)
{
    static void (*pl15_sp8_tbl[4])(PLW *) = { pl15_sp80, pl15_sp81, pl15_sp82, pl15_sp83 };

    pw->routine_2 = 8;
    pl15_sp8_tbl[pw->routine_3](pw);
}

static void pl15_sp80(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    PL15_LW(pw)->wait = 8;
    PL15_LW(pw)->add_cnt = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 27);
    ef_vesex_set(pw, -7, 87, 1);
}

static void pl15_sp81(PLW *pw)
{
    HITW *wp;
    short add_pos;

    pl_char_move(pw);
    if (PL15_LW(pw)->wait) {
        PL15_LW(pw)->wait--;
        return;
    }
    if (pw->pl_enemy_flag) {
        if (Rnd() & 1) {
            PL15_LW(pw)->wait = 10;
            PL15_LW(pw)->add_cnt++;
            if (PL15_LW(pw)->add_cnt != 3) {
                return;
            }
            /* what both branches did is compiled out, leaving only the test */
            if (pw->pl_sp_kind == 8) {
            } else {
            }
        }
    } else if (pw->pl_sp_kind == 8 ? (unsigned short)(pw->pl_sp_buff.new & KEY_PUNCH)
                                   : (unsigned short)(pw->pl_sp_buff.new & KEY_KICK)) {
        PL15_LW(pw)->wait = 20;
        PL15_LW(pw)->add_cnt++;
        if (PL15_LW(pw)->add_cnt != 3) {
            return;
        }
    }
    pw->routine_3++;
    add_pos = pw->pl_sp_kind == 8 ? 0 : 96;
    switch (PL15_LW(pw)->add_cnt) {
    case 0:
        PL15_LW(pw)->wait = 20;
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 8;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 144) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 144) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(96.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 16;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 192) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 192) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h;
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 24;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 256) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 256) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(80.0f * pw->scale.y);
        }
        break;
    case 1:
        PL15_LW(pw)->wait = 32;
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 8;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 128) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 128) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(88.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 16;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 168) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 168) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(24.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 24;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 196) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 196) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(60.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 32;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 224) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 224) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(20.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 40;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 264) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 264) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(80.0f * pw->scale.y);
        }
        break;
    case 2:
        PL15_LW(pw)->wait = 44;
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 8;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 144) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 144) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(120.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 16;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 244) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 244) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(4.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 24;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 176) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 176) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(62.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 32;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 216) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 216) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(66.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 40;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 196) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 196) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(64.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 48;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 152) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 152) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h;
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 56;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 236) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 236) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(124.0f * pw->scale.y);
        }
        break;
    case 3:
    default:
        PL15_LW(pw)->wait = 44;
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 8;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 80) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 80) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(60.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 16;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 128) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 128) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(76.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 24;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 185) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 185) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(68.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 32;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 224) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 224) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(80.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 40;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 260) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 260) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(52.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 48;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 308) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 308) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(68.0f * pw->scale.y);
        }
        if ((wp = pshl15_set(pw, 3)) != 0) {
            pw->pl_shl_cnt++;
            wp->timer0 = 56;
            if (pw->chr_dir == 0) {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)((add_pos + 292) * pw->scale.x);
            } else {
                wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)((add_pos + 292) * pw->scale.x);
            }
            wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(112.0f * pw->scale.y);
        }
        break;
    }
    pl_char_set(pw, 2, 36);
}

static void pl15_sp82(PLW *pw)
{
    if (--PL15_LW(pw)->wait <= 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 37);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_sp83(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the taunt: a hop on the spot */
static void pl15_spa(PLW *pw)
{
    static void (*pl15_spa_tbl[4])(PLW *) = { pl15_spa0, pl15_spa1, pl15_spa2, pl_suki_move };

    pl15_spa_tbl[pw->routine_3](pw);
}

static void pl15_spa0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pw->jump_flag = 0;
    pw->timer0 = 1;
    pl_char_set(pw, 2, 38);
}

static void pl15_spa1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
    }
}

static void pl15_spa2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0 && --pw->timer0 < 0) {
        pw->routine_3++;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pl_char_set(pw, 0, 17);
    }
}

/* the super 623KK: it rises out of the view and falls back down */
static void pl15_spc(PLW *pw)
{
    static void (*pl15_spc_tbl[4])(PLW *) = { pl15_spc0, pl15_spc1, pl15_spc2, pl15_spc3 };

    pw->routine_2 = 8;
    pl15_spc_tbl[pw->routine_3](pw);
}

static void pl15_spc0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->jump_flag = 1;
    pw->timer0 = 64;
    combo_calc(pw);
    pl_char_set(pw, 2, 28);
    ef_vesex_set(pw, -7, 87, 1);
}

static void pl15_spc1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        land_pos_set(pw);
        pl_char_set(pw, 2, 31);
    }
}

/* out of the view; the player falls back as from a jump, the computer lands in a pose */
static void pl15_spc2(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->disp_pos.yy.w.h += 176;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = -0x7000;
        pw->pl_color_chg = 0;
        if (pw->pl_enemy_flag == 0) {
            pl_to_ochi(pw);
            pw->routine_3 = 1;
        } else {
            pw->routine_3++;
            pl_char_set(pw, 0, 51);
        }
    }
    pl_char_move(pw);
}

static void pl15_spc3(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pl_to_sit(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl15_nage(PLW *pw)
{
    static void (*pl15_nage_tbl[3])(PLW *) = { pl15_nage0, pl15_nage1, pl15_nage2 };
    static void (*pl15_jnage_tbl[2])(PLW *) = { pl15_jnage0, pl15_jnage1 };

    if (pw->atck_status == 0) {
        pl15_nage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    } else {
        pl15_jnage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    }
}

static void pl15_nage0(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 0);
}

static void pl15_nage1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 39);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl15_jnage0(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 40);
    }
    pl_char_move(pw);
}

static void pl15_jnage1(PLW *pw)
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

void pl15_dash(PLW *pw)
{
    static void (*pl15_dash_tbl[3])(PLW *) = { pl15_dash0, pl15_dash1, pl15_dash2 };

    pl15_dash_tbl[pw->routine_3](pw);
}

void pl15_dash0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->timer0 = 20;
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

/* The dash runs for timer0 frames. A normal attack can be made out of it, standing or crouching, and the lever
   pulled against it stops it. */
void pl15_dash1(PLW *pw)
{
    int chr_no;

    pl_rate_add_x(pw);
    if (pl_atck_ck(pw) == 1) {
        pw->routine_3++;
        pw->cancel_cnt = 0;
        pw->sp_cancel_cnt = 0;
        pw->hit_flag = 0;
        pw->shl_hit_flag = 0;
        pw->pl_atck_flag = 1;
        pw->sit_grd_req = 0;
        pw->atemi_disable = 0;
        pw->no_catch_cnt = 0;
        pw->no_hit_flag = 0;
        pw->draw_type = 0;
        pw->argb.a = 1.0f;
        pl_atck_sub(pw);
        if (pl_sit_ck(pw) == 0) {
            pw->pl_stand_flag = 0;
            pw->atck_status = 0;
        } else {
            pw->pl_stand_flag = 1;
            pw->atck_status = 1;
        }
        if (pw->atck_status == 0) {
            pw->pl_stand_flag = 0;
            if (pw->atck_kind == 0) {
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
            } else {
                switch (pw->atck_level) {
                case 0:
                    chr_no = 6;
                    break;
                case 1:
                    chr_no = 8;
                    break;
                case 2:
                    chr_no = 10;
                    break;
                }
            }
        } else {
            pw->pl_stand_flag = 1;
            if (pw->atck_kind == 0) {
                switch (pw->atck_level) {
                case 0:
                    chr_no = 12;
                    break;
                case 1:
                    chr_no = 13;
                    break;
                case 2:
                    chr_no = 14;
                    break;
                }
            } else {
                switch (pw->atck_level) {
                case 0:
                    chr_no = 15;
                    break;
                case 1:
                    chr_no = 16;
                    break;
                case 2:
                    chr_no = 17;
                    break;
                }
            }
        }
        pl_atck_nml(pw, chr_no);
    } else if (pw->timer0 == 0) {
        pl_rune_sd(pw);
        pl_to_normal(pw);
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 34);
        } else {
            pl_char_set(pw, 0, 35);
        }
    } else {
        pw->timer0--;
        if (pw->dir == 1) {
            if (pw->pl_sp_buff.new & KEY_BACK) {
                pl_rune_sd(pw);
                pl_to_normal(pw);
                pl_char_set(pw, 0, 34);
            }
        } else if (pw->pl_sp_buff.new & KEY_FORWARD) {
            pl_rune_sd(pw);
            pl_to_normal(pw);
            pl_char_set(pw, 0, 35);
        }
        pl_char_move(pw);
    }
}

void pl15_dash2(PLW *pw)
{
    pl_rate_add_x(pw);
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

void pl15_lost(PLW *pw)
{
    static void (*pl15_lost_tbl[5])(PLW *) = { pl15_lost0, pl15_lost1, pl15_lost2, pl15_lost3, pl15_lost4 };

    pl15_lost_tbl[pw->routine_3](pw);
}

static void pl15_lost0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_move4_gauge_sub(pw);
    pl_char_set(pw, 0, 0);
}

static void pl15_lost1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl15_lost2(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_gy = 0;
    pw->rate_y = 0x1C000;
    pw->timer0 = 127;
    if (pw->win_flag == 2) {
        pl_char_set(pw, 0, 43);
        pls15_set(pw, 1);
    } else {
        pw->routine_3 = 4;
        pl_char_set(pw, 0, 42);
    }
}

static void pl15_lost3(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->rate_y = 0;
        pw->rate_gy = 0;
    }
    pl_rate_add_y(pw);
    pl_char_move(pw);
}

static void pl15_lost4(PLW *pw)
{
    score_wait_wait(pw);
}
