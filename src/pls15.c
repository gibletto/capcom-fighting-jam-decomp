/* Pyron's effect objects: six drawn across the screen at once, two rows of three about the view's centre (types 0 to
   5), and one at its feet (6). */
#include "player.h"
#include "work.h"
#include "scroll.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pls15.h"

static void pls15_00_move(WORK *wp);
static void pls15_01_move(WORK *wp);
static void pls15_00_int(WORK *wp);
static void pls15_01_int(WORK *wp);
static void pls15_00_mov(WORK *wp);
static void pls15_01_mov(WORK *wp);
static void pls15_die(WORK *wp);
static void pls15_ers(WORK *wp);

/* an effect of type kind for pl_w */
inline static void free_set(PLW *pl_w, unsigned char kind)
{
    static void (*free_mv_tbl[7])(WORK *) = {
        pls15_00_move, pls15_00_move, pls15_00_move, pls15_00_move, pls15_00_move, pls15_00_move, pls15_01_move,
    };
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = free_mv_tbl[kind];
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->obj_prio = 2;
        wp->type = kind;
        wp->be_flag = 1;
    }
}

void pls15_set(PLW *pl_w, unsigned char type)
{
    switch (type) {
    case 0:
        free_set(pl_w, 0);
        free_set(pl_w, 1);
        free_set(pl_w, 2);
        free_set(pl_w, 3);
        free_set(pl_w, 4);
        free_set(pl_w, 5);
        break;
    case 1:
        free_set(pl_w, 6);
        break;
    }
}

static void pls15_00_move(WORK *wp)
{
    static void (*pls15_00_jmp_tbl[4])(WORK *) = { pls15_00_int, pls15_00_mov, pls15_die, pls15_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls15_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls15_00_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 2);
    wp->disp_pos.yy.w.l = 0;
    switch (wp->type) {
    case 0:
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 128;
        wp->disp_pos.yy.w.h = pw->land_pos;
        break;
    case 1:
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
        wp->disp_pos.yy.w.h = pw->land_pos;
        break;
    case 2:
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 128;
        wp->disp_pos.yy.w.h = pw->land_pos;
        break;
    case 3:
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 128;
        wp->disp_pos.yy.w.h = pw->land_pos + 128;
        break;
    case 4:
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
        wp->disp_pos.yy.w.h = pw->land_pos + 128;
        break;
    case 5:
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 128;
        wp->disp_pos.yy.w.h = pw->land_pos + 128;
        break;
    }
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls15_00_mov(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        Push_work(wp);
    } else {
        ef_char_move(wp);
    }
}

static void pls15_01_move(WORK *wp)
{
    static void (*pls15_01_jmp_tbl[4])(WORK *) = { pls15_01_int, pls15_01_mov, pls15_die, pls15_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls15_01_jmp_tbl[wp->routine_0](wp);
    }
}

/* on the ground under Pyron */
static void pls15_01_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 4);
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.yy.w.h = pw->land_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls15_01_mov(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        Push_work(wp);
    } else {
        ef_char_move(wp);
    }
}

static void pls15_die(WORK *wp)
{
    Push_work(wp);
}

static void pls15_ers(WORK *wp)
{
    Push_work(wp);
}
