/* M. Bison: his win poses and entrance, normal attacks, command checks, special moves and supers, and his
   throws. Each move is a run of steps picked by routine_3 from a table. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "camera.h"
#include "plsub0.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "scroll.h"
#include "eft.h"
#include "check.h"
#include "set.h"
#include "pls0a.h"
#include "pshl0a.h"
#include "efct0a.h"
#include "pl0a.h"

static void pl0a_win0(PLW *pw);
static void pl0a_win1(PLW *pw);
static void pl0a_win2(PLW *pw);
static void pl0a_win3(PLW *pw);
static void pl0a_app_int(PLW *pw);
static void pl0a_app_mov(PLW *pw);
static void ty00_app00(PLW *pw);
static void ty00_app01(PLW *pw);
static void ty00_app02(PLW *pw);
static void ty00_app03(PLW *pw);
static void pl0a_nml_p00(PLW *pw);
static void pl0a_nml_k00(PLW *pw);
static void pl0a_sit_p00(PLW *pw);
static void pl0a_sit_k00(PLW *pw);
static void pl0a_sit_k02(PLW *pw);
static void pl0a_sit_k03(PLW *pw);
static void pl0a_jatck00(PLW *pw);
static void pl0a_jatck01(PLW *pw);
static void pl0a_sp00(PLW *pw);
static void pl0a_sp000(PLW *pw);
static void pl0a_sp001(PLW *pw);
static void pl0a_sp002(PLW *pw);
static void pl0a_sp02(PLW *pw);
static void pl0a_sp020(PLW *pw);
static void pl0a_sp03(PLW *pw);
static void pl0a_sp030(PLW *pw);
static void pl0a_sp031(PLW *pw);
static void pl0a_sp032(PLW *pw);
static void pl0a_sp033(PLW *pw);
static void pl0a_sp034(PLW *pw);
static void pl0a_sp035(PLW *pw);
static void pl0a_sp05(PLW *pw);
static void pl0a_sp050(PLW *pw);
static void pl0a_sp051(PLW *pw);
static void pl0a_sp052(PLW *pw);
static void pl0a_sp053(PLW *pw);
static void pl0a_sp06(PLW *pw);
static void pl0a_sp060(PLW *pw);
static void pl0a_sp061(PLW *pw);
static void pl0a_sp062(PLW *pw);
static void pl0a_sp063(PLW *pw);
static void pl0a_sp064(PLW *pw);
static void pl0a_sp065(PLW *pw);
static void pl0a_sp066(PLW *pw);
static void pl0a_sp067(PLW *pw);
static void pl0a_sp068(PLW *pw);
static void pl0a_sp069(PLW *pw);
static void pl0a_sp07(PLW *pw);
static void pl0a_sp070(PLW *pw);
static void pl0a_sp071(PLW *pw);
static void pl0a_sp072(PLW *pw);
static void pl0a_sp073(PLW *pw);
static void pl0a_sp08(PLW *pw);
static void pl0a_sp080(PLW *pw);
static void pl0a_sp081(PLW *pw);
static void pl0a_sp082(PLW *pw);
static void pl0a_sp083(PLW *pw);
static void pl0a_sp084(PLW *pw);
static void pl0a_sp085(PLW *pw);
static void pl0a_sp086(PLW *pw);
static void pl0a_sp09(PLW *pw);
static void pl0a_sp090(PLW *pw);
static void pl0a_sp091(PLW *pw);
static void pl0a_sp0a(PLW *pw);
static void pl0a_sp0a0(PLW *pw);
static void pl0a_sp0a1(PLW *pw);
static void pl0a_sp0a2(PLW *pw);
static void pl0a_sp0a3(PLW *pw);
static void pl0a_sp0b(PLW *pw);
static void pl0a_sp0b0(PLW *pw);
static void pl0a_sp0b1(PLW *pw);
static void pl0a_sp0b2(PLW *pw);
static void pl0a_sp0b3(PLW *pw);
static void pl0a_sp0b4(PLW *pw);
static void pl0a_sp0b5(PLW *pw);
static void pl0a_sp0b6(PLW *pw);
static void pl0a_sp0b7(PLW *pw);
static void pl0a_sp0b9(PLW *pw);
static void pl0a_sp0c(PLW *pw);
static void pl0a_sp0c0(PLW *pw);
static void pl0a_sp0c1(PLW *pw);
static void pl0a_sp0c2(PLW *pw);
static void pl0a_sp0c3(PLW *pw);
static void pl0a_sp0e(PLW *pw);
static void pl0a_sp0e0(PLW *pw);
static void pl0a_sp0e1(PLW *pw);
static void pl0a_sp0e2(PLW *pw);
static void pl0a_sp0e3(PLW *pw);
static void pl0a_sp0e4(PLW *pw);
static void pl0a_sp0e5(PLW *pw);
static void pl0a_nage_int(PLW *pw);
static void pl0a_nage_mov(PLW *pw);
static void nage_dead(PLW *pw);
static void dead_mv00(PLW *pw);
static void nage_death(PLW *pw);
static void death_mv00(PLW *pw);

void pl0a_init(PLW *pw)
{
    efct0a_set(pw);
}

void pl0a_win(PLW *pw)
{
    static void (*pl0a_win_tbl[4])(PLW *) = {
        pl0a_win0,
        pl0a_win1,
        pl0a_win2,
        pl0a_win3,
    };

    pl0a_win_tbl[pw->routine_3](pw);
}

static void pl0a_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl0a_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
    pl_at_mv_x(pw);
}

static void pl0a_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 0, 1, 2 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
    pl_at_mv_x(pw);
}

static void pl0a_win3(PLW *pw)
{
    score_wait_wait(pw);
    pl_at_mv_x(pw);
}

void pl0a_appear(PLW *pw)
{
    static void (*pl0a_appear_tbl[2])(PLW *) = {
        pl0a_app_int,
        pl0a_app_mov,
    };

    pl0a_appear_tbl[pw->routine_3](pw);
}

static void pl0a_app_int(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    PL0A_LW(pw)->move_step = 0;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->type = 0;
    pl0a_app_mov(pw);
}

#pragma auto_inline on
static void pl0a_app_mov(PLW *pw)
{
    static void (*type00_app_tbl[4])(PLW *) = {
        ty00_app00,
        ty00_app01,
        ty00_app02,
        ty00_app03,
    };

    type00_app_tbl[PL0A_LW(pw)->move_step](pw);
}

#pragma auto_inline reset

static void ty00_app00(PLW *pw)
{
    PL0A_LW(pw)->move_step++;
    pl_char_set(pw, 0, 36);
}

/* after a wait of timer frames, one of his two lines: the button held picks it, or else at random */
static void ty00_app01(PLW *pw)
{
    short rnd_no;

    pl_char_move(pw);
    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    PL0A_LW(pw)->move_step++;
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
        pw->timer0 = 84;
        break;
    case 1:
    case 3:
    case 5:
        pl_speech(pw, 1);
        pw->timer0 = 138;
        break;
    }
}

