/* Zangief: his win poses and entrance, normal attacks, command checks, special moves and supers, and his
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
#include "eft.h"
#include "check.h"
#include "set.h"
#include "pls04.h"
#include "pshl04.h"
#include "efct04.h"
#include "pl04.h"

static void pl04_win0(PLW *pw);
static void pl04_win1(PLW *pw);
static void pl04_win2(PLW *pw);
static void pl04_win3(PLW *pw);
static void pl04_app_int(PLW *pw);
static void pl04_app_mov(PLW *pw);
static void pl04_nml_p00(PLW *pw);
static void pl04_nml_k00(PLW *pw);
static void pl04_sit_p00(PLW *pw);
static void pl04_sit_k00(PLW *pw);
static void pl04_sp0(PLW *pw);
static void pl04_sp00(PLW *pw);
static void pl04_sp01(PLW *pw);
static void pl04_sp1(PLW *pw);
static void pl04_sp10(PLW *pw);
static void pl04_sp11(PLW *pw);
static void pl04_sp12(PLW *pw);
static void pl04_sp13(PLW *pw);
static void pl04_sp14(PLW *pw);
static void pl04_sp15(PLW *pw);
static void pl04_sp16(PLW *pw);
static void pl04_sp2(PLW *pw);
static void pl04_sp20(PLW *pw);
static void pl04_sp21(PLW *pw);
static void pl04_sp22(PLW *pw);
static void pl04_sp3(PLW *pw);
static void pl04_sp30(PLW *pw);
static void pl04_sp31(PLW *pw);
static void pl04_sp32(PLW *pw);
static void pl04_sp4(PLW *pw);
static void pl04_sp40(PLW *pw);
static void pl04_sp5(PLW *pw);
static void pl04_sp50(PLW *pw);
static void pl04_sp51(PLW *pw);
static void pl04_sp52(PLW *pw);
static void pl04_sp53(PLW *pw);
static void pl04_sp54(PLW *pw);
static void pl04_sp55(PLW *pw);
static void pl04_sp56(PLW *pw);
static void pl04_sp57(PLW *pw);
static void pl04_sp58(PLW *pw);
static void pl04_sp59(PLW *pw);
static void pl04_sp5a(PLW *pw);
static void pl04_sp6(PLW *pw);
static void pl04_sp60(PLW *pw);
static void pl04_sp61(PLW *pw);
static void pl04_sp62(PLW *pw);
static void pl04_sp63(PLW *pw);
static void pl04_sp64(PLW *pw);
static void pl04_sp65(PLW *pw);
static void pl04_sp66(PLW *pw);
static void pl04_sp67(PLW *pw);
static void pl04_sp68(PLW *pw);
static void pl04_sp7(PLW *pw);
static void pl04_sp70(PLW *pw);
static void pl04_sp71(PLW *pw);
static void pl04_sp72(PLW *pw);
static void pl04_sp73(PLW *pw);
static void pl04_sp74(PLW *pw);
static void pl04_sp75(PLW *pw);
static void pl04_sp76(PLW *pw);
static void pl04_sp77(PLW *pw);
static void pl04_sp78(PLW *pw);
static void pl04_sp8(PLW *pw);
static void pl04_sp80(PLW *pw);
static void pl04_sp81(PLW *pw);
static void pl04_sp8f(PLW *pw);
static void pl04_sp82(PLW *pw);
static void pl04_sp83(PLW *pw);
static void pl04_sp84(PLW *pw);
static void pl04_sp85(PLW *pw);
static void pl04_sp86(PLW *pw);
static void pl04_sp87(PLW *pw);
static void pl04_sp88(PLW *pw);
static void pl04_sp89(PLW *pw);
static void pl04_sp8a(PLW *pw);
static void pl04_sp8b(PLW *pw);
static void pl04_sp8c(PLW *pw);
static void pl04_sp8d(PLW *pw);
static void pl04_sp8e(PLW *pw);
static void pl04_sp9(PLW *pw);
static void pl04_sp90(PLW *pw);
static void pl04_sp91(PLW *pw);
static void pl04_sp92(PLW *pw);
static void pl04_nage_int(PLW *pw);
static void pl04_nage_mov(PLW *pw);
static void nage_jman(PLW *pw);
static void nage_pdrive(PLW *pw);
static void nage_pdrive00(PLW *pw);
static void nage_pdrive01(PLW *pw);
static void nage_pdrive02(PLW *pw);
static void nage_pdrive03(PLW *pw);
static void nage_kami(PLW *pw);
static void nage_kami00(PLW *pw);
static void nage_kami01(PLW *pw);

void pl04_init(PLW *pw)
{
    efct04_set(pw);
}

void pl04_win(PLW *pw)
{
    static void (*pl04_win_tbl[4])(PLW *) = {
        pl04_win0,
        pl04_win1,
        pl04_win2,
        pl04_win3,
    };

    pl04_win_tbl[pw->routine_3](pw);
}

static void pl04_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl04_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl04_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 0, 1, 2 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl04_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl04_appear(PLW *pw)
{
    static void (*pl04_appear_tbl[2])(PLW *) = {
        pl04_app_int,
        pl04_app_mov,
    };

    pl04_appear_tbl[pw->routine_3](pw);
}

static void pl04_app_int(PLW *pw)
{
    PLW *em = pw->vs_player;

    PL04_LW(pw)->move_step = 0;
    pw->type = 0;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->routine_3++;
    pl04_app_mov(pw);
}

/* the entrance's animation, after a wait of timer frames */
#pragma auto_inline on
static void pl04_app_mov(PLW *pw)
{
    if (PL04_LW(pw)->move_step == 0) {
        PL04_LW(pw)->move_step++;
        pl_char_set(pw, 0, 36);
    } else if (Sys->wait_appear_flag == 0) {
        if (pw->timer) {
            pw->timer--;
        } else {
            pl_char_move(pw);
            if (pw->trans.seq_type < 0) {
                pl_to_normal(pw);
            }
        }
    }
}
#pragma auto_inline reset

