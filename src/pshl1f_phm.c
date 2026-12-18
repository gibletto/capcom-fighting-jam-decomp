/* Felicia's phantoms: the four figures its super sends at the opponent. Each type waits off-screen for the super's
   opener to hit, then comes on, strikes from beside the opponent and goes, on the super's cues (PL1F_WORK). */
#include "player.h"
#include "plsub1.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "scroll.h"
#include "pl1f.h"
#include "pshl1f_phm.h"

static void pshl1f_phm_move(HITW *wp);
static void pshl1f_phm_int(HITW *wp);
static void pshl1f_phm_mov(HITW *wp);
static void phm_type00(HITW *wp);
static void phm_type00_0(HITW *wp);
static void phm_type00_1(HITW *wp);
static void phm_type_2(HITW *wp);
static void phm_type_3(HITW *wp);
static void phm_type_4(HITW *wp);
static void phm_type00_5(HITW *wp);
static void phm_type00_6(HITW *wp);
static void phm_type00_7(HITW *wp);
static void phm_type00_8(HITW *wp);
static void phm_type00_9(HITW *wp);
static void phm_type00_a(HITW *wp);
static void phm_type01(HITW *wp);
static void phm_type01_0(HITW *wp);
static void phm_type01_1(HITW *wp);
static void phm_type01_5(HITW *wp);
static void phm_type01_6(HITW *wp);
static void phm_type01_7(HITW *wp);
static void phm_type01_8(HITW *wp);
static void phm_type01_9(HITW *wp);
static void phm_type01_a(HITW *wp);
static void phm_type01_b(HITW *wp);
static void phm_type01_c(HITW *wp);
static void phm_type02(HITW *wp);
static void phm_type02_0(HITW *wp);
static void phm_type02_1(HITW *wp);
static void phm_type02_5(HITW *wp);
static void phm_type02_6(HITW *wp);
static void phm_type03(HITW *wp);
static void phm_type03_0(HITW *wp);
static void phm_type03_1(HITW *wp);
static void phm_type03_5(HITW *wp);
static void phm_type03_6(HITW *wp);
static void pshl1f_phm_die(HITW *wp);
static void pshl1f_phm_ers(HITW *wp);

/* How far from the opponent each type stands, by the opponent's pl_type: x (and y for type01). */
static const short type00_pos_tbl[96] = {
    24, 37, 0,  0,  24, 37, 24, 37, 0,  0,  0,  0,  0,  0,  24, 37, 0,  0,  0,  0,  24, 37, 24, 37,
    0,  0,  0,  0,  0,  0,  0,  0,  24, 37, 24, 37, 24, 37, 24, 37, 24, 37, 24, 37, 24, 37, 0,  0,
    24, 37, 24, 37, 24, 37, 24, 37, 24, 37, 24, 37, 0,  0,  24, 37, 0,  0,  0,  0,  24, 37, 0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  24, 37, 24, 37, 0,  0,  0,  0,
};

static const short type01_pos_tbl[96] = {
    0, 40, 0, 0, 0, 40, 0, 40, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0, 0, 0, 40, 0, 40,
    0, 0,  0, 0, 0, 0,  0, 0,  0, 40, 0, 40, 0, 40, 0, 40, 0, 40, 0, 40, 0, 40, 0, 0,
    0, 40, 0, 40, 0, 40, 0, 40, 0, 40, 0, 40, 0, 0, 0, 40, 0, 0, 0, 0, 0, 40, 0, 0,
    0, 0,  0, 0, 0, 0,  0, 0,  0, 0,  0, 0,  0, 0,  0, 0,  0, 40, 0, 40, 0, 0, 0, 0,
};

static const short type02_pos_tbl[48] = {
    64, 0,  64, 64, 0,  0,  0,  64, 0,  0,  64, 64, 0,  0,  0, 0,  64, 64, 64, 64, 64, 64, 64, 0,
    64, 64, 64, 64, 64, 64, 0,  64, 0,  0,  64, 0,  0,  0,  0, 0,  0,  0,  0,  0,  64, 64, 0,  0,
};

