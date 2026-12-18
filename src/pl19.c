/* Jedah: the fighter's entrance, wins, normal and jump attacks, commands, special moves, throws and dashes. */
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
#include "pls19.h"
#include "pshl19.h"
#include "efct19.h"
#include "pl19.h"

static void pl19_win0(PLW *pw);
static void pl19_win1(PLW *pw);
static void pl19_win2(PLW *pw);
static void pl19_win3(PLW *pw);
static void pl19_appear0(PLW *pw);
static void pl19_appear1(PLW *pw);
static void pl19_nml_p00(PLW *pw);
static void pl19_nml_k00(PLW *pw);
static void pl19_sit_p00(PLW *pw);
static void pl19_sit_k00(PLW *pw);
static void pl19_jatck00(PLW *pw);
static int cmd_oiuchi_ck(PLW *pw);
static int cmd_dio_ck(PLW *pw);
static int cmd_izuna_ck(PLW *pw);
static void pl19_sp0(PLW *pw);
static void pl19_sp00(PLW *pw);
static void pl19_sp01(PLW *pw);
static void pl19_sp02(PLW *pw);
static void pl19_sp1(PLW *pw);
static void pl19_sp10(PLW *pw);
static void pl19_sp11(PLW *pw);
static void pl19_sp12(PLW *pw);
static void pl19_sp2(PLW *pw);
static void pl19_sp20(PLW *pw);
static void pl19_sp21(PLW *pw);
static void pl19_sp22(PLW *pw);
static void pl19_sp23(PLW *pw);
static void pl19_sp24(PLW *pw);
static void pl19_sp25(PLW *pw);
static void pl19_sp26(PLW *pw);
static void pl19_sp3(PLW *pw);
static void pl19_sp30(PLW *pw);
static void pl19_sp31(PLW *pw);
static void pl19_sp32(PLW *pw);
static void pl19_sp33(PLW *pw);
static void pl19_sp34(PLW *pw);
static void pl19_sp35(PLW *pw);
static void pl19_sp4(PLW *pw);
static void pl19_sp40(PLW *pw);
static void pl19_sp41(PLW *pw);
static void pl19_sp42(PLW *pw);
static void pl19_sp43(PLW *pw);
static void pl19_sp44(PLW *pw);
static void pl19_sp45(PLW *pw);
static void pl19_sp46(PLW *pw);
static void pl19_sp47(PLW *pw);
static void pl19_sp48(PLW *pw);
static void pl19_sp49(PLW *pw);
static void pl19_sp4a(PLW *pw);
static void pl19_sp4b(PLW *pw);
static void pl19_sp4c(PLW *pw);
static void pl19_sp4d(PLW *pw);
static void pl19_sp5(PLW *pw);
static void pl19_sp50(PLW *pw);
static void pl19_sp51(PLW *pw);
static void pl19_sp52(PLW *pw);
static void pl19_sp53(PLW *pw);
static void pl19_sp54(PLW *pw);
static void pl19_sp55(PLW *pw);
static void pl19_sp56(PLW *pw);
static void pl19_sp57(PLW *pw);
static void pl19_sp58(PLW *pw);
static void pl19_sp59(PLW *pw);
static void pl19_sp5a(PLW *pw);
static void pl19_sp5b(PLW *pw);
static void pl19_sp5c(PLW *pw);
static void pl19_sp5d(PLW *pw);
static void pl19_sp5e(PLW *pw);
static void pl19_sp6(PLW *pw);
static void pl19_sp60(PLW *pw);
static void pl19_sp61(PLW *pw);
static void pl19_sp62(PLW *pw);
static void pl19_sp63(PLW *pw);
static void pl19_sp64(PLW *pw);
static void pl19_sp65(PLW *pw);
static void pl19_sp66(PLW *pw);
static void pl19_sp67(PLW *pw);
static void pl19_sp68(PLW *pw);
static void pl19_sp69(PLW *pw);
static void pl19_sp6a(PLW *pw);
static void pl19_sp6b(PLW *pw);
static void pl19_sp6c(PLW *pw);
static void pl19_sp6d(PLW *pw);
static void pl19_sp7(PLW *pw);
static void pl19_sp70(PLW *pw);
static void pl19_sp71(PLW *pw);
static void pl19_sp72(PLW *pw);
static void pl19_sp73(PLW *pw);
static void pl19_sp9(PLW *pw);
static void pl19_sp90(PLW *pw);
static void pl19_sp91(PLW *pw);
static void pl19_sp92(PLW *pw);
static void pl19_sp93(PLW *pw);
static void pl19_spb(PLW *pw);
static void pl19_spb0(PLW *pw);
static void pl19_nage0(PLW *pw);
static void pl19_nage1(PLW *pw);
static void pl19_nage2(PLW *pw);
static void pl19_jnage0(PLW *pw);
static void pl19_jnage1(PLW *pw);

void pl19_init(PLW *pw)
{
    pw->blade_use = 1;
    efct19_set(pw);
}

void pl19_win(PLW *pw)
{
    static void (*pl19_win_tbl[4])(PLW *) = {
        pl19_win0,
        pl19_win1,
        pl19_win2,
        pl19_win3,
    };

    pl19_win_tbl[pw->routine_3](pw);
}

static void pl19_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl19_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl19_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl19_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl19_appear(PLW *pw)
{
    static void (*pl19_appear_tbl[2])(PLW *) = {
        pl19_appear0,
        pl19_appear1,
    };

    pl19_appear_tbl[pw->routine_3](pw);
}

/* One of two entrances, at random or by the button held; in a mirror match the second side waits a moment. */
static void pl19_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;
    short rnd_no;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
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
        pl_char_set(pw, 0, 36);
        break;
    case 1:
    case 3:
    case 5:
        pl_char_set(pw, 0, 81);
        break;
    }
}

static void pl19_appear1(PLW *pw)
{
    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
    } else if (pw->trans.seq_type < 0) {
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

void pl19_atck(PLW *pw)
{
    static void (*pl19_np_tbl[2])(PLW *) = { pl19_nml_p00, pl_atck_move };
    static void (*pl19_nk_tbl[2])(PLW *) = { pl19_nml_k00, pl_atck_move };
    static void (*pl19_sp_tbl[2])(PLW *) = { pl19_sit_p00, pl_atck_move };
    static void (*pl19_sk_tbl[2])(PLW *) = { pl19_sit_k00, pl_atck_move };
    static void (*pl19_jatck_tbl[1])(PLW *) = { pl19_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl19_np_tbl[pw->routine_3](pw);
        } else {
            pl19_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl19_sp_tbl[pw->routine_3](pw);
        } else {
            pl19_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl19_jatck_tbl[pw->routine_3](pw);
    }
}

/* the punches, near or far */
static void pl19_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 16) {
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
        if (pw->em_target_dist < 48) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the kicks, near or far; the light one repeated is another, and the light and medium ones can be followed
   crouching */
static void pl19_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 16) {
            if (pw->pl_rensya_flag == 0) {
                chr_no = 6;
            } else {
                chr_no = 30;
            }
        } else if (pw->pl_rensya_flag == 0) {
            chr_no = 7;
        } else {
            chr_no = 31;
        }
        pl_atck_nml(pw, chr_no);
        pw->sit_grd_req = 1;
        break;
    case 1:
        if (pw->em_target_dist < 48) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        pl_atck_nml(pw, chr_no);
        pw->sit_grd_req = 1;
        break;
    case 2:
        if (pw->em_target_dist < 48) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        pl_atck_nml(pw, chr_no);
        break;
    }
}

static void pl19_sit_p00(PLW *pw)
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

