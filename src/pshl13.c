/* Rose's shots. Types 0 and 2 grow out of the fighter frame by frame, pushing the opponent back as they do,
   and then fly on; type 1 is a strike that lasts only while the fighter's move holds. */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl13.h"

static void pshl13_00_move(HITW *wp);
static void pshl13_01_move(HITW *wp);
static void pshl13_02_move(HITW *wp);
static void pshl13_00_int(HITW *wp);
static void pshl13_01_int(HITW *wp);
static void pshl13_02_int(HITW *wp);
static void pshl13_00_mov(HITW *wp);
static void pshl13_01_mov(HITW *wp);
static void pshl13_02_mov(HITW *wp);
static void pshl13_00_die(HITW *wp);
static void pshl13_00_die0(HITW *wp);
static void pshl13_00_die1(HITW *wp);
static void pshl13_01_die(HITW *wp);
static void pshl13_00_ers(HITW *wp);
static void pshl13_pos_set(HITW *wp);
static void pshl13_oshi_check(HITW *wp, PLW *em);

/* by strength: type 0's speed forward */
static const int pshl13_00_spd_tbl[3] = { 0x30000, 0x40000, 0x50000 };

HITW *pshl13_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl13_set_tbl[3])(HITW *) = { pshl13_00_move, pshl13_01_move, pshl13_02_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl13_set_tbl[type];
        wp->master_add = (HITW *)pl_w;
        wp->pl_no = pl_w->pl_no;
        wp->pl_type = pl_w->pl_type;
        wp->square_flag = 0;
        wp->type = type;
        wp->atck_level = pl_w->atck_level;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->be_flag = 1;
        wp->obj_prio = 2;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl13_00_move(HITW *wp)
{
    static void (*pshl13_00_jmp_tbl[4])(HITW *) = { pshl13_00_int, pshl13_00_mov, pshl13_00_die, pshl13_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl13_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl13_01_move(HITW *wp)
{
    static void (*pshl13_01_jmp_tbl[4])(HITW *) = { pshl13_01_int, pshl13_01_mov, pshl13_01_die, pshl13_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl13_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl13_02_move(HITW *wp)
{
    static void (*pshl13_02_jmp_tbl[4])(HITW *) = { pshl13_02_int, pshl13_02_mov, pshl13_00_die, pshl13_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl13_02_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl13_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->type0 = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 12);
    wp->chr_dir = pw->chr_dir;
    wp->rate_x = pshl13_00_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->timer0 = 180;
    wp->timer1 = 0;
    wp->in_screen = 1;
    wp->no_hit_flag = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    pshl13_pos_set(wp);
}

static void pshl13_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->damage_old = 0;
    pshl_tbl_set(wp, wp->type);
    switch (wp->atck_level) {
    case 0:
        wp->ros_ref_ok = -1;
        break;
    case 1:
        wp->ros_ref_ok = -2;
        break;
    case 2:
        wp->ros_ref_ok = -3;
        break;
    }
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 8);
    wp->rate_x = 0;
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    wp->disp_pos = pw->disp_pos;
    wp->chr_dir = pw->chr_dir;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    wp->timer1 = 0;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

static void pshl13_02_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->type0 = 0;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->atck_level + 2;
    wp->damage_old = wp->damage_new;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    pshl_tbl_set(wp, wp->atck_level + 3);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 2);
    wp->chr_dir = pw->chr_dir;
    wp->rate_x = 0x48000;
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->timer0 = 180;
    wp->timer1 = 0;
    pshl13_pos_set(wp);
    wp->in_screen = 1;
    wp->no_hit_flag = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl13_00_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    pshl13_pos_set(wp);
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
}

/* stays at the fighter while its move is at step 7 and chr01 has not come */
static void pshl13_01_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (pw->trans.chr01 > 0) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 7) {
        wp->disp_pos = pw->disp_pos;
        wp->chr_dir = pw->chr_dir;
    } else {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
}

/* With routine_1 set it waits two frames and then starts over as a new shot. */
static void pshl13_02_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    pshl13_pos_set(wp);
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 2;
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, wp->atck_level + 3);
        }
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
}

static void pshl13_00_die(HITW *wp)
{
    static void (*pshl13_00_die_tbl[2])(HITW *) = { pshl13_00_die0, pshl13_00_die1 };

    pshl13_00_die_tbl[wp->routine_1](wp);
}

static void pshl13_00_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_1++;
    if (wp->reflect_flag) {
        em->pl_shl_cnt--;
        if (em->pl_shl_adrs == wp) {
            em->pl_shl_adrs = 0;
        }
    } else {
        pw->pl_shl_cnt--;
        pw->pl_shl_adrs = 0;
    }
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 15);
}

