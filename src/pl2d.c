/* Shin Akuma: his win poses, entrances, normal attacks, command checks, special moves and supers, and his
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
#include "set05.h"
#include "pls2d.h"
#include "pshl2d.h"
#include "efct2d.h"
#include "pl2d.h"

void pl2d_win0(PLW *pw);
void pl2d_win1(PLW *pw);
void pl2d_win2(PLW *pw);
void pl2d_win3(PLW *pw);
void pl2d_win4(PLW *pw);
void pl2d_win5(PLW *pw);
void pl2d_appear0(PLW *pw);
void pl2d_appear1(PLW *pw);
void pl2d_appear2(PLW *pw);
void pl2d_appear5(PLW *pw);
void pl2d_nml_p00(PLW *pw);
void pl2d_nml_p02(PLW *pw);
void pl2d_nml_p03(PLW *pw);
void pl2d_nml_k00(PLW *pw);
void pl2d_sit_p00(PLW *pw);
void pl2d_sit_k00(PLW *pw);
void pl2d_jatck00(PLW *pw);
void pl2d_jatck01(PLW *pw);
static int cmd_hadou_ck(PLW *pw);
static int cmd_senpu_ck(PLW *pw);
void pl2d_sp00(PLW *pw);
void pl2d_sp000(PLW *pw);
void pl2d_sp001(PLW *pw);
void pl2d_sp002(PLW *pw);
void pl2d_sp003(PLW *pw);
void pl2d_sp01(PLW *pw);
void pl2d_sp010(PLW *pw);
void pl2d_sp011(PLW *pw);
void pl2d_sp02(PLW *pw);
void pl2d_sp020(PLW *pw);
void pl2d_sp021(PLW *pw);
void pl2d_sp022(PLW *pw);
void pl2d_sp023(PLW *pw);
void pl2d_sp03(PLW *pw);
void pl2d_sp030(PLW *pw);
void pl2d_sp031(PLW *pw);
void pl2d_sp032(PLW *pw);
void pl2d_sp033(PLW *pw);
void pl2d_sp04(PLW *pw);
void pl2d_sp040(PLW *pw);
void pl2d_sp041(PLW *pw);
void pl2d_sp042(PLW *pw);
void pl2d_sp043(PLW *pw);
void pl2d_sp05(PLW *pw);
void pl2d_sp050(PLW *pw);
void pl2d_sp051(PLW *pw);
void pl2d_sp052(PLW *pw);
void pl2d_sp053(PLW *pw);
void pl2d_sp06(PLW *pw);
void pl2d_sp060(PLW *pw);
void pl2d_sp061(PLW *pw);
void pl2d_sp062(PLW *pw);
void pl2d_sp063(PLW *pw);
void pl2d_sp07(PLW *pw);
void pl2d_sp070(PLW *pw);
void pl2d_sp071(PLW *pw);
void pl2d_sp072(PLW *pw);
void pl2d_sp073(PLW *pw);
void pl2d_sp074(PLW *pw);
void pl2d_sp075(PLW *pw);
void pl2d_sp08(PLW *pw);
void pl2d_sp080(PLW *pw);
void pl2d_sp081(PLW *pw);
void pl2d_sp082(PLW *pw);
void pl2d_sp09(PLW *pw);
void pl2d_sp090(PLW *pw);
void pl2d_sp091(PLW *pw);
void pl2d_sp092(PLW *pw);
void pl2d_sp093(PLW *pw);
void pl2d_sp094(PLW *pw);
void pl2d_sp0a(PLW *pw);
void pl2d_sp0a0(PLW *pw);
void pl2d_sp0a1(PLW *pw);
void pl2d_sp0a2(PLW *pw);
void pl2d_sp0b(PLW *pw);
void pl2d_sp0b0(PLW *pw);
void pl2d_sp0b1(PLW *pw);
void pl2d_sp0b2(PLW *pw);
void pl2d_sp0b3(PLW *pw);
void pl2d_sp0b4(PLW *pw);
void pl2d_sp0b5(PLW *pw);
void pl2d_sp0b7(PLW *pw);
void pl2d_sp0c(PLW *pw);
void pl2d_sp0c0(PLW *pw);
void pl2d_sp0c1(PLW *pw);
void pl2d_sp0d(PLW *pw);
void pl2d_sp0e(PLW *pw);
void pl2d_sp0e0(PLW *pw);
void pl2d_sp0e2(PLW *pw);
void pl2d_sp0e3(PLW *pw);
void pl2d_sp12(PLW *pw);
void pl2d_sp120(PLW *pw);
void pl2d_sp121(PLW *pw);
void pl2d_sp122(PLW *pw);
void pl2d_sp123(PLW *pw);
void pl2d_sp124(PLW *pw);
void pl2d_sp125(PLW *pw);
void pl2d_sp126(PLW *pw);
void pl2d_nage0(PLW *pw);
void pl2d_nage1(PLW *pw);
void pl2d_nage2(PLW *pw);
void pl2d_suki_sit(PLW *pw);

void pl2d_init(PLW *pw)
{
    if (pw->pl_enemy_flag) {
        pw->pl_nando = 31;
    }
    PL2D_LW(pw)->ko_mute_flag = 0;
    efct2d_set(pw);
    pls2d_set(pw, 0);
}

void pl2d_win(PLW *pw)
{
    static void (*pl2d_win_tbl[6])(PLW *) = {
        pl2d_win0,
        pl2d_win1,
        pl2d_win2,
        pl2d_win3,
        pl2d_win4,
        pl2d_win5,
    };

    pl2d_win_tbl[pw->routine_3](pw);
}

void pl2d_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

void pl2d_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

/* the pose, by the way he faces */
void pl2d_win2(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 0, pw->chr_dir + 44);
    pw->chr_dir = 0;
}

/* at the animation's mark, one of two lines */
void pl2d_win3(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pw->routine_3++;
        pw->timer = 60;
        if (pw->win_pause_no & 1) {
            CpSnd_pl_vo_Req(pw, 19);
        } else {
            CpSnd_pl_vo_Req(pw, 18);
        }
    }
    pl_char_move(pw);
}

