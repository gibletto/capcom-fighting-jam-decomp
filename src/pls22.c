/* pl22's flashes: pls22_set's flicker at a random place about the fighter (type 0) or the opponent (type 1);
   pls22_bubble_set's eight bubbles burst outward from a shot. */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "flps2math.h"
#include "pls22.h"

/* an angle of 0x10000 a turn in degrees, and degrees in radians */
#define ANG_DEG(n) ((n) * 360.0f / 65536.0f)
#define DEG_RAD(n) (3.1415927f * (n) / 180.0f)

static void bubble_move(WORK *wp);
static void bubble_int(WORK *wp);
static void bubble_mov(WORK *wp);
static void bubble_die(WORK *wp);
static void bubble_ers(WORK *wp);
static void pls22_fr0_move(WORK *wp);
static void pls22_fr0_int(WORK *wp);
static void pls22_fr0_mov(WORK *wp);
static void pls22_fr0_die(WORK *wp);
static void pls22_fr0_ers(WORK *wp);

static void (*free_mv_tbl[2])(WORK *);

void pls22_set(PLW *pw, unsigned char type)
{
    WORK *wp;

    switch (type) {
    case 0:
        wp = Pull_work(0, 0, 0);
        if (wp) {
            wp->jmp_addr = free_mv_tbl[0];
            wp->master_add = (WORK *)pw;
            wp->pl_type = pw->pl_type;
            wp->pl_no = pw->pl_no;
            wp->square_flag = 0;
            wp->obj_prio = 2;
            wp->type = 0;
            wp->be_flag = 1;
        }
        break;
    case 1:
        wp = Pull_work(0, 0, 0);
        if (wp) {
            wp->jmp_addr = free_mv_tbl[1];
            wp->master_add = (WORK *)pw;
            wp->pl_type = pw->pl_type;
            wp->pl_no = pw->pl_no;
            wp->square_flag = 0;
            wp->obj_prio = 2;
            wp->type = 1;
            wp->be_flag = 1;
        }
        break;
    }
}

/* one bubble from the shot mwp, heading the way its type gives */
static inline void bubble_put(HITW *mwp, int type)
{
    PLW *pw = (PLW *)mwp->master_add;
    WORK *wp = Pull_work(0, 0, 0);

    if (wp) {
        wp->jmp_addr = bubble_move;
        wp->master_add = (WORK *)pw;
        wp->work_address = (WORK *)mwp;
        wp->pl_type = pw->pl_type;
        wp->pl_no = pw->pl_no;
        wp->square_flag = 0;
        wp->type = type;
        wp->be_flag = 1;
    }
}

void pls22_bubble_set(HITW *mwp, unsigned char type)
{
    switch (type) {
    case 0:
        bubble_put(mwp, 0);
        bubble_put(mwp, 4);
        bubble_put(mwp, 8);
        bubble_put(mwp, 12);
        bubble_put(mwp, 16);
        bubble_put(mwp, 20);
        bubble_put(mwp, 24);
        bubble_put(mwp, 28);
        break;
    }
}

static void bubble_move(WORK *wp)
{
    static void (*bubble_jmp_tbl[4])(WORK *) = { bubble_int, bubble_mov, bubble_die, bubble_ers };
    PLW *pw = (PLW *)wp->master_add;
    HITW *mwp = (HITW *)wp->work_address;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    wp->obj_prio = mwp->obj_prio;
    wp->prio_level = mwp->prio_level - 1;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        bubble_jmp_tbl[wp->routine_0](wp);
    }
}

/* Its type is its heading, in 32nds of a turn. */
static void bubble_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    HITW *mwp = (HITW *)wp->work_address;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = wp->type;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 20);
    wp->disp_pos = mwp->disp_pos;
    wp->color_flag = 1;
    wp->obj_color = mwp->obj_color;
    wp->chr_dir = mwp->chr_dir;
    wp->timer0 = 60;
    wp->timer1 = 2000;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* It moves out along its heading at a speed of timer1, which falls by a quarter each frame; it goes when that
   is under 100 or after timer0 frames. */
static void bubble_mov(WORK *wp)
{
    float rad;
    float spd;
    float x;

    if (--wp->timer0 < 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        return;
    }
    ef_char_move(wp);
    spd = 256.0f * wp->timer1;
    rad = DEG_RAD(ANG_DEG((short)(((40 - wp->dir) & 0x1F) << 11)));
    x = 1.625f * (256.0f * (spd * (1000.0f * flCos(rad)) / 100000.0f));
    if (wp->chr_dir == 0) {
        wp->disp_pos.xx.l += (int)x;
    } else {
        wp->disp_pos.xx.l -= (int)x;
    }
    wp->disp_pos.yy.l += (int)(2.0f * (256.0f * (spd * (1000.0f * flSin(rad)) / 125000.0f)));
    if ((wp->timer1 = wp->timer1 / 4 * 3) < 100) {
        wp->routine_0++;
        wp->in_screen = 0;
    }
}

static void bubble_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void bubble_ers(WORK *wp)
{
    Push_work(wp);
}

static void (*free_mv_tbl[2])(WORK *) = { pls22_fr0_move, pls22_fr0_move };

static void pls22_fr0_move(WORK *wp)
{
    static void (*pls22_fr0_jmp_tbl[4])(WORK *) = { pls22_fr0_int, pls22_fr0_mov, pls22_fr0_die, pls22_fr0_ers };
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->pl_type != pw->pl_type) {
        Push_work(wp);
        return;
    }
    if (wp->type == 0) {
        wp->obj_prio = pw->obj_prio;
        wp->prio_level = pw->prio_level - 1;
    } else {
        wp->obj_prio = em->obj_prio;
        wp->prio_level = em->prio_level - 1;
    }
    wp->draw_type = pw->draw_type | 0x40;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    if (em->pl_special_req == 0) {
        pls22_fr0_jmp_tbl[wp->routine_0](wp);
    }
}

/* one of four animations at random */
static void pls22_fr0_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    unsigned int *buff_ptr;
    int chrno;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 3);
    chrno = (Rnd() & 3) + 26;
    ef_char_set(wp, buff_ptr, chrno);
    if (wp->type == 0) {
        wp->disp_pos = pw->disp_pos;
    } else {
        wp->disp_pos = em->disp_pos;
    }
    wp->disp_pos.xx.w.h += (short)(32 - (Rnd() & 63));
    wp->disp_pos.yy.w.h += (short)((Rnd() & 31) + 64);
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

static void pls22_fr0_mov(WORK *wp)
{
    ef_char_move(wp);
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
    }
}

static void pls22_fr0_die(WORK *wp)
{
    wp->routine_0++;
    Push_work(wp);
}

static void pls22_fr0_ers(WORK *wp)
{
    Push_work(wp);
}
