/* Hydron's shots: type 0 flies straight on; type 1 floats slowly forward, then waits, and an attack of the
   opponent's knocks it away. */
#include "player.h"
#include "work.h"
#include "check.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pl11.h"
#include "pshl11.h"

static void pshl11_00_move(HITW *wp);
static void pshl11_00_int(HITW *wp);
static void pshl11_00_mov(HITW *wp);
static void pshl11_00_die(HITW *wp);
static void pshl11_00_die0(HITW *wp);
static void pshl11_00_die1(HITW *wp);
static void pshl11_00_ers(HITW *wp);
static void pshl11_01_move(HITW *wp);
static void pshl11_01_int(HITW *wp);
static void pshl11_01_mov(HITW *wp);
static void pshl11_01_die(HITW *wp);
static void pshl11_01_die0(HITW *wp);
static void pshl11_01_die1(HITW *wp);
static void pshl11_01_ers(HITW *wp);

/* by strength: rate_x, rate_y, rate_gx, rate_gy */
static const int pshl11_00_spd_tbl[3][4] = {
    { 0x30000, 0, 0, 0 },
    { 0x40000, 0, 0, 0 },
    { 0x50000, 0, 0, 0 },
};

HITW *pshl11_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl11_set_tbl[2])(HITW *) = { pshl11_00_move, pshl11_01_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl11_set_tbl[type];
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

static void pshl11_00_move(HITW *wp)
{
    static void (*pshl11_00_jmp_tbl[4])(HITW *) = { pshl11_00_int, pshl11_00_mov, pshl11_00_die, pshl11_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl11_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl11_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->rate_x = pshl11_00_spd_tbl[wp->atck_level][0];
    wp->rate_y = pshl11_00_spd_tbl[wp->atck_level][1];
    wp->rate_gx = pshl11_00_spd_tbl[wp->atck_level][2];
    wp->rate_gy = pshl11_00_spd_tbl[wp->atck_level][3];
    wp->disp_pos = pw->disp_pos;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(87.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(87.0f * pw->scale.x);
    }
    shell_char_set(wp, buff_ptr, wp->atck_level);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 64;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* flies until it leaves the screen or its time runs out */
static void pshl11_00_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->timer0-- <= 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    pl_rate_add((PLW *)wp);
}

static void pshl11_00_die(HITW *wp)
{
    static void (*pshl11_00_die_tbl[2])(HITW *) = { pshl11_00_die0, pshl11_00_die1 };

    pshl11_00_die_tbl[wp->routine_1](wp);
}

static void pshl11_00_die0(HITW *wp)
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
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 8);
}

static void pshl11_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl11_00_ers(HITW *wp)
{
    Push_hitck(wp);
}

static void pshl11_01_move(HITW *wp)
{
    static void (*pshl11_01_jmp_tbl[4])(HITW *) = { pshl11_01_int, pshl11_01_mov, pshl11_01_die, pshl11_01_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl11_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl11_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->rate_x = 0x20000;
    wp->rate_y = 0;
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    wp->disp_pos = pw->disp_pos;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(87.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(87.0f * pw->scale.x);
    }
    switch (wp->atck_level) {
    case 0:
        wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(16.0f * pw->scale.x);
        break;
    case 1:
        wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(64.0f * pw->scale.x);
        break;
    case 2:
        wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(112.0f * pw->scale.x);
        break;
    }
    shell_char_set(wp, buff_ptr, 4);
    if (pw->pl_sp_kind == 5) {
        wp->timer0 = 20;
    } else {
        wp->timer0 = 75;
    }
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* Whether an attack of the opponent's reaches the shot. hit_range_ck reads only the boxes' atari_dx..atari_ly,
   so the shot's head box takes the attack's place and the attack the hurt box's. */
static inline int pshl11_01_hit_ck(HITW *wp)
{
    PLW *em = wp->atari_flag == 0 ? &player_work[1] : &player_work[0];
    int atck_hit = em->code_ptr->atck_hit;

    if (atck_hit && hit_range_ck((PLW *)wp, em, (ATCK_TBL *)&wp->head_tbl_ptr[wp->pat_tbl_ptr->head],
                                 (HIT_RANGE *)&em->atck_tbl_ptr[atck_hit]) == 1) {
        return 1;
    }
    return 0;
}

/* floats forward for timer0, then holds with its next animation until timer0 runs out again */
static void pshl11_01_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (pshl11_01_hit_ck(wp)) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->routine_1 == 0) {
        pl_rate_add((PLW *)wp);
        if (wp->timer0-- <= 0) {
            wp->routine_1++;
            wp->timer0 = 80;
            shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 5);
        }
    } else if (wp->timer0-- <= 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
}

static void pshl11_01_die(HITW *wp)
{
    static void (*pshl11_01_die_tbl[2])(HITW *) = { pshl11_01_die0, pshl11_01_die1 };

    pshl11_01_die_tbl[wp->routine_1](wp);
}

/* knocked away: it rises off the screen */
static void pshl11_01_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_1++;
    pw->pl_shl_adrs = 0;
    wp->rate_y = 0x10000;
    wp->rate_gy = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 6);
}

static void pshl11_01_die1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    pl_rate_add_y((PLW *)wp);
    if (screen_ud_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        PL11_LW(pw)->shot_cnt--;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
}

static void pshl11_01_ers(HITW *wp)
{
    Push_hitck(wp);
}
