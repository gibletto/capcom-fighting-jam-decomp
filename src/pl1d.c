/* Kenji: win pose, entrance, normal and jumping attacks, special moves and super combos, and the throw. Each move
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
#include "pl1d.h"
#include "pshl1d.h"
#include "pls1d.h"
#include "efct1d.h"

static void pl1d_win0(PLW *pw);
static void pl1d_win1(PLW *pw);
static void pl1d_win2(PLW *pw);
static void pl1d_win3(PLW *pw);
static void pl1d_win4(PLW *pw);
static void pl1d_appear0(PLW *pw);
static void pl1d_appear1(PLW *pw);
static void pl1d_nml_p00(PLW *pw);
static void pl1d_nml_p02(PLW *pw);
static void pl1d_nml_p03(PLW *pw);
static void pl1d_nml_k00(PLW *pw);
static void pl1d_nml_k03(PLW *pw);
static void pl1d_sit_p00(PLW *pw);
static void pl1d_sit_k00(PLW *pw);
static void pl1d_jatck00(PLW *pw);
static void pl1d_jatck01(PLW *pw);
static void pl1d_sp0(PLW *pw);
static void pl1d_sp00(PLW *pw);
static void pl1d_sp1(PLW *pw);
static void pl1d_sp10(PLW *pw);
static void pl1d_sp11(PLW *pw);
static void pl1d_sp3(PLW *pw);
static void pl1d_sp30(PLW *pw);
static void pl1d_sp31(PLW *pw);
static void pl1d_sp4(PLW *pw);
static void pl1d_sp40(PLW *pw);
static void pl1d_sp41(PLW *pw);
static void pl1d_sp42(PLW *pw);
static void pl1d_sp43(PLW *pw);
static void pl1d_sp5(PLW *pw);
static void pl1d_sp50(PLW *pw);
static void pl1d_sp51(PLW *pw);
static void pl1d_sp52(PLW *pw);
static void pl1d_sp53(PLW *pw);
static void pl1d_sp6(PLW *pw);
static void pl1d_sp60(PLW *pw);
static void pl1d_sp61(PLW *pw);
static void pl1d_sp7(PLW *pw);
static void pl1d_sp70(PLW *pw);
static void pl1d_sp71(PLW *pw);
static void pl1d_sp72(PLW *pw);
static void pl1d_sp73(PLW *pw);
static void pl1d_sp8(PLW *pw);
static void pl1d_sp80(PLW *pw);
static void pl1d_sp81(PLW *pw);
static void pl1d_sp82(PLW *pw);
static void pl1d_sp83(PLW *pw);
static void pl1d_sp84(PLW *pw);
static void pl1d_sp9(PLW *pw);
static void pl1d_sp90(PLW *pw);
static void pl1d_sp91(PLW *pw);
static void pl1d_sp92(PLW *pw);
static void pl1d_spa(PLW *pw);
static void pl1d_spa0(PLW *pw);
static void pl1d_spa1(PLW *pw);
static void pl1d_spa2(PLW *pw);
static void pl1d_spb(PLW *pw);
static void pl1d_spb0(PLW *pw);
static void pl1d_spb1(PLW *pw);
static void pl1d_spb2(PLW *pw);
static void pl1d_spb3(PLW *pw);
static void pl1d_spb4(PLW *pw);
static void pl1d_spb5(PLW *pw);
static void pl1d_spb6(PLW *pw);
static void pl1d_spb7(PLW *pw);
static void pl1d_spb8(PLW *pw);
static void pl1d_spb9(PLW *pw);
static void pl1d_spba(PLW *pw);
static void pl1d_nage0(PLW *pw);
static void pl1d_nage1(PLW *pw);
static void pl1d_nage2(PLW *pw);

void pl1d_init(PLW *pw)
{
    pw->blade_use = 1;
    efct1d_set(pw);
}

void pl1d_win(PLW *pw)
{
    static void (*pl1d_win_tbl[5])(PLW *) = { pl1d_win0, pl1d_win1, pl1d_win2, pl1d_win3, pl1d_win4 };

    pl1d_win_tbl[pw->routine_3](pw);
}

static void pl1d_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl1d_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

/* the first three poses throw an effect and hold a while */
static void pl1d_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };
    int win_no;

    pw->routine_3++;
    win_no = win_chr_tbl[pw->win_pause_no];
    switch (win_no) {
    case 0:
    case 1:
    case 2:
        pw->timer0 = 196;
        break;
    default:
        pw->routine_3++;
        pw->timer0 = 0;
        break;
    }
    pl_char_set(pw, 0, win_no + 44);
}

