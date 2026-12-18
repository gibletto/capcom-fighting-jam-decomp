/* Yun: his win poses, entrances, normal attacks, command checks, special moves and supers, and his throws.
   Each move is a run of steps picked by routine_3 from a table. */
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
#include "efct00.h"
#include "pls2c.h"
#include "pshl2c.h"
#include "pl2c.h"

static void pl2c_win0(PLW *pw);
static void pl2c_win1(PLW *pw);
static void pl2c_win2(PLW *pw);
static void pl2c_win3(PLW *pw);
static void pl2c_appear0(PLW *pw);
static void pl2c_appear1(PLW *pw);
static void pl2c_appear2(PLW *pw);
static void pl2c_nml_p00(PLW *pw);
static void pl2c_nml_p02(PLW *pw);
static void pl2c_nml_p03(PLW *pw);
static void pl2c_nml_p04(PLW *pw);
static void pl2c_nml_p05(PLW *pw);
static void pl2c_nml_p06(PLW *pw);
static void pl2c_nml_p07(PLW *pw);
static void pl2c_nml_k00(PLW *pw);
static void pl2c_nml_k02(PLW *pw);
static void pl2c_nml_k03(PLW *pw);
static void pl2c_nml_k04(PLW *pw);
static void pl2c_nml_k05(PLW *pw);
static void pl2c_nml_k06(PLW *pw);
static void pl2c_sit_p00(PLW *pw);
static void pl2c_sit_p02(PLW *pw);
static void pl2c_sit_k00(PLW *pw);
static void pl2c_sit_k02(PLW *pw);
static void pl2c_jatck00(PLW *pw);
static void pl2c_sp0(PLW *pw);
static void pl2c_sp00(PLW *pw);
static void pl2c_sp01(PLW *pw);
static void pl2c_sp1(PLW *pw);
static void pl2c_sp10(PLW *pw);
static void pl2c_sp11(PLW *pw);
static void pl2c_sp12(PLW *pw);
static void pl2c_sp2(PLW *pw);
static void pl2c_sp20(PLW *pw);
static void pl2c_sp21(PLW *pw);
static void pl2c_sp22(PLW *pw);
static void pl2c_sp23(PLW *pw);
static void pl2c_sp24(PLW *pw);
static void pl2c_sp25(PLW *pw);
static void pl2c_sp26(PLW *pw);
static void pl2c_sp28(PLW *pw);
static void pl2c_sp3(PLW *pw);
static void pl2c_sp30(PLW *pw);
static void pl2c_sp31(PLW *pw);
static void pl2c_sp4(PLW *pw);
static void pl2c_sp40(PLW *pw);
static void pl2c_sp41(PLW *pw);
static void pl2c_sp42(PLW *pw);
static void pl2c_sp43(PLW *pw);
static void pl2c_sp5(PLW *pw);
static void pl2c_sp50(PLW *pw);
static void pl2c_sp51(PLW *pw);
static void pl2c_sp52(PLW *pw);
static void pl2c_sp53(PLW *pw);
static void pl2c_sp54(PLW *pw);
static void pl2c_sp6(PLW *pw);
static void pl2c_sp60(PLW *pw);
static void pl2c_sp61(PLW *pw);
static void pl2c_sp62(PLW *pw);
static void pl2c_sp63(PLW *pw);
static void pl2c_sp7(PLW *pw);
static void pl2c_sp70(PLW *pw);
static void pl2c_sp71(PLW *pw);
static void pl2c_sp8(PLW *pw);
static void pl2c_sp80(PLW *pw);
static void pl2c_sp81(PLW *pw);
static void pl2c_sp82(PLW *pw);
static void pl2c_sp83(PLW *pw);
static void pl2c_sp9(PLW *pw);
static void pl2c_sp90(PLW *pw);
static void pl2c_sp91(PLW *pw);
static void pl2c_sp92(PLW *pw);
static void pl2c_sp93(PLW *pw);
static void pl2c_sp94(PLW *pw);
static void pl2c_sp95(PLW *pw);
static void pl2c_sp96(PLW *pw);
static void pl2c_sp97(PLW *pw);
static void pl2c_sp98(PLW *pw);
static void pl2c_sp99(PLW *pw);
static void pl2c_sp9a(PLW *pw);
static void pl2c_spa(PLW *pw);
static void pl2c_spa0(PLW *pw);
static void pl2c_spa1(PLW *pw);
static void pl2c_spa2(PLW *pw);
static void pl2c_spa3(PLW *pw);
static void pl2c_spc(PLW *pw);
static void pl2c_spc0(PLW *pw);
static void pl2c_spc1(PLW *pw);
static void pl2c_spc2(PLW *pw);
static void pl2c_nage0(PLW *pw);
static void pl2c_nage1(PLW *pw);
static void pl2c_nage2(PLW *pw);

void pl2c_init(PLW *pw)
{
    efct2c_set(pw);
}

void pl2c_win(PLW *pw)
{
    static void (*pl2c_win_tbl[4])(PLW *) = {
        pl2c_win0,
        pl2c_win1,
        pl2c_win2,
        pl2c_win3,
    };

    pl2c_win_tbl[pw->routine_3](pw);
}

static void pl2c_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

static void pl2c_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void pl2c_win2(PLW *pw)
{
    static unsigned char win_chr_tbl[6] = { 0, 1, 2, 3, 4, 5 };

    pw->routine_3++;
    pl_char_set(pw, 0, win_chr_tbl[pw->win_pause_no] + 44);
}

