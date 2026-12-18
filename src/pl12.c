/* Guy: his win poses and entrance, normal attacks, command checks, special moves and supers, and his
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
#include "efct12.h"
#include "pl12.h"

static void pl12_win0(PLW *pw);
static void pl12_win1(PLW *pw);
static void pl12_win2(PLW *pw);
static void pl12_win3(PLW *pw);
static void pl12_appear0(PLW *pw);
static void pl12_appear1(PLW *pw);
static void pl12_nml_p00(PLW *pw);
static void pl12_nml_p01(PLW *pw);
static void pl12_nml_p02(PLW *pw);
static void pl12_nml_p03(PLW *pw);
static void pl12_nml_p04(PLW *pw);
static void pl12_nml_p05(PLW *pw);
static void pl12_nml_k00(PLW *pw);
static void pl12_nml_k02(PLW *pw);
static void pl12_nml_k03(PLW *pw);
static void pl12_sit_p00(PLW *pw);
static void pl12_sit_k00(PLW *pw);
static void pl12_sit_k02(PLW *pw);
static void pl12_sit_k03(PLW *pw);
static void pl12_sit_k04(PLW *pw);
static void pl12_sit_k05(PLW *pw);
static void pl12_sit_k06(PLW *pw);
static void pl12_jatck00(PLW *pw);
static void pl12_sp0(PLW *pw);
static void pl12_sp00(PLW *pw);
static void pl12_sp01(PLW *pw);
static void pl12_sp02(PLW *pw);
static void pl12_sp03(PLW *pw);
static void pl12_sp04(PLW *pw);
static void pl12_sp05(PLW *pw);
static void pl12_sp06(PLW *pw);
static void pl12_sp1(PLW *pw);
static void pl12_sp10(PLW *pw);
static void pl12_sp11(PLW *pw);
static void pl12_sp12(PLW *pw);
static void pl12_sp13(PLW *pw);
static void pl12_sp14(PLW *pw);
static void pl12_sp15(PLW *pw);
static void pl12_sp16(PLW *pw);
static void pl12_sp2(PLW *pw);
static void pl12_sp20(PLW *pw);
static void pl12_sp21(PLW *pw);
static void pl12_sp22(PLW *pw);
static void pl12_sp23(PLW *pw);
static void pl12_sp24(PLW *pw);
static void pl12_sp3(PLW *pw);
static void pl12_sp30(PLW *pw);
static void pl12_sp31(PLW *pw);
static void pl12_sp32(PLW *pw);
static void pl12_sp33(PLW *pw);
static void pl12_sp34(PLW *pw);
static void pl12_sp35(PLW *pw);
static void pl12_sp36(PLW *pw);
static void pl12_sp4(PLW *pw);
static void pl12_sp40(PLW *pw);
static void pl12_sp41(PLW *pw);
static void pl12_sp42(PLW *pw);
static void pl12_sp43(PLW *pw);
static void pl12_sp44(PLW *pw);
static void pl12_sp45(PLW *pw);
static void pl12_sp46(PLW *pw);
static void pl12_sp5(PLW *pw);
static void pl12_sp50(PLW *pw);
static void pl12_sp51(PLW *pw);
static void pl12_sp52(PLW *pw);
static void pl12_sp6(PLW *pw);
static void pl12_sp60(PLW *pw);
static void pl12_sp61(PLW *pw);
static void pl12_sp8(PLW *pw);
static void pl12_sp80(PLW *pw);
static void pl12_nage0(PLW *pw);
static void pl12_nage1(PLW *pw);
static void pl12_nage2(PLW *pw);
static void pl12_hiza0(PLW *pw);
static void pl12_hiza1(PLW *pw);
static void pl12_hiza2(PLW *pw);
static void pl12_hiza3(PLW *pw);
static void pl12_hiza4(PLW *pw);
static void pl12_hiza5(PLW *pw);
static void pl12_jnage0(PLW *pw);
static void pl12_jnage1(PLW *pw);
static void pl12_jnage2(PLW *pw);
static void pl12_jnage3(PLW *pw);
static void pl12_jnage4(PLW *pw);

void pl12_init(PLW *pw)
{
    efct12_set(pw);
}

void pl12_win(PLW *pw)
{
    static void (*pl12_win_tbl[4])(PLW *) = {
        pl12_win0,
        pl12_win1,
        pl12_win2,
        pl12_win3,
    };

    pl12_win_tbl[pw->routine_3](pw);
}

static void pl12_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl12_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl12_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl12_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl12_appear(PLW *pw)
{
    static void (*pl12_appear_tbl[2])(PLW *) = {
        pl12_appear0,
        pl12_appear1,
    };

    pl12_appear_tbl[pw->routine_3](pw);
}

/* against himself the second player waits half a second */
static void pl12_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->routine_3++;
    pl_char_set(pw, 0, 36);
}