static void pl1d_win3(PLW *pw)
{
    pw->timer0--;
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pls1d_set(pw, 1);
    }
    pl_char_move(pw);
}

static void pl1d_win4(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->timer0 = 0;
        score_wait_wait(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl1d_appear(PLW *pw)
{
    static void (*pl1d_appear_tbl[2])(PLW *) = { pl1d_appear0, pl1d_appear1 };

    pl1d_appear_tbl[pw->routine_3](pw);
}

/* in a mirror match the second player waits half a second */
static void pl1d_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->routine_3++;
    pl_char_set(pw, 0, 36);
}

static void pl1d_appear1(PLW *pw)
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

void pl1d_atck(PLW *pw)
{
    static void (*pl1d_np_tbl[4])(PLW *) = { pl1d_nml_p00, pl_atck_move, pl1d_nml_p02, pl1d_nml_p03 };
    static void (*pl1d_nk_tbl[4])(PLW *) = { pl1d_nml_k00, pl_atck_move, pl1d_nml_p03, pl1d_nml_k03 };
    static void (*pl1d_sp_tbl[3])(PLW *) = { pl1d_sit_p00, pl_atck_move, pl1d_nml_p03 };
    static void (*pl1d_sk_tbl[3])(PLW *) = { pl1d_sit_k00, pl_atck_move, pl1d_nml_p03 };
    static void (*pl1d_jatck_tbl[2])(PLW *) = { pl1d_jatck00, pl1d_jatck01 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl1d_np_tbl[pw->routine_3](pw);
        } else {
            pl1d_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl1d_sp_tbl[pw->routine_3](pw);
        } else {
            pl1d_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl1d_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches: near or far by the distance; the medium with the lever forward is a hop */
static void pl1d_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    pw->hit_flag = 0;
    PL1D_LW(pw)->air_jump = 0;
    switch (pw->atck_level) {
    case 0:
        pw->routine_3 = 3;
        if (pw->em_target_dist < 32) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            pw->jump_flag = 1;
            pw->rate_x = 0x30000;
            pw->rate_gx = 0;
            ef_jmp_set(pw);
            rate_x_dir(pw);
            chr_no = 37;
        } else if (pw->em_target_dist < 44) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        pw->routine_3 = 3;
        if (pw->em_target_dist < 58) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the hop forward; its landing check never fires, since chr01 is 0 there */
static void pl1d_nml_p02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (!pw->trans.chr01) {
        if (pw->trans.chr01 == 2) {
            pw->trans.chr01 = 1;
            land_pos_set(pw);
            pw->jump_flag = 0;
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
        pl_rate_add_x(pw);
    }
}

/* the chains: a hit lets a button pressed now or held in the chain buffer cancel into the next attack */
static void pl1d_nml_p03(PLW *pw)
{
    pl_atck_move(pw);
    if (pw->hit_flag) {
        switch (pw->code_ptr->pl_free) {
        case 0:
            break;
        case 1:
            if (pw->atck_kind == 0 && ((pw->chain_sw_buff & KEY_HP) || (pw->pl_sw_buff.on & KEY_HP))) {
                pw->hit_flag = 0;
                pw->atck_status = 0;
                pw->pl_stand_flag = 0;
                pw->atck_kind = 0;
                pw->routine_3 = 1;
                if (pw->atck_lever & KEY_DOWN) {
                    pl_char_set(pw, 3, 31);
                } else {
                    pl_char_set(pw, 3, 30);
                }
                return;
            }
            if ((pw->chain_sw_buff & KEY_MP) || (pw->pl_sw_buff.on & KEY_MP)) {
                pw->hit_flag = 0;
                pw->atck_level = 1;
                pw->atck_kind = 0;
                PL1D_LW(pw)->air_jump = 0;
                pw->routine_3 = 1;
                if (pw->atck_lever & KEY_DOWN) {
                    pw->atck_status = 1;
                    pw->pl_stand_flag = 1;
                    pl_char_set(pw, 3, 13);
                } else {
                    pw->atck_status = 0;
                    pw->pl_stand_flag = 0;
                    if (pw->em_target_dist < 44) {
                        pl_char_set(pw, 3, 2);
                    } else {
                        pl_char_set(pw, 3, 3);
                    }
                }
            } else if ((pw->chain_sw_buff & KEY_MK) || (pw->pl_sw_buff.on & KEY_MK)) {
                pw->hit_flag = 0;
                pw->atck_level = 1;
                pw->atck_kind = 1;
                PL1D_LW(pw)->air_jump = 0;
                pw->routine_3 = 1;
                if (pw->atck_lever & KEY_DOWN) {
                    pw->atck_status = 1;
                    pw->pl_stand_flag = 1;
                    pl_char_set(pw, 3, 16);
                } else {
                    pw->routine_3 = 2;
                    pw->atck_status = 0;
                    pw->pl_stand_flag = 0;
                    if (pw->em_target_dist < 44) {
                        pl_char_set(pw, 3, 8);
                    } else {
                        pl_char_set(pw, 3, 9);
                    }
                }
            }
            break;
        case 2:
            if ((pw->chain_sw_buff & KEY_HP) || (pw->pl_sw_buff.on & KEY_HP)) {
                pw->routine_3 = 1;
                pw->hit_flag = 0;
                pl_char_set(pw, 3, 32);
            }
            break;
        case 3:
            if ((pw->chain_sw_buff & KEY_HK) || (pw->pl_sw_buff.on & KEY_HK)) {
                pw->routine_3 = 3;
                pw->hit_flag = 0;
                pw->jump_flag = 1;
                ef_jmp_set(pw);
                pw->rate_x = 0x40000;
                pw->rate_gx = -0x2000;
                pw->rate_y = 0x48000;
                pw->rate_gy = -0x4000;
                rate_x_dir(pw);
                pl_char_set(pw, 3, 33);
            }
            break;
        }
    }
}

/* the standing kicks, near or far by the distance; the heavy one can't be countered */
static void pl1d_nml_k00(PLW *pw)
{
    PL1D_LW(pw)->air_jump = 0;
    pw->hit_flag = 0;
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pw->routine_3 = 2;
        pl_atck_nml(pw, pw->em_target_dist < 48 ? 6 : 7);
        break;
    case 1:
        pw->routine_3 = 2;
        pl_atck_nml(pw, pw->em_target_dist < 52 ? 8 : 9);
        break;
    case 2:
        pl_atck_nml(pw, pw->em_target_dist < 48 ? 10 : 11);
        pw->atemi_disable = 1;
        break;
    }
}

/* the heavy kick leaves the ground: it ends on landing */
static void pl1d_nml_k03(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_land_set(pw);
    }
}

static void pl1d_sit_p00(PLW *pw)
{
    pw->routine_3++;
    PL1D_LW(pw)->air_jump = 0;
    pw->hit_flag = 0;
    switch (pw->atck_level) {
    case 0:
        pw->routine_3 = 2;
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

/* the crouching kicks; the medium with the lever forward is another, and the heavy can't be countered */
static void pl1d_sit_k00(PLW *pw)
{
    pw->routine_3++;
    PL1D_LW(pw)->air_jump = 0;
    pw->hit_flag = 0;
    switch (pw->atck_level) {
    case 0:
        pw->routine_3 = 2;
        pl_atck_nml(pw, 15);
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pl_atck_nml(pw, 38);
        } else {
            pl_atck_nml(pw, 16);
        }
        break;
    case 2:
        pl_atck_nml(pw, 17);
        pw->atemi_disable = 1;
        break;
    }
}

/* at the mark 0x77 it springs back up and away */
static void pl1d_jatck00(PLW *pw)
{
    if (pw->trans.chr01 != 1) {
        pl_rate_add(pw);
    }
    pl_char_move(pw);
    if (pw->trans.chr01 == 0x77) {
        pw->routine_3++;
        pw->dir = -1;
        pw->rate_x = 0x20000;
        pw->rate_gx = -0x600;
        pw->rate_y = 0x40000;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* the bounce drops straight down once it starts to fall */
static void pl1d_jatck01(PLW *pw)
{
    if (pw->rate_y < 0) {
        pw->rate_x = 0;
        pw->rate_gx = 0;
    }
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* the jumping attacks; the heavy kick picks one by the lever and can't be countered */
void pl1d_jatck_set(PLW *pw)
{
    if (pw->atck_level == 2 && pw->atck_kind) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        if (pw->atck_lever & KEY_DOWN) {
            pl_atck_nml(pw, 36);
        } else if (pw->atck_lever & KEY_FORWARD) {
            pl_atck_nml(pw, 35);
        } else if (pw->dir) {
            pl_atck_nml(pw, 29);
        } else {
            pl_atck_nml(pw, 23);
        }
        pw->atemi_disable = 1;
        return;
    }
    pw->routine_3 = 3;
    if (pw->dir == 0) {
        if (pw->atck_kind == 0) {
            switch (pw->atck_level) {
            case 0:
                if (pw->rate_y < 0) {
                    pl_atck_nml(pw, 18);
                } else {
                    pl_atck_nml(pw, 34);
                }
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
            if (pw->rate_y < 0) {
                pl_atck_nml(pw, 24);
            } else {
                pl_atck_nml(pw, 34);
            }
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
    COM_WORK *cw = &pw->command_work[7];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the third super combo, with two levels of the gauge stocked */
inline static int cmd_super_p2_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[11];

    if (cmd_214214p_check(pw, cw) == 1 && pw->war_level >= 2 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 11;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the second super combo, with a level stocked and no shot out */
inline static int cmd_super_k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (cmd_236236k_check(pw, cw) == 1 && pw->war_level > 0 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 &&
        super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_623k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_623k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_41236k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    if (cmd_41236k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_63214p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (cmd_63214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 6;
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
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

inline static int cmd_214k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_214k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the attack on a downed opponent: up and a kick */
inline static int cmd_down_atck_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[10];

    if ((pw->pl_sw_buff.new & KEY_UP) && (pw->pl_sw_buff.on & KEY_KICK) && d_atck_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 10;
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
        pw->pl_sp_kind = 0;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel, punch */
inline static int cmd_gc_p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_uc_ok_ck(pw) == 1) {
        pw->pl_sp_kind = 1;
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
    COM_WORK *cw = &pw->command_work[2];

    if (pw->gc_atck_flag == 1 && cmd_412k_check(pw, cw) == 1 && pl_uc_ok_ck(pw) == 1) {
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

/* the guard with both heavy buttons */
inline static int cmd_u_guard_ck(PLW *pw)
{
    if (cmd_HH_check(pw) == 1 && pl_sp_ok_ck4(pw) == 1) {
        pl_u_guard_set(pw);
        return 1;
    }
    return 0;
}

void pl1d_special_ck(PLW *pw)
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
        if (cmd_623k_ck(pw)) {
            return;
        }
        if (cmd_41236k_ck(pw)) {
            return;
        }
        if (cmd_63214p_ck(pw)) {
            return;
        }
        if (cmd_236p_ck(pw)) {
            return;
        }
        if (cmd_214k_ck(pw)) {
            return;
        }
        if (cmd_down_atck_ck(pw)) {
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
    if (cmd_u_guard_ck(pw)) {
        return;
    }
}

/* whether the computer may go on with the move it chose */
int em1d_special_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_sp_kind) {
    case 0:
    case 5:
    case 9:
        pw->pl_atck_flag = 0;
    case 4:
    case 6:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 3:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return 1;
        }
        break;
    case 7:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 8:
        if (pw->jump_flag == 0 && pw->war_level > 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 11:
        if (pw->war_level >= 2 && pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 10:
        if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
            return 1;
        }
        break;
    case 1:
    case 2:
        return 0;
    }
    return 0;
}

void em1d_special(PLW *pw)
{
    pl1d_special(pw);
}

/* inlined into em1d_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl1d_special(PLW *pw)
{
    static void (*pl1d_sp_tbl[12])(PLW *) = {
        pl1d_sp0, pl1d_sp1, pl1d_sp1, pl1d_sp3, pl1d_sp4, pl1d_sp5,
        pl1d_sp6, pl1d_sp7, pl1d_sp8, pl1d_sp9, pl1d_spa, pl1d_spb,
    };

    pl1d_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* the taunt */
static void pl1d_sp0(PLW *pw)
{
    static void (*pl1d_sp0_tbl[2])(PLW *) = { pl1d_sp00, pl_suki_move };

    pl1d_sp0_tbl[pw->routine_3](pw);
}

static void pl1d_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 0);
}

/* the guard cancels, punch and kick */
static void pl1d_sp1(PLW *pw)
{
    static void (*pl1d_sp1_tbl[2])(PLW *) = { pl1d_sp10, pl1d_sp11 };

    pl1d_sp1_tbl[pw->routine_3](pw);
}

static void pl1d_sp10(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    if (pw->pl_sp_kind == 1) {
        pl_char_set(pw, 2, 3);
    } else {
        pl_char_set(pw, 2, 4);
    }
}

static void pl1d_sp11(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        pl_at_mv_x(pw);
    }
}

/* the shot */
static void pl1d_sp3(PLW *pw)
{
    static void (*pl1d_sp3_tbl[3])(PLW *) = { pl1d_sp30, pl1d_sp31, pl_suki_move };

    pl1d_sp3_tbl[pw->routine_3](pw);
}

static void pl1d_sp30(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 5);
}

/* it throws at the mark */
static void pl1d_sp31(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl1d_set(pw, 0);
        pw->pl_shl_cnt++;
    }
}

/* the 214K: a leap forward that drops into a dive, longer and slower to recover with the strength */
static void pl1d_sp4(PLW *pw)
{
    static void (*pl1d_sp4_tbl[5])(PLW *) = { pl1d_sp40, pl1d_sp41, pl1d_sp42, pl1d_sp43, pl_suki_move };

    pl1d_sp4_tbl[pw->routine_3](pw);
}

static void pl1d_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    pw->jump_flag = 1;
    ef_jmp_set(pw);
    pw->rate_y = 0x40000;
    pw->rate_gx = 0;
    pw->rate_gy = -0x6000;
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x28000;
        pw->timer0 = 0;
        break;
    case 1:
        pw->rate_x = 0x32000;
        pw->timer0 = 1;
        break;
    case 2:
        pw->rate_x = 0x3C000;
        pw->timer0 = 2;
        break;
    }
    rate_x_dir(pw);
    super_add(pw, 4);
    pl_char_set(pw, 2, 8);
}

/* rising; at the top it turns into the dive */
static void pl1d_sp41(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y <= 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 9);
    } else {
        pl_char_move(pw);
    }
}

/* the dive runs its animation timer0 more times */
static void pl1d_sp42(PLW *pw)
{
    if (pw->trans.seq_type < 0 && --pw->timer0 < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 12);
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

static void pl1d_sp43(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 17);
    } else {
        pl_char_move(pw);
    }
}

/* the 623K: it vanishes and reappears by the opponent, then falls on them */
static void pl1d_sp5(PLW *pw)
{
    static void (*pl1d_sp5_tbl[4])(PLW *) = { pl1d_sp50, pl1d_sp51, pl1d_sp52, pl1d_sp53 };

    pl1d_sp5_tbl[pw->routine_3](pw);
}

static void pl1d_sp50(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 13);
}

/* once the vanishing ends it stays hidden 12 frames */
static void pl1d_sp51(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->timer0 = 12;
        pw->in_screen = 0;
    }
}