static void pl2c_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl2c_appear(PLW *pw)
{
    static void (*pl2c_appear_tbl[3])(PLW *) = {
        pl2c_appear0,
        pl2c_appear1,
        pl2c_appear2,
    };

    pl2c_appear_tbl[pw->routine_3](pw);
}

/* One of three lines, at random or by the button held; in a mirror match the second side waits a moment. */
static void pl2c_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;
    short rnd_no;

    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pw->routine_3++;
    pw->timer1 = 0;
    rnd_no = Rnd() % 3;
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
    case 3:
    default:
        pw->type = 0;
        break;
    case 1:
    case 4:
        pw->type = 1;
        break;
    case 2:
    case 5:
        pw->type = 2;
        break;
    }
    pw->timer0 = 0;
    pl_char_set(pw, 0, 36);
}

/* the line at the animation's mark, then the pose once it has been said */
static void pl2c_appear1(PLW *pw)
{
    int pl2c_speech_tbl[3] = { 0, 1, 2 };

    if (Sys->wait_appear_flag) {
        return;
    }
    if (pw->timer) {
        pw->timer--;
    } else if (pw->timer1 == 0) {
        pl_char_move(pw);
        if (pw->trans.chr01 == 1) {
            pw->timer1++;
            pw->timer0 = pl_speech(pw, pl2c_speech_tbl[pw->type]);
        }
    } else if (--pw->timer0 == 0) {
        pw->routine_3++;
        pl_char_set(pw, 0, 80);
    } else {
        pl_char_move(pw);
    }
}

static void pl2c_appear2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->pl_appear_end = 0;
        pw->type = 0;
        pw->timer0 = 0;
        pw->timer1 = 0;
        pl_char_set(pw, 0, 0);
    } else {
        pl_char_move(pw);
    }
}

void pl2c_atck(PLW *pw)
{
    static void (*pl2c_np_tbl[8])(PLW *) = {
        pl2c_nml_p00, pl_atck_move, pl2c_nml_p02, pl2c_nml_p03, pl2c_nml_p04, pl2c_nml_p05, pl2c_nml_p06, pl2c_nml_p07,
    };
    static void (*pl2c_nk_tbl[7])(PLW *) = {
        pl2c_nml_k00, pl_atck_move, pl2c_nml_k02, pl2c_nml_k03, pl2c_nml_k04, pl2c_nml_k05, pl2c_nml_k06,
    };
    static void (*pl2c_sp_tbl[3])(PLW *) = { pl2c_sit_p00, pl_atck_move, pl2c_sit_p02 };
    static void (*pl2c_sk_tbl[3])(PLW *) = { pl2c_sit_k00, pl_atck_move, pl2c_sit_k02 };
    static void (*pl2c_jatck_tbl[2])(PLW *) = { pl2c_jatck00, pl_atck_move };

    if (!pw->atck_status) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl2c_np_tbl[pw->routine_3](pw);
        } else {
            pl2c_nk_tbl[pw->routine_3](pw);
        }
    } else if (pw->atck_status == 1) {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl2c_sp_tbl[pw->routine_3](pw);
        } else {
            pl2c_sk_tbl[pw->routine_3](pw);
        }
    } else {
        pw->pl_stand_flag = 0;
        pl2c_jatck_tbl[pw->routine_3](pw);
    }
}

/* The punches, near or far. The light ones can be repeated or followed by the light kick, the medium ones by the
   heavy punch; the heavy one held forward is another blow. */
static void pl2c_nml_p00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 32) {
            pw->routine_3 = 5;
            chr_no = 0;
        } else {
            pw->routine_3 = 5;
            chr_no = 1;
        }
        break;
    case 1:
        pw->routine_3 = 2;
        if (pw->em_target_dist < 48) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            chr_no = 38;
        } else if (pw->em_target_dist < 58) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the medium punch: once it hits, the heavy punch with no direction follows it */
static void pl2c_nml_p02(PLW *pw)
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
            pw->routine_3++;
            pw->hit_flag = 0;
            pl_char_set(pw, 3, 33);
            return;
        }
    }
}

/* and on again with the heavy punch held back, stepping in */
static void pl2c_nml_p03(PLW *pw)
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
        if (lev & KEY_HP && (pw->pl_sw_buff.new & KEY_LEVER) == KEY_BACK) {
            pw->routine_3 = 7;
            pw->hit_flag = 0;
            pw->rate_x = 0x1C0000;
            pw->rate_gx = 0;
            pl_rate_dir_x(pw);
            pls2c_set(pw, 2, 0);
            pl_char_set(pw, 3, 34);
        }
    }
}

static void pl2c_nml_p04(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the light punch: once it hits, the light kick with no direction follows it; or it is repeated */
static void pl2c_nml_p05(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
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
            if (lev & KEY_LK && !(pw->pl_sw_buff.new & KEY_LEVER)) {
                pw->routine_3++;
                pw->hit_flag = 0;
                pl_char_set(pw, 3, 6);
                pw->sit_grd_req = 1;
                return;
            }
        }
        if (pw->trans.chr01 < 0 && pl_rensya(pw) == 1) {
            pw->routine_3 = 0;
            return;
        }
    }
}

