/* Rose: win pose, entrance, normal and jumping attacks, special moves and super combos, and throw. Each move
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
#include "pl13.h"
#include "pshl13.h"
#include "efct13.h"

static void pl13_win0(PLW *pw);
static void pl13_win1(PLW *pw);
static void pl13_win2(PLW *pw);
static void pl13_win3(PLW *pw);
static void pl13_appear0(PLW *pw);
static void pl13_appear1(PLW *pw);
static void pl13_nml_p00(PLW *pw);
static void pl13_nml_k00(PLW *pw);
static void pl13_nml_k02(PLW *pw);
static void pl13_sit_p00(PLW *pw);
static void pl13_sit_k00(PLW *pw);
static void pl13_sit_k02(PLW *pw);
static void pl13_sit_k03(PLW *pw);
static void pl13_jatck00(PLW *pw);
static int cmd_23623p_ck(PLW *pw);
static int cmd_214214p_ck(PLW *pw);
static int cmd_41236p_ck(PLW *pw);
static int cmd_214p_ck(PLW *pw);
static int cmd_623p_ck(PLW *pw);
static int cmd_236k_ck(PLW *pw);
static int cmd_taunt_ck(PLW *pw);
static int cmd_gc_p_ck(PLW *pw);
static int cmd_gc_k_ck(PLW *pw);
static void pl13_sp0(PLW *pw);
static void pl13_sp00(PLW *pw);
static void pl13_sp01(PLW *pw);
static void pl13_sp02(PLW *pw);
static void pl13_sp1(PLW *pw);
static void pl13_sp10(PLW *pw);
static void pl13_sp11(PLW *pw);
static void pl13_sp12(PLW *pw);
static void pl13_sp2(PLW *pw);
static void pl13_sp20(PLW *pw);
static void pl13_sp21(PLW *pw);
static void pl13_sp22(PLW *pw);
static void pl13_sp23(PLW *pw);
static void pl13_sp24(PLW *pw);
static void pl13_sp25(PLW *pw);
static void pl13_sp26(PLW *pw);
static void pl13_sp27(PLW *pw);
static void pl13_sp28(PLW *pw);
static void pl13_sp3(PLW *pw);
static void pl13_sp30(PLW *pw);
static void pl13_sp31(PLW *pw);
static void pl13_sp32(PLW *pw);
static void pl13_sp33(PLW *pw);
static void pl13_sp4(PLW *pw);
static void pl13_sp40(PLW *pw);
static void pl13_sp5(PLW *pw);
static void pl13_sp50(PLW *pw);
static void pl13_sp51(PLW *pw);
static void pl13_sp52(PLW *pw);
static void pl13_sp53(PLW *pw);
static void pl13_sp54(PLW *pw);
static void pl13_sp55(PLW *pw);
static void pl13_sp56(PLW *pw);
static void pl13_sp57(PLW *pw);
static void pl13_sp58(PLW *pw);
static void pl13_sp59(PLW *pw);
static void pl13_sp6(PLW *pw);
static void pl13_sp60(PLW *pw);
static void pl13_sp61(PLW *pw);
static void pl13_sp62(PLW *pw);
static void pl13_sp7(PLW *pw);
static void pl13_sp70(PLW *pw);
static void pl13_sp71(PLW *pw);
static void pl13_sp72(PLW *pw);
static void pl13_sp73(PLW *pw);
static void pl13_sp74(PLW *pw);
static void pl13_sp75(PLW *pw);
static void pl13_sp8(PLW *pw);
static void pl13_sp80(PLW *pw);
static void pl13_sp81(PLW *pw);
static void pl13_nage0(PLW *pw);
static void pl13_nage1(PLW *pw);
static void pl13_nage2(PLW *pw);
static void pl13_nage3(PLW *pw);
static void pl13_nage4(PLW *pw);
static void pl13_jnage0(PLW *pw);
static void pl13_jnage1(PLW *pw);
static void pl13_jnage2(PLW *pw);
static void pl13_jnage3(PLW *pw);
static void pl13_jnage4(PLW *pw);

void pl13_init(PLW *pw)
{
    efct13_set(pw);
}

/* The win pose */

