/* pl1d's shots: the shot (type 0), the eight of its first super combo (1), the large one of its second (2),
   and the three of its attack on a downed opponent (3 to 5). */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "flps2math.h"
#include "pshl1d.h"

/* an angle of 0x10000 a turn in degrees, and degrees in radians */
#define ANG_DEG(n) ((n) * 360.0f / 65536.0f)
#define DEG_RAD(n) (3.1415927f * (n) / 180.0f)

/* puts the super combo's shot on its ring round the owner, at the place its dir gives */
inline static void ring_pos_set(HITW *wp)
{
    int *pos_x = &wp->disp_pos.xx.l;
    float rad;
    float x;

    wp->disp_pos = wp->master_add->disp_pos;
    wp->disp_pos.yy.w.h += 56;
    rad = DEG_RAD(ANG_DEG((short)(((40 - wp->dir) & 0x1F) << 11)));
    x = 1.625f * (256.0f * (256000.0f * (1000.0f * flCos(rad)) / 100000.0f));
    if (wp->chr_dir == 0) {
        *pos_x += (int)x;
    } else {
        *pos_x -= (int)x;
    }
    wp->disp_pos.yy.l += (int)(2.0f * (256.0f * (819200.0f * (1000.0f * flSin(rad)) / 125000.0f)));
}

static const int pshl1d_00_spd_tbl[3] = { 0x30000, 0x40000, 0x50000 };
static const int pshl1d_01_spd_tbl[3] = { 0x50000, 0x50000, 0x50000 };
static const int pshl1d_03_spd_tbl[6] = { 0x60000, -0x40000, 0x40000, -0x40000, 0x20000, -0x40000 };

static void pshl1d_00_move(HITW *wp);
static void pshl1d_02_move(HITW *wp);
static void pshl1d_03_move(HITW *wp);
static void pshl1d_00_int(HITW *wp);
static void pshl1d_03_int(HITW *wp);
static void pshl1d_00_mov(HITW *wp);
static void pshl1d_00_die(HITW *wp);
static void pshl1d_00_die0(HITW *wp);
static void pshl1d_00_die1(HITW *wp);
static void pshl1d_03_die(HITW *wp);
static void pshl1d_03_die0(HITW *wp);
static void pshl1d_03_die1(HITW *wp);
static void pshl1d_00_ers(HITW *wp);
static void pshl1d_02_int(HITW *wp);
static void pshl1d_02_mov(HITW *wp);
static void pshl1d_02_die(HITW *wp);
static void pshl1d_02_die0(HITW *wp);
static void pshl1d_02_die1(HITW *wp);

HITW *pshl1d_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl1d_set_tbl[6])(HITW *) = {
        pshl1d_00_move, pshl1d_00_move, pshl1d_02_move, pshl1d_03_move, pshl1d_03_move, pshl1d_03_move,
    };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl1d_set_tbl[type];
        wp->master_add = (HITW *)pl_w;
        wp->pl_type = pl_w->pl_type;
        wp->pl_no = pl_w->pl_no;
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