/* the light one repeated is another */
static void pl19_sit_k00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->pl_rensya_flag == 0) {
            pl_atck_nml(pw, 15);
        } else {
            pl_atck_nml(pw, 32);
        }
        break;
    case 1:
        pl_atck_nml(pw, 16);
        break;
    case 2:
        pl_atck_nml(pw, 17);
        break;
    }
}

/* In the air to the landing; the animation's chr00 mark drops it from the attack into a fall. */
static void pl19_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else if (pw->trans.chr00 < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 3;
        pw->routine_3 = 3;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = -0x10000;
        pw->rate_gy *= 4;
    }
}

/* Jump attacks by direction, button and level. The heavy kicks are special jump attacks at a quarter of the
   jump's speeds. */
void pl19_jatck_set(PLW *pw)
{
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
                pw->atck_status = 2;
                pw->routine_0 = 1;
                pw->routine_1 = 0;
                pw->routine_2 = 5;
                pw->routine_3 = 0;
                pw->rate_x >>= 2;
                pw->rate_gx >>= 2;
                pw->rate_y >>= 2;
                pw->rate_gy >>= 2;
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
            pw->atck_status = 2;
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 5;
            pw->routine_3 = 0;
            pw->rate_x >>= 2;
            pw->rate_gx >>= 2;
            pw->rate_y >>= 2;
            pw->rate_gy >>= 2;
            pl_atck_nml(pw, 29);
            break;
        }
    }
}

/* The commands, each starting its move: an inline one's special move is named by its pl_sp_kind. The EX
   versions take both punches or both kicks. */

/* special move 5, a super: quarter circle back to forward and both kicks */
static inline int cmd_sp5_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    cw->pl_sw_flag = 1;
    if (cmd_41236k_check(pw, cw) == 1 && cmd_KK_check(pw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 10, forward, down, down forward and a punch */
static inline int cmd_sp10_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[10];

    cw->pl_sw_flag = 1;
    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 10;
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

/* special move 3, quarter circle back and a punch */
static inline int cmd_sp3_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    cw->pl_sw_flag = 1;
    if (cmd_214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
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

/* special move 4, a super: down twice and both punches */
static inline int cmd_sp4_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    cw->pl_sw_flag = 1;
    if (cmd_22p_check(pw, cw) == 1 && cmd_PP_check(pw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 11;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

void pl19_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_sp5_ck(pw)) {
            return;
        }
        if (cmd_izuna_ck(pw)) {
            return;
        }
        if (cmd_sp10_ck(pw)) {
            return;
        }
        if (cmd_dio_ck(pw)) {
            return;
        }
        if (cmd_sp3_ck(pw)) {
            return;
        }
        if (cmd_sp4_ck(pw)) {
            return;
        }
        if (cmd_oiuchi_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
    if (cmd_gc19_ck(pw)) {
        return;
    }
}

/* the guard cancel, special move 9 */
int cmd_gc19_ck(PLW *pw)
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

/* Whether the computer may go on with the move in pl_sp_kind: the supers on the ground, the shot (0 on the
   ground, 1 in the air) with none of its own out, 2 on a downed opponent, 6 in the air. */
int em19_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_sp_kind) {
    case 4:
    case 5:
        pw->pl_atck_flag = 0;
        if (pw->jump_flag) {
            break;
        }
        return em_super_ck(pw);
    case 0:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 1:
        if (pw->jump_flag == 1 && pw->pl_shl_cnt == 0) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 6:
        if (pw->jump_flag) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 2:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            em_es_checker(pw);
            return 1;
        }
        break;
    case 3:
    case 11:
        pw->pl_atck_flag = 0;
    case 10:
        em_es_checker(pw);
        return 1;
    case 7:
    case 8:
        pw->pl_atck_flag = 0;
    case 9:
    default:
        return 0;
    }
    return 0;
}

/* special move 2, the pursuit: up and a kick on a downed opponent */
static int cmd_oiuchi_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    cw->pl_sw_flag = 1;
    if (pw->pl_sw_buff.new & KEY_UP && pw->pl_sw_buff.on & KEY_KICK && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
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

/* the shot, special move 0 on the ground and 1 in the air: quarter circle forward and a punch, with none of its
   shots out */
static int cmd_dio_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    cw->pl_sw_flag = 1;
    if (cmd_236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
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
        } else if (pl_sp_ok_ck2(pw) == 1) {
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
    }
    return 0;
}

/* special move 6, in the air: half circle back from forward and a kick */
static int cmd_izuna_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    cw->pl_sw_flag = 1;
    if (cmd_63214k_check(pw, cw) == 1 && pw->jump_flag == 1 && pl_sp_ok_ck2(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 6;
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

void em19_special(PLW *pw)
{
    pl19_special(pw);
}

/* inlined into em19_special; kinds 8 and 10 are 7 and 9 again */
#pragma auto_inline on
void pl19_special(PLW *pw)
{
    static void (*pl19_sp_tbl[12])(PLW *) = {
        pl19_sp0, pl19_sp1, pl19_sp2, pl19_sp3, pl19_sp4, pl19_sp5,
        pl19_sp6, pl19_sp7, pl19_sp7, pl19_sp9, pl19_sp9, pl19_spb,
    };

    pl19_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* special move 0, the shot on the ground */
static void pl19_sp0(PLW *pw)
{
    static void (*pl19_sp0_tbl[3])(PLW *) = {
        pl19_sp00,
        pl19_sp01,
        pl19_sp02,
    };

    pl19_sp0_tbl[pw->routine_3](pw);
}

static void pl19_sp00(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 37, 73, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 1);
}

/* the shot leaves at the animation's mark */
static void pl19_sp01(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pshl19_set(pw, 0)) {
            pw->pl_shl_cnt++;
        }
    }
    pl_char_move(pw);
}

static void pl19_sp02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 1, the shot in the air: the jump slows to an eighth while it is thrown, then the fighter drifts
   back */
static void pl19_sp1(PLW *pw)
{
    static void (*pl19_sp1_tbl[3])(PLW *) = {
        pl19_sp10,
        pl19_sp11,
        pl19_sp12,
    };

    pl19_sp1_tbl[pw->routine_3](pw);
}

static void pl19_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x >>= 3;
    pw->rate_gx >>= 3;
    pw->rate_y >>= 3;
    pw->rate_gy >>= 3;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 16, 95, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 5);
}

static void pl19_sp11(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pshl19_set(pw, 1)) {
            pw->pl_shl_cnt++;
        }
        pw->rate_x = 0x10000;
        pw->rate_gx = -0x400;
        pw->rate_y = 0x38000;
        pw->rate_gy = -0x4400;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

/* to the fall at the animation's end; the player's goes on from its next step */
static void pl19_sp12(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_ochi(pw);
        if (pw->pl_enemy_flag == 0) {
            pw->routine_3 = 1;
        }
    } else {
        pl_char_move(pw);
    }
}

/* special move 2, the pursuit: a leap onto the downed opponent, its length by the distance */
static void pl19_sp2(PLW *pw)
{
    static void (*pl19_sp2_tbl[7])(PLW *) = {
        pl19_sp20,
        pl19_sp21,
        pl19_sp22,
        pl19_sp23,
        pl19_sp24,
        pl19_sp25,
        pl19_sp26,
    };

    pl19_sp2_tbl[pw->routine_3](pw);
}

static void pl19_sp20(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->routine_3++;
    pw->oiuchi_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->hit_flag = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -15, 80, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, 9);
}

/* the leap, until the animation's mark */
static void pl19_sp21(PLW *pw)
{
    int pos;

    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pos = (pw->em_target_dist + 40 << 16) >> 5;
        if (pw->chr_dir == 0) {
            pos = -pos;
        }
        pw->rate_x = pos;
        PL19_LW(pw)->catch_x = -pos;
        pw->rate_gx = 0;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x8000;
    } else {
        pl_char_move(pw);
    }
}