static void pl12_appear1(PLW *pw)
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

void pl12_atck(PLW *pw)
{
    static void (*pl12_np_tbl[6])(PLW *) = {
        pl12_nml_p00,
        pl12_nml_p01,
        pl12_nml_p02,
        pl12_nml_p03,
        pl12_nml_p04,
        pl12_nml_p05,
    };
    static void (*pl12_nk_tbl[4])(PLW *) = {
        pl12_nml_k00,
        pl_atck_move,
        pl12_nml_k02,
        pl12_nml_k03,
    };
    static void (*pl12_sp_tbl[2])(PLW *) = {
        pl12_sit_p00,
        pl_atck_move,
    };
    static void (*pl12_sk_tbl[7])(PLW *) = {
        pl12_sit_k00,
        pl_atck_move,
        pl12_sit_k02,
        pl12_sit_k03,
        pl12_sit_k04,
        pl12_sit_k05,
        pl12_sit_k06,
    };
    static void (*pl12_jatck_tbl[1])(PLW *) = {
        pl12_jatck00,
    };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl12_np_tbl[pw->routine_3](pw);
            catch_hosei0(pw);
        } else {
            pl12_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl12_sp_tbl[pw->routine_3](pw);
        } else {
            pl12_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pl12_jatck_tbl[pw->routine_3](pw);
    }
}

static void pl12_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    pw->hit_flag = 0;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 48) {
            chr_no = 0;
        } else {
            chr_no = 1;
        }
        break;
    case 1:
        if (pw->pl_enemy_flag && pw->chain_flag) {
            pw->hit_flag = 0;
            chr_no = 36;
        } else if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            chr_no = 30;
        } else {
            pw->routine_3 = 3;
            if (pw->em_target_dist < 24) {
                chr_no = 2;
            } else {
                chr_no = 3;
            }
        }
        break;
    case 2:
        if (pw->pl_enemy_flag && pw->chain_flag) {
            pw->hit_flag = 0;
            chr_no = 34;
        } else if (pw->em_target_dist < 64) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* On a hit the animation's pl_free names the button that chains: medium punch, heavy punch or heavy kick
   (with the lever down and in reach, a throw). */
static void pl12_nml_p01(PLW *pw)
{
    pl_atck_move(pw);
    if (pw->pl_enemy_flag == 0 && pw->hit_flag) {
        switch (pw->code_ptr->pl_free) {
        case 0:
            break;
        case 1:
            if ((pw->pl_sw_buff.on & KEY_BUTTON) == KEY_MP) {
                pw->hit_flag = 0;
                pl_char_set(pw, 3, 36);
            }
            break;
        case 2:
            if ((pw->pl_sw_buff.on & KEY_BUTTON) == KEY_HP) {
                pw->hit_flag = 0;
                pl_char_set(pw, 3, 34);
            }
            break;
        case 3:
            if ((pw->pl_sw_buff.on & KEY_BUTTON) == KEY_HK) {
                if ((pw->atck_lever & KEY_DOWN) && dm_catch_check(pw, 100) == 1) {
                    pw->routine_3 = 4;
                    ok_catch(pw);
                    pl_catch_sd(pw);
                    super_add(pw, 8);
                    pl_char_set(pw, 2, 49);
                } else {
                    pw->routine_3 = 3;
                    pw->hit_flag = 0;
                    pw->atck_status = 0;
                    pw->atck_kind = 1;
                    pl_char_set(pw, 3, 35);
                }
            }
            break;
        }
    }
}

