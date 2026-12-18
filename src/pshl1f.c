/* Felicia's shot: held in its hands until its animation throws it, then it falls, lands and bounces until it hits or
   its time runs out. */
#include "player.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "pl1f.h"
#include "pshl1f.h"

static void pshl1f_00_move(HITW *wp);
static void pshl1f_00_int(HITW *wp);
static void pshl1f_00_mov(HITW *wp);
static void pshl1f_00_mov0(HITW *wp);
static void pshl1f_00_mov1(HITW *wp);
static void pshl1f_00_mov2(HITW *wp);
static void pshl1f_00_die(HITW *wp);
static void pshl1f_00_die0(HITW *wp);
static void pshl1f_00_die1(HITW *wp);
static void pshl1f_00_die2(HITW *wp);
static void pshl1f_00_die3(HITW *wp);
static void pshl1f_00_die4(HITW *wp);
static void pshl1f_00_ers(HITW *wp);

HITW *pshl1f_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl1f_set_tbl[1])(HITW *) = { pshl1f_00_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        wp->jmp_addr = pshl1f_set_tbl[0];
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

static void pshl1f_00_move(HITW *wp)
{
    static void (*pshl1f_00_jmp_tbl[4])(HITW *) = { pshl1f_00_int, pshl1f_00_mov, pshl1f_00_die, pshl1f_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1f_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl1f_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 0;
    PL1F_LW(pw)->shot_step = 0;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 16);
    wp->rate_x = 0x20000;
    wp->rate_y = 0x78000;
    wp->rate_gx = 0;
    wp->rate_gy = -0x3000;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
    }
    wp->disp_pos = pw->disp_pos;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    wp->in_screen = 1;
    wp->be_flag = 2;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl1f_00_mov(HITW *wp)
{
    static void (*pshl1f_00_mov_jmp_tbl[3])(HITW *) = { pshl1f_00_mov0, pshl1f_00_mov1, pshl1f_00_mov2 };
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->hit_flag) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        pshl1f_00_die0(wp);
    } else {
        pshl1f_00_mov_jmp_tbl[PL1F_LW(pw)->shot_step](wp);
    }
}

/* held until Felicia's animation throws it */
static void pshl1f_00_mov0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->trans.chr01 == 115) {
        PL1F_LW(pw)->shot_step++;
        pw->trans.chr01 = 0;
        wp->be_flag = 1;
        wp->rate_x = 0x60000;
        if (pw->chr_dir == 0) {
            wp->rate_x = -wp->rate_x;
        }
        wp->rate_y = -0x80000;
        wp->rate_gx = 0;
        wp->rate_gy = -0x4000;
        shell_char_move(wp);
        return;
    }
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_y += wp->rate_gy;
    if (wp->rate_y < 0) {
        if (pw->land_pos > wp->disp_pos.yy.w.h) {
            wp->routine_0 = 2;
            wp->routine_1 = 3;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            wp->disp_pos.yy.w.h = pw->land_pos;
            wp->disp_pos.yy.w.l = 0;
            ef_char_set((WORK *)wp, TBL_BIN_TOP(pw->table_bin, 2), 17);
        }
    } else {
        shell_char_move(wp);
    }
}

static void pshl1f_00_mov1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_y += wp->rate_gy;
    if (wp->rate_y < 0) {
        if (pw->land_pos > wp->disp_pos.yy.w.h) {
            PL1F_LW(pw)->shot_step++;
            wp->disp_pos.yy.w.h = pw->land_pos;
            wp->disp_pos.yy.w.l = 0;
            ef_char_set((WORK *)wp, TBL_BIN_TOP(pw->table_bin, 2), 17);
        }
    } else {
        shell_char_move(wp);
    }
}

/* landed: it bounces up again, half as high but at least at 0x20000 */
static void pshl1f_00_mov2(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    shell_char_move(wp);
    if (wp->trans.chr01 == 0) {
        PL1F_LW(pw)->shot_step = 0;
        if (wp->rate_y < 0) {
            wp->rate_y = -wp->rate_y;
        }
        wp->rate_y >>= 1;
        if (wp->rate_y < 0x20000) {
            wp->rate_y = 0x20000;
        }
    }
}

static void pshl1f_00_die(HITW *wp)
{
    static void (*pshl1f_00_die_tbl[5])(HITW *) = {
        pshl1f_00_die0, pshl1f_00_die1, pshl1f_00_die2, pshl1f_00_die3, pshl1f_00_die4,
    };

    pshl1f_00_die_tbl[wp->routine_1](wp);
}

/* inlined into pshl1f_00_mov, and kept for the table above */
#pragma auto_inline on
static void pshl1f_00_die0(HITW *wp)
{
    PLW *pw;

    wp->routine_1++;
    wp->be_flag = 2;
    pw = (PLW *)wp->master_add;
    if (--wp->hs_timer <= 0) {
        wp->routine_1++;
        ef_char_set((WORK *)wp, TBL_BIN_TOP(pw->table_bin, 2), 18);
    }
}
#pragma auto_inline reset

static void pshl1f_00_die1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (--wp->hs_timer <= 0) {
        wp->routine_1++;
        ef_char_set((WORK *)wp, TBL_BIN_TOP(pw->table_bin, 2), 18);
    }
}

static void pshl1f_00_die2(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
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
    shell_char_move(wp);
}

static void pshl1f_00_die3(HITW *wp)
{
    shell_char_move(wp);
    if (wp->trans.chr01 == 0) {
        wp->routine_1++;
        wp->timer0 = 32;
        if (wp->rate_y < 0) {
            wp->rate_y = -wp->rate_y;
        }
        wp->rate_y >>= 1;
    }
}

static void pshl1f_00_die4(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (--wp->timer0 <= 0) {
        wp->routine_0++;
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
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_y += wp->rate_gy;
    shell_char_move(wp);
}

static void pshl1f_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