static void pl19_sp22(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->atck_level != 3) {
            pl_char_set(pw, 2, 10);
        } else {
            pl_char_set(pw, 2, 11);
        }
    }
    pl_rate_add(pw);
    pl_char_move(pw);
}

/* Coming down: a hit holds the fighter on the opponent, then it springs off, the EX one after more hits. */
static void pl19_sp23(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->hit_flag) {
        pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        pw->disp_pos.yy.w.h = em->disp_pos.yy.w.h;
        if (pw->atck_level == 3) {
            pw->routine_3 = 6;
            pw->timer0 = 3;
        } else {
            pw->routine_3 = 4;
            pw->rate_x = 0x60000;
            pw->rate_gx = -0x1000;
            pw->rate_y = 0x90000;
            pw->rate_gy = -0x8000;
            if (pw->chr_dir == 0) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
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

static void pl19_sp24(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 12);
    }
}

static void pl19_sp25(PLW *pw)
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

/* the EX one's hits, counted by the animation's mark */
static void pl19_sp26(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (--pw->timer0 <= 0) {
            pw->routine_3 = 4;
            pw->rate_x = 0x60000;
            pw->rate_gx = -0x1000;
            pw->rate_y = 0x90000;
            pw->rate_gy = -0x8000;
            if (pw->chr_dir == 0) {
                pw->rate_x = -pw->rate_x;
                pw->rate_gx = -pw->rate_gx;
            }
        }
    }
    pl_char_move(pw);
}

/* special move 3: a rush that grabs the opponent at the animation's mark with the effect at catch_x, which
   shakes with each hit */
static void pl19_sp3(PLW *pw)
{
    static void (*pl19_sp3_tbl[6])(PLW *) = {
        pl19_sp30,
        pl19_sp31,
        pl19_sp32,
        pl19_sp33,
        pl19_sp34,
        pl19_sp35,
    };

    pl19_sp3_tbl[pw->routine_3](pw);
}

static void pl19_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    PL19_LW(pw)->catch_x = pw->disp_pos.xx.l;
    pw->hit_flag = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    pw->sit_grd_req = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -3, 90, 0);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, 13);
}

/* the rush starts, slowing harder the stronger it is */
static void pl19_sp31(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pls19_set(pw, 0);
        pw->routine_3++;
        pw->timer0 = 23;
        pw->rate_x = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_gx = -0x5000;
            break;
        case 1:
            pw->rate_gx = -0x6000;
            break;
        case 2:
            pw->rate_gx = -0x7000;
            break;
        case 3:
            pw->rate_gx = -0x7000;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        pl_char_set(pw, 2, pw->atck_level + 14);
    } else {
        pl_char_move(pw);
    }
}

/* timer0 frames of the rush; against a wall the push goes into the grab instead, and holding it pulls
   catch_x back */
static inline void pl19_sp3_rush(PLW *pw)
{
    if (--pw->timer0 >= 0) {
        pl_rate_add_x(pw);
        if (pw->pl_kabe_flag) {
            pw->rate_y = pw->rate_x;
            pw->rate_gy -= pw->rate_x;
        }
        if (pw->catch_flag) {
            PL19_LW(pw)->catch_x -= pw->rate_y;
        }
    } else {
        pw->timer0 = 0;
    }
}

static void pl19_sp32(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[0];
    PLW *em = pw->vs_player;

    pl19_sp3_rush(pw);
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    if (pw->trans.chr01 && em->pl_stand_flag == 0 && ef_catch_ck(pw, wp, 42) == 1) {
        ok_catch(pw);
        pw->routine_3++;
        em->out_range_flag = 1;
        catch_dm_calc(pw, 43);
        PL19_LW(pw)->catch_x += pw->rate_gy;
        pl_char_set(pw, 2, 18);
        ef_catch_hosei0(pw, wp);
    }
    pl_char_move(pw);
}

static void pl19_sp33(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[0];

    pl19_sp3_rush(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer1 = 0;
        pl_char_set(pw, 2, pw->atck_level + 19);
    }
    pl_char_move(pw);
    ef_catch_hosei0(pw, wp);
}

/* The hits at the animation's marks, each shaking catch_x for 8 frames; the throw at its end. */
static void pl19_sp34(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[0];

    pl_char_move(pw);
    ef_catch_hosei0(pw, wp);
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        if (pw->atck_level == 3) {
            catch_out(pw, 66);
            ef_pslhith_set(pw, -96, 96);
        } else {
            catch_out(pw, 42);
            ef_pslhith_set(pw, -136, 47);
        }
    } else if (pw->trans.chr01) {
        catch_dm_calc(pw, pw->trans.chr01);
        switch (pw->trans.chr01) {
        case 47:
            ef_pslhitl_set(pw, -93, 79);
            break;
        case 48:
            ef_pslhitm_set(pw, -115, 84);
            break;
        case 49:
            ef_pslhith_set(pw, -94, 136);
            break;
        case 50:
            ef_pslhith_set(pw, -116, 110);
            break;
        }
        pw->trans.chr01 = 0;
        pw->timer1 = 8;
    }
    if (pw->timer1) {
        pw->timer1--;
        switch (pw->timer1) {
        case 0:
            PL19_LW(pw)->catch_x += 0x10000;
            break;
        case 1:
            PL19_LW(pw)->catch_x -= 0x20000;
            break;
        case 2:
            PL19_LW(pw)->catch_x += 0x20000;
            break;
        case 3:
            PL19_LW(pw)->catch_x -= 0x10000;
            break;
        case 4:
            PL19_LW(pw)->catch_x += 0x30000;
            break;
        case 5:
            PL19_LW(pw)->catch_x -= 0x40000;
            break;
        case 6:
            PL19_LW(pw)->catch_x += 0x40000;
            break;
        case 7:
            PL19_LW(pw)->catch_x -= 0x30000;
            break;
        }
    }
}

static void pl19_sp35(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* Special move 4, a super: the fighter grabs the opponent (effects 1 to 3), carries them up and slams them down,
   with spears from 32 places about the opponent and sparks about either fighter on the way. */
static void pl19_sp4(PLW *pw)
{
    static void (*pl19_sp4_tbl[14])(PLW *) = {
        pl19_sp40, pl19_sp41, pl19_sp42, pl19_sp43, pl19_sp44, pl19_sp45, pl19_sp46,
        pl19_sp47, pl19_sp48, pl19_sp49, pl19_sp4a, pl19_sp4b, pl19_sp4c, pl19_sp4d,
    };

    pw->routine_2 = 8;
    pl19_sp4_tbl[pw->routine_3](pw);
}

static void pl19_sp40(PLW *pw)
{
    pw->routine_3++;
    PL19_LW(pw)->sp4_free0 = 0;
    PL19_LW(pw)->sp4_free1 = 0;
    PL19_LW(pw)->spark_side = 0;
    PL19_LW(pw)->spark_timer = 15;
    PL19_LW(pw)->spear_no = Rnd() & 0x1F;
    PL19_LW(pw)->spear_timer = 7;
    PL19_LW(pw)->spear_hits = 0;
    pw->timer1 = 0;
    pw->timer0 = 0;
    pw->timer = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 23);
    ef_vesex_set(pw, 31, 87, 1);
}

/* the reach, which keeps both fighters' places in its speeds for the effects */
static void pl19_sp41(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = em->disp_pos.xx.l;
        pw->rate_gx = pw->disp_pos.xx.l;
        pls19_set(pw, 1);
    }
    pl_char_move(pw);
}

