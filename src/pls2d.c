/* Shin Akuma's effect objects, drawn from his pictures, each kind by its own steps: pieces sliding off both ways
   and fading (kinds 0, 1 and 4), one growing in and out (2), ones at twice his size (3), one at the screen's
   middle above his floor (7), and ones that follow him (5 and 6). */
#include "player.h"
#include "work.h"
#include "system.h"
#include "scroll.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pls2d.h"

static void pls2d_fr1_move(WORK *wp);
static void pls2d_fr2_move(WORK *wp);
static void pls2d_fr3_move(WORK *wp);
static void pls2d_fr4_move(WORK *wp);
static void pls2d_move(WORK *wp);
static void pls2d_fr1_int(WORK *wp);
static void pls2d_fr2_int(WORK *wp);
static void pls2d_fr3_int(WORK *wp);
static void pls2d_fr4_int(WORK *wp);
static void pls2d_int(WORK *wp);
static void pls2d_fr1_mov(WORK *wp);
static void pls2d_fr2_mov(WORK *wp);
static void pls2d_fr2_mov0(WORK *wp);
static void pls2d_fr2_mov1(WORK *wp);
static void pls2d_fr2_mov2(WORK *wp);
static void pls2d_fr3_mov(WORK *wp);
static void pls2d_fr4_mov(WORK *wp);
static void pls2d_mov(WORK *wp);
static void pls2d_die(WORK *wp);
static void pls2d_ers(WORK *wp);
static void pls2d_fr5_move(WORK *wp);
static void pls2d_fr5_int(WORK *wp);
static void pls2d_fr5_mov(WORK *wp);
static void pls2d_fr6_move(WORK *wp);
static void pls2d_fr6_int(WORK *wp);
static void pls2d_fr6_mov(WORK *wp);

/* an object of kind type at his place; no 1 sends a piece the other way */
static inline void free_set(PLW *pl_w, unsigned char type, unsigned char no)
{
    static void (*free_mv_tbl[6])(WORK *) = {
        pls2d_fr1_move,
        pls2d_fr1_move,
        pls2d_fr2_move,
        pls2d_fr3_move,
        pls2d_fr4_move,
        pls2d_fr6_move,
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
        wp->type0 = no;
        wp->be_flag = 1;
    }
}

/* kind 7's object, in list 2 */
static inline void free_set2(PLW *pl_w, unsigned char type, unsigned char no)
{
    WORK *wp;

    if ((wp = Pull_work(0, 2, 0))) {
        wp->jmp_addr = pls2d_fr5_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->disp_pos = pl_w->disp_pos;
        wp->type = type;
        wp->type0 = no;
        wp->be_flag = 1;
    }
}

/* kind 6's object, showing picture type */
static inline void efct_set(PLW *pl_w, unsigned char type)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0))) {
        wp->jmp_addr = pls2d_move;
        wp->master_add = (WORK *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->type = type;
        wp->be_flag = 1;
    }
}

void pls2d_set(PLW *pl_w, unsigned char type)
{
    switch (type) {
    case 0:
        efct_set(pl_w, 2);
        break;
    case 1:
        free_set(pl_w, 0, 0);
        free_set(pl_w, 0, 1);
        break;
    case 2:
        free_set(pl_w, 1, 0);
        free_set(pl_w, 1, 1);
        break;
    case 3:
        free_set(pl_w, 2, 0);
        break;
    case 4:
        free_set(pl_w, 3, 0);
        break;
    case 5:
        free_set(pl_w, 3, 1);
        break;
    case 6:
        free_set(pl_w, 4, 0);
        free_set(pl_w, 4, 1);
        break;
    case 7:
        free_set2(pl_w, 5, 0);
        break;
    case 8:
        free_set(pl_w, 5, 8);
        break;
    }
}

/* Each kind's main: it goes with his work, is drawn just behind him, and waits while the opponent's
   pl_special_req is set. */
