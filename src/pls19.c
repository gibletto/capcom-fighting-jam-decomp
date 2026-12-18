/* Jedah's effect objects, each kind by its own steps. Most are drawn from its animation while a move runs and go
   when the move ends; special move 4 throws spears from 32 places about the opponent and sparks about either
   fighter. */
#include "player.h"
#include "work.h"
#include "scroll.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pl19.h"
#include "pls19.h"

static void pls19_fr0_move(WORK *wp);
static void pls19_fr1_move(WORK *wp);
static void pls19_fr2_move(WORK *wp);
static void pls19_fr3_move(WORK *wp);
static void pls19_fr4_move(WORK *wp);
static void pls19_fr5_move(WORK *wp);
static void pls19_fr6_move(WORK *wp);
static void pls19_fr7_move(WORK *wp);
static void pls19_fr8_move(WORK *wp);
static void pls19_bk0_move(WORK *wp);
static void pls19_bk1_move(WORK *wp);
static void pls19_bk2_move(WORK *wp);
static void pls19_bk3_move(WORK *wp);
static void pls19_bk4_move(WORK *wp);
static void pls19_fr0_int(WORK *wp);
static void pls19_fr1_int(WORK *wp);
static void pls19_fr2_int(WORK *wp);
static void pls19_fr3_int(WORK *wp);
static void pls19_fr4_int(WORK *wp);
static void pls19_fr5_int(WORK *wp);
static void pls19_fr6_int(WORK *wp);
static void pls19_fr8_int(WORK *wp);
static void pls19_fr7_int(WORK *wp);
static void pls19_bk0_int(WORK *wp);
static void pls19_bk1_int(WORK *wp);
static void pls19_bk2_int(WORK *wp);
static void pls19_bk3_int(WORK *wp);
static void pls19_bk4_int(WORK *wp);
static void pls19_00_mov(WORK *wp);
static void pls19_01_mov(WORK *wp);
static void pls19_fr1_mov(WORK *wp);
static void pls19_bk3_mov(WORK *wp);
static void pls19_bk4_mov(WORK *wp);
static void pls19_fr4_mov(WORK *wp);
static void pls19_fr5_mov(WORK *wp);
static void pls19_fr6_mov(WORK *wp);
static void pls19_fr8_mov(WORK *wp);
static void pls19_die(WORK *wp);
static void pls19_ers(WORK *wp);

/* an effect drawn in front of the fighter, at its place */
static inline void free_set(PLW *pl_w, unsigned char type)
{
    static void (*free_mv_tbl[9])(WORK *) = {
        pls19_fr0_move, pls19_fr1_move, pls19_fr2_move, pls19_fr3_move, pls19_fr4_move,
        pls19_fr5_move, pls19_fr6_move, pls19_fr7_move, pls19_fr8_move,
    };
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0))) {
        wp->jmp_addr = free_mv_tbl[type];
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->disp_pos = pl_w->disp_pos;
        wp->type = type;
        wp->be_flag = 1;
    }
}

/* an effect mostly drawn behind the fighter */
static inline void efct_set(PLW *pl_w, unsigned char type)
{
    static void (*efct_mv_tbl[5])(WORK *) = {
        pls19_bk0_move, pls19_bk1_move, pls19_bk2_move, pls19_bk3_move, pls19_bk4_move,
    };
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0))) {
        wp->jmp_addr = efct_mv_tbl[type];
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->type = type;
        wp->be_flag = 1;
    }
}

void pls19_set(PLW *pl_w, unsigned char type)
{
    switch (type) {
    case 0:
        free_set(pl_w, 0);
        efct_set(pl_w, 0);
        break;
    case 1:
        free_set(pl_w, 1);
        free_set(pl_w, 2);
        efct_set(pl_w, 1);
        break;
    case 2:
        free_set(pl_w, 3);
        break;
    case 3:
        free_set(pl_w, 4);
        break;
    case 4:
        efct_set(pl_w, 2);
        break;
    case 5:
        free_set(pl_w, 5);
        break;
    case 6:
        free_set(pl_w, 6);
        break;
    case 7:
        efct_set(pl_w, 4);
        break;
    case 8:
        free_set(pl_w, 7);
        break;
    case 9:
        free_set(pl_w, 8);
        break;
    }
}

