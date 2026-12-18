/* Demitri's shots: pshl16_set's flies straight on, type 1 a shorter one than type 0; pshl16_db_set's eight pieces
   hang about the fighter, each for its own time, then fly off and fall. */
#include "player.h"
#include "work.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pshl16.h"

static void pshl16_db_move(HITW *wp);
static void pshl16_db_int(HITW *wp);
static void pshl16_db_mov(HITW *wp);
static void pshl16_db_mov0(HITW *wp);
static void pshl16_db_mov1(HITW *wp);
static void pshl16_db_mov2(HITW *wp);
static void pshl16_db_mov3(HITW *wp);
static void pshl16_db_die(HITW *wp);
static void pshl16_db_ers(HITW *wp);
static void pshl16_00_move(HITW *wp);
static void pshl16_00_int(HITW *wp);
static void pshl16_00_mov(HITW *wp);
static void pshl16_00_die(HITW *wp);
static void pshl16_00_die0(HITW *wp);
static void pshl16_00_die1(HITW *wp);
static void pshl16_00_ers(HITW *wp);

/* by piece: its place about the fighter (x, y), its rise, its animation's wait and its time before it flies */
static const short pshl16_db_pos_tbl[16] = {
    -64, 87, -23, 75, -5, 50, -45, 38, 28, 91, 11, 70, 8, 51, 31, 46,
};
static const int pshl16_db_spd_tbl[8] = { 0, -0x8000, -0x10000, -0x18000, 0, -0x8000, -0x10000, -0x18000 };
static const char pshl16_db_wait_tbl[8] = { 1, 5, 9, 13, 1, 5, 9, 13 };
static const char pshl16_db_timer_tbl[8] = { 31, 13, 29, 21, 25, 33, 17, 37 };

/* by strength: the speed of types 0 and 1 */
static const int pshl16_00_spd_tbl[4] = { 0x40000, 0x50000, 0x60000, 0x70000 };
static const int pshl16_01_spd_tbl[4] = { 0x40000, 0x50000, 0x60000, 0x70000 };

/* Pieces 0 to 3 are drawn behind the fighter, 4 to 7 in front. */
HITW *pshl16_db_set(PLW *pl_w, unsigned char type)
{
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl16_db_move;
        wp->master_add = (HITW *)pl_w;
        wp->pl_no = pl_w->pl_no;
        wp->pl_type = pl_w->pl_type;
        wp->square_flag = 0;
        wp->type = type;
        wp->atck_level = pl_w->atck_level;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->be_flag = 2;
        wp->no_hit_flag = 1;
        wp->obj_prio = pl_w->obj_prio;
        if (type > 3) {
            wp->prio_level = pl_w->prio_level + 1;
        } else {
            wp->prio_level = pl_w->prio_level - 1;
        }
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl16_db_move(HITW *wp)
{
    static void (*pshl16_db_jmp_tbl[4])(HITW *) = { pshl16_db_int, pshl16_db_mov, pshl16_db_die, pshl16_db_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl16_db_jmp_tbl[wp->routine_0](wp);
    }
}

static void pshl16_db_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short pos_x;
    short pos_y;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->damage_max = wp->damage_new = wp->damage_old = 3;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    wp->shell_no_death = 1;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 0);
    wp->rate_x = 0x10000;
    wp->rate_y = pshl16_db_spd_tbl[wp->type];
    wp->rate_gx = 0x6000;
    wp->rate_gy = 0x1000;
    pos_x = pshl16_db_pos_tbl[wp->type * 2];
    pos_y = pshl16_db_pos_tbl[wp->type * 2 + 1];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        pos_x = -pos_x;
    }
    wp->trans.chr_cnt = pshl16_db_wait_tbl[wp->type];
    wp->timer0 = pshl16_db_timer_tbl[wp->type];
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(pos_x * pw->scale.x);
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(pos_y * pw->scale.y);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl16_db_mov(HITW *wp)
{
    static void (*pshl16_db_mov_jmp_tbl[4])(HITW *) = { pshl16_db_mov0, pshl16_db_mov1, pshl16_db_mov2,
                                                        pshl16_db_mov3 };

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    pshl16_db_mov_jmp_tbl[wp->routine_3](wp);
}

/* hangs at its place by the fighter until timer0 runs out; then it can hit */
static void pshl16_db_mov0(HITW *wp)
{
    short pos_x;
    short pos_y;
    PLW *pw = (PLW *)wp->master_add;

    if (--wp->timer0 <= 0) {
        wp->routine_3++;
        wp->be_flag = 1;
        wp->no_hit_flag = 0;
        wp->prio_level = pw->prio_level - 1;
    }
    pos_x = pshl16_db_pos_tbl[wp->type * 2];
    pos_y = pshl16_db_pos_tbl[wp->type * 2 + 1];
    if (wp->chr_dir == 0) {
        pos_x = -pos_x;
    }
    wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(pos_x * pw->scale.x);
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(pos_y * pw->scale.y);
    shell_char_move(wp);
}