void pl04_atck(PLW *pw)
{
    static void (*pl04_np_tbl[2])(PLW *) = {
        pl04_nml_p00,
        pl_atck_move,
    };
    static void (*pl04_nk_tbl[2])(PLW *) = {
        pl04_nml_k00,
        pl_atck_move,
    };
    static void (*pl04_sp_tbl[2])(PLW *) = {
        pl04_sit_p00,
        pl_atck_move,
    };
    static void (*pl04_sk_tbl[2])(PLW *) = {
        pl04_sit_k00,
        pl_atck_move,
    };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl04_np_tbl[pw->routine_3](pw);
        } else {
            pl04_nk_tbl[pw->routine_3](pw);
        }
    } else {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl04_sp_tbl[pw->routine_3](pw);
        } else {
            pl04_sk_tbl[pw->routine_3](pw);
        }
    }
}

static void pl04_nml_p00(PLW *pw)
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

static void pl04_nml_k00(PLW *pw)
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

static void pl04_sit_p00(PLW *pw)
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

/* the medium and heavy kicks with the stick forward are others */
static void pl04_sit_k00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 15);
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pl_atck_nml(pw, 16);
        } else {
            pl_atck_nml(pw, 34);
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            pl_atck_nml(pw, 17);
        } else {
            pl_atck_nml(pw, 35);
        }
        break;
    }
}