void pl13_win(PLW *pw)
{
    static void (*pl13_win_tbl[4])(PLW *) = { pl13_win0, pl13_win1, pl13_win2, pl13_win3 };

    pl13_win_tbl[pw->routine_3](pw);
}

static void pl13_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl13_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

/* pose 4 always faces the same way */
static void pl13_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 2, 4, 5, 0, 2 };
    unsigned char pose;

    pw->routine_3++;
    pose = win_chr_tbl[pw->win_pause_no];
    pl_char_set(pw, 0, pose + 44);
    if (pose == 4) {
        pw->chr_dir = 0;
    }
}

static void pl13_win3(PLW *pw)
{
    score_wait_wait(pw);
}

/* The entrance */

void pl13_appear(PLW *pw)
{
    static void (*pl13_appear_tbl[2])(PLW *) = { pl13_appear0, pl13_appear1 };

    pl13_appear_tbl[pw->routine_3](pw);
}

static void pl13_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 36);
}

static void pl13_appear1(PLW *pw)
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

void pl13_atck(PLW *pw)
{
    static void (*pl13_np_tbl[2])(PLW *) = { pl13_nml_p00, pl_atck_move };
    static void (*pl13_nk_tbl[3])(PLW *) = { pl13_nml_k00, pl_atck_move, pl13_nml_k02 };
    static void (*pl13_sp_tbl[2])(PLW *) = { pl13_sit_p00, pl_atck_move };
    static void (*pl13_sk_tbl[4])(PLW *) = { pl13_sit_k00, pl_atck_move, pl13_sit_k02, pl13_sit_k03 };
    static void (*pl13_jatck_tbl[1])(PLW *) = { pl13_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl13_np_tbl[pw->routine_3](pw);
        } else {
            pl13_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl13_sp_tbl[pw->routine_3](pw);
        } else {
            pl13_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl13_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches: near or far by the distance to the opponent */
static void pl13_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 48) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->em_target_dist < 56) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->em_target_dist < 40) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the standing kicks: near or far by the distance to the opponent; the near medium kick ends in a landing */
static void pl13_nml_k00(PLW *pw)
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
        break;
    case 1:
        if (pw->em_target_dist < 56) {
            pw->routine_3 = 2;
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        pl_atck_nml(pw, chr_no);
        break;
    case 2:
        if (pw->em_target_dist < 40) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        pl_atck_nml(pw, chr_no);
        break;
    }
}

static void pl13_nml_k02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr00) {
            pw->trans.chr00 = 0;
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
    }
}

static void pl13_sit_p00(PLW *pw)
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

/* the crouching kicks; the medium one with the lever forward slides */
static void pl13_sit_k00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 15);
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            pl_atck_nml(pw, 30);
        } else {
            pl_atck_nml(pw, 16);
        }
        break;
    case 2:
        pl_atck_nml(pw, 17);
        break;
    }
}

static void pl13_sit_k02(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = 0xD0000;
        pw->rate_gx = -0xD000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl13_sit_k03(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->routine_3 = 1;
        pw->rate_gx = 0;
    }
    pl_char_move(pw);
}

static void pl13_jatck00(PLW *pw)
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

void pl13_jatck_set(PLW *pw)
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

