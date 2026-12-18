/* Yun's effect objects, drawn from his pictures at his size and colour, each kind by its own steps: one at his
   place with his voice (kind 0), one falling to his floor (1), one shown once he hits (2), one sliding off along
   the floor (3), and ones at the marks his frames (4) and his shot's frames (5) name. Their steps wait while the
   opponent's super is starting. */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "q_sound.h"
#include "pls2c.h"

static void pls2c_move(WORK *wp);
static void type00_move(WORK *wp);
static void type00_int(WORK *wp);
static void type00_mov(WORK *wp);
static void type01_move(WORK *wp);
static void type01_int(WORK *wp);
static void type01_mov(WORK *wp);
static void type02_move(WORK *wp);
static void type02_int(WORK *wp);
static void type02_mov(WORK *wp);
static void type03_move(WORK *wp);
static void type03_int(WORK *wp);
static void type03_mov(WORK *wp);
static void type04_move(WORK *wp);
static void type04_int(WORK *wp);
static void type04_mov(WORK *wp);
static void type05_move(WORK *wp);
static void type05_int(WORK *wp);
static void type05_mov(WORK *wp);
static void pls2c_die(WORK *wp);
static void pls2c_ers(WORK *wp);
static void pls2c_char_set(WORK *wp, int no);

/* an object of kind type at his place; type0 is kept for its steps */
void pls2c_set(PLW *pw, char type, char type0)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0))) {
        wp->be_flag = 1;
        wp->jmp_addr = pls2c_move;
        wp->type = type;
        wp->type0 = type0;
        wp->master_add = (WORK *)pw;
        wp->pl_type = pw->pl_type;
        wp->pl_no = pw->pl_id;
        wp->square_flag = 0;
        wp->obj_color = pw->obj_color;
        wp->color_flag = 1;
        wp->obj_prio = pw->obj_prio;
        wp->prio_level = pw->prio_level - 1;
        wp->disp_pos = pw->disp_pos;
    }
}

static void pls2c_move(WORK *wp)
{
    static void (*pls2c_jmp_tbl[6])(WORK *) = {
        type00_move, type01_move, type02_move, type03_move, type04_move, type05_move,
    };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
    } else if (em->pl_special_req == 0) {
        pls2c_jmp_tbl[wp->type](wp);
    }
}

static void type00_move(WORK *wp)
{
    static void (*pls2c_ty00_tbl[4])(WORK *) = { type00_int, type00_mov, pls2c_die, pls2c_ers };

    pls2c_ty00_tbl[wp->routine_0](wp);
}

/* picture 5 at his place */
static void type00_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->in_screen = 1;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    pls2c_char_set(wp, 5);
    wp->draw_type = pw->draw_type;
    wp->scale = pw->scale;
    wp->argb = pw->argb;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->obj_color = pw->obj_color;
    wp->color_flag = 1;
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* his voice 4 at the animation's mark */
static void type00_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    } else {
        ef_char_move(wp);
        if (wp->trans.chr01 == 1) {
            wp->trans.chr01 = 0;
            pl_speech(pw, 4);
        }
    }
}

static void type01_move(WORK *wp)
{
    static void (*pls2c_ty01_tbl[4])(WORK *) = { type01_int, type01_mov, pls2c_die, pls2c_ers };

    pls2c_ty01_tbl[wp->routine_0](wp);
}

/* picture 6, ahead of him and 208 up, falling back toward him */
static void type01_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->in_screen = 1;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    pls2c_char_set(wp, 6);
    wp->draw_type = pw->draw_type;
    wp->scale = pw->scale;
    wp->argb = pw->argb;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->obj_color = pw->obj_color;
    wp->color_flag = 1;
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h += (short)(104.0f * pw->scale.x);
        wp->rate_x = -0x40000;
    } else {
        wp->disp_pos.xx.w.h -= (short)(104.0f * pw->scale.x);
        wp->rate_x = 0x40000;
    }
    wp->disp_pos.yy.w.h += (short)(208.0f + pw->scale.y);
    wp->rate_gx = 0;
    wp->rate_y = -0x80000;
    wp->rate_gy = 0;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* falling to his floor, then picture 7 */
