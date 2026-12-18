/* M. Bison's attack object: it is carried with him for as long as the move's animation marks it. */
#include "player.h"
#include "work.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl0a.h"

static void pshl0a_move(HITW *wp);
static void pshl0a_int(HITW *wp);
static void pshl0a_mov(HITW *wp);
static void pshl0a_die(HITW *wp);
static void pshl0a_ers(HITW *wp);

HITW *pshl0a_set(PLW *pl_w)
{
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl0a_move;
        wp->type = 0;
        wp->type0 = 0;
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

static void pshl0a_move(HITW *wp)
{
    static void (*pshl0a_move_jmp_tbl[4])(HITW *) = { pshl0a_int, pshl0a_mov, pshl0a_die, pshl0a_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl0a_move_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl0a_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->damage_old = 0;
    pshl_tbl_set(wp, 0);
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 0);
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
    pshl0a_mov(wp);
}

#pragma auto_inline on
/* kept on him while the special move runs and its animation's chr01 is 1 */
static void pshl0a_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 7) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->be_flag = 2;
    } else if (pw->trans.chr01 != 1) {
        wp->routine_0++;
        wp->in_screen = 0;
        wp->be_flag = 2;
    } else {
        wp->disp_pos = pw->disp_pos;
    }
}
#pragma auto_inline reset

static void pshl0a_die(HITW *wp)
{
    wp->routine_0++;
    wp->in_screen = 0;
}

static void pshl0a_ers(HITW *wp)
{
    Push_hitck(wp);
}
