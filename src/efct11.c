/* Hydron's effects: two sprites that follow it, drawn by its animation's free_no and efct_no. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "pl11.h"
#include "efct11.h"

static void free_move(WORK *wp);
static void efct_move(WORK *wp);
static void free_int(WORK *wp);
static void efct_int(WORK *wp);
static void free_mov(WORK *wp);
static void efct_mov(WORK *wp);
static void efct_die(WORK *wp);
static void efct_ers(WORK *wp);
static void free_char_set(WORK *wp);

static inline void efct_char_set(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);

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
}

/* Starts both effects, the free_no one first. */
WORK *efct11_set(PLW *pl_w)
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

/* While the opponent's special move holds the screen, the effects move only on its first frame. */
static void free_move(WORK *wp)
{
    static void (*free_jmp_tbl[4])(WORK *) = { free_int, free_mov, efct_die, efct_ers };
    int checker;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    checker = 1;
    if (em->pl_special_req) {
        checker = 0;
        if (PL11_LW(pw)->free_special_req == 0) {
            checker++;
        }
    }
    if (checker) {
        free_jmp_tbl[wp->routine_0](wp);
    }
    PL11_LW(pw)->free_special_req = em->pl_special_req;
}

static void efct_move(WORK *wp)
{
    static void (*efct_jmp_tbl[4])(WORK *) = { efct_int, efct_mov, efct_die, efct_ers };
    int checker;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 2;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    checker = 1;
    if (em->pl_special_req) {
        checker = 0;
        if (PL11_LW(pw)->efct_special_req == 0) {
            checker++;
        }
    }
    if (checker) {
        efct_jmp_tbl[wp->routine_0](wp);
    }
    PL11_LW(pw)->efct_special_req = em->pl_special_req;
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
    wp->disp_pos = pw->disp_pos;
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
    wp->disp_pos = pw->disp_pos;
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

/* As efct_char_set, and drawn behind it for animations 18 to 25, in front otherwise. */
static void free_char_set(WORK *wp)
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
    if (wp->dir - 18U <= 6 || wp->dir == 25) {
        wp->obj_prio = pw->obj_prio;
        wp->prio_level = pw->prio_level - 1;
    } else {
        wp->obj_prio = pw->obj_prio;
        wp->prio_level = pw->prio_level + 1;
    }
}
