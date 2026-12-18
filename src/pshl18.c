/* Anakaris's shots: the coffin dropped on the opponent (hitsugi, and the one magic's type 3 drops on them), and the
   two thrown ones, sabaki and magic, which fly at a speed by type with their trails until they leave the
   screen, land or the fighter is hit. */
#include "player.h"
#include "work.h"
#include "system.h"
#include "key.h"
#include "camera.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "plsub1.h"
#include "pls18.h"
#include "pshl18.h"

static void pshl18_hitsugi_move(HITW *wp);
static void pshl18_hitsugi_int(HITW *wp);
static void pshl18_hitsugi_mov(HITW *wp);
static void pshl18_hitsugi_die(HITW *wp);
static void pshl18_hitsugi_die0(HITW *wp);
static void pshl18_hitsugi_die1(HITW *wp);
static void pshl18_hitsugi_ers(HITW *wp);
static void pshl18_sabaki_move(HITW *wp);
static void pshl18_sabaki_int(HITW *wp);
static void pshl18_sabaki_mov(HITW *wp);
static void pshl18_sabaki_die(HITW *wp);
static void pshl18_sabaki_die0(HITW *wp);
static void pshl18_sabaki_die1(HITW *wp);
static void pshl18_sabaki_ers(HITW *wp);
static void pshl18_magic_move(HITW *wp);
static void pshl18_magic_int(HITW *wp);
static void pshl18_magic_mov(HITW *wp);
static void pshl18_magic_die(HITW *wp);
static void pshl18_magic_die0(HITW *wp);
static void pshl18_magic_die1(HITW *wp);
static void pshl18_magic_ers(HITW *wp);
static void pshl18_coffin_move(HITW *wp);
static void pshl18_coffin_int(HITW *wp);
static void pshl18_coffin_mov(HITW *wp);
static void pshl18_coffin_die(HITW *wp);
static void pshl18_coffin_die0(HITW *wp);
static void pshl18_coffin_die1(HITW *wp);
static void pshl18_coffin_die2(HITW *wp);
static void pshl18_coffin_ers(HITW *wp);

/* by type: rate_x, rate_y */
static const int pshl18_sabaki_spd_tbl[12] = {
    0x28000, -0x14000, 0x28000, -0x14000, 0x28000, -0x14000,
    0x20000, -0x1C000, 0x28000, -0x14000, 0x30000, -0xC000,
};
static const int pshl18_magic_spd_tbl[8] = {
    0x28000, -0x14000, 0x3C000, -0x13000, 0x3C000, -0x13000, 0x28000, -0x1C000,
};

HITW *pshl18_hitsugi_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl18_set_tbl[1])(HITW *) = { pshl18_hitsugi_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl18_set_tbl[0];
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
        pl_w->pl_shl_cnt++;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl18_hitsugi_move(HITW *wp)
{
    static void (*pshl18_hitsugi_jmp_tbl[4])(HITW *) = {
        pshl18_hitsugi_int,
        pshl18_hitsugi_mov,
        pshl18_hitsugi_die,
        pshl18_hitsugi_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl18_hitsugi_jmp_tbl[wp->routine_0](wp);
    }
}

/* high above a place ahead of the fighter by type, further for a kick */
static void pshl18_hitsugi_int(HITW *wp)
{
    short sp1_pos_tbl[15] = { 96, 128, 160, 192, 224, 256, 288, 160, 256, 112, 192, 96, 256, 144, 224 };
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;
    short posx;

    wp->routine_0++;
    wp->shell_no_death = 1;
    wp->hit_flag = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (wp->atck_level != 3) {
        shell_char_set(wp, buff_ptr, 0);
    } else {
        shell_char_set(wp, buff_ptr, 1);
    }
    wp->rate_x = 0;
    wp->rate_gx = 0;
    wp->rate_y = -0x80000;
    wp->rate_gy = -0x8000;
    posx = sp1_pos_tbl[wp->type];
    if (pw->atck_kind) {
        posx += 24;
    }
    if (pw->chr_dir == 0) {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - posx;
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + posx;
    }
    wp->disp_pos.yy.w.h = pw->land_pos + 224;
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

/* The fall, until it leaves the screen, hits (the EX one clearing the opponent's count of hits in the air) or
   lands, shaking the screen. */
static void pshl18_hitsugi_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 3;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->hit_flag) {
        if (wp->atck_level == 3) {
            em->tobi_dm_cnt = 0;
        }
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (pw->land_pos >= wp->disp_pos.yy.w.h) {
        cam_shake_set(0);
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        wp->disp_pos.yy.w.h = pw->land_pos;
        return;
    }
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_y += wp->rate_gy;
}

static void pshl18_hitsugi_die(HITW *wp)
{
    static void (*pshl18_hitsugi_die_tbl[2])(HITW *) = { pshl18_hitsugi_die0, pshl18_hitsugi_die1 };

    pshl18_hitsugi_die_tbl[wp->routine_1](wp);
}

/* its landing animation, then it rises off the screen */
static void pshl18_hitsugi_die0(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_1++;
        wp->rate_y = 0x80000;
    }
    shell_char_move(wp);
}

