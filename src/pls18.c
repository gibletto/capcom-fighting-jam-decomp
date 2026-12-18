/* Anakaris's effect objects, each kind by its own steps. Most are drawn from its animation while a move runs and go
   when the move ends; the trails of the sabaki and magic shots gather on the shot and then circle it, and the
   curse is six pieces about the opponent (noroi) or the fighter (noroi2). */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pl18.h"
#include "pls18.h"

static void pls18_fr0_move(WORK *wp);
static void pls18_fr1_move(WORK *wp);
static void pls18_fr2_move(WORK *wp);
static void pls18_fr3_move(WORK *wp);
static void pls18_fr4_move(WORK *wp);
static void pls18_fr5_move(WORK *wp);
static void pls18_fr6_move(WORK *wp);
static void pls18_bk0_move(WORK *wp);
static void pls18_bk1_move(WORK *wp);
static void pls18_bk2_move(WORK *wp);
static void pls18_bk3_move(WORK *wp);
static void pls18_fr0_int(WORK *wp);
static void pls18_fr1_int(WORK *wp);
static void pls18_fr2_int(WORK *wp);
static void pls18_fr3_int(WORK *wp);
static void pls18_fr4_int(WORK *wp);
static void pls18_fr5_int(WORK *wp);
static void pls18_fr6_int(WORK *wp);
static void pls18_bk0_int(WORK *wp);
static void pls18_bk1_int(WORK *wp);
static void pls18_bk2_int(WORK *wp);
static void pls18_bk3_int(WORK *wp);
static void pls18_00_mov(WORK *wp);
static void pls18_02_mov(WORK *wp);
static void pls18_020(WORK *wp);
static void pls18_021(WORK *wp);
static void pls18_022(WORK *wp);
static void pls18_023(WORK *wp);
static void pls18_fr4_mov(WORK *wp);
static void pls18_fr5_mov(WORK *wp);
static void pls18_06_mov(WORK *wp);
static void pls18_060(WORK *wp);
static void pls18_061(WORK *wp);
static void pls18_062(WORK *wp);
static void pls18_063(WORK *wp);
static void pls18_bk1_mov(WORK *wp);
static void pls18_bk2_mov(WORK *wp);
static void pls18_bk3_mov(WORK *wp);
static void pls18_die(WORK *wp);
static void pls18_ers(WORK *wp);
static void pls18_noroi_move(WORK *wp);
static void pls18_noroi_int(WORK *wp);
static void pls18_noroi_mov(WORK *wp);
static void pls18_noroi2_move(WORK *wp);
static void pls18_noroi2_int(WORK *wp);
static void pls18_noroi2_mov(WORK *wp);

/* by attack level: how far ahead of the fighter */
static const short type00_pos_tbl[4] = { 96, 152, 208, 72 };

/* 32 steps of a trail circling its shot: x, y, (unused), frame */
static const short sabaki_pos_tbl[128] = {
    -27, 1, 0, 6, -24, 1, 0, 22, -22, 2, 0, 7, -18, 2, 0, 23,
    -14, 3, 0, 8, -9, 4, 0, 24, -4, 4, 0, 9, 0, 4, 0, 25,
    4, 4, 0, 10, 9, 4, 0, 26, 14, 3, 0, 11, 18, 2, 0, 27,
    22, 2, 0, 13, 24, 1, 0, 29, 27, 1, 0, 14, 28, 0, 0, 30,
    27, -1, 0, 15, 25, -2, 0, 31, 23, -3, 0, 0, 19, -3, 0, 16,
    15, -4, 0, 0, 10, -5, 0, 16, 5, -5, 0, 1, 0, -5, 0, 17,
    -5, -5, 0, 2, -10, -5, 0, 18, -15, -4, 0, 3, -19, -3, 0, 19,
    -23, -3, 0, 4, -25, -2, 0, 20, -27, -1, 0, 5, -28, 0, 0, 21,
};
static const short magic_pos_tbl[128] = {
    -16, -27, 2048, 0, -17, -24, 2048, 0, -17, -22, 2048, 1, -16, -18, 2048, 1,
    -14, -14, 2048, 1, -13, -9, 2048, 2, -10, -4, 2048, 2, -8, 0, 2048, 2,
    -4, 4, 2048, 3, -1, 9, 2048, 3, 2, 14, 2048, 3, 6, 18, 2048, 4,
    9, 22, 2048, 4, 11, 24, 2048, 4, 14, 27, 2048, 5, 16, 28, 2048, 5,
    16, 27, 512, 0, 17, 25, 512, 0, 17, 23, 512, 1, 16, 19, 512, 1,
    14, 15, 512, 1, 13, 10, 512, 2, 10, 5, 512, 2, 8, 0, 512, 2,
    4, -5, 512, 3, 1, -10, 512, 3, -2, -15, 512, 3, -6, -19, 512, 4,
    -9, -23, 512, 4, -11, -25, 512, 4, -14, -27, 512, 5, -16, -28, 512, 5,
};