void pl2d_win4(PLW *pw)
{
    if (--pw->timer == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl2d_win5(PLW *pw)
{
    score_wait_wait(pw);
    pl_char_move(pw);
}

/* As the computer's boss he drops from above and lands as at the end of his Ashura dive (steps 3 and 4). */
void pl2d_appear(PLW *pw)
{
    static void (*pl2d_appear_tbl[6])(PLW *) = {
        pl2d_appear0,
        pl2d_appear1,
        pl2d_appear2,
        pl2d_sp124,
        pl2d_sp125,
        pl2d_appear5,
    };

    pl2d_appear_tbl[pw->routine_3](pw);
}

/* the second player waits half a second in a mirror match */
void pl2d_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    if (pw->pl_enemy_flag) {
        pw->routine_3 = 2;
        pw->timer1 = 8;
        pw->disp_pos.yy.w.h = pw->land_pos + 192;
        pw->jump_flag = 1;
        pw->rate_x = 0;
        pw->rate_y = -0xE4000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x5000;
        pl_char_set(pw, 2, 56);
    } else {
        pw->routine_3++;
        pl_char_set(pw, 0, pw->pl_id + 80);
        if (pw->pl_id == 0) {
            pw->chr_dir ^= 1;
        }
    }
}

void pl2d_appear1(PLW *pw)
{
    if (Sys->wait_appear_flag == 0) {
        if (pw->timer) {
            pw->timer--;
        } else if (pw->trans.seq_type < 0) {
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 0;
            pw->routine_3 = 0;
            pw->pl_appear_end = 0;
            pw->chr_dir = pw->pl_chr_dir;
            pl_char_set(pw, 0, 0);
        } else {
            pl_char_move(pw);
            if (pw->trans.chr01) {
                pw->trans.chr01 = 0;
                pw->chr_dir = pw->pl_chr_dir;
            }
        }
    }
}

/* held above the screen until the fight may start */
void pl2d_appear2(PLW *pw)
{
    if (Sys->wait_appear_flag == 0) {
        if (pw->timer) {
            pw->timer--;
        } else if (pw->appear_wait == 0 && --pw->timer1 <= 0) {
            pw->routine_3++;
            pl_char_move(pw);
        }
    }
}

/* the landing's end; its mark sets the pose, unless it hit */
void pl2d_appear5(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->pl_appear_end = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
            if (pw->hit_flag != 1) {
                pl_char_set(pw, 2, 59);
            }
        }
    }
}

void pl2d_atck(PLW *pw)
{
    static void (*pl2d_np_tbl[4])(PLW *) = {
        pl2d_nml_p00,
        pl_atck_move,
        pl2d_nml_p02,
        pl2d_nml_p03,
    };
    static void (*pl2d_nk_tbl[2])(PLW *) = {
        pl2d_nml_k00,
        pl_atck_move,
    };
    static void (*pl2d_sp_tbl[2])(PLW *) = {
        pl2d_sit_p00,
        pl_atck_move,
    };
    static void (*pl2d_sk_tbl[2])(PLW *) = {
        pl2d_sit_k00,
        pl_atck_move,
    };
    static void (*pl2d_jatck_tbl[2])(PLW *) = {
        pl2d_jatck00,
        pl2d_jatck01,
    };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl2d_np_tbl[pw->routine_3](pw);
        } else {
            pl2d_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl2d_sp_tbl[pw->routine_3](pw);
        } else {
            pl2d_sk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 2) {
        pl2d_jatck_tbl[pw->routine_3](pw);
    }
}

/* the punches, near or far; the medium punch with the stick forward is a step, and the near one can be followed
   by the heavy punch */
void pl2d_nml_p00(PLW *pw)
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
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            pw->rate_x = 0x20000;
            pw->rate_gx = 0;
            rate_x_dir(pw);
            chr_no = 30;
        } else if (pw->em_target_dist < 48) {
            pw->routine_3 = 3;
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

/* the step: he moves while the animation marks it */
void pl2d_nml_p02(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr00) {
            pl_rate_add_x(pw);
        }
        pl_char_move(pw);
    }
}

/* the near medium punch: once it hits, the heavy punch alone follows it */
void pl2d_nml_p03(PLW *pw)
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
        if (lev & KEY_HP && !(pw->pl_sw_buff.new & KEY_LEVER)) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pw->atck_level = 2;
            pl_char_set(pw, 3, 32);
            return;
        }
    }
}