static void ty00_app02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->timer0-- == 0) {
        PL0A_LW(pw)->move_step++;
        pl_char_set(pw, 0, 84);
    }
}

/* his cape thrown off */
static void ty00_app03(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 &= ~1;
        pls0a_set(pw, 1, 0);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

void pl0a_atck(PLW *pw)
{
    static void (*pl0a_np_tbl[2])(PLW *) = {
        pl0a_nml_p00,
        pl_atck_move,
    };
    static void (*pl0a_nk_tbl[2])(PLW *) = {
        pl0a_nml_k00,
        pl_atck_move,
    };
    static void (*pl0a_sp_tbl[2])(PLW *) = {
        pl0a_sit_p00,
        pl_atck_move,
    };
    static void (*pl0a_sk_tbl[5])(PLW *) = {
        pl0a_sit_k00,
        pl_atck_move,
        pl0a_sit_k02,
        pl0a_sit_k03,
        pl_atck_move,
    };
    static void (*pl0a_jatck_tbl[2])(PLW *) = {
        pl0a_jatck00,
        pl0a_jatck01,
    };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl0a_np_tbl[pw->routine_3](pw);
        } else {
            pl0a_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl0a_sp_tbl[pw->routine_3](pw);
        } else {
            pl0a_sk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 2) {
        pl0a_jatck_tbl[pw->routine_3](pw);
    }
}

static void pl0a_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 40) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->em_target_dist < 48) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->em_target_dist < 56) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl0a_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 50) {
            chr_no = 6;
        } else {
            chr_no = 7;
        }
        break;
    case 1:
        if (pw->em_target_dist < 50) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->em_target_dist < 50) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl0a_sit_p00(PLW *pw)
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

/* the heavy crouching kick slides */
static void pl0a_sit_k00(PLW *pw)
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

static void pl0a_sit_k02(PLW *pw)
{
    pl_atck_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = -0xE0000;
        pw->rate_gx = 0x8000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl0a_sit_k03(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->routine_3++;
        pl_rate_clr_x(pw);
        pl_char_move(pw);
    }
}

/* a second attack in the same jump, once the medium punch is pressed */
static void pl0a_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->pl_enemy_flag == 0 && (pw->chain_sw_buff & KEY_MP || pw->pl_sw_buff.on & KEY_MP)) {
        pw->routine_3++;
        pl_atck_nml(pw, 30);
        return;
    }
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl0a_jatck01(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* by the jump (dir 0 is straight up); in an angled jump the medium punch can chain into a second (pl0a_jatck00) */
void pl0a_jatck_set(PLW *pw)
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
            pw->atck_status = 2;
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 5;
            pw->routine_3 = 0;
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

/* the Final Psycho Crusher, at level 3 only */
static inline int cmd_f_psycho_ck(PLW *pw)
{
    if (chg_4646p_check(pw, &pw->command_work[14]) == 1 && super3_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 14;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 2;
        pl_com_all_clr(pw);
        return 1;
    }
    return 0;
}

/* the Knee Press Nightmare */
static inline int cmd_nightmare_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (chg_4646k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the Bison Warps, by the command and three buttons */
static inline int cmd_warp_LL_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_421k_check(pw, cw) == 1) {
        if (cmd_KK_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 1;
            pw->chr_dir = pw->pl_chr_dir;
            pw->dir = pw->chr_dir;
            pw->pl_atck_flag = 0;
            pl_sp_kick(pw, cw);
            pw->atck_kind = 0;
            pw->atck_level = 0;
            return 1;
        }
    }
    return 0;
}