void pl13_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_23623p_ck(pw)) {
            return;
        }
        if (cmd_214214p_ck(pw)) {
            return;
        }
        if (cmd_41236p_ck(pw)) {
            return;
        }
        if (cmd_214p_ck(pw)) {
            return;
        }
        if (cmd_623p_ck(pw)) {
            return;
        }
        if (cmd_236k_ck(pw)) {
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

/* super combo 5, the catching leap */
inline static int cmd_23623p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_23623p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 6, the type 2 shot: one at a time */
inline static int cmd_214214p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (cmd_214214p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 1, the type 0 shot: one at a time */
inline static int cmd_41236p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_41236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 0, the type 1 strike */
inline static int cmd_214p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 2, the catching jump */
inline static int cmd_623p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 3, the slide */
inline static int cmd_236k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_236k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the taunt */
inline static int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel, punch: unless a shot of its own hit, the opponent's hit stop ends */
inline static int cmd_gc_p_ck(PLW *pw)
{
    PLW *em = pw->vs_player;
    COM_WORK *cw = &pw->command_work[7];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        if (pw->shl_hit_flag == 0) {
            em->hs_timer2 = 0;
        }
        return 1;
    }
    return 0;
}

/* the guard cancel, kick */
inline static int cmd_gc_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (pw->gc_atck_flag == 1 && cmd_412k_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

/* Whether the computer's special move can go on. Its move 9 is super combo 5. */
int em13_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 2:
    case 4:
        pw->pl_atck_flag = 0;
    case 0:
    case 3:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 1:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return 1;
        }
        break;
    case 6:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 9:
        pw->pl_sp_kind = 5;
    case 5:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    }
    return 0;
}

void em13_special(PLW *pw)
{
    pl13_special(pw);
}

/* inlined into em13_special, and kept whole for the move table */
#pragma auto_inline on
void pl13_special(PLW *pw)
{
    static void (*pl13_sp_tbl[10])(PLW *) = {
        pl13_sp0, pl13_sp1, pl13_sp2, pl13_sp3, pl13_sp4, pl13_sp5, pl13_sp6, pl13_sp7, pl13_sp8, pl13_sp5,
    };

    pl13_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* The special moves and super combos */

/* special move 0: the type 1 strike */
static void pl13_sp0(PLW *pw)
{
    static void (*pl13_sp0_tbl[3])(PLW *) = { pl13_sp00, pl13_sp01, pl13_sp02 };

    pl13_sp0_tbl[pw->routine_3](pw);
}

static void pl13_sp00(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 4);
}

static void pl13_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl13_set(pw, 1);
        pw->pl_shl_cnt++;
    }
}

static void pl13_sp02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* special move 1: the type 0 shot */
static void pl13_sp1(PLW *pw)
{
    static void (*pl13_sp1_tbl[3])(PLW *) = { pl13_sp10, pl13_sp11, pl13_sp12 };

    pl13_sp1_tbl[pw->routine_3](pw);
}

static void pl13_sp10(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 13);
}

static void pl13_sp11(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl13_set(pw, 0);
        pw->pl_shl_cnt++;
    }
    pl_char_move(pw);
}

static void pl13_sp12(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* special move 2: a jump that catches the opponent in the air and throws it down */
static void pl13_sp2(PLW *pw)
{
    static void (*pl13_sp2_tbl[9])(PLW *) = {
        pl13_sp20, pl13_sp21, pl13_sp22, pl13_sp23, pl13_sp24, pl13_sp25, pl13_sp26, pl13_sp27, pl13_sp28,
    };

    pl13_sp2_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl13_sp20(PLW *pw)
{
    pw->routine_3++;
    PL13_LW(pw)->shake_req = 0;
    pw->jump_flag = 1;
    pl_char_set(pw, 2, 7);
}

static void pl13_sp21(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->rate_gx = -0x8000;
        pw->rate_gy = -0x6000;
        switch (pw->atck_level) {
        default:
            pw->rate_x = 0x80000;
            pw->rate_y = 0x80000;
            break;
        case 1:
            pw->rate_x = 0xC0000;
            pw->rate_y = 0x88000;
            break;
        case 2:
            pw->rate_x = 0xE0000;
            pw->rate_y = 0x90000;
            break;
        }
        rate_x_dir(pw);
        pl_char_set(pw, 2, 8);
    } else {
        pl_char_move(pw);
    }
}

/* rising: it catches the opponent if it can, else falls from the top */
static void pl13_sp22(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->rate_y < 0) {
        pw->routine_3 = 7;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pl_char_set(pw, 2, 11);
    } else if (pw->trans.chr01) {
        pl_char_move(pw);
    } else if (jp_catch_check(pw, 55)) {
        pw->routine_3++;
        PL13_LW(pw)->shake_req = 1;
        pw->timer0 = 4;
        super_add(pw, 8);
        ok_catch(pw);
        pl_catch_sd(pw);
        pl_char_set(pw, 2, 9);
    } else {
        pl_char_move(pw);
    }
}

