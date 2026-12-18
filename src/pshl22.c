/* Ingrid's shots: the shot that arcs up and bursts as it falls (type 0), the bubble that bursts into eight when
   its time is up or it hits (1), and the strike of special move 9 that grabs the opponent and pulls itself back
   in to them (2). */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pls22.h"
#include "pshl22.h"

static void pshl22_00_move(HITW *wp);
static void pshl22_01_move(HITW *wp);
static void pshl22_02_move(HITW *wp);
static void pshl22_00_int(HITW *wp);
static void pshl22_00_mov(HITW *wp);
static void pshl22_00_die(HITW *wp);
static void pshl22_00_die0(HITW *wp);
static void pshl22_00_die1(HITW *wp);
static void pshl22_00_ers(HITW *wp);
static void pshl22_01_int(HITW *wp);
static void pshl22_01_mov(HITW *wp);
static void pshl22_01_die(HITW *wp);
static void pshl22_01_ers(HITW *wp);
static void pshl22_02_int(HITW *wp);
static void pshl22_02_mov(HITW *wp);
static void pshl22_02_die(HITW *wp);
static void pshl22_02_die0(HITW *wp);
static void pshl22_02_die1(HITW *wp);
static void pshl22_02_die2(HITW *wp);
static void pshl22_02_die3(HITW *wp);
static void pshl22_02_ers(HITW *wp);

/* by strength: type 0's rate_x, rate_gx, rate_y and rate_gy */
static const int pshl22_00_spd_tbl[3][4] = {
    { 0x30000, 0, 0x10000, -0x1000 },
    { 0x30000, 0, 0x20000, -0x1000 },
    { 0x30000, 0, 0x30000, -0x1000 },
};

/* the shot is gone from its owner's count, or from the opponent's when it was reflected */
static inline void pshl22_shl_cnt_dec(HITW *wp, PLW *pw, PLW *em)
{
    if (wp->reflect_flag) {
        em->pl_shl_cnt--;
        if (em->pl_shl_adrs == wp) {
            em->pl_shl_adrs = 0;
        }
    } else {
        pw->pl_shl_cnt--;
        pw->pl_shl_adrs = 0;
    }
}

