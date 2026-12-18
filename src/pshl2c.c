/* Yun's shots: type 0 the kick super's, thrown ahead to fall and kick off the floor; 1 the level 3 dive's throw,
   kept beyond the opponent he holds; 2 the stamping palm's, kept on him through the move. */
#include "player.h"
#include "work.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "pshl2c.h"

static void pshl2c_move(HITW *wp);
static void pshl2c_00_move(HITW *wp);
static void pshl2c_00_int(HITW *wp);
static void pshl2c_00_mov(HITW *wp);
static void pshl2c_000(HITW *wp);
static void pshl2c_001(HITW *wp);
static void pshl2c_002(HITW *wp);
static void pshl2c_003(HITW *wp);
static void pshl2c_004(HITW *wp);
static void pshl2c_005(HITW *wp);
static void pshl2c_00_die(HITW *wp);
static void pshl2c_00_die0(HITW *wp);
static void pshl2c_00_die1(HITW *wp);
static void pshl2c_01_move(HITW *wp);
static void pshl2c_01_int(HITW *wp);
static void pshl2c_01_mov(HITW *wp);
static void pshl2c_100(HITW *wp);
static void pshl2c_101(HITW *wp);
static void pshl2c_102(HITW *wp);
static void pshl2c_01_die(HITW *wp);
static void pshl2c_01_die0(HITW *wp);
static void pshl2c_01_die1(HITW *wp);
static void pshl2c_02_move(HITW *wp);
static void pshl2c_02_int(HITW *wp);
static void pshl2c_02_mov(HITW *wp);
static void pshl2c_200(HITW *wp);
static void pshl2c_201(HITW *wp);
static void pshl2c_02_die(HITW *wp);
static void pshl2c_ers(HITW *wp);
static void pshl2c_char_set(HITW *wp, int no);
static void pshl2c_char_set2(HITW *wp);
static void pshl2c_se_set(HITW *wp);

HITW *pshl2c_set(PLW *pw, unsigned char type)
{
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        wp->jmp_addr = pshl2c_move;
        wp->master_add = (HITW *)pw;
        wp->pl_type = pw->pl_type;
        wp->pl_no = pw->pl_id;
        wp->square_flag = 0;
        wp->type = type;
        wp->atck_level = pw->atck_level;
        wp->atari_flag = pw->atari_flag;
        wp->oricom_flag = pw->oricom_flag;
        wp->be_flag = 1;
        wp->obj_prio = pw->obj_prio;
        pw->pl_shl_cnt++;
    }
    pw->pl_shl_adrs = wp;
    return wp;
}

static void pshl2c_move(HITW *wp)
{
    static void (*pshl2c_jmp_tbl[3])(HITW *) = { pshl2c_00_move, pshl2c_01_move, pshl2c_02_move };

    pshl2c_jmp_tbl[wp->type](wp);
}

static void pshl2c_00_move(HITW *wp)
{
    static void (*pshl2c_00_jmp_tbl[4])(HITW *) = { pshl2c_00_int, pshl2c_00_mov, pshl2c_00_die, pshl2c_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2c_00_jmp_tbl[wp->routine_0](wp);
    }
}

/* ahead of him by his strength and 208 up, thrown back and down */
static void pshl2c_00_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    int calc_pos;

    wp->routine_0++;
    wp->routine_3 = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    wp->shell_no_death = 1;
    wp->damage_new = 0;
    wp->damage_old = wp->damage_new;
    wp->hit_flag = 0;
    pshl_tbl_set(wp, 0);
    switch (pw->atck_level) {
    case 0:
        calc_pos = 160;
        break;
    case 1:
        calc_pos = 128;
        break;
    case 2:
        calc_pos = 96;
        break;
    }
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(calc_pos * pw->scale.x);
        wp->rate_x = -0x80000;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(calc_pos * pw->scale.x);
        wp->rate_x = 0x80000;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(208.0f + pw->scale.y);
    wp->rate_y = -0x90000;
    wp->rate_gy = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 0);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale.x = wp->scale.y = wp->scale.z = 1.0f;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = -1;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 64;
    wp->hit_flag = 0;
    wp->timer1 = 0;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* on screen while he is */