void pl04_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->atck_kind == 1 && (pw->atck_lever & KEY_DOWN)) {
        switch (pw->atck_level) {
        case 0:
            pl_atck_nml(pw, 32);
            return;
        case 1:
            pl_atck_nml(pw, 33);
            return;
        }
    }
    if (pw->dir == 0) {
        if (pw->atck_kind == 0) {
            switch (pw->atck_level) {
            case 0:
                pl_atck_nml(pw, 18);
                break;
            case 1:
                if (pw->atck_lever & KEY_UP) {
                    pl_atck_nml(pw, 36);
                } else {
                    pl_atck_nml(pw, 19);
                }
                break;
            case 2:
                if (pw->atck_lever & KEY_UP) {
                    pl_atck_nml(pw, 30);
                } else {
                    pl_atck_nml(pw, 20);
                }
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
            if (pw->atck_lever & KEY_DOWN) {
                pl_atck_nml(pw, 31);
            } else {
                pl_atck_nml(pw, 26);
            }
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

/* the Final Atomic Buster */
static inline int cmd_f_atomic_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (round2_p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Aerial Russian Slam */
static inline int cmd_aerial_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (cmd_23623k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the Atomic Suplex, which out of reach becomes the Flying Powerbomb */
static inline int cmd_atomic_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (round1_k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the Spinning Pile Driver */
static inline int cmd_screw_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (round1_p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Banishing Flat */
static inline int cmd_flat_ck(PLW *pw)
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

/* the Double Lariat, with three punches */
static inline int cmd_lariat_ck(PLW *pw)
{
    if (cmd_PPP_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 0;
        return 1;
    }
    return 0;
}

/* the Quick Double Lariat, with three kicks */
static inline int cmd_qlariat_ck(PLW *pw)
{
    if (cmd_KKK_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 0;
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel */
static inline int cmd_gc04_ck(PLW *pw)
{
    if (pw->gc_atck_flag == 1 && cmd_gc_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

void pl04_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_f_atomic_ck(pw)) {
            return;
        }
        if (cmd_aerial_ck(pw)) {
            return;
        }
        if (cmd_atomic_ck(pw)) {
            return;
        }
        if (cmd_screw_ck(pw)) {
            return;
        }
        if (cmd_flat_ck(pw)) {
            return;
        }
        if (cmd_lariat_ck(pw)) {
            return;
        }
        if (cmd_qlariat_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
    if (cmd_gc04_ck(pw)) {
        return;
    }
}

int em04_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 0:
    case 1:
    case 6:
    case 7:
        pw->pl_atck_flag = 0;
    case 2:
    case 3:
    case 4:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 5:
    case 8:
        pw->pl_atck_flag = 0;
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    }
    return 0;
}

void em04_special(PLW *pw)
{
    pl04_special(pw);
}

/* inlined into em04_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl04_special(PLW *pw)
{
    static void (*pl04_sp_tbl[10])(PLW *) = {
        pl04_sp0,
        pl04_sp1,
        pl04_sp2,
        pl04_sp3,
        pl04_sp4,
        pl04_sp5,
        pl04_sp6,
        pl04_sp7,
        pl04_sp8,
        pl04_sp9,
    };

    pl04_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

static void pl04_sp0(PLW *pw)
{
    static void (*pl04_sp0_tbl[3])(PLW *) = {
        pl04_sp00,
        pl04_sp01,
        pl_suki_move,
    };

    pl04_sp0_tbl[pw->routine_3](pw);
}

static void pl04_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 0);
    CpSnd_pl_vo_Req(pw, 16);
    pw->timer0 = 49;
}

static void pl04_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 1);
    }
}

static void pl04_sp1(PLW *pw)
{
    static void (*pl04_sp1_tbl[7])(PLW *) = {
        pl04_sp10,
        pl04_sp11,
        pl04_sp12,
        pl04_sp13,
        pl04_sp14,
        pl04_sp15,
        pl04_sp16,
    };

    pl04_sp1_tbl[pw->routine_3](pw);
}

/* the grab: out of reach, the miss */
static void pl04_sp10(PLW *pw)
{
    int nage_hani;

    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, pw->atck_level + 2);
    nage_hani = pw->atck_level + 62;
    if (pw->no_catch_cnt) {
        nage_hani += 3;
    }
    if (catch_check(pw, nage_hani) == 1) {
        super_add(pw, 8);
        ok_catch(pw);
        pl_catch_sd(pw);
        CpSnd_pl_vo_Req(pw, 8);
        pw->routine_3++;
        pl_char_set(pw, 2, 5);
        catch_hosei0(pw);
    } else {
        pw->routine_3 = 6;
    }
}

static void pl04_sp11(PLW *pw)
{
    if (pw->trans.chr01 == 1) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->trans.chr01 = 0;
        CpSnd_pl_vo_Req(pw, 27);
        pl_jump_sd(pw);
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x11000;
            pw->rate_gx = 0x2000;
            pw->rate_y = 0x98000;
            pw->rate_gy = -0x8000;
            break;
        case 1:
            pw->rate_x = 0x12800;
            pw->rate_gx = 0x1800;
            pw->rate_y = 0xA0000;
            pw->rate_gy = -0x6000;
            break;
        case 2:
            pw->rate_x = 0x14000;
            pw->rate_gx = 0x1000;
            pw->rate_y = 0xA8000;
            pw->rate_gy = -0x4000;
            break;
        }
        pw->rate_x = 0;
        pw->rate_gx = 0;
        catch_hosei0(pw);
    } else {
        pl_char_move(pw);
        catch_hosei0(pw);
    }
}

static void pl04_sp12(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_gx = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_gy = -0x9000;
            break;
        case 1:
            pw->rate_gy = -0xA800;
            break;
        case 2:
            pw->rate_gy = -0xC000;
            break;
        }
    }
    pl_char_move(pw);
    catch_hosei0(pw);
}

static void pl04_sp13(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 6);
        catch_hosei0(pw);
        catch_dm_calc(pw, pw->atck_level + 74);
        CpSnd_cm_vo_Req(pw, 53);
        ef_sp_gr_hit_set(pw, -32, 0);
    } else {
        pl_char_move(pw);
        catch_hosei0(pw);
    }
}

/* the throw: chr01 15 marks a frame to hold, any other mark lets go */
static void pl04_sp14(PLW *pw)
{
    if (!pw->trans.chr01) {
        pl_char_move(pw);
        catch_hosei0(pw);
    } else if (pw->trans.chr01 == 15) {
        pw->trans.chr01 = 0;
        pl_char_move(pw);
        catch_hosei0(pw);
    } else {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pw->jump_flag = 1;
        catch_out(pw, 57);
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = -0x38000;
            pw->rate_gx = 0;
            pw->rate_y = 0x60000;
            pw->rate_gy = -0x8000;
            break;
        case 1:
            pw->rate_x = -0x40000;
            pw->rate_gx = 0;
            pw->rate_y = 0x70000;
            pw->rate_gy = -0x8400;
            break;
        case 2:
            pw->rate_x = -0x48000;
            pw->rate_gx = 0;
            pw->rate_y = 0x80000;
            pw->rate_gy = -0x8800;
            break;
        }
        rate_x_dir(pw);
        catch_hosei0(pw);
    }
}

static void pl04_sp15(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 7);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        catch_hosei0(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl04_sp16(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
    pl_char_move(pw);
}

static void pl04_sp2(PLW *pw)
{
    static void (*pl04_sp2_tbl[4])(PLW *) = {
        pl04_sp20,
        pl04_sp21,
        pl04_sp22,
        pl_suki_move,
    };

    pl04_sp2_tbl[pw->routine_3](pw);
}

static void pl04_sp20(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 8);
}

