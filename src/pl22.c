/* Ingrid: win pose, entrance, normal and jumping attacks, special moves and super combos, throws. Each move is a
   run of steps picked by routine_3 from a table. */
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
#include "pl22.h"
#include "pshl22.h"
#include "pls22.h"
#include "efct22.h"
#include "camera.h"
#include "sound.h"

static void pl22_win0(PLW *pw);
static void pl22_win1(PLW *pw);
static void pl22_win2(PLW *pw);
static void pl22_win3(PLW *pw);
static void pl22_appear0(PLW *pw);
static void pl22_appear1(PLW *pw);
static void pl22_appear2(PLW *pw);
static void pl22_appear3(PLW *pw);
static void pl22_nml_p00(PLW *pw);
static void pl22_nml_p02(PLW *pw);
static void pl22_nml_k00(PLW *pw);
static void pl22_nml_k02(PLW *pw);
static void pl22_nml_k03(PLW *pw);
static void pl22_sit_p00(PLW *pw);
static void pl22_sit_k00(PLW *pw);
static void pl22_sit_k02(PLW *pw);
static void pl22_sit_k03(PLW *pw);
static void pl22_jatck00(PLW *pw);
static int cmd_jp_senpu_ck(PLW *pw);
static void pl22_sp0(PLW *pw);
static void pl22_sp00(PLW *pw);
static void pl22_sp01(PLW *pw);
static void pl22_sp1(PLW *pw);
static void pl22_sp10(PLW *pw);
static void pl22_sp11(PLW *pw);
static void pl22_sp12(PLW *pw);
static void pl22_sp2(PLW *pw);
static void pl22_sp20(PLW *pw);
static void pl22_sp21(PLW *pw);
static void pl22_sp22(PLW *pw);
static void pl22_sp23(PLW *pw);
static void pl22_sp4(PLW *pw);
static void pl22_sp40(PLW *pw);
static void pl22_sp41(PLW *pw);
static void pl22_sp42(PLW *pw);
static void pl22_sp43(PLW *pw);
static void pl22_sp44(PLW *pw);
static void pl22_sp5(PLW *pw);
static void pl22_sp50(PLW *pw);
static void pl22_sp51(PLW *pw);
static void pl22_sp6(PLW *pw);
static void pl22_sp60(PLW *pw);
static void pl22_sp61(PLW *pw);
static void pl22_sp62(PLW *pw);
static void pl22_sp63(PLW *pw);
static void pl22_sp7(PLW *pw);
static void pl22_sp70(PLW *pw);
static void pl22_sp71(PLW *pw);
static void pl22_sp72(PLW *pw);
static void pl22_sp73(PLW *pw);
static void pl22_sp8(PLW *pw);
static void pl22_sp80(PLW *pw);
static void pl22_sp81(PLW *pw);
static void pl22_sp82(PLW *pw);
static void pl22_sp83(PLW *pw);
static void pl22_sp84(PLW *pw);
static void pl22_sp85(PLW *pw);
static void pl22_sp86(PLW *pw);
static void pl22_sp9(PLW *pw);
static void pl22_sp90(PLW *pw);
static void pl22_sp91(PLW *pw);
static void pl22_sp92(PLW *pw);
static void pl22_sp93(PLW *pw);
static void pl22_sp94(PLW *pw);
static void pl22_sp95(PLW *pw);
static void pl22_sp96(PLW *pw);
static void pl22_sp97(PLW *pw);
static void pl22_sp98(PLW *pw);
static void pl22_sp99(PLW *pw);
static void pl22_sp9a(PLW *pw);
static void pl22_spa(PLW *pw);
static void pl22_spa0(PLW *pw);
static void pl22_spa1(PLW *pw);
static void pl22_spa2(PLW *pw);
static void pl22_nage0(PLW *pw);
static void pl22_nage1(PLW *pw);
static void pl22_nage2(PLW *pw);
static void pl22_hiza0(PLW *pw);
static void pl22_hiza1(PLW *pw);
static void pl22_hiza2(PLW *pw);

void pl22_init(PLW *pw)
{
    PL22_LW(pw)->flash_timer = 0;
    PL22_LW(pw)->em_flash_timer = 0;
    efct22_set(pw);
}

/* The win pose */

void pl22_win(PLW *pw)
{
    static void (*pl22_win_tbl[4])(PLW *) = { pl22_win0, pl22_win1, pl22_win2, pl22_win3 };

    pl22_win_tbl[pw->routine_3](pw);
}

static void pl22_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl22_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

