/* M. Bison's effect: a sprite that follows him, drawn by his animation's free_no. */
#include "player.h"
#include "work.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "efct0a.h"

static void efct0a_move(WORK *wp);
static void efct0a_int(WORK *wp);
static void efct0a_mov(WORK *wp);
static void efct0a_die(WORK *wp);
static void efct0a_ers(WORK *wp);
static void efct0a_char_set(WORK *wp);

WORK *efct0a_set(PLW *pl_w)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = efct0a_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->be_flag = 1;
    }
    return wp;
}

static void efct0a_move(WORK *wp)
{
    static void (*efct0a_jmp_tbl[4])(WORK *wp) = {
        efct0a_int, efct0a_mov, efct0a_die, efct0a_ers,
    };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->scale = pw->scale;
    if (special_req_ck() == 0) {
        efct0a_jmp_tbl[wp->routine_0](wp);
    }
}

static void efct0a_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    efct0a_char_set(wp);
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

static void efct0a_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    efct0a_char_set(wp);
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
}

static void efct0a_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void efct0a_ers(WORK *wp)
{
    Push_work(wp);
}

/* the sprite the animation asks for, or none; sprites 80 and 81 are drawn at twice the size, and until the
   sprite's animation marks it (chr01), it is drawn tinted purple */
static void efct0a_char_set(WORK *wp)
{
    unsigned int *buff_ptr;
    PLW *pw;

    pw = (PLW *)wp->master_add;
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
    if (wp->dir == 80 || wp->dir == 81) {
        wp->scale.x = 2.0f * pw->scale.x;
        wp->scale.y = 2.0f * pw->scale.y;
    } else {
        wp->scale.x = pw->scale.x;
        wp->scale.y = pw->scale.y;
    }
    if (wp->trans.chr01 == 0) {
        wp->draw_type = 0x400;
        wp->argb.r = 0.6f;
        wp->argb.g = 0.3f;
        wp->argb.b = 0.6f;
    } else {
        wp->draw_type = 0;
        wp->argb.r = 1.0f;
        wp->argb.g = 1.0f;
        wp->argb.b = 1.0f;
    }
}
