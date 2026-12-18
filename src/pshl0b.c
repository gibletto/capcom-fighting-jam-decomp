/* Sakura's shots: the shot (type 0), the shot of its super combo (1 to 3), which hits more than once, and the shot
   held at its hands (4) till its animation ends. */
#include "player.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "pl0b.h"
#include "pshl0b.h"

static void pshl0b_00_move(HITW *wp);
static void pshl0b_01_move(HITW *wp);
static void pshl0b_00_int(HITW *wp);
static void pshl0b_01_int(HITW *wp);
static void pshl0b_00_mov(HITW *wp);
static void pshl0b_01_mov(HITW *wp);
static void pshl0b_04_move(HITW *wp);
static void pshl0b_04_int(HITW *wp);
static void pshl0b_04_mov(HITW *wp);
static void pshl0b_00_die(HITW *wp);
static void pshl0b_00_die0(HITW *wp);
static void pshl0b_00_die1(HITW *wp);
static void pshl0b_01_die(HITW *wp);
static void pshl0b_01_die0(HITW *wp);
static void pshl0b_01_die1(HITW *wp);
static void pshl0b_04_die(HITW *wp);
static void pshl0b_04_die0(HITW *wp);
static void pshl0b_04_die1(HITW *wp);
static void pshl0b_00_ers(HITW *wp);

static const int pshl0b_00_spd_tbl[4] = { 0x48000, 0x38000, 0x24000, 0x24000 };
static const unsigned char pshl0b_00_time_tbl[4] = { 45, 30, 20, 20 };

HITW *pshl0b_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl0b_set_tbl[5])(HITW *) = {
        pshl0b_00_move, pshl0b_01_move, pshl0b_01_move, pshl0b_01_move, pshl0b_04_move,
    };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        wp->jmp_addr = pshl0b_set_tbl[type];
        wp->type = type;
        wp->atck_level = pl_w->atck_level;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = pl_w->square_flag;
        wp->master_add = (HITW *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->be_flag = 1;
        wp->obj_prio = 2;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl0b_00_move(HITW *wp)
{
    static void (*pshl0b_00_jmp_tbl[4])(HITW *) = { pshl0b_00_int, pshl0b_00_mov, pshl0b_00_die, pshl0b_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl0b_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl0b_01_move(HITW *wp)
{
    static void (*pshl0b_01_jmp_tbl[4])(HITW *) = { pshl0b_01_int, pshl0b_01_mov, pshl0b_01_die, pshl0b_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl0b_01_jmp_tbl[wp->routine_0](wp);
    }
}

/* Type 4 is the held shot's hit: it has vitality by its strength. */
static void pshl0b_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    if (wp->type == 4) {
        wp->damage_new = wp->atck_level + 2;
    } else {
        wp->damage_new = 0;
    }
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level);
    wp->rate_x = pshl0b_00_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(89.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(89.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(54.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = pshl0b_00_time_tbl[wp->atck_level];
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* Its vitality, which each new frame of its animation takes from. */
static void pshl0b_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->atck_level + 2;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 3);
    wp->dir = wp->trans.chr01;
    wp->rate_x = 0x30000;
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(89.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(89.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(54.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->timer0 = 180;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 0;
    wp->timer1 = 0;
}

/* Its flight, till it leaves the screen or its time is up; a pause between its hits. */
static void pshl0b_00_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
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
            pshl_tbl_set(wp, wp->type);
        }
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
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
}

/* Its flight: one less vitality at each new frame, till it leaves the screen, its time is up or its animation
   ends (timer1 set). */
static void pshl0b_01_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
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
            pshl_tbl_set(wp, wp->type);
        }
        return;
    }
    if (wp->dir != wp->trans.chr01) {
        wp->dir = wp->trans.chr01;
        if (wp->damage_new) {
            wp->damage_new--;
            pshl_tbl_set(wp, wp->type);
        }
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->timer1 = 1;
    } else if (wp->timer0-- <= 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->timer1 = 1;
    } else if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->timer1 = 1;
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
}

static void pshl0b_04_move(HITW *wp)
{
    static void (*pshl0b_04_jmp_tbl[4])(HITW *) = { pshl0b_04_int, pshl0b_04_mov, pshl0b_04_die, pshl0b_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl0b_04_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl0b_04_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_new = wp->atck_level;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 15);
    wp->rate_x = wp->rate_gx = 0;
    wp->rate_y = wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(89.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(89.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(54.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 1;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
}

/* Till Sakura is struck or the animation ends; a pause between its hits. */
static void pshl0b_04_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 12;
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, wp->type);
        }
        return;
    }
    if (pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->in_screen = 0;
        return;
    }
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
}

static void pshl0b_00_die(HITW *wp)
{
    static void (*pshl0b_00_die_tbl[2])(HITW *) = { pshl0b_00_die0, pshl0b_00_die1 };

    pshl0b_00_die_tbl[wp->routine_1](wp);
}

/* The shot is no longer out: its burst. */
static void pshl0b_00_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_1++;
    wp->be_flag = 2;
    if (wp->reflect_flag) {
        em->pl_shl_cnt--;
        if (em->pl_shl_adrs == wp) {
            em->pl_shl_adrs = 0;
        }
    } else {
        pw->pl_shl_cnt--;
        pw->pl_shl_adrs = 0;
    }
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 6);
}

static void pshl0b_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl0b_01_die(HITW *wp)
{
    static void (*pshl0b_01_die_tbl[2])(HITW *) = { pshl0b_01_die0, pshl0b_01_die1 };

    pshl0b_01_die_tbl[wp->routine_1](wp);
}

static void pshl0b_01_die0(HITW *wp)
{
    unsigned int *buff_ptr;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    wp->routine_1++;
    wp->be_flag = 2;
    if (wp->reflect_flag) {
        em->pl_shl_cnt--;
        if (em->pl_shl_adrs == wp) {
            em->pl_shl_adrs = 0;
        }
    } else {
        pw->pl_shl_cnt--;
        pw->pl_shl_adrs = 0;
    }
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    shell_char_set(wp, buff_ptr, wp->atck_level + 9);
}

static void pshl0b_01_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl0b_04_die(HITW *wp)
{
    static void (*pshl0b_04_die_tbl[2])(HITW *) = { pshl0b_04_die0, pshl0b_04_die1 };

    pshl0b_04_die_tbl[wp->routine_1](wp);
}

/* The shot is no longer out; its animation plays on. */
static void pshl0b_04_die0(HITW *wp)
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
    wp->be_flag = 2;
}

/* Till its animation ends, which lets Sakura's move go on. */
static void pshl0b_04_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        PLW *pw = (PLW *)wp->master_add;

        wp->routine_0++;
        wp->routine_1 = 0;
        PL0B_LW(pw)->shot_end_flag = 1;
    }
    shell_char_move(wp);
}

static void pshl0b_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
