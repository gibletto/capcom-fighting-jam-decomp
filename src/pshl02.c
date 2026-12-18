/* Chun-Li's shots: type 0 the Kikouken, which flies; type 1 the burst held at her hands. */
#include "player.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "pshl02.h"

static void pshl02_move(HITW *wp);
static void type00_move(HITW *wp);
static void type00_int(HITW *wp);
static void type00_mov(HITW *wp);
static void type00_die(HITW *wp);
static void type00_die_int(HITW *wp);
static void type00_die_mov(HITW *wp);
static void type01_move(HITW *wp);
static void type01_int(HITW *wp);
static void type01_mov(HITW *wp);
static void pshl02_die(HITW *wp);
static void pshl02_ers(HITW *wp);

/* The Kikouken's speed and time, by strength. */
static const int pshl02_00_spd_tbl[4] = { -0x30000, -0x40000, -0x50000, -0x20000 };
static const unsigned char pshl02_00_time_tbl[4] = { 56, 24, 8, 127 };

HITW *pshl02_set(PLW *pl_w, unsigned char type, unsigned char type0)
{
    HITW *wp = Pull_hitck(0, 0x80, 0);

    if (wp) {
        wp->jmp_addr = pshl02_move;
        wp->master_add = (HITW *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->type = type;
        wp->type0 = type0;
        wp->square_flag = 0;
        pl_w->pl_shl_cnt++;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->atck_level = pl_w->atck_level;
        wp->be_flag = 1;
        wp->obj_prio = 2;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl02_move(HITW *wp)
{
    static void (*pshl02_move_jmp_tbl[2])(HITW *) = { type00_move, type01_move };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl02_move_jmp_tbl[wp->type](wp);
    }
}

static void type00_move(HITW *wp)
{
    static void (*type00_move_jmp_tbl[4])(HITW *) = { type00_int, type00_mov, type00_die, pshl02_ers };

    type00_move_jmp_tbl[wp->routine_0](wp);
}

static void type00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), pw->atck_level);
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->rate_x = pshl02_00_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    if (pw->chr_dir) {
        wp->rate_x = -wp->rate_x;
    }
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(88.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(88.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(56.0f * pw->scale.y);
    wp->timer0 = pshl02_00_time_tbl[wp->atck_level];
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->timer1 = 0;
}

static void type00_mov(HITW *wp)
{
    shell_char_move(wp);
    pl_rate_add((PLW *)wp);
    if (!screen_in_ck((WORK *)wp)) {
        wp->routine_0++;
        wp->in_screen = 0;
        wp->no_hit_flag = 1;
        return;
    }
    /* never true, so the Kikouken flies until it leaves the screen */
    if (!wp->atck_level == 3) {
        if (wp->timer0-- == 0) {
            wp->routine_0++;
            wp->timer1 = 1;
            wp->no_hit_flag = 1;
        }
    }
}

static void type00_die(HITW *wp)
{
    static void (*pshl02_00_die_tbl[2])(HITW *) = { type00_die_int, type00_die_mov };

    pshl02_00_die_tbl[wp->routine_1](wp);
}

static void type00_die_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;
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
    if (wp->timer1 == 0) {
        shell_char_set(wp, buff_ptr, 6);
    } else {
        shell_char_set(wp, buff_ptr, 5);
    }
}

static void type00_die_mov(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->in_screen = 0;
    }
    shell_char_move(wp);
}

static void type01_move(HITW *wp)
{
    static void (*type01_move_jmp_tbl[4])(HITW *) = { type01_int, type01_mov, pshl02_die, pshl02_ers };

    type01_move_jmp_tbl[wp->routine_0](wp);
}

static void type01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->damage_old = 0;
    pshl_tbl_set(wp, 0);
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 4);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 0;
    wp->range_l = wp->range_r = 0;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->timer0 = 6;
    type01_mov(wp);
}

static void type01_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->pl_damage_flag) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->no_hit_flag = 1;
        return;
    }
    if (wp->timer0-- == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        wp->no_hit_flag = 1;
        return;
    }
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(72.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(72.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(58.0f * pw->scale.y);
}

static void pshl02_die(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    pw->pl_shl_cnt--;
    wp->in_screen = 0;
}

static void pshl02_ers(HITW *wp)
{
    wp->in_screen = 0;
    Push_hitck(wp);
}
