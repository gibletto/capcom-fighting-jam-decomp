/* Urien's shots: the shot (types 0 and 1), and the shots of its first and second super combos (types 2 and 3). */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl1b.h"

static void pshl1b_00_move(HITW *wp);
static void pshl1b_02_move(HITW *wp);
static void pshl1b_03_move(HITW *wp);
static void pshl1b_00_int(HITW *wp);
static void pshl1b_02_int(HITW *wp);
static void pshl1b_03_int(HITW *wp);
static void pshl1b_00_mov(HITW *wp);
static void pshl1b_02_mov(HITW *wp);
static void pshl1b_03_mov(HITW *wp);
static void pshl1b_03_mov0(HITW *wp);
static void pshl1b_03_mov1(HITW *wp);
static void pshl1b_00_die(HITW *wp);
static void pshl1b_00_die0(HITW *wp);
static void pshl1b_00_die1(HITW *wp);
static void pshl1b_02_die(HITW *wp);
static void pshl1b_03_die(HITW *wp);
static void pshl1b_03_die0(HITW *wp);
static void pshl1b_03_die1(HITW *wp);
static void pshl1b_00_ers(HITW *wp);

HITW *pshl1b_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl1b_set_tbl[4])(HITW *) = {
        pshl1b_00_move, pshl1b_00_move, pshl1b_02_move, pshl1b_03_move,
    };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl1b_set_tbl[type];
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

static void pshl1b_00_move(HITW *wp)
{
    static void (*pshl1b_00_jmp_tbl[4])(HITW *) = {
        pshl1b_00_int, pshl1b_00_mov, pshl1b_00_die, pshl1b_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1b_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl1b_02_move(HITW *wp)
{
    static void (*pshl1b_02_jmp_tbl[4])(HITW *) = {
        pshl1b_02_int, pshl1b_02_mov, pshl1b_02_die, pshl1b_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1b_02_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl1b_03_move(HITW *wp)
{
    static void (*pshl1b_03_jmp_tbl[4])(HITW *) = {
        pshl1b_03_int, pshl1b_03_mov, pshl1b_03_die, pshl1b_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1b_03_jmp_tbl[wp->routine_0](wp);
    }
}

/* the shot: its speed, arc and starting point by the strength */
static void pshl1b_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;
    short posy;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    if (wp->atck_level == 3) {
        wp->damage_new = 1;
        wp->damage_old = wp->damage_new;
        pshl_tbl_set(wp, 1);
    } else {
        wp->damage_new = 0;
        wp->damage_old = wp->damage_new;
        pshl_tbl_set(wp, 0);
    }
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level);
    switch (wp->atck_level) {
    case 0:
        wp->rate_x = 0x50000;
        wp->rate_gx = 0;
        wp->rate_y = 0;
        wp->rate_gy = 0;
        posx = 45;
        posy = 69;
        break;
    case 1:
        wp->rate_x = 0x48000;
        wp->rate_gx = 0;
        wp->rate_y = 0x18000;
        wp->rate_gy = 0;
        posx = 47;
        posy = 97;
        break;
    case 2:
        wp->rate_x = 0x30000;
        wp->rate_gx = 0;
        wp->rate_y = 0x30000;
        wp->rate_gy = 0;
        posx = 29;
        posy = 106;
        break;
    case 3:
        wp->rate_x = 0x40000;
        wp->rate_gx = 0;
        wp->rate_y = 0;
        wp->rate_gy = 0;
        posx = 45;
        posy = 69;
        break;
    }
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        posx = -posx;
    }
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(posx * pw->scale.x);
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(posy * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* the first super combo's shot: it starts slow */
static void pshl1b_02_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->damage_new = 4;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, 2);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 5);
    wp->rate_x = 0x8000;
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(45.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(45.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(69.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* the second super combo's shot: it goes farther with the strength before it turns; the strongest starts higher */
static void pshl1b_03_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;
    short posy;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = -1;
    wp->ana_ref_ok = 0;
    wp->damage_new = 5;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, 3);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 6);
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    switch (wp->atck_level) {
    case 0:
        wp->timer1 = 16;
        posx = (short)(40.0f * pw->scale.x);
        posy = (short)(-6.0f * pw->scale.y);
        wp->rate_x = 0x25000;
        break;
    case 1:
        wp->timer1 = 28;
        posx = (short)(40.0f * pw->scale.x);
        posy = (short)(-6.0f * pw->scale.y);
        wp->rate_x = 0x39B6D;
        break;
    case 2:
        wp->timer1 = 36;
        posx = (short)(40.0f * pw->scale.x);
        posy = (short)(-6.0f * pw->scale.y);
        wp->rate_x = 0x49555;
        break;
    case 3:
        wp->timer1 = 2;
        wp->rate_x = 0;
        wp->rate_gx = 0;
        posx = (short)(79.0f * pw->scale.x);
        posy = (short)(57.0f * pw->scale.y);
        break;
    }
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        posx = -posx;
    }
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + posx;
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + posy;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->dir = 0;
    wp->timer0 = 240;
    wp->in_screen = 1;
    wp->be_flag = 2;
    wp->range_u = wp->range_d = 64;
    wp->range_l = wp->range_r = 64;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* the shot flies until it leaves the screen or its time runs out */
static void pshl1b_00_mov(HITW *wp)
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
            pshl_tbl_set(wp, 1);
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
    pl_rate_add((PLW *)wp);
}

