/* Shin Akuma's shots: type 0 the Gou Hadouken, 1 the Zankuu Hadouken from the air, 2 to 4 the Shakunetsu
   Hadouken, 5 to 7 the Messatsu Gou Hadou and 8 to 10 the Tenma Gou Zankuu. Each bursts at twice his size, or
   1.6 times for those from the air. */
#include "player.h"
#include "work.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "pshl2d.h"

static void pshl2d_00_move(HITW *wp);
static void pshl2d_01_move(HITW *wp);
static void pshl2d_02_move(HITW *wp);
static void pshl2d_05_move(HITW *wp);
static void pshl2d_08_move(HITW *wp);
static void pshl2d_00_int(HITW *wp);
static void pshl2d_01_int(HITW *wp);
static void pshl2d_02_int(HITW *wp);
static void pshl2d_05_int(HITW *wp);
static void pshl2d_08_int(HITW *wp);
static void pshl2d_00_mov(HITW *wp);
static void pshl2d_00_die(HITW *wp);
static void pshl2d_00_die0(HITW *wp);
static void pshl2d_00_die1(HITW *wp);
static void pshl2d_00_ers(HITW *wp);

/* by strength: the speed of the shots along the ground */
static const int pshl2d_00_spd_tbl[4] = { 0x30000, 0x40000, 0x50000, 0x50000 };
/* by strength: x and y speeds of the shots from the air */
static const int pshl2d_01_spd_tbl[6] = {
    0x28000, -0x30000,
    0x30000, -0x38000,
    0x38000, -0x40000,
};
static const int pshl2d_06_spd_tbl[6] = {
    0x50000, -0x40000,
    0x50000, -0x40000,
    0x50000, -0x40000,
};

HITW *pshl2d_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl2d_set_tbl[11])(HITW *) = {
        pshl2d_00_move,
        pshl2d_01_move,
        pshl2d_02_move,
        pshl2d_02_move,
        pshl2d_02_move,
        pshl2d_05_move,
        pshl2d_05_move,
        pshl2d_05_move,
        pshl2d_08_move,
        pshl2d_08_move,
        pshl2d_08_move,
    };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        wp->jmp_addr = pshl2d_set_tbl[type];
        wp->type = type;
        wp->atck_level = pl_w->atck_level;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->pl_no = pl_w->pl_id;
        wp->square_flag = 0;
        wp->master_add = (HITW *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->be_flag = 1;
        wp->obj_prio = 2;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl2d_00_move(HITW *wp)
{
    static void (*pshl2d_00_jmp_tbl[4])(HITW *) = { pshl2d_00_int, pshl2d_00_mov, pshl2d_00_die, pshl2d_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2d_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl2d_01_move(HITW *wp)
{
    static void (*pshl2d_01_jmp_tbl[4])(HITW *) = { pshl2d_01_int, pshl2d_00_mov, pshl2d_00_die, pshl2d_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2d_01_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl2d_02_move(HITW *wp)
{
    static void (*pshl2d_02_jmp_tbl[4])(HITW *) = { pshl2d_02_int, pshl2d_00_mov, pshl2d_00_die, pshl2d_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2d_02_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl2d_05_move(HITW *wp)
{
    static void (*pshl2d_05_jmp_tbl[4])(HITW *) = { pshl2d_05_int, pshl2d_00_mov, pshl2d_00_die, pshl2d_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2d_05_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl2d_08_move(HITW *wp)
{
    static void (*pshl2d_08_jmp_tbl[4])(HITW *) = { pshl2d_08_int, pshl2d_00_mov, pshl2d_00_die, pshl2d_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2d_08_jmp_tbl[wp->routine_0](wp);
    }
}

/* the Gou Hadouken */
static void pshl2d_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->damage_new = 0;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level);
    wp->rate_x = pshl2d_00_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - 87.0f * pw->scale.x;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + 87.0f * pw->scale.x;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + 64.0f * pw->scale.y;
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
    wp->dst_mode = 1;
}

/* the Zankuu Hadouken: down at an angle */
static void pshl2d_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->damage_new = 0;
    wp->damage_old = 0;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 3);
    wp->rate_x = pshl2d_01_spd_tbl[wp->atck_level * 2];
    wp->rate_y = pshl2d_01_spd_tbl[wp->atck_level * 2 + 1];
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - 58.0f * pw->scale.x;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + 58.0f * pw->scale.x;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + 54.0f * pw->scale.y;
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
    wp->dir = 0;
    wp->src_mode = 4;
    wp->dst_mode = 1;
}

/* the Shakunetsu Hadouken: it burns, and hits as many times as its strength */
static void pshl2d_02_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->fire_hadou_flag = 1;
    wp->damage_new = wp->atck_level;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 6);
    wp->rate_x = pshl2d_00_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - 87.0f * pw->scale.x;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + 87.0f * pw->scale.x;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + 64.0f * pw->scale.y;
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
    wp->dst_mode = 1;
}

/* the Messatsu Gou Hadou */
static void pshl2d_05_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->damage_new = wp->atck_level * 2 + 3;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 9);
    wp->rate_x = pshl2d_00_spd_tbl[wp->atck_level];
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - 87.0f * pw->scale.x;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + 87.0f * pw->scale.x;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + 64.0f * pw->scale.y;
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
    wp->dst_mode = 1;
}

/* the Tenma Gou Zankuu: down at an angle */
static void pshl2d_08_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 1;
    wp->damage_new = wp->atck_level * 2 + 3;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, wp->type);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 12);
    wp->rate_x = pshl2d_06_spd_tbl[wp->atck_level * 2];
    wp->rate_y = pshl2d_06_spd_tbl[wp->atck_level * 2 + 1];
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - 62.0f * pw->scale.x;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + 62.0f * pw->scale.x;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(49.0f * pw->scale.y);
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
    wp->dst_mode = 1;
}