/* each pose with its voice and how long it holds */
static void pl22_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };
    int chr_no;

    pw->routine_3++;
    chr_no = win_chr_tbl[pw->win_pause_no];
    switch (chr_no) {
    case 0:
        pw->timer0 = 36;
        CpSnd_pl_vo_Req(pw, 17);
        break;
    case 1:
        pw->timer0 = 228;
        CpSnd_pl_vo_Req(pw, 18);
        break;
    case 2:
        pw->timer0 = 126;
        CpSnd_pl_vo_Req(pw, 37);
        break;
    case 3:
        pw->timer0 = 96;
        CpSnd_pl_vo_Req(pw, 38);
        break;
    case 4:
        pw->timer0 = 114;
        CpSnd_pl_vo_Req(pw, 19);
        break;
    case 5:
        pw->timer0 = 90;
        CpSnd_pl_vo_Req(pw, 36);
        break;
    }
    pl_char_set(pw, 0, chr_no + 44);
}

static void pl22_win3(PLW *pw)
{
    if (pw->timer0) {
        pw->timer0--;
    } else {
        score_wait_set(pw);
    }
    pl_char_move(pw);
}

/* The entrance */

void pl22_appear(PLW *pw)
{
    static void (*pl22_appear_tbl[4])(PLW *) = { pl22_appear0, pl22_appear1, pl22_appear2, pl22_appear3 };

    pl22_appear_tbl[pw->routine_3](pw);
}

static void pl22_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->routine_3++;
    pl_char_set(pw, 0, 36);
}

/* One of two voices, at random or by the button a player holds; timer0 is how long its frame holds. */
static void pl22_appear1(PLW *pw)
{
    short rnd_no;

    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
        return;
    }
    pw->routine_3++;
    rnd_no = Rnd() % 6;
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
        CpSnd_pl_vo_Req(pw, 34);
        pw->timer0 = 60;
        break;
    case 1:
    case 3:
    case 5:
        CpSnd_pl_vo_Req(pw, 35);
        pw->timer0 = 78;
        break;
    }
}

/* It holds the frame that sets chr01 until timer0 runs out. */
static void pl22_appear2(PLW *pw)
{
    pw->timer0--;
    if (pw->trans.chr01) {
        if (pw->timer0 < 0) {
            pw->routine_3++;
            pw->trans.chr_cnt = 1;
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl22_appear3(PLW *pw)
{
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

void pl22_atck(PLW *pw)
{
    static void (*pl22_np_tbl[3])(PLW *) = { pl22_nml_p00, pl_atck_move, pl22_nml_p02 };
    static void (*pl22_nk_tbl[4])(PLW *) = { pl22_nml_k00, pl_atck_move, pl22_nml_k02, pl22_nml_k03 };
    static void (*pl22_sp_tbl[2])(PLW *) = { pl22_sit_p00, pl_atck_move };
    static void (*pl22_sk_tbl[4])(PLW *) = { pl22_sit_k00, pl_atck_move, pl22_sit_k02, pl22_sit_k03 };
    static void (*pl22_jatck_tbl[1])(PLW *) = { pl22_jatck00 };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl22_np_tbl[pw->routine_3](pw);
        } else {
            pl22_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl22_sp_tbl[pw->routine_3](pw);
        } else {
            pl22_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl22_jatck_tbl[pw->routine_3](pw);
    }
}

/* the standing punches: near or far by the distance to the opponent; the medium one with the lever forward is
   a different punch, and the heavy ones can chain into a heavy punch follow-up */
static void pl22_nml_p00(PLW *pw)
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
        if ((Rnd() & 3) == 0) {
            CpSnd_pl_vo_Req(pw, 10);
        }
        pl_atck_nml(pw, chr_no);
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pl_atck_nml(pw, 32);
            pw->atemi_disable = 1;
            break;
        }
        if (pw->em_target_dist < 44) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        pl_atck_nml(pw, chr_no);
        if ((Rnd() & 1) == 0) {
            CpSnd_pl_vo_Req(pw, 27);
        }
        break;
    case 2:
        pw->routine_3 = 2;
        if (pw->em_target_dist < 58) {
            chr_no = 4;
            if ((Rnd() & 1) == 0) {
                CpSnd_pl_vo_Req(pw, 27);
            }
        } else {
            chr_no = 5;
            if ((Rnd() & 1) == 0) {
                CpSnd_pl_vo_Req(pw, 9);
            }
        }
        pl_atck_nml(pw, chr_no);
        pw->atemi_disable = 1;
        break;
    }
}

/* the heavy punch: once chr01 is set a heavy punch chains into its follow-up */
static void pl22_nml_p02(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->pl_enemy_flag == 0 && pw->trans.chr01) {
        if (pw->chain_sw_buff) {
            lev = pw->chain_sw_buff;
            pw->chain_sw_buff = 0;
        } else {
            lev = pw->pl_sw_buff.on;
        }
        if (lev & KEY_HP) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pl_char_set(pw, 3, 30);
        }
    }
}

