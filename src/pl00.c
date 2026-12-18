/* Ryu: his win poses and entrance, normal attacks, command checks, special moves and supers, and his
   throw. Each move is a run of steps picked by routine_3 from a table. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "plsub0.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "eft.h"
#include "set.h"
#include "check.h"
#include "pls00.h"
#include "pshl00.h"
#include "pl00.h"

static void pl00_appear0(PLW *pw);
static void pl00_appear1(PLW *pw);
static void pl00_appear2(PLW *pw);
static int cmd_senpu_ck(PLW *pw);

void pl00_init(void)
{
}

void pl00_win(PLW *pw)
{
    static void (*pl00_win_tbl[])(PLW *) = {
        pl00_win0,
        pl00_win1,
        pl00_win2,
        pl00_win3,
    };

    pl00_win_tbl[pw->routine_3](pw);
}

void pl00_win0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 0);
}

void pl00_win1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl00_win2(PLW *pw)
{
    pw->routine_3++;
    pl_char_set(pw, 0, pw->win_pause_no + 44);
}

void pl00_win3(PLW *pw)
{
    score_wait_wait(pw);
}

void pl00_appear(PLW *pw)
{
    static void (*pl00_appear_tbl[])(PLW *) = {
        pl00_appear0,
        pl00_appear1,
        pl00_appear2,
    };

    pl00_appear_tbl[pw->routine_3](pw);
}

static void pl00_appear0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer = 0;
    if (pw->pl_type == em->pl_type && pw->pl_id) {
        pw->timer = 30;
    }
    pl_char_set(pw, 0, 36);
}

static void pl00_appear1(PLW *pw)
{
    if (Sys->wait_appear_flag == 0 && --pw->timer < 0) {
        pw->routine_3++;
        pl_speech(pw, 1);
        pl_char_move(pw);
    }
}

static void pl00_appear2(PLW *pw)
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

void pl00_atck(PLW *pw)
{
    static void (*pl00_np_tbl[])(PLW *) = {
        pl00_nml_p00,
        pl_atck_move,
        pl00_nml_p02,
        pl00_nml_p03,
    };
    static void (*pl00_nk_tbl[])(PLW *) = {
        pl00_nml_k00,
        pl_atck_move,
        pl00_nml_k02,
        pl00_nml_k03,
    };
    static void (*pl00_sp_tbl[])(PLW *) = {
        pl00_sit_p00,
        pl_atck_move,
    };
    static void (*pl00_sk_tbl[])(PLW *) = {
        pl00_sit_k00,
        pl_atck_move,
    };

    if (pw->atck_status == 0) {
        pw->pl_stand_flag = 0;
        if (pw->atck_kind == 0) {
            pl00_np_tbl[pw->routine_3](pw);
        } else {
            pl00_nk_tbl[pw->routine_3](pw);
        }
    } else {
        pw->pl_stand_flag = 1;
        if (pw->atck_kind == 0) {
            pl00_sp_tbl[pw->routine_3](pw);
        } else {
            pl00_sk_tbl[pw->routine_3](pw);
        }
    }
}

void pl00_nml_p00(PLW *pw)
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
            chr_no = 30;
            pw->rate_x = 0x60000;
            pw->rate_gx = -0xC000;
            rate_x_dir(pw);
        } else if (pw->em_target_dist < 46) {
            chr_no = 2;
        } else {
            chr_no = 3;
        }
        break;
    case 2:
        if (pw->atck_lever & KEY_FORWARD) {
            pw->routine_3 = 2;
            chr_no = 33;
            pw->rate_x = 0xB2000;
            pw->rate_gx = -0xF000;
            rate_x_dir(pw);
        } else if (pw->em_target_dist < 58) {
            chr_no = 4;
        } else {
            chr_no = 5;
        }
        break;
    }
    pl_atck_nml(pw, chr_no);
}

void pl00_nml_p02(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl00_nml_p03(PLW *pw)
{
    pl_rate_add_x(pw);
    pl_char_move(pw);
    if (pw->chr_dir) {
        if (pw->rate_x <= 0) {
            pw->routine_3 = 1;
        }
    } else if (pw->rate_x >= 0) {
        pw->routine_3 = 1;
    }
}

void pl00_nml_k00(PLW *pw)
{
    int chr_no;

    pw->routine_3++;
    switch (pw->atck_level) {
    case 0:
        if (pw->em_target_dist < 48) {
            pl_atck_nml(pw, 6);
            pw->sit_grd_req = 1;
            return;
        }
        chr_no = 7;
        break;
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

void pl00_nml_k02(PLW *pw)
{
    if (pw->trans.chr01 == 1) {
        pl_char_move(pw);
    } else {
        pw->jump_flag = 1;
        pl_jump_sub(pw);
        if (land_pos_ck(pw) == 0) {
            pl_char_move(pw);
        } else {
            pw->routine_3++;
            land_pos_set(pw);
            pw->jump_flag = 0;
            ef_gr_set(pw, 0, 0);
            pw->pl_atck_flag = 0;
            pl_char_set(pw, 3, 32);
        }
    }
}

void pl00_nml_k03(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

void pl00_sit_p00(PLW *pw)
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

void pl00_sit_k00(PLW *pw)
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

void pl00_jatck_set(PLW *pw)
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

/* Shin Shoryuken: level 3 only */
static inline int cmd_sp_syoryu_ck(PLW *pw)
{
    if (cmd_23623k_check(pw, &pw->command_work[10]) == 1 && super3_ck(pw) == 1 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 10;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 2;
        pl_com_all_clr(pw);
        return 1;
    }
    return 0;
}

