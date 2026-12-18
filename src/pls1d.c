/* Kenji's effect objects: the three shadows of its 41236K's slide and jumps (types 0 to 2), and the mark of its win
   pose on the opponent's ground (3). */
#include "player.h"
#include "work.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pls1d.h"

static void pls1d_00_move(WORK *wp);
static void pls1d_03_move(WORK *wp);
static void pls1d_00_int(WORK *wp);
static void pls1d_03_int(WORK *wp);
static void pls1d_00_mov(WORK *wp);
static void pls1d_03_mov(WORK *wp);
static void pls1d_die(WORK *wp);
static void pls1d_ers(WORK *wp);

/* an effect of type kind for pl_w */
inline static void free_set(PLW *pl_w, unsigned char kind)
{
    static void (*free_mv_tbl[4])(WORK *) = { pls1d_00_move, pls1d_00_move, pls1d_00_move, pls1d_03_move };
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

void pls1d_set(PLW *pl_w, unsigned char type)
{
    switch (type) {
    case 0:
        free_set(pl_w, 0);
        free_set(pl_w, 1);
        free_set(pl_w, 2);
        break;
    case 1:
        free_set(pl_w, 3);
        break;
    }
}

static void pls1d_00_move(WORK *wp)
{
    static void (*pls1d_00_jmp_tbl[4])(WORK *) = { pls1d_00_int, pls1d_00_mov, pls1d_die, pls1d_ers };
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
        pls1d_00_jmp_tbl[wp->routine_0](wp);
    }
}

/* the mark is drawn just behind the opponent */
static void pls1d_03_move(WORK *wp)
{
    static void (*pls1d_03_jmp_tbl[4])(WORK *) = { pls1d_03_int, pls1d_03_mov, pls1d_die, pls1d_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls1d_03_jmp_tbl[wp->routine_0](wp);
    }
}

/* each shadow takes the path of one strength; the one of the strength used goes at once */
static void pls1d_00_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    wp->disp_pos.yy.w.l = 0; /* the copy below overwrites it */
    wp->disp_pos = pw->disp_pos;
    wp->rate_x = 0x50000;
    wp->rate_gx = 0;
    wp->rate_y = 0x75000;
    wp->rate_gy = -0x5000;
    wp->chr_dir = pw->chr_dir;
    rate_x_dir((PLW *)wp);
    if (wp->type == 0) {
        ef_char_set(wp, buff_ptr, 13);
    } else {
        ef_char_set(wp, buff_ptr, 14);
        if (wp->type == 1) {
            wp->rate_y = 0x3A800;
            wp->rate_gy = -0x2800;
        } else {
            wp->rate_y = 0x8A000;
            wp->rate_gy = -0x6000;
        }
    }
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->timer0 = 36;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    if (wp->type == pw->atck_level) {
        wp->routine_0++;
        Push_work(wp);
    }
}

static void pls1d_03_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    wp->disp_pos = em->disp_pos;
    wp->disp_pos.yy.w.h = 0;
    ef_char_set(wp, buff_ptr, 16);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* a shadow lasts while Kenji is still in the 41236K's run and its time lasts, keeping to Kenji's x */
static void pls1d_00_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 7 || pw->routine_3 != 1 ||
        pw->pl_sp_kind != 9) {
        wp->routine_0++;
        Push_work(wp);
    } else if (--wp->timer0 <= 0) {
        wp->routine_0++;
        Push_work(wp);
    } else {
        ef_char_move(wp);
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h;
        if (wp->type) {
            pl_rate_add_y((PLW *)wp);
        }
    }
}

static void pls1d_03_mov(WORK *wp)
{
    ef_char_move(wp);
}

static void pls1d_die(WORK *wp)
{
    Push_work(wp);
}

static void pls1d_ers(WORK *wp)
{
    Push_work(wp);
}