/* the hold: a quarter of the speed after timer0 runs out */
static void pl13_sp23(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->rate_x >>= 2;
        pw->rate_gx >>= 2;
        pw->rate_y >>= 2;
        pw->rate_gy >>= 2;
    }
}

static void pl13_sp24(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 10);
    }
}

static void pl13_sp25(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        catch_out(pw, 55);
        pw->hit_flag = 1;
        pw->rate_x = 0x20000;
        pw->rate_gx = 0;
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x4000;
        rate_x_dir(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_sp26(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (PL13_LW(pw)->shake_req && em->jump_flag == 0) {
        PL13_LW(pw)->shake_req = 0;
        cam_shake_set(0);
    }
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 11);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_sp27(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (PL13_LW(pw)->shake_req && em->jump_flag == 0) {
        PL13_LW(pw)->shake_req = 0;
        cam_shake_set(0);
    }
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 12);
    }
}

static void pl13_sp28(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* special move 3: the slide */
static void pl13_sp3(PLW *pw)
{
    static void (*pl13_sp3_tbl[4])(PLW *) = { pl13_sp30, pl13_sp31, pl13_sp32, pl13_sp33 };

    pl13_sp3_tbl[pw->routine_3](pw);
}

static void pl13_sp30(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pw->rate_y = 0;
    pw->rate_gy = 0;
    switch (pw->atck_level) {
    default:
        pw->timer0 = 30;
        pw->rate_x = 0x20000;
        pw->rate_gx = -0x2000;
        break;
    case 1:
        pw->timer0 = 40;
        pw->rate_x = 0x30000;
        pw->rate_gx = -0x3000;
        break;
    case 2:
        pw->timer0 = 50;
        pw->rate_x = 0x50000;
        pw->rate_gx = -0x5000;
        break;
    }
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 16);
}

/* the run-up: the animation's chr01 steps it forward */
static void pl13_sp31(PLW *pw)
{
    pw->timer0--;
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
    } else if (pw->trans.chr01 & 0x7F) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += pw->trans.chr01;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr01;
        }
    }
    pw->trans.chr01 = 0;
}

static void pl13_sp32(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 19);
    } else {
        pl_rate_add_x(pw);
        if (pw->rate_x == 0) {
            pw->rate_gx = 0;
        }
    }
    pl_char_move(pw);
}

static void pl13_sp33(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the taunt, with one of two voices */
static void pl13_sp4(PLW *pw)
{
    static void (*pl13_sp4_tbl[2])(PLW *) = { pl13_sp40, pl_suki_move };

    pl13_sp4_tbl[pw->routine_3](pw);
}

static void pl13_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 22);
    switch (Rnd() & 1) {
    case 0:
        CpSnd_pl_vo_Req(pw, 16);
        break;
    case 1:
        CpSnd_pl_vo_Req(pw, 30);
        break;
    }
}

/* super combo 5: a leap that catches the opponent in the air, as special move 2 does */
static void pl13_sp5(PLW *pw)
{
    static void (*pl13_sp5_tbl[10])(PLW *) = {
        pl13_sp50, pl13_sp51, pl13_sp52, pl13_sp53, pl13_sp54, pl13_sp55, pl13_sp56, pl13_sp57, pl13_sp58, pl13_sp59,
    };

    pw->routine_2 = 8;
    pl13_sp5_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl13_sp50(PLW *pw)
{
    pw->routine_3++;
    PL13_LW(pw)->shake_req = 0;
    pw->atck_level = 0;
    combo_calc(pw);
    if (pw->pl_sp_kind == 5) {
        pl_char_set(pw, 2, 33);
    } else {
        pl_char_set(pw, 2, 32);
    }
}

/* the screen stops for the super combo while chr01 is set */
static void pl13_sp51(PLW *pw)
{
    pl_char_move(pw);
    if (!pw->trans.chr01) {
        pw->routine_3++;
        super_time_set(pw);
        pw->pl_special_req = 0;
        pw->hit_flag = 0;
    } else if (pw->trans.chr01 != 2) {
        pw->trans.chr01 = 2;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -31, 46);
    }
}