static inline int cmd_warp_CL_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_421p_check(pw, cw) == 1) {
        if (cmd_PP_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 3;
            pw->chr_dir = pw->pl_chr_dir;
            pw->dir = pw->chr_dir;
            pw->pl_atck_flag = 0;
            pl_sp_punch(pw, cw);
            pw->atck_kind = 0;
            pw->atck_level = 0;
            return 1;
        }
    }
    return 0;
}

static inline int cmd_warp_CR_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_623p_check(pw, cw) == 1) {
        if (cmd_PP_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 4;
            pw->chr_dir = pw->pl_chr_dir;
            pw->dir = pw->chr_dir;
            pw->pl_atck_flag = 0;
            pl_sp_punch(pw, cw);
            pw->atck_kind = 0;
            pw->atck_level = 0;
            return 1;
        }
    }
    return 0;
}

static inline int cmd_warp_RR_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[13];

    if (cmd_623k_check(pw, cw) == 1) {
        if (cmd_KK_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 13;
            pw->chr_dir = pw->pl_chr_dir;
            pw->dir = pw->chr_dir;
            pw->pl_atck_flag = 0;
            pl_sp_kick(pw, cw);
            pw->atck_kind = 0;
            pw->atck_level = 0;
            return 1;
        }
    }
    return 0;
}

/* the Psycho Shot */
static inline int cmd_psycho_shot_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Somersault Skull Diver */
static inline int cmd_skull_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (chg_28p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Head Press */
static inline int cmd_press_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (chg_28k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the Psycho Crusher */
static inline int cmd_crusher_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (chg_46p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Double Knee Press */
static inline int cmd_knee_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (chg_46k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel */
static inline int cmd_gc0a_ck(PLW *pw)
{
    if (pw->gc_atck_flag == 1 && cmd_gc_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 12;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

void pl0a_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_f_psycho_ck(pw)) {
            return;
        }
        if (cmd_nightmare_ck(pw)) {
            return;
        }
        if (cmd_warp_LL_ck(pw)) {
            return;
        }
        if (cmd_warp_CL_ck(pw)) {
            return;
        }
        if (cmd_warp_CR_ck(pw)) {
            return;
        }
        if (cmd_warp_RR_ck(pw)) {
            return;
        }
        if (cmd_psycho_shot_ck(pw)) {
            return;
        }
        if (cmd_skull_ck(pw)) {
            return;
        }
        if (cmd_press_ck(pw)) {
            return;
        }
        if (cmd_crusher_ck(pw)) {
            return;
        }
        if (cmd_knee_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
    if (cmd_gc0a_ck(pw)) {
        return;
    }
}

int em0a_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 2:
        pw->pl_atck_flag = 0;
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 13:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 6:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 14:
        if (pw->jump_flag == 0) {
            return em_super3_ck(pw);
        }
        break;
    }
    return 0;
}

void em0a_special(PLW *pw)
{
    pl0a_special(pw);
}

/* inlined into em0a_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl0a_special(PLW *pw)
{
    static void (*pl0a_sp_tbl[15])(PLW *) = {
        pl0a_sp00,
        pl0a_sp03,
        pl0a_sp02,
        pl0a_sp03,
        pl0a_sp03,
        pl0a_sp05,
        pl0a_sp06,
        pl0a_sp07,
        pl0a_sp08,
        pl0a_sp09,
        pl0a_sp0a,
        pl0a_sp0b,
        pl0a_sp0c,
        pl0a_sp03,
        pl0a_sp0e,
    };

    pl0a_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* the Double Knee Press */
static void pl0a_sp00(PLW *pw)
{
    static void (*pl0a_sp00_tbl[4])(PLW *) = {
        pl0a_sp000,
        pl0a_sp001,
        pl0a_sp002,
        pl_suki_move,
    };

    pl0a_sp00_tbl[pw->routine_3](pw);
}

static void pl0a_sp000(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level);
}

/* by level: the flight's speeds, x and y and their changes per frame */
static int sp0_rate_t[12] = {
    0x60000, -0x1800, 0x18000, -0x3000,
    0x90000, -0x2000, 0x20000, -0x3000,
    0xB0000, -0x2800, 0x28000, -0x3000,
};

static void pl0a_sp001(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = sp0_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp0_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp0_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp0_rate_t[pw->atck_level * 4 + 3];
        rate_x_dir(pw);
    }
}

static void pl0a_sp002(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, pw->atck_level + 3);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
    }
}

/* the taunt */
static void pl0a_sp02(PLW *pw)
{
    static void (*pl0a_sp02_tbl[2])(PLW *) = {
        pl0a_sp020,
        pl_suki_move,
    };

    pl0a_sp02_tbl[pw->routine_3](pw);
}

static void pl0a_sp020(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 6);
}

/* the Bison Warps: he fades out, and back in at the new place */
static void pl0a_sp03(PLW *pw)
{
    static void (*pl0a_sp03_tbl[6])(PLW *) = {
        pl0a_sp030,
        pl0a_sp031,
        pl0a_sp032,
        pl0a_sp033,
        pl0a_sp034,
        pl0a_sp035,
    };

    pw->pl_oshi_prio = 1;
    pl0a_sp03_tbl[pw->routine_3](pw);
}

static void pl0a_sp030(PLW *pw)
{
    pw->routine_3++;
    PL0A_LW(pw)->warp_alpha = 10;
    pl_char_set(pw, 2, 59);
    pl_at_mv_x(pw);
}

static void pl0a_sp031(PLW *pw)
{
    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 12;
        pls0a_set(pw, 2, 0);
        pls0a_set(pw, 2, 1);
    }
}

