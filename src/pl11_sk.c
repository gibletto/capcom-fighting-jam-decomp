/* Hydron's ground pieces: a pair of hit works on the ground ahead of it, farther for a stronger move; type 0 is
   drawn behind the fighter, type 1 in front. Its animation's pl_free shows them. */
#include "player.h"
#include "work.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pl11_sk.h"

static void sk_move(HITW *wp);
static void sk_int(HITW *wp);
static void sk_mov(HITW *wp);
static void sk_set_pos(HITW *wp);
static void sk_die(HITW *wp);
static void sk_ers(HITW *wp);
static void sk_char_set(HITW *wp);

void pl11_sk_set(PLW *pw)
{
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = sk_move;
        wp->master_add = (HITW *)pw;
        wp->atari_flag = pw->atari_flag;
        wp->oricom_flag = pw->oricom_flag;
        wp->pl_no = pw->pl_id;
        wp->square_flag = pw->square_flag;
        wp->pl_type = pw->pl_type;
        wp->type = 0;
        wp->be_flag = 1;
        wp->shell_no_death = 1;
        wp->obj_prio = 0;
    }
    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = sk_move;
        wp->master_add = (HITW *)pw;
        wp->atari_flag = pw->atari_flag;
        wp->oricom_flag = pw->oricom_flag;
        wp->pl_no = pw->pl_id;
        wp->square_flag = pw->square_flag;
        wp->pl_type = pw->pl_type;
        wp->type = 1;
        wp->be_flag = 1;
        wp->shell_no_death = 1;
        wp->obj_prio = 7;
    }
}

static void sk_move(HITW *wp)
{
    static void (*sk_jmp_tbl[4])(HITW *) = { sk_int, sk_mov, sk_die, sk_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        sk_jmp_tbl[wp->routine_0](wp);
    }
}

static void sk_int(HITW *wp)
{
    unsigned int *buff_ptr;
    PLW *pw = (PLW *)wp->master_add;

    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->routine_0++;
    wp->chr_dir = pw->chr_dir;
    wp->hit_flag = 0;
    if (wp->type) {
        wp->no_hit_flag = 1;
    }
    wp->table_bin = pw->table_bin;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, buff_ptr, 7);
    wp->in_screen = 0;
    wp->dir = 0;
    sk_set_pos(wp);
    wp->draw_type = 0;
    wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->argb.a = 0.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
}

/* A hit passes its hit stop to the master. The back piece can hit again whenever its chr01 is clear. */
static void sk_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->hit_flag) {
        pw->hs_timer = wp->hs_timer;
        wp->hit_flag = 0;
        wp->be_flag = 1;
        pshl_tbl_set(wp, 0);
    }
    if (wp->trans.chr01 == 0 && wp->type == 0) {
        wp->no_hit_flag = 0;
    }
    sk_set_pos(wp);
}

static void sk_set_pos(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;

    wp->chr_dir = pw->chr_dir;
    wp->disp_pos.yy.w.h = pw->land_pos;
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h;
    switch (pw->atck_level) {
    case 0:
        posx = 128;
        break;
    case 1:
        posx = 192;
        break;
    case 2:
        posx = 256;
        break;
    }
    if (wp->type == 0) {
        posx -= 16;
        wp->disp_pos.yy.w.h -= 8;
    } else {
        posx += 16;
        wp->disp_pos.yy.w.h += 8;
    }
    if (wp->chr_dir == 0) {
        posx = -posx;
    }
    wp->disp_pos.xx.w.h += posx;
    sk_char_set(wp);
}

static void sk_die(HITW *wp)
{
    wp->in_screen = 0;
    wp->routine_0++;
}

static void sk_ers(HITW *wp)
{
    Push_hitck(wp);
}

/* The master's pl_free picks the frame of the pieces' animation 7; 0 hides them. */
static void sk_char_set(HITW *wp)
{
    unsigned int *buff_ptr;
    CODE_TBL *ptr;
    PLW *pw = (PLW *)wp->master_add;

    if (pw->code_ptr->pl_free) {
        wp->in_screen = 1;
        if (wp->dir != pw->code_ptr->pl_free) {
            wp->dir = pw->code_ptr->pl_free;
            buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
            pshl_tbl_set(wp, 0);
            shell_char_set(wp, buff_ptr, 7);
            ptr = wp->code_ptr;
            ptr = wp->code_ptr = ptr + pw->code_ptr->pl_free;
            wp->trans.chr00 = ptr->chr_type0;
            wp->trans.chr01 = ptr->chr_type1;
            wp->trans.chr_cnt = ptr->chr_cnt;
            wp->trans.seq_type = ptr->seq_type;
            wp->trans.pno = ptr->pno;
            wp->trans.fm_no = ptr->fm_no;
        }
    } else {
        wp->in_screen = 0;
        wp->dir = 0;
    }
}