/* and on with the medium punch */
static void pl2c_nml_p06(PLW *pw)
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
        if (lev & KEY_MP && !(pw->pl_sw_buff.new & KEY_LEVER)) {
            pw->routine_3 = 4;
            pw->hit_flag = 0;
            pl_atck_nml(pw, 35);
        }
    }
}

/* the step in: a hit lets a special move cancel it for a few frames */
static void pl2c_nml_p07(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    if (pw->hit_flag) {
        pw->hit_flag = 0;
        pw->sp_cancel_cnt = 6;
    }
}

/* The kicks, near or far. The medium one held forward is a hop; near, it marks in dir whether the opponent is in
   the air. */
static void pl2c_nml_k00(PLW *pw)
{
    PLW *em = pw->vs_player;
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
            pw->routine_3 = 2;
            pw->rate_y = 0x40000;
            pw->rate_gy = -0x8000;
            chr_no = 30;
        } else if (pw->em_target_dist < 48) {
            pw->routine_3 = 6;
            pw->sjump_flag = 0;
            chr_no = 8;
            if (em->aerial_timer == 0) {
                pw->dir = 0;
            } else {
                pw->dir = 1;
            }
        } else {
            pw->routine_3 = 6;
            pw->sjump_flag = 0;
            chr_no = 9;
        }
        break;
    case 2:
        if (pw->em_target_dist < 48) {
            pw->routine_3 = 3;
            chr_no = 10;
        } else {
            pw->routine_3 = 3;
            chr_no = 11;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

/* the hop: its speed by the animation's mark; it lands while the other mark is on */
static void pl2c_nml_k02(PLW *pw)
{
    static int pl2c_k02_tbl[4] = { 0, 0xA0000, 0x60000, 0x80000 };

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pw->rate_x = pl2c_k02_tbl[pw->trans.chr00];
        pw->trans.chr00 = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_rate_add_x(pw);
        if (pw->trans.chr01) {
            if (pw->trans.chr01 == 2) {
                pw->trans.chr01 = 1;
                pl_land_sd(pw);
                ef_gr_set(pw, 0, 0);
            }
            pw->jump_flag = 0;
            land_pos_set(pw);
        } else {
            pw->jump_flag = 1;
            pl_rate_add_y(pw);
        }
    }
}

/* a push forward at the animation's mark */
static void pl2c_nml_k03(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->trans.chr00) {
        pw->rate_x = 0x100000;
        pw->trans.chr00 = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_rate_add_x(pw);
    }
}

/* the near heavy kick: up and over once the animation's mark goes off */
static void pl2c_nml_k04(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x10000;
        pw->rate_gx = 0;
        pw->rate_y = 0x38000;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl2c_nml_k05(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 1;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pw->pl_atck_flag = 0;
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
        pl_char_move(pw);
    } else if (pw->trans.chr01 == 0) {
        pl_char_move(pw);
    }
}

/* The medium kick: on a hit it can be jump cancelled. A hit on an opponent on the ground starts its time in the
   air. */
static void pl2c_nml_k06(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_atck_move(pw);
    if (pw->hit_flag && pw->sjump_flag == 1) {
        if (pw->hit_flag == 1 && em->aerial_timer == 0 && pw->dir == 0) {
            em->aerial_timer = 127;
        }
        pw->jump_flag = 1;
        pl_jump_set(pw);
    }
}

/* the crouching punches; the medium one can be followed by the heavy one */
static void pl2c_sit_p00(PLW *pw)
{
    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        pl_atck_nml(pw, 12);
        break;
    case 1:
        pw->routine_3 = 2;
        pl_atck_nml(pw, 13);
        break;
    case 2:
        pl_atck_nml(pw, 14);
        break;
    }
}

/* the crouching medium punch: once it hits, the heavy punch held down follows it */
static void pl2c_sit_p02(PLW *pw)
{
    unsigned short lev;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else if (pw->pl_enemy_flag == 0 && pw->hit_flag) {
        if (pw->chain_sw_buff) {
            lev = pw->chain_sw_buff;
            pw->chain_sw_buff = 0;
        } else {
            lev = pw->pl_sw_buff.on;
        }
        if (lev & KEY_HP && pw->pl_sw_buff.new & KEY_DOWN) {
            pw->routine_3 = 1;
            pw->hit_flag = 0;
            pl_atck_nml(pw, 37);
        }
    }
}

/* the crouching kicks; the heavy one slides */
static void pl2c_sit_k00(PLW *pw)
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
        pw->rate_x = 0x30000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_atck_nml(pw, 17);
        break;
    }
}

/* the slide: its speed by the animation's mark */
static void pl2c_sit_k02(PLW *pw)
{
    static int pl2c_sit_k02_tbl[3] = { 0, 0xA0000, 0x20000 };

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else {
        pw->rate_x = pl2c_sit_k02_tbl[pw->trans.chr00];
        pw->trans.chr00 = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_rate_add_x(pw);
    }
}