/* An effect drawn in front of its master, at its place. A sabaki trail (2) takes its delay from the shot's
   timer0; kinds 3 and 6 take their variety from the master's timer0. */
static inline void free_set(PLW *pl_w, unsigned char type)
{
    static void (*free_mv_tbl[7])(WORK *) = {
        pls18_fr0_move, pls18_fr1_move, pls18_fr2_move, pls18_fr3_move,
        pls18_fr4_move, pls18_fr5_move, pls18_fr6_move,
    };
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0))) {
        wp->jmp_addr = free_mv_tbl[type];
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_no;
        wp->square_flag = 0;
        if (type == 2) {
            wp->timer0 = pl_w->timer0;
        }
        if (type == 3 || type == 6) {
            wp->type0 = pl_w->timer0;
        }
        wp->disp_pos = pl_w->disp_pos;
        wp->type = type;
        wp->be_flag = 1;
    }
}

/* an effect mostly drawn behind the fighter */
static inline void efct_set(PLW *pl_w, unsigned char type)
{
    static void (*efct_mv_tbl[4])(WORK *) = { pls18_bk0_move, pls18_bk1_move, pls18_bk2_move, pls18_bk3_move };
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0))) {
        wp->jmp_addr = efct_mv_tbl[type];
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_no;
        wp->square_flag = 0;
        wp->type = type;
        wp->be_flag = 1;
    }
}

void pls18_set(PLW *pl_w, unsigned char type)
{
    switch (type) {
    case 0:
        free_set(pl_w, 0);
        efct_set(pl_w, 0);
        break;
    case 1:
        free_set(pl_w, 1);
        break;
    case 2:
        free_set(pl_w, 2);
        break;
    case 3:
        efct_set(pl_w, 1);
        break;
    case 4:
        free_set(pl_w, 3);
        break;
    case 5:
        efct_set(pl_w, 2);
        break;
    case 6:
        free_set(pl_w, 5);
        free_set(pl_w, 4);
        efct_set(pl_w, 3);
        break;
    case 7:
        free_set(pl_w, 6);
        break;
    }
}

/* Each kind takes its scale, and most their place in the drawing order, from the fighter, the opponent or the
   shot; none moves while the opponent holds the game still for a special. */