static const short type03_pos_tbl[48] = {
    57, 0,  57, 57, 0,  0,  0,  57, 0,  0,  57, 57, 0,  0,  0, 0,  57, 57, 57, 57, 57, 57, 57, 0,
    57, 57, 57, 57, 57, 57, 0,  57, 0,  0,  57, 0,  0,  0,  0, 0,  0,  0,  0,  0,  57, 57, 0,  0,
};

HITW *pshl1f_phm_set(PLW *pl_w, unsigned char type)
{
    HITW *wp;

    if ((wp = Pull_hitck(0, 0x80, 0))) {
        wp->jmp_addr = pshl1f_phm_move;
        wp->master_add = (HITW *)pl_w;
        wp->pl_no = pl_w->pl_no;
        wp->pl_type = pl_w->pl_type;
        wp->square_flag = 0;
        wp->type = type;
        wp->atck_level = pl_w->atck_level;
        wp->atari_flag = pl_w->atari_flag;
        wp->oricom_flag = pl_w->oricom_flag;
        wp->be_flag = 1;
        pl_w->pl_shl_cnt++;
        switch (type) {
        case 0:
        case 3:
        default:
            wp->obj_prio = 2;
            break;
        case 1:
        case 2:
            wp->obj_prio = 5;
            break;
        }
    }
    pl_w->pl_shl_adrs = wp;
    return wp;
}

static void pshl1f_phm_move(HITW *wp)
{
    static void (*pshl1f_phm_jmp_tbl[4])(HITW *) = { pshl1f_phm_int, pshl1f_phm_mov, pshl1f_phm_die, pshl1f_phm_ers };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1f_phm_jmp_tbl[wp->routine_0](wp);
    }
}

/* Each type starts off-screen on its own side; dir -1 marks the phantom whose end ends the super. */
static void pshl1f_phm_int(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->routine_0++;
    wp->routine_1 = 0;
    wp->routine_2 = 0;
    wp->routine_3 = 0;
    wp->table_bin = pw->table_bin;
    wp->ros_ref_ok = 0;
    wp->uri_ref_ok = 0;
    wp->ana_ref_ok = 0;
    wp->shell_no_death = 1;
    wp->damage_new = 0;
    wp->damage_old = wp->damage_new;
    pshl_tbl_set(wp, 0);
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->chr_dir = pw->chr_dir;
    wp->rate_x = 0;
    wp->rate_y = 0;
    wp->rate_gx = 0;
    wp->rate_gy = 0;
    wp->disp_pos = pw->disp_pos;
    wp->disp_pos.yy.w.h = pw->land_pos;
    wp->disp_pos.yy.w.l = 0;
    wp->in_screen = 1;
    if (wp->chr_dir) {
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 271;
    } else {
        wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 271;
    }
    switch (wp->type) {
    default:
        if (wp->atck_level == 0) {
            wp->routine_1 = 7;
            shell_char_set(wp, buff_ptr, 4);
            wp->dir = -1;
            wp->rate_x = 0x70000;
            if (wp->chr_dir) {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 208;
            } else {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 208;
            }
        } else {
            wp->dir = 0;
            shell_char_set(wp, buff_ptr, 8);
        }
        break;
    case 1:
        if (wp->atck_level) {
            wp->routine_1 = 9;
            wp->dir = -1;
            if (wp->atck_level == 1) {
                wp->disp_pos.yy.w.h = pw->land_pos + 128;
                wp->rate_x = 0x70000;
                wp->rate_gx = 0;
                wp->rate_y = -0x18000;
                wp->rate_gy = -0x4000;
                shell_char_set(wp, buff_ptr, 9);
            } else {
                wp->disp_pos.yy.w.h = pw->land_pos + 24;
                wp->rate_x = 0x70000;
                wp->rate_gx = 0;
                wp->rate_y = 0x58000;
                wp->rate_gy = -0x3800;
                shell_char_set(wp, buff_ptr, 10);
            }
            if (wp->chr_dir) {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 208;
            } else {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 208;
            }
        } else {
            shell_char_set(wp, buff_ptr, 13);
            wp->dir = 0;
        }
        break;
    case 2:
        shell_char_set(wp, buff_ptr, 0);
        wp->dir = 0;
        break;
    case 3:
        shell_char_set(wp, buff_ptr, 2);
        wp->dir = 0;
        wp->chr_dir ^= 1;
        break;
    }
    if (wp->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
    }
    wp->draw_type = 0;
    wp->argb.a = wp->argb.r = wp->argb.g = wp->argb.b = 1.0f;
    wp->scale = pw->scale;
    wp->color_flag = 1;
    wp->obj_color = pw->obj_color + wp->type;
    wp->timer0 = 180;
    wp->range_u = wp->range_d = 80;
    wp->range_l = wp->range_r = 128;
    wp->src_mode = 4;
    wp->dst_mode = 5;
}