static void pl12_nml_p02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->trans.chr01) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += pw->trans.chr01;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr01;
        }
        pw->trans.chr01 = 0;
    }
}

/* after a hit, heavy punch with the lever let go chains again */
static void pl12_nml_p03(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->pl_enemy_flag == 0 && pw->hit_flag) {
        if (pw->chain_sw_buff) {
            lev = pw->chain_sw_buff;
            pw->chain_sw_buff = 0;
        } else {
            lev = pw->pl_sw_buff.on;
        }
        if ((lev & KEY_HP) && (pw->pl_sw_buff.new & KEY_LEVER) == 0) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pl_atck_nml(pw, 37);
        }
    }
}

static void pl12_nml_p04(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        catch_out(pw, 100);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_nml_p05(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 48) {
            pw->sit_grd_req = 1;
            pl_atck_nml(pw, 6);
            pw->sit_grd_req = 1;
            return;
        }
        chr_no = 7;
        break;
    case 1:
        if (pw->em_target_dist < 32) {
            chr_no = 8;
        } else {
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->pl_enemy_flag && pw->chain_flag) {
            pw->routine_3 = 2;
            pw->hit_flag = 0;
            pw->atck_status = 0;
            pw->atck_kind = 1;
            pw->routine_3 = 2;
            chr_no = 35;
        } else {
            pw->routine_3 = 2;
            if (pw->em_target_dist < 64) {
                chr_no = 10;
            } else {
                chr_no = 11;
            }
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

static void pl12_nml_k02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->trans.chr01) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += pw->trans.chr01;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr01;
        }
        pw->trans.chr01 = 0;
    }
}

static void pl12_nml_k03(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        if (pw->hit_flag == 1) {
            em->tobi_dm_cnt = 1;
        }
        pl_to_normal(pw);
    } else if (pw->trans.chr01) {
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += pw->trans.chr01;
        } else {
            pw->disp_pos.xx.w.h -= pw->trans.chr01;
        }
        pw->trans.chr01 = 0;
    }
}

static void pl12_sit_p00(PLW *pw)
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

static void pl12_sit_k00(PLW *pw)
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
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 3;
            pl_atck_nml(pw, 31);
        } else {
            pw->routine_3 = 2;
            pw->rate_x = 0x90000;
            pw->rate_gx = -0x8000;
            rate_x_dir(pw);
            pl_atck_nml(pw, 17);
        }
        break;
    }
}

static void pl12_sit_k02(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else if (pw->trans.chr01) {
        pl_rate_add_x(pw);
        if (pw->rate_x == 0) {
            pw->trans.chr_cnt = 1;
            pw->rate_x = 0;
            pw->rate_gx = 0;
        }
    }
}

static void pl12_sit_k03(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->timer0 = 0;
        pw->dir = 0;
        pw->rate_x = -0x18000;
        pw->rate_gx = 0;
        pw->rate_y = 0x58000;
        pw->rate_gy = -0x5000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

/* heavy kick pressed in the air (the computer: at random) adds a second kick, counted in dir */
static void pl12_sit_k04(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        if (pw->dir) {
            pw->routine_3++;
            pw->pl_atck_flag = 1;
            pl_char_set(pw, 3, 38);
            pw->pl_stand_flag = 0;
            pw->sit_grd_req = 1;
        } else {
            pw->pl_stand_flag = 1;
            pl_to_sit(pw);
        }
    } else {
        pl_char_move(pw);
        if (pw->timer0 == 0) {
            if (pw->pl_enemy_flag) {
                pw->timer0++;
                if (Rnd() & 15) {
                    pw->dir++;
                }
            } else if (pw->pl_sw_buff.on & KEY_HK) {
                pw->timer0++;
                pw->dir++;
            }
        }
    }
}

static void pl12_sit_k05(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->timer0 = 0;
        pw->rate_x = 0xC0000;
        pw->rate_gx = -0x6000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
    pw->pl_stand_flag = 0;
}