/* the standing kicks: near or far by the distance to the opponent; the medium one with the lever forward is
   a jumping kick */
static void pl22_nml_k00(PLW *pw)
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
        if ((Rnd() & 3) == 0) {
            CpSnd_pl_vo_Req(pw, 24);
        }
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            pw->rate_x = 0x36000;
            pw->rate_y = 0x40000;
            pw->rate_gx = 0;
            pw->rate_gy = -0x6000;
            ef_jmp_set(pw);
            rate_x_dir(pw);
            chr_no = 30;
        } else if (pw->em_target_dist < 48) {
            chr_no = 8;
            if ((Rnd() & 1) == 0) {
                CpSnd_pl_vo_Req(pw, 27);
            }
        } else {
            chr_no = 9;
            if ((Rnd() & 1) == 0) {
                CpSnd_pl_vo_Req(pw, 10);
            }
        }
        pl_atck_nml(pw, chr_no);
        break;
    case 2:
        if (pw->em_target_dist < 56) {
            chr_no = 10;
        } else {
            chr_no = 11;
        }
        pl_atck_nml(pw, chr_no);
        if ((Rnd() & 1) == 0) {
            CpSnd_pl_vo_Req(pw, 9);
        }
        break;
    }
}

/* the jumping kick takes off once chr01 has cleared */
static void pl22_nml_k02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sub(pw);
    }
}

static void pl22_nml_k03(PLW *pw)
{
    pl_jump_sub(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 1;
        land_pos_set(pw);
        pw->jump_flag = 0;
        ef_gr_set(pw, 0, 0);
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 3, 31);
    }
}

static void pl22_sit_p00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 12);
        if ((Rnd() & 3) == 0) {
            CpSnd_pl_vo_Req(pw, 10);
        }
        break;
    case 1:
        pl_atck_nml(pw, 13);
        if ((Rnd() & 1) == 0) {
            CpSnd_pl_vo_Req(pw, 24);
        }
        break;
    case 2:
        pl_atck_nml(pw, 14);
        pw->atemi_disable = 1;
        if ((Rnd() & 1) == 0) {
            CpSnd_pl_vo_Req(pw, 9);
        }
        break;
    }
}

/* the crouching kicks; the medium one with the lever forward slides */
static void pl22_sit_k00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 15);
        if ((Rnd() & 1) == 0) {
            CpSnd_pl_vo_Req(pw, 24);
        }
        break;
    case 1:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            pl_atck_nml(pw, 33);
        } else {
            pl_atck_nml(pw, 16);
            if ((Rnd() & 1) == 0) {
                CpSnd_pl_vo_Req(pw, 10);
            }
        }
        break;
    case 2:
        pl_atck_nml(pw, 17);
        if ((Rnd() & 1) == 0) {
            CpSnd_pl_vo_Req(pw, 26);
        }
        break;
    }
}

/* the slide starts once chr01 is set */
static void pl22_sit_k02(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = 0xD0000;
        pw->rate_gx = -0xD000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl22_sit_k03(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->routine_3 = 1;
        pw->rate_gx = 0;
    }
    pl_char_move(pw);
}

static void pl22_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* The jumping attacks: straight up (dir 0) or forward and back */
void pl22_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->dir == 0) {
        if (pw->atck_kind == 0) {
            switch (pw->atck_level) {
            case 0:
                pl_atck_nml(pw, 18);
                if ((Rnd() & 3) == 0) {
                    CpSnd_pl_vo_Req(pw, 10);
                }
                break;
            case 1:
                pl_atck_nml(pw, 19);
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 8);
                }
                break;
            case 2:
                pl_atck_nml(pw, 20);
                pw->atemi_disable = 1;
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 9);
                }
                break;
            }
        } else {
            switch (pw->atck_level) {
            case 0:
                pl_atck_nml(pw, 21);
                if ((Rnd() & 3) == 0) {
                    CpSnd_pl_vo_Req(pw, 24);
                }
                break;
            case 1:
                pl_atck_nml(pw, 22);
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 10);
                }
                break;
            case 2:
                pl_atck_nml(pw, 23);
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 27);
                }
                break;
            }
        }
    } else {
        if (pw->atck_kind == 0) {
            switch (pw->atck_level) {
            case 0:
                pl_atck_nml(pw, 24);
                if ((Rnd() & 3) == 0) {
                    CpSnd_pl_vo_Req(pw, 8);
                }
                break;
            case 1:
                pl_atck_nml(pw, 25);
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 10);
                }
                break;
            case 2:
                pl_atck_nml(pw, 26);
                pw->atemi_disable = 1;
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 9);
                }
                break;
            }
        } else {
            switch (pw->atck_level) {
            case 0:
                pl_atck_nml(pw, 27);
                if ((Rnd() & 3) == 0) {
                    CpSnd_pl_vo_Req(pw, 24);
                }
                break;
            case 1:
                pl_atck_nml(pw, 28);
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 10);
                }
                break;
            case 2:
                pl_atck_nml(pw, 29);
                if ((Rnd() & 1) == 0) {
                    CpSnd_pl_vo_Req(pw, 27);
                }
                break;
            }
        }
    }
}