static void pshl1f_phm_mov(HITW *wp)
{
    static void (*pshl1f_phm_mov_tbl[4])(HITW *) = { phm_type00, phm_type01, phm_type02, phm_type03 };

    if (wp->master_add->pl_type != wp->pl_type) {
        Push_hitck(wp);
    } else {
        pshl1f_phm_mov_tbl[wp->type](wp);
    }
}

/* type00: runs in from the side, strikes beside the opponent and runs off; it may come back for a second strike. */
static void phm_type00(HITW *wp)
{
    static void (*phm_type00_tbl[11])(HITW *) = {
        phm_type00_0, phm_type00_1, phm_type_2,   phm_type_3,   phm_type_4,   phm_type00_5,
        phm_type00_6, phm_type00_7, phm_type00_8, phm_type00_9, phm_type00_a,
    };

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    phm_type00_tbl[wp->routine_1](wp);
}

/* waits off-screen for the opener */
static void phm_type00_0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (pw->pl_damage_flag || PL1F_LW(pw)->phm_end) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->be_flag = 2;
    } else if (PL1F_LW(pw)->phm_start) {
        if (PL1F_LW(pw)->phm_start < 0) {
            wp->routine_0++;
            wp->routine_1 = 0;
            wp->be_flag = 2;
        } else {
            wp->routine_1++;
            wp->rate_x = 0x50000;
            if (wp->chr_dir) {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 224;
            } else {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 224;
                wp->rate_x = -wp->rate_x;
            }
            wp->timer0 = 20;
            wp->disp_pos.yy.w.h = pw->land_pos;
            shell_char_set(wp, buff_ptr, 8);
        }
    }
}

/* runs in for timer0 frames, then appears beside the opponent, facing it */
static void phm_type00_1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->disp_pos.xx.l += wp->rate_x;
    if (--wp->timer0 <= 0) {
        PLW *em;

        wp->routine_1++;
        em = ((PLW *)wp->master_add)->vs_player;
        wp->chr_dir = em->chr_dir ^ 1;
        wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        if (wp->chr_dir == 0) {
            wp->disp_pos.xx.w.h += type00_pos_tbl[em->pl_type];
        } else {
            wp->disp_pos.xx.w.h -= type00_pos_tbl[em->pl_type];
        }
        shell_char_set(wp, buff_ptr, 7);
    } else {
        shell_char_move(wp);
    }
}

/* waits for the come-on cue, then can hit */
static void phm_type_2(HITW *wp)
{
    if (PL1F_LW((PLW *)wp->master_add)->phm_cue) {
        wp->routine_1++;
        wp->no_hit_flag = 0;
        wp->be_flag = 1;
    }
}