static void pl12_sit_k06(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->timer0++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->jump_flag = 0;
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
    pw->pl_stand_flag = 0;
    if (pw->trans.seq_type < 0) {
        if (pw->timer0 == 0) {
            pw->jump_flag = 0;
            pl_land_set(pw);
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_jatck00(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

void pl12_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->atck_level == 1 && pw->atck_kind == 0 && (pw->atck_lever & KEY_DOWN)) {
        pw->rate_x >>= 1;
        pl_char_set(pw, 3, 33);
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

/* Bushin Gourai Kyaku */
static inline int cmd_gourai_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_236236k_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* Bushin Hassouken */
static inline int cmd_hassou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* Bushin Izuna Otoshi */
static inline int cmd_izuna_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_236p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* Hayagake */
static inline int cmd_hayagake_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_236k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* Houzantou */
static inline int cmd_houzan_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* Bushin Senpuukyaku */
static inline int cmd_senpu_ck(PLW *pw)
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

/* the guard cancel by punch */
static inline int cmd_gc12p_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (pw->gc_atck_flag == 1 && cmd_412p_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

/* the guard cancel by kick */
static inline int cmd_gc12k_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[6];

    if (pw->gc_atck_flag == 1 && cmd_412k_check(pw, cw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 8;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

void pl12_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_gourai_ck(pw)) {
            return;
        }
        if (cmd_hassou_ck(pw)) {
            return;
        }
        if (cmd_izuna_ck(pw)) {
            return;
        }
        if (cmd_hayagake_ck(pw)) {
            return;
        }
        if (cmd_houzan_ck(pw)) {
            return;
        }
        if (cmd_senpu_ck(pw)) {
            return;
        }
        if (cmd_gc12p_ck(pw)) {
            return;
        }
        if (cmd_gc12k_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
}

int em12_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 0:
    case 1:
    case 8:
        pw->pl_atck_flag = 0;
    case 2:
    case 5:
        if (pw->jump_flag == 0) {
            return 1;
        }
        break;
    case 3:
    case 4:
        if (pw->jump_flag == 0) {
            return em_super_ck(pw);
        }
        break;
    case 6:
    case 7:
    case 15:
        break;
    }
    return 0;
}

void em12_special(PLW *pw)
{
    pl12_special(pw);
}

/* inlined into em12_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl12_special(PLW *pw)
{
    static void (*pl12_sp_tbl[9])(PLW *) = {
        pl12_sp0,
        pl12_sp1,
        pl12_sp2,
        pl12_sp3,
        pl12_sp4,
        pl12_sp5,
        pl12_sp6,
        pl12_sp6,
        pl12_sp8,
    };

    pl12_sp_tbl[pw->pl_sp_kind](pw);
}

#pragma auto_inline reset
static void pl12_sp0(PLW *pw)
{
    static void (*pl12_sp0_tbl[7])(PLW *) = {
        pl12_sp00,
        pl12_sp01,
        pl12_sp02,
        pl12_sp03,
        pl12_sp04,
        pl12_sp05,
        pl12_sp06,
    };

    pl12_sp0_tbl[pw->routine_3](pw);
}

static void pl12_sp00(PLW *pw)
{
    pw->routine_3++;
    pw->rate_gx = 0;
    pw->rate_gy = -0x5800;
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x40000;
        pw->rate_y = 0x80000;
        break;
    case 1:
        pw->rate_x = 0x58000;
        pw->rate_y = 0x70000;
        break;
    case 2:
        pw->rate_x = 0x70000;
        pw->rate_y = 0x68000;
        break;
    }
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
    }
    pl_char_set(pw, 2, 7);
}

static void pl12_sp01(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->timer0 = 10;
    }
    pl_char_move(pw);
}

/* coming down, a punch (the computer: the opponent near) grabs a standing opponent; otherwise an elbow drop. */
static void pl12_sp02(PLW *pw)
{
    int d0;
    PLW *em = pw->vs_player;

    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 5;
        pw->jump_flag = 0;
        pw->pl_stand_flag = 1;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 11);
        return;
    }
    if (pw->rate_y < 0) {
        d0 = 0;
        if (pw->pl_enemy_flag == 0) {
            if (pw->pl_sw_buff.on & KEY_PUNCH) {
                d0++;
            }
        } else if (pw->em_target_dist < 65) {
            d0++;
        }
        if (d0) {
            if (em->pl_stand_flag == 0 && jp_catch_check4(pw, 95) == 1) {
                pw->routine_3++;
                ok_catch(pw);
                pl_catch_sd(pw);
                super_add(pw, 8);
                pw->rate_x = 0x20000;
                pw->rate_gx = 0;
                pw->rate_y = 0x40000;
                pw->rate_gy = -0x5800;
                rate_x_dir(pw);
                pl_char_set(pw, 2, 8);
                catch_hosei1(pw);
                return;
            } else {
                pw->routine_3 = 6;
                pw->rate_x = 0;
                pw->rate_gx = 0;
                pw->rate_y = 0;
                pw->rate_gy = -0x5800;
                rate_x_dir(pw);
                pw->pl_atck_flag = 1;
                pl_char_set(pw, 2, 10);
                super_add(pw, 4);
            }
            return;
        }
    }
    pl_char_move(pw);
}

static void pl12_sp03(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
        if (land_pos_ck(pw) == 1) {
            pw->routine_3++;
            pw->jump_flag = 0;
            land_pos_set(pw);
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
            cam_shake_set(0);
            catch_dm_calc(pw, 97);
            ef_gr_hit_set(em, 0, 0);
            pl_char_set(pw, 2, 9);
        }
    }
    pl_char_move(pw);
    catch_hosei0(pw);
}

static void pl12_sp04(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_stand_flag = 0;
        catch_out(pw, 95);
        pw->hit_flag = 1;
    }
    pl_char_move(pw);
    catch_hosei0(pw);
}