/* the kicks, near or far */
void pl2d_nml_k00(PLW *pw)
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
        break;
    case 1:
        if (pw->em_target_dist < 50) {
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

void pl2d_sit_p00(PLW *pw)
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

void pl2d_sit_k00(PLW *pw)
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

/* the Tenma Kuujinkyaku: the kick down at an angle from a forward jump, set by pl2d_jatck_set */
void pl2d_jatck00(PLW *pw)
{
    pw->routine_3++;
    pw->rate_y = -0x4C000;
    if (pw->chr_dir) {
        pw->rate_x = 0x40000;
    } else {
        pw->rate_x = -0x40000;
    }
    pw->rate_gx = 0;
    pw->rate_gy = 0;
    pl2d_jatck01(pw);
}

#pragma auto_inline on
/* it falls once the animation's mark is off */
void pl2d_jatck01(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
    }
    if (land_pos_ck(pw) == 1) {
        pl_land_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

#pragma auto_inline reset

/* the medium kick from a forward jump, with the stick down and high enough, is the Tenma Kuujinkyaku */
void pl2d_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->atck_level == 1 && pw->atck_kind && pw->dir == 1 && pw->atck_lever & KEY_DOWN &&
        pw->land_pos + 64 < pw->disp_pos.yy.w.h) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        pl_char_set(pw, 3, 31);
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

/* the Shun Goku Satsu, level 3 only */
static inline int cmd_syungoku_ck(PLW *pw)
{
    if (btn_aa6dc_check(pw, &pw->command_work[11]) == 1 && super3_ck(pw) == 1 && pl_btn_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 11;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pw->atck_level = 2;
        pl_com_all_clr(pw);
        return 1;
    }
    return 0;
}

/* the dive from above, level 3 only */
static inline int cmd_kaireki_ck(PLW *pw)
{
    if (cmd_6321463214k_check(pw, &pw->command_work[12]) == 1 && super3_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 12;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 2;
        pl_com_all_clr(pw);
        return 1;
    }
    return 0;
}

/* the Tenma Gou Zankuu, in the air */
static inline int cmd_sp_zanku_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 && super_ok_ck2(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 9;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Messatsu Gou Hadou */
static inline int cmd_sp_hadou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_632163214p_check(pw, cw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Messatsu Gou Shoryu */
static inline int cmd_reppa_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[7];

    if (cmd_23623p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Ashura Senkuu forward, by two punches */
static inline int cmd_ashura_f_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[8];

    if (cmd_623p_check(pw, cw) == 1) {
        if (cmd_PP_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 8;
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

/* the Ashura Senkuu forward, by two kicks */
static inline int cmd_ashura_ff_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[16];

    if (cmd_623k_check(pw, cw) == 1) {
        if (cmd_KK_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 8;
            pw->chr_dir = pw->pl_chr_dir;
            pw->dir = pw->chr_dir;
            pw->pl_atck_flag = 0;
            pl_sp_kick(pw, cw);
            pw->atck_kind = 1;
            pw->atck_level = 0;
            return 1;
        }
    }
    return 0;
}

/* the Ashura Senkuu back, by two punches */
static inline int cmd_ashura_b_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[15];

    if (cmd_421p_check(pw, cw) == 1) {
        if (cmd_PP_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 8;
            pw->chr_dir = pw->pl_chr_dir;
            pw->dir = pw->chr_dir ^ 1;
            pw->pl_atck_flag = 0;
            pl_sp_punch(pw, cw);
            pw->atck_kind = 0;
            pw->atck_level = 0;
            return 1;
        }
    }
    return 0;
}

/* the Ashura Senkuu back, by two kicks */
static inline int cmd_ashura_bf_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[17];

    if (cmd_421k_check(pw, cw) == 1) {
        if (cmd_KK_check(pw) != 1) {
            return 0;
        }
        if (pl_sp_ok_ck(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 8;
            pw->chr_dir = pw->pl_chr_dir;
            pw->dir = pw->chr_dir ^ 1;
            pw->pl_atck_flag = 0;
            pl_sp_kick(pw, cw);
            pw->atck_kind = 1;
            pw->atck_level = 0;
            return 1;
        }
    }
    return 0;
}

/* the Gou Shoryuken */
static inline int cmd_syoryu_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Shakunetsu Hadouken */
static inline int cmd_f_hadou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[10];

    if (cmd_63214p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 10;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the teleport, by three punches */
static inline int cmd_utusemi_u_ck(PLW *pw)
{
    if (cmd_22p_check(pw, &pw->command_work[13]) == 1 && cmd_PPP_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 13;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        return 1;
    }
    return 0;
}

/* the teleport, by three kicks */
static inline int cmd_utusemi_d_ck(PLW *pw)
{
    if (cmd_22k_check(pw, &pw->command_work[14]) == 1 && cmd_KKK_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 14;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 18;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel */
static inline int cmd_gc2d_ck(PLW *pw)
{
    if (pw->gc_atck_flag == 1 && cmd_gc_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

void pl2d_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_syungoku_ck(pw)) {
            return;
        }
        if (cmd_kaireki_ck(pw)) {
            return;
        }
        if (cmd_sp_zanku_ck(pw)) {
            return;
        }
        if (cmd_sp_hadou_ck(pw)) {
            return;
        }
        if (cmd_reppa_ck(pw)) {
            return;
        }
        if (cmd_ashura_f_ck(pw)) {
            return;
        }
        if (cmd_ashura_ff_ck(pw)) {
            return;
        }
        if (cmd_ashura_b_ck(pw)) {
            return;
        }
        if (cmd_ashura_bf_ck(pw)) {
            return;
        }
        if (cmd_syoryu_ck(pw)) {
            return;
        }
        if (cmd_f_hadou_ck(pw)) {
            return;
        }
        if (cmd_hadou_ck(pw)) {
            return;
        }
        if (cmd_senpu_ck(pw)) {
            return;
        }
        if (cmd_utusemi_u_ck(pw)) {
            return;
        }
        if (cmd_utusemi_d_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
    if (cmd_gc2d_ck(pw)) {
        return;
    }
}

/* the Gou Hadouken, or the Zankuu Hadouken in the air */
static int cmd_hadou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 1;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 1;
                pl_sp_punch(pw, cw);
                return 1;
            }
        } else if (pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 4;
            pw->pl_atck_flag = 1;
            pl_sp_punch(pw, cw);
            return 1;
        }
    }
    return 0;
}

/* the Tatsumaki Zankuukyaku, on the ground or in the air */
static int cmd_senpu_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[2];

    if (cmd_214k_check(pw, cw) == 1) {
        if (pw->jump_flag == 0) {
            if (pl_sp_ok_ck(pw) == 1) {
                pl_special_set(pw);
                pw->pl_sp_kind = 2;
                pw->chr_dir = pw->pl_chr_dir;
                pw->pl_atck_flag = 1;
                pl_sp_kick(pw, cw);
                return 1;
            }
        } else if (pl_sp_ok_ck2(pw) == 1) {
            pl_special_set(pw);
            pw->pl_sp_kind = 3;
            pw->pl_atck_flag = 1;
            pl_sp_kick(pw, cw);
            return 1;
        }
    }
    return 0;
}

/* whether the computer may go on with the move in pl_sp_kind; for the Ashura Senkuu it also picks the way */
int em2d_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 8:
    case 15:
    case 16:
    case 17:
        pw->pl_atck_flag = 0;
        if (pw->pl_enemy_flag) {
            pw->dir = pw->chr_dir ^ pw->em_dir;
            if (pw->atck_level == 0) {
                pw->atck_kind = 1;
            } else {
                pw->atck_kind = 0;
            }
        }
        return 1;
    case 18:
        pw->pl_atck_flag = 0;
        return 0;
    case 13:
    case 14:
        pw->pl_atck_flag = 0;
    case 0:
    case 2:
        return 1;
    case 1:
    case 10:
        if (pw->pl_shl_cnt == 0) {
            return 1;
        }
        break;
    case 4:
        if (pw->pl_shl_cnt == 0 && pw->jump_flag) {
            return 1;
        }
        break;
    case 3:
        if (pw->jump_flag) {
            return 1;
        }
        break;
    case 5:
        if (pw->pl_shl_cnt == 0) {
            return em_super_ck(pw);
        }
        break;
    case 7:
        return em_super_ck(pw);
    case 9:
        if (pw->pl_shl_cnt == 0 && pw->jump_flag) {
            return em_super_ck(pw);
        }
        break;
    case 11:
        pw->pl_atck_flag = 0;
    case 12:
        return em_super3_ck(pw);
    case 6:
        break;
    }
    return 0;
}

void em2d_special(PLW *pw)
{
    pl2d_special(pw);
}

/* inlined into em2d_special, and kept whole for the special-move table in pldef; kinds 15 to 17 are the Ashura
   Senkuu's other commands */
#pragma auto_inline on
void pl2d_special(PLW *pw)
{
    static void (*pl2d_sp_tbl[19])(PLW *) = {
        pl2d_sp00,
        pl2d_sp01,
        pl2d_sp02,
        pl2d_sp03,
        pl2d_sp04,
        pl2d_sp05,
        pl2d_sp06,
        pl2d_sp07,
        pl2d_sp08,
        pl2d_sp09,
        pl2d_sp0a,
        pl2d_sp0b,
        pl2d_sp12,
        pl2d_sp0d,
        pl2d_sp0e,
        pl2d_sp08,
        pl2d_sp08,
        pl2d_sp08,
        pl2d_sp0c,
    };

    pl2d_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* the Gou Shoryuken */
void pl2d_sp00(PLW *pw)
{
    static void (*pl2d_sp00_tbl[5])(PLW *) = {
        pl2d_sp000,
        pl2d_sp001,
        pl2d_sp002,
        pl2d_sp003,
        pl_suki_move,
    };

    pl2d_sp00_tbl[pw->routine_3](pw);
}

void pl2d_sp000(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x40000;
        pw->rate_y = 0x50000;
        break;
    case 1:
        pw->rate_x = 0x60000;
        pw->rate_y = 0x70000;
        break;
    case 2:
        pw->rate_x = 0x80000;
        pw->rate_y = 0x90000;
        break;
    }
    pw->rate_gx = -0x8000;
    pw->rate_gy = -0x6000;
    rate_x_dir(pw);
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level);
}

