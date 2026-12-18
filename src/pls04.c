/* Zangief's effect for the Double Lariat: the sprite at his feet, which lasts while he spins. */
#include "player.h"
#include "plsub1.h"
#include "o_sub2.h"
#include "pls04.h"

static void pls04_move(WORK *wp);
static void pls04_int(WORK *wp);
static void pls04_mov(WORK *wp);
static void pls04_die(WORK *wp);
static void pls04_ers(WORK *wp);

void pls04_set(PLW *pl_w, unsigned char type)
{
    WORK *wp;

    switch (type) {
    case 0:
        wp = Pull_work(0, 0, 0);
        if (wp) {
            wp->jmp_addr = pls04_move;
            wp->master_add = (WORK *)pl_w;
            wp->pl_type = pl_w->pl_type;
            wp->pl_no = pl_w->pl_no;
            wp->square_flag = 0;
            wp->obj_prio = 2;
            wp->type = 7;
            wp->be_flag = 1;
        }
        break;
    }
}

static void pls04_move(WORK *wp)
{
    static void (*pls04_jmp_tbl[4])(WORK *) = { pls04_int, pls04_mov, pls04_die, pls04_ers };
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
        pls04_jmp_tbl[wp->routine_0](wp);
    }
}

static void pls04_int(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->dir = 0;
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 7);
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.yy.w.h = pw->land_pos;
    wp->disp_pos.yy.w.l = 0;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 32;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

static void pls04_mov(WORK *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    ef_char_move(wp);
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h;
    if (pw->routine_0 == 1 && pw->routine_1 == 7 && pw->type == 2) {
        if (pw->trans.chr01 != 2) {
            wp->routine_0++;
            wp->in_screen = 0;
        }
    } else if (pw->pl_damage_flag) {
        wp->routine_0++;
        wp->in_screen = 0;
    } else if (!(pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 7
                 && (pw->pl_sp_kind == 3 || pw->pl_sp_kind == 4) && (pw->routine_3 == 2 || pw->routine_3 == 3))) {
        wp->routine_0++;
        ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), 8);
    }
}

static void pls04_die(WORK *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        Push_work(wp);
    } else {
        ef_char_move(wp);
    }
}

static void pls04_ers(WORK *wp)
{
    Push_work(wp);
}