static void pshl1d_00_move(HITW *wp)
{
    static void (*pshl1d_00_jmp_tbl[4])(HITW *) = {
        pshl1d_00_int, pshl1d_00_mov, pshl1d_00_die, pshl1d_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1d_00_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl1d_02_move(HITW *wp)
{
    static void (*pshl1d_02_jmp_tbl[4])(HITW *) = {
        pshl1d_02_int, pshl1d_02_mov, pshl1d_02_die, pshl1d_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1d_02_jmp_tbl[wp->routine_0](wp);
    }
}

/* the downed-opponent shots move as the shot does */
static void pshl1d_03_move(HITW *wp)
{
    static void (*pshl1d_03_jmp_tbl[4])(HITW *) = {
        pshl1d_03_int, pshl1d_00_mov, pshl1d_03_die, pshl1d_00_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1d_03_jmp_tbl[wp->routine_0](wp);
    }
}

/* the shot starts at its hand; each of the super combo's eight starts on a ring round it, by its dir */
static void pshl1d_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    if (wp->type == 0) {
        wp->ros_ref_ok = 1;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
    } else {
        wp->ros_ref_ok = 0;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 0;
    }
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (wp->type == 0) {
        shell_char_set(wp, buff_ptr, wp->atck_level);
    } else {
        shell_char_set(wp, buff_ptr, 3);
    }
    if (wp->type == 0) {
        wp->rate_x = pshl1d_00_spd_tbl[wp->atck_level];
    } else {
        wp->rate_x = pshl1d_01_spd_tbl[wp->atck_level];
    }
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (wp->type == 0) {
        wp->in_screen = 1;
        if (pw->chr_dir == 0) {
            wp->rate_x = -wp->rate_x;
            wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(87.0f * pw->scale.x);
        } else {
            wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(87.0f * pw->scale.x);
        }
        wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(64.0f * pw->scale.y);
    } else {
        wp->in_screen = 1;
        wp->be_flag = 2;
        ring_pos_set(wp);
        if (pw->chr_dir == 0) {
            wp->rate_x = -wp->rate_x;
        }
    }
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->hit_flag = 0;
    wp->type0 = 0;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* the downed-opponent shots start apart by their type and fly at its speeds */
static void pshl1d_03_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;

    wp->routine_0++;
    wp->oiuchi_flag = 1;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->type + 4);
    wp->rate_x = pshl1d_03_spd_tbl[(wp->type - 3) * 2];
    wp->rate_gx = 0;
    wp->rate_y = pshl1d_03_spd_tbl[(wp->type - 3) * 2 + 1];
    wp->rate_gy = 0;
    wp->in_screen = 1;
    wp->disp_pos = pw->disp_pos;
    switch (wp->type) {
    case 3:
        posx = 103;
        break;
    case 4:
        posx = 87;
        break;
    case 5:
    default:
        posx = 71;
        break;
    }
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        posx = -posx;
    }
    wp->disp_pos.xx.w.h += posx;
    wp->disp_pos.yy.w.h += (short)(64.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->hit_flag = 0;
    wp->type0 = 0;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* the super combo's shots circle it until each one's wait runs out, then fly; they vanish when it is hit.
   The shot flies until it leaves the screen or falls below the ground. */
static void pshl1d_00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->type == 1 && wp->type0 == 0) {
        if (pw->pl_damage_flag) {
            wp->routine_0++;
            wp->be_flag = 2;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            wp->hit_flag = -2;
            pshl1d_00_die(wp);
            return;
        }
        if (--wp->timer0 <= 0) {
            wp->type0++;
            wp->be_flag = 1;
            wp->rate_x = pshl1d_01_spd_tbl[wp->atck_level];
            wp->rate_gx = 0;
            wp->rate_y = 0;
            wp->rate_gy = 0;
            pw->timer1--;
            if (pw->chr_dir == 0) {
                wp->rate_x = -wp->rate_x;
            }
        } else {
            wp->dir = (wp->dir + 1) & 0x1F;
            ring_pos_set(wp);
        }
        shell_char_move(wp);
        return;
    }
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
            pshl_tbl_set(wp, 0);
        }
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (pw->land_pos > wp->disp_pos.yy.w.h) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
}

/* inlined into pshl1d_00_mov, and kept whole for the shot's routine table */
#pragma auto_inline on
static void pshl1d_00_die(HITW *wp)
{
    static void (*pshl1d_00_die_tbl[2])(HITW *) = { pshl1d_00_die0, pshl1d_00_die1 };

    pshl1d_00_die_tbl[wp->routine_1](wp);
}
#pragma auto_inline reset

/* the shot is gone from its owner's count, or from the opponent's when it was reflected; a burst on a hit
   keeps its place on the opponent */
static void pshl1d_00_die0(HITW *wp)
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
    if (wp->hit_flag != 0 && wp->hit_flag != -2) {
        shell_char_set(wp, buff_ptr, 5);
        wp->rate_x = wp->disp_pos.xx.l - em->disp_pos.xx.l;
        wp->rate_y = wp->disp_pos.yy.l - em->disp_pos.yy.l;
        wp->disp_pos.xx.l = em->disp_pos.xx.l + wp->rate_x;
        wp->disp_pos.yy.l = em->disp_pos.yy.l + wp->rate_y;
        wp->dir = 1;
    } else {
        shell_char_set(wp, buff_ptr, 4);
        wp->dir = 0;
    }
}