/* The command checks. Each move's command is checked in command_work[its pl_sp_kind]. */

/* super combo 6: the type 1 shot, one at a time */
static inline int cmd_236236p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 8: needs 140 of the gauge */
static inline int cmd_214214k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (cmd_214214k_check(pw, cw) == 1 && pw->sp_gauge >= 140 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 8;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* super combo 9: the grab of the type 2 shot, one at a time and with 210 of the gauge */
static inline int cmd_214214p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    if (cmd_214214p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pw->sp_gauge >= 210 && super_ck(pw) == 1 &&
        super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 0: the type 0 shot, one at a time */
static inline int cmd_236p_ck(PLW *pw)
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

/* special move 4 */
static inline int cmd_236k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_236k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 2 */
static inline int cmd_214p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 2;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pw->atck_kind = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 10 */
static inline int cmd_623k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[10];

    if (cmd_623k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 10;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* special move 1, the taunt */
static inline int cmd_taunt_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* With loca_flag set, super combo 9 and special move 10 are left out. */
void pl22_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (Sys->loca_flag) {
            if (cmd_236236p_ck(pw)) {
                return;
            }
            if (cmd_214214k_ck(pw)) {
                return;
            }
            if (cmd_236p_ck(pw)) {
                return;
            }
            if (cmd_236k_ck(pw)) {
                return;
            }
            if (cmd_214p_ck(pw)) {
                return;
            }
            if (cmd_jp_senpu_ck(pw)) {
                return;
            }
        } else {
            if (cmd_214214p_ck(pw)) {
                return;
            }
            if (cmd_236236p_ck(pw)) {
                return;
            }
            if (cmd_214214k_ck(pw)) {
                return;
            }
            if (cmd_623k_ck(pw)) {
                return;
            }
            if (cmd_236p_ck(pw)) {
                return;
            }
            if (cmd_236k_ck(pw)) {
                return;
            }
            if (cmd_214p_ck(pw)) {
                return;
            }
            if (cmd_jp_senpu_ck(pw)) {
                return;
            }
        }
    }
    if (cmd_taunt_ck(pw)) {
        return;
    }
}

int em22_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 1:
    case 2:
    case 3:
        pw->pl_atck_flag = 0;
    case 4:
    case 10:
        return 1;
    case 5:
    case 7:
        if (pw->jump_flag && pw->land_pos + 64 <= pw->disp_pos.yy.w.h) {
            pw->pl_sp_kind = 7;
            return 1;
        }
        break;
    case 6:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 9:
        if (pw->pl_shl_cnt == 0) {
            if (Sys->loca_flag) {
                return 0;
            }
            if (pw->jump_flag == 0 && em_super_ck(pw) == 1 && pw->sp_gauge >= 210) {
                return 1;
            }
        }
        break;
    case 8:
        if (pw->jump_flag == 0 && em_super_ck(pw) == 1 && pw->sp_gauge >= 140) {
            return 1;
        }
        break;
    case 0:
        if (pw->jump_flag == 0 && pw->pl_shl_cnt == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* special move 3 on the ground or 7 in the air, the latter only high enough */
static int cmd_jp_senpu_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (cmd_214k_check(pw, cw) == 1) {
        if (pw->jump_flag) {
            if (pw->land_pos + 64 <= pw->disp_pos.yy.w.h && pl_sp_ok_ck2(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 7;
                pw->pl_atck_flag = 1;
                pl_sp_kick(pw, cw);
                return 1;
            }
        } else if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 3;
            pw->chr_dir = pw->pl_chr_dir;
            pw->pl_atck_flag = 0;
            pw->atck_kind = 1;
            pl_sp_kick(pw, cw);
            return 1;
        }
    }
    return 0;
}

void em22_special(PLW *pw)
{
    pl22_special(pw);
}

/* inlined into em22_special, and kept whole for the move table */
#pragma auto_inline on
void pl22_special(PLW *pw)
{
    static void (*pl22_sp_tbl[11])(PLW *) = {
        pl22_sp0, pl22_sp1, pl22_sp2, pl22_sp2, pl22_sp4, pl22_sp5, pl22_sp6, pl22_sp7, pl22_sp8, pl22_sp9, pl22_spa,
    };

    pl22_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* The special moves and super combos */

/* every 6 frames, a flash on the opponent */
static inline void pl22_em_flash(PLW *pw)
{
    if (--PL22_LW(pw)->em_flash_timer <= 0) {
        PL22_LW(pw)->em_flash_timer = 6;
        pls22_set(pw, 1);
    }
}

/* every 9 frames, a flash on the fighter */
static inline void pl22_flash(PLW *pw)
{
    if (--PL22_LW(pw)->flash_timer <= 0) {
        PL22_LW(pw)->flash_timer = 9;
        pls22_set(pw, 0);
    }
}

/* special move 0: the type 0 shot */
static void pl22_sp0(PLW *pw)
{
    static void (*pl22_sp0_tbl[3])(PLW *) = { pl22_sp00, pl22_sp01, pl_suki_move };

    pl22_sp0_tbl[pw->routine_3](pw);
}

static void pl22_sp00(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 4);
}

static void pl22_sp01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl22_set(pw, 0);
        pw->pl_shl_cnt++;
    }
}