/* he leaves the ground as the animation's mark goes off */
void pl2d_sp001(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
    pl_char_move(pw);
}

/* the rise, until he stops moving forward */
void pl2d_sp002(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_x == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl2d_sp003(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, pw->atck_level + 3);
    }
    pl_char_move(pw);
}

/* the Gou Hadouken */
void pl2d_sp01(PLW *pw)
{
    static void (*pl2d_sp01_tbl[3])(PLW *) = {
        pl2d_sp010,
        pl2d_sp011,
        pl_suki_move,
    };

    pl2d_sp01_tbl[pw->routine_3](pw);
}

void pl2d_sp010(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 6);
}

void pl2d_sp011(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl2d_set(pw, 0);
        pw->pl_shl_cnt++;
    }
}

/* the Tatsumaki Zankuukyaku */
void pl2d_sp02(PLW *pw)
{
    static void (*pl2d_sp02_tbl[5])(PLW *) = {
        pl2d_sp020,
        pl2d_sp021,
        pl2d_sp022,
        pl2d_sp023,
        pl2d_suki_sit,
    };

    pl2d_sp02_tbl[pw->routine_3](pw);
}

/* by strength: its speed, and how many turns of the spin before he comes down */
void pl2d_sp020(PLW *pw)
{
    pw->routine_3++;
    pw->jump_flag = 1;
    pw->sit_grd_req = 1;
    ef_jmp_set(pw);
    pw->timer1 = 8;
    pw->rate_y = 0x2EC00;
    pw->rate_gy = -0x6000;
    pw->rate_gx = 0;
    switch (pw->atck_level) {
    case 0:
        pw->rate_x = 0x28000;
        pw->timer0 = 0;
        break;
    case 1:
        pw->rate_x = 0x32000;
        pw->timer0 = 2;
        break;
    case 2:
        pw->rate_x = 0x3C000;
        pw->timer0 = 3;
        break;
    }
    rate_x_dir(pw);
    super_add(pw, 4);
    pl_char_set(pw, 2, 9);
}

/* the rise, for timer1's frames */
void pl2d_sp021(PLW *pw)
{
    pl_rate_add_x(pw);
    pw->disp_pos.yy.l += pw->rate_y;
    if (--pw->timer1 <= 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 10);
    } else {
        pl_char_move(pw);
    }
}

/* the spin; each turn ends at the animation's mark */
void pl2d_sp022(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (--pw->timer0 < 0) {
            pw->routine_3++;
            pw->rate_y = -0x2000;
            pw->rate_gy = -0x6000;
            pl_char_set(pw, 2, 13);
            return;
        }
    }
    pl_rate_add_x(pw);
    pl_char_move(pw);
}

void pl2d_sp023(PLW *pw)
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

/* the Tatsumaki Zankuukyaku in the air */
void pl2d_sp03(PLW *pw)
{
    static void (*pl2d_sp03_tbl[5])(PLW *) = {
        pl2d_sp030,
        pl2d_sp031,
        pl2d_sp032,
        pl2d_sp033,
        pl2d_suki_sit,
    };

    pl2d_sp03_tbl[pw->routine_3](pw);
}