/* In the air: the dive kick to its landing, and the light punch on to the heavy one held forward once it hits. */
static void pl2c_jatck00(PLW *pw)
{
    unsigned short sw;

    if (pw->atck_kind) {
        pl_char_move(pw);
        if (pw->trans.chr00 == 0) {
            pl_rate_add(pw);
        }
        if (land_pos_ck(pw) == 1) {
            pw->routine_3++;
            pw->pl_stand_flag = 0;
            land_pos_set(pw);
            pw->jump_flag = 0;
            pw->pl_atck_flag = 0;
            pw->chain_sw_buff = 0;
            pw->pl_touroku_flag = 0;
            pl_com_clr(&pw->sys_com_work[2]);
            pl_to_clr(pw);
            if (pw->sjump_flag == -1) {
                pw->sjump_flag = 0;
                pw->timer = 7;
            } else {
                pw->sjump_flag = 0;
                pw->timer = 0;
            }
            pw->pl_atck_flag = 0;
            pw->rate_x = 0x100000;
            pw->rate_gx = 0;
            pl_rate_dir_x(pw);
            pl_atck_nml(pw, 32);
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
    } else {
        if (pw->atck_level == 0 && pw->hit_flag) {
            if (pw->chain_sw_buff) {
                sw = pw->chain_sw_buff;
            } else {
                sw = pw->pl_sw_buff.on;
            }
            if (sw & KEY_HP && pw->trans.chr00 && (pw->pl_sw_buff.new & KEY_LEVER) == KEY_FORWARD) {
                pw->atck_level = 2;
                pw->hit_flag = 0;
                pl_atck_nml(pw, 36);
                return;
            }
        }
        pl_char_move(pw);
        pl_jump_sub(pw);
        if (land_pos_ck(pw) == 1) {
            pl_land_set(pw);
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
    }
}

/* Jump attacks by direction, button and level. A kick with the stick down forward, high enough, is the dive kick;
   the light punch can be followed by the heavy one. */
void pl2c_jatck_set(PLW *pw)
{
    pw->routine_3 = 3;
    if (pw->atck_kind && pw->dir >= 0 && (pw->atck_lever & (KEY_DOWN | KEY_FORWARD)) == (KEY_DOWN | KEY_FORWARD) &&
        pw->land_pos + 64 < pw->disp_pos.yy.w.h) {
        pw->atck_status = 2;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 5;
        pw->routine_3 = 0;
        pw->rate_gx = 0;
        pw->rate_y = -0x20000;
        pw->rate_gy = -0x4000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x20000;
            break;
        case 1:
            pw->rate_x = 0x40000;
            break;
        case 2:
            pw->rate_x = 0x60000;
            break;
        }
        rate_x_dir(pw);
        pl_atck_nml(pw, 31);
        return;
    }
    if (pw->dir == 0) {
        if (!pw->atck_kind) {
            switch (pw->atck_level) {
            case 0:
                pw->atck_status = 2;
                pw->routine_0 = 1;
                pw->routine_1 = 0;
                pw->routine_2 = 5;
                pw->routine_3 = 0;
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
    } else if (!pw->atck_kind) {
        switch (pw->atck_level) {
        case 0:
            pw->atck_status = 2;
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 5;
            pw->routine_3 = 0;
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

/* the Sourai Rengeki */
static inline int cmd_sp_ren_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[5];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 5;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the Youhou, level 3 only */
static inline int cmd_sp_you_ck(PLW *pw)
{
    if (cmd_214214p_check(pw, &pw->command_work[6]) == 1 && super3_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 6;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 2;
        pl_com_all_clr(pw);
        return 1;
    }
    return 0;
}

/* the Zenpou Tenshin */
static inline int cmd_tensin_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_63214k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 0;
        pl_sp_kick(pw, cw);
        return 1;
    }
    return 0;
}

/* the Tetsuzankou; with two punches, the EX one */
static inline int cmd_tetu_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[0];

    if (cmd_623p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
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

/* the Nishoukyaku; with two kicks, the EX one */
static inline int cmd_nisyou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[12];

    if (cmd_623k_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 12;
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

/* the Zesshou Hohou; with two punches, the EX one */
static inline int cmd_zetu_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_236p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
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

/* the Kobokushi; timer0 marks two punches at once */
static inline int cmd_tora_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[3];

    if (cmd_214p_check(pw, cw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 3;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->timer0 = 1;
        if (!cmd_PP_check(pw)) {
            pw->timer0 = 0;
        }
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* the taunt */
static inline int cmd_provoke_ck(PLW *pw)
{
    if (cmd_start_check(pw) == 1 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 7;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel */
static inline int cmd_gc2c_ck(PLW *pw)
{
    if (pw->gc_atck_flag == 1 && cmd_gc_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 10;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

void pl2c_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_sp_ren_ck(pw)) {
            return;
        }
        if (cmd_sp_you_ck(pw)) {
            return;
        }
        if (cmd_tensin_ck(pw)) {
            return;
        }
        if (cmd_tetu_ck(pw)) {
            return;
        }
        if (cmd_nisyou_ck(pw)) {
            return;
        }
        if (cmd_zetu_ck(pw)) {
            return;
        }
        if (cmd_tora_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
    if (cmd_gc2c_ck(pw)) {
        return;
    }
}

/* Whether the computer may go on with the move in pl_sp_kind. It picks the level of the Tetsuzankou and the
   Nishoukyaku, which also stands in for kind 2, and plays the supers it has no command for as their nearest. */
int em2c_special_ck(PLW *pw)
{
    if (pw->jump_flag) {
        return 0;
    }
    switch (pw->pl_sp_kind) {
    case 7:
        pw->pl_atck_flag = 0;
        return 1;
    case 4:
        return 1;
    case 3:
        pw->timer0 = 0;
        return 1;
    case 0:
    case 1:
        pw->atck_level = Rnd() & 3;
        em_es_checker(pw);
        return 1;
    case 2:
    case 12:
        pw->pl_sp_kind = 12;
        pw->atck_level = Rnd() & 3;
        em_es_checker(pw);
        return 1;
    case 11:
        pw->timer0 = 1;
        pw->pl_sp_kind = 3;
        return 1;
    case 5:
    case 9:
        pw->pl_sp_kind = 5;
        return em_super_ck(pw);
    case 6:
    case 8:
        pw->pl_sp_kind = 6;
        return em_super3_ck(pw);
    }
    return 0;
}

void em2c_special(PLW *pw)
{
    pl2c_special(pw);
}

/* inlined into em2c_special; kind 11 is the Kobokushi by two punches */
#pragma auto_inline on
void pl2c_special(PLW *pw)
{
    static void (*pl2c_sp_tbl[13])(PLW *) = {
        pl2c_sp0,
        pl2c_sp1,
        pl2c_sp2,
        pl2c_sp3,
        pl2c_sp4,
        pl2c_sp5,
        pl2c_sp6,
        pl2c_sp7,
        pl2c_sp8,
        pl2c_sp9,
        pl2c_spa,
        pl2c_sp3,
        pl2c_spc,
    };

    pl2c_sp_tbl[pw->pl_sp_kind](pw);
}
#pragma auto_inline reset

/* the Tetsuzankou */
static void pl2c_sp0(PLW *pw)
{
    static void (*pl2c_sp0_tbl[3])(PLW *) = {
        pl2c_sp00,
        pl2c_sp01,
        pl_suki_move,
    };

    pl2c_sp0_tbl[pw->routine_3](pw);
}

static void pl2c_sp00(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->rate_gx = 0;
    em->aerial_timer = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 44);
        ef_sp33_set(pw, -29, 51);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 15);
    }
}

/* the steps in by the animation's marks; mark 2's by the level */
static void pl2c_sp01(PLW *pw)
{
    static int pl2c_sp01_tbl[8] = { 0, 0x100000, 0x2B0000, 0xC0000, 0xB0000, 0x180000, 0, 0 };

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr00 == 2) {
            switch (pw->atck_level) {
            case 0:
                pw->rate_x = 0x100000;
                break;
            case 1:
                pw->rate_x = 0x1A0000;
                break;
            case 2:
                pw->rate_x = 0x240000;
                break;
            case 3:
                pw->rate_x = 0x330000;
                break;
            }
        } else {
            pw->rate_x = pl2c_sp01_tbl[pw->trans.chr00];
        }
        pw->trans.chr00 = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_rate_add_x(pw);
    }
}

/* the Zesshou Hohou */
static void pl2c_sp1(PLW *pw)
{
    static void (*pl2c_sp1_tbl[4])(PLW *) = {
        pl2c_sp10,
        pl2c_sp11,
        pl2c_sp12,
        pl_suki_move,
    };

    pl2c_sp1_tbl[pw->routine_3](pw);
}

static void pl2c_sp10(PLW *pw)
{
    pw->routine_3++;
    pw->super_cancel_disable = 1;
    pw->rate_gx = 0;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 40);
        ef_sp33_set(pw, -29, 51);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 3);
    }
}

/* a step in at the animation's mark, then a hop as the other mark ends; it may hit twice */
static void pl2c_sp11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->rate_x = 0xC0000;
        pw->trans.chr00 = 0;
        pl_rate_dir_x(pw);
    }
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->hit_flag = 0;
        pw->timer0 = 2;
        pw->jump_flag = 1;
        pw->rate_gx = 0;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x50000;
            pw->rate_y = 0x20000;
            pw->rate_gy = -0x3000;
            break;
        case 1:
            pw->rate_x = 0x70000;
            pw->rate_y = 0x20000;
            pw->rate_gy = -0x2800;
            break;
        case 2:
            pw->rate_x = 0x90000;
            pw->rate_y = 0x20000;
            pw->rate_gy = -0x2400;
            break;
        case 3:
            pw->rate_x = 0xB0000;
            pw->rate_y = 0x20000;
            pw->rate_gy = -0x2000;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
}

/* the hop: after timer0 hits it hits no more */
static void pl2c_sp12(PLW *pw)
{
    if (pw->hit_flag) {
        if (--pw->timer0 <= 0) {
            pw->no_hit_flag = 1;
        } else {
            pw->hit_flag = 0;
        }
    }
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pw->pl_atck_flag = 0;
        ef_gr_set(pw, 0, 0);
        pw->trans.chr_cnt = 1;
        pl_char_move(pw);
    } else if (pw->trans.chr01 == 0) {
        pl_char_move(pw);
    }
}