/* special move 1, the taunt */
static void pl22_sp1(PLW *pw)
{
    static void (*pl22_sp1_tbl[4])(PLW *) = { pl22_sp10, pl22_sp11, pl22_sp12, pl_suki_move };

    pl22_sp1_tbl[pw->routine_3](pw);
}

static void pl22_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 3);
}

/* At chr01, one of two voices, at random or by the button a player holds. */
static void pl22_sp11(PLW *pw)
{
    short rnd_no;

    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        return;
    }
    pw->trans.chr01 = 0;
    pw->routine_3++;
    rnd_no = Rnd() % 6;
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
        pw->timer0 = 36;
        CpSnd_pl_vo_Req(pw, 16);
        break;
    case 1:
    case 3:
    case 5:
        pw->timer0 = 36;
        CpSnd_pl_vo_Req(pw, 17);
        break;
    }
}

/* It holds the frame that sets chr01 until timer0 runs out. */
static void pl22_sp12(PLW *pw)
{
    if (pw->trans.chr01) {
        if (--pw->timer0 < 0) {
            pw->routine_3++;
            pw->trans.chr_cnt = 1;
        }
    } else {
        pl_char_move(pw);
    }
}

/* special moves 2 standing and 3 crouching: a catch; pl22_atemi_set throws from it when an attack comes in */
static void pl22_sp2(PLW *pw)
{
    static void (*pl22_sp2_tbl[4])(PLW *) = { pl22_sp20, pl22_sp21, pl22_sp22, pl22_sp23 };

    pl22_sp2_tbl[pw->routine_3](pw);
}

static void pl22_sp20(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    if (pw->pl_sp_kind == 2) {
        pw->pl_stand_flag = 0;
        pl_char_set(pw, 2, 8);
    } else {
        pw->pl_stand_flag = 1;
        pl_char_set(pw, 2, 9);
    }
}

static void pl22_sp21(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->pl_sp_kind == 2) {
            pl_to_normal(pw);
        } else {
            pl_to_sit(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

/* the opponent is lifted while chr00 is set, and let go at chr01 */
static void pl22_sp22(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl22_em_flash(pw);
    if (pw->trans.chr00) {
        em->disp_pos.yy.w.h += 8;
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        ok_catch(pw);
        catch_out(pw, 38);
    }
}

static void pl22_sp23(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl22_em_flash(pw);
    if (pw->trans.seq_type < 0) {
        em->tobi_dm_cnt = 0;
        pl_to_normal(pw);
    }
}

/* An attack has come into the catch of special move 2 or 3: both fighters stop for a moment and the throw
   starts. */
void pl22_atemi_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_special_set(pw);
    pw->routine_3 = 2;
    pw->pl_atck_flag = 1;
    pw->hs_timer2 = 8;
    em->hs_timer2 = 48;
    super_add(pw, 4);
    pl_guard_sd(em);
    pl_catch_sd(pw);
    if (pw->pl_sp_kind == 2) {
        pl_char_set(pw, 2, 10);
    } else {
        pl_char_set(pw, 2, 11);
    }
}

/* special move 4: a leap forward, a bounce off the ground and a second, lower leap */
static void pl22_sp4(PLW *pw)
{
    static void (*pl22_sp4_tbl[6])(PLW *) = { pl22_sp40, pl22_sp41, pl22_sp42, pl22_sp43, pl22_sp44, pl_suki_move };

    pl22_sp4_tbl[pw->routine_3](pw);
}

static void pl22_sp40(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    switch (pw->atck_level) {
    case 0:
    case 1:
    case 2:
        pw->rate_x = 0x50000;
        pw->rate_y = 0x40000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x6000;
        break;
    }
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 12);
}

static void pl22_sp41(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
}