/* by the strength it reappears on one side of the opponent, above them, or on their other side and higher */
static void pl1d_sp52(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->in_screen = 1;
        switch (pw->atck_level) {
        case 0:
            if (pw->chr_dir) {
                pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h + 48;
            } else {
                pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h - 48;
            }
            pw->disp_pos.yy.w.h = pw->land_pos;
            break;
        case 1:
            pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
            pw->disp_pos.yy.w.h = pw->land_pos + 128;
            break;
        case 2:
            if (pw->chr_dir) {
                pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h - 64;
            } else {
                pw->disp_pos.xx.w.h = em->disp_pos.xx.w.h + 64;
            }
            pw->disp_pos.yy.w.h = pw->land_pos + 192;
            break;
        }
        pw->jump_flag = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 2, 14);
    }
}

static void pl1d_sp53(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = -0x5000;
        pl_to_ochi(pw);
        pw->ori_cancel_disable = 0;
        pw->routine_3 = 1;
    }
}

/* the 63214P: a rush forward, faster with the strength */
static void pl1d_sp6(PLW *pw)
{
    static void (*pl1d_sp6_tbl[2])(PLW *) = { pl1d_sp60, pl1d_sp61 };

    pl1d_sp6_tbl[pw->routine_3](pw);
}

static void pl1d_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x30000;
        break;
    case 1:
        pw->rate_x = 0x50000;
        break;
    case 2:
        pw->rate_x = 0x70000;
        break;
    }
    pw->rate_gx = 0x8000;
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 15);
}