/* fading out, then to his new place: by the edge of the screen, or by the opponent */
static void pl0a_sp032(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (PL0A_LW(pw)->warp_alpha > 0) {
        PL0A_LW(pw)->warp_alpha--;
        pw->draw_type = 0x20;
        pw->argb.a = PL0A_LW(pw)->warp_alpha / 10.0f;
    }
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->timer0 = 16;
        pw->argb.a = 0.0f;
        switch (pw->pl_sp_kind) {
        case 1:
            if (pw->chr_dir) {
                pw->disp_pos.xx.w.h = scroll_work.pl_limit_l - 64;
            } else {
                pw->disp_pos.xx.w.h = scroll_work.pl_limit_r + 64;
            }
            break;
        case 3:
            if (pw->chr_dir) {
                pw->disp_pos.xx.w.h -= 96;
            } else {
                pw->disp_pos.xx.w.h += 96;
            }
            break;
        case 4:
            if (pw->chr_dir) {
                pw->disp_pos.xx.w.h += 96;
            } else {
                pw->disp_pos.xx.w.h -= 96;
            }
            break;
        case 13:
            if (pw->chr_dir) {
                pw->disp_pos.xx.w.h = scroll_work.pl_limit_r + 64;
            } else {
                pw->disp_pos.xx.w.h = scroll_work.pl_limit_l - 64;
            }
            break;
        }
        if (pw->disp_pos.xx.w.h - em->disp_pos.xx.w.h < 0) {
            pw->chr_dir = 1;
        } else {
            pw->chr_dir = 0;
        }
        pl_char_set(pw, 2, 60);
        pl_at_mv_x(pw);
    }
}

static void pl0a_sp033(PLW *pw)
{
    if (--pw->timer0 == 0) {
        pw->routine_3++;
    }
}

/* fading back in */
static void pl0a_sp034(PLW *pw)
{
    if (PL0A_LW(pw)->warp_alpha < 10) {
        PL0A_LW(pw)->warp_alpha++;
        pw->draw_type = 0x20;
        pw->argb.a = PL0A_LW(pw)->warp_alpha / 10.0f;
    } else {
        pw->routine_3++;
        pw->draw_type = 0;
        pw->argb.a = 1.0f;
    }
}

static void pl0a_sp035(PLW *pw)
{
    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the Psycho Crusher */
static void pl0a_sp05(PLW *pw)
{
    static void (*pl0a_sp05_tbl[4])(PLW *) = {
        pl0a_sp050,
        pl0a_sp051,
        pl0a_sp052,
        pl0a_sp053,
    };

    pl0a_sp05_tbl[pw->routine_3](pw);
}

static void pl0a_sp050(PLW *pw)
{
    pw->routine_3++;
    pl_rate_clr(pw);
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 7);
}

/* by level: the flight's speed, its frames, and its hits */
static int sp51_rate_t[3] = { -0x50000, -0x70000, -0x90000 };
static short sp51_time_t[3] = { 32, 64, 96 };
static short sp51_hit_cnt_t[3] = { 3, 3, 3 };

static void pl0a_sp051(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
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

/* until its hits are done (then it stops hitting), it reaches the wall in front, or its time runs out */
static void pl0a_sp052(PLW *pw)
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
        pl_char_set(pw, 2, 10);
        if (pw->chr_dir) {
            pw->rate_gx = -pw->rate_gx;
        }
        return;
    }
}

static void pl0a_sp053(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 &= ~1;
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

/* the Knee Press Nightmare */
static void pl0a_sp06(PLW *pw)
{
    static void (*pl0a_sp06_tbl[11])(PLW *) = {
        pl0a_sp060,
        pl0a_sp061,
        pl0a_sp062,
        pl0a_sp063,
        pl0a_sp064,
        pl0a_sp065,
        pl0a_sp066,
        pl0a_sp067,
        pl0a_sp068,
        pl0a_sp069,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl0a_sp06_tbl[pw->routine_3](pw);
}

static void pl0a_sp060(PLW *pw)
{
    pw->routine_3++;
    pw->jump_flag = 0;
    pl_char_set(pw, 2, pw->atck_level + 11);
    combo_calc(pw);
}

static void pl0a_sp061(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -28, 53);
    }
}