/* the bounce: by strength, how high the second leap goes */
static void pl22_sp42(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        switch (pw->atck_level) {
        case 0:
            pw->rate_y = 0x30000;
            break;
        case 1:
            pw->rate_y = 0x38000;
            break;
        case 2:
            pw->rate_y = 0x40000;
            break;
        }
        pw->rate_x = 0x18000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x2000;
        rate_x_dir(pw);
        pl_char_set(pw, 2, pw->atck_level + 15);
    }
}

static void pl22_sp43(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
}

static void pl22_sp44(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    pl22_flash(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 18);
    }
}

/* special move 5: a dive straight down to the ground */
static void pl22_sp5(PLW *pw)
{
    static void (*pl22_sp5_tbl[3])(PLW *) = { pl22_sp50, pl22_sp51, pl_suki_move };

    pl22_sp5_tbl[pw->routine_3](pw);
}

static void pl22_sp50(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    switch (pw->atck_level) {
    case 0:
        pw->rate_y = -0x30000;
        break;
    case 1:
        pw->rate_y = -0x30000;
        break;
    case 2:
        pw->rate_y = -0x30000;
        break;
    }
    pl_char_set(pw, 2, pw->atck_level + 21);
}

/* it falls once chr01 has cleared */
static void pl22_sp51(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add_y(pw);
        pl22_flash(pw);
        if (land_pos_ck(pw) == 1) {
            pw->routine_3++;
            pw->jump_flag = 0;
            land_pos_set(pw);
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
            pl_char_set(pw, 2, pw->atck_level + 24);
        }
    }
}

/* super combo 6: the type 1 shot. The computer picks its strength by the distance to the opponent. */
static void pl22_sp6(PLW *pw)
{
    static void (*pl22_sp6_tbl[4])(PLW *) = { pl22_sp60, pl22_sp61, pl22_sp62, pl22_sp63 };

    pw->routine_2 = 8;
    pl22_sp6_tbl[pw->routine_3](pw);
}

static void pl22_sp60(PLW *pw)
{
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
    }
    pl_char_set(pw, 2, 7);
}

/* the super combo's pause, from chr00 to its end */
static void pl22_sp61(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 13, 70);
    }
    pl_char_move(pw);
}

static void pl22_sp62(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
    }
}

static void pl22_sp63(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->trans.seq_type == 0 && pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pshl22_set(pw, 1);
        pw->pl_shl_cnt++;
    }
}

/* special move 7, the kick of special move 3 in the air: the light one dives straight down; the others
   swing forward through timer0 swings and then fall */
static void pl22_sp7(PLW *pw)
{
    static void (*pl22_sp7_tbl[5])(PLW *) = { pl22_sp70, pl22_sp71, pl22_sp72, pl22_sp73, pl_suki_move };

    pl22_sp7_tbl[pw->routine_3](pw);
}

/* Rising, it slows its climb once high enough, and by strength gains speed the way it moves (or faces). */
static void pl22_sp70(PLW *pw)
{
    int rate_add = 0;

    pw->routine_3++;
    pw->sit_grd_req = 1;
    if (pw->rate_y >= 0 && pw->disp_pos.yy.w.h - pw->land_pos > 40) {
        pw->rate_gy = -0x2000;
    }
    if (pw->rate_y >= 0) {
        switch (pw->atck_level) {
        case 0:
            rate_add = 0x10000;
            break;
        case 1:
            rate_add = 0x18000;
            break;
        case 2:
            rate_add = 0x20000;
            break;
        }
    }
    if (pw->rate_x == 0) {
        if (pw->chr_dir == 0) {
            rate_add = -rate_add;
        }
    } else if (pw->rate_x < 0) {
        rate_add = -rate_add;
    }
    pw->rate_x += rate_add;
    pw->rate_gx = 0;
    super_add(pw, 4);
    switch (pw->atck_level) {
    case 0:
        pw->timer0 = 127;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = -0x30000;
        pw->rate_gy = 0;
        pl_char_set(pw, 2, 21);
        break;
    case 1:
        pw->timer0 = 2;
        pl_char_set(pw, 2, 28);
        break;
    case 2:
        pw->timer0 = 2;
        pl_char_set(pw, 2, 29);
        break;
    }
}

static void pl22_sp71(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
    }
}

/* Each chr01 ends a swing; after the last one the medium and heavy kicks take their falling animation. */
static void pl22_sp72(PLW *pw)
{
    pl_rate_add(pw);
    pl22_flash(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        switch (pw->atck_level) {
        case 0:
            pl_char_set(pw, 2, 24);
            break;
        case 1:
            pl_char_set(pw, 2, 34);
            break;
        case 2:
            pl_char_set(pw, 2, 35);
            break;
        }
    } else {
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
            if (--pw->timer0 == 0) {
                pw->routine_3++;
                switch (pw->atck_level) {
                case 0:
                    break;
                case 1:
                    pl_char_set(pw, 2, 30);
                    break;
                case 2:
                    pl_char_set(pw, 2, 31);
                    break;
                }
                return;
            }
        }
        pl_char_move(pw);
    }
}

