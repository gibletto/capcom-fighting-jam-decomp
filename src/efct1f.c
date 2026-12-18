/* Felicia's effect: a sprite that follows it, drawn by its animation's free_no and placed by its efct_no. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "efct1f.h"

static void free_move(WORK *wp);
static void free_int(WORK *wp);
static void free_mov(WORK *wp);
static void efct_die(WORK *wp);
static void efct_ers(WORK *wp);

/* The sprite of the animation's free_no: started when it changes, run on while it doesn't, hidden for none. */
inline static void free_char_set(WORK *wp)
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

WORK *efct1f_set(PLW *pl_w)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = free_move;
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

static void free_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    free_char_set(wp);
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* efct_no moves the sprite from Felicia's place, back from where it faces, and may turn it round (dir). */
static void free_mov(WORK *wp)
{
    short x_adj;
    char dir;
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    free_char_set(wp);
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    switch (pw->code_ptr->efct_no) {
    default:
        x_adj = 0;
        dir = 0;
        break;
    case 1:
        x_adj = -44;
        dir = 0;
        break;
    case 2:
        x_adj = -92;
        dir = 2;
        wp->disp_pos.yy.w.h += 50;
        break;
    case 3:
        x_adj = -146;
        dir = 0;
        wp->disp_pos.yy.w.h -= 6;
        break;
    case 4:
        x_adj = -92;
        dir = 1;
        wp->disp_pos.yy.w.h += 2;
        break;
    }
    if (wp->chr_dir) {
        x_adj = -x_adj;
    }
    wp->disp_pos.xx.w.h += x_adj;
    wp->chr_dir ^= dir;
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