static void pshl2c_00_mov(HITW *wp)
{
    static void (*pshl2c_00_jmp_tbl[6])(HITW *) = {
        pshl2c_000, pshl2c_001, pshl2c_002, pshl2c_003, pshl2c_004, pshl2c_005,
    };

    wp->in_screen = wp->master_add->in_screen;
    pshl2c_00_jmp_tbl[wp->routine_3](wp);
}

/* Falling to his floor, then kicking off it, or on to the opponent while he is still in the move once it has hit.
   Thrown up and back if he is hit. */
static void pshl2c_000(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    shell_char_move(wp);
    if (wp->hit_flag == 0) {
        wp->disp_pos.xx.l += wp->rate_x;
    }
    wp->disp_pos.yy.l += wp->rate_y;
    if (pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->routine_3 = 4;
        wp->rate_x = 0x60000;
        wp->rate_y = 0x80000;
        wp->rate_gy = -0x6000;
        if (wp->chr_dir) {
            wp->rate_x = -wp->rate_x;
        }
        pshl2c_char_set(wp, 3);
        return;
    }
    if (pw->land_pos > wp->disp_pos.yy.w.h) {
        wp->disp_pos.yy.w.h = pw->land_pos;
        wp->disp_pos.yy.w.l = 0;
        if (wp->hit_flag == 1 && pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 8) {
            wp->routine_3 = 3;
            wp->no_hit_flag = 0;
            wp->hit_flag = 0;
            wp->be_flag = 1;
            pshl2c_char_set(wp, wp->atck_level + 8);
        } else {
            wp->routine_3++;
            pshl2c_char_set(wp, 2);
        }
    }
}

/* kicking off the floor, back the way it came */
static void pshl2c_001(HITW *wp)
{
    shell_char_move(wp);
    if (wp->trans.chr01) {
        wp->routine_3++;
        wp->rate_x = -wp->rate_x;
        wp->rate_y = -wp->rate_y;
        wp->timer0 = 30;
    }
}

/* gone after 30 frames */
static void pshl2c_002(HITW *wp)
{
    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    if (--wp->timer0 == 0) {
        wp->routine_0++;
        wp->routine_3 = 0;
        wp->in_screen = 0;
    }
}

/* Kicking on the opponent at half its speed, with a sound every second hit, then off up. */
static void pshl2c_003(HITW *wp)
{
    shell_char_move(wp);
    if (wp->trans.chr00) {
        wp->be_flag = 1;
        wp->no_hit_flag = 0;
        wp->disp_pos.xx.l += wp->rate_x / 2;
        if (wp->hit_flag) {
            wp->hit_flag = 0;
            if (wp->timer1 == 0) {
                CpSnd_wk_vo_Req((WORK *)wp, 41);
            }
            wp->timer1 ^= 1;
        }
    }
    if (wp->trans.chr01 == 2) {
        wp->trans.chr01 = 0;
        if (wp->hit_flag != 1) {
            wp->routine_3 = 1;
            pshl2c_char_set(wp, 2);
        }
    }
    if (wp->trans.chr01) {
        wp->routine_3 = 2;
        wp->rate_y = -wp->rate_y;
        wp->timer0 = 30;
        if (screen_lr_ck((WORK *)wp)) {
            CpSnd_wk_vo_Req((WORK *)wp, 22);
        }
    }
}

/* thrown up, falling to his floor */
static void pshl2c_004(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_y += wp->rate_gy;
    if (pw->land_pos > wp->disp_pos.yy.w.h) {
        wp->routine_3++;
        wp->no_hit_flag = 0;
        wp->disp_pos.yy.w.h = pw->land_pos;
        wp->disp_pos.yy.w.l = 0;
        pshl2c_char_set(wp, 4);
    }
}