/* it moves only while the animation marks it */
static void pl1d_sp61(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pl_rate_add_x(pw);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the first super combo: eight shots go out around it */
static void pl1d_sp7(PLW *pw)
{
    static void (*pl1d_sp7_tbl[4])(PLW *) = { pl1d_sp70, pl1d_sp71, pl1d_sp72, pl1d_sp73 };

    pw->routine_2 = 8;
    pl1d_sp7_tbl[pw->routine_3](pw);
}

/* each shot waits 8 frames longer than the one before, a step of 4 further round */
static void pl1d_sp70(PLW *pw)
{
    signed int i;
    HITW *wp;

    pw->routine_3++;
    for (i = 0; i < 8; i++) {
        wp = pshl1d_set(pw, 1);
        wp->timer0 = i * 8 + 10;
        wp->dir = i * 4;
        pw->pl_shl_cnt++;
    }
    combo_calc(pw);
    pl_char_set(pw, 2, 18);
}

/* at the mark the super flash */
static void pl1d_sp71(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, -7, 97);
    }
    pl_char_move(pw);
}

/* when it ends it holds the pose up to 128 frames */
static void pl1d_sp72(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
        pw->timer1 = 8;
        pw->timer0 = 128;
        CpSnd_pl_vo_Req(pw, 60);
    }
}