static void pl0a_sp062(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

/* by level: the first knee's speeds, x and y and their changes per frame */
static int sp63_rate_t[12] = {
    -0x70000, 0x4000, 0x20000, -0x4000,
    -0x70000, 0x4000, 0x20000, -0x4000,
    -0x70000, 0x4000, 0x20000, -0x4000,
};

/* by level: the second knee's, as he lands */
static int sp64_rate_t[12] = {
    -0x90000, 0x1000, 0x20000, -0x4000,
    -0x90000, 0x1000, 0x20000, -0x4000,
    -0x90000, 0x1000, 0x20000, -0x4000,
};

static void pl0a_sp063(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = sp63_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp63_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp63_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp63_rate_t[pw->atck_level * 4 + 3];
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl0a_sp064(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->hit_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        pl_char_set(pw, 2, pw->atck_level + 14);
        pw->rate_x = sp64_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp64_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp64_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp64_rate_t[pw->atck_level * 4 + 3];
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

/* landed: what follows by level; the heavy one leaps again only if the second knee hit */
static void pl0a_sp065(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
        if (land_pos_ck(pw) == 1) {
            land_pos_set(pw);
            ef_gr_set(pw, 0, 0);
            pl_land_sd(pw);
            pw->jump_flag = 0;
            switch (pw->atck_level) {
            case 0:
                pw->routine_3 = 10;
                pl_char_set(pw, 2, 17);
                break;
            case 1:
                pw->routine_3++;
                pw->sit_grd_req = 1;
                pl_char_set(pw, 2, 18);
                break;
            case 2:
                if (pw->hit_flag == 1) {
                    pw->routine_3 = 8;
                    pw->jump_flag = 1;
                    pl_char_set(pw, 2, 19);
                    pw->rate_x = -0x8000;
                    if (pw->chr_dir) {
                        pw->rate_x = -pw->rate_x;
                    }
                } else {
                    pw->routine_3 = 10;
                    pl_char_set(pw, 2, 17);
                }
                break;
            }
        }
    }
}

static void pl0a_sp066(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->rate_x = -0x80000;
        pw->rate_gx = 0x4000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl0a_sp067(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3 = 10;
    }
}

/* the heavy one's last leap */
static void pl0a_sp068(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->rate_x = 0x24000;
        pw->rate_gx = 0;
        pw->rate_y = 0x70000;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl0a_sp069(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->trans.chr01 == 0) {
        pl_char_move(pw);
    }
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pl_char_set(pw, 2, 20);
        pw->jump_flag = 0;
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
    }
}

/* the Somersault Skull Diver */
static void pl0a_sp07(PLW *pw)
{
    static void (*pl0a_sp07_tbl[5])(PLW *) = {
        pl0a_sp070,
        pl0a_sp071,
        pl0a_sp072,
        pl0a_sp073,
        pl_suki_move,
    };

    pl0a_sp07_tbl[pw->routine_3](pw);
}

/* the computer comes down after a time set by its level */
static void pl0a_sp070(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, 21);
    PL0A_LW(pw)->diver_drop_flag = 0;
    PL0A_LW(pw)->turn_flag = 0;
    if (pw->pl_enemy_flag) {
        switch (pw->em_read_buff2 & 15) {
        case 1:
            pw->timer0 = 10;
            break;
        case 2:
            pw->timer0 = 24;
            break;
        default:
            pw->timer0 = 255;
            break;
        }
    }
}

/* the leap, to above the opponent */
static void pl0a_sp071(PLW *pw)
{
    PLW *em = pw->vs_player;
    int rate;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_char_set(pw, 2, 22);
        pl_jump_sd(pw);
        rate = em->disp_pos.xx.l - pw->disp_pos.xx.l;
        rate = rate / 80 * 24 / 16;
        pw->rate_x = rate;
        pw->rate_gx = 0;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0x6000;
    }
}

/* up, until a punch (or the computer's time) sends him down at the opponent */
static void pl0a_sp072(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 23);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        return;
    }
    pl_char_move(pw);
    if (pw->disp_pos.yy.w.h >= pw->land_pos + 64) {
        if (pw->pl_enemy_flag == 0) {
            if (pw->pl_sw_buff.trg & KEY_PUNCH) {
                PL0A_LW(pw)->diver_drop_flag = 1;
            }
        } else if (pw->timer0-- == 0) {
            PL0A_LW(pw)->diver_drop_flag = 1;
        }
    }
    if (PL0A_LW(pw)->diver_drop_flag) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 24);
        if (pw->disp_pos.xx.w.h < em->disp_pos.xx.w.h) {
            pw->chr_dir = 0;
        } else {
            pw->chr_dir = 1;
        }
        pw->rate_x = -0x50000;
        pw->rate_gx = 0x2000;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

/* down, steered by the stick, turning to the opponent once near the floor */
static void pl0a_sp073(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->trans.chr00 = 0;
        pw->chr_dir ^= 1;
    }
    if (pw->trans.chr01 == 0) {
        if (pw->pl_sw_buff.new & KEY_FORWARD) {
            if (pw->chr_dir == 0) {
                pw->rate_x = -0x30000;
            } else {
                pw->rate_x = 0x30000;
            }
        }
        if (pw->pl_sw_buff.new & KEY_BACK) {
            if (pw->chr_dir == 0) {
                pw->rate_x = 0x30000;
            } else {
                pw->rate_x = -0x30000;
            }
        }
    }
    if (PL0A_LW(pw)->turn_flag == 0 && pw->disp_pos.yy.w.h < pw->land_pos + 64) {
        PL0A_LW(pw)->turn_flag = 1;
        if (pw->disp_pos.xx.w.h < em->disp_pos.xx.w.h) {
            pw->chr_dir = 0;
        } else {
            pw->chr_dir = 1;
        }
    }
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 23);
        pw->chr_dir ^= 1;
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
    }
}

/* the Head Press: a leap onto the opponent's head */
static void pl0a_sp08(PLW *pw)
{
    static void (*pl0a_sp08_tbl[8])(PLW *) = {
        pl0a_sp080,
        pl0a_sp081,
        pl0a_sp082,
        pl0a_sp083,
        pl0a_sp084,
        pl0a_sp085,
        pl0a_sp086,
        pl_suki_move,
    };

    pl0a_sp08_tbl[pw->routine_3](pw);
}

