/* Urien: win pose, entrance, normal and jumping attacks, special moves and super combos, and throws. Each move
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
#include "pl1b.h"
#include "pshl1b.h"

static void pl1b_win0(PLW *pw);
static void pl1b_win1(PLW *pw);
static void pl1b_win2(PLW *pw);
static void pl1b_win3(PLW *pw);
static void pl1b_appear0(PLW *pw);
static void pl1b_appear1(PLW *pw);
static void pl1b_nml_p00(PLW *pw);
static void pl1b_nml_p02(PLW *pw);
static void pl1b_nml_p03(PLW *pw);
static void pl1b_nml_k00(PLW *pw);
static void pl1b_sit_p00(PLW *pw);
static void pl1b_sit_p02(PLW *pw);
static void pl1b_sit_k00(PLW *pw);
static void pl1b_jatck00(PLW *pw);
static void pl1b_sp0(PLW *pw);
static void pl1b_sp00(PLW *pw);
static void pl1b_sp01(PLW *pw);
static void pl1b_sp1(PLW *pw);
static void pl1b_sp10(PLW *pw);
static void pl1b_sp11(PLW *pw);
static void pl1b_sp12(PLW *pw);
static void pl1b_sp13(PLW *pw);
static void pl1b_sp2(PLW *pw);
static void pl1b_sp20(PLW *pw);
static void pl1b_sp21(PLW *pw);
static void pl1b_sp3(PLW *pw);
static void pl1b_sp30(PLW *pw);
static void pl1b_sp31(PLW *pw);
static void pl1b_sp32(PLW *pw);
static void pl1b_sp4(PLW *pw);
static void pl1b_sp40(PLW *pw);
static void pl1b_sp41(PLW *pw);
static void pl1b_sp42(PLW *pw);
static void pl1b_sp43(PLW *pw);
static void pl1b_sp44(PLW *pw);
static void pl1b_sp5(PLW *pw);
static void pl1b_sp50(PLW *pw);
static void pl1b_sp51(PLW *pw);
static void pl1b_sp52(PLW *pw);
static void pl1b_sp53(PLW *pw);
static void pl1b_sp54(PLW *pw);
static void pl1b_sp6(PLW *pw);
static void pl1b_sp60(PLW *pw);
static void pl1b_sp61(PLW *pw);
static void pl1b_sp62(PLW *pw);
static void pl1b_sp63(PLW *pw);
static void pl1b_sp64(PLW *pw);
static void pl1b_sp7(PLW *pw);
static void pl1b_sp70(PLW *pw);
static void pl1b_sp71(PLW *pw);
static void pl1b_sp72(PLW *pw);
static void pl1b_sp73(PLW *pw);
static void pl1b_sp74(PLW *pw);
static void pl1b_sp75(PLW *pw);
static void pl1b_sp76(PLW *pw);
static void pl1b_sp77(PLW *pw);
static void pl1b_sp78(PLW *pw);
static void pl1b_sp79(PLW *pw);
static void pl1b_nage00(PLW *pw);
static void pl1b_nage01(PLW *pw);
static void pl1b_nage02(PLW *pw);
static void pl1b_nage10(PLW *pw);
static void pl1b_nage11(PLW *pw);
static void pl1b_nage12(PLW *pw);
static void pl1b_nage13(PLW *pw);
static void pl1b_jnage0(PLW *pw);
static void pl1b_jnage1(PLW *pw);

void pl1b_init(void)
{
}

void pl1b_win(PLW *pw)
{
    static void (*pl1b_win_tbl[4])(PLW *) = { pl1b_win0, pl1b_win1, pl1b_win2, pl1b_win3 };

    pl1b_win_tbl[pw->routine_3](pw);
}

static void pl1b_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl1b_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

/* the win pose, and a line for the first three */
static void pl1b_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
    switch (pw->win_pause_no) {
    case 0:
        CpSnd_pl_vo_Req(pw, 18);
        break;
    case 1:
        CpSnd_pl_vo_Req(pw, 33);
        break;
    case 2:
        CpSnd_pl_vo_Req(pw, 32);
        break;
    case 3:
    case 4:
    case 5:
        break;
    }
}