/* Flying. A hit on the opponent (hit_flag > 0) gives it a few more hits with a new animation; any other ends it. */
static void pshl16_db_mov1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    if (wp->hit_flag) {
        if (wp->hit_flag < 0) {
            wp->routine_3 = 3;
            wp->be_flag = 2;
            wp->no_hit_flag = 1;
        } else {
            wp->routine_3 = 2;
            wp->be_flag = 1;
            wp->no_hit_flag = 0;
            wp->hit_flag = 0;
            wp->utimer = 4;
            wp->timer0 = 3;
            pshl_tbl_set(wp, 0);
            buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
            shell_char_set(wp, buff_ptr, (char)(Rnd() % 6 + 1));
        }
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_x += wp->rate_gx;
    wp->rate_y += wp->rate_gy;
}

/* Striking: utimer frames between hits, timer0 hits in all, until its animation ends. */
static void pshl16_db_mov2(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->utimer) {
        if (--wp->utimer <= 0) {
            wp->be_flag = 1;
            wp->no_hit_flag = 0;
            wp->hit_flag = 0;
            pshl_tbl_set(wp, 0);
        }
    } else if (wp->hit_flag) {
        if (--wp->timer0 <= 0) {
            wp->be_flag = 2;
            wp->no_hit_flag = 1;
        } else {
            wp->utimer = 11;
        }
    }
    shell_char_move(wp);
}

/* no longer hitting: it flies off the screen */
static void pshl16_db_mov3(HITW *wp)
{
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_x += wp->rate_gx;
    wp->rate_y += wp->rate_gy;
}

static void pshl16_db_die(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    pw->pl_shl_cnt--;
    pw->pl_shl_adrs = 0;
}

static void pshl16_db_ers(HITW *wp)
{
    Push_hitck(wp);
}

HITW *pshl16_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl16_set_tbl[2])(HITW *) = { pshl16_00_move, pshl16_00_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl16_set_tbl[type];
        wp->master_add = (HITW *)pl_w;
        wp->pl_no = pl_w->pl_no;
        wp->pl_type = pl_w->pl_type;
        wp->square_flag = pl_w->square_flag;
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

static void pshl16_00_move(HITW *wp)
{
    static void (*pshl16_00_jmp_tbl[4])(HITW *) = { pshl16_00_int, pshl16_00_mov, pshl16_00_die, pshl16_00_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl16_00_jmp_tbl[wp->routine_0](wp);
    }
}

/* Strength 3 is the super combo's: two hits, through the others' shots. */
static void pshl16_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    short x_buff;
    short y_buff;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    if (wp->atck_level == 3) {
        wp->ros_ref_ok = 0;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
        wp->damage_new = wp->damage_old = 2;
    } else {
        wp->ros_ref_ok = 1;
        wp->uri_ref_ok = 1;
        wp->ana_ref_ok = 1;
        wp->damage_new = wp->damage_old = 0;
    }
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->atck_level + 8);
    if (wp->type == 0) {
        wp->rate_x = pshl16_00_spd_tbl[wp->atck_level];
        x_buff = 60;
        y_buff = 69;
    } else {
        wp->rate_x = pshl16_01_spd_tbl[wp->atck_level];
        x_buff = 33;
        y_buff = 70;
    }
    wp->rate_gx = 0;
    wp->rate_y = 0;
    wp->rate_gy = 0;
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(x_buff * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(x_buff * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(y_buff * pw->scale.y);
    wp->draw_type = pw->draw_type;
    wp->argb = pw->argb;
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
}

/* With routine_1 set it waits eleven frames and then starts over as a new shot. A hit to the fighter ends any
   but the super combo's, unless it was reflected. */
static void pshl16_00_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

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
    if (wp->atck_level != 3 && pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->in_screen = 0;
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

static void pshl16_00_die(HITW *wp)
{
    static void (*pshl16_00_die_tbl[2])(HITW *) = { pshl16_00_die0, pshl16_00_die1 };

    pshl16_00_die_tbl[wp->routine_1](wp);
}

static void pshl16_00_die0(HITW *wp)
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
    if (wp->atck_level != 3) {
        shell_char_set(wp, buff_ptr, wp->atck_level + 12);
    } else {
        shell_char_set(wp, buff_ptr, 15);
    }
}

static void pshl16_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl16_00_ers(HITW *wp)
{
    Push_hitck(wp);
}