/* by strength: how far each mark of the animation (chr01) steps him forward */
static short sp6_pos_t[15] = {
    0, -1, -3, -22, -8,
    0, -3, -5, -24, -16,
    0, -7, -9, -28, -24,
};

static inline void sp6_pos_sub(PLW *pw)
{
    short dx = sp6_pos_t[pw->atck_level * 5 + pw->trans.chr01];

    if (pw->chr_dir) {
        dx = -dx;
    }
    pw->disp_pos.xx.w.h += dx;
    pw->trans.chr01 = 0;
}

static void pl04_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->routine_3++;
        pshl04_set(pw, 0, 0);
    }
    sp6_pos_sub(pw);
}

static void pl04_sp22(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 4) {
        pw->routine_3++;
    }
    sp6_pos_sub(pw);
}

static void pl04_sp3(PLW *pw)
{
    static void (*pl04_sp3_tbl[4])(PLW *) = {
        pl04_sp30,
        pl04_sp31,
        pl04_sp32,
        pl_suki_move,
    };

    pl04_sp3_tbl[pw->routine_3](pw);
}

static void pl04_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    super_add(pw, 4);
    pw->rate_x = -0x18000;
    pl_char_set(pw, 2, 11);
}

/* the spin starts: the computer picks its way at random */
static void pl04_sp31(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        pls04_set(pw, 0);
        if (pw->pl_enemy_flag) {
            pw->timer0 = Rnd() & 1;
        }
    } else {
        pl_char_move(pw);
    }
}

/* the spin, moved by the stick (or the computer's pick) */
static void pl04_sp32(PLW *pw)
{
    int rate_sp = 0;

    if (pw->trans.chr01 == 0) {
        if (pw->pl_enemy_flag == 0) {
            if (pw->pl_io_buff.new & KEY_FORWARD) {
                rate_sp = pw->rate_x;
            }
            if (pw->pl_io_buff.new & KEY_BACK) {
                rate_sp = -pw->rate_x;
            }
        } else if (pw->timer0) {
            rate_sp = pw->rate_x;
        } else {
            rate_sp = -pw->rate_x;
        }
        pw->disp_pos.xx.l += rate_sp;
        pl_char_move(pw);
    } else {
        pw->routine_3++;
    }
}

static void pl04_sp4(PLW *pw)
{
    static void (*pl04_sp4_tbl[4])(PLW *) = {
        pl04_sp40,
        pl04_sp31,
        pl04_sp32,
        pl_suki_move,
    };

    pl04_sp4_tbl[pw->routine_3](pw);
}

static void pl04_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    super_add(pw, 4);
    pw->rate_x = -0x10000;
    pl_char_set(pw, 2, 12);
}

/* the Final Atomic Buster: the grab, then slams, more at the higher levels */
static void pl04_sp5(PLW *pw)
{
    static void (*pl04_sp5_tbl[12])(PLW *) = {
        pl04_sp50,
        pl04_sp51,
        pl04_sp52,
        pl04_sp53,
        pl04_sp54,
        pl04_sp55,
        pl04_sp56,
        pl04_sp57,
        pl04_sp58,
        pl04_sp59,
        pl04_sp5a,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl04_sp5_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl04_sp50(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pl_rate_clr(pw);
    pl_char_set(pw, 2, 13);
    combo_calc(pw);
    PL04_LW(pw)->fall_se_flag = 0;
}

static void pl04_sp51(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -19, 90);
        if (pw->atck_level == 0) {
            CpSnd_pl_vo_Req(pw, 30);
        } else {
            CpSnd_pl_vo_Req(pw, 29);
        }
    }
    pl_char_move(pw);
}

/* out of reach, the miss */
static void pl04_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->pl_special_req = 0;
        super_time_set(pw);
        if (catch_check(pw, 68) == 1) {
            ok_catch(pw);
            pw->routine_3++;
            pl_char_set(pw, 2, 14);
            pl_catch_sd(pw);
        } else {
            pl_char_set(pw, 2, 21);
            pw->routine_3 = 11;
        }
    }
}

/* by level: the jump's speed up and its change per frame */
static int sp5_rate_t[6] = {
    0x98000, -0x8000,
    0xAC000, -0x6000,
    0xAC000, -0x6000,
};

/* by level: the damage of each slam */
static unsigned char sp5_hit_dt_t[12] = {
    0x63, 0x00, 0x00, 0x68,
    0x64, 0x66, 0x00, 0x69,
    0x65, 0x67, 0x6B, 0x6A,
};