static void pl1d_sp73(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 < 0 || pw->timer1 == 0) {
        pl_to_normal(pw);
    }
}

/* the second super combo: one large shot, held until it is gone */
static void pl1d_sp8(PLW *pw)
{
    static void (*pl1d_sp8_tbl[6])(PLW *) = { pl1d_sp80, pl1d_sp81, pl1d_sp82, pl1d_sp83, pl1d_sp84, pl_suki_move };

    pw->routine_2 = 8;
    pl1d_sp8_tbl[pw->routine_3](pw);
}

static void pl1d_sp80(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 20);
}

/* at the mark the super flash */
static void pl1d_sp81(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, 7, 97);
    }
    pl_char_move(pw);
}

static void pl1d_sp82(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
    }
}

static void pl1d_sp83(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl1d_set(pw, 2);
        pw->pl_shl_cnt++;
    }
}

/* the shot keeps itself in work_address while it lasts */
static void pl1d_sp84(PLW *pw)
{
    pl_char_move(pw);
    if (pw->work_address == 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 21);
    }
}

/* the 41236K: a slide, or a jump forward with the medium and heavy, that a punch turns into an attack */
static void pl1d_sp9(PLW *pw)
{
    static void (*pl1d_sp9_tbl[3])(PLW *) = { pl1d_sp90, pl1d_sp91, pl1d_sp92 };

    pl1d_sp9_tbl[pw->routine_3](pw);
}