static void pls18_fr0_move(WORK *wp)
{
    static void (*pls18_fr0_jmp_tbl[4])(WORK *) = { pls18_fr0_int, pls18_00_mov, pls18_die, pls18_ers };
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
        pls18_fr0_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_fr1_move(WORK *wp)
{
    static void (*pls18_fr1_jmp_tbl[4])(WORK *) = { pls18_fr1_int, pls18_00_mov, pls18_die, pls18_ers };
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
        pls18_fr1_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_fr2_move(WORK *wp)
{
    static void (*pls18_fr2_jmp_tbl[4])(WORK *) = { pls18_fr2_int, pls18_02_mov, pls18_die, pls18_ers };
    PLW *pw = (PLW *)wp->master_add->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls18_fr2_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_fr3_move(WORK *wp)
{
    static void (*pls18_fr3_jmp_tbl[4])(WORK *) = { pls18_fr3_int, pls18_bk1_mov, pls18_die, pls18_ers };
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
        pls18_fr3_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_fr4_move(WORK *wp)
{
    static void (*pls18_fr4_jmp_tbl[4])(WORK *) = { pls18_fr4_int, pls18_fr4_mov, pls18_die, pls18_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls18_fr4_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_fr5_move(WORK *wp)
{
    static void (*pls18_fr5_jmp_tbl[4])(WORK *) = { pls18_fr5_int, pls18_fr5_mov, pls18_die, pls18_ers };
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
        pls18_fr5_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_fr6_move(WORK *wp)
{
    static void (*pls18_fr6_jmp_tbl[4])(WORK *) = { pls18_fr6_int, pls18_06_mov, pls18_die, pls18_ers };
    PLW *pw = (PLW *)wp->master_add->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls18_fr6_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_bk0_move(WORK *wp)
{
    static void (*pls18_bk0_jmp_tbl[4])(WORK *) = { pls18_bk0_int, pls18_00_mov, pls18_die, pls18_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level + 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls18_bk0_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_bk1_move(WORK *wp)
{
    static void (*pls18_bk1_jmp_tbl[4])(WORK *) = { pls18_bk1_int, pls18_bk1_mov, pls18_die, pls18_ers };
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
        pls18_bk1_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_bk2_move(WORK *wp)
{
    static void (*pls18_bk2_jmp_tbl[4])(WORK *) = { pls18_bk2_int, pls18_bk2_mov, pls18_die, pls18_ers };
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
        pls18_bk2_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls18_bk3_move(WORK *wp)
{
    static void (*pls18_bk3_jmp_tbl[4])(WORK *) = { pls18_bk3_int, pls18_bk3_mov, pls18_die, pls18_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls18_bk3_jmp_tbl[wp->routine_0](wp);
    }
}

/* ahead of the fighter by attack level */
static void pls18_fr0_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;

    wp->routine_0++;
    PL18_LW(pw)->ef_wk[0] = wp;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), pw->atck_level + 16);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    posx = type00_pos_tbl[pw->atck_level];
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    if (wp->chr_dir == 0) {
        posx = -posx;
    }
    wp->disp_pos.xx.w.h += posx;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls18_fr1_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL18_LW(pw)->ef_wk[0] = wp;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 0);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* a sabaki trail, hidden until its delay is out */
static void pls18_fr2_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 3);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->chr_dir = pw->chr_dir;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(64.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(64.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(96.0f * pw->scale.y);
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 0;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* placed and timed by its variety */
static void pls18_fr3_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;
    short posy;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 36);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    switch (wp->type0) {
    default:
        wp->timer0 = 0;
        posx = 40;
        posy = 93;
        break;
    case 1:
        wp->timer0 = 3;
        posx = 27;
        posy = 119;
        break;
    case 4:
        wp->timer0 = 4;
        posx = 56;
        posy = 109;
        break;
    case 3:
        wp->timer0 = 8;
        posx = -12;
        posy = 84;
        break;
    }
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(posx * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(posx * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(posy * pw->scale.y);
}

/* on the fr0/fr1/bk3 effect */
static void pls18_fr4_int(WORK *wp)
{
    WORK *mwp;
    PLW *pw = (PLW *)wp->master_add;

    mwp = PL18_LW(pw)->ef_wk[0];
    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 33);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->chr_dir = mwp->chr_dir;
    wp->disp_pos = mwp->disp_pos;
    wp->scale = mwp->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls18_fr5_int(WORK *wp)
{
    WORK *mwp;
    PLW *pw = (PLW *)wp->master_add;

    mwp = PL18_LW(pw)->ef_wk[0];
    wp->routine_0++;
    PL18_LW(pw)->ef_wk[1] = wp;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 0);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->chr_dir = mwp->chr_dir;
    wp->disp_pos = mwp->disp_pos;
    wp->scale = mwp->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* a magic trail, hidden until its delay is out */
static void pls18_fr6_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 3);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->chr_dir = pw->chr_dir;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(96.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(96.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(96.0f * pw->scale.y);
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 0;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* ahead of the fighter by attack level */
static void pls18_bk0_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;

    wp->routine_0++;
    PL18_LW(pw)->ef_wk[1] = wp;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), pw->atck_level + 21);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos = pw->disp_pos;
    posx = type00_pos_tbl[pw->atck_level];
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    if (wp->chr_dir == 0) {
        posx = -posx;
    }
    wp->disp_pos.xx.w.h += posx;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls18_bk1_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 35);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* 256 above the fighter */
static void pls18_bk2_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL18_LW(pw)->ef_wk[3] = wp;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 34);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.yy.w.h += 256;
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->timer0 = 0;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* 128 ahead of the fighter */
static void pls18_bk3_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    PL18_LW(pw)->ef_wk[0] = wp;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 28);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->disp_pos = pw->disp_pos;
    wp->chr_dir = pw->chr_dir;
    if (wp->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(128.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(128.0f * pw->scale.x);
    }
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->timer0 = 0;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* gone when the fighter leaves special move 7 or 11 */
static void pls18_00_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || (pw->routine_2 != 7 && pw->routine_2 != 11)) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
}

/* once the shot bursts, the trail bursts too */
static void pls18_02_mov(WORK *wp)
{
    static void (*pls18_02_jmp_tbl[4])(WORK *) = { pls18_020, pls18_021, pls18_022, pls18_023 };
    PLW *pw = (PLW *)wp->master_add->master_add;

    if (wp->master_add->routine_0 == 2 && wp->routine_1 != 3) {
        wp->routine_1 = 3;
        ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 4);
    }
    pls18_02_jmp_tbl[wp->routine_1](wp);
}

/* the delay; then shown, it closes an eighth of the way to the shot each frame for 6 frames */
static void pls18_020(WORK *wp)
{
    WORK *mwp = wp->master_add;

    if (--wp->timer0 <= 0) {
        wp->routine_1++;
        wp->timer0 = 6;
        wp->rate_x = (mwp->disp_pos.xx.l - wp->disp_pos.xx.l) >> 3;
        wp->rate_y = (mwp->disp_pos.yy.l - wp->disp_pos.yy.l) >> 3;
        wp->in_screen = 1;
    }
}

static void pls18_021(WORK *wp)
{
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    ef_char_move(wp);
    if (--wp->timer0 <= 0) {
        wp->routine_1++;
        wp->rate_gx = 96;
        pls18_022(wp);
    }
}

/* circles the shot: this step's frame and place from sabaki_pos_tbl, mirrored with the shot */
static void pls18_022(WORK *wp)
{
    HITW *mwp = (HITW *)wp->master_add;
    short posx = sabaki_pos_tbl[wp->rate_gx];
    short posy = sabaki_pos_tbl[wp->rate_gx + 1];
    EF_CODE *ptr;

    ef_char_set(wp, TBL_BIN_TOP(((PLW *)mwp->master_add)->table_bin, 3), 5);
    ptr = (EF_CODE *)wp->code_ptr;
    ptr = (EF_CODE *)(ptr + sabaki_pos_tbl[wp->rate_gx + 3]);
    wp->trans.chr00 = ptr->chr_type0;
    wp->trans.chr01 = ptr->chr_type1;
    wp->trans.chr_cnt = ptr->chr_cnt;
    wp->trans.seq_type = ptr->seq_type;
    wp->trans.pno = ptr->pno;
    if (mwp->chr_dir) {
        posx = -posx;
        wp->chr_dir = mwp->chr_dir;
    }
    wp->disp_pos.xx.w.h = mwp->disp_pos.xx.w.h + posx;
    wp->disp_pos.yy.w.h = mwp->disp_pos.yy.w.h + posy;
    wp->rate_gx = (wp->rate_gx + 4) & 0x7C;
}

static void pls18_023(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    }
    ef_char_move(wp);
}

/* drawn as the fr0/fr1/bk3 effect's frame picks during special move 8; it goes with that effect */
static void pls18_fr4_mov(WORK *wp)
{
    WORK *mwp;
    EF_CODE *ptr;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    mwp = PL18_LW(pw)->ef_wk[0];
    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 8) {
        wp->routine_0 = 2;
        return;
    }
    if (mwp->routine_0 == 2) {
        wp->routine_0 = 2;
        return;
    }
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 33);
    ptr = (EF_CODE *)wp->code_ptr;
    ptr += mwp->trans.chr00;
    wp->trans.chr00 = ptr->chr_type0;
    wp->trans.chr01 = ptr->chr_type1;
    wp->trans.chr_cnt = ptr->chr_cnt;
    wp->trans.seq_type = ptr->seq_type;
    wp->trans.pno = ptr->pno;
    wp->code_ptr = (CODE_TBL *)ptr;
    wp->chr_dir = mwp->chr_dir;
    wp->disp_pos = mwp->disp_pos;
    wp->scale = mwp->scale;
    wp->obj_prio = em->obj_prio;
    wp->prio_level = em->prio_level - 1;
    if (wp->trans.chr01) {
        wp->prio_level = em->prio_level + 1;
    }
}

/* gone when the fighter leaves special move 8 or turns (dir < 0) */
static void pls18_fr5_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 8) {
        wp->routine_0 = 2;
    } else if (pw->dir < 0) {
        wp->routine_0 = 2;
    }
}