/* Shinkuu Hadouken */
static inline int cmd_sp_hadou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[4];

    if (cmd_236236p_check(pw, cw) == 1 && super_ck(pw) == 1 && pw->pl_shl_cnt == 0 && super_ok_ck(pw) == 1) {
        pl_super_set(pw);
        pw->pl_sp_kind = 4;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        combo_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* Shoryuken */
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

/* Shakunetsu Hadouken */
static inline int cmd_fire_hadou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[9];

    if (cmd_41236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 9;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pl_sp_punch(pw, cw);
        return 1;
    }
    return 0;
}

/* Hadouken */
static inline int cmd_hadou_ck(PLW *pw)
{
    COM_WORK *cw = &pw->command_work[1];

    if (cmd_236p_check(pw, cw) == 1 && pw->pl_shl_cnt == 0 && pl_sp_ok_ck(pw) == 1) {
        pl_special_set(pw);
        pw->pl_sp_kind = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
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
        pw->pl_sp_kind = 6;
        pw->pl_atck_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        return 1;
    }
    return 0;
}

/* the guard cancel */
static inline int cmd_gc00_ck(PLW *pw)
{
    if (pw->gc_atck_flag == 1 && cmd_gc_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        pw->pl_sp_kind = 7;
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_atck_flag = 1;
        pw->atck_level = 1;
        pl_gc_set(pw);
        return 1;
    }
    return 0;
}

void pl00_special_ck(PLW *pw)
{
    if (pw->gc_grv_flag == 0) {
        if (cmd_sp_syoryu_ck(pw)) {
            return;
        }
        if (cmd_sp_hadou_ck(pw)) {
            return;
        }
        if (cmd_syoryu_ck(pw)) {
            return;
        }
        if (cmd_fire_hadou_ck(pw)) {
            return;
        }
        if (cmd_hadou_ck(pw)) {
            return;
        }
        if (cmd_senpu_ck(pw)) {
            return;
        }
    }
    if (cmd_provoke_ck(pw)) {
        return;
    }
    if (cmd_gc00_ck(pw)) {
        return;
    }
}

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

