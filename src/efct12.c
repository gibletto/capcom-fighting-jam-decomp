/* Guy's effect: a translucent sprite that follows him, drawn by his animation's free_no. */
#include "player.h"
#include "work.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "efct12.h"

static void efct12_move(WORK *wp);
static void efct12_int(WORK *wp);
static void efct12_mov(WORK *wp);
static void efct12_die(WORK *wp);
static void efct12_ers(WORK *wp);

WORK *efct12_set(PLW *pl_w)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = efct12_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->be_flag = 1;
    }
    return wp;
}

static void efct12_move(WORK *wp)
{
    static void (*efct12_jmp_tbl[4])(WORK *wp) = {
        efct12_int, efct12_mov, efct12_die, efct12_ers,
    };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->draw_type |= 0x20;
    wp->argb.a = 0.7f;
    if (special_req_ck() == 0) {
        efct12_jmp_tbl[wp->routine_0](wp);
    }
}

/* the sprite the animation asks for, or none */
static inline void efct12_char_set(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);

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
}

static void efct12_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    efct12_char_set(wp);
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void efct12_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    efct12_char_set(wp);
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
}

static void efct12_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void efct12_ers(WORK *wp)
{
    Push_work(wp);
}
