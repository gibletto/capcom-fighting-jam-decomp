/* Hauzer's shot: thrown forward, it falls and bursts on the ground, or on a hit. */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl10.h"

static void pshl10_00_move(HITW *wp);
static void pshl10_00_int(HITW *wp);
static void pshl10_00_mov(HITW *wp);
static void pshl10_00_die(HITW *wp);
static void pshl10_00_die0(HITW *wp);
static void pshl10_00_die1(HITW *wp);
static void pshl10_00_ers(HITW *wp);

/* by strength: its speed forward, and the fall's change of speed per frame */
static const int pshl10_00_spd_tbl[3][2] = {
    { 0x20000, -0x2000 },
    { 0x30000, -0x2000 },
    { 0x40000, -0x2000 },
};
/* by strength: the frames before it starts to fall */
static const int pshl10_00_time_tbl[3] = { 0, 0, 0 };

HITW *pshl10_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl10_set_tbl[1])(HITW *) = { pshl10_00_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl10_set_tbl[0];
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

static void pshl10_00_move(HITW *wp)
{
    static void (*pshl10_00_jmp_tbl[4])(HITW *) = { pshl10_00_int, pshl10_00_mov, pshl10_00_die, pshl10_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl10_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl10_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level);
    wp->rate_x = pshl10_00_spd_tbl[wp->atck_level][0];
    wp->rate_gx = 0;
    wp->rate_gy = pshl10_00_spd_tbl[wp->atck_level][1];
    wp->rate_y = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(112.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(112.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(76.0f * pw->scale.y);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = pshl10_00_time_tbl[wp->atck_level];
    wp->timer1 = 0;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* flies straight, then falls; timer1 marks that it reached the ground */
static void pshl10_00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    if (wp->timer0 <= 0) {
        pl_rate_add((PLW *)wp);
        if (pw->land_pos > wp->disp_pos.yy.w.h) {
            wp->routine_0 = 2;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            wp->timer1 = 1;
        }
    } else {
        wp->timer0--;
        pl_rate_add_x((PLW *)wp);
    }
    shell_char_move(wp);
}

static void pshl10_00_die(HITW *wp)
{
    static void (*pshl10_00_die_tbl[2])(HITW *) = { pshl10_00_die0, pshl10_00_die1 };

    pshl10_00_die_tbl[wp->routine_1](wp);
}

static void pshl10_00_die0(HITW *wp)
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
    if (wp->timer1) {
        wp->disp_pos.yy.w.h = pw->land_pos;
        shell_char_set(wp, buff_ptr, 6);
    } else {
        shell_char_set(wp, buff_ptr, wp->atck_level + 3);
    }
}

static void pshl10_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl10_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