static void pl1b_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl1b_appear(PLW *pw)
{
    static void (*pl1b_appear_tbl[2])(PLW *) = { pl1b_appear0, pl1b_appear1 };

    pl1b_appear_tbl[pw->routine_3](pw);
}

/* in a mirror match the second player waits half a second */
static void pl1b_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->routine_3++;
    pl_char_set(pw, 0, 36);
}

static void pl1b_appear1(PLW *pw)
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

void pl1b_atck(PLW *pw)
{
    static void (*pl1b_np_tbl[4])(PLW *) = { pl1b_nml_p00, pl_atck_move, pl1b_nml_p02, pl1b_nml_p03 };
    static void (*pl1b_nk_tbl[2])(PLW *) = { pl1b_nml_k00, pl_atck_move };
    static void (*pl1b_sp_tbl[3])(PLW *) = { pl1b_sit_p00, pl_atck_move, pl1b_sit_p02 };
    static void (*pl1b_sk_tbl[2])(PLW *) = { pl1b_sit_k00, pl_atck_move };
    static void (*pl1b_jatck_tbl[1])(PLW *) = { pl1b_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl1b_np_tbl[pw->routine_3](pw);
        } else {
            pl1b_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl1b_sp_tbl[pw->routine_3](pw);
        } else {
            pl1b_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl1b_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches: near or far by the distance, and two more by the lever */
static void pl1b_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pw->routine_3 = 2;
        if (pw->em_target_dist < 32) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 3;
            chr_no = 30;
        } else if (pw->em_target_dist < 44) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 31;
        } else if (pw->atck_lever & KEY_BACK) {
            chr_no = 32;
        } else if (pw->em_target_dist < 58) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the light punch: a medium punch chains into its follow-up, or it chains into itself */
static void pl1b_nml_p02(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->pl_enemy_flag == 0) {
        if (pw->hit_flag) {
            if (pw->chain_sw_buff) {
                lev = pw->chain_sw_buff;
                pw->chain_sw_buff = 0;
            } else {
                lev = pw->pl_sw_buff.on;
            }
            if (lev & KEY_MP) {
                pw->routine_3 = 1;
                pw->hit_flag = 0;
                pl_atck_nml(pw, 34);
                return;
            }
        }
        if (pw->trans.chr01 < 0 && pl_rensya(pw) == 1) {
            pw->routine_3 = 0;
            return;
        }
    }
}

/* the forward medium punch: a heavy punch with the lever forward chains into its follow-up */
static void pl1b_nml_p03(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    pl_at_mv_x(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->pl_enemy_flag == 0) {
        if (pw->hit_flag) {
            if (pw->chain_sw_buff) {
                lev = pw->chain_sw_buff;
                pw->chain_sw_buff = 0;
            } else {
                lev = pw->pl_sw_buff.on;
            }
            if ((lev & KEY_HP) && (pw->pl_sw_buff.new & KEY_FORWARD)) {
                pw->routine_3 = 1;
                pw->hit_flag = 0;
                pl_atck_nml(pw, 31);
                return;
            }
        }
        if (pw->trans.chr01 < 0 && pl_rensya(pw) == 1) {
            pw->routine_3 = 0;
            return;
        }
    }
}

/* the standing kicks: near or far by the distance; the medium with the lever forward is another */
static void pl1b_nml_k00(PLW *pw)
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
            chr_no = 33;
        } else if (pw->em_target_dist < 50) {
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

/* the crouching punches; the heavy one remembers whether the opponent was already in the air */
static void pl1b_sit_p00(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 12);
        break;
    case 1:
        pl_atck_nml(pw, 13);
        break;
    case 2:
        pw->routine_3 = 2;
        if (em->aerial_timer) {
            pw->dir = 1;
        } else {
            pw->dir = 0;
        }
        pl_atck_nml(pw, 14);
        break;
    }
}