static void pl1d_sp90(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pw->rate_x = 0x50000;
    pw->rate_gx = 0;
    rate_x_dir(pw);
    pw->timer0 = 46;
    if (pw->atck_level == 0) {
        pl_char_set(pw, 2, 22);
    } else {
        pw->jump_flag = 1;
        pl_char_set(pw, 0, 19);
        if (pw->atck_level == 1) {
            pw->rate_y = 0x3A800;
            pw->rate_gy = -0x2800;
        } else {
            pw->rate_y = 0x8A000;
            pw->rate_gy = -0x6000;
        }
    }
    pls1d_set(pw, 0);
}

/* a punch picks the attack; the computer attacks at random once near */
static void pl1d_sp91(PLW *pw)
{
    unsigned short shotkeep;

    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->atck_level) {
        pl_rate_add_y(pw);
    }
    if (--pw->timer0 <= 0) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_to_normal(pw);
    } else if (pw->pl_enemy_flag == 0) {
        shotkeep = pw->pl_sp_buff.on & KEY_PUNCH;
        if (shotkeep) {
            pw->routine_3++;
            pw->pl_atck_flag = 1;
            super_add(pw, 4);
            if (pw->jump_flag == 0) {
                pw->timer0 = 16;
                pw->rate_gx = -(pw->rate_x / 32);
                if (shotkeep & KEY_LP) {
                    pl_char_set(pw, 2, 23);
                } else if (shotkeep & KEY_MP) {
                    pl_char_set(pw, 2, 24);
                } else {
                    pl_char_set(pw, 2, 25);
                }
            } else if (shotkeep & KEY_LP) {
                pl_char_set(pw, 2, 26);
            } else if (shotkeep & KEY_MP) {
                pl_char_set(pw, 2, 27);
            } else {
                pl_char_set(pw, 2, 28);
            }
        }
    } else if (pw->em_target_dist < 96) {
        pw->pl_atck_flag = 1;
        super_add(pw, 4);
        pw->routine_3++;
        if (pw->jump_flag == 0) {
            pw->timer0 = 16;
            pw->rate_gx = -(pw->rate_x / 32);
            pl_char_set(pw, 2, Rnd() % 3 + 23);
        } else {
            pl_char_set(pw, 2, Rnd() % 3 + 26);
        }
    }
}