/* Kind 2, kicks up: no command sets it, and the computer's is played as kind 12. The light one is a single kick,
   from its fifth step; the EX one slides in first and hits up to timer0 times. */
static void pl2c_sp2(PLW *pw)
{
    static void (*pl2c_sp2_tbl[9])(PLW *) = {
        pl2c_sp20,
        pl2c_sp21,
        pl2c_sp22,
        pl2c_sp23,
        pl2c_sp24,
        pl2c_sp25,
        pl2c_sp26,
        pl_suki_move,
        pl2c_sp28,
    };

    pl2c_sp2_tbl[pw->routine_3](pw);
}

static void pl2c_sp20(PLW *pw)
{
    switch (pw->atck_level) {
    case 0:
        pw->routine_3 = 4;
        break;
    case 1:
        pw->routine_3++;
        break;
    case 2:
        pw->routine_3++;
        break;
    case 3:
        pw->rate_x = 0x50000;
        pw->rate_gx = 0;
        rate_x_dir(pw);
        pw->routine_3 = 8;
        break;
    }
    if (pw->atck_level == 3) {
        especial_calc(pw);
        pl_char_set(pw, 2, 45);
        ef_sp33_set(pw, -25, 50);
    } else {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 6);
    }
}

/* the EX one's hits: after timer0 of them it hits no more */
static inline void pl2c_sp2_hit_ck(PLW *pw)
{
    if (pw->atck_level == 3 && pw->hit_flag && pw->timer0) {
        pw->timer0--;
        if (pw->timer0 == 0) {
            pw->no_hit_flag = 1;
        } else {
            pw->hit_flag = 0;
        }
    }
}

