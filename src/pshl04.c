/* Zangief's attack object for the Banishing Flat: it is carried in front of him for as long as the move's
   animation marks it. */
#include "player.h"
#include "work.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl04.h"

static void pshl04_move(HITW *wp);
static void type00_move(HITW *wp);
static void type00_int(HITW *wp);
static void type00_mov(HITW *wp);
static void pshl04_die(HITW *wp);
static void pshl04_ers(HITW *wp);

HITW *pshl04_set(PLW *pl_w, unsigned char type, unsigned char type0)
{
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl04_move;
        wp->type = type;
        wp->type0 = type0;
        wp->atck_level = pl_w->atck_level;
        wp->square_flag = 0;
        wp->master_add = (HITW *)pl_w;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->pl_no = pl_w->pl_id;
        wp->pl_type = pl_w->pl_type;
        wp->be_flag = 1;
        wp->obj_prio = 2;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl04_move(HITW *wp)
{
    static void (*pshl04_move_jmp_tbl[1])(HITW *) = { type00_move };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl04_move_jmp_tbl[wp->type](wp);
    }
}

static void type00_move(HITW *wp)
{
    static void (*type00_move_jmp_tbl[4])(HITW *) = { type00_int, type00_mov, pshl04_die, pshl04_ers };

    type00_move_jmp_tbl[wp->routine_0](wp);
}

static void type00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->damage_old = 0;
    pshl_tbl_set(wp, 0);
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level);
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
    wp->dst_mode = 1;
    type00_mov(wp);
}

/* held at his hand while the special move runs and its animation keeps chr00 set */
static void type00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 7) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->be_flag = 2;
    } else if (pw->trans.chr00 == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        wp->be_flag = 2;
    } else {
        if (pw->chr_dir == 0) {
            wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(75.0f * pw->scale.x);
        } else {
            wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(75.0f * pw->scale.x);
        }
        wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(71.0f * pw->scale.y);
    }
}

static void pshl04_die(HITW *wp)
{
    wp->routine_0++;
    wp->in_screen = 0;
}

static void pshl04_ers(HITW *wp)
{
    Push_hitck(wp);
}
