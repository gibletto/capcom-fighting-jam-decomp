/* M. Bison's effects: by type, 0 a sprite on him for as long as his special move's animation marks it, 1 and 2
   sprites thrown off from him that fade out; type0 set throws type 2 the other way. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "pls0a.h"

static void pls0a_move(WORK *wp);
static void type00_move(WORK *wp);
static void type00_int(WORK *wp);
static void type00_mov(WORK *wp);
static void ty00_m00(WORK *wp);
static void type01_move(WORK *wp);
static void type01_int(WORK *wp);
static void type01_mov(WORK *wp);
static void ty01_m00(WORK *wp);
static void type02_move(WORK *wp);
static void type02_int(WORK *wp);
static void type02_mov(WORK *wp);
static void pls0a_die(WORK *wp);
static void pls0a_ers(WORK *wp);

WORK *pls0a_set(PLW *pl_w, unsigned char type, unsigned char type0)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = pls0a_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->type = type;
        wp->type0 = type0;
        wp->be_flag = 1;
    }
    return wp;
}

static void pls0a_move(WORK *wp)
{
    static void (*pls0a_jmp_tbl[3])(WORK *) = { type00_move, type01_move, type02_move };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
    } else if (em->pl_special_req == 0) {
        pls0a_jmp_tbl[wp->type](wp);
    }
}

static void type00_move(WORK *wp)
{
    static void (*pls0a_jmp_tbl[4])(WORK *) = { type00_int, type00_mov, pls0a_die, pls0a_ers };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    pls0a_jmp_tbl[wp->routine_0](wp);
}

static void type00_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 56);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->src_mode = 4;
    wp->dst_mode = 1;
    type00_mov(wp);
}

#pragma auto_inline on
static void type00_mov(WORK *wp)
{
    static void (*type00_mov_tbl[1])(WORK *) = { ty00_m00 };

    type00_mov_tbl[wp->routine_1](wp);
}
#pragma auto_inline reset

/* on him while the special move runs and its animation keeps chr00 set */
static void ty00_m00(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    ef_char_move(wp);
    wp->disp_pos = pw->disp_pos;
    if (pw->trans.chr00 == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
    if (!(pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 7)) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
}

static void type01_move(WORK *wp)
{
    static void (*pls0a_jmp_tbl[4])(WORK *) = { type01_int, type01_mov, pls0a_die, pls0a_ers };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->scale = pw->scale;
    pls0a_jmp_tbl[wp->routine_0](wp);
}

static void type01_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 1);
    wp->draw_type = 0x20;
    wp->argb.a = 1.0f;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    if (wp->chr_dir == 0) {
        wp->disp_pos.xx.w.h += (short)(25.0f * wp->scale.x);
    } else {
        wp->disp_pos.xx.w.h -= (short)(25.0f * wp->scale.x);
    }
    wp->disp_pos.yy.w.h += (short)(92.0f * wp->scale.y);
    wp->rate_x = 0x30000;
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = -0x2000;
    if (wp->chr_dir) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->in_screen = 1;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->timer0 = 30;
    type01_mov(wp);
}

#pragma auto_inline on
static void type01_mov(WORK *wp)
{
    static void (*type01_mov_tbl[1])(WORK *) = { ty01_m00 };

    type01_mov_tbl[wp->routine_1](wp);
}
#pragma auto_inline reset

/* moves and fades out over 30 frames */
static void ty01_m00(WORK *wp)
{
    pl_rate_add((PLW *)wp);
    wp->argb.a -= 1.0f / 30.0f;
    if (wp->timer0-- == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
}

static void type02_move(WORK *wp)
{
    static void (*pls0a_jmp_tbl[4])(WORK *) = { type02_int, type02_mov, pls0a_die, pls0a_ers };
    PLW *pw = (PLW *)wp->master_add;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->scale = pw->scale;
    pls0a_jmp_tbl[wp->routine_0](wp);
}

static void type02_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 0);
    wp->draw_type = 0x20;
    wp->argb.a = 1.0f;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    wp->rate_x = 0x30000;
    wp->rate_gx = -0x3000;
    if (wp->type0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->in_screen = 1;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->timer0 = 16;
    type02_mov(wp);
}

#pragma auto_inline on
/* slows and fades out over 16 frames */
static void type02_mov(WORK *wp)
{
    pl_rate_add((PLW *)wp);
    wp->argb.a -= 1.0f / 16.0f;
    if (wp->timer0-- == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
}
#pragma auto_inline reset

static void pls0a_die(WORK *wp)
{
    wp->in_screen = 0;
    wp->routine_0++;
}

static void pls0a_ers(WORK *wp)
{
    Push_work(wp);
}