static void pshl13_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl13_01_die(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    pw->pl_shl_cnt--;
    pw->pl_shl_adrs = 0;
}

static void pshl13_00_ers(HITW *wp)
{
    Push_hitck(wp);
}

/* Until it has grown out (type0 set), it sits at the fighter, stepping out by timer1 to the frame count of its
   strength; then its animation turns to the flying one. A hit to the fighter ends it. */
static void pshl13_pos_set(HITW *wp)
{
    short pshl13_pos_tbl[22] = {
        0, 10, 21, 30, 39, 50, 60, 70, 81, 91, 101, 112, 122, 132, 143, 153, 163, 174, 184, 194, 205, 216,
    };
    short posx;
    short time;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    unsigned int *buff_ptr;

    if (wp->type0) {
        return;
    }
    if (pw->pl_damage_flag) {
        wp->in_screen = 0;
        wp->be_flag = 2;
        wp->no_hit_flag = 1;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        return;
    }
    posx = pshl13_pos_tbl[wp->timer1];
    if (wp->chr_dir == 0) {
        posx = -posx;
    }
    if (wp->type == 0) {
        switch (wp->atck_level) {
        case 0:
            time = 10;
            break;
        case 1:
            time = 14;
            break;
        case 2:
            time = 18;
            break;
        }
    } else {
        switch (wp->atck_level) {
        case 0:
            time = 10;
            break;
        case 1:
            time = 18;
            break;
        case 2:
            time = 14;
            break;
        }
    }
    if (wp->timer1 < time) {
        wp->timer1++;
        wp->disp_pos = pw->disp_pos;
        wp->disp_pos.xx.w.h += posx;
        wp->disp_pos.yy.w.h += 66;
        pshl13_oshi_check(wp, em);
    }
    if (time == wp->timer1) {
        buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
        wp->type0++;
        wp->no_hit_flag = 0;
        if (wp->type == 0) {
            shell_char_set(wp, buff_ptr, 0);
        } else {
            shell_char_set(wp, buff_ptr, wp->atck_level + 5);
        }
    }
}

/* Where the shot's push box meets the opponent's, the opponent is pushed out of it, or the fighter is pushed
   back when the opponent is against the wall. */
static void pshl13_oshi_check(HITW *wp, PLW *em)
{
    PLW *pw = (PLW *)wp->master_add;
    short range_dx1;
    short range_dx2;
    short range_dy2;
    unsigned char neg_flag;
    unsigned char hit1;
    unsigned char hit2;
    HIT_RANGE range1;
    HIT_RANGE range2;

    hit1 = wp->pat_tbl_ptr->oshi;
    hit2 = em->pat_tbl_ptr->oshi;
    range1 = wp->oshi_tbl_ptr[hit1];
    range2 = em->oshi_tbl_ptr[hit2];
    if (hit1 == 0) {
        return;
    }
    if (hit2 == 0) {
        return;
    }
    if (em->catch_flag) {
        return;
    }
    if (em->routine_0 == 1 && em->routine_1 == 2 && em->routine_2 == 3) {
        return;
    }
    range_dx1 = em->disp_pos.yy.w.h + range2.atari_dy;
    range_dy2 = wp->disp_pos.yy.w.h + range1.atari_dy;
    if ((range_dy2 = range_dx1 - range_dy2) < 0) {
        range_dy2 = -range_dy2;
    }
    if ((range_dy2 -= range1.atari_ly + range2.atari_ly) >= 0) {
        return;
    }
    range_dx1 = range1.atari_dx;
    if (wp->chr_dir) {
        range_dx1 = -range_dx1;
    }
    range_dx1 += wp->disp_pos.xx.w.h;
    range_dx2 = range2.atari_dx;
    if (em->chr_dir) {
        range_dx2 = -range_dx2;
    }
    range_dx2 += em->disp_pos.xx.w.h;
    if ((range_dx2 -= range_dx1) < 0) {
        range_dx2 = -range_dx2;
        neg_flag = 1;
    } else {
        neg_flag = 0;
    }
    if ((range_dx2 -= range1.atari_lx + range2.atari_lx) > 0) {
        return;
    }
    pw->pl_oshi_flag = 1;
    em->pl_oshi_flag = 1;
    range_dx2 = -range_dx2;
    if (em->pl_kabe_flag != 0) {
        if (em->pl_kabe_flag == 1) {
            pw->disp_pos.xx.w.h += range_dx2;
        } else {
            pw->disp_pos.xx.w.h -= range_dx2;
        }
    } else {
        if (neg_flag == 1 && pw->disp_pos.xx.w.h >= em->disp_pos.xx.w.h) {
            range_dx2 = -range_dx2;
        }
        em->disp_pos.xx.w.h += range_dx2;
    }
}