/* once the shot bursts, the trail bursts too */
static void pls18_06_mov(WORK *wp)
{
    static void (*pls18_06_jmp_tbl[4])(WORK *) = { pls18_060, pls18_061, pls18_062, pls18_063 };
    PLW *pw = (PLW *)wp->master_add->master_add;

    if (wp->master_add->routine_0 == 2 && wp->routine_1 != 3) {
        wp->routine_1 = 3;
        ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 4);
    }
    pls18_06_jmp_tbl[wp->routine_1](wp);
}

/* the delay; then shown, it closes an eighth of the way to the shot each frame for 6 frames */
static void pls18_060(WORK *wp)
{
    WORK *mwp = wp->master_add;

    if (--wp->timer0 <= 0) {
        wp->routine_1++;
        wp->timer0 = 6;
        wp->rate_x = (mwp->disp_pos.xx.l - wp->disp_pos.xx.l) >> 3;
        wp->rate_y = (mwp->disp_pos.yy.l - wp->disp_pos.yy.l) >> 3;
        wp->in_screen = 1;
    }
}

/* the four trails start a quarter of the way round from each other */
static void pls18_061(WORK *wp)
{
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    ef_char_move(wp);
    if (--wp->timer0 <= 0) {
        wp->routine_1++;
        switch (wp->type0) {
        default:
            wp->rate_gx = 0;
            break;
        case 1:
            wp->rate_gx = 32;
            break;
        case 4:
            wp->rate_gx = 64;
            break;
        case 3:
            wp->rate_gx = 96;
            break;
        }
        pls18_062(wp);
    }
}