static void pl12_sp05(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->pl_stand_flag) {
            pl_to_sit(pw);
        } else {
            pl_to_normal(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl12_sp06(PLW *pw)
{
    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 5;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 11);
    }
}

static void pl12_sp1(PLW *pw)
{
    static void (*pl12_sp1_tbl[7])(PLW *) = {
        pl12_sp10,
        pl12_sp11,
        pl12_sp12,
        pl12_sp13,
        pl12_sp14,
        pl12_sp15,
        pl12_sp16,
    };

    pl12_sp1_tbl[pw->routine_3](pw);
}

static void pl12_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0x80000;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    rate_x_dir(pw);
    pw->timer0 = 30;
    pl_char_set(pw, 2, 12);
}

/* the run: stops when time is up or close in; a kick (the computer: the opponent near) picks a follow-up */
static void pl12_sp11(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (--pw->timer0 <= 0 || pw->em_target_dist <= 32) {
        if (pw->pl_enemy_flag == 0) {
            pw->routine_3 = 2;
        } else {
            pw->routine_3 = 3;
        }
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
        pw->timer0 = 8;
        pl_char_set(pw, 2, 13);
    } else if (pw->pl_enemy_flag == 0) {
        if (pw->pl_sw_buff.on & KEY_KICK) {
            pl12_sp1_move(pw);
        }
    } else if (pw->em_target_dist <= 96) {
        pl12_sp1_move(pw);
    }
}

static void pl12_sp12(PLW *pw)
{
    if (pw->timer0) {
        pw->timer0--;
        if (pw->pl_sw_buff.on & KEY_KICK) {
            pl12_sp1_move(pw);
        }
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr01 == 0) {
            pl_rate_add_x(pw);
            if (pw->rate_x == 0) {
                pw->rate_gx = 0;
            }
        }
        pl_char_move(pw);
    }
}

static void pl12_sp13(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr01 == 0) {
            pl_rate_add_x(pw);
            if (pw->rate_x == 0) {
                pw->rate_gx = 0;
            }
        }
        pl_char_move(pw);
    }
}

static void pl12_sp14(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x70000;
        pw->rate_gx = -0x1000;
        pw->rate_y = 0x50000;
        pw->rate_gy = -0x8000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl12_sp15(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h += 24;
        } else {
            pw->disp_pos.xx.w.h -= 24;
        }
        pl_char_set(pw, 2, 16);
    }
}