static void pl04_sp53(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 2) {
        pw->trans.chr01 = 0;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 88;
        } else {
            pw->disp_pos.xx.w.h += -88;
        }
    }
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        catch_dm_calc(pw, sp5_hit_dt_t[pw->atck_level * 4]);
        CpSnd_cm_vo_Req(pw, 52);
        ef_sp_gr_hit_set(pw, -80, 0);
        if (pw->atck_level == 0) {
            CpSnd_pl_vo_Req(pw, 31);
        } else {
            CpSnd_pl_vo_Req(pw, 30);
        }
    }
    if (pw->trans.seq_type < 0) {
        pw->rate_y = sp5_rate_t[pw->atck_level * 2];
        pw->rate_gy = sp5_rate_t[pw->atck_level * 2 + 1];
        rate_x_dir(pw);
        if (pw->atck_level == 0) {
            pw->routine_3 = 5;
            pl_char_set(pw, 2, 16);
        } else {
            pw->routine_3++;
            pl_char_set(pw, 2, 15);
        }
    }
}

static void pl04_sp54(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 2) {
        pw->trans.chr01 = 0;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 88;
        } else {
            pw->disp_pos.xx.w.h += -88;
        }
    }
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        catch_dm_calc(pw, sp5_hit_dt_t[pw->atck_level * 4 + 1]);
        CpSnd_cm_vo_Req(pw, 52);
        CpSnd_pl_vo_Req(pw, 31);
        ef_sp_gr_hit_set(pw, -80, 0);
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 16);
        pw->rate_y = sp5_rate_t[pw->atck_level * 2];
        pw->rate_gy = sp5_rate_t[pw->atck_level * 2 + 1];
        rate_x_dir(pw);
        pl_jump_sd(pw);
    }
}

static void pl04_sp55(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (pw->atck_level != 2 && PL04_LW(pw)->fall_se_flag == 0 && pw->rate_y < 0) {
        CpSnd_pl_vo_Req(pw, 33);
        PL04_LW(pw)->fall_se_flag = 1;
    }
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        ef_sp_gr_hit_set(pw, -32, 0);
        if (pw->atck_level != 2) {
            pw->routine_3 = 8;
            pl_char_set(pw, 2, 18);
            catch_dm_calc(pw, sp5_hit_dt_t[pw->atck_level * 4 + 3]);
            CpSnd_cm_vo_Req(pw, 53);
        } else {
            pw->routine_3++;
            pl_char_set(pw, 2, 17);
            catch_dm_calc(pw, sp5_hit_dt_t[pw->atck_level * 4 + 2]);
            CpSnd_cm_vo_Req(pw, 53);
            CpSnd_pl_vo_Req(pw, 32);
        }
    }
}

static void pl04_sp56(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 16);
        pw->rate_y = 0xA8000;
        pw->rate_gy = -0x4000;
        pl_jump_sd(pw);
    }
}

static void pl04_sp57(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (PL04_LW(pw)->fall_se_flag == 0 && pw->rate_y < 0) {
        CpSnd_pl_vo_Req(pw, 33);
        PL04_LW(pw)->fall_se_flag = 1;
        pw->rate_gy = -0xC000;
    }
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->routine_3++;
        catch_dm_calc(pw, sp5_hit_dt_t[pw->atck_level * 4 + 3]);
        CpSnd_cm_vo_Req(pw, 53);
        ef_sp_gr_hit_set(pw, -32, 0);
        if (pw->atck_level == 2) {
            cam_shake_set(1);
            pl_char_set(pw, 2, 20);
        } else {
            pl_char_set(pw, 2, 18);
        }
    }
}

static void pl04_sp58(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
        catch_out(pw, 98);
        pw->rate_x = 0x48000;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
    }
}

static void pl04_sp59(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 19);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl04_sp5a(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    }
}

/* the Flying Powerbomb: a hop forward to grab, then the jump and the slam */
static void pl04_sp6(PLW *pw)
{
    static void (*pl04_sp6_tbl[9])(PLW *) = {
        pl04_sp60,
        pl04_sp61,
        pl04_sp62,
        pl04_sp63,
        pl04_sp64,
        pl04_sp65,
        pl04_sp66,
        pl04_sp67,
        pl04_sp68,
    };

    pl04_sp6_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl04_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, pw->atck_level + 22);
}

/* by level: the hop's speed and its change per frame */
static int sp61_rate_t[6] = {
    0x30000, -0x800,
    0x38000, -0x800,
    0x40000, -0x800,
};

/* by level: the frames the hop can grab in */
static unsigned char sp6_time_t[3] = { 24, 25, 32 };

static void pl04_sp61(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 != 0) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->rate_x = sp61_rate_t[pw->atck_level * 2];
        pw->rate_gx = sp61_rate_t[pw->atck_level * 2 + 1];
        rate_x_dir(pw);
        pw->timer0 = sp6_time_t[pw->atck_level];
    }
}

static void pl04_sp62(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (catch_check(pw, 88) == 1) {
        pw->routine_3++;
        ok_catch(pw);
        super_add(pw, 8);
        pl_catch_sd(pw);
        CpSnd_pl_vo_Req(pw, 8);
        pl_char_set(pw, 2, 28);
    } else if (pw->timer0-- == 0) {
        pw->routine_3 = 8;
        pl_rate_clr_x(pw);
        pl_char_set(pw, 2, pw->atck_level + 25);
    }
}