/* the leap; after a hit it heads for the opponent */
static void pl13_sp52(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x80000;
        pw->rate_gx = -0x8000;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x6000;
        rate_x_dir(pw);
        if (pw->hit_flag == 1) {
            pw->rate_x = (em->disp_pos.xx.l - pw->disp_pos.xx.l) >> 4;
            pw->rate_gx = 0;
        }
        pl_char_set(pw, 2, 35);
    }
}

/* rising: it catches the opponent if it is in the air, else falls from the top */
static void pl13_sp53(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->rate_y < 0) {
        pw->routine_3 = 8;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pl_char_set(pw, 2, 11);
        return;
    }
    pl_char_move(pw);
    if (pw->trans.chr01 == 0 && em->jump_flag && dm_catch_check1(pw, 59)) {
        pw->routine_3++;
        PL13_LW(pw)->shake_req = 1;
        pw->timer0 = 4;
        ok_catch(pw);
        pl_catch_sd(pw);
        pl_char_set(pw, 2, 9);
    }
}

/* the hold: a quarter of the speed after timer0 runs out */
static void pl13_sp54(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->rate_x >>= 2;
        pw->rate_gx >>= 2;
        pw->rate_y >>= 2;
        pw->rate_gy >>= 2;
    }
}

static void pl13_sp55(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 10);
    }
}

static void pl13_sp56(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
        catch_out(pw, 59);
        pw->hit_flag = 1;
        pw->rate_x = 0x20000;
        pw->rate_gx = 0;
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x4000;
        rate_x_dir(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_sp57(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (PL13_LW(pw)->shake_req && em->jump_flag == 0) {
        PL13_LW(pw)->shake_req = 0;
        cam_shake_set(0);
    }
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 11);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_sp58(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (PL13_LW(pw)->shake_req && em->jump_flag == 0) {
        PL13_LW(pw)->shake_req = 0;
        cam_shake_set(0);
    }
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 12);
    }
}

static void pl13_sp59(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* super combo 6: the type 2 shot */
static void pl13_sp6(PLW *pw)
{
    static void (*pl13_sp6_tbl[3])(PLW *) = { pl13_sp60, pl13_sp61, pl13_sp62 };

    pw->routine_2 = 8;
    pl13_sp6_tbl[pw->routine_3](pw);
}

static void pl13_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->atck_level = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 29);
}

/* the screen stops for the super combo while chr01 is set; the shot goes out after */
static void pl13_sp61(PLW *pw)
{
    pl_char_move(pw);
    if (!pw->trans.chr01) {
        pw->routine_3++;
        super_time_set(pw);
        pw->pl_special_req = 0;
        pshl13_set(pw, 2);
        pw->pl_shl_cnt++;
    } else if (pw->trans.chr01 != 2) {
        pw->trans.chr01 = 2;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 0, 84);
    }
}

static void pl13_sp62(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the punch guard cancel: a dash that catches the opponent and throws it */
static void pl13_sp7(PLW *pw)
{
    static void (*pl13_sp7_tbl[6])(PLW *) = { pl13_sp70, pl13_sp71, pl13_sp72, pl13_sp73, pl13_sp74, pl13_sp75 };

    pl13_sp7_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl13_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 23);
}

static void pl13_sp71(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->timer0 = 8;
        pw->trans.chr01 = 0;
        pw->rate_x = 0x98000;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = 0;
        rate_x_dir(pw);
    }
}

/* the dash, for timer0 frames; unless a shot of its own hit, the opponent is held in hit stop while it tries */
static void pl13_sp72(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (--pw->timer0 < 0) {
        pw->routine_3 = 5;
        pl_char_set(pw, 2, 25);
        return;
    }
    if (pw->shl_hit_flag == 0) {
        em->hs_timer = 8;
        if (jp_catch_check4(pw, 58) == 1) {
            pw->routine_3++;
            pw->jump_flag = 1;
            pw->rate_x = 0x20000;
            pw->rate_y = 0x60000;
            pw->rate_gx = 0;
            pw->rate_gy = -0x6000;
            rate_x_dir(pw);
            ok_catch(pw);
            pl_catch_sd(pw);
            pl_char_set(pw, 2, 24);
            return;
        }
    }
    pl_rate_add_x(pw);
}