/* the crouching heavy punch: a hit gives the opponent its air time, unless it had some when the punch started */
static void pl1b_sit_p02(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.seq_type < 0) {
        if (pw->hit_flag == 1 && em->aerial_timer == 0 && pw->dir == 0) {
            em->aerial_timer = 40;
        }
        pl_to_sit(pw);
    }
    pl_char_move(pw);
    pl_at_mv_x(pw);
}

static void pl1b_sit_k00(PLW *pw)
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

static void pl1b_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

void pl1b_jatck_set(PLW *pw)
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

/* the first super combo, while no shot of its own is out */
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

/* the second super combo; with two punches it is the strongest */
inline static int cmd_super_p2_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (cmd_214214p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        if (cmd_PP_check(pw) == 1) {
            pw->atck_level = 3;
        }
        return 1;
    }
    return 0;
}

/* the third super combo */
inline static int cmd_super_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (cmd_236236k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* down held, then up and a punch */
inline static int cmd_28p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (chg_28p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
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

/* down held, then up and a kick */
inline static int cmd_28k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (chg_28k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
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

/* back held, then forward and a kick */
inline static int cmd_46k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (chg_46k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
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
        if (cmd_PP_check(pw) == 1 && especial_ck(pw) == 1) {
            pw->atck_level = 3;
            pw->routine_2 = 11;
        }
        return 1;
    }
    return 0;
}

/* the taunt */
inline static int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

void pl1b_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_super_p_ck(pw)) {
            return;
        }
        if (cmd_super_p2_ck(pw)) {
            return;
        }
        if (cmd_super_k_ck(pw)) {
            return;
        }
        if (cmd_28p_ck(pw)) {
            return;
        }
        if (cmd_28k_ck(pw)) {
            return;
        }
        if (cmd_46k_ck(pw)) {
            return;
        }
        if (cmd_236p_ck(pw)) {
            return;
        }
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
}

/* whether the computer may go on with the move it chose */
int em1b_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 0:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            pw->atck_level = Rnd() & 3;
            em_es_checker(pw);
            return 1;
        }
        break;
    case 5:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 6:
    case 7:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 1:
    case 3:
    case 4:
        pw->atck_level = Rnd() & 3;
        em_es_checker(pw);
        return 1;
    case 2:
        return 1;
    }
    return 0;
}

void em1b_special(PLW *pw)
{
    pl1b_special(pw);
}

/* inlined into em1b_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl1b_special(PLW *pw)
{
    static void (*pl1b_sp_tbl[8])(PLW *) = {
        pl1b_sp0, pl1b_sp1, pl1b_sp2, pl1b_sp3, pl1b_sp4, pl1b_sp5, pl1b_sp6, pl1b_sp7,
    };

    pl1b_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* the shot */
static void pl1b_sp0(PLW *pw)
{
    static void (*pl1b_sp0_tbl[3])(PLW *) = { pl1b_sp00, pl1b_sp01, pl_suki_move };

    pl1b_sp0_tbl[pw->routine_3](pw);
}

/* the computer picks the strength at random; two punches make it the strongest */
static void pl1b_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 180;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, -17, 130);
    } else {
        if (pw->pl_enemy_flag) {
            switch (Rnd() % 3) {
            default:
                pw->atck_level = 0;
                break;
            case 1:
                pw->atck_level = 1;
                break;
            case 2:
                pw->atck_level = 2;
                break;
            }
        }
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 4);
}