/* by level: the jump's speeds, x and y and their changes per frame */
static int sp63_rate_t[12] = {
    0x38000, 0, 0x80000, -0x6C00,
    0x40000, 0, 0x88000, -0x6E00,
    0x48000, 0, 0x90000, -0x7000,
};

/* by level: the fall's change of speed per frame */
static int sp64_rate_t[3] = { -0x12000, -0x15000, -0x18000 };

static void pl04_sp63(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
        CpSnd_pl_vo_Req(pw, 29);
        pl_jump_sd(pw);
        pw->rate_x = sp63_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp63_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp63_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp63_rate_t[pw->atck_level * 4 + 3];
        rate_x_dir(pw);
    }
}

static void pl04_sp64(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_gy = sp64_rate_t[pw->atck_level];
    }
}

static void pl04_sp65(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 29);
        catch_dm_calc(pw, pw->atck_level + 89);
        ef_sp_gr_hit_set(pw, -80, 0);
        pl_down3_sd(pw);
    }
}

/* by level: the opponent thrown away, x and y and their changes per frame */
static int sp66_rate_t[12] = {
    -0x38000, 0, 0x80000, -0x8000,
    -0x40000, 0, 0x80000, -0x8000,
    -0x48000, 0, 0x80000, -0x8800,
};

static void pl04_sp66(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
        catch_out(pw, 88);
        pw->rate_x = sp66_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp66_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp66_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp66_rate_t[pw->atck_level * 4 + 3];
        rate_x_dir(pw);
    }
}

static void pl04_sp67(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 30);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl04_sp68(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the Atomic Suplex: the grab, a knee, the jump and the slam */
static void pl04_sp7(PLW *pw)
{
    static void (*pl04_sp7_tbl[9])(PLW *) = {
        pl04_sp70,
        pl04_sp71,
        pl04_sp72,
        pl04_sp73,
        pl04_sp74,
        pl04_sp75,
        pl04_sp76,
        pl04_sp77,
        pl04_sp78,
    };

    pl04_sp7_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl04_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, pw->atck_level + 22);
}

/* out of reach, it becomes the Flying Powerbomb */
static void pl04_sp71(PLW *pw)
{
    int hani_x = 80;

    if (pw->no_catch_cnt) {
        hani_x = 81;
    }
    if (catch_check(pw, hani_x) == 1) {
        pw->routine_3++;
        super_add(pw, 8);
        ok_catch(pw);
        pl_catch_sd(pw);
        CpSnd_pl_vo_Req(pw, 8);
        pl_char_set(pw, 2, 31);
    } else {
        pw->routine_3 = 0;
        pw->pl_sp_kind = 6;
    }
}

static void pl04_sp72(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        catch_dm_calc(pw, pw->atck_level + 82);
        pl_down3_sd(pw);
        ef_sp_gr_hit_set(pw, -80, 0);
    }
    if (pw->trans.chr01 == 2) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        if (!pw->pl_chr_dir) {
            pw->disp_pos.xx.w.h += -96;
        } else {
            pw->disp_pos.xx.w.h += 96;
        }
    }
}

/* by level: the jump's speeds, x and y and their changes per frame */
static int sp73_rate_t[12] = {
    0x24000, 0, 0x90000, -0x8000,
    0x24000, 0, 0xA0000, -0x8000,
    0x24000, 0, 0xB0000, -0x8800,
};

/* by level: the fall's change of speed per frame */
static int sp74_rate_t[3] = { -0x9000, -0x10800, -0x18000 };

static void pl04_sp73(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 3) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        CpSnd_pl_vo_Req(pw, 28);
        pw->rate_x = sp73_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp73_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp73_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp73_rate_t[pw->atck_level * 4 + 3];
        rate_x_dir(pw);
    }
}

static void pl04_sp74(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->rate_gy = sp74_rate_t[pw->atck_level];
        pl_char_set(pw, 2, 32);
    }
}

static void pl04_sp75(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 33);
        catch_dm_calc(pw, pw->atck_level + 85);
        pl_down4_sd(pw);
        ef_sp_gr_hit_set(pw, -48, 0);
    }
}

/* by level: the opponent thrown away, x and y and their changes per frame */
static int sp76_rate_t[12] = {
    0x40000, 0, 0x70000, -0x8000,
    0x44000, 0, 0x70000, -0x8000,
    0x48000, 0, 0x70000, -0x8000,
};

static void pl04_sp76(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
        catch_out(pw, 80);
        pw->rate_x = sp76_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp76_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp76_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp76_rate_t[pw->atck_level * 4 + 3];
        rate_x_dir(pw);
    }
}

static void pl04_sp77(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 34);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl04_sp78(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    }
}