static void pl22_sp73(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    pl22_flash(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        switch (pw->atck_level) {
        case 0:
            pl_char_set(pw, 2, 24);
            break;
        case 1:
            pl_char_set(pw, 2, 34);
            break;
        case 2:
            pl_char_set(pw, 2, 35);
            break;
        }
    }
}

/* super combo 8: a dash of four strikes (timer0), a leap and a fall */
static void pl22_sp8(PLW *pw)
{
    static void (*pl22_sp8_tbl[8])(PLW *) = {
        pl22_sp80, pl22_sp81, pl22_sp82, pl22_sp83, pl22_sp84, pl22_sp85, pl22_sp86, pl_suki_move,
    };

    pw->routine_2 = 8;
    pl22_sp8_tbl[pw->routine_3](pw);
}

static void pl22_sp80(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    combo_calc(pw);
    pl_char_set(pw, 2, 36);
}

/* the super combo's pause, from chr00 to its end */
static void pl22_sp81(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 24, 12);
    }
}

static void pl22_sp82(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->rate_x = 0x40000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
        pw->timer0 = 4;
        ef_smoke_attack_set(pw, 16);
    }
}

static void pl22_sp83(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    pl22_flash(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (--pw->timer0 == 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 37);
        }
    }
}

/* the leap at chr00; until chr01 it keeps sliding */
static void pl22_sp84(PLW *pw)
{
    pl_char_move(pw);
    pl22_flash(pw);
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x36000;
        pw->rate_y = 0x40000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x4000;
        ef_jmp_set(pw);
        rate_x_dir(pw);
    } else if (pw->trans.chr01 == 0) {
        pl_rate_add_x(pw);
    }
}

static void pl22_sp85(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    pl22_flash(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 38);
    }
}

static void pl22_sp86(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    pl22_flash(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        ef_gr_set(pw, 0, 0);
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, 39);
    }
}

/* super combo 9: the type 2 shot grabs the opponent, who is pulled in, lifted, held and dropped */
static void pl22_sp9(PLW *pw)
{
    static void (*pl22_sp9_tbl[11])(PLW *) = {
        pl22_sp90, pl22_sp91, pl22_sp92, pl22_sp93, pl22_sp94, pl22_sp95,
        pl22_sp96, pl22_sp97, pl22_sp98, pl22_sp99, pl22_sp9a,
    };

    pw->routine_2 = 8;
    pl22_sp9_tbl[pw->routine_3](pw);
}

/* The computer picks its strength by the distance to the opponent. */
static void pl22_sp90(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    combo_calc(pw);
    combo_calc(pw);
    if (pw->pl_enemy_flag) {
        if (pw->em_target_dist < 88) {
            pw->atck_level = 0;
        } else if (pw->em_target_dist < 168) {
            pw->atck_level = 1;
        } else {
            pw->atck_level = 2;
        }
    }
    pl_char_set(pw, 2, 40);
}

/* the super combo's pause, from chr00 to its end */
static void pl22_sp91(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -18, 77);
    }
    pl_char_move(pw);
}

static void pl22_sp92(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
    }
}

static void pl22_sp93(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->timer = 0;
        pw->trans.chr01 = 0;
        pshl22_set(pw, 2);
        pw->pl_shl_cnt++;
    }
}

/* Waits on the shot. When it grabs, the throw starts: the opponent is stood off any wall and thrown up. When it
   misses or is gone, the move plays out. */
static void pl22_sp94(PLW *pw)
{
    PLW *em = pw->vs_player;
    HITW *wp = pw->pl_shl_adrs;

    pl_char_move(pw);
    if (wp == 0) {
        if (pw->timer == 0) {
            pw->timer++;
        } else {
            pw->trans.chr_cnt = 1;
            pw->routine_3++;
            pw->pl_shl_cnt--;
        }
        return;
    }
    if (wp->hit_flag == 1) {
        pw->routine_3 = 6;
        ok_catch(pw);
        pw->scr_stop_req = 1;
        if (em->pl_kabe_flag) {
            em->pl_kabe_flag = 0;
            if (em->chr_dir) {
                em->disp_pos.xx.w.h += 2;
            } else {
                em->disp_pos.xx.w.h -= 2;
            }
        }
        pw->timer0 = 60;
        pw->timer1 = 60;
        pl_char_set(pw, 2, 41);
        pl_char_set(em, 1, 6);
        em->rate_x = 0;
        em->rate_y = 0x60000;
        em->rate_gx = 0;
        em->rate_gy = 0;
    } else if (wp->routine_0 >= 2 && wp->timer1) {
        pw->trans.chr_cnt = 1;
        pw->routine_3++;
    }
}