/* Rising, it slows his rise if he is high enough, and adds a push by strength the way he moves (or faces). */
void pl2d_sp030(PLW *pw)
{
    int rate_add;

    rate_add = 0;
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
    pw->timer0 = 2;
    pl_char_set(pw, 2, pw->atck_level + 14);
}

/* landing ends the move */
static inline void pl2d_sp03_land(PLW *pw)
{
    pw->routine_3 = 4;
    pw->jump_flag = 0;
    pl_land_sd(pw);
    land_pos_set(pw);
    ef_gr_set(pw, 0, 0);
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 17);
}

/* two turns of the spin */
void pl2d_sp031(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pl2d_sp03_land(pw);
        return;
    }
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (--pw->timer0 == 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, 13);
            return;
        }
    }
    pl_char_move(pw);
}

void pl2d_sp032(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pl2d_sp03_land(pw);
        return;
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->rate_gy = -0x5000;
        pl_char_set(pw, 0, 51);
    } else {
        pl_char_move(pw);
    }
}

void pl2d_sp033(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl2d_sp03_land(pw);
        return;
    }
    pl_char_move(pw);
}

/* the Zankuu Hadouken, in the air */
void pl2d_sp04(PLW *pw)
{
    static void (*pl2d_sp04_tbl[4])(PLW *) = {
        pl2d_sp040,
        pl2d_sp041,
        pl2d_sp042,
        pl2d_sp043,
    };

    pl2d_sp04_tbl[pw->routine_3](pw);
}

void pl2d_sp040(PLW *pw)
{
    pw->routine_3++;
    pw->rate_gx = 0;
    super_add(pw, 4);
    pl_char_set(pw, 2, pw->atck_level + 18);
}

/* landing ends the move, crouched */
static inline void pl2d_sp04_land(PLW *pw)
{
    pl_land_sd(pw);
    land_pos_set(pw);
    ef_gr_set(pw, 0, 0);
    pw->jump_flag = 0;
    pw->pl_atck_flag = 0;
    pl_to_sit(pw);
}

/* the shots: the animation's mark 2 throws a first one, 1 the last */
void pl2d_sp041(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pl2d_sp04_land(pw);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr01 == 2) {
            pw->trans.chr01 = 0;
            CpSnd_pl_vo_Req(pw, 8);
            CpSnd_pl_vo_Req(pw, 40);
            pshl2d_set(pw, 1);
            pw->pl_shl_cnt++;
        }
        if (pw->trans.chr01 == 1) {
            pw->routine_3++;
            pshl2d_set(pw, 1);
            pw->pl_shl_cnt++;
        }
    }
}

void pl2d_sp042(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pl2d_sp04_land(pw);
    } else if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 0, 51);
    } else {
        pl_char_move(pw);
    }
}

void pl2d_sp043(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pl2d_sp04_land(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the Messatsu Gou Hadou */
void pl2d_sp05(PLW *pw)
{
    static void (*pl2d_sp05_tbl[4])(PLW *) = {
        pl2d_sp050,
        pl2d_sp051,
        pl2d_sp052,
        pl2d_sp053,
    };

    pw->routine_2 = 8;
    pl2d_sp05_tbl[pw->routine_3](pw);
}

void pl2d_sp050(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 24);
}

/* the super's flash, held for timer's frames */
void pl2d_sp051(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->timer = 60;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -45, 48);
    }
    pl_char_move(pw);
}

void pl2d_sp052(PLW *pw)
{
    if (--pw->timer <= 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
        pl_char_set(pw, 2, pw->atck_level + 25);
    } else {
        pl_char_move(pw);
    }
}

/* a shot at each mark of the animation */
void pl2d_sp053(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pshl2d_set(pw, pw->atck_level + 5);
        pw->pl_shl_cnt++;
    }
}

/* the guard cancel: a hop forward */
void pl2d_sp06(PLW *pw)
{
    static void (*pl2d_sp06_tbl[5])(PLW *) = {
        pl2d_sp060,
        pl2d_sp061,
        pl2d_sp062,
        pl2d_sp063,
        pl_suki_move,
    };

    pl2d_sp06_tbl[pw->routine_3](pw);
}

void pl2d_sp060(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0x60000;
    pw->rate_y = 0x70000;
    pw->rate_gx = -0x8000;
    pw->rate_gy = -0x6000;
    rate_x_dir(pw);
    pl_char_set(pw, 2, 47);
}

void pl2d_sp061(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
    pl_char_move(pw);
}

void pl2d_sp062(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_x == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl2d_sp063(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pw->pl_atck_flag = 0;
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 48);
    }
    pl_char_move(pw);
}

/* the Messatsu Gou Shoryu */
void pl2d_sp07(PLW *pw)
{
    static void (*pl2d_sp07_tbl[7])(PLW *) = {
        pl2d_sp070,
        pl2d_sp071,
        pl2d_sp072,
        pl2d_sp073,
        pl2d_sp074,
        pl2d_sp075,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl2d_sp07_tbl[pw->routine_3](pw);
}

void pl2d_sp070(PLW *pw)
{
    pw->routine_3++;
    pw->dir = 1;
    pw->rate_x = 0x80000;
    pw->rate_gx = -0x8000;
    rate_x_dir(pw);
    combo_calc(pw);
    pl_char_set(pw, 2, pw->atck_level + 28);
}

void pl2d_sp071(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -15, 54);
    }
    pl_char_move(pw);
}