static void pshl2c_005(HITW *wp)
{
    shell_char_move(wp);
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_3 = 0;
        wp->in_screen = 0;
    }
}

static void pshl2c_00_die(HITW *wp)
{
    static void (*pshl2c_00_die_tbl[2])(HITW *) = { pshl2c_00_die0, pshl2c_00_die1 };

    pshl2c_00_die_tbl[wp->routine_1](wp);
}

/* no longer out */
static void pshl2c_00_die0(HITW *wp)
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
        if (pw->pl_shl_adrs == wp) {
            pw->pl_shl_adrs = 0;
        }
    }
}

static void pshl2c_00_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl2c_01_move(HITW *wp)
{
    static void (*pshl2c_01_jmp_tbl[4])(HITW *) = { pshl2c_01_int, pshl2c_01_mov, pshl2c_01_die, pshl2c_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2c_01_jmp_tbl[wp->routine_0](wp);
    }
}

/* 256 behind him and 208 up, falling forward */
static void pshl2c_01_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->routine_3 = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    wp->shell_no_death = 1;
    wp->damage_new = 0;
    wp->damage_old = wp->damage_new;
    wp->hit_flag = 0;
    pshl_tbl_set(wp, 0);
    wp->dir = 0;
    wp->timer1 = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 5);
    pshl2c_se_set(wp);
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(256.0f * pw->scale.x);
        wp->rate_x = 0x40000;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(256.0f * pw->scale.x);
        wp->rate_x = -0x40000;
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(208.0f + pw->scale.y);
    wp->rate_y = -0x80000;
    wp->rate_gy = 0;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale.x = wp->scale.y = wp->scale.z = 1.0f;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = 1;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 64;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* on screen while he is */
static void pshl2c_01_mov(HITW *wp)
{
    static void (*pshl2c_01_jmp_tbl[3])(HITW *) = { pshl2c_100, pshl2c_101, pshl2c_102 };

    wp->in_screen = wp->master_add->in_screen;
    pshl2c_01_jmp_tbl[wp->routine_3](wp);
}

/* falling to his floor */
static void pshl2c_100(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    shell_char_move(wp);
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    if (pw->land_pos > wp->disp_pos.yy.w.h) {
        wp->routine_3++;
        wp->no_hit_flag = 0;
        wp->disp_pos.yy.w.h = pw->land_pos;
        wp->disp_pos.yy.w.l = 0;
        pshl2c_char_set2(wp);
    }
}

/* Beyond the opponent he holds while his frames name a picture; off up when they stop. */
static void pshl2c_101(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pw->trans.chr00 == 0) {
        wp->routine_3++;
        wp->timer0 = 30;
        wp->rate_x = 0x40000;
        wp->rate_y = 0x80000;
        wp->rate_gy = 0;
        if (wp->chr_dir) {
            wp->rate_x = -wp->rate_x;
        }
        pshl2c_char_set(wp, 80);
        if (screen_lr_ck((WORK *)wp)) {
            CpSnd_wk_vo_Req((WORK *)wp, 21);
        }
        return;
    }
    pshl2c_char_set2(wp);
    if (wp->code_ptr->atck_hit == 0) {
        wp->no_hit_flag = 0;
        wp->be_flag = 1;
    }
    pshl2c_se_set(wp);
}

/* gone after 30 frames */
static void pshl2c_102(HITW *wp)
{
    shell_char_move(wp);
    pshl2c_se_set(wp);
    if (wp->trans.chr01 == 0) {
        wp->disp_pos.xx.l += wp->rate_x;
        wp->disp_pos.yy.l += wp->rate_y;
    }
    if (--wp->timer0 == 0) {
        wp->routine_0++;
        wp->routine_3 = 0;
        wp->in_screen = 0;
    }
}

static void pshl2c_01_die(HITW *wp)
{
    static void (*pshl2c_00_die_tbl[2])(HITW *) = { pshl2c_01_die0, pshl2c_01_die1 };

    pshl2c_00_die_tbl[wp->routine_1](wp);
}