/* the Aerial Russian Slam: a jump to grab in the air, then slams, more at the higher levels */
static void pl04_sp8(PLW *pw)
{
    static void (*pl04_sp8_tbl[16])(PLW *) = {
        pl04_sp80,
        pl04_sp81,
        pl04_sp82,
        pl04_sp83,
        pl04_sp84,
        pl04_sp85,
        pl04_sp86,
        pl04_sp87,
        pl04_sp88,
        pl04_sp89,
        pl04_sp8a,
        pl04_sp8b,
        pl04_sp8c,
        pl04_sp8d,
        pl04_sp8e,
        pl04_sp8f,
    };

    pw->routine_2 = 8;
    pl04_sp8_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl04_sp80(PLW *pw)
{
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 35);
    combo_calc(pw);
    pw->routine_3++;
}

static void pl04_sp81(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 1) {
        pw->routine_3 = 15;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -71, 59);
    }
}

/* by level: the jump's speeds, x and y and their changes per frame */
static int sp8_rate_t[12] = {
    0x30000, -0x1000, 0x78000, -0x5000,
    0x60000, -0x2000, 0x78000, -0x5000,
    0xA0000, -0x4000, 0x78000, -0x5000,
};

/* the jump, once the freeze has ended */
static void pl04_sp8f(PLW *pw)
{
    pl_char_move(pw);
    if (pw->pl_special_req == 1 && pw->trans.chr00 == 0) {
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        pw->routine_3 = 2;
        pw->jump_flag = 1;
        CpSnd_pl_vo_Req(pw, 34);
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        pw->rate_x = sp8_rate_t[pw->atck_level * 4];
        pw->rate_gx = sp8_rate_t[pw->atck_level * 4 + 1];
        pw->rate_y = sp8_rate_t[pw->atck_level * 4 + 2];
        pw->rate_gy = sp8_rate_t[pw->atck_level * 4 + 3];
        rate_x_dir(pw);
    }
}

/* the grab in the air: the level decides how many slams follow */
static void pl04_sp82(PLW *pw)
{
    PLW *em = pw->vs_player;
    int char_no;

    pl_jump_sub(pw);
    if (em->jump_flag && jp_catch_check(pw, 92)) {
        ok_catch(pw);
        pl_catch_sd(pw);
        pw->pl_chr_dir = (pw->pl_chr_dir + 1) & 1;
        pw->chr_dir = (pw->pl_chr_dir + 1) & 1;
        switch (pw->atck_level) {
        case 0:
            pw->routine_3 = 5;
            char_no = 36;
            break;
        case 1:
            pw->routine_3 = 7;
            char_no = 39;
            break;
        case 2:
            pw->routine_3 = 12;
            pl_kiai_vc(pw);
            char_no = 42;
            break;
        default:
            break;
        }
        pl_char_set(pw, 2, char_no);
        return;
    }
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 37);
        pw->rate_gx = 0;
    }
}

/* missed: the fall */
static void pl04_sp83(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 49);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl04_sp84(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* level 1: the opponent thrown off in the air */
static void pl04_sp85(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        catch_out(pw, 93);
        CpSnd_pl_vo_Req(pw, 35);
    }
}

static void pl04_sp86(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3 = 3;
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 37);
        pl_rate_clr(pw);
        pw->rate_y = 0;
        pw->rate_gy = -0x5000;
    }
}

/* level 2: down with the opponent, slammed, and thrown away */
static void pl04_sp87(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_rate_clr(pw);
        pw->rate_y = 0;
        pw->rate_gy = -0x5000;
    }
}

static void pl04_sp88(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 40);
        catch_dm_calc(pw, 94);
        CpSnd_cm_vo_Req(pw, 52);
        CpSnd_pl_vo_Req(pw, 35);
        ef_sp_gr_hit_set(pw, 0, 0);
    }
}

static void pl04_sp89(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        catch_out(pw, 95);
        pw->rate_x = 0x40000;
        pw->rate_gx = 0x1000;
        pw->rate_y = 0x48000;
        pw->rate_gy = -0x5000;
        rate_x_dir(pw);
    }
}

static void pl04_sp8a(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 41);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl04_sp8b(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pw->pl_chr_dir ^= 1;
        pl_to_normal(pw);
    }
}

/* level 3: slammed, then thrown off from the slam */
static void pl04_sp8c(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
    }
}

static void pl04_sp8d(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 43);
        catch_dm_calc(pw, 96);
        CpSnd_cm_vo_Req(pw, 53);
        CpSnd_pl_vo_Req(pw, 35);
        ef_sp_gr_hit_set(pw, -64, 0);
    }
}

static void pl04_sp8e(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 3) {
        pw->trans.chr01 = 0;
        pw->routine_3 = 3;
        catch_out(pw, 97);
        pw->rate_x = -0x40000;
        pw->rate_gx = 0x1000;
        pw->rate_y = 0x48000;
        pw->rate_gy = -0x5000;
        rate_x_dir(pw);
    }
}

/* the EX Banishing Flat */
static void pl04_sp9(PLW *pw)
{
    static void (*pl04_sp9_tbl[4])(PLW *) = {
        pl04_sp90,
        pl04_sp91,
        pl04_sp92,
        pl_suki_move,
    };

    pl04_sp9_tbl[pw->routine_3](pw);
}