static void pl12_sp16(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the run's follow-up, by the strength of the kick */
void pl12_sp1_move(PLW *pw)
{
    switch (pw->atck_level) {
    case 0:
    default:
        pw->routine_3 = 3;
        pw->rate_gx = -0x8000;
        if (pw->chr_dir == 0) {
            pw->rate_gx = -pw->rate_gx;
        }
        pw->timer0 = 8;
        pl_char_set(pw, 2, 13);
        break;
    case 1:
        pw->routine_3 = 3;
        pw->sit_grd_req = 1;
        pw->pl_stand_flag = 1;
        pw->pl_atck_flag = 1;
        pl_char_set(pw, 2, 14);
        super_add(pw, 4);
        break;
    case 2:
        pw->routine_3 = 4;
        pw->pl_atck_flag = 1;
        pl_char_set(pw, 2, 15);
        super_add(pw, 4);
        break;
    }
}

static void pl12_sp2(PLW *pw)
{
    static void (*pl12_sp2_tbl[5])(PLW *) = {
        pl12_sp20,
        pl12_sp21,
        pl12_sp22,
        pl12_sp23,
        pl12_sp24,
    };

    pl12_sp2_tbl[pw->routine_3](pw);
}

static void pl12_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->sit_grd_req = 1;
    super_add(pw, 4);
    pw->rate_x = 0x80000;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
    rate_x_dir(pw);
    pw->timer0 = 30;
    pl_char_set(pw, 2, pw->atck_level + 17);
}

static void pl12_sp21(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 >= 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_gy = -0x4000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x40000;
            pw->rate_gx = -0x1000;
            pw->rate_y = 0x48000;
            break;
        case 1:
            pw->rate_x = 0x50000;
            pw->rate_gx = -0x2000;
            pw->rate_y = 0x50000;
            break;
        case 2:
            pw->rate_x = 0x60000;
            pw->rate_gx = -0x3000;
            pw->rate_y = 0x60000;
            break;
        }
        rate_x_dir(pw);
    }
}

static void pl12_sp22(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (pw->rate_y < 0 && pw->trans.chr01) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pl_char_set(pw, 2, pw->atck_level + 20);
    }
}

static void pl12_sp23(PLW *pw)
{
    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level + 23);
    }
}

static void pl12_sp24(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_sp3(PLW *pw)
{
    static void (*pl12_sp3_tbl[7])(PLW *) = {
        pl12_sp30,
        pl12_sp31,
        pl12_sp32,
        pl12_sp33,
        pl12_sp34,
        pl12_sp35,
        pl12_sp36,
    };

    pw->routine_2 = 8;
    pl12_sp3_tbl[pw->routine_3](pw);
}

static void pl12_sp30(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 4;
    pw->atck_level = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level * 2 + 27);
}

static void pl12_sp31(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->timer0 = 60;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -29, 68);
    }
}

static void pl12_sp32(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->rate_x = 0;
        pw->rate_gx = 0;
    }
}

static void pl12_sp33(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_3 = 5;
        pl_char_set(pw, 2, pw->atck_level * 2 + 28);
    } else if (pw->trans.chr01 == 0xFF) {
        pw->routine_3++;
        pw->rate_x = -0x38000;
        pw->rate_gx = 0;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0x10000;
        rate_x_dir(pw);
        pw->jump_flag = 1;
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->rate_x = 0x80000;
        pw->rate_gx = -0x8000;
        rate_x_dir(pw);
    } else {
        pl_rate_add_x(pw);
        if (pw->rate_x == 0) {
            pw->rate_gx = 0;
        }
    }
}

static void pl12_sp34(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_char_set(pw, 2, pw->atck_level * 2 + 28);
    }
}