/* the grab, on a standing opponent at the effect's mark */
static void pl19_sp42(PLW *pw)
{
    WORK *wp;
    PLW *em;

    em = pw->vs_player;
    wp = PL19_LW(pw)->ef_wk[2];
    if (!wp) {
        if (pw->timer0 == 0) {
            pw->timer0++;
            pl_char_move(pw);
        } else {
            pw->routine_3 = 3;
        }
        return;
    }
    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        pw->routine_3 = 3;
        ef_char_set2(wp, pw, 25);
    } else if (wp->trans.chr00 && em->jump_flag == 0 && ef_catch_ck(pw, wp, 52) == 1) {
        ok_catch(pw);
        pl_catch_sd(pw);
        pw->routine_3 = 4;
        pw->scr_stop_req = 1;
        pw->out_range_flag = 1;
        em->out_range_flag = 1;
        ef_char_set2(wp, pw, 24);
        ef_catch_hosei0(pw, wp);
        pl_char_set(pw, 2, 25);
        pl_char_set(em, 1, 6);
    }
    pl_char_move(pw);
}

/* a miss */
static void pl19_sp43(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[2];

    if (pw->trans.seq_type < 0) {
        PL19_LW(pw)->ef_wk[1]->dir = 1;
        PL19_LW(pw)->ef_wk[2]->dir = 1;
        PL19_LW(pw)->ef_wk[3]->dir = 1;
        pl_to_normal(pw);
    } else {
        ef_char_move(wp);
        pl_char_move(pw);
    }
}

static void pl19_sp44(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[2];

    ef_char_move(wp);
    ef_catch_hosei0(pw, wp);
    if (wp->trans.seq_type < 0) {
        pw->routine_3++;
        wp->dir = 1;
        ef_char_set2(PL19_LW(pw)->ef_wk[1], pw, 24);
        wp = PL19_LW(pw)->ef_wk[3];
        ef_char_move(wp);
        ef_catch_hosei0(pw, wp);
    }
    pl_char_move(pw);
}

/* the leap up, carrying the opponent above the screen's middle */
static void pl19_sp45(PLW *pw)
{
    WORK *wp;
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_y = 0x170000;
        pw->rate_gy = 0;
        pw->pl_color_chg = 3;
        em->pl_color_chg = 3;
        cam_shake_set(6);
        if (pw->chr_dir) {
            em->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 112;
        } else {
            em->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 112;
        }
        em->disp_pos.yy.w.h -= 256;
        wp = PL19_LW(pw)->ef_wk[1];
        wp->disp_pos.xx.l = em->disp_pos.xx.l;
        wp = PL19_LW(pw)->ef_wk[2];
        wp->disp_pos.xx.l = em->disp_pos.xx.l;
        wp = PL19_LW(pw)->ef_wk[3];
        wp->disp_pos.xx.l = em->disp_pos.xx.l;
        PL19_LW(pw)->catch_x = em->disp_pos.xx.l;
    }
    wp = PL19_LW(pw)->ef_wk[3];
    ef_char_move(wp);
    ef_catch_hosei0(pw, wp);
}

/* rising until the camera has followed, then both come down from the other side */
static void pl19_sp46(PLW *pw)
{
    WORK *wp;
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (scroll_work.shake_y == -272) {
        pw->routine_3++;
        PL19_LW(pw)->ef_wk[1]->dir = 1;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 112;
        } else {
            pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 112;
        }
        pw->disp_pos.yy.w.h = pw->land_pos + 96;
        pw->rate_y = -0x30000;
        pw->rate_gy = -0x1800;
        pl_char_set(pw, 2, 26);
        pl_char_set(em, 1, 26);
    } else {
        wp = PL19_LW(pw)->ef_wk[3];
        ef_char_move(wp);
        ef_catch_hosei0(pw, wp);
    }
}

/* every 15 frames a spark, about each fighter in turn */
static inline void pl19_sp4_spark(PLW *pw)
{
    if (--PL19_LW(pw)->spark_timer < 0) {
        PL19_LW(pw)->spark_timer = 15;
        pls19_set(pw, 9);
        PL19_LW(pw)->spark_side ^= 1;
    }
}

/* every 8 frames, while timer0 lasts, a spear from the next place */
static inline void pl19_sp4_spear(PLW *pw)
{
    PL19_LW(pw)->spear_timer = 7;
    if (pw->timer0) {
        pw->timer0--;
        PL19_LW(pw)->spear_no = (PL19_LW(pw)->spear_no + 1) & 0x1F;
        pls19_set(pw, 6);
    }
}

/* the fall, stopping 120 above the floor; then 13 spears */
static void pl19_sp47(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    if (pw->disp_pos.yy.w.h < pw->land_pos - 120) {
        pw->routine_3++;
        pw->timer0 = 13;
        pw->disp_pos.yy.w.h = pw->land_pos - 120;
    }
    pl_char_move(em);
    ef_char_move(PL19_LW(pw)->ef_wk[3]);
    pl19_sp4_spark(pw);
}

static void pl19_sp48(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 27);
    }
    pl_char_move(pw);
    if (pw->trans.chr01 && --PL19_LW(pw)->spear_timer < 0) {
        pl19_sp4_spear(pw);
    }
    pl19_sp4_enemy_move(pw);
    ef_char_move(PL19_LW(pw)->ef_wk[3]);
    pl19_sp4_spark(pw);
}

static void pl19_sp49(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->rate_y = 0x70000;
        pw->rate_gy = -0x4000;
    }
    pl_char_move(pw);
    if (--PL19_LW(pw)->spear_timer < 0) {
        pl19_sp4_spear(pw);
    }
    pl19_sp4_enemy_move(pw);
    ef_char_move(PL19_LW(pw)->ef_wk[3]);
    pl19_sp4_spark(pw);
}

/* up to the top, where the fighter comes back to its own place and the screen stops shaking */
static void pl19_sp4a(PLW *pw)
{
    WORK *wp;

    pl_rate_add_y(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pw->disp_pos.xx.l = pw->rate_gx;
        pw->pl_color_chg = 0;
        land_pos_set(pw);
        scroll_work.shake_type = 0xFF;
        scroll_work.shake_idx = 0;
        scroll_work.shake_x = 0;
        scroll_work.shake_y = 0;
        wp = PL19_LW(pw)->ef_wk[3];
        wp->disp_pos.xx.l = pw->rate_x;
        wp->disp_pos.yy.l = pw->disp_pos.yy.l;
        ef_char_set2(wp, pw, 54);
        ef_catch_hosei0(pw, wp);
        pw->dir = -1;
        pl_char_set(pw, 2, 28);
    } else {
        if (--PL19_LW(pw)->spear_timer < 0) {
            pl19_sp4_spear(pw);
        }
        pl19_sp4_enemy_move(pw);
        ef_char_move(PL19_LW(pw)->ef_wk[3]);
    }
}

static void pl19_sp4b(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->disp_pos.yy.w.h = pw->land_pos + 24;
        pw->jump_flag = 1;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x6000;
        em->pl_color_chg = 0;
        pls19_set(pw, 7);
    }
}

/* the landing; the throw lets go when the effect ends */
static void pl19_sp4c(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[3];

    ef_char_move(wp);
    if (pw->dir) {
        ef_catch_hosei0(pw, wp);
        if (wp->trans.seq_type < 0) {
            pw->dir = 0;
            catch_out(pw, 52);
        }
    }
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, 29);
    } else {
        pl_char_move(pw);
    }
}