/* the slide's attack stops when it slows to a halt; the jump's lands when its time is up */
static void pl1d_sp92(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->atck_level) {
        pl_rate_add_y(pw);
    }
    if (pw->atck_level == 0) {
        if (pw->rate_gx && pw->rate_x == 0) {
            pw->rate_gx = 0;
        }
        if (pw->trans.seq_type < 0) {
            pl_to_normal(pw);
        }
    } else if (--pw->timer0 <= 0) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    }
}

/* the attack on a downed opponent: a leap that comes down throwing three shots */
static void pl1d_spa(PLW *pw)
{
    static void (*pl1d_spa_tbl[4])(PLW *) = { pl1d_spa0, pl1d_spa1, pl1d_spa2, pl_suki_move };

    pl1d_spa_tbl[pw->routine_3](pw);
}

static void pl1d_spa0(PLW *pw)
{
    pw->vs_player->d_atck_ok = 1;
    pw->oiuchi_flag = 1;
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0x75000;
    pw->rate_gy = -0x5000;
    super_add(pw, 4);
    pl_char_set(pw, 2, 29);
}

/* it leaves the ground when the mark clears */
static void pl1d_spa1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
    }
}

static void pl1d_spa2(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 17);
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pshl1d_set(pw, 3);
        pw->pl_shl_cnt++;
        pshl1d_set(pw, 4);
        pw->pl_shl_cnt++;
        pshl1d_set(pw, 5);
        pw->pl_shl_cnt++;
    }
}