/* it speeds up at the mark of its animation, and flies until it leaves the screen */
static void pshl1b_02_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->trans.chr01) {
        wp->trans.chr01 = 0;
        wp->rate_x = 0x28000;
        wp->rate_gx = 0x8000;
        rate_x_dir((PLW *)wp);
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 8;
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, 2);
        }
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    pl_rate_add((PLW *)wp);
}

static void pshl1b_03_mov(HITW *wp)
{
    static void (*pshl1b_03_mov_tbl[2])(HITW *) = { pshl1b_03_mov0, pshl1b_03_mov1 };

    pshl1b_03_mov_tbl[wp->dir](wp);
}

/* when its first flight ends it turns toward the opponent; the strongest climbs forward instead */
static void pshl1b_03_mov0(HITW *wp)
{
    PLW *em = ((PLW *)wp->master_add)->vs_player;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (--wp->timer1 <= 0) {
        wp->dir++;
        wp->be_flag = 1;
        switch (wp->atck_level) {
        case 0:
        case 1:
        case 2:
            wp->rate_x = 0xA000;
            wp->rate_gx = 0;
            if (wp->disp_pos.xx.w.h > em->disp_pos.xx.w.h) {
                wp->rate_x = -wp->rate_x;
                wp->rate_gx = -wp->rate_gx;
            }
            wp->timer1 = 45;
            break;
        case 3:
            wp->rate_x = 0x20000;
            wp->rate_gx = 0;
            wp->rate_y = 0x20000;
            wp->rate_gy = 0;
            if (wp->chr_dir == 0) {
                wp->rate_x = -wp->rate_x;
                wp->rate_gx = -wp->rate_gx;
            }
            wp->timer1 = 5;
            break;
        }
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    pl_rate_add((PLW *)wp);
}

/* it hits while it drifts, until its time runs out */
static void pshl1b_03_mov1(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 15;
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, 3);
        }
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    if (--wp->timer0 <= 0) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    if (wp->timer1) {
        wp->timer1--;
        pl_rate_add((PLW *)wp);
    }
}

static void pshl1b_00_die(HITW *wp)
{
    static void (*pshl1b_00_die_tbl[2])(HITW *) = { pshl1b_00_die0, pshl1b_00_die1 };

    pshl1b_00_die_tbl[wp->routine_1](wp);
}

/* the shot is gone from its owner's count, or from the opponent's when it was reflected */
static void pshl1b_00_die0(HITW *wp)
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
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 4);
}

static void pshl1b_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

/* the first super combo's shot ends without a burst */
static void pshl1b_02_die(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->in_screen = 0;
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

static void pshl1b_03_die(HITW *wp)
{
    static void (*pshl1b_03_die_tbl[2])(HITW *) = { pshl1b_03_die0, pshl1b_03_die1 };

    pshl1b_03_die_tbl[wp->routine_1](wp);
}

static void pshl1b_03_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_1++;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 7);
}

static void pshl1b_03_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl1b_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