/* Its flight, until it leaves the screen, its time is up or it reaches his floor, with a pause after each hit.
   The Zankuu Hadouken's picture follows its rise or fall, dir marking which it shows. */
static void pshl2d_00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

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
    if (screen_lr_ck((WORK *)wp) == 0) {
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
    } else if (pw->land_pos > wp->disp_pos.yy.w.h) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        pl_setoff_sd(wp);
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    if (wp->type == 1) {
        buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
        if (wp->dir == 0) {
            if (wp->rate_y > 0) {
                shell_char_set(wp, buff_ptr, wp->atck_level + 20);
                wp->dir++;
            }
        } else if (wp->rate_y < 0) {
            shell_char_set(wp, buff_ptr, wp->atck_level + 3);
            wp->dir = 0;
        }
    }
}

static void pshl2d_00_die(HITW *wp)
{
    static void (*pshl2d_00_die_tbl[2])(HITW *) = { pshl2d_00_die0, pshl2d_00_die1 };

    pshl2d_00_die_tbl[wp->routine_1](wp);
}

/* The shot is no longer out: its burst. */
static void pshl2d_00_die0(HITW *wp)
{
    unsigned int *buff_ptr;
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
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->scale = pw->scale;
    switch (wp->type) {
    default:
    case 0:
        shell_char_set(wp, buff_ptr, 15);
        wp->scale.x *= 2.0f;
        wp->scale.y *= 2.0f;
        break;
    case 1:
        if (wp->dir == 0) {
            shell_char_set(wp, buff_ptr, 16);
        } else {
            shell_char_set(wp, buff_ptr, 23);
        }
        wp->scale.x *= 1.6f;
        wp->scale.y *= 1.6f;
        break;
    case 2:
    case 3:
    case 4:
        shell_char_set(wp, buff_ptr, 17);
        wp->scale.x *= 2.0f;
        wp->scale.y *= 2.0f;
        break;
    case 5:
    case 6:
    case 7:
        shell_char_set(wp, buff_ptr, 18);
        wp->scale.x *= 2.0f;
        wp->scale.y *= 2.0f;
        break;
    case 8:
    case 9:
    case 10:
        shell_char_set(wp, buff_ptr, 19);
        wp->scale.x *= 1.6f;
        wp->scale.y *= 1.6f;
        break;
    }
}

static void pshl2d_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl2d_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