/* the third super combo: a rush that, if it connects, leaps back and finishes from there */
static void pl1d_spb(PLW *pw)
{
    static void (*pl1d_spb_tbl[11])(PLW *) = {
        pl1d_spb0, pl1d_spb1, pl1d_spb2, pl1d_spb3, pl1d_spb4, pl1d_spb5,
        pl1d_spb6, pl1d_spb7, pl1d_spb8, pl1d_spb9, pl1d_spba,
    };

    pw->routine_2 = 8;
    pl1d_spb_tbl[pw->routine_3](pw);
}

static void pl1d_spb0(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 30);
}

/* at the mark the super flash */
static void pl1d_spb1(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef2(pw, -35, 49);
    }
    pl_char_move(pw);
}

/* after the flash it rushes; rate_gy keeps the slowdown until the rush is checked */
static void pl1d_spb2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
        pw->rate_x = 0x70000;
        pw->rate_gx = -0x7000;
        rate_x_dir(pw);
        pw->rate_gy = pw->rate_gx;
        pw->rate_gx = 0;
        pw->timer0 = 46;
    }
}

/* the rush goes at full speed until it is close or its time is up, then attacks and slows */
static void pl1d_spb3(PLW *pw)
{
    signed int checker = 0;

    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->em_target_dist < 64) {
        checker++;
    } else if (--pw->timer0 <= 0) {
        checker++;
    }
    if (checker) {
        pw->routine_3++;
        pl_char_set(pw, 2, 31);
        pw->rate_gx = pw->rate_gy;
    }
}

/* a hit that does damage carries on, invulnerable, into the rest */
static void pl1d_spb4(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->hit_flag == 1 && em->damage_new < 0) {
        pw->routine_3++;
        pw->muteki_flag = 1;
    }
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

static void pl1d_spb5(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        pl_char_set(pw, 2, 32);
    }
}

/* when the mark clears it leaps back */
static void pl1d_spb6(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        ef_jmp_set(pw);
        pw->rate_x = -0x28000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
        pw->rate_y = 0x3A800;
        pw->rate_gy = -0x2800;
    }
}

static void pl1d_spb7(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 33);
    }
}

static void pl1d_spb8(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->trans.chr01 = 0;
    }
}

/* at the next mark it hands back to the common player routines */
static void pl1d_spb9(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->routine_0 = 1;
        pw->routine_1 = 4;
        pw->routine_2 = 0;
        pw->routine_3 = 4;
    }
}

static void pl1d_spba(PLW *pw)
{
    pl_char_move(pw);
}

void pl1d_nage(PLW *pw)
{
    static void (*pl1d_nage_tbl[3])(PLW *) = { pl1d_nage0, pl1d_nage1, pl1d_nage2 };

    if (pw->atck_status == 0) {
        pl1d_nage_tbl[pw->routine_3](pw);
        pl_at_mv_x(pw);
        if (pw->trans.pl_free) {
            catch_hosei1(pw);
        } else {
            catch_hosei0(pw);
        }
    }
}

/* the throw: one kind holding the lever, another not */
static void pl1d_nage0(PLW *pw)
{
    pw->routine_3++;
    if (pw->nage_status == 1) {
        pl_char_set(pw, 2, 2);
    } else {
        pl_char_set(pw, 2, 1);
    }
}

/* at the mark it lets go: the first throws over and turns round invulnerable, the other slams down */
static void pl1d_nage1(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pw->nage_status == 1) {
            pw->chr_dir ^= 1;
            catch_out(pw, 17);
            pw->muteki_flag = 1;
        } else {
            catch_out(pw, 16);
            pl_land_sd(pw);
            ef_gr_hit_set(em, 0, 0);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl1d_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        pw->muteki_flag = 0;
        pw->hs_timer = 0;
    } else {
        pl_char_move(pw);
    }
}