/* strikes on the strike cue */
static void phm_type_3(HITW *wp)
{
    if (PL1F_LW((PLW *)wp->master_add)->phm_cue < 0) {
        wp->routine_1++;
    }
    shell_char_move(wp);
    wp->no_hit_flag = 0;
    wp->be_flag = 1;
}

static void phm_type_4(HITW *wp)
{
    if (wp->trans.seq_type < 0) {
        wp->routine_1++;
    }
    shell_char_move(wp);
}

/* turns back on the last cue */
static void phm_type00_5(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (PL1F_LW(pw)->phm_cue == 0) {
        wp->routine_1++;
        wp->chr_dir ^= 1;
        wp->rate_x = -wp->rate_x;
        shell_char_set(wp, buff_ptr, 8);
    }
}

static void phm_type00_6(HITW *wp)
{
    wp->disp_pos.xx.l += wp->rate_x;
    shell_char_move(wp);
}

/* runs off; a second start brings it back beside the opponent */
static void phm_type00_7(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->disp_pos.xx.l += wp->rate_x;
    if (pw->pl_damage_flag || PL1F_LW(pw)->phm_end) {
        wp->routine_1 += 3;
        wp->be_flag = 2;
    } else if (PL1F_LW(pw)->phm_start) {
        if (PL1F_LW(pw)->phm_start < 0) {
            wp->routine_1 += 2;
            shell_char_set(wp, buff_ptr, 6);
        } else {
            PLW *em;

            wp->routine_1++;
            em = ((PLW *)wp->master_add)->vs_player;
            wp->chr_dir = em->chr_dir ^ 1;
            wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
            if (wp->chr_dir == 0) {
                wp->disp_pos.xx.w.h += type00_pos_tbl[em->pl_type];
            } else {
                wp->disp_pos.xx.w.h -= type00_pos_tbl[em->pl_type];
            }
            shell_char_set(wp, buff_ptr, 5);
        }
    } else {
        shell_char_move(wp);
    }
}

static void phm_type00_8(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (PL1F_LW(pw)->phm_cue) {
        wp->routine_1 = 3;
        wp->no_hit_flag = 0;
        wp->be_flag = 1;
        shell_char_set(wp, buff_ptr, 7);
    } else {
        shell_char_move(wp);
    }
}

static void phm_type00_9(HITW *wp)
{
    wp->routine_1++;
    wp->rate_x = 0x50000;
    if (wp->chr_dir) {
        wp->rate_x = -wp->rate_x;
    }
}

static void phm_type00_a(HITW *wp)
{
    if (wp->hit_flag) {
        wp->be_flag = 2;
    }
    wp->disp_pos.xx.l += wp->rate_x;
    shell_char_move(wp);
}

/* type01: drops from above the opponent, then jumps away; it may come back from the air. */
static void phm_type01(HITW *wp)
{
    static void (*phm_type01_tbl[13])(HITW *) = {
        phm_type01_0, phm_type01_1, phm_type_2,   phm_type_3,   phm_type_4,   phm_type01_5, phm_type01_6,
        phm_type01_7, phm_type01_8, phm_type01_9, phm_type01_a, phm_type01_b, phm_type01_c,
    };

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    phm_type01_tbl[wp->routine_1](wp);
}

/* waits for the opener, then appears high above its place by the opponent (kept in damage_max) */
static void phm_type01_0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (pw->pl_damage_flag || PL1F_LW(pw)->phm_end) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->be_flag = 2;
    } else if (PL1F_LW(pw)->phm_start) {
        if (PL1F_LW(pw)->phm_start < 0) {
            wp->routine_0++;
            wp->routine_1 = 0;
            wp->be_flag = 2;
        } else {
            PLW *em;

            wp->routine_1++;
            em = ((PLW *)wp->master_add)->vs_player;
            wp->chr_dir = em->chr_dir ^ 1;
            wp->disp_pos = em->disp_pos;
            if (wp->chr_dir == 0) {
                wp->disp_pos.xx.w.h += type01_pos_tbl[em->pl_type * 2];
            } else {
                wp->disp_pos.xx.w.h -= type01_pos_tbl[em->pl_type * 2];
            }
            wp->disp_pos.yy.w.h += type01_pos_tbl[em->pl_type * 2 + 1];
            wp->damage_max = wp->disp_pos.yy.w.h;
            wp->disp_pos.yy.w.h = pw->land_pos + 192;
            wp->rate_y = -0xA0000;
            wp->timer0 = 20;
            shell_char_set(wp, buff_ptr, 13);
        }
    }
}