/* the burst follows the opponent it hit */
static void pshl1d_00_die1(HITW *wp)
{
    PLW *em = ((PLW *)wp->master_add)->vs_player;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
    if (wp->dir) {
        wp->disp_pos.xx.l = em->disp_pos.xx.l + wp->rate_x;
        wp->disp_pos.yy.l = em->disp_pos.yy.l + wp->rate_y;
    }
}

static void pshl1d_03_die(HITW *wp)
{
    static void (*pshl1d_03_die_tbl[2])(HITW *) = { pshl1d_03_die0, pshl1d_03_die1 };

    pshl1d_03_die_tbl[wp->routine_1](wp);
}

static void pshl1d_03_die0(HITW *wp)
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
    if (wp->hit_flag != 0 && wp->hit_flag != -2) {
        shell_char_set(wp, buff_ptr, wp->type + 10);
        wp->rate_x = wp->disp_pos.xx.l - em->disp_pos.xx.l;
        wp->rate_y = wp->disp_pos.yy.l - em->disp_pos.yy.l;
        wp->disp_pos.xx.l = em->disp_pos.xx.l + wp->rate_x;
        wp->disp_pos.yy.l = em->disp_pos.yy.l + wp->rate_y;
        wp->dir = 1;
    } else {
        shell_char_set(wp, buff_ptr, wp->type + 7);
        wp->dir = 0;
    }
}

static void pshl1d_03_die1(HITW *wp)
{
    PLW *em = ((PLW *)wp->master_add)->vs_player;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
    if (wp->dir) {
        wp->disp_pos.xx.l = em->disp_pos.xx.l + wp->rate_x;
        wp->disp_pos.yy.l = em->disp_pos.yy.l + wp->rate_y;
    }
}

static void pshl1d_00_ers(HITW *wp)
{
    Push_hitck(wp);
}

/* the second super combo's shot: it starts ahead of the owner, farther with the strength, and the owner keeps it
   in work_address until it is gone */
static void pshl1d_02_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short posx;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    pw->work_address = (PLW *)wp;
    wp->damage_new = wp->damage_old = 4;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 6);
    wp->rate_x = 0;
    wp->rate_y = 0;
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->disp_pos = pw->disp_pos;
    switch (wp->atck_level) {
    default:
        posx = 64;
        break;
    case 1:
        posx = 128;
        break;
    case 2:
        posx = 192;
        break;
    }
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h -= posx;
    } else {
        wp->disp_pos.xx.w.h += posx;
    }
    wp->timer0 = 50;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* it stays until it leaves the screen or, past the mark of its animation, its time runs out */
static void pshl1d_02_mov(HITW *wp)
{
    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        if (wp->routine_2 == 0) {
            wp->routine_2++;
            wp->utimer = 11;
            shell_char_move(wp);
        } else if (--wp->utimer == 0) {
            wp->be_flag = 1;
            wp->routine_0 = 1;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
            pshl_tbl_set(wp, 0);
        }
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 1;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->trans.chr01 && --wp->timer0 <= 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 1;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else {
        shell_char_move(wp);
    }
}

static void pshl1d_02_die(HITW *wp)
{
    static void (*pshl1d_02_die_tbl[2])(HITW *) = { pshl1d_02_die0, pshl1d_02_die1 };

    pshl1d_02_die_tbl[wp->routine_1](wp);
}

/* a hit plays out its animation, then it goes */
static void pshl1d_02_die0(HITW *wp)
{
    if (wp->trans.chr01 && --wp->timer0 <= 0) {
        wp->in_screen = 0;
        wp->routine_1++;
    } else {
        shell_char_move(wp);
    }
}

static void pshl1d_02_die1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->in_screen = 0;
    pw->pl_shl_cnt--;
    pw->pl_shl_adrs = 0;
    if ((PLW *)wp == pw->work_address) {
        pw->work_address = 0;
    }
}