/* the jump up as the animation's mark goes off */
static void pl2c_sp21(PLW *pw)
{
    pl_char_move(pw);
    pl2c_sp2_hit_ck(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x200000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_rate_add_x(pw);
        pw->rate_gy = -0x6000;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0;
            pw->rate_y = 0x50000;
            break;
        case 1:
            pw->rate_x = 0x10000;
            pw->rate_y = 0x70000;
            break;
        case 2:
            pw->rate_x = 0x20000;
            pw->rate_y = 0x90000;
            break;
        case 3:
            pw->rate_x = 0x20000;
            pw->rate_y = 0x90000;
            break;
        }
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl2c_sp22(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 42);
        } else {
            pl_char_set(pw, 2, pw->atck_level + 9);
        }
    } else {
        pl2c_sp2_hit_ck(pw);
        pl_char_move(pw);
    }
}

static void pl2c_sp23(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 7;
        pw->jump_flag = 0;
        pw->scr_stop_req = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        if (pw->atck_level == 3) {
            pl_char_set(pw, 2, 43);
        } else {
            pl_char_set(pw, 2, pw->atck_level + 12);
        }
    } else {
        pl_char_move(pw);
    }
}

/* the light one's kick, straight up */
static void pl2c_sp24(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->rate_x = 0x200000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_rate_add_x(pw);
        pw->jump_flag = 1;
        pw->rate_x = 0;
        pw->rate_y = 0x50000;
        pw->rate_gy = -0x8000;
    }
}

static void pl2c_sp25(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 9);
    } else {
        pl_char_move(pw);
    }
}

static void pl2c_sp26(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the EX one's slide in, then on to the kicks */
static void pl2c_sp28(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pl_rate_add_x(pw);
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3 = 1;
        pw->hit_flag = 0;
        pw->timer0 = 3;
        pl_char_set(pw, 2, 41);
    }
}

/* the Kobokushi; timer0 marks the one by two punches */
static void pl2c_sp3(PLW *pw)
{
    static void (*pl2c_sp3_tbl[2])(PLW *) = {
        pl2c_sp30,
        pl2c_sp31,
    };

    pl2c_sp3_tbl[pw->routine_3](pw);
}

static void pl2c_sp30(PLW *pw)
{
    pw->routine_3++;
    pls2c_set(pw, 2, 0);
    pshl2c_set(pw, 2);
    if (pw->timer0 == 0) {
        super_add(pw, 4);
        pl_char_set(pw, 2, pw->atck_level + 18);
    } else {
        pl_char_set(pw, 2, 21);
    }
}

/* the stamp at the animation's mark 1 */
static void pl2c_sp31(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type == 1) {
        pw->trans.seq_type = 0;
        cam_shake_set(0);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the Zenpou Tenshin */
static void pl2c_sp4(PLW *pw)
{
    static void (*pl2c_sp4_tbl[5])(PLW *) = {
        pl2c_sp40,
        pl2c_sp41,
        pl2c_sp42,
        pl2c_sp43,
        pl_suki_move,
    };

    pl2c_sp4_tbl[pw->routine_3](pw);
}

static void pl2c_sp40(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 29);
}

/* the grab at the animation's mark; a miss goes to its own end */
static void pl2c_sp41(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->pl_atck_flag = 0;
        pw->trans.chr01 = 0;
        if (catch_check(pw, 47) == 1) {
            pw->routine_3++;
            super_add(pw, 8);
            ok_catch(pw);
            pl_catch_sd(pw);
            CpSnd_pl_vo_Req(pw, 8);
            catch_hosei1(pw);
        } else {
            pw->routine_3 = 4;
            pl_char_set(pw, 2, 30);
        }
    }
}

/* the throw over, landing him facing the other way */
static void pl2c_sp42(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->dm_chr_dir_fix = 1;
        catch_out(pw, 47);
        dm_cnt_calc(pw, em);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_move(pw);
    } else {
        pl_char_move(pw);
        catch_hosei1(pw);
    }
}

static void pl2c_sp43(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the Sourai Rengeki */
static void pl2c_sp5(PLW *pw)
{
    static void (*pl2c_sp5_tbl[6])(PLW *) = {
        pl2c_sp50,
        pl2c_sp51,
        pl2c_sp52,
        pl2c_sp53,
        pl2c_sp54,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl2c_sp5_tbl[pw->routine_3](pw);
}

static void pl2c_sp50(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 23);
}

/* the super's flash */
static void pl2c_sp51(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -20, 68);
    }
    pl_char_move(pw);
}