static void pls2d_fr1_move(WORK *wp)
{
    static void (*pls2d_fr1_jmp_tbl[4])(WORK *) = { pls2d_fr1_int, pls2d_fr1_mov, pls2d_die, pls2d_ers };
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
        pls2d_fr1_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls2d_fr2_move(WORK *wp)
{
    static void (*pls2d_fr2_jmp_tbl[4])(WORK *) = { pls2d_fr2_int, pls2d_fr2_mov, pls2d_die, pls2d_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    if (em->pl_special_req == 0) {
        pls2d_fr2_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls2d_fr3_move(WORK *wp)
{
    static void (*pls2d_fr3_jmp_tbl[4])(WORK *) = { pls2d_fr3_int, pls2d_fr3_mov, pls2d_die, pls2d_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    if (em->pl_special_req == 0) {
        pls2d_fr3_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls2d_fr4_move(WORK *wp)
{
    static void (*pls2d_fr4_jmp_tbl[4])(WORK *) = { pls2d_fr4_int, pls2d_fr4_mov, pls2d_die, pls2d_ers };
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
        pls2d_fr4_jmp_tbl[wp->routine_0](wp);
    }
}

/* drawn just in front of him, in his colours */
static void pls2d_move(WORK *wp)
{
    static void (*pls2d_jmp_tbl[4])(WORK *) = { pls2d_int, pls2d_mov, pls2d_die, pls2d_ers };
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
        pls2d_jmp_tbl[wp->routine_0](wp);
    }
}

/* kinds 0 and 1: picture 0 or 1, see-through, sliding off and slowing */
static void pls2d_fr1_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), wp->type);
    wp->draw_type = 0x20;
    wp->argb.a = 1.0f;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->scale = pw->scale;
    wp->chr_dir = pw->chr_dir;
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
}

/* kind 2: picture 3, 80 above him, from nothing */
static void pls2d_fr2_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 3);
    wp->draw_type = 0x60;
    wp->argb.a = 0.0f;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    wp->scale.x = 0.0f;
    wp->scale.y = 0.0f;
    wp->disp_pos.yy.w.h += 80;
    wp->in_screen = 1;
    wp->src_mode = 4;
    wp->dst_mode = 1;
    wp->timer0 = 90;
}

/* kind 3: picture 4 + type0, at twice his size */
static void pls2d_fr3_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), wp->type0 + 4);
    wp->draw_type = 0;
    wp->argb = pw->argb;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->scale = pw->scale;
    wp->scale.x *= 2.0f;
    wp->scale.y *= 2.0f;
    wp->in_screen = 1;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* kind 4: picture 6, as kinds 0 and 1 */
static void pls2d_fr4_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 6);
    wp->draw_type = 0x20;
    wp->argb.a = 1.0f;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->scale = pw->scale;
    wp->chr_dir = pw->chr_dir;
    wp->rate_x = 0x30000;
    wp->rate_gx = -0x3000;
    if (wp->type0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->in_screen = 1;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->timer0 = 32;
}

/* kind 6: picture type at his place, hidden until his frames show it */
static void pls2d_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), wp->type);
    wp->speed.x = 0.0f;
    wp->speed.y = 0.0f;
    wp->disp_pos = pw->disp_pos;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 0;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* kinds 0 and 1: fading out over 16 frames */