static void pl19_sp4d(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[3];

    if (pw->trans.seq_type < 0) {
        wp->dir = 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* The opponent while the spears fly: each hit counted in spear_hits shakes them between two poses with a spark
   about ef_wk[3]; otherwise they play their pose after timer frames. */
void pl19_sp4_enemy_move(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[3];
    PLW *em = pw->vs_player;

    if (PL19_LW(pw)->spear_hits) {
        PL19_LW(pw)->spear_hits = 0;
        pw->timer1 ^= 1;
        pw->timer = 4;
        if (pw->timer1) {
            pl_char_set(em, 1, 3);
        } else {
            pl_char_set(em, 1, 6);
        }
        catch_dm_calc(pw, 53);
        if (wp) {
            ef_pslhith_set((PLW *)wp, Rnd() & 0x1F, (Rnd() & 0x1F) + 32);
        } else {
            ef_pslhith_set(em, Rnd() & 0x1F, (Rnd() & 0x1F) + 32);
        }
    } else if (pw->timer) {
        pw->timer--;
    } else {
        pl_char_move(em);
    }
}

/* Special move 5, a throw: a piece is thrown ahead (effect 1) along ball_x; it grabs the opponent, brings them
   back and lands them in a set of hits. */
static void pl19_sp5(PLW *pw)
{
    static void (*pl19_sp5_tbl[15])(PLW *) = {
        pl19_sp50, pl19_sp51, pl19_sp52, pl19_sp53, pl19_sp54, pl19_sp55, pl19_sp56, pl19_sp57,
        pl19_sp58, pl19_sp59, pl19_sp5a, pl19_sp5b, pl19_sp5c, pl19_sp5d, pl19_sp5e,
    };
    WORK *wp = PL19_LW(pw)->ef_wk[1];

    pw->routine_2 = 8;
    pl19_sp5_tbl[pw->routine_3](pw);
    if (pw->catch_flag) {
        ef_catch_hosei0(pw, wp);
    }
}

static void pl19_sp50(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 30);
    ef_vesex_set(pw, 27, 87, 1);
}

/* the throw at the animation's mark, from 96 ahead */
static void pl19_sp51(PLW *pw)
{
    int d0;

    if (pw->trans.chr01) {
        pw->routine_3++;
        PL19_LW(pw)->ball_spd = 0x40000;
        PL19_LW(pw)->ball_acc = 0x2000;
        d0 = 0x600000;
        if (pw->chr_dir == 0) {
            PL19_LW(pw)->ball_spd = -PL19_LW(pw)->ball_spd;
            PL19_LW(pw)->ball_acc = -PL19_LW(pw)->ball_acc;
            d0 = -0x600000;
        }
        d0 += pw->disp_pos.xx.l;
        PL19_LW(pw)->ball_x = d0;
        pls19_set(pw, 2);
        pw->timer0 = 0;
    }
    pl_char_move(pw);
}

/* The piece speeds up until it leaves the screen; the player's kick, or the computer's when it is near the
   opponent or the fighter has turned, pulls it back. */
static void pl19_sp52(PLW *pw)
{
    short d0;
    WORK *wp = PL19_LW(pw)->ef_wk[1];
    PLW *em = pw->vs_player;

    if (!wp) {
        if (pw->timer0 == 0) {
            pw->timer0++;
            pl_char_move(pw);
        } else {
            pw->routine_3 = 3;
            pl_char_set(pw, 2, 31);
        }
        return;
    }
    PL19_LW(pw)->ball_spd += PL19_LW(pw)->ball_acc;
    PL19_LW(pw)->ball_x += PL19_LW(pw)->ball_spd;
    wp->disp_pos.xx.l = PL19_LW(pw)->ball_x;
    ef_char_move(wp);
    if (screen_lr_ck(wp) == 0) {
        pw->routine_3 = 3;
        wp->routine_0 = 2;
        pl_char_set(pw, 2, 31);
    }
    if (pw->pl_enemy_flag == 0) {
        if (pw->pl_sw_buff.on & KEY_KICK) {
            pw->routine_3 = 4;
            ef_char_set2(wp, pw, 11);
        }
    } else if (pw->chr_dir != pw->pl_chr_dir) {
        pw->routine_3 = 4;
        ef_char_set2(wp, pw, 11);
    } else {
        d0 = wp->disp_pos.xx.w.h - em->disp_pos.xx.w.h;
        if (d0 < 0) {
            d0 = -d0;
        }
        if (d0 < 96) {
            pw->routine_3 = 4;
            ef_char_set2(wp, pw, 11);
        }
    }
    pl_char_move(pw);
}

static void pl19_sp53(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        PL19_LW(pw)->ball_spd = 0;
        PL19_LW(pw)->ball_x = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* Pulled back, the piece grabs a grounded opponent at its marks; the fighter then faces the way back and
   moves a sixteenth of the distance to 64 short of the piece each frame. */
static void pl19_sp54(PLW *pw)
{
    WORK *wp;
    PLW *em = pw->vs_player;

    wp = PL19_LW(pw)->ef_wk[1];
    ef_char_move(wp);
    pl_char_move(pw);
    if (wp->trans.seq_type < 0) {
        pw->routine_3 = 5;
        ef_char_set2(wp, pw, 12);
    } else if (wp->trans.chr01 && em->jump_flag == 0 &&
               ef_catch_ck(pw, wp, wp->trans.chr01 < 0 ? 67 : 54) == 1) {
        ok_catch(pw);
        pl_catch_sd(pw);
        pw->routine_3 = 6;
        pw->out_range_flag = 1;
        em->out_range_flag = 1;
        ef_char_set2(wp, pw, 13);
        if (PL19_LW(pw)->ball_x <= scroll_work.pos.xx.l) {
            wp->chr_dir = 0;
            pw->dir = 0;
        } else {
            wp->chr_dir = 1;
            pw->dir = 1;
        }
        pls19_set(pw, 3);
        if (pw->dir == 0) {
            PL19_LW(pw)->ball_spd = (PL19_LW(pw)->ball_x + 0x400000 - pw->disp_pos.xx.l) >> 4;
        } else {
            PL19_LW(pw)->ball_spd = (PL19_LW(pw)->ball_x - 0x400000 - pw->disp_pos.xx.l) >> 4;
        }
        pl_char_set(pw, 2, 34);
    }
}

static void pl19_sp55(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[1];

    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        pw->routine_3 = 3;
        wp->routine_0 = 2;
        pl_char_set(pw, 2, 31);
    } else {
        pl_char_move(pw);
    }
}

/* the pull, the fighter moving by ball_spd while its mark is negative */
static void pl19_sp56(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[1];

    ef_char_move(wp);
    wp->chr_dir = pw->chr_dir;
    if (wp->trans.seq_type == 1) {
        wp->chr_dir = pw->chr_dir ^ 1;
    } else {
        wp->chr_dir = pw->dir;
    }
    if (wp->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 2;
        pw->chr_dir = pw->dir ^ 1;
        ef_char_set2(wp, pw, 14);
    }
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pw->disp_pos.xx.l += PL19_LW(pw)->ball_spd;
    }
}

/* three hits, one at each sequence mark */
static void pl19_sp57(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[1];

    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        if (--pw->timer0 < 0) {
            pw->routine_3++;
            ef_char_set2(wp, pw, 15);
        } else {
            ef_char_set2(wp, pw, 14);
        }
    }
    if (wp->trans.seq_type == 1) {
        wp->trans.seq_type = 0;
        catch_dm_calc(pw, 57);
    }
    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pw->disp_pos.xx.l += PL19_LW(pw)->ball_spd;
    }
}

static void pl19_sp58(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[1];

    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 2;
        ef_char_set2(wp, pw, 16);
    }
    pl_char_move(pw);
}

