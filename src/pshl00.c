/* Ryu's shots: type 0 the Hadouken, 1 the Shakunetsu Hadouken, whose picture changes on its way, and
   2 to 4 the Shinkuu Hadouken, which hits more than once. */
#include "player.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "pshl00.h"

static void pshl00_00_move(HITW *wp);
static void pshl00_01_move(HITW *wp);
static void pshl00_00_int(HITW *wp);
static void pshl00_00_mov(HITW *wp);
static void pshl00_01_mov(HITW *wp);
static void pshl00_00_die(HITW *wp);
static void pshl00_00_die0(HITW *wp);
static void pshl00_00_die1(HITW *wp);
static void pshl00_00_ers(HITW *wp);


static const int pshl00_00_spd_tbl[3] = { 0x30000, 0x40000, 0x50000 };
static const int pshl00_01_spd_tbl[3] = { 0x50000, 0x50000, 0x50000 };

HITW *pshl00_set(PLW *pl_w, unsigned char type)
{
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        if (type != 1) {
            wp->jmp_addr = pshl00_00_move;
        } else {
            wp->jmp_addr = pshl00_01_move;
        }
        wp->master_add = (HITW *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_no;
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

static void pshl00_00_move(HITW *wp)
{
    static void (*pshl00_00_jmp_tbl[4])(HITW *) = { pshl00_00_int, pshl00_00_mov, pshl00_00_die, pshl00_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl00_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl00_01_move(HITW *wp)
{
    static void (*pshl00_01_jmp_tbl[4])(HITW *) = { pshl00_00_int, pshl00_01_mov, pshl00_00_die, pshl00_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl00_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl00_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    if (wp->type < 2) {
        wp->ros_ref_ok = 1;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
    } else {
        wp->damage_new = wp->atck_level + 2;
        wp->damage_old = wp->damage_new;
        wp->ros_ref_ok = 0;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 0;
    }
    pshl_tbl_set(wp, wp->type);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (wp->type == 0) {
        shell_char_set(wp, buff_ptr, wp->atck_level);
    } else if (wp->type == 1) {
        switch (wp->atck_level) {
        case 0:
            wp->timer1 = 19;
            break;
        case 1:
            wp->timer1 = 20;
            break;
        case 2:
            wp->timer1 = 21;
            break;
        }
        shell_char_set(wp, buff_ptr, wp->atck_level + 3);
    } else {
        shell_char_set(wp, buff_ptr, 6);
    }
    if (wp->type < 2) {
        wp->rate_x = pshl00_00_spd_tbl[wp->atck_level];
    } else {
        wp->rate_x = pshl00_01_spd_tbl[wp->atck_level];
    }
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(87.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(87.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(64.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

static void pshl00_00_mov(HITW *wp)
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
            pshl_tbl_set(wp, wp->type);
        }
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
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

static void pshl00_01_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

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
            pshl_tbl_set(wp, wp->type);
        }
        return;
    }
    if (wp->timer1 && --wp->timer1 == 0) {
        shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 10);
    }
    if (screen_in_ck((WORK *)wp) == 0) {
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

static void pshl00_00_die(HITW *wp)
{
    static void (*pshl00_00_die_tbl[2])(HITW *) = { pshl00_00_die0, pshl00_00_die1 };

    pshl00_00_die_tbl[wp->routine_1](wp);
}

/* The shot is no longer out: its burst. */
static void pshl00_00_die0(HITW *wp)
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
    if (wp->type == 0) {
        shell_char_set(wp, buff_ptr, 7);
    } else if (wp->type == 1) {
        shell_char_set(wp, buff_ptr, 8);
    } else {
        shell_char_set(wp, buff_ptr, 9);
    }
}

static void pshl00_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl00_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