/* circles the shot: this step's frame and place from magic_pos_tbl, mirrored with the shot */
static void pls18_062(WORK *wp)
{
    HITW *mwp = (HITW *)wp->master_add;
    short posx = magic_pos_tbl[wp->rate_gx];
    short posy = magic_pos_tbl[wp->rate_gx + 1];
    EF_CODE *ptr;

    ef_char_set(wp, TBL_BIN_TOP(((PLW *)mwp->master_add)->table_bin, 3), 5);
    ptr = (EF_CODE *)wp->code_ptr;
    ptr = (EF_CODE *)(ptr + magic_pos_tbl[wp->rate_gx + 3]);
    wp->trans.chr00 = ptr->chr_type0;
    wp->trans.chr01 = ptr->chr_type1;
    wp->trans.chr_cnt = ptr->chr_cnt;
    wp->trans.seq_type = ptr->seq_type;
    wp->trans.pno = ptr->pno;
    if (mwp->chr_dir) {
        posx = -posx;
        wp->chr_dir = mwp->chr_dir;
    }
    wp->disp_pos.xx.w.h = mwp->disp_pos.xx.w.h + posx;
    wp->disp_pos.yy.w.h = mwp->disp_pos.yy.w.h + posy;
    wp->rate_gx = (wp->rate_gx + 4) & 0x7C;
}

static void pls18_063(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    }
    ef_char_move(wp);
}

/* its animation, after its delay */
static void pls18_bk1_mov(WORK *wp)
{
    if (--wp->timer0 < 0 && wp->trans.seq_type < 0) {
        wp->routine_0++;
    }
    ef_char_move(wp);
}

/* drawn as the fighter's frame picks, over the fighter; once let go (routine_1) it rises off the screen */
static void pls18_bk2_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    EF_CODE *ptr;

    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 34);
    ptr = (EF_CODE *)wp->code_ptr;
    ptr += pw->trans.chr00;
    wp->trans.chr00 = ptr->chr_type0;
    wp->trans.chr01 = ptr->chr_type1;
    wp->trans.chr_cnt = ptr->chr_cnt;
    wp->trans.seq_type = ptr->seq_type;
    wp->trans.pno = ptr->pno;
    wp->code_ptr = (CODE_TBL *)ptr;
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h;
    wp->chr_dir = pw->chr_dir;
    if (wp->routine_1) {
        wp->disp_pos.yy.w.h += 8;
        if (wp->disp_pos.yy.w.h > pw->land_pos + 216) {
            wp->routine_0++;
        }
    }
}

/* its closing animation, by which way the fighter turned */
static inline void bk3_end_set(WORK *wp, PLW *pw)
{
    unsigned int *buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);

    if (pw->dir < 0) {
        ef_char_set(wp, buff_ptr, 29);
    } else {
        ef_char_set(wp, buff_ptr, 32);
    }
}