/* drops to its place */
static void phm_type01_1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    wp->disp_pos.yy.l += wp->rate_y;
    if (--wp->timer0 <= 0 || wp->damage_max > wp->disp_pos.yy.w.h) {
        wp->routine_1++;
        wp->disp_pos.yy.w.h = wp->damage_max;
        shell_char_set(wp, buff_ptr, 14);
    } else {
        shell_char_move(wp);
    }
}

/* jumps away on the last cue */
static void phm_type01_5(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (PL1F_LW(pw)->phm_cue == 0) {
        wp->routine_1++;
        wp->rate_x = 0x30000;
        wp->rate_gx = 0;
        wp->rate_y = 0x40000;
        wp->rate_gy = -0x4000;
        if (wp->chr_dir == 0) {
            wp->rate_x = -wp->rate_x;
        }
        shell_char_set(wp, buff_ptr, 15);
    }
}

static void phm_type01_6(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    pl_rate_add((PLW *)wp);
    if (wp->disp_pos.yy.w.h < pw->land_pos) {
        wp->routine_1++;
        wp->disp_pos.yy.w.h = pw->land_pos;
        shell_char_set(wp, buff_ptr, 12);
    } else {
        shell_char_move(wp);
    }
}

static void phm_type01_7(HITW *wp)
{
    if (wp->trans.chr01) {
        wp->routine_1++;
        wp->rate_x = 0x50000;
        if (wp->chr_dir) {
            wp->rate_x = -wp->rate_x;
        }
    }
    shell_char_move(wp);
}

static void phm_type01_8(HITW *wp)
{
    wp->disp_pos.xx.l += wp->rate_x;
    shell_char_move(wp);
}

/* in the air from its first appearance: a second start brings it back beside the opponent; landing is a miss */
static void phm_type01_9(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    pl_rate_add((PLW *)wp);
    if (pw->pl_damage_flag || PL1F_LW(pw)->phm_end) {
        wp->routine_1 += 3;
        wp->be_flag = 2;
    } else if (PL1F_LW(pw)->phm_start) {
        if (PL1F_LW(pw)->phm_start < 0) {
            wp->routine_1 += 2;
            shell_char_set(wp, buff_ptr, 11);
        } else {
            PLW *em;

            wp->routine_1++;
            em = ((PLW *)wp->master_add)->vs_player;
            wp->chr_dir = em->chr_dir ^ 1;
            wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
            if (wp->chr_dir == 0) {
                wp->disp_pos.xx.w.h += type00_pos_tbl[em->pl_type];
            } else {
                wp->disp_pos.xx.w.h -= type00_pos_tbl[em->pl_type];
            }
            shell_char_set(wp, buff_ptr, 14);
        }
    } else if (wp->disp_pos.yy.w.h < pw->land_pos) {
        wp->routine_1 = 7;
        PL1F_LW(pw)->phm_miss = 1;
        shell_char_set(wp, buff_ptr, 12);
    } else {
        shell_char_move(wp);
    }
}

static void phm_type01_a(HITW *wp)
{
    if (PL1F_LW((PLW *)wp->master_add)->phm_cue) {
        wp->routine_1 = 3;
        wp->no_hit_flag = 0;
        wp->be_flag = 1;
    } else {
        shell_char_move(wp);
    }
}

