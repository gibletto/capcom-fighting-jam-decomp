/* Pyron's shots: two shots by strength (types 0 and 1), the burst that type 1 at its top strength leaves where it
   lands (2), and a hit that grows with its animation (3). */
#include "player.h"
#include "scroll.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "pshl15.h"

static void pshl15_00_move(HITW *wp);
static void pshl15_01_move(HITW *wp);
static void pshl15_02_move(HITW *wp);
static void pshl15_03_move(HITW *wp);
static void pshl15_00_int(HITW *wp);
static void pshl15_01_int(HITW *wp);
static void pshl15_02_int(HITW *wp);
static void pshl15_03_int(HITW *wp);
static void pshl15_00_mov(HITW *wp);
static void pshl15_01_mov(HITW *wp);
static void pshl15_02_mov(HITW *wp);
static void pshl15_03_mov(HITW *wp);
static void pshl15_00_die(HITW *wp);
static void pshl15_00_die0(HITW *wp);
static void pshl15_00_die1(HITW *wp);
static void pshl15_01_die(HITW *wp);
static void pshl15_01_die0(HITW *wp);
static void pshl15_01_die1(HITW *wp);
static void pshl15_02_die(HITW *wp);
static void pshl15_02_die0(HITW *wp);
static void pshl15_02_die1(HITW *wp);
static void pshl15_03_die(HITW *wp);
static void pshl15_00_ers(HITW *wp);

/* by strength: rate_x, rate_y, rate_gx, rate_gy */
static const int pshl15_00_spd_tbl[4][4] = {
    { 0x30000, 0, 0x4000, 0 },
    { 0x30000, 0, 0x4000, 0x6000 },
    { 0x30000, 0, 0x2000, 0xC000 },
    { 0x50000, 0, 0x4000, 0 },
};
static const int pshl15_01_spd_tbl[4][4] = {
    { 0x40000, -0x1C000, 0, -0x4000 },
    { 0x40000, -0x1C000, 0, -0x2800 },
    { 0x40000, -0x1C000, 0, -0x1000 },
    { 0x40000, -0x1C000, 0, -0x1000 },
};

HITW *pshl15_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl15_set_tbl[4])(HITW *) = { pshl15_00_move, pshl15_01_move, pshl15_02_move, pshl15_03_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        wp->jmp_addr = pshl15_set_tbl[type];
        wp->master_add = (HITW *)pl_w;
        wp->pl_no = pl_w->pl_no;
        wp->pl_type = pl_w->pl_type;
        wp->square_flag = 0;
        wp->type = type;
        wp->atck_level = pl_w->atck_level;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->be_flag = 1;
        wp->obj_prio = 2;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

/* a burst on the ground under master_wp, for the same player */
HITW *pshl15_02_set(HITW *master_wp, unsigned char type)
{
    HITW *wp;
    PLW *pl_w = (PLW *)master_wp->master_add;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        wp->jmp_addr = pshl15_02_move;
        wp->master_add = (HITW *)pl_w;
        wp->pl_type = master_wp->pl_type;
        wp->pl_no = master_wp->pl_no;
        wp->square_flag = master_wp->square_flag;
        wp->type = type;
        wp->atck_level = master_wp->atck_level;
        wp->atari_flag = master_wp->atari_flag;
        wp->oricom_flag = master_wp->oricom_flag;
        wp->be_flag = 1;
        wp->damage_new = wp->damage_old = 0;
        wp->obj_prio = master_wp->obj_prio;
        wp->disp_pos = master_wp->disp_pos;
        wp->disp_pos.yy.w.h = pl_w->land_pos;
        wp->chr_dir = master_wp->chr_dir;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl15_00_move(HITW *wp)
{
    static void (*pshl15_00_jmp_tbl[4])(HITW *) = { pshl15_00_int, pshl15_00_mov, pshl15_00_die, pshl15_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl15_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl15_01_move(HITW *wp)
{
    static void (*pshl15_01_jmp_tbl[4])(HITW *) = { pshl15_01_int, pshl15_01_mov, pshl15_01_die, pshl15_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl15_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl15_02_move(HITW *wp)
{
    static void (*pshl15_02_jmp_tbl[4])(HITW *) = { pshl15_02_int, pshl15_02_mov, pshl15_02_die, pshl15_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl15_02_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl15_03_move(HITW *wp)
{
    static void (*pshl15_03_jmp_tbl[4])(HITW *) = { pshl15_03_int, pshl15_03_mov, pshl15_03_die, pshl15_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl15_03_jmp_tbl[wp->routine_0](wp);
    }
}

/* At its top strength it can't be reflected, and it has vitality. */
static void pshl15_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    if (wp->atck_level != 3) {
        wp->ros_ref_ok = 1;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
        pshl_tbl_set(wp, 0);
    } else {
        wp->ros_ref_ok = 0;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
        wp->damage_new = wp->damage_old = 2;
        pshl_tbl_set(wp, 1);
    }
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level);
    wp->rate_x = pshl15_00_spd_tbl[wp->atck_level][0];
    wp->rate_y = pshl15_00_spd_tbl[wp->atck_level][1];
    wp->rate_gx = pshl15_00_spd_tbl[wp->atck_level][2];
    wp->rate_gy = pshl15_00_spd_tbl[wp->atck_level][3];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(80.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(80.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(58.0f * pw->scale.y);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 300;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl15_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    if (wp->atck_level != 3) {
        wp->ros_ref_ok = 1;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
        pshl_tbl_set(wp, 0);
    } else {
        wp->ros_ref_ok = 0;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
        wp->damage_new = wp->damage_old = 2;
        pshl_tbl_set(wp, 1);
    }
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 5);
    wp->rate_x = pshl15_01_spd_tbl[wp->atck_level][0];
    wp->rate_y = pshl15_01_spd_tbl[wp->atck_level][1];
    wp->rate_gx = pshl15_01_spd_tbl[wp->atck_level][2];
    wp->rate_gy = pshl15_01_spd_tbl[wp->atck_level][3];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(64.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(64.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(64.0f * pw->scale.y);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 300;
    wp->timer1 = 0;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl15_02_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 1);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 10);
    wp->rate_x = 0;
    wp->rate_y = 0;
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 40;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl15_03_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->damage_old = 1;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    wp->shell_no_death = 1;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 12);
    wp->rate_x = wp->rate_y = wp->rate_gx = wp->rate_gy = 0;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* Its flight, till Pyron is hit, it leaves the screen, its time is up or it reaches the ground; a pause between
   its hits. */
static void pshl15_00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 11;
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, 1);
        }
        return;
    }
    if (wp->atck_level != 3 && pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->timer0-- <= 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (pw->land_pos > wp->disp_pos.yy.w.h) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->timer1 = 1;
        pl_setoff_sd(wp);
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_x += wp->rate_gx;
    wp->rate_y += wp->rate_gy;
}

static void pshl15_01_mov(HITW *wp)
{
    pshl15_00_mov(wp);
}

/* It lasts while Pyron isn't hit, it is on the screen and its time and animation last. */
static void pshl15_02_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 11;
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, 1);
        }
        return;
    }
    if (wp->atck_level != 3 && pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->timer0-- <= 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
}

/* It takes every hit, after timer0, at Pyron's size, or half as big again while its animation's chr01 is set. */
static void pshl15_03_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        wp->damage_new = wp->damage_old = 1;
        wp->routine_0 = 1;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        pshl_tbl_set(wp, 0);
    }
    if (scroll_work.shake_type == 6) {
        wp->in_screen = 0;
        wp->no_hit_flag = 1;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    if (wp->timer0) {
        wp->timer0--;
        return;
    }
    shell_char_move(wp);
    if (wp->trans.chr01) {
        wp->scale.x = 1.5f * pw->scale.x;
        wp->scale.y = 1.5f * pw->scale.y;
    } else {
        wp->scale = pw->scale;
    }
    if (wp->trans.seq_type < 0) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
}