/* Through special move 8 it is drawn behind or in front of the opponent as its frame says; when the move ends or
   the fighter turns, it plays its closing animation and goes. */
static void pls18_bk3_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->routine_1) {
        if (wp->trans.seq_type < 0) {
            wp->routine_0++;
        } else {
            ef_char_move(wp);
        }
    } else if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 8) {
        wp->routine_1++;
        bk3_end_set(wp, pw);
    } else if (pw->dir < 0) {
        wp->routine_1++;
        bk3_end_set(wp, pw);
    } else if (wp->trans.chr01 == 0) {
        wp->obj_prio = em->obj_prio;
        wp->prio_level = em->prio_level - 1;
    } else {
        wp->obj_prio = em->obj_prio;
        wp->prio_level = em->prio_level + 1;
    }
}

static void pls18_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void pls18_ers(WORK *wp)
{
    Push_work(wp);
}

/* one piece of the curse */
static inline void noroi_piece_set(PLW *pl_w, void (*move)(WORK *), unsigned char type)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0))) {
        wp->jmp_addr = move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->obj_prio = 2;
        wp->type = type;
        wp->be_flag = 1;
    }
}

/* the curse about the opponent */
void pls18_noroi_set(PLW *pl_w)
{
    noroi_piece_set(pl_w, pls18_noroi_move, 0);
    noroi_piece_set(pl_w, pls18_noroi_move, 1);
    noroi_piece_set(pl_w, pls18_noroi_move, 2);
    noroi_piece_set(pl_w, pls18_noroi_move, 3);
    noroi_piece_set(pl_w, pls18_noroi_move, 4);
    noroi_piece_set(pl_w, pls18_noroi_move, 5);
}

/* the curse about the fighter */
void pls18_noroi2_set(PLW *pl_w)
{
    noroi_piece_set(pl_w, pls18_noroi2_move, 0);
    noroi_piece_set(pl_w, pls18_noroi2_move, 1);
    noroi_piece_set(pl_w, pls18_noroi2_move, 2);
    noroi_piece_set(pl_w, pls18_noroi2_move, 3);
    noroi_piece_set(pl_w, pls18_noroi2_move, 4);
    noroi_piece_set(pl_w, pls18_noroi2_move, 5);
}

static void pls18_noroi_move(WORK *wp)
{
    static void (*pls18_noroi_jmp_tbl[4])(WORK *) = { pls18_noroi_int, pls18_noroi_mov, pls18_die, pls18_ers };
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
        pls18_noroi_jmp_tbl[wp->routine_0](wp);
    }
}

/* each piece at its place about the opponent, after its delay */
static void pls18_noroi_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    short posx;
    short posy;

    wp->routine_0++;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, (unsigned int *)(wp->table_bin->bin_tbl + ((int *)pw->table_bin->bin_tbl)[3]), 76);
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
        wp->disp_pos.xx.w.h = wp->disp_pos.xx.w.h + (int)(posx * wp->scale.x);
    } else {
        wp->disp_pos.xx.w.h = wp->disp_pos.xx.w.h - (int)(posx * wp->scale.x);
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

/* the delay, then its animation once */
static void pls18_noroi_mov(WORK *wp)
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

static void pls18_noroi2_move(WORK *wp)
{
    static void (*pls18_noroi2_jmp_tbl[4])(WORK *) = { pls18_noroi2_int, pls18_noroi2_mov, pls18_die, pls18_ers };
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
        pls18_noroi2_jmp_tbl[wp->routine_0](wp);
    }
}

/* each piece at its place about the fighter, after its delay */
static void pls18_noroi2_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    short posx;
    short posy;

    wp->routine_0++;
    wp->dir = 0;
    wp->table_bin = pw->table_bin;
    ef_char_set(wp, (unsigned int *)(wp->table_bin->bin_tbl + ((int *)pw->table_bin->bin_tbl)[3]), 76);
    wp->disp_pos = pw->disp_pos;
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
        wp->disp_pos.xx.w.h = wp->disp_pos.xx.w.h + (int)(posx * wp->scale.x);
    } else {
        wp->disp_pos.xx.w.h = wp->disp_pos.xx.w.h - (int)(posx * wp->scale.x);
    }
    wp->disp_pos.yy.w.h = em->disp_pos.yy.w.h + (short)(posy * wp->scale.y);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* the delay, then its animation once */
static void pls18_noroi2_mov(WORK *wp)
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