static void pshl18_hitsugi_die1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->disp_pos.yy.l += wp->rate_y;
    if (pw->land_pos + 216 < wp->disp_pos.yy.w.h) {
        wp->routine_0++;
    }
}

static void pshl18_hitsugi_ers(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    pw->pl_shl_cnt--;
    Push_hitck(wp);
}

HITW *pshl18_sabaki_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl18_set_tbl[1])(HITW *) = { pshl18_sabaki_move };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl18_set_tbl[0];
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
        pl_w->pl_shl_cnt++;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl18_sabaki_move(HITW *wp)
{
    static void (*pshl18_sabaki_jmp_tbl[4])(HITW *) = {
        pshl18_sabaki_int,
        pshl18_sabaki_mov,
        pshl18_sabaki_die,
        pshl18_sabaki_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl18_sabaki_jmp_tbl[wp->routine_0](wp);
    }
}

/* 96 ahead of the fighter and 72 up, at its scale, with four trails 7 frames apart */
static void pshl18_sabaki_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->shell_no_death = 0;
    wp->hit_flag = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 1;
    wp->uri_ref_ok = 1;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->type + 2);
    wp->rate_x = pshl18_sabaki_spd_tbl[wp->type * 2];
    wp->rate_y = pshl18_sabaki_spd_tbl[wp->type * 2 + 1];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(96.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(96.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(72.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 96;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->timer0 = 0;
    pls18_set((PLW *)wp, 2);
    wp->timer0 = 7;
    pls18_set((PLW *)wp, 2);
    wp->timer0 = 14;
    pls18_set((PLW *)wp, 2);
    wp->timer0 = 21;
    pls18_set((PLW *)wp, 2);
}

/* It cannot hit while the opponent's pl_sd_flag is set; it ends off the screen, when the fighter is hit (but
   for the EX one or once sent back) or 32 above the floor. */
static void pshl18_sabaki_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (em->pl_sd_flag) {
        wp->no_hit_flag = 1;
    } else {
        wp->no_hit_flag = 0;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (wp->atck_level != 3 && pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else if (pw->land_pos >= wp->disp_pos.yy.w.h - 32) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    shell_char_move(wp);
}

static void pshl18_sabaki_die(HITW *wp)
{
    static void (*pshl18_sabaki_die_tbl[2])(HITW *) = { pshl18_sabaki_die0, pshl18_sabaki_die1 };

    pshl18_sabaki_die_tbl[wp->routine_1](wp);
}

static void pshl18_sabaki_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_1++;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 8);
}

/* its burst, then no longer out */
static void pshl18_sabaki_die1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        if (wp->reflect_flag) {
            em->pl_shl_cnt--;
            if (em->pl_shl_adrs == wp) {
                em->pl_shl_adrs = 0;
            }
        } else {
            pw->pl_shl_cnt--;
            pw->pl_shl_adrs = 0;
        }
    }
    shell_char_move(wp);
}