/* the rises: the animation's mark 2 starts each of the first ones, a negative mark the last */
void pl2d_sp072(PLW *pw)
{
    /* by level: the last rise's x and y speeds */
    static int pl2d_sp072_tbl[6] = {
        0x80000, 0x80000,
        0xC0000, 0xA0000,
        0xC0000, 0xA0000,
    };

    pl_char_move(pw);
    if (pw->trans.chr01 < 0) {
        pw->routine_3++;
        pw->rate_gx = -0x8000;
        pw->rate_gy = -0x6000;
        pw->rate_x = pl2d_sp072_tbl[pw->atck_level * 2];
        pw->rate_y = pl2d_sp072_tbl[pw->atck_level * 2 + 1];
        rate_x_dir(pw);
        pw->sjump_flag = 1;
        pl_jump_sd(pw);
        pw->sjump_flag = 0;
        ef_jmp_set(pw);
        return;
    }
    if (pw->trans.chr01 == 2) {
        pw->trans.chr01 = 0;
        pw->rate_x = 0x80000;
        pw->rate_gx = -0x8000;
        rate_x_dir(pw);
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
    if (pw->trans.chr01 == 0) {
        if (pw->pl_special_req) {
            pw->pl_special_req = 0;
            super_time_set(pw);
        }
        pl_rate_add_x(pw);
        if (pw->rate_x == 0) {
            pw->rate_x = 0;
            pw->rate_gx = 0;
        }
    }
}

void pl2d_sp073(PLW *pw)
{
    if (pw->rate_x == 0) {
        pw->routine_3++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
    } else if (pw->trans.chr01 == 0) {
        if (pw->jump_flag == 0) {
            pw->jump_flag = 1;
            ef_jmp_set(pw);
        }
        pl_rate_add_y(pw);
    }
    pl_rate_add_x(pw);
    pl_char_move(pw);
}

void pl2d_sp074(PLW *pw)
{
    pl_rate_add_y(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl2d_sp075(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, pw->atck_level + 31);
    } else if (pw->trans.chr01 == 0) {
        pl_char_move(pw);
    }
}

/* the Ashura Senkuu */
void pl2d_sp08(PLW *pw)
{
    static void (*pl2d_sp08_tbl[3])(PLW *) = {
        pl2d_sp080,
        pl2d_sp081,
        pl2d_sp082,
    };

    pl2d_sp08_tbl[pw->routine_3](pw);
}

/* As a guard cancel, the move's kind picks the way he glides: the punch version forward or back, the kick one
   likewise. Punches glide further. */
void pl2d_sp080(PLW *pw)
{
    if (pw->gc_grv_flag) {
        switch (pw->pl_sp_kind) {
        case 16:
            pw->atck_kind = 1;
            pw->dir = 0;
            break;
        case 17:
            pw->atck_kind = 1;
            pw->dir = 1;
            break;
        case 8:
            pw->atck_kind = 0;
            pw->dir = 0;
            break;
        case 15:
            pw->atck_kind = 0;
            pw->dir = 1;
            break;
        }
    }
    pw->routine_3++;
    pw->ori_cancel_disable = 1;
    PL2D_LW(pw)->ashura_flag = 1;
    pw->pl_atck_flag = 0;
    if (pw->atck_kind == 0) {
        pw->rate_x = 0xB8000;
    } else {
        pw->rate_x = 0x80000;
    }
    pw->rate_gx = -0x3000;
    ef_zanzo_set(pw, 3);
    pl_char_set(pw, 2, 34);
}

/* the start, nudged along by the animation's mark */
void pl2d_sp081(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl2d_sp082(pw);
    } else {
        pw->disp_pos.xx.w.h += pw->trans.chr01;
        pl_char_move(pw);
    }
}

/* the glide, dir's way, until it slows or meets the screen's edge */
void pl2d_sp082(PLW *pw)
{
    if (pw->dir == 0) {
        pw->disp_pos.xx.l -= pw->rate_x;
    } else {
        pw->disp_pos.xx.l += pw->rate_x;
    }
    pw->rate_x += pw->rate_gx;
    pw->chr_dir = pw->pl_chr_dir;
    if ((pw->dir == 0 && pw->pl_kabe_flag == 1) || (pw->dir == 1 && pw->pl_kabe_flag == 2)) {
        pw->pl_oshi_prio = 1;
        pl_land_sd(pw);
        pl_to_normal(pw);
    } else if (pw->rate_x <= (pw->atck_kind == 0 ? 0x30000 : 0x24000)) {
        pl_land_sd(pw);
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the Tenma Gou Zankuu */
void pl2d_sp09(PLW *pw)
{
    static void (*pl2d_sp09_tbl[5])(PLW *) = {
        pl2d_sp090,
        pl2d_sp091,
        pl2d_sp092,
        pl2d_sp093,
        pl2d_sp094,
    };

    pw->routine_2 = 8;
    pl2d_sp09_tbl[pw->routine_3](pw);
}

void pl2d_sp090(PLW *pw)
{
    pw->routine_3++;
    pw->pl_guard_req = 1;
    pw->rate_gx = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 35);
}

/* the super's flash at the animation's mark 1, until the mark goes off */
void pl2d_sp091(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
    } else if (pw->trans.chr01 == 1 && pw->pl_special_req == 0) {
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -62, 62);
    }
}

void pl2d_sp092(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->routine_3++;
        pw->timer = 8;
        pshl2d_set(pw, pw->atck_level + 8);
        pw->pl_shl_cnt++;
    }
}

/* landing ends the move, crouched */
static inline void pl2d_sp09_land(PLW *pw)
{
    land_pos_set(pw);
    pw->jump_flag = 0;
    ef_gr_set(pw, 0, 0);
    pl_to_sit(pw);
}

/* held still for timer's frames, then thrown back up by the shot */
void pl2d_sp093(PLW *pw)
{
    if (pw->timer) {
        if (--pw->timer == 0) {
            if (pw->chr_dir == 0) {
                pw->rate_x = 0x10000;
                pw->rate_gx = -0x500;
            } else {
                pw->rate_x = -0x10000;
                pw->rate_gx = 0x500;
            }
            pw->rate_y = 0x74000;
            pw->rate_gy = -0x5000;
        }
        pl_char_move(pw);
    } else {
        pl_jump_sub(pw);
        if (land_pos_ck(pw) == 1) {
            pl2d_sp09_land(pw);
        } else if (pw->trans.seq_type < 0) {
            pw->routine_3++;
            pw->pl_atck_flag = 0;
            pl_char_set(pw, 0, 51);
        } else {
            pl_char_move(pw);
        }
    }
}