static void phm_type01_b(HITW *wp)
{
    wp->routine_1 = 6;
    wp->rate_x = 0x30000;
    if (wp->chr_dir == 0) {
        wp->rate_x = -wp->rate_x;
    }
    wp->rate_gx = 0;
    wp->rate_y = 0x40000;
    wp->rate_gy = -0x4000;
}

static void phm_type01_c(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    pl_rate_add((PLW *)wp);
    if (wp->disp_pos.yy.w.h < pw->land_pos) {
        wp->routine_1 = 7;
        shell_char_set(wp, buff_ptr, 12);
    } else if (wp->hit_flag) {
        wp->routine_1 = 11;
        shell_char_set(wp, buff_ptr, 11);
    } else {
        shell_char_move(wp);
    }
}

/* type02: leaps from the screen's edge to land beside the opponent, then leaps back. */
static void phm_type02(HITW *wp)
{
    static void (*phm_type02_tbl[7])(HITW *) = {
        phm_type02_0, phm_type02_1, phm_type_2, phm_type_3, phm_type_4, phm_type02_5, phm_type02_6,
    };

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    phm_type02_tbl[wp->routine_1](wp);
}

/* waits for the opener, then leaps from the screen's edge to land beside the opponent in 20 frames */
static void phm_type02_0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    int pos;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (pw->pl_damage_flag || PL1F_LW(pw)->phm_end) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->be_flag = 2;
    } else if (PL1F_LW(pw)->phm_start) {
        if (PL1F_LW(pw)->phm_start < 0) {
            wp->routine_0 = 2;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
        } else {
            PLW *em;

            wp->routine_1++;
            em = ((PLW *)wp->master_add)->vs_player;
            wp->chr_dir = em->chr_dir ^ 1;
            wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
            if (wp->chr_dir == 0) {
                wp->disp_pos.xx.w.h += type02_pos_tbl[em->pl_type];
            } else {
                wp->disp_pos.xx.w.h -= type02_pos_tbl[em->pl_type];
            }
            pos = wp->disp_pos.xx.l;
            wp->disp_pos.yy.w.h = pw->land_pos;
            if (wp->chr_dir) {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 224;
            } else {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 224;
            }
            wp->rate_x = (pos - wp->disp_pos.xx.l) / 20;
            wp->rate_gx = 0;
            wp->rate_y = 0x30000;
            wp->rate_gy = -0x4C00;
            shell_char_set(wp, buff_ptr, 0);
        }
    }
}

/* lands, and stands beside the opponent */
static void phm_type02_1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    pl_rate_add((PLW *)wp);
    if (wp->disp_pos.yy.w.h < pw->land_pos) {
        PLW *em;

        wp->routine_1++;
        wp->disp_pos.yy.w.h = pw->land_pos;
        em = ((PLW *)wp->master_add)->vs_player;
        wp->chr_dir = em->chr_dir ^ 1;
        wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        if (wp->chr_dir == 0) {
            wp->disp_pos.xx.w.h += type02_pos_tbl[em->pl_type];
        } else {
            wp->disp_pos.xx.w.h -= type02_pos_tbl[em->pl_type];
        }
        shell_char_set(wp, buff_ptr, 1);
    } else {
        shell_char_move(wp);
    }
}

/* leaps back the way it came on the last cue */
static void phm_type02_5(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (PL1F_LW(pw)->phm_cue == 0) {
        wp->routine_1++;
        wp->chr_dir ^= 1;
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->rate_y = -wp->rate_y;
        shell_char_set(wp, buff_ptr, 0);
    }
}

static void phm_type02_6(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    pl_rate_add((PLW *)wp);
    if (wp->disp_pos.yy.w.h < pw->land_pos) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else {
        shell_char_move(wp);
    }
}