int em00_special_ck(PLW *pw)
{
    switch (pw->pl_sp_kind) {
    case 0:
    case 2:
        if (pw->jump_flag) {
            break;
        }
        return 1;
    case 1:
    case 9:
        if (pw->jump_flag || pw->pl_shl_cnt) {
            break;
        }
        return 1;
    case 6:
        pw->pl_atck_flag = 0;
    case 8:
        return 0;
    case 3:
        if (pw->jump_flag == 0) {
            break;
        }
        return 1;
    case 4:
        if (pw->jump_flag || pw->pl_shl_cnt) {
            break;
        }
        return em_super_ck(pw);
    case 5:
        pw->pl_sp_kind = 10;
        if (pw->jump_flag) {
            break;
        }
        return em_super_ck(pw);
    case 10:
        if (pw->jump_flag) {
            break;
        }
        return em_super3_ck(pw);
    }
    return 0;
}

void em00_special(PLW *pw)
{
    pl00_special(pw);
}

/* inlined into em00_special, and kept whole for the special-move table in pldef */
#pragma auto_inline on
void pl00_special(PLW *pw)
{
    static void (*pl00_sp_tbl[])(PLW *) = {
        pl00_sp0,
        pl00_sp1,
        pl00_sp2,
        pl00_sp3,
        pl00_sp4,
        pl00_sp5,
        pl00_sp6,
        pl00_sp7,
        pl00_sp8,
        pl00_sp1,
        pl00_spa,
    };

    pl00_sp_tbl[pw->pl_sp_kind](pw);
}

#pragma auto_inline reset
void pl00_sp0(PLW *pw)
{
    static void (*pl00_sp0_tbl[])(PLW *) = {
        pl00_sp00,
        pl00_sp01,
        pl00_sp02,
        pl00_sp03,
        pl_suki_move,
    };

    pl00_sp0_tbl[pw->routine_3](pw);
}

void pl00_sp00(PLW *pw)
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

void pl00_sp01(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
    pl_char_move(pw);
}

void pl00_sp02(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_x == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl00_sp03(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, pw->atck_level + 3);
    }
    pl_char_move(pw);
}

void pl00_sp1(PLW *pw)
{
    static void (*pl00_sp1_tbl[])(PLW *) = {
        pl00_sp10,
        pl00_sp11,
        pl_suki_move,
    };

    pl00_sp1_tbl[pw->routine_3](pw);
}

void pl00_sp10(PLW *pw)
{
    int char_no;

    pw->routine_3++;
    if (pw->pl_sp_kind == 1) {
        char_no = 6;
    } else {
        char_no = 9;
    }
    super_add(pw, 4);
    pl_char_set(pw, 2, char_no + pw->atck_level);
}

void pl00_sp11(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        if (pw->pl_sp_kind == 1) {
            pshl00_set(pw, 0);
        } else {
            pshl00_set(pw, 1);
        }
        pw->pl_shl_cnt++;
    }
}

void pl00_sp2(PLW *pw)
{
    static void (*pl00_sp2_tbl[])(PLW *) = {
        pl00_sp20,
        pl00_sp21,
        pl00_sp22,
        pl00_sp23,
        pl_suki_move,
    };

    pl00_sp2_tbl[pw->routine_3](pw);
}

void pl00_sp20(PLW *pw)
{
    pw->routine_3++;
    pw->jump_flag = 1;
    pw->sit_grd_req = 1;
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
        pw->timer0 = 2;
        break;
    case 2:
        pw->rate_x = 0x3C000;
        pw->timer0 = 3;
        break;
    }
    rate_x_dir(pw);
    super_add(pw, 4);
    pl_char_set(pw, 2, 12);
}

void pl00_sp21(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_y <= 0) {
        pw->routine_3++;
        pl_char_set(pw, 2, pw->atck_level + 13);
    } else {
        pl_char_move(pw);
    }
}

void pl00_sp22(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (--pw->timer0 < 0) {
            pw->routine_3++;
            pw->rate_y = -0x2000;
            pw->rate_gy = -0x6000;
            pl_char_set(pw, 2, 16);
            return;
        }
    }
    pl_rate_add_x(pw);
    pl_char_move(pw);
}

void pl00_sp23(PLW *pw)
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

void pl00_sp3(PLW *pw)
{
    static void (*pl00_sp3_tbl[])(PLW *) = {
        pl00_sp30,
        pl00_sp31,
        pl00_sp32,
        pl00_sp33,
        pl_suki_move,
    };

    pl00_sp3_tbl[pw->routine_3](pw);
}