static void pshl18_sabaki_ers(HITW *wp)
{
    Push_hitck(wp);
}

/* Types 0 to 2 are thrown; type 3 is a coffin dropped on the opponent. All are EX. */
HITW *pshl18_magic_set(PLW *pl_w, unsigned char type)
{
    static void (*pshl18_set_tbl[4])(HITW *) = {
        pshl18_magic_move,
        pshl18_magic_move,
        pshl18_magic_move,
        pshl18_coffin_move,
    };
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0)) != 0) {
        wp->jmp_addr = pshl18_set_tbl[type];
        wp->master_add = (HITW *)pl_w;
        wp->pl_no = pl_w->pl_no;
        wp->pl_type = pl_w->pl_type;
        wp->square_flag = 0;
        wp->type = type;
        wp->atck_level = 3;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->be_flag = 1;
        wp->obj_prio = 2;
        pl_w->pl_shl_cnt++;
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl18_magic_move(HITW *wp)
{
    static void (*pshl18_magic_jmp_tbl[4])(HITW *) = {
        pshl18_magic_int,
        pshl18_magic_mov,
        pshl18_magic_die,
        pshl18_magic_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl18_magic_jmp_tbl[wp->routine_0](wp);
    }
}

/* 96 ahead of the fighter and 96 up, at its scale, with four trails a frame apart */
static void pshl18_magic_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_0++;
    wp->shell_no_death = 0;
    wp->hit_flag = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), wp->type + 18);
    wp->rate_x = pshl18_magic_spd_tbl[wp->type * 2];
    wp->rate_y = pshl18_magic_spd_tbl[wp->type * 2 + 1];
    if (pw->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h - (short)(96.0f * pw->scale.x);
    } else {
        wp->disp_pos.xx.w.h = pw->disp_pos.xx.w.h + (short)(96.0f * pw->scale.x);
    }
    wp->disp_pos.yy.w.h = pw->disp_pos.yy.w.h + (short)(96.0f * pw->scale.y);
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 96;
    wp->src_mode = 4;
    wp->dst_mode = 5;
    wp->timer0 = 0;
    pls18_set((PLW *)wp, 7);
    wp->timer0 = 1;
    pls18_set((PLW *)wp, 7);
    wp->timer0 = 2;
    pls18_set((PLW *)wp, 7);
    wp->timer0 = 3;
    pls18_set((PLW *)wp, 7);
}

/* it ends off the screen, when the fighter is hit (but once sent back) or 32 above the floor */
static void pshl18_magic_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    if (wp->atck_level != 3 && pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    if (pw->land_pos >= wp->disp_pos.yy.w.h - 32) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    wp->disp_pos.xx.l += wp->rate_x;
    wp->disp_pos.yy.l += wp->rate_y;
    shell_char_move(wp);
}

static void pshl18_magic_die(HITW *wp)
{
    static void (*pshl18_magic_die_tbl[2])(HITW *) = { pshl18_magic_die0, pshl18_magic_die1 };

    pshl18_magic_die_tbl[wp->routine_1](wp);
}

static void pshl18_magic_die0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->routine_1++;
    shell_char_set(wp, TBL_BIN_TOP(pw->table_bin, 2), 8);
}

/* its burst, then no longer out */
static void pshl18_magic_die1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;

    if (wp->trans.seq_type < 0) {
        wp->routine_0++;
        if (wp->reflect_flag) {
            em->pl_shl_cnt--;
            if (em->pl_shl_adrs == wp) {
                em->pl_shl_adrs = 0;
            }
        } else {
            pw->pl_shl_cnt--;
            pw->pl_shl_adrs = 0;
        }
    }
    shell_char_move(wp);
}

static void pshl18_magic_ers(HITW *wp)
{
    Push_hitck(wp);
}