static void type01_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->routine_1 == 0) {
        wp->disp_pos.xx.l += wp->rate_x;
        wp->disp_pos.yy.l += wp->rate_y;
        if (pw->land_pos > wp->disp_pos.yy.w.h) {
            wp->routine_1++;
            wp->disp_pos.yy.w.h = pw->land_pos;
            wp->disp_pos.yy.w.l = 0;
            pls2c_char_set(wp, 7);
        } else {
            ef_char_move(wp);
        }
    } else {
        ef_char_move(wp);
    }
}

static void type02_move(WORK *wp)
{
    static void (*pls2c_ty02_tbl[4])(WORK *) = { type02_int, type02_mov, pls2c_die, pls2c_ers };

    pls2c_ty02_tbl[wp->routine_0](wp);
}

/* picture 0 at his place, hidden */
static void type02_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->in_screen = 0;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    pls2c_char_set(wp, 0);
    wp->draw_type = pw->draw_type;
    wp->scale = pw->scale;
    wp->argb = pw->argb;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->obj_color = pw->obj_color;
    wp->color_flag = 1;
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* shown once he hits; gone if his frame's mark leaves 17 first */
static void type02_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->routine_3 == 0) {
        if (pw->hit_flag) {
            wp->routine_3++;
            wp->in_screen = 1;
        } else if (pw->trans.chr00 != 17) {
            wp->routine_0++;
            wp->in_screen = 0;
        }
    } else {
        ef_char_move(wp);
        if (wp->trans.seq_type < 0) {
            wp->routine_0++;
            wp->in_screen = 0;
        }
    }
}

static void type03_move(WORK *wp)
{
    static void (*pls2c_ty03_tbl[4])(WORK *) = { type03_int, type03_mov, pls2c_die, pls2c_ers };

    pls2c_ty03_tbl[wp->routine_0](wp);
}

/* picture 4 beside him, at his speeds */
static void type03_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->in_screen = 1;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    pls2c_char_set(wp, 4);
    wp->draw_type = pw->draw_type;
    wp->scale = pw->scale;
    wp->argb = pw->argb;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = -1;
    wp->obj_color = pw->obj_color;
    wp->color_flag = 1;
    wp->chr_dir = pw->chr_dir;
    wp->rate_x = pw->rate_x;
    wp->rate_gx = pw->rate_gx;
    wp->rate_y = pw->rate_y;
    wp->rate_gy = pw->rate_gy;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.w.h += wp->chr_dir == 0 ? -40 : 40;
    wp->disp_pos.yy.w.h -= 39;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* until it lands, then sliding on until it leaves the screen */
static void type03_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->routine_1 == 0) {
        pl_rate_add((PLW *)wp);
        if (wp->disp_pos.yy.w.h <= pw->land_pos) {
            wp->disp_pos.yy.w.h = pw->land_pos;
            wp->disp_pos.yy.w.l = 0;
            wp->routine_1++;
            wp->trans.chr_cnt = 1;
        }
    } else {
        wp->disp_pos.xx.l += wp->rate_x;
        if (screen_lr_ck(wp) == 0) {
            wp->routine_0++;
            wp->routine_1 = 0;
        }
    }
    ef_char_move(wp);
}

static void type04_move(WORK *wp)
{
    static void (*pls2c_ty04_tbl[4])(WORK *) = { type04_int, type04_mov, pls2c_die, pls2c_ers };

    pls2c_ty04_tbl[wp->routine_0](wp);
}

static void type04_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->in_screen = 0;
    wp->table_bin = pw->table_bin;
    pls2c_char_set(wp, 8);
    wp->draw_type = pw->draw_type;
    wp->scale = pw->scale;
    wp->argb = pw->argb;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = 1;
    wp->obj_color = pw->obj_color;
    wp->color_flag = 1;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* At the mark his frame names (pl_free), its picture at its place by him, until its animation ends. None while
   he is hit. */