/* Each kind takes its scale, and most their place in the drawing order, from the fighter or the opponent; none
   moves while the opponent holds the game still for a special. */

static void pls19_fr0_move(WORK *wp)
{
    static void (*pls19_fr0_jmp_tbl[4])(WORK *) = { pls19_fr0_int, pls19_00_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr0_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr1_move(WORK *wp)
{
    static void (*pls19_fr1_jmp_tbl[4])(WORK *) = { pls19_fr1_int, pls19_fr1_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level - 2;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr1_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr2_move(WORK *wp)
{
    static void (*pls19_fr2_jmp_tbl[4])(WORK *) = { pls19_fr2_int, pls19_01_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level - 2;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr2_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr3_move(WORK *wp)
{
    static void (*pls19_fr3_jmp_tbl[4])(WORK *) = { pls19_fr3_int, pls19_01_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level + 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr3_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr4_move(WORK *wp)
{
    static void (*pls19_fr4_jmp_tbl[4])(WORK *) = { pls19_fr4_int, pls19_fr4_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level - 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr4_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr5_move(WORK *wp)
{
    static void (*pls19_fr5_jmp_tbl[4])(WORK *) = { pls19_fr5_int, pls19_fr5_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr5_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr6_move(WORK *wp)
{
    static void (*pls19_fr6_jmp_tbl[4])(WORK *) = { pls19_fr6_int, pls19_fr6_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr6_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr7_move(WORK *wp)
{
    static void (*pls19_fr7_jmp_tbl[4])(WORK *) = { pls19_fr7_int, pls19_bk4_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr7_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_fr8_move(WORK *wp)
{
    static void (*pls19_fr8_jmp_tbl[4])(WORK *) = { pls19_fr8_int, pls19_fr8_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_fr8_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_bk0_move(WORK *wp)
{
    static void (*pls19_jmp_tbl[4])(WORK *) = { pls19_bk0_int, pls19_00_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_bk1_move(WORK *wp)
{
    static void (*pls19_bk1_jmp_tbl[4])(WORK *) = { pls19_bk1_int, pls19_01_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level + 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_bk1_jmp_tbl[wp->routine_0](wp);
    }
}

/* It stops while the opponent is in a throw. */
static void pls19_bk2_move(WORK *wp)
{
    static void (*pls19_bk2_jmp_tbl[4])(WORK *) = { pls19_bk2_int, pls19_01_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->scale = pw->scale;
    if (em->damage_new >= 0 && em->pl_special_req == 0) {
        pls19_bk2_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_bk3_move(WORK *wp)
{
    static void (*pls19_bk3_jmp_tbl[4])(WORK *) = { pls19_bk3_int, pls19_bk3_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_bk3_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls19_bk4_move(WORK *wp)
{
    static void (*pls19_bk4_jmp_tbl[4])(WORK *) = { pls19_bk4_int, pls19_bk4_mov, pls19_die, pls19_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls19_bk4_jmp_tbl[wp->routine_0](wp);
    }
}

/* special move 3's grab, at catch_x */
static void pls19_fr0_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[0] = wp;
    wp->table_bin = pw->table_bin;
    wp->dir = 44;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 44);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.l = PL19_LW(pw)->catch_x;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls19_fr1_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[1] = wp;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 26);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.l = pw->rate_x;
    wp->disp_pos.yy.w.h = pw->land_pos - 96;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls19_fr2_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[3] = wp;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 27);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.l = pw->rate_x;
    wp->disp_pos.yy.w.h = pw->land_pos - 96;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* special move 5's thrown piece, at ball_x */
static void pls19_fr3_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[1] = wp;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 10);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.l = PL19_LW(pw)->ball_x;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* drawn with the thrown piece */
static void pls19_fr4_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    WORK *mwp;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[2] = wp;
    mwp = PL19_LW(pw)->ef_wk[1];
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 19);
    wp->draw_type = mwp->draw_type;
    wp->argb = mwp->argb;
    wp->scale = mwp->scale;
    wp->disp_pos = mwp->disp_pos;
    wp->scale = mwp->scale;
    wp->color_flag = 1;
    wp->obj_color = mwp->obj_color;
    wp->chr_dir = mwp->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* rises from 83 ahead of the fighter and 70 up, then falls; it changes on reaching the floor */
static void pls19_fr5_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    PL19_LW(pw)->ef_wk[2] = wp;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 46);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(83.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(83.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(70.0f * pw->scale.y);
    wp->scale = pw->scale;
    wp->rate_x = 0;
    wp->rate_gx = 0;
    wp->rate_y = -0x10000;
    wp->rate_gy = -0x3000;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* a spear from the place spear_no picks of 32 about the opponent, in front of or behind the fighter by it */
static void pls19_fr6_int(WORK *wp)
{
    unsigned char spear_chr_tbl[32] = {
        10, 1, 13, 4, 2, 8, 9, 14, 11, 0, 15, 6, 7, 3, 12, 5, 8, 6, 1, 10, 13, 9, 0, 15, 5, 3, 11, 14, 7, 2, 12, 4,
    };
    unsigned char spear_win_tbl[16] = { 0, 1, 0, 0, 0, 1, 1, 1, 0, 1, 0, 0, 0, 1, 1, 1 };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    wp->dir = spear_chr_tbl[PL19_LW(pw)->spear_no];
    ef_char_set(wp, buff_ptr, wp->dir + 28);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = em->disp_pos;
    wp->disp_pos.yy.w.h += 64;
    wp->rate_y = (short)(pw->land_pos - 192);
    wp->scale = pw->scale;
    wp->obj_prio = pw->obj_prio;
    if (spear_win_tbl[wp->dir]) {
        wp->prio_level = pw->prio_level - 1;
    } else {
        wp->prio_level = pw->prio_level + 1;
    }
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* a spark somewhere about the fighter or the opponent, as spark_side has it */
static void pls19_fr8_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_0++;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 56);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (PL19_LW(pw)->spark_side) {
        wp->disp_pos = pw->disp_pos;
    } else {
        wp->disp_pos = em->disp_pos;
    }
    wp->disp_pos.xx.w.h += (short)((Rnd() & 0x3F) - 32);
    wp->disp_pos.yy.w.h += (short)((Rnd() & 0x3F) + 80);
    wp->scale = pw->scale;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* one of two pictures by the fighter's timer, placed by its dir */
static void pls19_fr7_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short chr = ((pw->timer0 >> 1) & 1) + 72;
    short posx;
    short posy;

    wp->routine_0++;
    wp->routine_1 = 0;
    PL19_LW(pw)->ef_wk[3] = wp;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), chr);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (pw->dir == 1) {
        posx = -42;
        posy = 78;
    } else {
        posx = 60;
        posy = 59;
    }
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(posx * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(posx * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(posy * pw->scale.y);
    wp->scale = pw->scale;
    wp->rate_x = 0;
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* special move 3's grab, behind the fighter */
static void pls19_bk0_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 45;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 45);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.l = pw->rate_x;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls19_bk1_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[0] = wp;
    PL19_LW(pw)->ef_wk[2] = wp;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 23);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.l = pw->rate_x;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* the opponent's own picture, 176 ahead of ball_x and facing right */
static void pls19_bk2_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[3] = wp;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), em->pl_type + 80);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.xx.l = PL19_LW(pw)->ball_x;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level + 1;
    wp->chr_dir = 0;
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h -= 176;
    } else {
        wp->disp_pos.xx.w.h += 176;
    }
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* a still copy of ef_wk[3]'s picture, which it keeps in its speeds */
static void pls19_bk3_int(WORK *wp)
{
    WORK *mwp;
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL19_LW(pw)->ef_wk[0] = wp;
    wp->dir = 0;
    mwp = PL19_LW(pw)->ef_wk[3];
    wp->code_ptr = (CODE_TBL *)mwp->rate_x;
    wp->disp_pos.xx.l = mwp->rate_y;
    wp->disp_pos.yy.l = mwp->rate_gx;
    wp->chr_dir = mwp->type0;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* on the fighter's floor */
static void pls19_bk4_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 45;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 55);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.yy.w.h = pw->land_pos;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* Special move 3's grab, at catch_x while the fighter is in its steps 7 or 11; the fighter's chr00 picks its
   picture, none if 0. */
static void pls19_00_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    EF_CODE *ptr;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || (pw->routine_2 != 7 && pw->routine_2 != 11)) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
    if (pw->trans.chr00) {
        wp->in_screen = 1;
        ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), wp->dir);
        ptr = (EF_CODE *)wp->code_ptr;
        ptr += pw->trans.chr00;
        wp->trans.chr00 = ptr->chr_type0;
        wp->trans.chr01 = ptr->chr_type1;
        wp->trans.chr_cnt = ptr->chr_cnt;
        wp->trans.seq_type = ptr->seq_type;
        wp->trans.pno = ptr->pno;
        wp->code_ptr = (CODE_TBL *)ptr;
    } else {
        wp->in_screen = 0;
    }
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos.xx.l = PL19_LW(pw)->catch_x;
}

/* lasts while the fighter is in its step 8 */
static void pls19_01_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 8 || wp->dir != 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
}

/* drawn with ef_wk[2], its chr01 picking its picture */
static void pls19_fr1_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    EF_CODE *ptr;
    WORK *mwp = PL19_LW(pw)->ef_wk[2];

    wp->disp_pos = mwp->disp_pos;
    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 8 || wp->dir != 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
    if (mwp->trans.chr01) {
        wp->in_screen = 1;
        ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 26);
        ptr = (EF_CODE *)wp->code_ptr;
        ptr += mwp->trans.chr01;
        wp->trans.chr00 = ptr->chr_type0;
        wp->trans.chr01 = ptr->chr_type1;
        wp->trans.chr_cnt = ptr->chr_cnt;
        wp->trans.seq_type = ptr->seq_type;
        wp->trans.pno = ptr->pno;
        wp->code_ptr = (CODE_TBL *)ptr;
    } else {
        wp->in_screen = 0;
    }
}

/* Shows the copy while ef_wk[3]'s chr01 is odd; a negative one takes a new copy, and 0 ends it. */
static void pls19_bk3_mov(WORK *wp)
{
    WORK *mwp = PL19_LW((PLW *)wp->master_add)->ef_wk[3];

    if (mwp->trans.chr01 == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
    if (mwp->trans.chr01 < 0) {
        wp->code_ptr = (CODE_TBL *)mwp->rate_x;
        wp->disp_pos.xx.l = mwp->rate_y;
        wp->disp_pos.yy.l = mwp->rate_gx;
        wp->chr_dir = mwp->type0;
    }
    if (mwp->trans.chr01 & 1) {
        wp->in_screen = 1;
    } else {
        wp->in_screen = 0;
    }
}

/* plays its animation once */
static void pls19_bk4_mov(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else {
        ef_char_move(wp);
    }
}

/* drawn on the thrown piece while the fighter is in its step 8, the piece's chr01 picking its picture */
static void pls19_fr4_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    WORK *mwp = PL19_LW(pw)->ef_wk[1];
    EF_CODE *ptr;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 8 || mwp->trans.chr00 < 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
    if (mwp->trans.chr01) {
        wp->in_screen = 1;
        ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 19);
        ptr = (EF_CODE *)wp->code_ptr;
        ptr += mwp->trans.chr01;
        wp->trans.chr00 = ptr->chr_type0;
        wp->trans.chr01 = ptr->chr_type1;
        wp->trans.chr_cnt = ptr->chr_cnt;
        wp->trans.seq_type = ptr->seq_type;
        wp->trans.pno = ptr->pno;
        wp->code_ptr = (CODE_TBL *)ptr;
    } else {
        wp->in_screen = 0;
    }
    wp->chr_dir = mwp->chr_dir;
    wp->disp_pos = mwp->disp_pos;
}

/* falls to the floor, then plays its landing once */
static void pls19_fr5_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->routine_1 == 0) {
        pl_rate_add_y((PLW *)wp);
        if (wp->disp_pos.yy.w.h < pw->land_pos) {
            wp->routine_1++;
            ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 47);
        }
    } else if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    }
    ef_char_move(wp);
}

/* plays its animation once, counting a hit in spear_hits at each chr01 */
static void pls19_fr6_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    } else if (wp->trans.chr01) {
        wp->trans.chr01 = 0;
        PL19_LW(pw)->spear_hits++;
    }
    ef_char_move(wp);
}

/* plays its animation once, or until the screen's shaking ends */
static void pls19_fr8_mov(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
    ef_char_move(wp);
    if (scroll_work.shake_type == 0xFF) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
}

static void pls19_die(WORK *wp)
{
    wp->routine_0++;
}

static void pls19_ers(WORK *wp)
{
    Push_work(wp);
}
