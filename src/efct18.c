/* Anakaris's effects: two sprites that follow the fighter, each a frame of one animation picked by its own
   animation's free_no and efct_no. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "pl18.h"
#include "efct18.h"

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
WORK *efct18_set(PLW *pl_w)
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
    free_char_set(wp);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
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
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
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
}

static void efct_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    efct_char_set(wp);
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

/* Frames 35 to 38 are drawn over the move's effect ef_wk[3], or the fighter; 28 to 34 stand on the floor. */
static void free_char_set(WORK *wp)
{
    EF_CODE *ptr;
    PLW *pw = (PLW *)wp->master_add;
    WORK *mwp;

    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    if (pw->code_ptr->free_no) {
        wp->in_screen = 1;
        if (wp->dir != pw->code_ptr->free_no) {
            wp->dir = pw->code_ptr->free_no;
            ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 1);
            ptr = (EF_CODE *)wp->code_ptr;
            ptr += pw->code_ptr->free_no;
            wp->trans.chr00 = ptr->chr_type0;
            wp->trans.chr01 = ptr->chr_type1;
            wp->trans.chr_cnt = ptr->chr_cnt;
            wp->trans.seq_type = ptr->seq_type;
            wp->trans.pno = ptr->pno;
            wp->code_ptr = (CODE_TBL *)ptr;
        }
    } else {
        wp->in_screen = 0;
        wp->dir = 0;
    }
    if (wp->dir == 35 || wp->dir == 36 || wp->dir == 37 || wp->dir == 38) {
        mwp = PL18_LW(pw)->ef_wk[3];
        if (mwp) {
            wp->obj_prio = mwp->obj_prio;
            wp->prio_level = mwp->prio_level + 1;
        } else {
            wp->obj_prio = pw->obj_prio;
            wp->prio_level = pw->prio_level + 1;
        }
    }
    if (wp->dir == 28 || wp->dir == 29 || wp->dir == 30 || wp->dir == 31 || wp->dir == 32 || wp->dir == 33 ||
        wp->dir == 34) {
        wp->disp_pos.yy.w.h = pw->land_pos;
    }
}

static void efct_char_set(WORK *wp)
{
    EF_CODE *ptr;
    PLW *pw = (PLW *)wp->master_add;

    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    if (pw->code_ptr->efct_no) {
        wp->in_screen = 1;
        if (wp->dir != pw->code_ptr->efct_no) {
            wp->dir = pw->code_ptr->efct_no;
            ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 2);
            ptr = (EF_CODE *)wp->code_ptr;
            ptr += pw->code_ptr->efct_no;
            wp->trans.chr00 = ptr->chr_type0;
            wp->trans.chr01 = ptr->chr_type1;
            wp->trans.chr_cnt = ptr->chr_cnt;
            wp->trans.seq_type = ptr->seq_type;
            wp->trans.pno = ptr->pno;
            wp->code_ptr = (CODE_TBL *)ptr;
        }
    } else {
        wp->in_screen = 0;
        wp->dir = 0;
    }
}