void pl2d_sp094(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pl2d_sp09_land(pw);
    }
}

/* the Shakunetsu Hadouken */
void pl2d_sp0a(PLW *pw)
{
    static void (*pl2d_sp0a_tbl[4])(PLW *) = {
        pl2d_sp0a0,
        pl2d_sp0a1,
        pl2d_sp0a2,
        pl_suki_move,
    };

    pl2d_sp0a_tbl[pw->routine_3](pw);
}

void pl2d_sp0a0(PLW *pw)
{
    pw->routine_3++;
    super_add(pw, 4);
    pl_char_set(pw, 2, 37);
}

void pl2d_sp0a1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 38);
    }
    pl_char_move(pw);
}

void pl2d_sp0a2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pshl2d_set(pw, pw->atck_level + 2);
        pw->pl_shl_cnt++;
    }
}

/* the Shun Goku Satsu */
void pl2d_sp0b(PLW *pw)
{
    static void (*pl2d_sp0b_tbl[8])(PLW *) = {
        pl2d_sp0b0,
        pl2d_sp0b1,
        pl2d_sp0b2,
        pl2d_sp0b3,
        pl2d_sp0b4,
        pl2d_sp0b5,
        pl_suki_move,
        pl2d_sp0b7,
    };

    pw->routine_2 = 8;
    pl2d_sp0b_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

void pl2d_sp0b0(PLW *pw)
{
    pw->routine_3++;
    pw->dir = pw->chr_dir;
    pw->pl_atck_flag = 0;
    pw->atck_level = 2;
    combo_calc(pw);
    pl_char_set(pw, 2, 41);
}

void pl2d_sp0b1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -13, 101);
        pw->rate_x = 0x80000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

void pl2d_sp0b2(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->timer1 = 48;
        pw->timer = 4;
        pw->pl_rensya_flag = 1;
    }
    pl_char_move(pw);
}

/* the glide misses */
static inline void pl2d_sp0b3_miss(PLW *pw)
{
    pw->routine_3 = 7;
    pw->timer = 8;
    pl_land_sd(pw);
    pl_char_set(pw, 0, 0);
}

static inline void pl2d_sp0b3_catch(PLW *pw)
{
    pw->routine_3++;
    pw->timer1 = 30;
    pl_char_set(pw, 2, 42);
    ok_catch(pw);
    pl_catch_sd(pw);
}

/* after timer's frames, the glide: a grab, or a miss when timer1 runs out or at the screen's edge */
void pl2d_sp0b3(PLW *pw)
{
    if (--pw->timer1 == 0) {
        pl2d_sp0b3_miss(pw);
    } else if (pw->timer == 0) {
        pl_rate_add_x(pw);
        if ((pw->dir == 0 && pw->pl_kabe_flag == 1) || (pw->dir == 1 && pw->pl_kabe_flag == 2)) {
            pl2d_sp0b3_miss(pw);
        } else if (catch_check(pw, 83) == 1) {
            pl2d_sp0b3_catch(pw);
        } else {
            pl_char_move(pw);
        }
    } else {
        pw->timer--;
    }
}

/* the screen goes dark */
void pl2d_sp0b4(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (--pw->timer1 == 0) {
        pw->routine_3++;
        pw->timer1 = 32;
        pw->timer0 = 12;
        gouki_mp_on();
        pl_char_move(pw);
        CpSnd_pl_vo_Req(em, 23);
    }
}

/* the hits in the dark, timed by the tables, then the last one; a KO with it is his pose */
void pl2d_sp0b5(PLW *pw)
{
    static char sp0b_time_tbl[32] = {
        2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
        4, 4, 4, 4, 4, 4, 4, 4, 8, 8, 16, 8, 8, 8, 16, 4,
    };
    /* which of the two hits each one is */
    static char sp0b_cnt_tbl[32] = {
        0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0,
        0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1,
    };
    PLW *em = pw->vs_player;
    short x;
    short y;

    if (pw->timer1 == 0) {
        if (--pw->timer0 <= 0) {
            pw->routine_3++;
            pl_char_move(pw);
            em->pl_down_flag = 1;
            x = -48 - (Rnd() & 31);
            y = 32 + (Rnd() & 31);
            ef_phit_set(pw, x, y);
            catch_out2(pw, 83);
            gouki_mp_off(em);
            if (em->damage_new < 0) {
                pw->chr_dir = 0;
                pw->routine_0 = 1;
                pw->routine_1 = 4;
                pw->routine_2 = 2;
                pw->routine_3 = 4;
                pw->timer = 60;
                if (pw->gauge_type == 1 && pw->oricom_flag) {
                    pw->sp_gauge = 0;
                    pw->oricom_flag = 0;
                }
                pl_char_set(pw, 2, pw->pl_chr_dir + 50);
                CpSnd_pl_vo_Req(pw, 56);
                PL2D_LW(pw)->ko_mute_flag = 1;
                pls2d_set(pw, 7);
            } else {
                pls2d_set(pw, 8);
                CpSnd_pl_vo_Req(pw, 18);
            }
        }
    } else if (--pw->timer0 == 0) {
        pw->timer1--;
        pw->timer0 = sp0b_time_tbl[pw->timer1];
        x = -48 - (Rnd() & 31);
        y = 32 + (Rnd() & 31);
        ef_phit_set(pw, x, y);
        catch_dm_calc(pw, (short)(sp0b_cnt_tbl[pw->timer1] + 89));
    }
}

void pl2d_sp0b7(PLW *pw)
{
    if (--pw->timer == 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the taunt */
void pl2d_sp0c(PLW *pw)
{
    static void (*pl2d_sp0c_tbl[2])(PLW *) = {
        pl2d_sp0c0,
        pl2d_sp0c1,
    };

    pl2d_sp0c_tbl[pw->routine_3](pw);
}

void pl2d_sp0c0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->pl_atck_flag = 0;
    pl_char_set(pw, 2, 44);
}

/* the screen shakes at the animation's mark */
void pl2d_sp0c1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
            cam_shake_set(1);
        }
        pl_char_move(pw);
    }
}