/* the shot is held while its button stays down, three seconds at most */
static void pl1b_sp01(PLW *pw)
{
    int shoot_flag;

    pl_char_move(pw);
    pw->timer0--;
    if (pw->trans.chr01) {
        shoot_flag = 0;
        if (pw->pl_enemy_flag) {
            shoot_flag++;
        } else if (pw->timer0 > 0) {
            switch (pw->atck_level) {
            case 0:
                if (!(pw->pl_sw_buff.new & KEY_LP)) {
                    shoot_flag++;
                }
                break;
            case 1:
                if (!(pw->pl_sw_buff.new & KEY_MP)) {
                    shoot_flag++;
                }
                break;
            case 2:
                if (!(pw->pl_sw_buff.new & KEY_HP)) {
                    shoot_flag++;
                }
                break;
            case 3:
                shoot_flag++;
                break;
            }
        } else {
            shoot_flag++;
        }
        if (shoot_flag) {
            pw->routine_3++;
            pshl1b_set(pw, 0);
            pw->pl_shl_cnt++;
            pl_char_set(pw, 2, pw->atck_level + 8);
        }
    }
}

/* the rush forward, back held then forward */
static void pl1b_sp1(PLW *pw)
{
    static void (*pl1b_sp1_tbl[4])(PLW *) = { pl1b_sp10, pl1b_sp11, pl1b_sp12, pl1b_sp13 };

    pl1b_sp1_tbl[pw->routine_3](pw);
}

static void pl1b_sp10(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, -18, 89);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 12);
}

/* the rush lasts longer with the stronger button */
static void pl1b_sp11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pw->rate_x = 0xB0000;
        pw->rate_gx = 0;
        switch (pw->atck_level) {
        case 0:
            pw->timer0 = 8;
            break;
        case 1:
            pw->timer0 = 16;
            break;
        case 2:
            pw->timer0 = 24;
            break;
        case 3:
            pw->timer0 = 24;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

/* it stops when the time is up, on a hit, or at the wall in front */
static void pl1b_sp12(PLW *pw)
{
    pl_rate_add_x(pw);
    if (--pw->timer0 <= 0 || pw->hit_flag || pw->pl_kabe_flag - pw->chr_dir == 1) {
        pw->routine_3++;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
        pl_char_set(pw, 2, pw->atck_level + 16);
    } else {
        pl_char_move(pw);
    }
}

static void pl1b_sp13(PLW *pw)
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

/* the taunt */
static void pl1b_sp2(PLW *pw)
{
    static void (*pl1b_sp2_tbl[2])(PLW *) = { pl1b_sp20, pl1b_sp21 };

    pl1b_sp2_tbl[pw->routine_3](pw);
}

static void pl1b_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 3);
}

/* the screen shakes at each mark of the animation */
static void pl1b_sp21(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
            cam_shake_set(1);
            ef_sp_gr_hit_set(pw, 0, 0);
        }
    }
}

/* the jumping attack, down held then up and a punch */
static void pl1b_sp3(PLW *pw)
{
    static void (*pl1b_sp3_tbl[3])(PLW *) = { pl1b_sp30, pl1b_sp31, pl1b_sp32 };

    pl1b_sp3_tbl[pw->routine_3](pw);
}

/* higher with the stronger button */
static void pl1b_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->super_cancel_disable = 1;
    pw->pl_stand_flag = 0;
    pw->jump_flag = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, -14, 104);
    } else {
        super_add(pw, 4);
    }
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
    case 3:
        pw->rate_y = 0x60000;
        break;
    }
    rate_x_dir(pw);
    pl_jump_sd(pw);
    ef_jmp_set(pw);
    pl_char_set(pw, 2, pw->atck_level + 20);
}

static void pl1b_sp31(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 24);
    }
}

