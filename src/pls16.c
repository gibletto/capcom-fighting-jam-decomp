/* Demitri's flashes: type 0 one on the fighter; types 1 and 2 a burst of six around the opponent, each starting a
   few frames after the one before. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "pls16.h"

static void pls16_00_move(WORK *wp);
static void pls16_00_int(WORK *wp);
static void pls16_00_mov(WORK *wp);
static void pls16_01_move(WORK *wp);
static void pls16_01_int(WORK *wp);
static void pls16_01_mov(WORK *wp);
static void pls16_die(WORK *wp);
static void pls16_ers(WORK *wp);

static void (*free_mv_tbl[7])(WORK *) = {
    pls16_01_move, pls16_01_move, pls16_01_move, pls16_01_move, pls16_01_move, pls16_01_move, pls16_00_move,
};

/* One flash of the given type, moved by its entry in free_mv_tbl */
static inline void pls16_put(PLW *pl_w, int type)
{
    WORK *wp = Pull_work(0, 0, 0);

    if (wp) {
        wp->jmp_addr = free_mv_tbl[type];
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->obj_prio = 2;
        wp->type = type;
        wp->be_flag = 1;
    }
}

void pls16_set(PLW *pl_w, unsigned char type)
{
    switch (type) {
    case 0:
        pls16_put(pl_w, 6);
        break;
    case 1:
        pls16_put(pl_w, 0);
        pls16_put(pl_w, 1);
        pls16_put(pl_w, 2);
        pls16_put(pl_w, 3);
        pls16_put(pl_w, 4);
        pls16_put(pl_w, 5);
        break;
    case 2:
        pls16_put(pl_w, 0);
        pls16_put(pl_w, 1);
        pls16_put(pl_w, 2);
        pls16_put(pl_w, 3);
        pls16_put(pl_w, 4);
        pls16_put(pl_w, 5);
        break;
    }
}

static void pls16_00_move(WORK *wp)
{
    static void (*pls16_00_jmp_tbl[4])(WORK *) = { pls16_00_int, pls16_00_mov, pls16_die, pls16_ers };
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
        pls16_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls16_00_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 12);
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.yy.w.h += 68;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls16_00_mov(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        Push_work(wp);
    } else {
        ef_char_move(wp);
    }
}

static void pls16_01_move(WORK *wp)
{
    static void (*pls16_01_jmp_tbl[4])(WORK *) = { pls16_01_int, pls16_01_mov, pls16_die, pls16_ers };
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
        pls16_01_jmp_tbl[wp->routine_0](wp);
    }
}

/* Each of the six by type: its delay in timer0 and its place about the opponent. Late in super combo 11 it
   takes the other animation. */
static void pls16_01_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    unsigned int *buff_ptr;
    short posx;
    short posy;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    if (pw->pl_sp_kind == 11 && pw->routine_3 > 3) {
        ef_char_set(wp, buff_ptr, 13);
    } else {
        ef_char_set(wp, buff_ptr, 12);
    }
    wp->disp_pos = em->disp_pos;
    posx = 0;
    posy = 0;
    switch (wp->type) {
    case 0:
        posx = -32;
        posy = 80;
        wp->timer0 = 0;
        break;
    case 1:
        posx = 36;
        posy = 60;
        wp->timer0 = 1;
        break;
    case 2:
        posx = -16;
        posy = 32;
        wp->timer0 = 2;
        break;
    case 3:
        posx = -48;
        posy = 40;
        wp->timer0 = 4;
        break;
    case 4:
        posx = 48;
        posy = 56;
        wp->timer0 = 5;
        break;
    case 5:
        posx = 8;
        posy = 16;
        wp->timer0 = 7;
        break;
    }
    if (pw->chr_dir) {
        wp->disp_pos.xx.w.h += (short)(posx * wp->scale.x);
    } else {
        wp->disp_pos.xx.w.h -= (short)(posx * wp->scale.x);
    }
    wp->disp_pos.yy.w.h = em->disp_pos.yy.w.h + (short)(posy * pw->scale.y);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls16_01_mov(WORK *wp)
{
    if (--wp->timer0 < 0) {
        wp->timer0 = 0;
        if (wp->trans.seq_type < 0) {
            wp->routine_0++;
            Push_work(wp);
        } else {
            ef_char_move(wp);
        }
    }
}

static void pls16_die(WORK *wp)
{
    Push_work(wp);
}

static void pls16_ers(WORK *wp)
{
    Push_work(wp);
}