static void pl12_sp35(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0xE0000;
        pw->rate_gx = -0x6000;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

static void pl12_sp36(PLW *pw)
{
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.seq_type < 0) {
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_sp4(PLW *pw)
{
    static void (*pl12_sp4_tbl[7])(PLW *) = {
        pl12_sp40,
        pl12_sp41,
        pl12_sp42,
        pl12_sp43,
        pl12_sp44,
        pl12_sp45,
        pl12_sp46,
    };

    pw->routine_2 = 8;
    pl12_sp4_tbl[pw->routine_3](pw);
}

static void pl12_sp40(PLW *pw)
{
    pw->routine_3++;
    pw->atck_level = 0;
    pw->sit_grd_req = 1;
    combo_calc(pw);
    pl_char_set(pw, 2, 36);
}

static void pl12_sp41(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -4, 90);
    }
    pl_char_move(pw);
}

static void pl12_sp42(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        pw->jump_flag = 1;
        pw->hit_flag = 0;
        super_time_set(pw);
        pw->rate_x = 0xA0000;
        pw->rate_gx = -0x6000;
        pw->rate_y = 0x90000;
        pw->rate_gy = -0xA000;
        rate_x_dir(pw);
        pl_char_set(pw, 2, pw->atck_level + 37);
    }
}

static void pl12_sp43(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.chr01) {
        if (pw->hit_flag) {
            pw->routine_3++;
            pw->rate_x = 0x10000;
            pw->rate_gx = 0;
            pw->rate_y = 0x10000;
            pw->rate_gy = 0;
            rate_x_dir(pw);
            pw->hit_flag = 0;
        } else {
            pw->routine_3 = 5;
            pw->rate_x = 0;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x5600;
            pl_char_set(pw, 0, 51);
        }
    }
    pl_char_move(pw);
}

static void pl12_sp44(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3 = 5;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = -0x5600;
        pl_char_set(pw, 0, 51);
    } else if (pw->trans.chr01) {
        if (pw->hit_flag) {
            pw->hit_flag = 0;
        } else {
            pw->routine_3 = 5;
            pw->rate_x = 0;
            pw->rate_gx = 0;
            pw->rate_y = 0;
            pw->rate_gy = -0x5600;
            pl_char_set(pw, 0, 51);
        }
    } else {
        pl_rate_add(pw);
        if (pw->rate_x == 0) {
            pw->rate_gx = 0;
        }
    }
    pl_char_move(pw);
}

static void pl12_sp45(PLW *pw)
{
    pl_rate_add_y(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, pw->atck_level * 2 + 55);
    }
}

static void pl12_sp46(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_sp5(PLW *pw)
{
    static void (*pl12_sp5_tbl[3])(PLW *) = {
        pl12_sp50,
        pl12_sp51,
        pl12_sp52,
    };

    pl12_sp5_tbl[pw->routine_3](pw);
}

static void pl12_sp50(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x40000;
        pw->rate_gx = -0x8000;
        break;
    case 1:
        pw->rate_x = 0x80000;
        pw->rate_gx = -0x10000;
        break;
    case 2:
        pw->rate_x = 0xC0000;
        pw->rate_gx = -0x10000;
        break;
    }
    rate_x_dir(pw);
    pw->dir = pw->chr_dir;
    pw->chr_dir ^= 1;
    pl_char_set(pw, 2, pw->atck_level + 33);
}

static void pl12_sp51(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add_x(pw);
    if (pw->rate_x == 0) {
        pw->rate_gx = 0;
    }
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->chr_dir ^= 1;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x40000;
            pw->rate_gx = -0x8000;
            break;
        case 1:
            pw->rate_x = 0x80000;
            pw->rate_gx = -0x10000;
            break;
        case 2:
            pw->rate_x = 0x80000;
            pw->rate_gx = -0x10000;
            break;
        }
        rate_x_dir(pw);
    }
}