/* three more hits, then the copy of the opponent (effect 4) */
static void pl19_sp59(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[1];

    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        if (--pw->timer0 < 0) {
            pw->routine_3++;
            pls19_set(pw, 4);
            ef_char_set2(wp, pw, 17);
        } else {
            ef_char_set2(wp, pw, 16);
        }
    }
    if (wp->trans.seq_type == 1) {
        wp->trans.seq_type = 0;
        catch_dm_calc(pw, 58);
    }
    pl_char_move(pw);
}

/* The last hit keeps the opponent's picture and place in the copy's speeds; after it, the finish if they are
   still in the throw, the end otherwise. */
static void pl19_sp5a(PLW *pw)
{
    WORK *wp;
    PLW *em = pw->vs_player;

    wp = PL19_LW(pw)->ef_wk[1];
    ef_char_move(wp);
    if (wp->trans.seq_type == 1) {
        catch_dm_calc(pw, 59);
        wp = PL19_LW(pw)->ef_wk[3];
        wp->rate_x = (int)em->code_ptr;
        wp->rate_y = em->disp_pos.xx.l;
        wp->rate_gx = em->disp_pos.yy.l;
        wp->type0 = em->chr_dir;
        ef_char_move(wp);
    }
    wp = PL19_LW(pw)->ef_wk[1];
    if (wp->trans.seq_type < 0) {
        pw->routine_3++;
        if (em->damage_new < 0) {
            pw->routine_3 = 13;
            CpSnd_pl_vo_Req(pw, 32);
            pl_char_set(pw, 2, 32);
        } else {
            CpSnd_pl_vo_Req(pw, 27);
            pl_char_set(pw, 2, 32);
        }
        ef_char_set2(wp, pw, 18);
        ef_char_set2(PL19_LW(pw)->ef_wk[3], pw, em->pl_type + 128);
    } else {
        pl_char_move(pw);
    }
}

/* the copy is thrown back toward the fighter */
static void pl19_sp5b(PLW *pw)
{
    WORK *wp;

    wp = PL19_LW(pw)->ef_wk[1];
    ef_char_move(wp);
    wp = PL19_LW(pw)->ef_wk[3];
    ef_char_move(wp);
    if (wp->trans.chr01 < 0) {
        pw->routine_3++;
        pw->timer0 = 15;
        catch_out(pw, 54);
        wp->rate_x = (pw->disp_pos.xx.l - wp->disp_pos.xx.l) >> 4;
        wp->rate_y = -0x60000;
        wp->disp_pos.yy.w.h += 184;
        ef_char_set2(wp, pw, 62);
        wp->obj_prio = pw->obj_prio;
        wp->prio_level = pw->prio_level - 1;
    } else {
        pl_char_move(pw);
    }
}

static void pl19_sp5c(PLW *pw)
{
    WORK *wp;

    wp = PL19_LW(pw)->ef_wk[1];
    ef_char_move(wp);
    wp = PL19_LW(pw)->ef_wk[3];
    ef_char_move(wp);
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    if (--pw->timer0 < 0) {
        pw->routine_3 = 3;
        PL19_LW(pw)->ef_wk[1]->routine_0 = 2;
        PL19_LW(pw)->ef_wk[3]->routine_0 = 2;
        pl_char_set(pw, 2, 33);
    }
}

/* the finish: the opponent leaves the screen and the fighter waits 120 frames */
static void pl19_sp5d(PLW *pw)
{
    WORK *wp = PL19_LW(pw)->ef_wk[1];
    PLW *em = pw->vs_player;

    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        pw->routine_3++;
        wp->routine_0 = 2;
        pw->scr_stop_req = 1;
        pl_char_set(pw, 2, 33);
        catch_hosei0(pw);
        catch_out(pw, 96);
        pw->timer0 = 120;
        em->in_screen = 0;
    } else {
        pl_char_move(pw);
    }
}

static void pl19_sp5e(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->pl_color_chg = 0;
    }
    if (--pw->timer0 < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 4;
        pw->routine_2 = 2;
        pw->routine_3 = 3;
        pw->pl_color_chg = 0;
        pl_char_set(pw, 2, 70);
    } else {
        pl_char_move(pw);
    }
}

/* Special move 6, from the air: the fighter hangs for timer0 frames, then dives on the opponent at a speed
   by strength. Without a punch the dive grabs, carries the opponent up and drops them; with one it is an
   attack that bounces off the floor. */
static void pl19_sp6(PLW *pw)
{
    static void (*pl19_sp6_tbl[14])(PLW *) = {
        pl19_sp60, pl19_sp61, pl19_sp62, pl19_sp63, pl19_sp64, pl19_sp65, pl19_sp66,
        pl19_sp67, pl19_sp68, pl19_sp69, pl19_sp6a, pl19_sp6b, pl19_sp6c, pl19_sp6d,
    };

    pl19_sp6_tbl[pw->routine_3](pw);
}

static void pl19_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 1;
    pw->timer0 = 36;
    pw->timer1 = 47;
    pw->dir = 0;
    pw->timer = 0;
    pw->rate_x = 0x8000;
    pw->rate_gx = 0;
    pw->rate_y = 0x4000;
    pw->rate_gy = 0;
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, -15, 46, 0);
    }
    pl_char_set(pw, 2, 36);
}

/* the hang: a punch, or the computer two times in three, chooses the attack */
static void pl19_sp61(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->pl_enemy_flag == 0) {
        if (pw->pl_sw_buff.on & KEY_PUNCH) {
            pw->dir = 1;
        }
    } else if (pw->timer == 0) {
        pw->timer++;
        if (Rnd() % 3) {
            pw->dir = 1;
        }
    }
    if (--pw->timer0 < 0) {
        if (pw->dir) {
            pw->routine_3 = 10;
            if (pw->atck_level != 3) {
                super_add(pw, 4);
            }
            pl_char_set(pw, 2, 47);
        } else {
            pw->routine_3++;
            pl_char_set(pw, 2, 37);
        }
    }
}

/* the dive starts at the animation's mark */
static void pl19_sp62(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type) {
        pw->routine_3++;
        pw->rate_gx = 0;
        pw->rate_y = -0x40000;
        pw->rate_gy = -0x5000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x20000;
            break;
        case 1:
            pw->rate_x = 0x60000;
            break;
        case 2:
            pw->rate_x = 0xA0000;
            break;
        case 3:
            pw->rate_x = 0xC0000;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
}

/* the grab on an opponent in the air, or the landing */
static void pl19_sp63(PLW *pw)
{
    if (pw->vs_player->pl_stand_flag == 0 && jp_catch_check4(pw, 37) == 1) {
        pw->routine_3 = 5;
        pl_char_set(pw, 2, 39);
        ok_catch(pw);
        if (pw->atck_level != 3) {
            super_add(pw, 8);
        }
        pl_catch_sd(pw);
        pw->muteki_flag = 1;
        catch_hosei1(pw);
    } else {
        pl_rate_add(pw);
        if (land_pos_ck(pw) == 1) {
            pw->routine_3 = 4;
            pw->jump_flag = 0;
            pl_land_sd(pw);
            land_pos_set(pw);
            ef_gr_set(pw, 0, 0);
            pl_char_set(pw, 2, 38);
        } else {
            pl_char_move(pw);
        }
    }
}

static void pl19_sp64(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the rise with the opponent from the animation's mark */
static void pl19_sp65(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0xE0000;
        pw->rate_gy = -0x5000;
    }
    pl_char_move(pw);
    catch_hosei0(pw);
}