HITW *pshl22_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl22_set_tbl[3])(HITW *) = { pshl22_00_move, pshl22_01_move, pshl22_02_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl22_set_tbl[type];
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

static void pshl22_00_move(HITW *wp)
{
    static void (*pshl22_00_jmp_tbl[4])(HITW *) = { pshl22_00_int, pshl22_00_mov, pshl22_00_die, pshl22_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl22_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl22_01_move(HITW *wp)
{
    static void (*pshl22_01_jmp_tbl[4])(HITW *) = { pshl22_01_int, pshl22_01_mov, pshl22_01_die, pshl22_01_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl22_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl22_02_move(HITW *wp)
{
    static void (*pshl22_02_jmp_tbl[4])(HITW *) = { pshl22_02_int, pshl22_02_mov, pshl22_02_die, pshl22_02_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl22_02_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl22_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 1);
    wp->rate_x = pshl22_00_spd_tbl[wp->atck_level][0];
    wp->rate_gx = pshl22_00_spd_tbl[wp->atck_level][1];
    wp->rate_y = pshl22_00_spd_tbl[wp->atck_level][2];
    wp->rate_gy = pshl22_00_spd_tbl[wp->atck_level][3];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(33.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(33.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(65.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer1 = 0;
    wp->timer0 = 180;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* Once it starts to fall it stops and takes its burst animation (timer1 set), and goes when that ends. */
static void pshl22_00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->rate_y <= 0) {
        if (wp->timer1 == 0) {
            wp->timer1++;
            shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 7);
            wp->rate_x = 0;
            wp->rate_gx = 0;
            wp->rate_y = 0;
            wp->rate_gy = 0;
        }
        if (wp->trans.seq_type < 0) {
            wp->in_screen = 0;
            wp->routine_0++;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
        }
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_x += wp->rate_gx;
    wp->rate_y += wp->rate_gy;
}

static void pshl22_00_die(HITW *wp)
{
    static void (*pshl22_00_die_tbl[2])(HITW *) = { pshl22_00_die0, pshl22_00_die1 };

    pshl22_00_die_tbl[wp->routine_1](wp);
}

/* A shot that has not burst yet bursts now. */
static void pshl22_00_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_1++;
    pshl22_shl_cnt_dec(wp, pw, em);
    if (wp->timer1 == 0) {
        shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 4);
    }
}

static void pshl22_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl22_00_ers(HITW *wp)
{
    Push_hitck(wp);
}

/* by strength: how long it floats before it bursts */
static void pshl22_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->shell_no_death = 1;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->rate_x = 0x20000;
    wp->rate_y = 0;
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    wp->disp_pos = pw->disp_pos;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(16.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(16.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(80.0f * pw->scale.x);
    shell_char_set(wp, buff_ptr, 5);
    switch (wp->atck_level) {
    case 0:
        wp->timer0 = 55;
        break;
    case 1:
        wp->timer0 = 75;
        break;
    case 2:
        wp->timer0 = 95;
        break;
    }
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* When its time is up or it hits, it bursts: if its centre is on screen it stops and throws out the bubbles,
   and its burst hits as a new shot. */
static void pshl22_01_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->routine_1 == 0) {
        pl_rate_add((PLW *)wp);
        if (wp->timer0-- <= 0 || wp->hit_flag) {
            wp->routine_1++;
            wp->range_u = wp->range_d = 0;
            wp->range_l = wp->range_r = 0;
            if (screen_in_ck((WORK *)wp)) {
                pls22_bubble_set(wp, 0);
                wp->no_hit_flag = 0;
                wp->be_flag = 1;
                shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 6);
                wp->rate_x = 0;
                wp->rate_gx = 0;
                wp->rate_y = 0;
                wp->rate_gy = 0;
                pshl_tbl_set(wp, 0);
            }
            wp->range_u = wp->range_d = 16;
            wp->range_l = wp->range_r = 16;
        }
    } else {
        pl_rate_add((PLW *)wp);
        if (wp->trans.seq_type < 0) {
            wp->in_screen = 0;
            wp->routine_0++;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
        }
    }
    shell_char_move(wp);
}

static void pshl22_01_die(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_0++;
    pshl22_shl_cnt_dec(wp, pw, em);
}

static void pshl22_01_ers(HITW *wp)
{
    Push_hitck(wp);
}

/* by strength: how far in front of the fighter it strikes */
static void pshl22_02_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;
    short posx;

    wp->routine_0++;
    wp->hit_flag = 0;
    wp->shell_no_death = 1;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->rate_x = 0;
    wp->rate_y = 0;
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    wp->disp_pos = pw->disp_pos;
    switch (wp->atck_level) {
    case 0:
        posx = 88;
        break;
    case 1:
        posx = 168;
        break;
    case 2:
    default:
        posx = 248;
        break;
    }
    if (pw->chr_dir == 0) {
        posx = -posx;
    }
    wp->disp_pos.xx.w.h += posx;
    shell_char_set(wp, buff_ptr, 10);
    wp->timer0 = 75;
    wp->timer1 = 0;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 32;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* It ends on a hit; a miss (hit_flag below 0) or the end of its animation also sets timer1. */
static void pshl22_02_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->hit_flag == 1) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->hit_flag < 0) {
        wp->timer1 = 1;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->trans.seq_type < 0) {
        wp->timer1 = 1;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
}

static void pshl22_02_die(HITW *wp)
{
    static void (*pshl22_02_die_tbl[4])(HITW *) = { pshl22_02_die0, pshl22_02_die1, pshl22_02_die2, pshl22_02_die3 };

    pshl22_02_die_tbl[wp->routine_1](wp);
}

/* After a hit it heads for the opponent over 16 frames; without one it goes straight to its end animation. */
static void pshl22_02_die0(HITW *wp)
{
    unsigned int *buff_ptr;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->routine_1++;
    if (wp->timer1 == 0) {
        shell_char_set(wp, buff_ptr, 13);
        wp->rate_x = (em->disp_pos.xx.l - wp->disp_pos.xx.l) / 16;
        wp->rate_y = (em->disp_pos.yy.l - wp->disp_pos.yy.l) / 16;
        wp->rate_gx = 0;
        wp->rate_gy = 0;
        wp->timer0 = 16;
    } else {
        wp->routine_1++;
        shell_char_set(wp, buff_ptr, 11);
    }
}

/* It holds on to the opponent while special move 9 is in its grab (routine_2 8, before step 8) and the fighter
   is not hit. */
static void pshl22_02_die1(HITW *wp)
{
    unsigned int *buff_ptr;
    int checker = 0;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (pw->pl_sp_kind != 9) {
        checker++;
    } else if (pw->routine_2 != 8) {
        checker++;
    } else if (pw->routine_3 > 7) {
        checker++;
    } else if (pw->pl_damage_flag) {
        checker++;
    } else if (wp->hit_flag == -1) {
        checker++;
    }
    if (checker) {
        wp->routine_1++;
        shell_char_set(wp, buff_ptr, 12);
    } else if (wp->timer0) {
        wp->timer0--;
        pl_rate_add((PLW *)wp);
    } else {
        wp->disp_pos = em->disp_pos;
    }
    shell_char_move(wp);
}

static void pshl22_02_die2(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_1++;
        wp->in_screen = 0;
        wp->timer1 = 1;
    }
    shell_char_move(wp);
}

/* It stays until the fighter leaves the grab of special move 9. */
static void pshl22_02_die3(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (pw->pl_sp_kind == 9 && pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 8) {
        return;
    }
    wp->routine_0++;
    wp->routine_1 = 0;
    pshl22_shl_cnt_dec(wp, pw, em);
}

static void pshl22_02_ers(HITW *wp)
{
    Push_hitck(wp);
}