static void pshl18_coffin_move(HITW *wp)
{
    static void (*pshl18_coffin_jmp_tbl[4])(HITW *) = {
        pshl18_coffin_int,
        pshl18_coffin_mov,
        pshl18_coffin_die,
        pshl18_coffin_ers,
    };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl18_coffin_jmp_tbl[wp->routine_0](wp);
    }
}

/* High above the opponent, facing the fighter. Its picture is 21 but for 1 in 32 times each of three others;
   the player picks one by the button held, and loca_flag keeps it 21. */
static void pshl18_coffin_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    PLW *em = pw->vs_player;
    unsigned int *buff_ptr;
    short sw;

    wp->routine_0++;
    wp->shell_no_death = 1;
    wp->hit_flag = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    switch (Rnd() & 0x1F) {
    default:
        shell_char_set(wp, buff_ptr, 21);
        break;
    case 0:
        shell_char_set(wp, buff_ptr, 51);
        break;
    case 15:
        shell_char_set(wp, buff_ptr, 28);
        break;
    case 31:
        shell_char_set(wp, buff_ptr, 52);
        break;
    }
    if (pw->pl_enemy_flag == 0) {
        sw = pw->sys_sw_buff->new & KEY_BUTTON;
        if (sw & (KEY_LP | KEY_LK)) {
            shell_char_set(wp, buff_ptr, 51);
        } else if (sw & (KEY_MP | KEY_MK)) {
            shell_char_set(wp, buff_ptr, 28);
        } else if (sw & (KEY_HP | KEY_HK)) {
            shell_char_set(wp, buff_ptr, 52);
        }
    }
    if (Sys->loca_flag) {
        shell_char_set(wp, buff_ptr, 21);
    }
    wp->rate_x = 0;
    wp->rate_gx = 0;
    wp->rate_y = -0x80000;
    wp->rate_gy = -0x8000;
    wp->disp_pos = em->disp_pos;
    wp->disp_pos.yy.w.h = pw->land_pos + 256;
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->chr_dir = pw->chr_dir ^ 1;
    wp->in_screen = 1;
    wp->range_u = wp->range_d = 16;
    wp->range_l = wp->range_r = 16;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

/* The fall, until it leaves the screen or the fighter is hit; on the floor it shakes the screen and stays a
   frame (routine_1) before ending. */
static void pshl18_coffin_mov(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (wp->routine_1) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
        return;
    }
    if (screen_in_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    if (wp->atck_level != 3 && pw->pl_damage_flag && pw->damage_type != -1 && wp->reflect_flag == 0) {
        wp->in_screen = 0;
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    wp->disp_pos.yy.l += wp->rate_y;
    wp->rate_y += wp->rate_gy;
    if (pw->land_pos >= wp->disp_pos.yy.w.h) {
        cam_shake_set(0);
        wp->routine_1++;
        wp->disp_pos.yy.w.h = pw->land_pos;
        shell_char_move(wp);
    }
}

static void pshl18_coffin_die(HITW *wp)
{
    static void (*pshl18_coffin_die_tbl[3])(HITW *) = {
        pshl18_coffin_die0,
        pshl18_coffin_die1,
        pshl18_coffin_die2,
    };

    pshl18_coffin_die_tbl[wp->routine_1](wp);
}

/* its landing animation, then it rises off the screen, or stays if the opponent was beaten */
static void pshl18_coffin_die0(HITW *wp)
{
    PLW *em = ((PLW *)wp->master_add)->vs_player;

    if (wp->trans.seq_type < 0) {
        wp->routine_1++;
        wp->rate_y = 0x80000;
        if (em->damage_new < 0) {
            wp->routine_1 = 2;
        }
    }
    shell_char_move(wp);
}

static void pshl18_coffin_die1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    wp->disp_pos.yy.l += wp->rate_y;
    if (pw->land_pos + 216 < wp->disp_pos.yy.w.h) {
        wp->routine_0++;
    }
    shell_char_move(wp);
}

static void pshl18_coffin_die2(HITW *wp)
{
    shell_char_move(wp);
}

static void pshl18_coffin_ers(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    pw->pl_shl_cnt--;
    Push_hitck(wp);
}