/* the warp the other way (pl_sp_kind 13), by the same steps */
void pl2d_sp0d(PLW *pw)
{
    pl2d_sp0e(pw);
}

#pragma auto_inline on
/* the warp: he vanishes and drops onto the opponent from above */
void pl2d_sp0e(PLW *pw)
{
    static void (*pl2d_sp0e_tbl[5])(PLW *) = {
        pl2d_sp0e0,
        pl_suki_move,
        pl2d_sp0e2,
        pl2d_sp0e3,
        pl_suki_move,
    };

    pl2d_sp0e_tbl[pw->routine_3](pw);
}

#pragma auto_inline reset

void pl2d_sp0e0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    if (pw->pl_sp_kind == 13) {
        pl_char_set(pw, 2, 52);
    } else {
        pl_char_set(pw, 2, 53);
    }
}

/* high over the opponent, a little behind it */
void pl2d_sp0e2(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    if (pw->pl_sp_kind == 13) {
        pls2d_set(pw, 1);
    } else {
        pls2d_set(pw, 2);
    }
    pl_char_set(pw, 2, 54);
    pw->muteki_flag = 0;
    pw->disp_pos = em->disp_pos;
    pw->disp_pos.yy.w.h = pw->land_pos + 192;
    pw->pl_atck_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    if (pw->chr_dir) {
        pw->disp_pos.xx.w.h -= 16;
    } else {
        pw->disp_pos.xx.w.h += 16;
    }
    pw->chr_dir = pw->pl_chr_dir;
    pw->jump_flag = 1;
    pw->rate_x = 0;
    pw->rate_y = -0x4C000;
    pw->rate_gx = 0;
    pw->rate_gy = -0x5000;
}

/* the drop, held while the animation's mark is on */
void pl2d_sp0e3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add(pw);
    }
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        pl_char_set(pw, 2, 55);
    }
}

/* the Level 3 drop: up out of sight, over the opponent, and down into the ground */
void pl2d_sp12(PLW *pw)
{
    static void (*pl2d_sp12_tbl[7])(PLW *) = {
        pl2d_sp120,
        pl2d_sp121,
        pl2d_sp122,
        pl2d_sp123,
        pl2d_sp124,
        pl2d_sp125,
        pl2d_sp126,
    };

    pw->routine_2 = 8;
    pl2d_sp12_tbl[pw->routine_3](pw);
}

void pl2d_sp120(PLW *pw)
{
    pw->routine_3++;
    pw->muteki_flag = 0;
    pw->atck_level = 2;
    combo_calc(pw);
    pl_char_set(pw, 2, 58);
}

void pl2d_sp121(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 5, 59);
        pw->timer0 = 60;
    }
}

/* after the flash, high over the opponent, a little behind it */
void pl2d_sp122(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->timer1 = 8;
        pw->timer = 4;
        pls2d_set(pw, 6);
        CpSnd_pl_vo_Req(pw, 42);
        pw->disp_pos = em->disp_pos;
        pw->disp_pos.yy.w.h = pw->land_pos + 192;
        pw->chr_dir = pw->pl_chr_dir;
        if (pw->chr_dir) {
            pw->disp_pos.xx.w.h -= 16;
        } else {
            pw->disp_pos.xx.w.h += 16;
        }
        pw->chr_dir = pw->pl_chr_dir;
        pw->jump_flag = 1;
        pw->rate_x = 0;
        pw->rate_y = -0xE4000;
        pw->rate_gx = 0;
        pw->rate_gy = -0x5000;
        pl_char_set(pw, 2, 56);
    }
}

/* kept over the opponent for timer1's frames */
void pl2d_sp123(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (--pw->timer1 <= 0) {
        pw->routine_3++;
        pl_char_move(pw);
    }
    pw->disp_pos = em->disp_pos;
    pw->disp_pos.yy.w.h = pw->land_pos + 192;
    pw->chr_dir = pw->pl_chr_dir;
    if (pw->chr_dir) {
        pw->disp_pos.xx.w.h -= 16;
    } else {
        pw->disp_pos.xx.w.h += 16;
    }
    pw->chr_dir = pw->pl_chr_dir;
}

/* the drop; landing shakes the screen */
void pl2d_sp124(PLW *pw)
{
    pl_char_move(pw);
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->timer0 = 7;
        cam_shake_set(1);
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        ef_gr_set(pw, 0, 0);
        pl_land_sd(pw);
        pl_char_set(pw, 2, 57);
    }
}

/* the blow into the ground, by whether it hit */
void pl2d_sp125(PLW *pw)
{
    if (--pw->timer0 == 0) {
        pw->timer0 = 7;
        cam_shake_set(1);
    }
    pl_char_move(pw);
    pw->routine_3++;
    if (pw->hit_flag == 1) {
        CpSnd_pl_vo_Req(pw, 44);
        pls2d_set(pw, 4);
    } else {
        pls2d_set(pw, 5);
    }
}

void pl2d_sp126(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
            if (pw->hit_flag != 1) {
                pl_char_set(pw, 2, 59);
            }
        }
    }
}

/* the throw */
void pl2d_nage(PLW *pw)
{
    static void (*pl2d_nage_tbl[3])(PLW *) = {
        pl2d_nage0,
        pl2d_nage1,
        pl2d_nage2,
    };

    pl2d_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

/* by nage_status: 0 the punch's, else the kick's */
void pl2d_nage0(PLW *pw)
{
    pw->routine_3++;
    if (pw->nage_status == 0) {
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 45);
    } else {
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 46);
    }
}

void pl2d_nage1(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pw->nage_status == 0) {
            catch_out(pw, 62);
        } else {
            catch_out(pw, 63);
        }
    } else {
        pl_char_move(pw);
    }
}

void pl2d_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the end of a move in the air: crouched once its frames are done */
void pl2d_suki_sit(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else {
        pl_char_move(pw);
    }
}