/* at the top the opponent is thrown and the fighter takes their place, 96 higher */
static void pl19_sp66(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add_y(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        if (pw->atck_level == 3) {
            catch_out(pw, 89);
            pl_char_set(pw, 2, 41);
        } else {
            catch_out(pw, 88);
            pl_char_set(pw, 2, 40);
        }
        pw->disp_pos = em->disp_pos;
        pw->disp_pos.yy.w.h += 96;
        pw->oiuchi_flag = 1;
        pw->dir = 0;
        pw->timer0 = 22;
        pw->rate_y = 0;
        pw->rate_gy = -0x5000;
    } else {
        pl_char_move(pw);
        catch_hosei0(pw);
    }
}

/* After timer0 frames the fighter falls; on a hit or the landing it stands on the opponent, at a height by
   who they are. */
static void pl19_sp67(PLW *pw)
{
    static const short pl19_sp67_tbl[48] = {
        -4, 0, -15, -10, 0, 0, 0, 0,
        0, 0, -8, -12, 0, 0, 0, 0,
        16, -8, -12, -12, -12, -8, -4, 0,
        8, -16, -16, -8, -4, -12, 0, -10,
        0, 0, -12, 0, 0, 0, 0, 0,
        0, 0, 0, 0, -16, -4, 0, 0,
    };
    PLW *em = pw->vs_player;

    if (pw->timer0) {
        pw->timer0--;
        if (pw->timer0 == 0) {
            pw->hit_flag = 0;
            if (pw->atck_level == 3) {
                pl_char_set(pw, 2, 46);
            } else {
                pl_char_set(pw, 2, 45);
            }
        }
    } else {
        pl_rate_add_y(pw);
    }
    pl_char_move(pw);
    if (pw->hit_flag == 1 || land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->timer1 = 60;
        pw->disp_pos = em->disp_pos;
        land_pos_set(pw);
        pw->disp_pos.yy.w.h += pl19_sp67_tbl[em->pl_type];
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 43);
        } else {
            pl_char_set(pw, 2, 42);
        }
    }
}

/* 60 frames on the opponent, then the jump off */
static void pl19_sp68(PLW *pw)
{
    if (--pw->timer1 < 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x3000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
        }
        pl_char_set(pw, 2, 44);
    } else {
        pl_char_move(pw);
    }
}

static void pl19_sp69(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->rate_y < 0 && land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 38);
    }
}

/* the attack: the dive starts at the animation's mark */
static void pl19_sp6a(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pw->timer1 = 5;
        pw->rate_gx = 0;
        pw->rate_y = -0x40000;
        pw->rate_gy = -0x5000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x20000;
            break;
        case 1:
            pw->rate_x = 0x60000;
            break;
        case 2:
            pw->rate_x = 0xA0000;
            break;
        case 3:
            pw->rate_x = 0xC0000;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 49);
        } else {
            pl_char_set(pw, 2, 48);
        }
    }
}

/* it stops hitting after 5 frames of hits; on the floor it bounces back up */
static void pl19_sp6b(PLW *pw)
{
    if (pw->hit_flag) {
        pw->timer1--;
        if (pw->timer1 <= 0) {
            pw->no_hit_flag = 1;
        }
    }
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->no_hit_flag = 1;
        pw->jump_flag = 1;
        pw->rate_x = 0x30000;
        pw->rate_y = 0x30000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
    pl_char_move(pw);
}

static void pl19_sp6c(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 50);
    }
    pl_char_move(pw);
}

static void pl19_sp6d(PLW *pw)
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

/* Special move 7 (and 8): the fighter leaves the screen for 12 frames and comes back down at a place by
   strength, 8's further ahead. */
static void pl19_sp7(PLW *pw)
{
    static void (*pl19_sp7_tbl[4])(PLW *) = {
        pl19_sp70,
        pl19_sp71,
        pl19_sp72,
        pl19_sp73,
    };

    pw->routine_2 = 8;
    pl19_sp7_tbl[pw->routine_3](pw);
}

static void pl19_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 51);
}

static void pl19_sp71(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 12;
        pw->in_screen = 0;
    }
}

static void pl19_sp72(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->in_screen = 1;
        pw->timer0 = 1;
        switch (pw->atck_level) {
        case 0:
            pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 160;
            break;
        case 1:
            pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 32;
            break;
        case 2:
            pw->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 96;
            break;
        }
        if (pw->pl_sp_kind == 8) {
            pw->disp_pos.xx.w.h += 64;
        }
        land_pos_set(pw);
        pl_char_set(pw, 2, 52);
    }
}

/* facing the opponent on the first frame back */
static void pl19_sp73(PLW *pw)
{
    if (pw->timer0) {
        pw->timer0 = 0;
        pw->chr_dir = pw->pl_chr_dir;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 9, the guard cancel, and 10, the same rising attack from a command */
static void pl19_sp9(PLW *pw)
{
    static void (*pl19_sp9_tbl[4])(PLW *) = {
        pl19_sp90,
        pl19_sp91,
        pl19_sp92,
        pl19_sp93,
    };

    pl19_sp9_tbl[pw->routine_3](pw);
}

static void pl19_sp90(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_vesex_set(pw, 5, 99, 0);
    } else {
        super_add(pw, 4);
    }
    if (pw->pl_sp_kind == 9) {
        pl_char_set(pw, 2, pw->atck_level + 53);
    } else {
        pl_char_set(pw, 2, pw->atck_level + 62);
    }
}

static void pl19_sp91(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pls19_set(pw, 5);
    }
    pl_char_move(pw);
}

static void pl19_sp92(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        if (pw->pl_sp_kind == 9) {
            pl_char_set(pw, 2, pw->atck_level + 57);
        } else {
            pl_char_set(pw, 2, pw->atck_level + 66);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl19_sp93(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* special move 11, the taunt */
static void pl19_spb(PLW *pw)
{
    static void (*pl19_spb_tbl[2])(PLW *) = {
        pl19_spb0,
        pl_suki_move,
    };

    pl19_spb_tbl[pw->routine_3](pw);
}

static void pl19_spb0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 61);
}

/* the throws, on the ground and in the air */
void pl19_nage(PLW *pw)
{
    static void (*pl19_nage_tbl[3])(PLW *) = {
        pl19_nage0,
        pl19_nage1,
        pl19_nage2,
    };
    static void (*pl19_jnage_tbl[2])(PLW *) = {
        pl19_jnage0,
        pl19_jnage1,
    };

    if (pw->atck_status == 0) {
        pl19_nage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    } else {
        pl19_jnage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    }
}

static void pl19_nage0(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 0);
}

static void pl19_nage1(PLW *pw)
{
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        catch_out(pw, 33);
    } else {
        pl_char_move(pw);
    }
}

static void pl19_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl19_jnage0(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 4);
    }
    pl_char_move(pw);
}

static void pl19_jnage1(PLW *pw)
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

/* The dashes: forward and back on the ground are hops (fdash), in the air a flight (jdash). dash_no steps
   through each; an attack in either is a dash attack. */
#pragma auto_inline on
void pl19_dash(PLW *pw)
{
    static void (*pl19_dash_tbl[4])(PLW *) = {
        pl19_dash0,
        pl19_fdash,
        pl19_bdash,
        pl19_jdash,
    };

    pl19_dash_tbl[pw->routine_3](pw);
}

#pragma auto_inline reset