/* no longer out */
static void pshl2c_01_die0(HITW *wp)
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
        if (pw->pl_shl_adrs == wp) {
            pw->pl_shl_adrs = 0;
        }
    }
}

static void pshl2c_01_die1(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        wp->routine_1 = 0;
    }
    shell_char_move(wp);
}

static void pshl2c_02_move(HITW *wp)
{
    static void (*pshl2c_02_jmp_tbl[4])(HITW *) = { pshl2c_02_int, pshl2c_02_mov, pshl2c_02_die, pshl2c_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl2c_02_jmp_tbl[wp->routine_0](wp);
    }
}

/* at his place, and on at once */
static void pshl2c_02_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    wp->hit_flag = 0;
    wp->damage_new = 0;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, 0);
    wp->be_flag = 2;
    wp->dir = 0;
    wp->timer1 = 0;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 11);
    wp->disp_pos = pw->disp_pos;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale.x = wp->scale.y = wp->scale.z = 1.0f;
    wp->obj_prio = pw->obj_prio;
    wp->prio_level = 1;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 64;
    wp->src_mode = 4;
    wp->dst_mode = 1;
    pshl2c_02_mov(wp);
}

#pragma auto_inline on
static void pshl2c_02_mov(HITW *wp)
{
    static void (*pshl2c_02_jmp_tbl[4])(HITW *) = { pshl2c_200, pshl2c_201, pshl2c_201, pshl2c_201 };

    pshl2c_02_jmp_tbl[wp->routine_3](wp);
}
#pragma auto_inline reset

/* On him while he is in the palm (his move 7) and its frames mark it, their mark its be_flag. */
static void pshl2c_200(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (!(pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 7)) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->be_flag = 2;
        return;
    }
    if (pw->trans.chr01 == 0) {
        wp->routine_0++;
        wp->in_screen = 0;
        wp->be_flag = 2;
        return;
    }
    wp->be_flag = pw->trans.chr01;
    wp->disp_pos = pw->disp_pos;
}

static void pshl2c_201(HITW *wp)
{
    wp->in_screen = 0;
    wp->routine_0 = 2;
    wp->be_flag = 2;
}

/* its hit: no longer out */
static void pshl2c_02_die(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->in_screen = 0;
    pw->pl_shl_cnt--;
    if (pw->pl_shl_adrs == wp) {
        pw->pl_shl_adrs = 0;
    }
}

static void pshl2c_ers(HITW *wp)
{
    Push_hitck(wp);
}

/* a picture from his shots' table */
static inline void pshl2c_char_set(HITW *wp, int no)
{
    PLW *pw = (PLW *)wp->master_add;

    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), no);
}

/* The throw's: as far beyond the opponent he holds as he is before it, in the picture his frame names. */
static inline void pshl2c_char_set2(HITW *wp)
{
    unsigned int *buff_ptr;
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    short x;

    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (pw->trans.chr00 != 0) {
        if (wp->dir != pw->trans.chr00) {
            shell_char_set(wp, buff_ptr, pw->trans.chr00);
            wp->dir = pw->trans.chr00;
        }
    } else {
        wp->dir = 0;
    }
    x = pw->disp_pos.xx.w.h - em->disp_pos.xx.w.h;
    wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h - x;
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h;
}

/* The throw's sounds, as its frames name them (1 to 8), each once; timer1 holds the last. */
static inline void pshl2c_se_set(HITW *wp)
{
    static unsigned char pshl2c_se_tbl[8] = { 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x3F, 0x54 };
    PLW *em = ((PLW *)wp->master_add)->vs_player;
    short no = wp->code_ptr->free1f;

    if (no > 8) {
        return;
    }
    if (no) {
        if (wp->timer1 != no) {
            wp->timer1 = no;
            no--;
            CpSnd_cm_vo_Req(em, pshl2c_se_tbl[no]);
        }
    } else {
        wp->timer1 = 0;
    }
}
