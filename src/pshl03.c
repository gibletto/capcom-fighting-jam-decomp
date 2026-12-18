/* Guile's shots: the Sonic Boom (type 0, and 2 for the one thrown in his entrance) and the Sonic Hurricane
   (type 1), which stays at his hands and turns into a Sonic Boom when it is done. */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl03.h"

static void pshl03_00_move(HITW *wp);
static void pshl03_01_move(HITW *wp);
static void pshl03_00_int(HITW *wp);
static void pshl03_01_int(HITW *wp);
static void pshl03_00_mov(HITW *wp);
static void pshl03_01_mov(HITW *wp);
static void pshl03_00_die(HITW *wp);
static void pshl03_00_die0(HITW *wp);
static void pshl03_00_die1(HITW *wp);
static void pshl03_00_ers(HITW *wp);

static const int pshl03_00_spd_tbl[3] = { 0x30000, 0x40000, 0x50000 };
static const int pshl03_01_spd_tbl[3] = { 0, 0, 0 };

HITW *pshl03_00_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl03_set_tbl[])(HITW *wp) = {
        pshl03_00_move, pshl03_01_move, pshl03_00_move,
    };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        pl_w->pl_shl_cnt++;
        wp->jmp_addr = pshl03_set_tbl[type];
        wp->type = type;
        wp->master_add = (HITW *)pl_w;
        wp->atck_level = pl_w->atck_level;
        wp->atari_flag = pl_w->atari_flag;
        wp->pl_no = pl_w->pl_no;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->square_flag = pl_w->square_flag;
        wp->pl_type = pl_w->pl_type;
        wp->be_flag = 1;
        wp->obj_prio = 2;
    }
    pl_w->pl_shl_adrs = wp;
    if (type == 2) {
        pshl03_00_move(wp);
    }
    return wp;
}

inline static void pshl03_00_move(HITW *wp)
{
    static void (*pshl03_00_jmp_tbl[])(HITW *wp) = {
        pshl03_00_int, pshl03_00_mov, pshl03_00_die, pshl03_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl03_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl03_01_move(HITW *wp)
{
    static void (*pshl03_01_jmp_tbl[])(HITW *wp) = {
        pshl03_01_int, pshl03_01_mov, pshl03_00_die, pshl03_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl03_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl03_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (wp->type == 2) {
        shell_char_set(wp, buff_ptr, 0);
    } else {
        shell_char_set(wp, buff_ptr, wp->atck_level + 10);
    }
    wp->rate_x = pshl03_00_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(64.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(64.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(60.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale.x = 0.75f * pw->scale.x;
    wp->scale.y = pw->scale.y;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    if (wp->type == 2) {
        wp->timer0 = 28;
    }
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl03_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    wp->damage_old = 10;
    wp->damage_new = 10;
    pshl_tbl_set2(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 3);
    wp->rate_x = pshl03_01_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(92.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(92.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(60.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->timer0 = 60;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* the Sonic Boom flies until it leaves the screen */
static void pshl03_00_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 2;
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set2(wp, 0);
            wp->rate_x = 0;
            wp->rate_gx = 0;
        }
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
}

/* the Sonic Hurricane: it lasts while Guile isn't hit */
static void pshl03_01_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 8;
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set2(wp, 0);
        }
        shell_char_move(wp);
    } else {
        if (pw->pl_damage_flag) {
            wp->routine_0++;
            wp->in_screen = 0;
        } else if (wp->timer0-- <= 0) {
            wp->routine_0++;
            wp->in_screen = 0;
        }
        shell_char_move(wp);
    }
}

static void pshl03_00_die(HITW *wp)
{
    static void (*pshl03_00_die_tbl[])(HITW *wp) = {
        pshl03_00_die0, pshl03_00_die1,
    };

    pshl03_00_die_tbl[wp->routine_1](wp);
}

/* the shot is gone from its owner's count; a Sonic Hurricane goes on as a Sonic Boom */
static void pshl03_00_die0(HITW *wp)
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
    if (wp->type == 1) {
        wp->be_flag = 1;
        wp->routine_0 = 1;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->type = 2;
        wp->damage_old = 0;
        wp->damage_new = 0;
        pshl_tbl_set2(wp, 0);
        shell_char_set(wp, buff_ptr, wp->atck_level + 7);
        pw->pl_shl_cnt++;
        pw->pl_shl_adrs = wp;
    }
    if (wp->type == 0) {
        shell_char_set(wp, buff_ptr, 13);
    }
}

static void pshl03_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl03_00_ers(HITW *wp)
{
    Push_hitck(wp);
}