/* type03: as type02, from the other side, facing the way the opponent faces. */
static void phm_type03(HITW *wp)
{
    static void (*phm_type03_tbl[7])(HITW *) = {
        phm_type03_0, phm_type03_1, phm_type_2, phm_type_3, phm_type_4, phm_type03_5, phm_type03_6,
    };

    if (pshl_hit_stop_ck(wp)) {
        return;
    }
    if (screen_lr_ck((WORK *)wp) == 0) {
        wp->in_screen = 0;
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    }
    phm_type03_tbl[wp->routine_1](wp);
}

static void phm_type03_0(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    int pos;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (pw->pl_damage_flag || PL1F_LW(pw)->phm_end) {
        wp->routine_0++;
        wp->routine_1 = 0;
        wp->be_flag = 2;
    } else if (PL1F_LW(pw)->phm_start) {
        if (PL1F_LW(pw)->phm_start < 0) {
            wp->routine_0 = 2;
            wp->routine_1 = 0;
            wp->routine_2 = 0;
            wp->routine_3 = 0;
        } else {
            PLW *em;

            wp->routine_1++;
            em = ((PLW *)wp->master_add)->vs_player;
            wp->chr_dir = em->chr_dir;
            wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
            if (wp->chr_dir == 0) {
                wp->disp_pos.xx.w.h += type03_pos_tbl[em->pl_type];
            } else {
                wp->disp_pos.xx.w.h -= type03_pos_tbl[em->pl_type];
            }
            pos = wp->disp_pos.xx.l;
            wp->disp_pos.yy.w.h = pw->land_pos;
            if (wp->chr_dir) {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h - 224;
            } else {
                wp->disp_pos.xx.w.h = scroll_work.pos.xx.w.h + 224;
            }
            wp->rate_x = (pos - wp->disp_pos.xx.l) / 20;
            wp->rate_gx = 0;
            wp->rate_y = 0x20000;
            wp->rate_gy = -0x3300;
            shell_char_set(wp, buff_ptr, 2);
        }
    }
}

static void phm_type03_1(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    pl_rate_add((PLW *)wp);
    if (wp->disp_pos.yy.w.h < pw->land_pos) {
        PLW *em;

        wp->routine_1++;
        wp->disp_pos.yy.w.h = pw->land_pos;
        em = ((PLW *)wp->master_add)->vs_player;
        wp->chr_dir = em->chr_dir;
        wp->disp_pos.xx.w.h = em->disp_pos.xx.w.h;
        if (wp->chr_dir == 0) {
            wp->disp_pos.xx.w.h += type03_pos_tbl[em->pl_type];
        } else {
            wp->disp_pos.xx.w.h -= type03_pos_tbl[em->pl_type];
        }
        shell_char_set(wp, buff_ptr, 3);
    } else {
        shell_char_move(wp);
    }
}

static void phm_type03_5(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;
    unsigned int *buff_ptr;

    wp->table_bin = pw->table_bin;
    buff_ptr = TBL_BIN_TOP(pw->table_bin, 2);
    if (PL1F_LW(pw)->phm_cue == 0) {
        wp->routine_1++;
        wp->chr_dir ^= 1;
        wp->rate_x = -wp->rate_x;
        wp->rate_gx = -wp->rate_gx;
        wp->rate_y = -wp->rate_y;
        shell_char_set(wp, buff_ptr, 2);
    }
}

static void phm_type03_6(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    pl_rate_add((PLW *)wp);
    if (wp->disp_pos.yy.w.h < pw->land_pos) {
        wp->routine_0 = 2;
        wp->routine_1 = 0;
        wp->routine_2 = 0;
        wp->routine_3 = 0;
    } else {
        shell_char_move(wp);
    }
}

static void pshl1f_phm_die(HITW *wp)
{
    wp->routine_0++;
}

static void pshl1f_phm_ers(HITW *wp)
{
    PLW *pw = (PLW *)wp->master_add;

    if (wp->dir) {
        PL1F_LW(pw)->phm_end = -1;
    }
    pw->pl_shl_cnt--;
    Push_hitck(wp);
}