static void pshl15_00_die(HITW *wp)
{
    static void (*pshl15_00_die_tbl[2])(HITW *) = { pshl15_00_die0, pshl15_00_die1 };

    pshl15_00_die_tbl[wp->routine_1](wp);
}

static void pshl15_00_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_1++;
    if (wp->reflect_flag) {
        em->pl_shl_cnt--;
        if (em->pl_shl_adrs == wp) {
            em->pl_shl_adrs = 0;
        }
    } else {
        pw->pl_shl_cnt--;
        pw->pl_shl_adrs = 0;
    }
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 14);
}

static void pshl15_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl15_01_die(HITW *wp)
{
    static void (*pshl15_01_die_tbl[2])(HITW *) = { pshl15_01_die0, pshl15_01_die1 };

    pshl15_01_die_tbl[wp->routine_1](wp);
}

/* at the top strength, landing leaves a burst */
static void pshl15_01_die0(HITW *wp)
{
    unsigned int *buff_ptr;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_1++;
    if (wp->reflect_flag) {
        em->pl_shl_cnt--;
        if (em->pl_shl_adrs == wp) {
            em->pl_shl_adrs = 0;
        }
    } else {
        pw->pl_shl_cnt--;
        pw->pl_shl_adrs = 0;
    }
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (pw->atck_level == 3 && wp->timer1) {
        shell_char_set(wp, buff_ptr, 11);
        pw->pl_shl_cnt++;
        pshl15_02_set(wp, 0);
    } else {
        shell_char_set(wp, buff_ptr, wp->atck_level + 18);
    }
}

static void pshl15_01_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl15_02_die(HITW *wp)
{
    static void (*pshl15_02_die_tbl[2])(HITW *) = { pshl15_02_die0, pshl15_02_die1 };

    pshl15_02_die_tbl[wp->routine_1](wp);
}

static void pshl15_02_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_1++;
    pw->pl_shl_cnt--;
    pw->pl_shl_adrs = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 11);
}

static void pshl15_02_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl15_03_die(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    pw->pl_shl_cnt--;
    pw->pl_shl_adrs = 0;
}

static void pshl15_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