static void pl1b_sp32(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the dive, down held then up and a kick */
static void pl1b_sp4(PLW *pw)
{
    static void (*pl1b_sp4_tbl[5])(PLW *) = { pl1b_sp40, pl1b_sp41, pl1b_sp42, pl1b_sp43, pl1b_sp44 };

    pl1b_sp4_tbl[pw->routine_3](pw);
}

/* straight up; the computer picks the strength by the distance, and the strongest flies to the opponent */
static void pl1b_sp40(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->super_cancel_disable = 1;
    pw->pl_stand_flag = 0;
    pw->jump_flag = 1;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, 5, 75);
    } else {
        if (pw->pl_enemy_flag) {
            if (pw->em_target_dist < 88) {
                pw->atck_level = 0;
            } else if (pw->em_target_dist < 168) {
                pw->atck_level = 1;
            } else {
                pw->atck_level = 2;
            }
        }
        super_add(pw, 4);
    }
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0xC0000;
        pw->rate_gy = -0xC000;
        break;
    case 1:
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0xC0000;
        pw->rate_gy = -0xC000;
        break;
    case 2:
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0xC0000;
        pw->rate_gy = -0xC000;
        break;
    case 3:
        pw->rate_x = (em->disp_pos.xx.l - pw->disp_pos.xx.l) / 16;
        pw->rate_gx = 0;
        pw->rate_y = 0xC0000;
        pw->rate_gy = -0xC000;
        break;
    }
    if (pw->atck_level != 3) {
        rate_x_dir(pw);
    }
    pl_jump_sd(pw);
    ef_jmp_set(pw);
    pl_char_set(pw, 2, pw->atck_level + 28);
}

/* at the top it dives, farther with the stronger button */
static void pl1b_sp41(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->rate_y == 0) {
        pw->routine_3++;
        pw->hit_flag = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x30000;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x6000;
            break;
        case 1:
            pw->rate_x = 0x54000;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x6000;
            break;
        case 2:
            pw->rate_x = 0x78000;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x6000;
            break;
        case 3:
            pw->rate_x = 0;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x8000;
            break;
        }
        if (pw->atck_level != 3) {
            rate_x_dir(pw);
        }
        pl_char_set(pw, 2, pw->atck_level + 32);
    }
}

/* on a hit it bounces back off the opponent */
static void pl1b_sp42(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 40);
    } else if (pw->hit_flag) {
        pw->routine_3++;
        switch (pw->atck_level) {
        case 0:
        case 1:
        case 2:
        case 3:
            pw->rate_x = -0x20000;
            pw->rate_gx = 0;
            pw->rate_y = 0x30000;
            pw->rate_gy = -0x6000;
            break;
        }
        rate_x_dir(pw);
        pl_char_set(pw, 2, pw->atck_level + 36);
    }
}

/* the bounce hangs for a moment at each mark of the animation */
static void pl1b_sp43(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
    }
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 40);
    }
}

static void pl1b_sp44(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the first super combo: the big shot */
static void pl1b_sp5(PLW *pw)
{
    static void (*pl1b_sp5_tbl[5])(PLW *) = { pl1b_sp50, pl1b_sp51, pl1b_sp52, pl1b_sp53, pl1b_sp54 };

    pw->routine_2 = 8;
    pl1b_sp5_tbl[pw->routine_3](pw);
}

static void pl1b_sp50(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 44);
}

static void pl1b_sp51(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 13, 70);
    }
    pl_char_move(pw);
}

static void pl1b_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
    }
}

static void pl1b_sp53(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl1b_set(pw, 2);
        pw->pl_shl_cnt++;
    }
}

static void pl1b_sp54(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the second super combo: a shot the strength aims */
static void pl1b_sp6(PLW *pw)
{
    static void (*pl1b_sp6_tbl[5])(PLW *) = { pl1b_sp60, pl1b_sp61, pl1b_sp62, pl1b_sp63, pl1b_sp64 };

    pw->routine_2 = 8;
    pl1b_sp6_tbl[pw->routine_3](pw);
}

/* the computer picks the strength by the distance, sometimes the strongest against a jump */
static void pl1b_sp60(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    combo_calc(pw);
    if (pw->pl_enemy_flag) {
        if (pw->em_target_dist < 88) {
            pw->atck_level = 0;
        } else if (pw->em_target_dist < 168) {
            pw->atck_level = 1;
        } else {
            pw->atck_level = 2;
        }
        if (em->jump_flag && (Rnd() & 3) == 0) {
            pw->atck_level = 3;
        }
    }
    pl_char_set(pw, 2, 46);
}

static void pl1b_sp61(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 13, 70);
    }
    pl_char_move(pw);
}