/* the computer comes down after a time set by its level */
static void pl0a_sp080(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, 21);
    PL0A_LW(pw)->press_drop_flag = 0;
    PL0A_LW(pw)->press_turn_flag = 0;
    if (pw->pl_enemy_flag) {
        switch (pw->em_read_buff2 & 15) {
        case 1:
            pw->timer0 = 32;
            break;
        default:
            pw->timer0 = 255;
            break;
        }
    }
}

/* the leap, to above the opponent */
static void pl0a_sp081(PLW *pw)
{
    PLW *em = pw->vs_player;
    int rate;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_char_set(pw, 2, 22);
        pl_jump_sd(pw);
        rate = em->disp_pos.xx.l - pw->disp_pos.xx.l;
        rate = rate / 40 * 15 / 16;
        pw->rate_x = rate;
        pw->rate_gx = 0;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0x6000;
    }
}

static void pl0a_sp082(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 7;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 23);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        return;
    }
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 27);
    }
}

/* coming down, until it lands on the opponent */
static void pl0a_sp083(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 7;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 23);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        return;
    }
    if (pw->hit_flag) {
        pw->routine_3++;
        pl_char_set(pw, 2, 30);
    }
}

/* the bounce off the head, back or forward by the stick */
static void pl0a_sp084(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x5000;
        if (pw->pl_sw_buff.new & KEY_FORWARD) {
            pw->rate_x = 0x80000;
            pw->rate_gx = -0x5000;
            if (pw->chr_dir) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
        }
        if (pw->pl_sw_buff.new & KEY_BACK) {
            pw->rate_x = -0x80000;
            pw->rate_gx = 0x5000;
            if (pw->chr_dir) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
        }
        pl_char_set(pw, 2, 31);
    }
}

/* up again, steered, until a punch (or the computer's time) sends him down at the opponent */
static void pl0a_sp085(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->pl_sw_buff.new & KEY_FORWARD) {
        if (pw->chr_dir == 0) {
            pw->rate_x = -0x40000;
        } else {
            pw->rate_x = 0x40000;
        }
    }
    if (pw->pl_sw_buff.new & KEY_BACK) {
        if (pw->chr_dir == 0) {
            pw->rate_x = 0x40000;
        } else {
            pw->rate_x = -0x40000;
        }
    }
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 7;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 23);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        return;
    }
    pl_char_move(pw);
    if (pw->disp_pos.yy.w.h >= pw->land_pos + 64) {
        if (pw->pl_enemy_flag == 0) {
            if (pw->pl_sw_buff.trg & KEY_PUNCH) {
                PL0A_LW(pw)->press_drop_flag = 1;
            }
        } else if (pw->timer0-- == 0) {
            PL0A_LW(pw)->press_drop_flag = 1;
        }
    }
    if (PL0A_LW(pw)->press_drop_flag && pw->trans.chr01 == 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 32);
        pw->chr_dir = em->chr_dir ^ 1;
    }
}

static void pl0a_sp086(PLW *pw)
{
    if (pw->pl_sw_buff.new & KEY_FORWARD) {
        if (pw->chr_dir == 0) {
            pw->rate_x = -0x40000;
        } else {
            pw->rate_x = 0x40000;
        }
    }
    if (pw->pl_sw_buff.new & KEY_BACK) {
        if (pw->chr_dir == 0) {
            pw->rate_x = 0x40000;
        } else {
            pw->rate_x = -0x40000;
        }
    }
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 23);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
    }
}

/* the Psycho Shot */
static void pl0a_sp09(PLW *pw)
{
    static void (*pl0a_sp09_tbl[3])(PLW *) = {
        pl0a_sp090,
        pl0a_sp091,
        pl_suki_move,
    };

    pl0a_sp09_tbl[pw->routine_3](pw);
}

static void pl0a_sp090(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 35);
}

static void pl0a_sp091(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl0a_set(pw);
    }
}

/* a dash and a blow, which no command starts */
static void pl0a_sp0a(PLW *pw)
{
    static void (*pl0a_sp0a_tbl[4])(PLW *) = {
        pl0a_sp0a0,
        pl0a_sp0a1,
        pl0a_sp0a2,
        pl0a_sp0a3,
    };

    pl0a_sp0a_tbl[pw->routine_3](pw);
}

/* by level: the dash's speed and its change per frame, and its frames */
static int spa0_rate_t[6] = {
    -0x80000, 0x3800,
    -0xA0000, 0x4000,
    -0xC0000, 0x4800,
};
static unsigned char spa0_time_t[3] = { 12, 19, 26 };

/* by level: the blow's speed and its change per frame */
static int spa1_rate_t[6] = {
    -0x40000, 0x1000,
    -0x40000, 0x1000,
    -0x40000, 0x1000,
};

static void pl0a_sp0a0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pw->rate_x = spa0_rate_t[pw->atck_level * 2];
    pw->rate_gx = spa0_rate_t[pw->atck_level * 2 + 1];
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
    pw->timer0 = spa0_time_t[pw->atck_level];
    pl_char_set(pw, 2, pw->atck_level + 38);
    CpSnd_pl_vo_Req(pw, 6);
    CpSnd_cm_vo_Req(pw, 61);
}

/* until its time runs out or it nears the opponent */
static void pl0a_sp0a1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        return;
    }
    pl_rate_add_x(pw);
    if (pw->timer0-- != 0 && pw->em_target_dist >= 56) {
        return;
    }
    pw->routine_3++;
    pl_char_set(pw, 2, pw->atck_level + 41);
    pw->rate_x = spa1_rate_t[pw->atck_level * 2];
    pw->rate_gx = spa1_rate_t[pw->atck_level * 2 + 1];
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
}