static void pl2c_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->rate_x = 0x140000;
        pw->rate_gx = 0;
    }
}

/* the blows, stepping by the animation's marks, then up */
static void pl2c_sp53(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
        return;
    }
    if (pw->trans.chr00 == 1) {
        pw->trans.chr00 = 0;
        pl_rate_dir_x(pw);
    } else if (pw->trans.chr00 == 2) {
        pw->trans.chr00 = 0;
        pw->rate_x = -0x290000;
        pw->rate_gx = 0;
        pl_rate_dir_x(pw);
    }
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x60000;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x4000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
}

static void pl2c_sp54(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 26);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else {
        if (pw->trans.seq_type < 0) {
            pw->rate_x = 0x40000;
            pw->rate_gx = 0;
            if (pw->chr_dir == 0) {
                pw->rate_x = -pw->rate_x;
            }
        }
        pl_char_move(pw);
    }
}

/* the Youhou */
static void pl2c_sp6(PLW *pw)
{
    static void (*pl2c_sp6_tbl[4])(PLW *) = {
        pl2c_sp60,
        pl2c_sp61,
        pl2c_sp62,
        pl2c_sp63,
    };

    pw->routine_2 = 8;
    pl2c_sp6_tbl[pw->routine_3](pw);
}

static void pl2c_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->atck_level = 0;
    combo_calc(pw);
    pl_char_set(pw, 2, 28);
}

/* the super's flash */
static void pl2c_sp61(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -16, 72);
    }
    pl_char_move(pw);
}

static void pl2c_sp62(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->rate_x = 0x140000;
        pw->rate_gx = 0;
    }
}

/* a step at each of the animation's marks */
static void pl2c_sp63(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        em->tobi_dm_cnt = 0;
        pl_to_normal(pw);
    } else if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pl_rate_dir_x(pw);
    }
}

/* the taunt */
static void pl2c_sp7(PLW *pw)
{
    static void (*pl2c_sp7_tbl[2])(PLW *) = {
        pl2c_sp70,
        pl2c_sp71,
    };

    pl2c_sp7_tbl[pw->routine_3](pw);
}

static void pl2c_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 0);
}

/* one of two lines at the animation's mark, at random or by the button held */
static void pl2c_sp71(PLW *pw)
{
    short rnd_no;

    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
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
                CpSnd_pl_vo_Req(pw, 16);
                break;
            case 1:
            case 3:
            case 5:
                CpSnd_pl_vo_Req(pw, 17);
                break;
            }
        }
    }
}

/* kind 8, a super with his shot: no command sets it, and the computer's is played as kind 6 */
static void pl2c_sp8(PLW *pw)
{
    static void (*pl2c_sp8_tbl[5])(PLW *) = {
        pl2c_sp80,
        pl2c_sp81,
        pl2c_sp82,
        pl2c_sp83,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl2c_sp8_tbl[pw->routine_3](pw);
}

static void pl2c_sp80(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 31);
}

/* the super's flash */
static void pl2c_sp81(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 32, 96);
    }
    pl_char_move(pw);
}

static void pl2c_sp82(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pshl2c_set(pw, 0);
    }
}

/* till the shot is gone */
static void pl2c_sp83(PLW *pw)
{
    if (pw->pl_shl_adrs == 0) {
        pw->routine_3++;
    }
}

/* kind 9, a dive that throws on a hit: no command sets it, and the computer's is played as kind 5 */
static void pl2c_sp9(PLW *pw)
{
    static void (*pl2c_sp9_tbl[12])(PLW *) = {
        pl2c_sp90,
        pl2c_sp91,
        pl2c_sp92,
        pl2c_sp93,
        pl2c_sp94,
        pl2c_sp95,
        pl2c_sp96,
        pl2c_sp97,
        pl2c_sp98,
        pl2c_sp99,
        pl2c_sp9a,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl2c_sp9_tbl[pw->routine_3](pw);
}

static void pl2c_sp90(PLW *pw)
{
    pw->routine_3++;
    pw->atck_level = 2;
    combo_calc(pw);
    pl_char_set(pw, 2, 32);
}

/* the super's flash */
static void pl2c_sp91(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, -20, 9);
    }
    pl_char_move(pw);
}

static void pl2c_sp92(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
        pw->rate_gx = 0;
        pw->rate_y = 0;
        pw->rate_gy = -0x8000;
        pw->rate_x = 0x40000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        CpSnd_pl_vo_Req(pw, 11);
    }
}

/* down till it hits, is guarded or lands */
static void pl2c_sp93(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (pw->hit_flag < 0) {
        pw->routine_3++;
        pw->rate_x = -0x30000;
        pw->rate_gx = 0;
        pw->rate_y = 0x60000;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_char_set(pw, 2, 33);
        return;
    }
    if (pw->hit_flag == 1) {
        pw->routine_3 = 6;
        ok_catch(pw);
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        em->jump_flag = 0;
        em->pl_down_flag = 0;
        em->pl_stand_flag = 0;
        pshl2c_set(pw, 1);
        pls2c_set(pw, 5, 0);
        CpSnd_pl_vo_Req(pw, 31);
        pl_char_set(pw, 2, 35);
        catch_hosei0(pw);
        return;
    }
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->routine_3 = 5;
        pl_char_set(pw, 2, 34);
    }
}