static void pls2d_fr1_mov(WORK *wp)
{
    pl_rate_add((PLW *)wp);
    wp->argb.a -= 1.0f / 16.0f;
    if (wp->timer0-- == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
}

/* kind 2: growing in, held, and going */
static void pls2d_fr2_mov(WORK *wp)
{
    static void (*pls2d_fr2_mov_jmp_tbl[3])(WORK *) = { pls2d_fr2_mov0, pls2d_fr2_mov1, pls2d_fr2_mov2 };

    pls2d_fr2_mov_jmp_tbl[wp->routine_1](wp);
}

/* fading in and growing over 90 frames, held while the fighters wait to appear */
static void pls2d_fr2_mov0(WORK *wp)
{
    if (Sys->wait_appear_flag == 0) {
        wp->argb.a += 1.0f / 90.0f;
        wp->scale.x += 1.0f / 90.0f;
        wp->scale.y += 1.0f / 90.0f;
        if (--wp->timer0 <= 0) {
            wp->timer0 = 45;
            wp->routine_1++;
        }
        ef_char_move(wp);
    }
}

/* growing for 45 more */
static void pls2d_fr2_mov1(WORK *wp)
{
    wp->scale.x += 1.0f / 90.0f;
    wp->scale.y += 1.0f / 90.0f;
    if (--wp->timer0 <= 0) {
        wp->timer0 = 90;
        wp->routine_1++;
    }
    ef_char_move(wp);
}

/* fading out and shrinking over 90 */
static void pls2d_fr2_mov2(WORK *wp)
{
    wp->argb.a -= 1.0f / 90.0f;
    wp->scale.x -= 1.0f / 90.0f;
    wp->scale.y -= 1.0f / 90.0f;
    if (--wp->timer0 <= 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    ef_char_move(wp);
}

/* kind 3: until its animation ends */
static void pls2d_fr3_mov(WORK *wp)
{
    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    }
}

/* kind 4: fading out over 32 frames */
static void pls2d_fr4_mov(WORK *wp)
{
    pl_rate_add((PLW *)wp);
    wp->argb.a -= 1.0f / 32.0f;
    if (wp->timer0-- == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
}

/* kind 6: shown at his place while his frame's pl_free is set */
static void pls2d_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->code_ptr->pl_free == 0) {
        wp->in_screen = 0;
    } else {
        wp->in_screen = 1;
        wp->disp_pos = pw->disp_pos;
        wp->chr_dir = pw->chr_dir;
        ef_char_move(wp);
    }
}

static void pls2d_die(WORK *wp)
{
    wp->routine_0++;
}

static void pls2d_ers(WORK *wp)
{
    Push_work(wp);
}

/* kind 7: picture 7 at the screen's middle, 113 above his floor, at 1.4 times his size */
static void pls2d_fr5_move(WORK *wp)
{
    static void (*pls2d_fr5_jmp_tbl[4])(WORK *) = { pls2d_fr5_int, pls2d_fr5_mov, pls2d_die, pls2d_ers };
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = 7;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->scale.x *= 1.4f;
    wp->scale.y *= 1.4f;
    wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
    wp->disp_pos.yy.w.h = pw->land_pos + 113 + scroll_work.shake_y / 2;
    pls2d_fr5_jmp_tbl[wp->routine_0](wp);
}

static void pls2d_fr5_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->chr_dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 7);
    wp->speed.x = 0.0f;
    wp->speed.y = 0.0f;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->timer0 = 10;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    pls2d_fr5_mov(wp);
}

#pragma auto_inline on
/* 10 frames, then until the round's finish has run out */
static void pls2d_fr5_mov(WORK *wp)
{
    if (wp->timer0 == 0) {
        if (Sys->akebono_timer == 0) {
            wp->routine_0++;
            wp->in_screen = 0;
        }
    } else {
        wp->timer0--;
    }
}
#pragma auto_inline reset

/* kind 5: picture 8 at his place, 4 to the side when he faces right, until its animation ends */
static void pls2d_fr6_move(WORK *wp)
{
    static void (*pls2d_fr6_jmp_tbl[4])(WORK *) = { pls2d_fr6_int, pls2d_fr6_mov, pls2d_die, pls2d_ers };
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
        pls2d_fr6_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls2d_fr6_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 8);
    wp->speed.x = 0.0f;
    wp->speed.y = 0.0f;
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->draw_type = pw->draw_type | 0x20;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    if (pw->chr_dir) {
        wp->disp_pos.xx.w.h += (short)(4.0f * wp->scale.x);
    }
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pls2d_fr6_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
    wp->disp_pos = pw->disp_pos;
    if (pw->chr_dir) {
        wp->disp_pos.xx.w.h += (short)(4.0f * wp->scale.x);
    }
    ef_char_move(wp);
}