void pl19_dash0(PLW *pw)
{
    PL19_LW(pw)->dash_no = 0;
    if (pw->jump_flag) {
        pw->routine_3 = 3;
        pw->dir = 1;
        pl_char_set(pw, 0, 37);
    } else {
        if (pw->dir == 1) {
            pw->routine_3 = 1;
            pw->rate_x = 0x80000;
            pw->rate_gx = 0;
            pw->rate_y = 0x2A000;
            pw->rate_gy = 0;
            pl_char_set(pw, 0, 32);
        } else {
            pw->routine_3 = 2;
            pw->rate_x = -0x70000;
            pw->rate_gx = 0;
            pw->rate_y = 0x28000;
            pw->rate_gy = 0;
            pl_char_set(pw, 0, 33);
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl19_dash(pw);
}

#pragma auto_inline on
void pl19_fdash(PLW *pw)
{
    static void (*pl19_fdash_tbl[5])(PLW *) = {
        pl19_fdash0,
        pl19_fdash1,
        pl19_fdash2,
        pl19_fdash3,
        pl19_fdash4,
    };

    pl19_fdash_tbl[PL19_LW(pw)->dash_no](pw);
}

#pragma auto_inline reset

/* the landing at the end of a dash */
static inline void pl19_dash_land(PLW *pw)
{
    pw->jump_flag = 0;
    land_pos_set(pw);
    ef_gr_set(pw, 0, 0);
    pl_land_set(pw);
    pl_land_sd(pw);
}

/* the take-off at the animation's mark */
void pl19_fdash0(PLW *pw)
{
    pw->sp_ok_flag = 0;
    if (pw->trans.chr01 != 1) {
        PL19_LW(pw)->dash_no++;
        PL19_LW(pw)->hover_used = 0;
        pw->jump_flag = 1;
        pw->timer0 = 5;
    }
    pl_char_move(pw);
}

void pl19_fdash1(PLW *pw)
{
    if (--pw->timer0 < 0) {
        PL19_LW(pw)->dash_no++;
        pw->timer0 = 45;
    }
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pl19_dash_land(pw);
    } else {
        pl_char_move(pw);
    }
}

/* Whether the dash goes on: the lever held its way, but not in a demo once its time is up. */
static inline int pl19_dash_lever_ck(PLW *pw)
{
    if (!(pw->pl_enemy_flag && Sys->game_demo_flag && Sys->here_busy_flag && Sys->time_over_flag)) {
        if (pw->dir == 1) {
            if (pw->pl_sw_buff.new & KEY_FORWARD) {
                return 1;
            }
        } else if (pw->pl_sw_buff.new & KEY_BACK) {
            return 1;
        }
    }
    return 0;
}

/* timer0 frames of flight while the lever is held, with a trail every other frame */
void pl19_fdash2(PLW *pw)
{
    if (--pw->timer0 < 0 || !pl19_dash_lever_ck(pw)) {
        pl19_dash_ochi(pw);
    } else if (!pw->pl_enemy_flag && vampire_air_atck(pw) == 1) {
        pl19_dash_atck(pw);
    } else {
        pl_rate_add(pw);
        if (land_pos_ck(pw) == 1) {
            pl19_dash_land(pw);
        } else {
            pl_char_move(pw);
            if ((pw->timer0 & 1) == 0) {
                pls19_set(pw, 8);
            }
        }
    }
}

/* the fall after it, from which the fighter may attack, hover or dash again */
void pl19_fdash3(PLW *pw)
{
    if (pw->pl_enemy_flag == 0) {
        if (vampire_air_atck(pw) == 1) {
            pl19_dash_atck(pw);
            return;
        }
        if (pl_hover_ck(pw) == 1) {
            pl_hover_set(pw);
            return;
        }
    }
    pl_rate_add(pw);
    if (pw->fdash_flag) {
        pl_jdash_set(pw);
    } else if (land_pos_ck(pw) == 1) {
        pl19_dash_land(pw);
    } else {
        pl_char_move(pw);
    }
}

/* after a dash attack, attacking again once its animation has passed its mark */
void pl19_fdash4(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->sp_ok_flag = 0;
        pl19_dash_land(pw);
    } else {
        pl_char_move(pw);
        if (pw->pl_enemy_flag == 0 && pw->trans.chr01 < 0 && vampire_air_atck(pw) == 1) {
            pl19_dash_atck(pw);
        }
    }
}

/* the dash attacks, jump attacks that may be cancelled into anything */
void pl19_dash_atck(PLW *pw)
{
    pl19_dash_ochi(pw);
    PL19_LW(pw)->dash_no = 4;
    pw->atck_status = 2;
    pw->pl_atck_flag = 1;
    pl_atck_sub(pw);
    pw->chain_sw_buff = 0;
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
    pw->cancel_cnt = 127;
    pw->sp_cancel_cnt = 127;
    pw->sp_ok_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
}

void pl19_bdash(PLW *pw)
{
    pl19_fdash(pw);
}

void pl19_jdash(PLW *pw)
{
    static void (*pl19_jdash_tbl[5])(PLW *) = {
        pl19_jdash0,
        pl19_jdash1,
        pl19_jdash2,
        pl19_jdash3,
        pl19_fdash4,
    };

    pl19_jdash_tbl[PL19_LW(pw)->dash_no](pw);
}

/* the air dash's height: it sinks back to 24 above the floor */
static inline void pl19_jdash_move(PLW *pw)
{
    int rate = (0x180000 - pw->disp_pos.yy.l) >> 4;

    if (rate > 0) {
        rate = 0;
    }
    pw->rate_y = rate;
    pl_rate_add_y(pw);
    pl_rate_add(pw);
}

/* the start at the animation's mark, drifting up or down by the lever */
void pl19_jdash0(PLW *pw)
{
    pw->sp_ok_flag = 0;
    if (pw->trans.chr01 != 1) {
        PL19_LW(pw)->dash_no++;
        pw->jump_flag = 1;
        pw->pl_atck_flag = 1;
        pw->timer0 = 0;
        pw->rate_x = 0x20000;
        pw->rate_gx = 0x8000;
        pw->rate_y = 0;
        pw->rate_gy = 0;
        if (pw->atck_lever & KEY_UP) {
            pw->rate_gy = 0x10000;
        } else if (pw->atck_lever & KEY_DOWN) {
            pw->rate_gy = -0x10000;
        }
        pl19_jdash_move(pw);
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_char_move(pw);
}

void pl19_jdash1(PLW *pw)
{
    if (--pw->timer0 < 0) {
        PL19_LW(pw)->dash_no++;
        pw->timer0 = 23;
    }
    pl19_jdash_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl19_dash_land(pw);
    } else {
        pl_char_move(pw);
    }
}

/* 23 frames of flight, then the slowing fall */
void pl19_jdash2(PLW *pw)
{
    if (--pw->timer0 < 0) {
        PL19_LW(pw)->dash_no = 3;
        pw->rate_gx = -0xC000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
        pw->rate_y = 0x20000;
        pw->rate_gy = -0x6000;
        pl_char_set(pw, 0, 38);
    } else if (pw->pl_enemy_flag == 0 && vampire_air_atck(pw) == 1) {
        pl19_dash_atck(pw);
    } else {
        pl19_jdash_move(pw);
        if (land_pos_ck(pw) == 1) {
            pl19_dash_land(pw);
        } else {
            pl_char_move(pw);
        }
    }
}

void pl19_jdash3(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && vampire_air_atck(pw) == 1) {
        pl19_dash_atck(pw);
    } else {
        pl_rate_add(pw);
        if (land_pos_ck(pw) == 1) {
            pl19_dash_land(pw);
        } else {
            pl_char_move(pw);
        }
    }
}

/* the fall that ends a dash */
void pl19_dash_ochi(PLW *pw)
{
    PL19_LW(pw)->dash_no = 3;
    if (pw->dir == 1) {
        pw->rate_x = 0x40000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x10000;
        pw->rate_gy = -0x4000;
    } else {
        pw->rate_x = -0x20000;
        pw->rate_gx = 0x800;
        pw->rate_y = 0x18000;
        pw->rate_gy = -0x4000;
    }
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
    pl_char_set(pw, 0, 34);
}