static void pl0a_sp0a2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->rate_x * pw->rate_gx < 0) {
        pl_rate_add_x(pw);
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 44);
    }
}

/* the animation's mark 2 steps him on; until then he slows to a stop */
static void pl0a_sp0a3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        if (pw->trans.chr01 & 2) {
            pw->trans.chr01 &= ~2;
            if (pw->chr_dir == 0) {
                pw->disp_pos.xx.w.h -= 32;
            } else {
                pw->disp_pos.xx.w.h += 32;
            }
        } else if (pw->rate_x * pw->rate_gx < 0) {
            pl_rate_add_x(pw);
        }
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* a super: a dash that grabs, which no command starts */
static void pl0a_sp0b(PLW *pw)
{
    static void (*pl0a_sp0b_tbl[10])(PLW *) = {
        pl0a_sp0b0,
        pl0a_sp0b1,
        pl0a_sp0b2,
        pl0a_sp0b3,
        pl0a_sp0b4,
        pl0a_sp0b5,
        pl0a_sp0b6,
        pl0a_sp0b7,
        pl_suki_move,
        pl0a_sp0b9,
    };

    pw->routine_2 = 8;
    pl0a_sp0b_tbl[pw->routine_3](pw);
}

static void pl0a_sp0b0(PLW *pw)
{
    pw->routine_3++;
    pw->jump_flag = 1;
    pw->pl_oshi_flag = 0;
    pl_rate_clr_x(pw);
    pl_char_set(pw, 2, 47);
    combo_calc(pw);
}

static void pl0a_sp0b1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 19, 63);
    }
}

static void pl0a_sp0b2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

/* by level: the dash's speed and its change per frame once it stops, and its frames */
static int spb0_rate_t[6] = {
    -0x60000, 0x6000,
    -0x78000, 0x7800,
    -0x90000, 0x9000,
};
static unsigned char spb0_time_t[4] = { 24, 26, 28 };

/* the shake of the one grabbed, a step each frame */
static short heart_buru_t[4] = { 4, -4, 2, -2 };

static void pl0a_sp0b3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = spb0_rate_t[pw->atck_level * 2];
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
        }
        pw->timer0 = spb0_time_t[pw->atck_level];
    }
}

/* the dash: a grab if it hits, a leap back if it is guarded, a stop as its time runs out or at the wall */
static void pl0a_sp0b4(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->hit_flag) {
        if (pw->hit_flag < 0) {
            pw->routine_3 = 7;
            pl_char_set(pw, 2, 53);
            pw->jump_flag = 1;
            pw->rate_x = 0x14000;
            pw->rate_gx = 0;
            pw->rate_y = 0x70000;
            pw->rate_gy = -0x5000;
            if (pw->chr_dir) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
            pl_sd_stop(pw);
        } else {
            pw->routine_3++;
            pw->jump_flag = 0;
            pl_char_set(pw, 2, pw->atck_level + 48);
            land_pos_set(em);
            ok_catch(pw);
            CpSnd_pl_vo_Req(pw, 29);
            pl_tight_sd(em);
            pl_down4_sd(pw);
            CpSnd_cm_vo_Req(em, 21);
            catch_hosei1(pw);
            em->rate_x = -0x8000;
            em->rate_gx = 0;
            if (pw->chr_dir) {
                em->rate_x = -em->rate_x;
            }
            return;
        }
    } else if (pw->timer0-- == 0 || pw->pl_kabe_flag - pw->chr_dir == 1) {
        pw->routine_3 = 9;
        pl_char_set(pw, 2, 52);
        pw->rate_gx = spb0_rate_t[pw->atck_level * 2 + 1];
        if (pw->chr_dir) {
            pw->rate_gx = -pw->rate_gx;
        }
        pl_sd_stop(pw);
        return;
    }
}

/* the one grabbed shaken and hit */
static void pl0a_sp0b5(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_x(em);
    pw->timer0++;
    pw->timer0 &= 3;
    em->disp_pos.xx.w.h += heart_buru_t[pw->timer0];
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_dm_calc(pw, pw->atck_level + 33);
        ef_phit_sup_set(pw, -79, 54);
        pl_tight_sd(em);
        CpSnd_cm_vo_Req(em, 21);
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 51);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
    }
    pl_char_move(pw);
    catch_hosei1(pw);
}

/* thrown away, and he turns */
static void pl0a_sp0b6(PLW *pw)
{
    pl_char_move(pw);
    catch_hosei0(pw);
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 &= ~1;
        catch_out(pw, pw->atck_level + 75);
    }
    if (pw->trans.chr01 & 2) {
        pw->trans.chr01 &= ~2;
        pw->chr_dir ^= 1;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* guarded: the leap back */
static void pl0a_sp0b7(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 0, 17);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
    }
}