static void pl04_sp90(PLW *pw)
{
    pw->routine_3++;
    pw->atck_level = 0;
    pl_char_set(pw, 2, 48);
}

static void pl04_sp91(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->routine_3++;
        pshl04_set(pw, 0, 0);
    }
    sp6_pos_sub(pw);
}

static void pl04_sp92(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 4) {
        pw->routine_3++;
    }
    sp6_pos_sub(pw);
}

void pl04_nage(PLW *pw)
{
    static void (*pl04_nage_tbl[2])(PLW *) = {
        pl04_nage_int,
        pl04_nage_mov,
    };

    pl04_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

/* the throw chosen by the stick: 0 the slam behind, 1 the leap forward, 2 the hold */
static void pl04_nage_int(PLW *pw)
{
    pw->routine_3++;
    PL04_LW(pw)->move_step = 0;
    CpSnd_pl_vo_Req(pw, 8);
    if (!pw->nage_status) {
        pw->chr_dir = pw->pl_chr_dir;
        if (pw->atck_lever & KEY_FORWARD) {
            pw->type = 1;
            pl_char_set(pw, 2, 44);
        } else {
            pw->chr_dir ^= 1;
            pw->type = 0;
            pl_char_set(pw, 2, 45);
        }
    } else {
        pw->type = 2;
        pl_char_set(pw, 2, 46);
        pw->timer = 180;
        pw->timer0 = 0;
        pw->timer1 = 0;
    }
}

static void pl04_nage_mov(PLW *pw)
{
    static void (*pl04_nage_mov_tbl[3])(PLW *) = {
        nage_jman,
        nage_pdrive,
        nage_kami,
    };

    pl04_nage_mov_tbl[pw->type](pw);
}

/* the slam behind */
static void nage_jman(PLW *pw)
{
    if (!PL04_LW(pw)->move_step) {
        pl_char_move(pw);
        if (pw->trans.chr01 == 1) {
            pw->trans.chr01 = 0;
            PL04_LW(pw)->move_step++;
            catch_out(pw, 70);
        }
        if (pw->trans.chr01 == 2) {
            pw->trans.chr01 = 0;
            catch_dm_calc(pw, 108);
            CpSnd_cm_vo_Req(pw, 52);
            ef_sp_gr_hit_set(pw, -128, 0);
        }
    } else {
        pl_suki_move(pw);
    }
}

/* the leap forward and the slam */
static void nage_pdrive(PLW *pw)
{
    static void (*nage_pdrive_tbl[5])(PLW *) = {
        nage_pdrive00,
        nage_pdrive01,
        nage_pdrive02,
        nage_pdrive03,
        pl_suki_move,
    };

    nage_pdrive_tbl[PL04_LW(pw)->move_step](pw);
}

static void nage_pdrive00(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 != 0) {
        PL04_LW(pw)->move_step++;
        pw->jump_flag = 1;
        pw->rate_x = 0x40000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x48000;
        pw->rate_gy = -0x5000;
        rate_x_dir(pw);
        pl_jump_sd(pw);
    }
}

static void nage_pdrive01(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        PL04_LW(pw)->move_step++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 6);
        catch_dm_calc(pw, 114);
        CpSnd_pl_vo_Req(pw, 9);
        CpSnd_cm_vo_Req(pw, 52);
        ef_sp_gr_hit_set(pw, -48, 0);
    }
}

static void nage_pdrive02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->trans.chr01 = 0;
        PL04_LW(pw)->move_step++;
        catch_out(pw, 70);
        pl_jump_sd(pw);
        pw->jump_flag = 1;
        pw->rate_x = -0x30000;
        pw->rate_gx = 0x1000;
        pw->rate_y = 0x38000;
        pw->rate_gy = -0x5000;
        rate_x_dir(pw);
    }
}

static void nage_pdrive03(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        PL04_LW(pw)->move_step++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 7);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* the hold: a hit each time, until it ends or the opponent breaks out */
static void nage_kami(PLW *pw)
{
    static void (*nage_kami_tbl[2])(PLW *) = {
        nage_kami00,
        nage_kami01,
    };

    nage_kami_tbl[PL04_LW(pw)->move_step](pw);
}

static void nage_kami00(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -68, 89);
        CpSnd_cm_vo_Req(pw, 20);
        if (!pw->timer0) {
            pw->timer0 = 1;
            catch_dm_calc3(pw, 109);
        } else {
            catch_dm_calc3(pw, 110);
        }
        if (em->damage_new <= 0 || pw->timer1 != 0) {
            PL04_LW(pw)->move_step++;
            pl_char_set(pw, 2, 47);
        }
    }
    pl_furi_check(pw);
    if (pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
}

static void nage_kami01(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_out(pw, 117);
        CpSnd_cm_vo_Req(pw, 20);
        ef_phit_set(pw, -68, 89);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        em->muteki_flag = 1;
    }
}
