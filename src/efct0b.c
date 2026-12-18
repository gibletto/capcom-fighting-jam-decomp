/* Sakura's effects: a sprite drawn just behind it by its animation's free_no, following it each frame, and the
   part its win pose throws. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "efct0b.h"

static void efct0b_move(WORK *wp);
static void efct0b_int(WORK *wp);
static void efct0b_mov(WORK *wp);
static void efct0b_die(WORK *wp);
static void efct0b_ers(WORK *wp);
static void efct0b_move2(WORK *wp);
static void efct0b_int2(WORK *wp);
static void efct0b_mov2(WORK *wp);

/* The sprite of the animation's free_no: started when it changes, run on while it doesn't, hidden for none. */
inline static void efct0b_char_set(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);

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
}

WORK *efct0b_set(PLW *pw)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = efct0b_move;
        wp->master_add = (WORK *)pw;
        wp->pl_type = pw->pl_type;
        wp->pl_no = pw->pl_id;
        wp->square_flag = 1;
        wp->be_flag = 1;
    }
    return wp;
}

/* Drawn as Sakura is, just behind her; its step runs unless the opponent stops the screen. */
static void efct0b_move(WORK *wp)
{
    static void (*efct0b_jmp_tbl[4])(WORK *) = { efct0b_int, efct0b_mov, efct0b_die, efct0b_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        efct0b_jmp_tbl[wp->routine_0](wp);
    }
}

static void efct0b_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    efct0b_char_set(wp);
    wp->disp_pos = pw->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* Follows Sakura; gone once its work is another fighter's. */
static void efct0b_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    efct0b_char_set(wp);
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
}

static void efct0b_die(WORK *wp)
{
    wp->routine_0++;
    wp->in_screen = 0;
}

static void efct0b_ers(WORK *wp)
{
    Push_work(wp);
}

WORK *efct0b_set2(PLW *pw)
{
    WORK *wp;

    if ((wp = Pull_work(0, 0, 0)) != 0) {
        wp->jmp_addr = efct0b_move2;
        wp->master_add = (WORK *)pw;
        wp->pl_type = pw->pl_type;
        wp->pl_no = pw->pl_id;
        wp->square_flag = 1;
        wp->be_flag = 1;
    }
    return wp;
}

/* Gone once Sakura's work is another fighter's; else drawn as it is, just behind it, its step run unless a super
   stops the screen. */
static void efct0b_move2(WORK *wp)
{
    static void (*efct0b_jmp_tbl2[4])(WORK *) = { efct0b_int2, efct0b_mov2, efct0b_die, efct0b_ers };
    PLW *pw = (PLW *)wp->master_add;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = pw->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (special_req_ck() == 0) {
        efct0b_jmp_tbl2[wp->routine_0](wp);
    }
}

/* Sprite 17 at Sakura's hand, thrown up and back towards her. */
static void efct0b_int2(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 17);
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    if (wp->chr_dir) {
        wp->disp_pos.xx.w.h += (short)(59.0f * wp->scale.x);
    } else {
        wp->disp_pos.xx.w.h -= (short)(59.0f * wp->scale.x);
    }
    wp->disp_pos.yy.w.h += (short)(99.0f * wp->scale.y);
    wp->disp_pos.zz.w.h -= 4;
    wp->rate_y = 0x20000;
    wp->rate_gy = -0x1000;
    wp->rate_x = (pw->disp_pos.xx.l - wp->disp_pos.xx.l) / 64;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* Its flight down to 85 above the ground, a wait, then a hop and a fall to the ground, where it lies as
   sprite 18. */
static void efct0b_mov2(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    switch (wp->routine_1) {
    case 0:
        wp->disp_pos.xx.l += wp->rate_x;
        wp->disp_pos.yy.l += wp->rate_y;
        wp->rate_y += wp->rate_gy;
        if (wp->disp_pos.yy.w.h <= pw->land_pos + 85.0f * wp->scale.y) {
            wp->routine_1++;
            wp->timer0 = 4;
        }
        ef_char_move(wp);
        break;
    case 1:
        wp->timer0--;
        if (wp->timer0 > 0) {
            break;
        }
        wp->routine_1++;
        wp->rate_y = 0x10000;
        wp->rate_gy = -0x2000;
        break;
    case 2:
        wp->disp_pos.xx.l += wp->rate_x;
        wp->disp_pos.yy.l += wp->rate_y;
        wp->rate_y += wp->rate_gy;
        if (wp->disp_pos.yy.w.h <= pw->land_pos) {
            wp->routine_1++;
            wp->disp_pos.yy.w.h = pw->land_pos;
            wp->disp_pos.yy.w.l = 0;
            ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 18);
        } else {
            ef_char_move(wp);
        }
        break;
    case 3:
        ef_char_move(wp);
        break;
    }
}