/* missed: the stop */
static void pl0a_sp0b9(PLW *pw)
{
    if (pw->rate_x * pw->rate_gx < 0) {
        pl_rate_add_x(pw);
    }
    pl_char_move(pw);
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 &= ~1;
        pw->jump_flag = 0;
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        land_pos_set(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the guard cancel: a dash and a blow */
static void pl0a_sp0c(PLW *pw)
{
    static void (*pl0a_sp0c_tbl[4])(PLW *) = {
        pl0a_sp0c0,
        pl0a_sp0c1,
        pl0a_sp0c2,
        pl0a_sp0c3,
    };

    pl0a_sp0c_tbl[pw->routine_3](pw);
}

static void pl0a_sp0c0(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = -0x80000;
    pw->rate_gx = 0x3800;
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
    pw->timer0 = 12;
    pl_char_set(pw, 2, 56);
    CpSnd_pl_vo_Req(pw, 6);
    CpSnd_cm_vo_Req(pw, 61);
}

/* until its time runs out or it nears the opponent */
static void pl0a_sp0c1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        return;
    }
    pl_rate_add_x(pw);
    if (pw->timer0-- != 0 && pw->em_target_dist >= 56) {
        return;
    }
    pw->routine_3++;
    pl_char_set(pw, 2, 57);
    pw->rate_x = -0x40000;
    pw->rate_gx = 0x1000;
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
}

static void pl0a_sp0c2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->rate_x * pw->rate_gx < 0) {
        pl_rate_add_x(pw);
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 58);
    }
}

/* the animation's mark 2 steps him on; until then he slows to a stop */
static void pl0a_sp0c3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        if (pw->trans.chr01 & 2) {
            pw->trans.chr01 &= ~2;
            if (pw->chr_dir == 0) {
                pw->disp_pos.xx.w.h -= 32;
            } else {
                pw->disp_pos.xx.w.h += 32;
            }
        } else if (pw->rate_x * pw->rate_gx < 0) {
            pl_rate_add_x(pw);
        }
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the Final Psycho Crusher */
static void pl0a_sp0e(PLW *pw)
{
    static void (*pl0a_sp0e_tbl[6])(PLW *) = {
        pl0a_sp0e0,
        pl0a_sp0e1,
        pl0a_sp0e2,
        pl0a_sp0e3,
        pl0a_sp0e4,
        pl0a_sp0e5,
    };

    pw->routine_2 = 8;
    pl0a_sp0e_tbl[pw->routine_3](pw);
}

static void pl0a_sp0e0(PLW *pw)
{
    pw->routine_3++;
    pw->atck_level = 2;
    pw->jump_flag = 0;
    pl_char_set(pw, 2, 61);
    combo_calc(pw);
}

static void pl0a_sp0e1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, 21, 61);
    }
}

static void pl0a_sp0e2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

static void pl0a_sp0e3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->no_hit_back = 1;
        pw->pl_oshi_flag = 0;
        pw->rate_x = -0x90000;
        pw->rate_gx = 0;
        pw->timer0 = 96;
        pw->timer1 = 9;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
        }
    }
}

/* until its hits are done (then it stops hitting), it reaches the wall in front, or its time runs out */
static void pl0a_sp0e4(PLW *pw)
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
        pl_char_set(pw, 2, 62);
    }
}

static void pl0a_sp0e5(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 &= ~1;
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

void pl0a_nage(PLW *pw)
{
    static void (*pl0a_nage_tbl[2])(PLW *) = {
        pl0a_nage_int,
        pl0a_nage_mov,
    };

    pl0a_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

/* the throw, or the hold (nage_status) */
static void pl0a_nage_int(PLW *pw)
{
    pw->routine_3++;
    PL0A_LW(pw)->move_step = 0;
    if (pw->nage_status == 0) {
        pw->type = 0;
        pl_char_set(pw, 2, 54);
        pw->chr_dir ^= 1;
    } else {
        pw->type = 1;
        pl_char_set(pw, 2, 55);
        pw->chr_dir ^= 1;
    }
}

static void pl0a_nage_mov(PLW *pw)
{
    static void (*pl0a_nage_mov_tbl[2])(PLW *) = {
        nage_dead,
        nage_death,
    };

    pl0a_nage_mov_tbl[pw->type](pw);
}

/* the throw */
static void nage_dead(PLW *pw)
{
    static void (*nage_dead_tbl[1])(PLW *) = {
        dead_mv00,
    };

    nage_dead_tbl[PL0A_LW(pw)->move_step](pw);
}

static void dead_mv00(PLW *pw)
{
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 &= ~1;
        catch_out(pw, 22);
    }
    if (pw->trans.chr01 & 2) {
        pw->trans.chr01 &= ~2;
        pw->chr_dir ^= 1;
    }
    pl_suki_move(pw);
}

/* the hold: two hits, then the opponent thrown off */
static void nage_death(PLW *pw)
{
    static void (*nage_death_tbl[1])(PLW *) = {
        death_mv00,
    };

    nage_death_tbl[PL0A_LW(pw)->move_step](pw);
}

static void death_mv00(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01 & 1) {
        pw->trans.chr01 &= ~1;
        catch_out(pw, 23);
    }
    if (pw->trans.chr01 & 2) {
        pw->trans.chr01 &= ~2;
        pw->chr_dir ^= 1;
    }
    if (pw->trans.chr01 & 4) {
        pw->trans.chr01 &= ~4;
        ef_phit_set(pw, -87, 23);
        catch_dm_calc(pw, 73);
    }
    if (pw->trans.chr01 & 8) {
        pw->trans.chr01 &= ~8;
        ef_phit_set(pw, -61, 122);
        catch_dm_calc(pw, 74);
    }
    if (pw->trans.seq_type < 0) {
        em->tobi_dm_cnt = 0;
        pl_to_normal(pw);
    }
}
