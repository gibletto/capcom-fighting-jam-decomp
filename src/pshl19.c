/* Jedah's shots, two kinds by type. Each plays its opening animation, then flies ahead on its strength's speeds;
   a hit holds it for a moment before it flies on, until it leaves the screen, its time runs out or the fighter
   is hit. The level 3 one is bigger and harder. */
#include "player.h"
#include "work.h"
#include "check.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl19.h"

static void pshl19_00_move(HITW *wp);
static void pshl19_01_move(HITW *wp);
static void pshl19_00_int(HITW *wp);
static void pshl19_01_int(HITW *wp);
static void pshl19_00_int00(HITW *wp);
static void pshl19_01_int00(HITW *wp);
static void pshl19_00_mov(HITW *wp);
static void pshl19_int01(HITW *wp);
static void pshl19_01_mov(HITW *wp);
static void pshl19_00_die(HITW *wp);
static void pshl19_00_die0(HITW *wp);
static void pshl19_00_die1(HITW *wp);
static void pshl19_00_ers(HITW *wp);

/* by strength: rate_x, rate_y, rate_gx, rate_gy */
static const int pshl19_00_spd_tbl[4][4] = {
    { 0x40000, -0x20000, 0x1800, 0x2400 },
    { 0x40000, -0x10000, 0x1800, 0x2800 },
    { 0x40000, 0x00000, 0x1800, 0x2C00 },
    { 0x40000, -0x10000, 0x1800, 0x2800 },
};
static const int pshl19_01_spd_tbl[4][4] = {
    { 0x40000, 0x00000, 0x1800, 0x1800 },
    { 0x40000, -0x20000, 0x1800, 0x1C00 },
    { 0x40000, -0x40000, 0x1800, 0x2000 },
    { 0x40000, -0x20000, 0x1800, 0x1C00 },
};

HITW *pshl19_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl19_set_tbl[2])(HITW *) = { pshl19_00_move, pshl19_01_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl19_set_tbl[type];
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

static void pshl19_00_move(HITW *wp)
{
    static void (*pshl19_00_jmp_tbl[4])(HITW *) = { pshl19_00_int, pshl19_00_mov, pshl19_00_die, pshl19_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl19_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl19_01_move(HITW *wp)
{
    static void (*pshl19_01_jmp_tbl[4])(HITW *) = { pshl19_01_int, pshl19_01_mov, pshl19_00_die, pshl19_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl19_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl19_00_int(HITW *wp)
{
    static void (*pshl19_00_int_jmp_tbl[2])(HITW *) = { pshl19_00_int00, pshl19_int01 };

    pshl19_00_int_jmp_tbl[wp->routine_1](wp);
}

static void pshl19_01_int(HITW *wp)
{
    static void (*pshl19_01_int_jmp_tbl[2])(HITW *) = { pshl19_01_int00, pshl19_int01 };

    pshl19_01_int_jmp_tbl[wp->routine_1](wp);
}

/* 38 above the fighter's feet, with its opening animation */
static void pshl19_00_int00(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_1++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 0;
    wp->fire_hadou_flag = 1;
    if (wp->atck_level != 3) {
        wp->damage_new = wp->damage_old = 2;
    } else {
        wp->damage_new = wp->damage_old = 4;
    }
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (wp->atck_level != 3) {
        shell_char_set(wp, buff_ptr, 8);
    } else {
        shell_char_set(wp, buff_ptr, 10);
    }
    wp->rate_x = pshl19_00_spd_tbl[wp->atck_level][0];
    wp->rate_y = pshl19_00_spd_tbl[wp->atck_level][1];
    wp->rate_gx = pshl19_00_spd_tbl[wp->atck_level][2];
    wp->rate_gy = pshl19_00_spd_tbl[wp->atck_level][3];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h;
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(38.0f * pw->scale.y);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 64;
    wp->in_screen = 1;
    if (wp->atck_level != 3) {
        wp->range_u = wp->range_d = wp->range_l = wp->range_r = 16;
    } else {
        wp->range_u = wp->range_d = wp->range_l = wp->range_r = 32;
    }
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl19_01_int00(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_1++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 0;
    wp->fire_hadou_flag = 1;
    if (wp->atck_level != 3) {
        wp->damage_new = wp->damage_old = 2;
    } else {
        wp->damage_new = wp->damage_old = 4;
    }
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (wp->atck_level != 3) {
        shell_char_set(wp, buff_ptr, 8);
    } else {
        shell_char_set(wp, buff_ptr, 10);
    }
    wp->rate_x = pshl19_01_spd_tbl[wp->atck_level][0];
    wp->rate_y = pshl19_01_spd_tbl[wp->atck_level][1];
    wp->rate_gx = pshl19_01_spd_tbl[wp->atck_level][2];
    wp->rate_gy = pshl19_01_spd_tbl[wp->atck_level][3];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h;
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(38.0f * pw->scale.y);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 64;
    wp->timer1 = 0;
    wp->in_screen = 1;
    if (wp->atck_level != 3) {
        wp->range_u = wp->range_d = wp->range_l = wp->range_r = 16;
    } else {
        wp->range_u = wp->range_d = wp->range_l = wp->range_r = 32;
    }
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* Its flight. After a hit (routine_1) it waits utimer frames, then is armed again; a hit on the fighter ends
   all but the level 3 one, unless it has been sent back. */
static void pshl19_00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            if (wp->atck_level == 3) {
                wp->utimer = 5;
            } else {
                wp->utimer = 2;
            }
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, 0);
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
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
}

/* the opening animation, moving on its speeds; a hit on the fighter ends all but the level 3 one */
static void pshl19_int01(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->atck_level != 3 && pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->rate_x = 0;
        wp->rate_gx = 0;
        wp->rate_y = 0;
        wp->rate_gy = 0;
        shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level);
    } else {
        shell_char_move(wp);
        wp->disp_pos.xx.l += wp->rate_x;
        wp->disp_pos.yy.l += wp->rate_y;
        wp->rate_x += wp->rate_gx;
        wp->rate_y += wp->rate_gy;
    }
}

static void pshl19_01_mov(HITW *wp)
{
    pshl19_00_mov(wp);
}

static void pshl19_00_die(HITW *wp)
{
    static void (*pshl19_00_die_tbl[2])(HITW *) = { pshl19_00_die0, pshl19_00_die1 };

    pshl19_00_die_tbl[wp->routine_1](wp);
}

/* no longer out, and its burst */
static void pshl19_00_die0(HITW *wp)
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
    if (wp->atck_level != 3) {
        shell_char_set(wp, buff_ptr, 9);
    } else {
        shell_char_set(wp, buff_ptr, 11);
    }
}

static void pshl19_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl19_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
