/* The flash where a shot is reflected, at the shot's place; type picks one of its two animations. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "pls13.h"

static void pls13_move(WORK *wp);
static void pls13_int(WORK *wp);
static void pls13_mov(WORK *wp);
static void pls13_die(WORK *wp);
static void pls13_ers(WORK *wp);

void pls13_reflect_set(PLW *pl_w, HITW *work1, unsigned char type)
{
    WORK *wp;

    switch (type) {
    case 0:
        wp = Pull_work(0, 0, 0);
        if (wp) {
            wp->jmp_addr = pls13_move;
            wp->master_add = (WORK *)pl_w;
            wp->pl_type = pl_w->pl_type;
            wp->pl_no = pl_w->pl_no;
            wp->square_flag = 0;
            wp->disp_pos = work1->disp_pos;
            wp->obj_prio = 2;
            wp->type = 0;
            wp->be_flag = 1;
        }
        break;
    case 1:
        wp = Pull_work(0, 0, 0);
        if (wp) {
            wp->jmp_addr = pls13_move;
            wp->master_add = (WORK *)pl_w;
            wp->pl_type = pl_w->pl_type;
            wp->pl_no = pl_w->pl_no;
            wp->square_flag = 0;
            wp->disp_pos = work1->disp_pos;
            wp->obj_prio = 2;
            wp->type = 1;
            wp->be_flag = 1;
        }
        break;
    }
}

static void pls13_move(WORK *wp)
{
    static void (*pls13_jmp_tbl[4])(WORK *) = { pls13_int, pls13_mov, pls13_die, pls13_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type | 0x40;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls13_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls13_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    if (wp->type == 0) {
        ef_char_set(wp, buff_ptr, 130);
    } else {
        ef_char_set(wp, buff_ptr, 142);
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

static void pls13_mov(WORK *wp)
{
    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    }
}

static void pls13_die(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        Push_work(wp);
    } else {
        ef_char_move(wp);
    }
}

static void pls13_ers(WORK *wp)
{
    Push_work(wp);
}