static void pl13_sp73(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 58);
        pw->hit_flag = 1;
        pw->rate_y += 0x3C000;
        pl_rate_add_x(pw);
        land_pos_set(em);
        em->hs_timer = 8;
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 11);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_sp74(PLW *pw)
{
    pw->vs_player->hs_timer = 6;
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        if (Rnd() & 1) {
            pl_char_set(pw, 2, 26);
        } else {
            pl_char_set(pw, 2, 27);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl13_sp75(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->shl_hit_flag == 0) {
        em->hs_timer = 6;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the kick guard cancel */
static void pl13_sp8(PLW *pw)
{
    static void (*pl13_sp8_tbl[2])(PLW *) = { pl13_sp80, pl13_sp81 };

    pl13_sp8_tbl[pw->routine_3](pw);
}

static void pl13_sp80(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 28);
}

static void pl13_sp81(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* The throw, on the ground and in the air */

void pl13_nage(PLW *pw)
{
    static void (*pl13_nage_tbl[5])(PLW *) = { pl13_nage0, pl13_nage1, pl13_nage2, pl13_nage3, pl13_nage4 };
    static void (*pl13_jnage_tbl[5])(PLW *) = { pl13_jnage0, pl13_jnage1, pl13_jnage2, pl13_jnage3, pl13_jnage4 };

    if (pw->atck_status == 0) {
        pl13_nage_tbl[pw->routine_3](pw);
        catch_hosei1(pw);
    } else {
        pl13_jnage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    }
}

static void pl13_nage0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir ^= 1;
    pw->timer = 90;
    pw->timer0 = 0;
    pw->timer1 = 0;
    pl_char_set(pw, 2, 0);
}

static void pl13_nage1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 1);
    } else {
        pl_char_move(pw);
    }
}

/* the hold: a hit each time the animation asks, until the opponent is out of vitality or struggles free; then
   it lets go with a hop back. The fighter shakes while it holds. */
static void pl13_nage2(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pw->jump_flag = 1;
            pl_char_set(pw, 2, 2);
            catch_out(pw, 53);
            if (pw->atck_status == 0) {
                land_pos_set(em);
            }
            pw->rate_x = 0x40000;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x6000;
            if (pw->chr_dir == 0) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
            pw->chr_dir = (pw->chr_dir + 1) & 1;
            return;
        }
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 54);
        } else {
            catch_dm_calc3(pw, 54);
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    if (Sys->system_timer & 1) {
        pw->disp_pos.yy.w.h++;
    } else {
        pw->disp_pos.yy.w.h--;
    }
}

static void pl13_nage3(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 3);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_nage4(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the air throw: thrown the other way unless the lever is back */
static void pl13_jnage0(PLW *pw)
{
    pw->routine_3++;
    if ((pw->atck_lever & KEY_BACK) == 0) {
        pw->chr_dir = (pw->chr_dir + 1) & 1;
        pw->pl_chr_dir = (pw->pl_chr_dir + 1) & 1;
    }
    pw->timer = 120;
    pw->timer0 = 0;
    pw->timer1 = 0;
    pl_char_set(pw, 2, 41);
}

/* the hold, as on the ground; it lets go at half the speed */
static void pl13_jnage1(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pw->jump_flag = 1;
            pl_char_set(pw, 2, 42);
            pw->rate_x >>= 1;
            pw->rate_gx >>= 1;
            pw->rate_y >>= 1;
            pw->rate_gy >>= 1;
            return;
        }
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 54);
        } else {
            catch_dm_calc3(pw, 54);
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
}

static void pl13_jnage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        catch_out(pw, 63);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_jnage3(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 3);
    } else {
        pl_char_move(pw);
    }
}

static void pl13_jnage4(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