void pl00_sp30(PLW *pw)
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
    pw->timer0 = 2;
    pl_char_set(pw, 2, pw->atck_level + 17);
}

void pl00_sp31(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, 20);
    } else {
        if (pw->trans.chr01) {
            pw->trans.chr01 = 0;
            if (--pw->timer0 == 0) {
                pw->routine_3++;
                pl_char_set(pw, 2, 16);
                return;
            }
        }
        pl_char_move(pw);
    }
}

void pl00_sp32(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, 20);
    } else if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->rate_gy = -0x5000;
        pl_char_set(pw, 0, 51);
    } else {
        pl_char_move(pw);
    }
}

void pl00_sp33(PLW *pw)
{
    pl_rate_add(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3 = 4;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, 20);
    } else {
        pl_char_move(pw);
    }
}

void pl00_sp4(PLW *pw)
{
    static void (*pl00_sp4_tbl[])(PLW *) = {
        pl00_sp40,
        pl00_sp41,
        pl00_sp42,
        pl00_sp43,
    };

    pw->routine_2 = 8;
    pl00_sp4_tbl[pw->routine_3](pw);
}

void pl00_sp40(PLW *pw)
{
    pw->routine_3++;
    combo_calc(pw);
    pl_char_set(pw, 2, 29);
}

void pl00_sp41(PLW *pw)
{
    if (pw->trans.chr00) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 13, 70);
    }
    pl_char_move(pw);
}

void pl00_sp42(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        shl_super_time_set(pw);
    }
}

void pl00_sp43(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (pw->trans.seq_type == 0 && pw->trans.chr01) {
        pw->trans.chr01 = 0;
        pshl00_set(pw, pw->atck_level + 2);
        pw->pl_shl_cnt++;
    }
}

void pl00_sp5(PLW *pw)
{
    static void (*pl00_sp5_tbl[])(PLW *) = {
        pl00_sp50,
        pl00_sp51,
        pl00_sp52,
        pl00_sp53,
        pl00_sp54,
        pl00_sp55,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl00_sp5_tbl[pw->routine_3](pw);
}

void pl00_sp50(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0x40000;
    pw->rate_gy = -0x6000;
    combo_calc(pw);
    pl_char_set(pw, 2, 21);
}

void pl00_sp51(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 40, 29);
    }
    pl_char_move(pw);
}

void pl00_sp52(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        super_time_set(pw);
    }
}

void pl00_sp53(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        if (pw->jump_flag == 0) {
            pls00_set(pw, 0);
            ef_jmp_set(pw);
        }
        pw->jump_flag = 1;
        pl_rate_add_y(pw);
        if (pw->rate_y < 0) {
            pw->routine_3++;
            pw->timer = pw->atck_level * 2 + 1;
            pl_char_set(pw, 2, pw->atck_level + 22);
        }
    }
    pl_char_move(pw);
}

void pl00_sp54(PLW *pw)
{
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (--pw->timer == 0) {
            pw->routine_3++;
            pl_char_set(pw, 2, pw->atck_level + 25);
            return;
        }
    }
    pw->disp_pos.yy.l += 0x2000;
    pl_char_move(pw);
}

void pl00_sp55(PLW *pw)
{
    pl_jump_sub(pw);
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->routine_3++;
        pl_char_set(pw, 2, 28);
    } else {
        pl_char_move(pw);
    }
}

void pl00_sp6(PLW *pw)
{
    static void (*pl00_sp6_tbl[])(PLW *) = {
        pl00_sp60,
        pl_suki_move,
    };

    pl00_sp6_tbl[pw->routine_3](pw);
}

void pl00_sp60(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    switch (Rnd() % 3) {
    case 0:
        CpSnd_pl_vo_Req(pw, 16);
        break;
    case 1:
        CpSnd_pl_vo_Req(pw, 17);
        break;
    case 2:
        CpSnd_pl_vo_Req(pw, 58);
        break;
    }
    pl_char_set(pw, 2, 30);
}