static void pl12_sp52(PLW *pw)
{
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

static void pl12_sp6(PLW *pw)
{
    static void (*pl12_sp6_tbl[2])(PLW *) = {
        pl12_sp60,
        pl12_sp61,
    };

    pl12_sp6_tbl[pw->routine_3](pw);
}

static void pl12_sp60(PLW *pw)
{
    pw->routine_3++;
    if (pw->pl_sp_kind == 6) {
        pl_char_set(pw, 2, 5);
    } else {
        pl_char_set(pw, 2, 6);
    }
}

static void pl12_sp61(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_sp8(PLW *pw)
{
    static void (*pl12_sp8_tbl[2])(PLW *) = {
        pl12_sp80,
        pl_suki_move,
    };

    pl12_sp8_tbl[pw->routine_3](pw);
}

static void pl12_sp80(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 26);
}

void pl12_nage(PLW *pw)
{
    static void (*pl12_nage_p_tbl[3])(PLW *) = {
        pl12_nage0,
        pl12_nage1,
        pl12_nage2,
    };
    static void (*pl12_nage_k_tbl[6])(PLW *) = {
        pl12_hiza0,
        pl12_hiza1,
        pl12_hiza2,
        pl12_hiza3,
        pl12_hiza4,
        pl12_hiza5,
    };
    static void (*pl12_jnage_tbl[5])(PLW *) = {
        pl12_jnage0,
        pl12_jnage1,
        pl12_jnage2,
        pl12_jnage3,
        pl12_jnage4,
    };
    COM_WORK *cw = &pw->command_work[15];

    if (pw->atck_status == 0) {
        if (pw->nage_status == 0) {
            pl12_nage_p_tbl[pw->routine_3](pw);
        } else {
            if (cmd_684p_check(pw, cw) == 1) {
                PL12_LW(pw)->nage_req = 1;
            }
            pl12_nage_k_tbl[pw->routine_3](pw);
        }
    } else {
        pl12_jnage_tbl[pw->routine_3](pw);
    }
    catch_hosei0(pw);
}

static void pl12_nage0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir ^= 1;
    pl_char_set(pw, 2, 0);
}

static void pl12_nage1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 91);
    }
    pl_char_move(pw);
}

static void pl12_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_hiza0(PLW *pw)
{
    pw->routine_3++;
    pw->timer = 120;
    pw->timer0 = 0;
    pw->timer1 = 0;
    PL12_LW(pw)->nage_req = 0;
    pl_char_set(pw, 2, 1);
}

/* the knees: a hit each time the animation asks, until the opponent is out of vitality or struggles free */
static void pl12_hiza1(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (PL12_LW(pw)->nage_req) {
        pw->routine_3 = 4;
        pl_char_set(pw, 2, 0);
        return;
    }
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        ef_phit_set(pw, -46, 70);
        if (em->damage_new <= 0 || pw->timer1) {
            pw->routine_3++;
            pl_char_set(pw, 2, 2);
            return;
        }
        if (pw->timer0 == 0) {
            pw->timer0++;
            catch_dm_calc3(pw, 93);
        } else {
            catch_dm_calc3(pw, 93);
        }
    }
    pl_furi_check(pw);
    if (pw->timer0 && pl_nige_check(pw, em) == 1) {
        pw->timer1 = 1;
    }
    pl_char_move(pw);
}

static void pl12_hiza2(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        catch_out(pw, 93);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_hiza3(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_hiza4(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        catch_out(pw, 92);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_hiza5(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_jnage0(PLW *pw)
{
    pw->timer0 = 12;
    pw->routine_3++;
    if (pw->atck_lever & KEY_FORWARD) {
        pw->chr_dir = (pw->chr_dir + 1) & 1;
        pw->pl_chr_dir = (pw->pl_chr_dir + 1) & 1;
    }
    pl_char_set(pw, 2, 3);
}

static void pl12_jnage1(PLW *pw)
{
    if (pw->timer0) {
        pw->timer0--;
    } else {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pl_char_move(pw);
    }
}

static void pl12_jnage2(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        cam_shake_set(0);
        catch_dm_calc3(pw, 94);
        pl_char_set(pw, 2, 4);
    } else {
        pl_char_move(pw);
    }
}

static void pl12_jnage3(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        catch_out(pw, 98);
        pw->rate_y = 0x40000;
        pl_jump_sub(pw);
        if (land_pos_ck(pw) == 1) {
            pw->routine_3++;
            land_pos_set(pw);
            pw->jump_flag = 0;
            pw->pl_atck_flag = 0;
            pl_to_normal(pw);
        } else {
            pl_char_move(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl12_jnage4(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
