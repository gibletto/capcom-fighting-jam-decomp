/* Kenji's effects: two sprites that follow it, drawn by its animation's efct_no and free_no. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "efct1d.h"

static void free_move(WORK *wp);
static void efct_move(WORK *wp);
static void free_int(WORK *wp);
static void efct_int(WORK *wp);
static void free_mov(WORK *wp);
static void efct_mov(WORK *wp);
static void efct_die(WORK *wp);
static void efct_ers(WORK *wp);
static void free_char_set(WORK *wp);
static void efct_char_set(WORK *wp);

/* Starts both effects, the free_no one first. */
WORK *efct1d_set(PLW *pl_w)
{
    WORK *wp;

    wp = Pull_work(0, 0, 0);
    if (wp) {
        wp->jmp_addr = free_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->be_flag = 1;
    }
    wp = Pull_work(0, 0, 0);
    if (wp) {
        wp->jmp_addr = efct_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->be_flag = 1;
    }
    return wp;
}

static void free_move(WORK *wp)
{
    static void (*free_jmp_tbl[4])(WORK *) = { free_int, free_mov, efct_die, efct_ers };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (special_req_ck() == 0) {
        free_jmp_tbl[wp->routine_0](wp);
    }
}

static void efct_move(WORK *wp)
{
    static void (*efct_jmp_tbl[4])(WORK *) = { efct_int, efct_mov, efct_die, efct_ers };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (special_req_ck() == 0) {
        efct_jmp_tbl[wp->routine_0](wp);
    }
}

static void free_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    free_char_set(wp);
}

static void efct_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    efct_char_set(wp);
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void free_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    free_char_set(wp);
    wp->chr_dir = pw->chr_dir;
}

static void efct_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    efct_char_set(wp);
    wp->chr_dir = pw->chr_dir;
}

static void efct_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void efct_ers(WORK *wp)
{
    Push_work(wp);
}

/* Effect 17 is placed by the frame of Kenji's animation (chr00), from a table of x, y offsets; 17 and 18 are
   drawn with blend mode 1. */
static void free_char_set(WORK *wp)
{
    short free_char_pos_tbl[24] = {
        0, 0, -10, -8, -32, 32, -16, 48, 24, 56, 24, 58,
        24, 56, 24, 60, 22, 70, 24, 72, 22, 74, 0, 0,
    };
    unsigned int *buff_ptr;
    short posx;
    short posy;
    PLW *pw = (PLW *)wp->master_add;

    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    if (pw->code_ptr->free_no) {
        wp->in_screen = 1;
        if (wp->dir == pw->code_ptr->free_no) {
            if (pw->hs_timer2 == 0) {
                ef_char_move(wp);
            }
        } else {
            wp->dir = pw->code_ptr->free_no;
            ef_char_set(wp, buff_ptr, pw->code_ptr->free_no);
        }
    } else {
        wp->in_screen = 0;
        wp->dir = 0;
    }
    wp->disp_pos = pw->disp_pos;
    if (wp->dir == 17) {
        posx = free_char_pos_tbl[pw->trans.chr00 * 2];
        posy = free_char_pos_tbl[pw->trans.chr00 * 2 + 1];
        if (pw->chr_dir) {
            posx = -posx;
        }
        wp->disp_pos.xx.w.h += posx;
        wp->disp_pos.yy.w.h += posy;
    }
    if (wp->dir == 17 || wp->dir == 18) {
        wp->dst_mode = 1;
    } else {
        wp->dst_mode = 5;
    }
}

static void efct_char_set(WORK *wp)
{
    unsigned int *buff_ptr;
    PLW *pw = (PLW *)wp->master_add;

    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    if (pw->code_ptr->efct_no) {
        wp->in_screen = 1;
        if (wp->dir == pw->code_ptr->efct_no) {
            if (pw->hs_timer2 == 0) {
                ef_char_move(wp);
            }
        } else {
            wp->dir = pw->code_ptr->efct_no;
            ef_char_set(wp, buff_ptr, pw->code_ptr->efct_no);
        }
    } else {
        wp->in_screen = 0;
        wp->dir = 0;
    }
    wp->disp_pos = pw->disp_pos;
}