static void pl22_sp95(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

static void pl22_sp96(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (--pw->timer1 < 0) {
        pw->routine_3++;
        pl_char_set(em, 1, 36);
        pw->timer1 = 12;
    }
}

/* The opponent is held up, hit every 12 frames; when timer0 runs out they are dropped from high up. */
static void pl22_sp97(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    pl22_em_flash(pw);
    if (--pw->timer0 < 0) {
        pw->routine_3++;
        pw->timer0 = 30;
        em->rate_x = 0;
        em->rate_y = -0x20000;
        em->rate_gx = 0;
        em->rate_gy = -0x8000;
        em->disp_pos.yy.w.h = pw->land_pos + 216;
        pl_char_set(em, 1, 42);
        pl_char_set(pw, 2, 42);
    } else {
        pl_rate_add(em);
        if (--pw->timer1 < 0) {
            pw->timer1 = 12;
            catch_dm_calc(pw, 79);
            ef_pslhith_set(em, 0, 48);
        }
    }
}

/* At chr01 it waits timer0 frames, then the opponent falls until 64 above the ground. */
static void pl22_sp98(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl22_em_flash(pw);
    if (pw->trans.chr01 == 0) {
        pl_char_move(pw);
    } else if (pw->timer0) {
        pw->timer0--;
    } else {
        pl_rate_add(em);
        pl_char_move(em);
        if (land_pos_ck2(em, -64) == 1) {
            pw->routine_3++;
            pw->trans.chr_cnt = 1;
            pl_char_move(pw);
        }
    }
}

/* the opponent lands: the throw's damage, and a cry when it knocks them out */
static void pl22_sp99(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_rate_add(em);
    pl_char_move(em);
    pl_char_move(pw);
    pl22_em_flash(pw);
    if (land_pos_ck(em) == 1) {
        pw->routine_3++;
        cam_shake_set(0);
        land_pos_set(em);
        pl_char_set(em, 1, 20);
        catch_out(pw, 68);
        CpSnd_cm_vo_Req(em, 52);
        ef_gr_hit_set(em, 0, 0);
        if (em->damage_new < 0) {
            sdRequestCom(pw->pl_id + 2, 48, 8, pw->pl_id);
        }
    }
}

static void pl22_sp9a(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* special move 10: a leap, by strength how high */
static void pl22_spa(PLW *pw)
{
    static void (*pl22_spa_tbl[4])(PLW *) = { pl22_spa0, pl22_spa1, pl22_spa2, pl_suki_move };

    pl22_spa_tbl[pw->routine_3](pw);
}

static void pl22_spa0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    switch (pw->atck_level) {
    case 0:
        pw->rate_y = 0x30000;
        break;
    case 1:
        pw->rate_y = 0x38000;
        break;
    case 2:
        pw->rate_y = 0x40000;
        break;
    }
    pw->rate_x = 0x18000;
    pw->rate_gx = 0;
    pw->rate_gy = -0x2000;
    rate_x_dir(pw);
    pl_char_set(pw, 2, pw->atck_level + 44);
}

static void pl22_spa1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
}

static void pl22_spa2(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    pl22_flash(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 47);
    }
}

/* The throws: a throw (steps 0 to 2), or with nage_status set a knee hold (steps 3 to 5) */
void pl22_nage(PLW *pw)
{
    static void (*pl22_nage_tbl[6])(PLW *) = { pl22_nage0, pl22_nage1, pl22_nage2, pl22_hiza0, pl22_hiza1, pl22_hiza2 };

    pl22_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl22_nage0(PLW *pw)
{
    if (pw->nage_status == 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 2);
    } else {
        pw->routine_3 = 3;
        pw->timer = 120;
        pw->timer0 = 0;
        pw->timer1 = 0;
        pl_char_set(pw, 2, 0);
    }
}

static void pl22_nage1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        ef_phit_set(pw, -72, 86);
        catch_out(pw, 31);
    }
    pl_char_move(pw);
}

static void pl22_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* Each chr01 is a knee, the first one's damage different; the hold ends when the opponent's vitality is gone
   or they struggle free (timer1). */
static void pl22_hiza0(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pl_char_set(pw, 2, 1);
            return;
        }
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 36);
        } else {
            catch_dm_calc3(pw, 37);
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    pl_char_move(pw);
}

static void pl22_hiza1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        catch_out(pw, 32);
    } else {
        pl_char_move(pw);
    }
}

static void pl22_hiza2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