static void type04_mov(WORK *wp)
{
    static short type04_pos_tbl[18][2] = {
        { 0, 0 },    { -48, 0 },  { -76, 0 },  { -64, -2 }, { -42, -1 }, { -16, 0 },
        { -64, 0 },  { -48, -3 }, { -44, -2 }, { -58, -2 }, { -36, -1 }, { -32, -1 },
        { -68, -3 }, { -64, -2 }, { -86, -1 }, { -50, -1 }, { -24, -1 }, { -36, -1 },
    };
    static unsigned char type04_chr_tbl[18] = { 8, 8, 8, 9, 9, 9, 9, 10, 8, 8, 8, 8, 10, 9, 9, 8, 8, 8 };
    PLW *pw = (PLW *)wp->master_add;
    char chr_no;

    if (wp->routine_1 == 0) {
        if (pw->pl_damage_flag) {
            wp->routine_1 = 0;
        } else if ((chr_no = pw->code_ptr->pl_free)) {
            wp->routine_1++;
            wp->in_screen = 1;
            wp->disp_pos = pw->disp_pos;
            wp->chr_dir = pw->chr_dir;
            if (wp->chr_dir == 0) {
                wp->disp_pos.xx.w.h += type04_pos_tbl[chr_no][0];
            } else {
                wp->disp_pos.xx.w.h -= type04_pos_tbl[chr_no][0];
            }
            wp->disp_pos.yy.w.h += type04_pos_tbl[chr_no][1];
            pls2c_char_set(wp, type04_chr_tbl[chr_no]);
        }
    } else {
        ef_char_move(wp);
        if (wp->trans.seq_type < 0) {
            wp->routine_1 = 0;
            wp->in_screen = 0;
        }
    }
}

static void type05_move(WORK *wp)
{
    static void (*pls2c_ty05_tbl[4])(WORK *) = { type05_int, type05_mov, pls2c_die, pls2c_ers };

    pls2c_ty05_tbl[wp->routine_0](wp);
}

static void type05_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->in_screen = 0;
    wp->table_bin = pw->table_bin;
    pls2c_char_set(wp, 8);
    wp->draw_type = pw->draw_type;
    wp->scale = pw->scale;
    wp->argb = pw->argb;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = 1;
    wp->obj_color = pw->obj_color;
    wp->color_flag = 1;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* Picture 8 at the mark his shot's frame names, by the shot, until its animation ends; gone with the shot. */
static void type05_mov(WORK *wp)
{
    static short type05_pos_tbl[6][2] = { { 0, 0 }, { -44, -2 }, { -54, -1 }, { -36, -1 }, { -32, 1 }, { -43, -3 } };
    HITW *shl = ((PLW *)wp->master_add)->pl_shl_adrs;
    char chr_no;

    if (wp->routine_1 == 0) {
        if (shl->routine_0 >= 2) {
            wp->routine_0++;
            wp->in_screen = 0;
            return;
        }
        if ((chr_no = shl->code_ptr->pl_free)) {
            wp->routine_1++;
            wp->in_screen = 1;
            wp->disp_pos = shl->disp_pos;
            wp->chr_dir = shl->chr_dir;
            if (wp->chr_dir) {
                wp->disp_pos.xx.w.h += type05_pos_tbl[chr_no][0];
            } else {
                wp->disp_pos.xx.w.h -= type05_pos_tbl[chr_no][0];
            }
            wp->disp_pos.yy.w.h += type05_pos_tbl[chr_no][1];
            pls2c_char_set(wp, 8);
        }
    } else {
        ef_char_move(wp);
        if (wp->trans.seq_type < 0) {
            wp->routine_1 = 0;
            wp->in_screen = 0;
        }
    }
}

static void pls2c_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void pls2c_ers(WORK *wp)
{
    Push_work(wp);
}

/* a picture from his effects' table */
static inline void pls2c_char_set(WORK *wp, int no)
{
    PLW *pw = (PLW *)wp->master_add;

    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), no);
}