static void pl1b_sp62(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
    }
}

static void pl1b_sp63(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl1b_set(pw, 3);
    }
}

static void pl1b_sp64(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the third super combo: a run of rushes, the last one a grab */
static void pl1b_sp7(PLW *pw)
{
    static void (*pl1b_sp7_tbl[10])(PLW *) = {
        pl1b_sp70, pl1b_sp71, pl1b_sp72, pl1b_sp73, pl1b_sp74, pl1b_sp75, pl1b_sp76, pl1b_sp77, pl1b_sp78, pl1b_sp79,
    };

    pw->routine_2 = 8;
    pl1b_sp7_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl1b_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->hit_flag = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 47);
}

static void pl1b_sp71(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 13, 70);
    }
    pl_char_move(pw);
}

static void pl1b_sp72(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        shl_super_time_set(pw);
    }
}

/* a rush, starting at each mark of the animation; a shout when the one before hit */
static void pl1b_sp73(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        if (pw->hit_flag) {
            CpSnd_pl_vo_Req(pw, 32);
        }
        pw->hit_flag = 0;
        pw->rate_x = 0xB0000;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
}

static void pl1b_sp74(PLW *pw)
{
    pl1b_sp73(pw);
}

static void pl1b_sp75(PLW *pw)
{
    pl1b_sp73(pw);
}

static void pl1b_sp76(PLW *pw)
{
    pl1b_sp73(pw);
}

/* the last rush catches the opponent if it hits */
static void pl1b_sp77(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01 < 0) {
        pw->trans.chr01 = 0;
        pw->hit_flag = 0;
        pw->rate_x = 0xB0000;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    if (pw->trans.chr00 && pw->hit_flag == 1) {
        pw->routine_3++;
        ok_catch(pw);
        pl_char_move(pw);
        CpSnd_pl_vo_Req(em, 2);
        pw->timer0 = 16;
    }
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl1b_sp78(PLW *pw)
{
    if (--pw->timer0 < 0) {
        pw->routine_3++;
    }
}

static void pl1b_sp79(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        catch_out(pw, 48);
    }
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl1b_nage(PLW *pw)
{
    static void (*pl1b_nage0_tbl[3])(PLW *) = { pl1b_nage00, pl1b_nage01, pl1b_nage02 };
    static void (*pl1b_nage1_tbl[4])(PLW *) = { pl1b_nage10, pl1b_nage11, pl1b_nage12, pl1b_nage13 };
    static void (*pl1b_jnage_tbl[2])(PLW *) = { pl1b_jnage0, pl1b_jnage1 };

    if (pw->atck_status == 0) {
        if (pw->nage_status == 0) {
            pl1b_nage0_tbl[pw->routine_3](pw);
        } else {
            pl1b_nage1_tbl[pw->routine_3](pw);
        }
        catch_hosei0(pw);
    } else {
        pl1b_jnage_tbl[pw->routine_3](pw);
        catch_hosei0(pw);
    }
}

/* the throw */
static void pl1b_nage00(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 0);
}

static void pl1b_nage01(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 21);
        ef_gr_set(pw, 0, 0);
        ef_gr_hit_set(em, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

static void pl1b_nage02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the hold */
static void pl1b_nage10(PLW *pw)
{
    pw->routine_3++;
    pw->timer = 120;
    pw->timer0 = 0;
    pw->timer1 = 0;
    pl_char_set(pw, 2, 1);
}

/* a hit at each mark of the animation, until the opponent breaks free */
static void pl1b_nage11(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -32, 133);
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pl_char_set(pw, 2, 2);
            return;
        }
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 22);
        } else {
            catch_dm_calc3(pw, 22);
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    pl_char_move(pw);
}

static void pl1b_nage12(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        catch_out(pw, 22);
    } else {
        pl_char_move(pw);
    }
}

static void pl1b_nage13(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the air throw */
static void pl1b_jnage0(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 4);
    }
    pl_char_move(pw);
}

static void pl1b_jnage1(PLW *pw)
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