/* bounced off a guard */
static void pl2c_sp94(PLW *pw)
{
    pl_char_move(pw);
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_char_set(pw, 2, 34);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

static void pl2c_sp95(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

/* the throw: once his shot is down */
static void pl2c_sp96(PLW *pw)
{
    if (pw->pl_shl_adrs->disp_pos.yy.w.h == pw->land_pos) {
        pw->routine_3++;
    }
}

static void pl2c_sp97(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type == 1) {
        pw->trans.seq_type = 0;
        catch_out(pw, 75);
    }
    if (pw->trans.chr01 == 1) {
        pw->routine_3++;
        pw->rate_x = -0x30000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
}

static void pl2c_sp98(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pl_rate_add_x(pw);
    } else {
        pw->routine_3++;
    }
}

static void pl2c_sp99(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 1) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x80000;
        pw->rate_gx = 0;
        pw->rate_y = 0x80000;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
    }
}

static void pl2c_sp9a(PLW *pw)
{
    if (pw->trans.chr01) {
        pl_char_move(pw);
    }
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* kind 10, the guard cancel: a kick up */
static void pl2c_spa(PLW *pw)
{
    static void (*pl2c_spa_tbl[5])(PLW *) = {
        pl2c_spa0,
        pl2c_spa1,
        pl2c_spa2,
        pl2c_spa3,
        pl_suki_move,
    };

    pl2c_spa_tbl[pw->routine_3](pw);
}

static void pl2c_spa0(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 2, 36);
}

static void pl2c_spa1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pw->rate_x = 0x200000;
        pw->rate_gx = 0;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
        }
        pl_rate_add_x(pw);
        pw->rate_gy = -0x6000;
        pw->rate_x = 0x10000;
        pw->rate_y = 0x70000;
        if (pw->chr_dir == 0) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
    }
}

static void pl2c_spa2(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_y < 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, 37);
    } else {
        pl_char_move(pw);
    }
}

static void pl2c_spa3(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 2, 38);
    } else {
        pl_char_move(pw);
    }
}

/* the Nishoukyaku: a jump up and forward by the level */
static void pl2c_spc(PLW *pw)
{
    static void (*pl2c_spc_tbl[4])(PLW *) = {
        pl2c_spc0,
        pl2c_spc1,
        pl2c_spc2,
        pl_suki_move,
    };

    pl2c_spc_tbl[pw->routine_3](pw);
}

static void pl2c_spc0(PLW *pw)
{
    pw->routine_3++;
    if (pw->atck_level == 3) {
        especial_calc(pw);
        ef_sp33_set(pw, -25, 50);
    } else {
        super_add(pw, 4);
    }
    pl_char_set(pw, 2, pw->atck_level + 46);
}

static void pl2c_spc1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        switch (pw->atck_level) {
        case 0:
            pw->rate_x = 0x40000;
            pw->rate_gx = 0;
            pw->rate_y = 0x50000;
            pw->rate_gy = -0x5000;
            break;
        case 1:
            pw->rate_x = 0x50000;
            pw->rate_gx = 0;
            pw->rate_y = 0x60000;
            pw->rate_gy = -0x5000;
            break;
        case 2:
            pw->rate_x = 0x60000;
            pw->rate_gx = 0;
            pw->rate_y = 0x70000;
            pw->rate_gy = -0x5000;
            break;
        case 3:
            pw->rate_x = 0x50000;
            pw->rate_gx = 0;
            pw->rate_y = 0x80000;
            pw->rate_gy = -0x5000;
            break;
        }
        rate_x_dir(pw);
    }
}

/* the landing, as from a jump */
static void pl2c_spc2(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pw->hit_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 17);
    } else {
        pl_char_move(pw);
    }
}

/* The throws: nage_status 0 throws over his back; otherwise a hold, hitting at each of the animation's marks until
   the opponent is out of strength or breaks out. */
void pl2c_nage(PLW *pw)
{
    static void (*pl2c_nage_tbl[3])(PLW *) = {
        pl2c_nage0,
        pl2c_nage1,
        pl2c_nage2,
    };

    pl2c_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

static void pl2c_nage0(PLW *pw)
{
    pw->routine_3++;
    if (pw->nage_status == 0) {
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 1);
    } else {
        pl_char_set(pw, 2, 2);
        pw->timer = 180;
        pw->timer0 = 0;
        pw->timer1 = 0;
    }
}

static void pl2c_nage1(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (pw->nage_status == 0) {
            pw->routine_3++;
            catch_out(pw, 48);
            em->catch_out_flag = 0;
        } else {
            if (pw->timer0 == 0) {
                pw->timer0 = 1;
                catch_dm_calc3(pw, 98);
            } else {
                catch_dm_calc3(pw, 99);
            }
            ef_phit_set(pw, -59, 50);
            if (em->damage_new <= 0 || pw->timer1) {
                pw->routine_3++;
                catch_out(pw, 49);
                em->catch_out_flag = 0;
            }
        }
    }
    if (pw->nage_status) {
        pl_furi_check(pw);
        if (pl_nige_check(pw, em) == 1) {
            pw->timer1 = 1;
        }
    }
    pl_char_move(pw);
}

static void pl2c_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->nage_status == 0) {
            pw->chr_dir ^= 1;
        }
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
