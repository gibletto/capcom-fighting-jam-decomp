/* Felicia's effect objects: a burst that flies off it and lands (pls1f_set), and six marks drawn about the opponent
   one after another (pls1f_noroi_set). */
#include "player.h"
#include "work.h"
#include "system.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pls1f.h"

static void pls1f_move(WORK *wp);
static void pls1f_int(WORK *wp);
static void pls1f_mov(WORK *wp);
static void pls1f_die(WORK *wp);
static void pls1f_ers(WORK *wp);
static void pls1f_noroi_move(WORK *wp);
static void pls1f_noroi_int(WORK *wp);
static void pls1f_noroi_mov(WORK *wp);

void pls1f_set(PLW *pl_w, unsigned char type)
{
    WORK *wp;

    switch (type) {
    case 0:
        if ((wp = Pull_work(0, 0, 0)) != 0) {
            wp->jmp_addr = pls1f_move;
            wp->master_add = (WORK *)pl_w;
            wp->pl_type = pl_w->pl_type;
            wp->pl_no = pl_w->pl_id;
            wp->square_flag = 0;
            wp->obj_prio = 2;
            wp->type = 0;
            wp->be_flag = 1;
        }
        break;
    }
}

static void pls1f_move(WORK *wp)
{
    static void (*pls1f_jmp_tbl[4])(WORK *) = { pls1f_int, pls1f_mov, pls1f_die, pls1f_ers };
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
        pls1f_jmp_tbl[wp->routine_0](wp);
    }
}

/* dir keeps the strength, which sets how far it flies */
static void pls1f_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 0);
    wp->dir = pw->atck_level;
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->disp_pos.yy.w.h = pw->land_pos;
    wp->rate_gx = 0;
    wp->rate_gy = -0x3000;
    switch (pw->atck_level) {
    case 0:
        wp->rate_x = 0x90000;
        wp->rate_y = 0x28000;
        break;
    case 1:
        wp->rate_x = 0x58000;
        wp->rate_y = 0x38000;
        break;
    case 2:
        wp->rate_x = 0x74000;
        wp->rate_y = 0x40000;
        break;
    }
    if (wp->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->disp_pos.yy.w.h -= 8;
    } else {
        wp->disp_pos.yy.w.h += 8;
    }
    wp->disp_pos.yy.w.h += 32;
}

/* It flies until Felicia's animation reaches its strength's mark, or lands; landed, it bounces once. */
static void pls1f_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);

    if (wp->routine_1 == 0) {
        ef_char_move(wp);
        if (pw->trans.chr01 == wp->dir + 112) {
            wp->routine_0++;
            ef_char_set(wp, buff_ptr, 2);
        } else {
            pl_rate_add((PLW *)wp);
            if (wp->rate_y < 0) {
                wp->rate_gy = -0x10000;
                if (pw->land_pos > wp->disp_pos.yy.w.h) {
                    wp->routine_1++;
                    wp->disp_pos.yy.w.h = pw->land_pos;
                    wp->disp_pos.yy.w.l = 0;
                    ef_char_set(wp, buff_ptr, 1);
                }
            }
        }
    } else {
        ef_char_move(wp);
        if (wp->trans.chr01 == 0) {
            wp->routine_0++;
            wp->timer0 = 64;
            if (wp->rate_y < 0) {
                wp->rate_y = -(wp->rate_y >> 1);
            }
        }
    }
}

/* A mark goes when its animation ends; the burst, landed, blinks out over timer0 frames. */
static void pls1f_die(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);

    ef_char_move(wp);
    if (wp->routine_1 == 0) {
        if (wp->trans.seq_type < 0) {
            wp->routine_0++;
            Push_work(wp);
        }
    } else {
        if (--wp->timer0 <= 0) {
            wp->routine_0++;
        } else {
            pl_rate_add((PLW *)wp);
            if (wp->rate_y < 0 && pw->land_pos > wp->disp_pos.yy.w.h) {
                wp->routine_0++;
                wp->disp_pos.yy.w.h = pw->land_pos;
                wp->disp_pos.yy.w.l = 0;
                ef_char_set(wp, buff_ptr, 1);
            }
        }
        if ((Sys->system_timer + wp->pl_no) & 1) {
            wp->in_screen = 1;
        } else {
            wp->in_screen = 0;
        }
    }
}

static void pls1f_ers(WORK *wp)
{
    Push_work(wp);
}

/* a mark of type kind for pl_w */
inline static void noroi_free_set(PLW *pl_w, unsigned char kind)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = pls1f_noroi_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->obj_prio = 2;
        wp->type = kind;
        wp->be_flag = 1;
    }
}

void pls1f_noroi_set(PLW *pl_w)
{
    noroi_free_set(pl_w, 0);
    noroi_free_set(pl_w, 1);
    noroi_free_set(pl_w, 2);
    noroi_free_set(pl_w, 3);
    noroi_free_set(pl_w, 4);
    noroi_free_set(pl_w, 5);
}

static void pls1f_noroi_move(WORK *wp)
{
    static void (*pls1f_noroi_jmp_tbl[4])(WORK *) = { pls1f_noroi_int, pls1f_noroi_mov, pls1f_die, pls1f_ers };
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
        pls1f_noroi_jmp_tbl[wp->routine_0](wp);
    }
}

/* Each mark sits at its own place about the opponent and shows after its own delay, timer0. */
static void pls1f_noroi_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    short posx;
    short posy;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 31);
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

static void pls1f_noroi_mov(WORK *wp)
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