void pl00_sp7(PLW *pw)
{
    static void (*pl00_sp7_tbl[])(PLW *) = {
        pl00_sp70,
        pl00_sp71,
        pl00_sp72,
        pl00_sp73,
        pl_suki_move,
    };

    pl00_sp7_tbl[pw->routine_3](pw);
}

void pl00_sp70(PLW *pw)
{
    pw->routine_3++;
    pw->rate_x = 0x60000;
    pw->rate_y = 0x70000;
    pw->rate_gx = -0x8000;
    pw->rate_gy = -0x6000;
    rate_x_dir(pw);
    pl_char_set(pw, 2, 38);
}

void pl00_sp71(PLW *pw)
{
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
    pl_char_move(pw);
}

void pl00_sp72(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_x == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl00_sp73(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        land_pos_set(pw);
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, 39);
    }
    pl_char_move(pw);
}

void pl00_sp8(PLW *pw)
{
    static void (*pl00_sp8_tbl[])(PLW *) = {
        pl00_sp80,
        pl_suki_move,
    };

    pl00_sp8_tbl[pw->routine_3](pw);
}

void pl00_sp80(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 2, 31);
}

void pl00_spa(PLW *pw)
{
    static void (*pl00_spa_tbl[])(PLW *) = {
        pl00_spa0,
        pl00_spa1,
        pl00_spa2,
        pl00_spa3,
        pl00_spa4,
        pl_suki_move,
        pl00_spa6,
        pl00_spa7,
        pl_suki_move,
    };

    pw->routine_2 = 8;
    pl00_spa_tbl[pw->routine_3](pw);
}

void pl00_spa0(PLW *pw)
{
    pw->routine_3++;
    pw->atck_level = 2;
    combo_calc(pw);
    pl_char_set(pw, 2, 32);
}

void pl00_spa1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pl_spcom_ef(pw, 28, 56);
    }
}

void pl00_spa2(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->pl_special_req = 0;
        pw->rate_x = -0x80000;
        pw->rate_gx = 0x8000;
        pw->rate_y = 0xA0000;
        pw->rate_gy = -0x6000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        super_time_set(pw);
    }
}

void pl00_spa3(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        if (pw->hit_flag != 1) {
            pw->routine_3 = 6;
            pw->jump_flag = 1;
            pl_char_set(pw, 2, 34);
        }
    } else if (pw->trans.chr00 == 1) {
        pw->trans.chr00 = 0;
        pw->routine_3++;
        pw->jump_flag = 1;
    } else if (pw->trans.chr00 == 2) {
        pw->trans.chr00 = 0;
        pw->hit_flag = 0;
    }
}

void pl00_spa4(PLW *pw)
{
    pl_rate_add(pw);
    if (pw->rate_x == 0) {
        pw->rate_x = 0;
        pw->rate_gx = 0;
    }
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        land_pos_set(pw);
        pl_char_set(pw, 2, 33);
    }
    pl_char_move(pw);
}

void pl00_spa6(PLW *pw)
{
    pl_jump_sub(pw);
    if (pw->rate_x == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

void pl00_spa7(PLW *pw)
{
    pl_rate_add_y(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        land_pos_set(pw);
        pw->pl_atck_flag = 0;
        pl_char_set(pw, 2, 35);
    }
    pl_char_move(pw);
}

void pl00_nage(PLW *pw)
{
    static void (*pl00_nage_tbl[])(PLW *) = {
        pl00_nage0,
        pl00_nage1,
        pl00_nage2,
    };

    pl00_nage_tbl[pw->routine_3](pw);
    catch_hosei0(pw);
}

void pl00_nage0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir ^= 1;
    if (pw->nage_status == 0) {
        pl_char_set(pw, 2, 36);
    } else {
        pw->chr_dir ^= 1;
        pl_char_set(pw, 2, 37);
    }
}

void pl00_nage1(PLW *pw)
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

void pl00_nage2(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->chr_dir ^= 1;
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}
