/* Rose's effect: a sprite drawn by its animation's free_no, at the fighter's place moved by the frame's
   offset. */
#include "player.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "efct13.h"

static void efct13_move(WORK *wp);
static void efct13_int(WORK *wp);
static void efct13_mov(WORK *wp);
static void efct13_die(WORK *wp);
static void efct13_ers(WORK *wp);
static void efct13_char_set(WORK *wp);

/* by free_no: the sprite's x and y from the fighter's place, x toward its front */
static short efct09_pos_tbl[129][2] = {
    { 0, 0 }, { 0, 0 }, { 0, -28 }, { 16, 0 }, { 0, 0 }, { 0, 0 }, { 0, -24 }, { 0, -24 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 93, 69 }, { 93, 69 }, { 93, 69 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { -4, -16 }, { -6, -20 }, { -4, -20 }, { 49, 82 }, { 49, 82 },
    { 49, 82 }, { 49, 82 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 16, 0 }, { 16, 0 }, { 16, 0 }, { 8, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 64 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 0, 0 },
};

WORK *efct13_set(PLW *pl_w)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = efct13_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->be_flag = 1;
    }
    return wp;
}

/* drawn just behind the fighter; it holds still while a special move stops the screen */
static void efct13_move(WORK *wp)
{
    static void (*efct13_jmp_tbl[4])(WORK *) = { efct13_int, efct13_mov, efct13_die, efct13_ers };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (special_req_ck() == 0) {
        efct13_jmp_tbl[wp->routine_0](wp);
    }
}

static void efct13_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    wp->disp_pos = pw->disp_pos;
    efct13_char_set(wp);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* gone once the fighter's work is another's */
static void efct13_mov(WORK *wp)
{
    if (wp->pl_type != wp->master_add->pl_type) {
        Push_work(wp);
    } else {
        efct13_char_set(wp);
    }
}

static void efct13_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void efct13_ers(WORK *wp)
{
    Push_work(wp);
}

/* The frame free_no names, set when it changes; 0 hides it. */
static void efct13_char_set(WORK *wp)
{
    unsigned int *buff_ptr;
    short posx;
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
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    posx = efct09_pos_tbl[pw->code_ptr->free_no][0];
    wp->disp_pos.yy.w.h += efct09_pos_tbl[pw->code_ptr->free_no][1];
    if (wp->chr_dir == 0) {
        posx = -posx;
    }
    wp->disp_pos.xx.w.h += posx;
}
