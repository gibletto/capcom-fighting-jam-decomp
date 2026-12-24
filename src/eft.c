/* The fighters' common effects: hit sparks, guard flashes, dust, fire, super flashes. Each effect is a work
   pulled from chain 3, run by its move routine through routine_0: 0 set up, 1 run, 2 done. */
#include "common.h"
#include "player.h"
#include "pldef.h"
#include "work.h"
#include "o_sub0.h"
#include "plsub1.h"
#include "q_sound.h"
#include "flps2math.h"
#include "set05.h"
#include "sysdemo.h"
#include "scroll.h"
#include "eft.h"

/* where a fire's four flames sit on a fighter, for one frame of its animation */
typedef struct {
    struct {
        short x;
        short y;
    } pos[4];
} FIRE_POS;

/* a fire's copy of the burn it was lit for (the fighter's pl_dm_status) */
#define FIRE_DM(w) ((w)->comn_free[0])

static void eft_hit_set(PLW *plw, short x, short y);
static void eft00_move(WORK *w);
static void eft00_i(WORK *w);
static void eft01_move(WORK *w);
static void eft01_i(WORK *w);
static void eft02_move(WORK *w);
static void eft02_i(WORK *w);
static void eft02_m(WORK *w);
static void eft03_move(WORK *w);
static void eft03_i(WORK *w);
static void eft03_m(WORK *w);
static void eft16_move(WORK *w);
static void eft16_i(WORK *w);
static void eft16_m(WORK *w);
static void eft16_d(WORK *w);
static void ef_fire_pos_sub(WORK *w);
static void eft17_move(WORK *w);
static void eft17_m(WORK *w);
static void eft04_move(WORK *w);
static void eft05_move(WORK *w);
static void eft06_move(WORK *w);
static void eft07_move(WORK *w);
static void eft08_move(WORK *w);
static void eft09_move(WORK *w);
static void eft0a_move(WORK *w);
static void eft4a_move(WORK *w);
static void eft4b_move(WORK *w);
static void eft0b_move(WORK *w);
static void eft0b_i(WORK *w);
static void eft0b_m(WORK *w);
static void eft0c_set(WORK *mw);
static void eft0c_move(WORK *w);
static void eft0d_move(WORK *w);
static void eft0e_move(WORK *w);
static void eft0f_set(WORK *mw);
static void eft0f_move(WORK *w);
static void eft0f_i(WORK *w);
static void eft10_move(WORK *w);
static void eft10_i(WORK *w);
static void eft10_m(WORK *w);
static void eft11_move(WORK *w);
static void eft11_i(WORK *w);
static void eft11_m(WORK *w);
static void eft12_move(WORK *w);
static void eft12_i(WORK *w);
static void eft13_move(WORK *w);
static void eft14_move(WORK *w);
static void eft15_move(WORK *w);
static void eft18_move(WORK *w);
static void eft19_move(WORK *w);
static void eft1b_move(WORK *w);
static void eft1b_i(WORK *w);
static void eft1b_m(WORK *w);
static void eft1c_move(WORK *w);
static void eft1c_i(WORK *w);
static void eft1d_move(WORK *w);
static void eft1e_move(WORK *w);
static void eft1e_i(WORK *w);
static void eft1e_m(WORK *w);
static void pul_set1f_w(WORK *mw);
static void eft1f_move(WORK *w);
static void eft1f_i(WORK *w);
static void eft20_move(WORK *w);
static void ef_lvup_sub_set(WORK *mw, unsigned int type);
static void eft21_move(WORK *w);
static void eft22_move(WORK *w);
static void eft22_i(WORK *w);
static void eft22_m(WORK *w);
static void eft23_move(WORK *w);
static void eft23_i(WORK *w);
static void eft24_move(WORK *w);
static void eft24_i(WORK *w);
static void eft25_set(WORK *mw);
static void eft25_move(WORK *w);
static void eft26_set(WORK *mw);
static void eft26_move(WORK *w);
static void eft27_move(WORK *w);
static void eft28_set(WORK *mw);
static void eft28_move(WORK *w);
static void eft29_set(WORK *mw);
static void eft29_move(WORK *w);
static void eft2a_move(WORK *w);
static void eft2a_m(WORK *w);
static void eft2b_set(WORK *mw, char id);
static void eft2b_move(WORK *w);
static void eft2c_set(WORK *mw, char id);
static void eft2c_move(WORK *w);
static void eft2def_set(WORK *mw, char id);
static void eft2d_move(WORK *w);
static void eft2e_move(WORK *w);
static void eft2f_move(WORK *w);
static void eft30_move(WORK *w);
static void eft30_i(WORK *w);
static void eft30_m(WORK *w);
static void eft31_move(WORK *w);
static void eft31_m(WORK *w);
static void eft32_move(WORK *w);
static void eft32_m(WORK *w);
static void ef_spcomING_sub_set(WORK *mw);
static void eft33_move(WORK *w);
static void eft33_i(WORK *w);
static void eft33_m(WORK *w);
static void eft34_move(WORK *w);
static void eft34_m(WORK *w);
static void eft35_move(WORK *w);
static void eft36_set(WORK *mw, char id);
static void eft36_move(WORK *w);
static void eft36_m(WORK *w);
static void eft37_move(WORK *w);
static void eft37_m(WORK *w);
static void eft38_set(WORK *mw);
static void eft38_move(WORK *w);
static void eft39_set(WORK *mw);
static void eft39_move(WORK *w);
static void eft3a_move(WORK *w);
static void eft3b_set(WORK *mw);
static void eft3b_move(WORK *w);
static void eft3c_move(WORK *w);
static void eft3c_i(WORK *w);
static void eft3c_m(WORK *w);
static void eft3d_move(WORK *w);
static void eft3e_move(WORK *w);
static void eft3e_m(WORK *w);
static void eft3f_move(WORK *w);
static void eft40_set(WORK *mw);
static void eft40_move(WORK *w);
static void eft41_set(WORK *mw);
static void eft41_move(WORK *w);
static void eft41_m(WORK *w);
static void eft423_set(WORK *mw);
static void eft42_move(WORK *w);
static void eft42_i(WORK *w);
static void eft42_m(WORK *w);
static void eft43_move(WORK *w);
static void eft43_i(WORK *w);
static void eft43_m(WORK *w);
static void ef_ice_set(PLW *plw);
static void eft44_move(WORK *w);
static void eft44_i(WORK *w);
static void eft44_m(WORK *w);
static void eft45_move(WORK *w);
static void eft46_move(WORK *w);
static void eft47_move(WORK *w);
static void eft48_move(WORK *w);
static void eft49_set(WORK *mw);
static void eft49_move(WORK *w);
static void eft4d_set(WORK *mw);
static void eft4d_move(WORK *w);
static void eft4d_m(WORK *w);
static void eft4e_set(WORK *mw, char id);
static void eft4e_move(WORK *w);
static void eft4e_i(WORK *w);
static void eft4e_m(WORK *w);
static void eft4f_move(WORK *w);
static void eft4f_i(WORK *w);
static void eft4f_m(WORK *w);
static void eft50_move(WORK *w);
static void eft51_move(WORK *w);
static void eft52_move(WORK *w);

float fire_uv_tbl[9][2] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.125f, 0.0f,
    0.25f, 0.0f, 0.375f, 0.0f, 0.0f, 0.125f,
    0.125f, 0.125f, 0.25f, 0.125f, 0.375f, 0.125f,
};

float fire_uv_tbl1[9][2] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0625f, 0.0f,
    0.125f, 0.0f, 0.1875f, 0.0f, 0.25f, 0.0f,
    0.3125f, 0.0f, 0.375f, 0.0f, 0.4375f, 0.0f,
};

float fire_uv_tbl2[9][2] = {
    0.5f, 0.0f, 0.5f, 0.0f, 0.625f, 0.0f,
    0.75f, 0.0f, 0.875f, 0.0f, 0.5f, 0.125f,
    0.625f, 0.125f, 0.75f, 0.125f, 0.875f, 0.125f,
};

float fire_uv_tbl3[9][2] = {
    0.5f, 0.0f, 0.5f, 0.0f, 0.5625f, 0.0f,
    0.625f, 0.0f, 0.6875f, 0.0f, 0.75f, 0.0f,
    0.8125f, 0.0f, 0.875f, 0.0f, 0.9375f, 0.0f,
};

float fire_scale_tbl[PL_MAX] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.4f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 2.0f, 1.5f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.5f, 1.0f, 1.0f, 1.0f, 1.4f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
};

const unsigned short piyo_pos_tbl[PL_MAX] = {
    88, 0, 79, 88, 90, 0, 0, 0, 0, 0, 84, 74, 0, 0, 0, 0,
    128, 100, 70, 88, 79, 92, 95, 0, 101, 102, 81, 107, 86, 85, 0, 76,
    0, 0, 88, 0, 0, 0, 0, 0, 0, 0, 0, 0, 74, 88, 0, 0,
};

static short ef_blocking_tbl[30] = {
    -16, 85, -24, 77, -32, 37, -40, 69, -56, 85,
    -48, 53, -16, 85, -56, 93, -56, 37, -16, 85,
    -24, 61, -24, 37, -32, 69, -32, 61, -24, 29,
};

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };

static void (*eft_mv_tbl00[4])(WORK *) = { eft03_move, eft01_move, eft02_move, eft00_move };
static void (*eft_mv_tbl06[4])(WORK *) = { eft09_move, eft08_move, eft07_move, eft06_move };
static void (*eft_mv_tbl0a[3])(WORK *) = { eft0a_move, eft4a_move, eft4b_move };
static void (*eft_mv_tbl0c[2])(WORK *) = { eft0e_move, eft0d_move };
static void (*eft_mv_tbl0f[3])(WORK *) = { eft10_move, eft11_move, eft12_move };
static void (*eft_mv_tbl13[3])(WORK *) = { eft13_move, eft14_move, eft15_move };
static void (*eft_mv_tbl_fire[4])(WORK *) = { eft16_move, eft16_move, eft16_move, eft17_move };
static void (*eft_mv_tbl18[3])(WORK *) = { eft18_move, eft18_move, eft19_move };
static void (*eft_mv_tbl1b[4])(WORK *) = { eft1b_move, eft1c_move, eft1d_move, eft1e_move };
static void (*eft_mv_tbl30[4])(WORK *) = { eft30_move, eft30_move, eft31_move, eft32_move };
static void (*eft_mv_tbl35[3])(WORK *) = { eft35_move, eft36_move, eft37_move };
static void (*eft_mv_tbl3b[5])(WORK *) = { eft3b_move, eft3c_move, eft3c_move, eft3d_move, eft3e_move };
static void (*eft_mv_tbl3f[3])(WORK *) = { eft3f_move, eft40_move, eft41_move };
static void (*eft_mv_tbl42[4])(WORK *) = { eft42_move, eft42_move, eft43_move, eft43_move };
static void (*eft_mv_tbl46[4])(WORK *) = { eft46_move, eft47_move, eft48_move, eft49_move };
static void (*eft_mv_tbl51[5])(WORK *) = { eft3b_move, eft3c_move, eft3c_move, eft51_move, eft3e_move };

static short eft_mdl_tbl00[4] = { 19, 18, 56, 28 };
static short eft_mdl_tbl06[4] = { 27, 26, 25, 56 };
static short eft_mdl_tbl0a[3] = { 9, 9, 123 };
static short eft_mdl_tbl0c[2] = { 23, 24 };
static short eft_mdl_tbl0f[3] = { 18, 102, 103 };
static short eft_mdl_tbl13[3] = { 77, 76, 26 };
static short eft_mdl_tbl18[4] = { 71, 71, 7, 15 };
static short eft_mdl_tbl1b[4] = { 73, 11, 12, 15 };
static short eft_mdl_tbl30[4] = { 20, 20, 121, 122 };
static short eft_mdl_tbl35[3] = { 0, 74, 25 };
static short eft_mdl_tbl3b[5] = { 119, 9, 9, 124, 123 };
static short eft_mdl_tbl3f[3] = { 0, 8, 10 };
static short eft_mdl_tbl42[4] = { 7, 7, 5, 5 };
static short eft_mdl_tbl46[4] = { 7, 7, 122, 128 };
static short eft_mdl_tbl51[5] = { 119, 9, 9, 71, 123 };

/* the spark where a hit landed: a slash for the slashing sounds (the arcade tests 8 twice) */
void ef_hit_set(PLW *plw)
{
    short x = plw->grd_hit_mark_x;
    short y = plw->grd_hit_mark_y;
    char kind = plw->hit_adrs_buff->sound_No;

    if (kind == 6 || kind == 7 || kind == 8 || kind == 21 || kind == 8) {
        eft_slhit_set(plw, x, y);
    } else {
        eft_hit_set(plw, x, y);
    }
}

/* a hit spark x, y from plw, in a random size */
void ef_phit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 4U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl00[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = 0;
        w->type0 = Rnd() % 3;
        w->type = i;
        w->model_id = eft_mdl_tbl00[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

/* A super's hit flashes instead. The size follows the attack's sound: 0 small, 1 medium, 2 large. */
static void eft_hit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;
    ATCK_TBL *at_tbl = plw->hit_adrs_buff;

    if (at_tbl->waz_kind == 2 && plw->pl_dead_vc == 1) {
        eft_sp_hit_set(plw, x, y);
        return;
    }
    for (i = 0; i < 4U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl00[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->type0 = 0;
        if (at_tbl->waz_kind == 0) {
            w->id = 0;
            switch (at_tbl->sound_No) {
            case 0:
            case 3:
            case 9:
                w->type0 = 0;
                break;
            case 1:
            case 4:
                w->type0 = 1;
                break;
            case 2:
            case 5:
            case 6:
            case 7:
            case 8:
            default:
                w->type0 = 2;
                break;
            }
        } else {
            w->id = 1;
            w->type0 = 2;
        }
        w->type = i;
        w->model_id = eft_mdl_tbl00[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

/* the spark's rays, flying out from the turn eft00_i gave them */
static void eft00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft00_i(w);
        break;
    case 1:
        w->model_id = w->timer0 + 28;
        if (++w->timer0 == 28) {
            w->routine_0++;
        }
        w->disp_pos.xx.l += w->rate_x;
        w->disp_pos.yy.l += w->rate_y;
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft00_i(WORK *w)
{
    Vec3 pos;

    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x19;
    w->turnang = (Rnd() << 8) & 0xFF00;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    flvecRotZ(&pos, 6.2831855f * (int)w->turnang / 65536.0f);
    w->rate_x = 65536.0f * pos.x;
    w->rate_y = 65536.0f * pos.y;
    if (w->id == 1) {
        w->draw_type |= 0x4000;
        w->u = 0.75f;
        w->v = 0.0f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        break;
    case 1:
        w->scale.x = 0.75f;
        w->scale.y = 0.75f;
        break;
    default:
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        break;
    }
    w->model_id = 28;
}

static void eft01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft01_i(w);
        break;
    case 1:
        w->model_id = w->timer0 + 56;
        if (++w->timer0 == 15) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft01_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x19;
    w->turnang = (Rnd() << 8) & 0xFF00;
    w->model_id = 56;
    if (w->id == 1) {
        w->draw_type |= 0x4000;
        w->u = 0.125f;
        w->v = 0.0f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        break;
    case 1:
        w->scale.x = 0.75f;
        w->scale.y = 0.75f;
        break;
    default:
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        break;
    }
}

static void eft02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft02_i(w);
        break;
    case 1:
        eft02_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft02_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x19;
    w->model_id = 18;
    if (w->id == 1) {
        w->draw_type |= 0x4000;
        w->u = 0.0f;
        w->v = 0.25f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        break;
    case 1:
        w->scale.x = 0.75f;
        w->scale.y = 0.75f;
        break;
    default:
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        break;
    }
}

/* the flash: it swells and turns, then shrinks away */
static void eft02_m(WORK *w)
{
    float scale_tbl[9][2] = {
        { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.4f, 1.4f }, { 1.3f, 1.3f }, { 1.2f, 1.2f },
        { 1.05f, 1.05f }, { 0.9f, 0.9f }, { 0.8f, 0.7f }, { 0.5f, 0.5f },
    };
    unsigned short rote_tbl[9] = { 0, 6190, 12379, 18386, 24576, 30766, 36955, 42962, 49152 };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    w->turnang = rote_tbl[w->timer0];
    if (++w->timer0 == 9) {
        w->routine_0++;
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

static void eft03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft03_i(w);
        break;
    case 1:
        eft03_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft03_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->model_id = 19;
    w->draw_type |= 0x39;
    w->turnang = (Rnd() << 8) & 0xFF00;
    if (w->id == 1) {
        w->draw_type |= 0x4000;
        w->u = 0.0f;
        w->v = 0.25f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        break;
    case 1:
        w->scale.x = 0.75f;
        w->scale.y = 0.75f;
        break;
    default:
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        break;
    }
}

/* the glow: it swells as it fades */
static void eft03_m(WORK *w)
{
    float scale_tbl[13][2] = {
        { 1.0f, 1.0f }, { 1.05f, 1.05f }, { 1.1f, 1.1f }, { 1.15f, 1.15f }, { 1.2f, 1.2f },
        { 1.35f, 1.35f }, { 1.5f, 1.5f }, { 1.52f, 1.52f }, { 1.53f, 1.53f }, { 1.55f, 1.55f },
        { 1.57f, 1.57f }, { 1.58f, 1.58f }, { 1.6f, 1.6f },
    };
    float alpha_tbl[13] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.8f, 0.7f, 0.6f, 0.4f, 0.3f, 0.2f };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    w->argb.a = alpha_tbl[w->timer0];
    if (++w->timer0 == 13) {
        w->routine_0++;
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

/* the flames on a burnt fighter, four at the points its animation marks; type 4 freezes it instead */
void ef_fire_set(PLW *plw, int type)
{
    short x = plw->grd_hit_mark_x;
    short y = plw->grd_hit_mark_y;
    WORK *w;
    int i;

    switch (type) {
    case 1:
    case 2:
    case 3:
        break;
    case 4:
        ef_ice_set(plw);
        return;
    default:
        return;
    }
    for (i = 0; i < 4; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl_fire[type];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = i;
        w->type = type;
        w->model_id = 4;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->master_add = (WORK *)plw;
        FIRE_DM(w) = plw->pl_dm_status;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft16_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft16_i(w);
        break;
    case 1:
        eft16_m(w);
        break;
    case 2:
        eft16_d(w);
        break;
    case 3:
        Push_work(w);
        break;
    }
}

/* 1 once the fighter's burn is over or isn't the one this fire was lit for */
inline static int fire_end_ck(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;

    if (plw->pl_dm_status == 0) {
        return 1;
    }
    if (plw->pl_dm_status != FIRE_DM(w)) {
        return 1;
    }
    return -1;
}

/* The first flame crackles every 9 frames; at the burn's end the flames die down (routine_0 2). */
inline static void fire_sub(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;

    if (w->id == 0 && --w->timer1 <= 0) {
        switch (w->type) {
        case 1:
        case 2:
            CpSnd_cm_vo_Req(plw, 28);
            w->timer1 = 9;
            break;
        case 3:
            CpSnd_cm_vo_Req(plw, 27);
            w->timer1 = 9;
            break;
        case 4:
            break;
        }
    }
    if (fire_end_ck(w) == 1) {
        w->routine_0 = 2;
    }
}

static void eft16_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x4011;
    w->timer1 = 0;
    w->model_id = 4;
    if (w->id >= 2) {
        w->model_id = 3;
    }
    if (w->type == 1) {
        w->u = 0.0f;
        w->v = 0.0f;
    } else {
        w->u = 0.5f;
        w->v = 0.0f;
    }
    ef_fire_pos_sub(w);
    fire_sub(w);
}

/* the flames flicker through 9 frames of their texture */
static void eft16_m(WORK *w)
{
    if (w->type == 1) {
        if (w->id < 2) {
            w->u = fire_uv_tbl[w->timer0][0];
            w->v = fire_uv_tbl[w->timer0][1];
        } else {
            w->u = fire_uv_tbl1[w->timer0][0];
            w->v = fire_uv_tbl1[w->timer0][1];
        }
    } else if (w->id < 2) {
        w->u = fire_uv_tbl2[w->timer0][0];
        w->v = fire_uv_tbl2[w->timer0][1];
    } else {
        w->u = fire_uv_tbl3[w->timer0][0];
        w->v = fire_uv_tbl3[w->timer0][1];
    }
    if (++w->timer0 == 9) {
        w->timer0 = 0;
    }
    ef_fire_pos_sub(w);
    fire_sub(w);
}

/* the flames dying down, once through */
static void eft16_d(WORK *w)
{
    float uv_tbl[9][2] = {
        { 0.0f, 0.25f }, { 0.0f, 0.25f }, { 0.125f, 0.25f }, { 0.25f, 0.25f }, { 0.375f, 0.25f },
        { 0.0f, 0.375f }, { 0.125f, 0.375f }, { 0.25f, 0.375f }, { 0.375f, 0.375f },
    };
    float uv_tbl1[9][2] = {
        { 0.0f, 0.125f }, { 0.0f, 0.125f }, { 0.0625f, 0.125f }, { 0.125f, 0.125f }, { 0.1875f, 0.125f },
        { 0.25f, 0.125f }, { 0.3125f, 0.125f }, { 0.375f, 0.125f }, { 0.4375f, 0.125f },
    };
    float uv_tbl2[9][2] = {
        { 0.5f, 0.25f }, { 0.5f, 0.25f }, { 0.625f, 0.25f }, { 0.75f, 0.25f }, { 0.875f, 0.25f },
        { 0.5f, 0.375f }, { 0.625f, 0.375f }, { 0.75f, 0.375f }, { 0.875f, 0.375f },
    };
    float uv_tbl3[9][2] = {
        { 0.5f, 0.125f }, { 0.5f, 0.125f }, { 0.5625f, 0.125f }, { 0.625f, 0.125f }, { 0.6875f, 0.125f },
        { 0.75f, 0.125f }, { 0.8125f, 0.125f }, { 0.875f, 0.125f }, { 0.9375f, 0.125f },
    };

    if (w->type == 1) {
        if (w->id < 2) {
            w->u = uv_tbl[w->timer0][0];
            w->v = uv_tbl[w->timer0][1];
        } else {
            w->u = uv_tbl1[w->timer0][0];
            w->v = uv_tbl1[w->timer0][1];
        }
    } else if (w->id < 2) {
        w->u = uv_tbl2[w->timer0][0];
        w->v = uv_tbl2[w->timer0][1];
    } else {
        w->u = uv_tbl3[w->timer0][0];
        w->v = uv_tbl3[w->timer0][1];
    }
    if (++w->timer0 == 9) {
        w->routine_0++;
    }
    ef_fire_pos_sub(w);
}

/* on the fighter, at its animation's fire point id, sized for its character */
static void ef_fire_pos_sub(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;
    FIRE_POS *fire_ptr;
    char dir;

    fire_ptr = (FIRE_POS *)HIT_BIN_TOP(plw->table_bin, 6);
    fire_ptr += plw->code_ptr->mark_no;
    if (plw->chr_dir == 0) {
        dir = 1;
    } else {
        dir = -1;
    }
    w->disp_pos = plw->disp_pos;
    w->disp_pos.xx.w.h += fire_ptr->pos[w->id].x * dir;
    w->disp_pos.yy.w.h += fire_ptr->pos[w->id].y;
    if (FIRE_DM(w) != 7) {
        w->scale.x = dir * fire_scale_tbl[plw->pl_type];
        w->scale.y = fire_scale_tbl[plw->pl_type];
    }
}

/* the fire of type 3 */
static void eft17_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4011;
        w->u = 0.0f;
        w->v = 0.0f;
        w->model_id = 0;
        if (w->id >= 2) {
            w->model_id = w->id - 1;
            w->scale.x = 0.5f;
            w->scale.y = 0.5f;
        }
        ef_fire_pos_sub(w);
        fire_sub(w);
        break;
    case 1:
        eft17_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft17_m(WORK *w)
{
    float uv_tbl[9][2] = {
        { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.125f, 0.0f }, { 0.25f, 0.0f }, { 0.375f, 0.0f },
        { 0.0f, 0.125f }, { 0.125f, 0.125f }, { 0.25f, 0.125f }, { 0.375f, 0.125f },
    };
    float uv_tbl1[9][2] = {
        { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.125f, 0.0f }, { 0.25f, 0.0f }, { 0.375f, 0.0f },
        { 0.0f, 0.0625f }, { 0.125f, 0.0625f }, { 0.25f, 0.0625f }, { 0.375f, 0.0625f },
    };
    float uv_tbl2[9][2] = {
        { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0625f, 0.0f }, { 0.125f, 0.0f }, { 0.1875f, 0.0f },
        { 0.25f, 0.0f }, { 0.3125f, 0.0f }, { 0.375f, 0.0f }, { 0.4375f, 0.0f },
    };

    if (w->id < 2) {
        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
    } else if (w->id == 2) {
        w->u = uv_tbl1[w->timer0][0];
        w->v = uv_tbl1[w->timer0][1];
    } else {
        w->u = uv_tbl2[w->timer0][0];
        w->v = uv_tbl2[w->timer0][1];
    }
    if (++w->timer0 == 9) {
        w->timer0 = 0;
    }
    ef_fire_pos_sub(w);
    fire_sub(w);
}

void a_grd_set(PLW *plw)
{
    ef_aguard_set(plw, plw->grd_hit_mark_x, plw->grd_hit_mark_y);
}

/* the flash of a guarded hit; a super's is two */
void ef_guard_set(PLW *plw)
{
    short x;
    short y;
    WORK *w;
    ATCK_TBL *at_tbl;
    int i;
    int max;

    at_tbl = plw->hit_adrs_buff;
    x = plw->grd_hit_mark_x;
    y = plw->grd_hit_mark_y;
    max = at_tbl->waz_kind == 0 ? 1 : 2;

    for (i = 0; i < max; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        if (at_tbl->waz_kind == 0) {
            w->jmp_addr = eft04_move;
            w->model_id = 21;
        } else {
            w->jmp_addr = eft05_move;
            w->id = i;
            if (i == 0) {
                w->model_id = 22;
            } else {
                w->model_id = 125;
            }
        }
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->chr_dir = plw->chr_dir;
        w->type = 0;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4011;
        w->u = 0.0f;
        w->v = 0.0f;
        w->model_id = 21;
        break;
    case 1: {
        float uv_tbl[9][2] = {
            { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.125f }, { 0.0f, 0.15625f }, { 0.0f, 0.1875f },
            { 0.0f, 0.21875f }, { 0.0f, 0.25f }, { 0.0f, 0.28125f }, { 0.0f, 0.3125f },
        };

        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4011;
        w->u = 0.0f;
        w->v = 0.0f;
        break;
    case 1: {
        float uv_tbl[14][2] = {
            { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.125f }, { 0.0f, 0.1625f }, { 0.0f, 0.2f },
            { 0.0f, 0.2375f }, { 0.0f, 0.275f }, { 0.0f, 0.3125f }, { 0.0f, 0.35f }, { 0.0f, 0.3875f },
            { 0.0f, 0.425f }, { 0.0f, 0.4625f }, { 0.0f, 0.5f }, { 0.0f, 0.5f },
        };
        float uv_tbl1[9][2] = {
            { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0625f }, { 0.0f, 0.125f }, { 0.0f, 0.1875f },
            { 0.0f, 0.25f }, { 0.0f, 0.3125f }, { 0.0f, 0.375f }, { 0.0f, 0.4375f },
        };

        if (w->id == 0) {
            w->u = uv_tbl[w->timer0][0];
            w->v = uv_tbl[w->timer0][1];
            if (++w->timer0 == 14) {
                w->routine_0++;
            }
        } else {
            w->u = uv_tbl1[w->timer0][0];
            w->v = uv_tbl1[w->timer0][1];
            if (++w->timer0 == 9) {
                w->routine_0++;
            }
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the flash of a blocked hit, placed by the blocker's character and stance */
void ef_blocking_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;
    short tmp_id;
    short xx;
    short yy;

    switch (plw->pl_type) {
    case PL_CHUN_LI:
        tmp_id = 0;
        break;
    case PL_ALEX:
        tmp_id = 1;
        break;
    case PL_URIEN:
        tmp_id = 2;
        break;
    case PL_YUN:
        tmp_id = 3;
        break;
    case PL_SHIN_GOUKI:
    default:
        tmp_id = 4;
        break;
    }
    for (i = 0; i < 4U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl06[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->type = i;
        w->type0 = tmp_id;
        w->model_id = eft_mdl_tbl06[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = plw->chr_dir;
        if (plw->jump_flag) {
            xx = ef_blocking_tbl[tmp_id * 6];
            yy = ef_blocking_tbl[tmp_id * 6 + 1];
        } else if (plw->pl_stand_flag == 0) {
            xx = ef_blocking_tbl[tmp_id * 6 + 2];
            yy = ef_blocking_tbl[tmp_id * 6 + 3];
        } else {
            xx = ef_blocking_tbl[tmp_id * 6 + 4];
            yy = ef_blocking_tbl[tmp_id * 6 + 5];
        }
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -xx : xx);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + yy;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4011;
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        w->scale.z = 1.0f;
        w->model_id = 56;
        w->u = 0.375f;
        w->v = 0.25f;
        w->scale.x = 0.3f;
        w->scale.y = 0.3f;
        w->scale.z = 1.0f;
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    case 1:
        w->model_id = w->timer0 / 2 + 56;
        if (++w->timer0 == 30) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x31;
        w->argb.a = 1.0f;
        w->model_id = 25;
        break;
    case 1: {
        float scale_tbl[7][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.3f, 1.3f }, { 1.6f, 1.6f },
            { 1.633f, 1.633f }, { 1.666f, 1.666f }, { 1.7f, 1.7f },
        };
        float alpha_tbl[7] = { 1.0f, 1.0f, 1.0f, 1.0f, 0.666f, 0.333f, 0.0f };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 7) {
            w->routine_0++;
        }
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft08_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->scale.x = 0.25f;
        w->scale.y = 0.25f;
        w->argb.a = 1.0f;
        w->model_id = 26;
        break;
    case 1: {
        float scale_tbl[9][2] = {
            { 0.25f, 0.25f }, { 0.25f, 0.25f }, { 0.675f, 0.675f }, { 0.6f, 0.6f }, { 0.55f, 0.55f },
            { 0.5f, 0.5f }, { 0.45f, 0.45f }, { 0.4f, 0.4f }, { 0.35f, 0.35f },
        };
        float alpha_tbl[9] = { 1.0f, 1.0f, 1.0f, 1.0f, 0.8f, 0.6f, 0.4f, 0.2f, 0.0f };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
        w->argb.a = alpha_tbl[w->timer0];
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft09_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->model_id = 27;
        w->draw_type |= 0x31;
        break;
    case 1: {
        float scale_tbl[11][2] = {
            { 1.5f, 1.5f }, { 1.65f, 1.65f }, { 1.8f, 1.8f }, { 1.95f, 1.95f }, { 2.1f, 2.1f }, { 2.25f, 2.25f },
            { 2.4f, 2.4f }, { 2.55f, 2.55f }, { 2.7f, 2.7f }, { 2.85f, 2.85f }, { 3.0f, 3.0f },
        };
        float alpha_tbl[11] = { 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f, 0.3f };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the flash of a throw escape, x, y from plw */
void ef_nagenuke_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 3U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl0a[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->model_id = eft_mdl_tbl0a[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = plw->chr_dir;
        if (w->chr_dir == 0) {
            w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + x;
        } else {
            w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h - x;
        }
        w->disp_pos.yy.w.h = y + plw->disp_pos.yy.w.h + 30;
        w->src_mode = 4;
        w->dst_mode = 1;
        /* x three times over: y and z are left as they were */
        w->scale.x = 1.0f;
        w->scale.x = 1.0f;
        w->scale.x = 1.0f;
    }
}

static void eft0a_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->argb.a = 1.0f;
        w->scale.x = 0.2f;
        w->scale.y = 0.2f;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[15][2] = {
            { 0.2f, 0.2f }, { 0.2f, 0.2f }, { 0.24f, 0.24f }, { 0.28f, 0.28f }, { 0.32f, 0.32f },
            { 0.36f, 0.36f }, { 0.4f, 0.4f }, { 0.4125f, 0.4125f }, { 0.425f, 0.425f }, { 0.4375f, 0.4375f },
            { 0.45f, 0.45f }, { 0.4625f, 0.4625f }, { 0.475f, 0.475f }, { 0.4875f, 0.4875f }, { 0.5f, 0.5f },
        };
        float alpha_tbl[15] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.875f, 0.75f, 0.625f, 0.5f, 0.375f, 0.25f, 0.125f, 0.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 15) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft4a_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->scale.x = 0.25f;
        w->scale.y = 0.25f;
        w->argb.a = 1.0f;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[21][2] = {
            { 0.25f, 0.25f }, { 0.25f, 0.25f }, { 0.3f, 0.3f }, { 0.35f, 0.35f }, { 0.4f, 0.4f },
            { 0.45f, 0.45f }, { 0.5f, 0.5f }, { 0.55f, 0.55f }, { 0.6f, 0.6f }, { 0.61666f, 0.61666f },
            { 0.63333f, 0.63333f }, { 0.65f, 0.65f }, { 0.66666f, 0.66666f }, { 0.68333f, 0.68333f },
            { 0.7f, 0.7f }, { 0.71666f, 0.71666f }, { 0.73333f, 0.73333f }, { 0.75f, 0.75f },
            { 0.76666f, 0.76666f }, { 0.78333f, 0.78333f }, { 0.8f, 0.8f },
        };
        float alpha_tbl[21] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.9166f, 0.8333f,
            0.75f, 0.6666f, 0.5833f, 0.5f, 0.4166f, 0.3333f, 0.25f, 0.1666f, 0.0833f, 0.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 21) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft4b_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4031;
        w->scale.x = 0.47f;
        w->scale.y = 0.47f;
        w->argb.a = 1.0f;
        w->u = 0.0f;
        w->v = 0.25f;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[10][2] = {
            { 0.47f, 0.47f }, { 0.47f, 0.47f }, { 0.735f, 0.735f }, { 1.0f, 1.0f }, { 1.16666f, 1.16666f },
            { 1.33333f, 1.33333f }, { 1.5f, 1.5f }, { 1.66666f, 1.66666f }, { 1.83333f, 1.83333f }, { 2.0f, 2.0f },
        };
        float alpha_tbl[10] = { 1.0f, 1.0f, 1.0f, 1.0f, 0.8333f, 0.6666f, 0.5f, 0.3333f, 0.1666f, 0.0f };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 10) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the dust of a fighter hitting the ground: two clouds, the second drawn over the fighter */
void ef_gr_hit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 2; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft0b_move;
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = 0;
        w->type = i;
        w->in_screen = 0;
        w->model_id = i + 112;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        if (i == 0) {
            w->obj_prio = 1;
            w->prio_level = -1;
        } else {
            w->prio_level = plw->prio_level + 2;
            w->obj_prio = plw->obj_prio + 2;
        }
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->land_pos + y;
        w->src_mode = 4;
        w->dst_mode = 5;
        w->scale = scale_tbl;
    }
}

/* the dust of a landing, its size by the fighter's weight */
void ef_gr_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 2; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft0b_move;
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = 1;
        w->type = i;
        w->in_screen = 0;
        w->type0 = pl_weight_tbl[plw->pl_type];
        w->model_id = i + 112;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        if (i == 0) {
            w->obj_prio = 1;
            w->prio_level = -1;
        } else {
            w->prio_level = plw->prio_level + 1;
            w->obj_prio = plw->obj_prio + 2;
        }
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 5;
        w->scale = scale_tbl;
    }
}

static void eft0b_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft0b_i(w);
        break;
    case 1:
        eft0b_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft0b_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x4011;
    w->scale.x = 0.4f;
    w->scale.y = 0.4f;
    if (w->id == 1) {
        switch (w->type0) {
        case 0:
            w->scale.x *= 0.35f;
            w->scale.y *= 0.35f;
            break;
        case 1:
            w->scale.x *= 0.5f;
            w->scale.y *= 0.5f;
            break;
        default:
            w->scale.x *= 0.65f;
            w->scale.y *= 0.65f;
            break;
        }
        w->disp_pos.yy.w.h += 10;
    }
}

static void eft0b_m(WORK *w)
{
    float scale_tbl[17][2] = {
        { 0.4f, 0.4f }, { 0.4f, 0.4f }, { 0.6f, 0.6f }, { 0.8f, 0.8f }, { 1.0f, 1.0f },
        { 1.16666f, 1.16666f }, { 1.33333f, 1.33333f }, { 1.5f, 1.5f }, { 1.5625f, 1.5625f },
        { 1.625f, 1.625f }, { 1.6875f, 1.6875f }, { 1.75f, 1.75f }, { 1.8125f, 1.8125f },
        { 1.875f, 1.875f }, { 1.9375f, 1.9375f }, { 2.0f, 2.0f }, { 2.0f, 2.0f },
    };
    float uv_tbl[17][2] = {
        { 0.0f, 0.0f }, { 0.0f, 0.0078125f }, { 0.0f, 0.015625f }, { 0.0f, 0.0234375f },
        { 0.0f, 0.03125f }, { 0.0f, 0.0390625f }, { 0.0f, 0.046875f }, { 0.0f, 0.0546875f },
        { 0.0f, 0.0625f }, { 0.0f, 0.0703125f }, { 0.0f, 0.078125f }, { 0.0f, 0.0859375f },
        { 0.0f, 0.09375f }, { 0.0f, 0.1015625f }, { 0.0f, 0.109375f }, { 0.0f, 0.1171875f },
        { 0.0f, 0.125f },
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    w->u = uv_tbl[w->timer0][0];
    w->v = uv_tbl[w->timer0][1];
    if (++w->timer0 == 17) {
        w->routine_0++;
    }
    if (w->id == 1) {
        switch (w->type0) {
        case 0:
            w->scale.x *= 0.35f;
            w->scale.y *= 0.35f;
            break;
        case 1:
            w->scale.x *= 0.5f;
            w->scale.y *= 0.5f;
            break;
        default:
            w->scale.x *= 0.65f;
            w->scale.y *= 0.65f;
            break;
        }
    }
}

/* the flash of an air guard */
void ef_aguard_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 2U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl0c[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->type = i;
        w->model_id = eft_mdl_tbl0c[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = plw->chr_dir;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

/* the ring that eft0d's flash sets off, facing the way mw does */
static void eft0c_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft0c_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = 1;
    w->model_id = 104;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->dir = mw->chr_dir;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft0c_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x11;
        w->scale.x = 2.0f;
        w->scale.y = 2.0f;
        w->scale.z = 1.0f;
        if (w->dir) {
            w->scale.x *= -1.0f;
        }
        break;
    case 1:
        w->model_id = w->timer0 / 2 + 104;
        if (++w->timer0 == 15) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft0d_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4001;
        w->model_id = 23;
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    case 1: {
        float uv_tbl[19][2] = {
            { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.03125f }, { 0.0f, 0.0625f }, { 0.0f, 0.0625f },
            { 0.0f, 0.0625f }, { 0.0f, 0.0625f }, { 0.0f, 0.0625f }, { 0.0f, 0.0625f }, { 0.0125f, 0.0625f },
            { 0.025f, 0.0625f }, { 0.0375f, 0.0625f }, { 0.05f, 0.0625f }, { 0.0625f, 0.0625f },
            { 0.075f, 0.0625f }, { 0.0875f, 0.0625f }, { 0.1f, 0.0625f }, { 0.1125f, 0.0625f },
            { 0.125f, 0.0625f },
        };

        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
        if (++w->timer0 == 19) {
            w->routine_0++;
        }
        if (w->timer0 == 3) {
            eft0c_set(w);
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft0e_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x31;
        w->argb.a = 0.0f;
        w->model_id = 24;
        w->scale.x = 2.0f;
        w->scale.y = 2.0f;
        w->scale.z = 1.0f;
        break;
    case 1: {
        float alpha_tbl[17] = {
            0.0f, 0.2f, 0.6f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.875f, 0.75f, 0.625f, 0.5f, 0.375f, 0.25f,
            0.125f, 0.0f,
        };

        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 17) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* A slash where a hit landed; a super's slashes flash instead. Sized like eft_hit_set's sparks. */
void eft_slhit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;
    unsigned int tmp;
    ATCK_TBL *at_tbl = plw->hit_adrs_buff;

    if (at_tbl->waz_kind == 2 && plw->pl_dead_vc == 1) {
        eft_sp_slhit_set(plw, x, y);
        return;
    }
    tmp = (Rnd() << 8) & 0xFF00;
    for (i = 0; i < 3U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl0f[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        if (at_tbl->waz_kind == 0) {
            w->id = 0;
            switch (at_tbl->sound_No) {
            case 0:
            case 3:
            case 6:
                w->type0 = 0;
                break;
            case 1:
            case 4:
            case 7:
                w->type0 = 1;
                break;
            case 2:
            case 5:
            case 8:
            default:
                w->type0 = 2;
                break;
            }
        } else {
            w->id = 1;
            w->type0 = 2;
        }
        w->type = i;
        w->model_id = eft_mdl_tbl0f[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->src_mode = 4;
        w->dst_mode = 1;
        if (i == 0 || i == 3) {
            w->turnang = tmp;
        }
        w->scale = scale_tbl;
    }
}

void ef_pslhitl_set(PLW *plw, short x, short y)
{
    ef_pslhit_set(plw, x, y, 0);
}

void ef_pslhitm_set(PLW *plw, short x, short y)
{
    ef_pslhit_set(plw, x, y, 1);
}

void ef_pslhith_set(PLW *plw, short x, short y)
{
    ef_pslhit_set(plw, x, y, 2);
}

/* a slash x, y from plw, small (type 0) to large (2) */
void ef_pslhit_set(PLW *plw, short x, short y, unsigned char type)
{
    WORK *w;
    char i;
    unsigned int tmp = (Rnd() << 8) & 0xFF00;

    for (i = 0; i < 3U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl0f[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = 0;
        switch (type) {
        case 0:
            w->type0 = 0;
            break;
        case 1:
            w->type0 = 1;
            break;
        case 2:
        default:
            w->type0 = 2;
            break;
        }
        w->type = i;
        w->model_id = eft_mdl_tbl0f[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 1;
        if (i == 0 || i == 3) {
            w->turnang = tmp;
        }
        w->scale = scale_tbl;
    }
}

/* the slash's afterglow, set off by eft10 at mw's place */
static void eft0f_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft0f_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = mw->id;
    w->type0 = mw->type0;
    w->model_id = 80;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft0f_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft0f_i(w);
        break;
    case 1:
        w->model_id = w->timer0 + 80;
        if (++w->timer0 == 22) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft0f_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x9;
    w->turnang = (Rnd() << 8) & 0xFF00;
    if (w->id == 1) {
        w->draw_type |= 0x4000;
        w->u = 0.125f;
        w->v = 0.0f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

static void eft10_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft10_i(w);
        break;
    case 1:
        eft10_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft10_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x19;
    w->turnang = (Rnd() << 8) & 0xFF00;
    if (w->id == 1) {
        w->draw_type |= 0x4000;
        w->u = 0.0f;
        w->v = 0.25f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

/* the slash: it flares, turning, then shrinks away; eft0f's afterglow comes on frame 4 */
static void eft10_m(WORK *w)
{
    float scale_tbl[11][2] = {
        { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.5f, 1.5f }, { 1.4f, 1.4f }, { 1.3f, 1.3f }, { 1.15f, 1.15f },
        { 1.0f, 1.0f }, { 0.8f, 0.8f }, { 0.6f, 0.6f }, { 0.4f, 0.4f }, { 0.2f, 0.2f },
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    w->turnang += 4915;
    if (++w->timer0 == 11) {
        w->routine_0++;
    }
    if (w->timer0 == 4) {
        eft0f_set(w);
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

static void eft11_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft11_i(w);
        break;
    case 1:
        eft11_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft11_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x4019;
    w->turnang = (Rnd() << 8) & 0xFF00;
    if (w->id) {
        w->u = 0.5f;
        w->v = 0.0f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

static void eft11_m(WORK *w)
{
    float scale_tbl[17][2] = {
        { 1.0f, 1.0f }, { 1.125f, 1.125f }, { 1.25f, 1.25f }, { 1.375f, 1.375f }, { 1.5f, 1.5f },
        { 1.625f, 1.625f }, { 1.75f, 1.75f }, { 1.875f, 1.857f }, { 2.0f, 2.0f }, { 2.125f, 2.125f },
        { 2.25f, 2.25f }, { 2.375f, 2.375f }, { 2.5f, 2.5f }, { 2.625f, 2.625f }, { 2.75f, 2.75f },
        { 2.875f, 2.875f }, { 3.0f, 3.0f },
    };
    float uv_tbl[17][2] = {
        { 0.0f, 0.0f }, { 0.0078125f, 0.0f }, { 0.015625f, 0.0f }, { 0.0234375f, 0.0f },
        { 0.03125f, 0.0f }, { 0.0390625f, 0.0f }, { 0.046875f, 0.0f }, { 0.0546875f, 0.0f },
        { 0.0625f, 0.0f }, { 0.0703125f, 0.0f }, { 0.078125f, 0.0f }, { 0.0859375f, 0.0f },
        { 0.09375f, 0.0f }, { 0.1015625f, 0.0f }, { 0.109375f, 0.0f }, { 0.1171875f, 0.0f },
        { 0.125f, 0.0f },
    };
    float uv_sp_tbl[17][2] = {
        { 0.5f, 0.0f }, { 0.5078125f, 0.0f }, { 0.515625f, 0.0f }, { 0.5234375f, 0.0f },
        { 0.53125f, 0.0f }, { 0.5390625f, 0.0f }, { 0.546875f, 0.0f }, { 0.5546875f, 0.0f },
        { 0.5625f, 0.0f }, { 0.5703125f, 0.0f }, { 0.578125f, 0.0f }, { 0.5859375f, 0.0f },
        { 0.59375f, 0.0f }, { 0.6015625f, 0.0f }, { 0.609375f, 0.0f }, { 0.6171875f, 0.0f },
        { 0.625f, 0.0f },
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    if (w->id == 0) {
        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
    } else {
        w->u = uv_sp_tbl[w->timer0][0];
        w->v = uv_sp_tbl[w->timer0][1];
    }
    if (++w->timer0 == 17) {
        w->routine_0++;
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

static void eft12_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft12_i(w);
        break;
    case 1: {
        float scale_tbl[11][2] = {
            { 0.7f, 1.0f }, { 0.7f, 1.0f }, { 1.5f, 0.9f }, { 2.0f, 0.825f }, { 2.5f, 0.75f }, { 2.75f, 0.525f },
            { 3.0f, 0.3f }, { 3.125f, 0.2375f }, { 3.25f, 0.175f }, { 3.375f, 0.1125f }, { 3.5f, 0.05f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
        switch (w->type0) {
        case 0:
            w->scale.x *= 0.5f;
            w->scale.y *= 0.5f;
            break;
        case 1:
            w->scale.x *= 0.75f;
            w->scale.y *= 0.75f;
            break;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft12_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x19;
    w->turnang = (Rnd() << 8) & 0xFF00;
    w->scale.x = 0.7f;
    w->scale.y = 1.0f;
    if (w->id == 1) {
        w->draw_type |= 0x4000;
        w->u = 0.0f;
        w->v = 0.125f;
    }
    switch (w->type0) {
    case 0:
        w->scale.x *= 0.5f;
        w->scale.y *= 0.5f;
        break;
    case 1:
        w->scale.x *= 0.75f;
        w->scale.y *= 0.75f;
        break;
    }
}

/* the flash and cry of a guard cancel */
void ef_gcancel_set(PLW *plw)
{
    short x = plw->grd_hit_mark_x;
    short y = plw->grd_hit_mark_y;
    WORK *w;
    char i;

    for (i = 0; i < 3U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        w->jmp_addr = eft_mv_tbl13[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->type = i;
        w->in_screen = 0;
        w->model_id = eft_mdl_tbl13[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
    CpSnd_cm_vo_Req(plw, 201);
}

/* a random turn, and one of three spark shapes */
inline static void eft13_shape(WORK *w)
{
    unsigned short rnd = Rnd();

    w->turnang = (rnd << 8) & 0xFF00;
    w->model_id = rnd % 3 + 77;
}

static void eft13_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x19;
        eft13_shape(w);
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        w->scale.x *= 6.0f;
        w->scale.y *= 6.0f;
        break;
    case 1: {
        float scale_tbl[6][2] = {
            { 0.5f, 0.5f }, { 0.5f, 0.5f }, { 0.75f, 0.75f }, { 1.0f, 1.0f }, { 0.85f, 0.85f }, { 0.7f, 0.7f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        eft13_shape(w);
        if (++w->timer0 == 6) {
            w->routine_0++;
        }
        w->scale.x *= 6.0f;
        w->scale.y *= 6.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft14_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 0.7f;
        w->scale.y = 0.7f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->scale.x *= 6.0f;
        w->scale.y *= 6.0f;
        break;
    case 1: {
        float scale_tbl[10][2] = {
            { 0.7f, 0.7f }, { 0.7f, 0.7f }, { 0.7875f, 0.7875f }, { 0.875f, 0.875f }, { 0.9625f, 0.9625f },
            { 1.05f, 1.05f }, { 1.1375f, 1.1375f }, { 1.225f, 1.225f }, { 1.3125f, 1.3125f }, { 1.4f, 1.4f },
        };
        float alpha_tbl[10] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.75f, 0.5f, 0.25f, 0.0f };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        /* 11 frames from 10-entry tables: the last reads past their end */
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
        w->scale.x *= 6.0f;
        w->scale.y *= 6.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft15_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->scale.x = 0.35f;
        w->scale.y = 0.35f;
        w->draw_type |= 0x19;
        w->turnang += 4915;
        w->scale.x *= 6.0f;
        w->scale.y *= 6.0f;
        break;
    case 1: {
        float scale_tbl[10][2] = {
            { 0.35f, 0.35f }, { 0.35f, 0.35f }, { 0.675f, 0.675f }, { 1.0f, 1.0f }, { 0.875f, 0.875f },
            { 0.75f, 0.75f }, { 0.625f, 0.625f }, { 0.5f, 0.5f }, { 0.375f, 0.375f }, { 0.28f, 0.28f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 10) {
            w->routine_0++;
        }
        w->scale.x *= 6.0f;
        w->scale.y *= 6.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the flash of a super art's start, x, y from plw; it lights the fighter up */
void ef_sp33_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;
    unsigned int tmp = (Rnd() << 8) & 0xFF00;

    plw->pl_color_chg = 1;
    for (i = 0; i < 3U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        w->jmp_addr = eft_mv_tbl18[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->type = i;
        w->model_id = eft_mdl_tbl18[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos = pos_tbl;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->chr_dir = 0;
        w->src_mode = 4;
        w->dst_mode = 1;
        if (i == 0 || i == 3) {
            w->turnang = tmp;
        }
        w->scale = scale_tbl;
    }
    CpSnd_cm_vo_Req(plw, 182);
}

static void eft18_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x19;
        w->scale.x = 0.4f;
        w->scale.y = 0.4f;
        if (w->type) {
            w->turnang = 0x4000;
        } else {
            w->turnang = 0;
        }
        w->model_id = 71;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[11][2] = {
            { 0.4f, 0.4f }, { 0.4f, 0.4f }, { 0.35f, 0.55f }, { 0.3f, 0.7f }, { 0.2625f, 0.775f },
            { 0.225f, 0.85f }, { 0.1875f, 0.925f }, { 0.15f, 1.0f }, { 0.1166f, 1.0666f }, { 0.0833f, 1.1333f },
            { 0.05f, 1.2f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft19_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x11;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->model_id = 7;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[11][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.125f, 1.125f }, { 1.25f, 1.25f }, { 1.2625f, 1.2625f },
            { 1.275f, 1.275f }, { 1.2875f, 1.2875f }, { 1.3f, 1.3f }, { 0.9333f, 0.9333f }, { 0.5666f, 0.5666f },
            { 0.2f, 0.2f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the flash behind a super move, x, y from plw; exflag picks its colour and the fighter's tint */
void ef_vesex_set(PLW *plw, short x, short y, short exflag)
{
    WORK *w;
    char i;

    plw->pl_color_chg = exflag + 1;
    for (i = 0; i < 4U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl1b[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->type = i;
        w->model_id = eft_mdl_tbl1b[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->id = exflag;
        w->pos = pos_tbl;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->chr_dir = 0;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft1b_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft1b_i(w);
        break;
    case 1:
        eft1b_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft1b_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x431;
    w->scale.x = 0.5f;
    w->scale.y = 1.0f;
    if (w->id == 0) {
        w->argb.a = 1.0f;
        w->argb.b = 1.0f;
        w->argb.g = 0.8745098f;
        w->argb.r = 0.0f;
    } else {
        w->argb.a = 1.0f;
        w->argb.b = 0.49803922f;
        w->argb.g = 0.88235295f;
        w->argb.r = 1.0f;
    }
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
}

/* the flash, throwing sparks on frames 5 and 9; with exflag its colour shifts from yellow to pink */
static void eft1b_m(WORK *w)
{
    float scale_tbl[12][2] = {
        { 0.5f, 1.0f }, { 0.5f, 1.0f }, { 0.65f, 0.95f }, { 0.8f, 0.9f }, { 0.95f, 0.85f }, { 1.1f, 0.8f },
        { 1.25f, 0.675f }, { 1.4f, 0.55f }, { 1.55f, 0.425f }, { 1.7f, 0.3f }, { 1.85f, 0.175f }, { 2.0f, 0.05f },
    };
    float col_tbl[12][2] = {
        { 1.0f, 0.49803922f }, { 1.0f, 0.49803922f }, { 0.9247059f, 0.5482353f }, { 0.8494118f, 0.5984314f },
        { 0.77411765f, 0.6486274f }, { 0.6988235f, 0.6988235f }, { 0.62352943f, 0.7490196f }, { 0.5482353f, 0.7992157f },
        { 0.47294116f, 0.8494118f }, { 0.39764705f, 0.89960784f }, { 0.32235292f, 0.9498039f }, { 0.24705882f, 1.0f },
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    if (w->id == 1) {
        w->argb.g = col_tbl[w->timer0][0];
        w->argb.b = col_tbl[w->timer0][1];
    }
    if (w->timer0 == 5) {
        pul_set1f_w(w);
    }
    if (w->timer0 == 9) {
        pul_set1f_w(w);
    }
    if (++w->timer0 == 12) {
        w->routine_0++;
    }
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
}

static void eft1c_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft1c_i(w);
        break;
    case 1: {
        float scale_tbl[12][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.5f, 1.5f }, { 2.0f, 2.0f }, { 2.1f, 2.1f }, { 2.2f, 2.2f },
            { 1.8976f, 1.8976f }, { 1.5934f, 1.5934f }, { 1.2901f, 1.2901f }, { 0.9868f, 0.9868f },
            { 0.6835f, 0.6835f }, { 0.38f, 0.38f },
        };
        float col_tbl[12][2] = {
            { 1.0f, 0.49803922f }, { 1.0f, 0.49803922f }, { 0.9247059f, 0.5482353f }, { 0.8494118f, 0.5984314f },
            { 0.77411765f, 0.6486274f }, { 0.6988235f, 0.6988235f }, { 0.62352943f, 0.7490196f }, { 0.5482353f, 0.7992157f },
            { 0.47294116f, 0.8494118f }, { 0.39764705f, 0.89960784f }, { 0.32235292f, 0.9498039f }, { 0.24705882f, 1.0f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (w->id == 1) {
            w->argb.g = col_tbl[w->timer0][0];
            w->argb.b = col_tbl[w->timer0][1];
        }
        if (++w->timer0 == 12) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft1c_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x431;
    w->scale.x = 1.0f;
    w->scale.y = 1.0f;
    if (w->id == 0) {
        w->argb.a = 1.0f;
        w->argb.b = 1.0f;
        w->argb.g = 0.8745098f;
        w->argb.r = 0.0f;
    } else {
        w->argb.a = 1.0f;
        w->argb.b = 0.49803922f;
        w->argb.g = 0.88235295f;
        w->argb.r = 1.0f;
    }
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
}

static void eft1d_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x11;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[12][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.5f, 1.5f }, { 2.0f, 2.0f }, { 2.1f, 2.1f }, { 2.2f, 2.2f },
            { 1.8976f, 1.8976f }, { 1.5934f, 1.5934f }, { 1.2901f, 1.2901f }, { 0.9868f, 0.9868f },
            { 0.6835f, 0.6835f }, { 0.38f, 0.38f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 12) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft1e_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft1e_i(w);
        break;
    case 1:
        eft1e_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft1e_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x4439;
    w->scale.x = 0.6f;
    w->scale.y = 0.3f;
    w->u = 0.25f;
    w->v = 0.125f;
    if (w->id == 0) {
        w->argb.a = 1.0f;
        w->argb.b = 1.0f;
        w->argb.g = 0.8745098f;
        w->argb.r = 0.0f;
    } else {
        w->argb.a = 1.0f;
        w->argb.b = 0.49803922f;
        w->argb.g = 0.88235295f;
        w->argb.r = 1.0f;
    }
    w->turnang = 0x1500;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
}

static void eft1e_m(WORK *w)
{
    float scale_tbl[32][2] = {
        { 0.6f, 0.3f }, { 0.6f, 0.3f }, { 0.7166f, 0.3583f }, { 0.8332f, 0.4166f }, { 0.9498f, 0.4749f },
        { 1.0664f, 0.5332f }, { 1.183f, 0.5915f }, { 1.2996f, 0.6498f }, { 1.4162f, 0.7081f }, { 1.5328f, 0.7664f },
        { 1.6494f, 0.8247f }, { 1.766f, 0.883f }, { 1.8826f, 0.9413f }, { 2.0f, 1.0f }, { 2.0111f, 1.0055f },
        { 2.0222f, 1.011f }, { 2.0333f, 1.0165f }, { 2.0444f, 1.022f }, { 2.0555f, 1.0275f }, { 2.0666f, 1.033f },
        { 2.0777f, 1.0385f }, { 2.0888f, 1.044f }, { 2.0999f, 1.0495f }, { 2.111f, 1.055f }, { 2.1221f, 1.0605f },
        { 2.1332f, 1.066f }, { 2.1443f, 1.0715f }, { 2.1554f, 1.077f }, { 2.1665f, 1.0825f }, { 2.1776f, 1.088f },
        { 2.1887f, 1.0935f }, { 2.2f, 1.1f },
    };
    float uv_tbl[32][2] = {
        { 0.25f, 0.125f }, { 0.25f, 0.125f }, { 0.25f, 0.127f }, { 0.25f, 0.129f }, { 0.25f, 0.131f },
        { 0.25f, 0.133f }, { 0.25f, 0.135f }, { 0.255f, 0.1371f }, { 0.26f, 0.1392f }, { 0.265f, 0.1413f },
        { 0.27f, 0.1434f }, { 0.275f, 0.1455f }, { 0.28f, 0.1476f }, { 0.285f, 0.1497f }, { 0.29f, 0.1518f },
        { 0.295f, 0.1539f }, { 0.3f, 0.156f }, { 0.305f, 0.1581f }, { 0.31f, 0.1602f }, { 0.315f, 0.1623f },
        { 0.32f, 0.1644f }, { 0.325f, 0.1665f }, { 0.33f, 0.1686f }, { 0.335f, 0.1707f }, { 0.34f, 0.1728f },
        { 0.345f, 0.1749f }, { 0.35f, 0.177f }, { 0.355f, 0.1791f }, { 0.36f, 0.1812f }, { 0.365f, 0.1833f },
        { 0.37f, 0.1854f }, { 0.375f, 0.1875f },
    };
    float col_tbl[32][3] = {
        { 1.0f, 0.49803922f, 1.0f }, { 1.0f, 0.49803922f, 1.0f }, { 0.90588236f, 0.56078434f, 1.0f },
        { 0.80784315f, 0.62352943f, 1.0f }, { 0.7176471f, 0.6862745f, 1.0f }, { 0.62352943f, 0.7490196f, 1.0f },
        { 0.5294118f, 0.8117647f, 1.0f }, { 0.43529412f, 0.8745098f, 1.0f }, { 0.34117648f, 0.9372549f, 1.0f },
        { 0.24705882f, 1.0f, 1.0f }, { 0.27215686f, 1.0f, 1.0f }, { 0.29725492f, 1.0f, 1.0f },
        { 0.32235292f, 1.0f, 1.0f }, { 0.34745097f, 1.0f, 1.0f }, { 0.37254903f, 1.0f, 1.0f },
        { 0.39764705f, 1.0f, 1.0f }, { 0.4227451f, 1.0f, 1.0f }, { 0.44784313f, 1.0f, 1.0f },
        { 0.47294116f, 1.0f, 1.0f }, { 0.49803922f, 1.0f, 1.0f }, { 0.49803922f, 1.0f, 0.9166667f },
        { 0.49803922f, 1.0f, 0.8333333f }, { 0.49803922f, 1.0f, 0.75f }, { 0.49803922f, 1.0f, 0.6666667f },
        { 0.49803922f, 1.0f, 0.5833333f }, { 0.49803922f, 1.0f, 0.5f }, { 0.49803922f, 1.0f, 0.41666666f },
        { 0.49803922f, 1.0f, 0.33333334f }, { 0.49803922f, 1.0f, 0.25f }, { 0.49803922f, 1.0f, 0.16666667f },
        { 0.49803922f, 1.0f, 0.083333336f }, { 0.49803922f, 1.0f, 0.0f },
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    w->u = uv_tbl[w->timer0][0];
    w->v = uv_tbl[w->timer0][1];
    if (w->id == 0) {
        w->argb.a = col_tbl[w->timer0][2];
    } else {
        w->argb.g = col_tbl[w->timer0][0];
        w->argb.b = col_tbl[w->timer0][1];
        w->argb.a = col_tbl[w->timer0][2];
    }
    if (++w->timer0 == 32) {
        w->routine_0++;
    }
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
}

/* a spark from the super flash mw */
static void pul_set1f_w(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft1f_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = mw->id;
    w->model_id = 9;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = mw->chr_dir;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft1f_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft1f_i(w);
        break;
    case 1: {
        float scale_tbl[16][2] = {
            { 0.5f, 0.5f }, { 0.5f, 0.5f }, { 0.5833f, 0.5833f }, { 0.6666f, 0.6666f }, { 0.7499f, 0.7499f },
            { 0.8332f, 0.8332f }, { 0.9165f, 0.9165f }, { 1.0f, 1.0f }, { 1.025f, 1.025f }, { 1.05f, 1.05f },
            { 1.075f, 1.075f }, { 1.1f, 1.1f }, { 1.125f, 1.125f }, { 1.15f, 1.15f }, { 1.175f, 1.175f },
            { 1.2f, 1.2f },
        };
        float col_tbl[16][3] = {
            { 0.24705882f, 1.0f, 1.0f }, { 0.24705882f, 1.0f, 1.0f }, { 0.28862745f, 1.0f, 1.0f },
            { 0.33019605f, 1.0f, 1.0f }, { 0.37176472f, 1.0f, 1.0f }, { 0.41333333f, 1.0f, 1.0f },
            { 0.45490196f, 1.0f, 1.0f }, { 0.49803922f, 1.0f, 1.0f }, { 0.49803922f, 1.0f, 0.875f },
            { 0.49803922f, 1.0f, 0.75f }, { 0.49803922f, 1.0f, 0.625f }, { 0.49803922f, 1.0f, 0.5f },
            { 0.49803922f, 1.0f, 0.375f }, { 0.49803922f, 1.0f, 0.25f }, { 0.49803922f, 1.0f, 0.125f },
            { 0.49803922f, 1.0f, 0.0f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (w->id == 0) {
            w->argb.a = col_tbl[w->timer0][2];
        } else {
            w->argb.g = col_tbl[w->timer0][0];
            w->argb.b = col_tbl[w->timer0][1];
            w->argb.a = col_tbl[w->timer0][2];
        }
        if (++w->timer0 == 16) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft1f_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x439;
    w->scale.x = 0.5f;
    w->scale.y = 0.5f;
    if (w->id == 0) {
        w->argb.a = 1.0f;
        w->argb.b = 1.0f;
        w->argb.g = 0.8745098f;
        w->argb.r = 0.0f;
    } else {
        w->argb.a = 1.0f;
        w->argb.b = 1.0f;
        w->argb.g = 0.24705882f;
        w->argb.r = 1.0f;
    }
    w->turnang = (Rnd() << 8) & 0xFF00;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
}

/* the glow of a fighter levelling up: eft20 sends up its rings and sparks */
void ef_lvup_set(PLW *plw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft20_move;
    w->pl_type = plw->pl_type;
    w->pl_no = plw->pl_id;
    w->draw_type = 16;
    w->model_id = 0;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = (WORK *)plw;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + 8;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
    CpSnd_cm_vo_Req(plw, 178);
}

/* For 2 seconds a glow every 6 frames; in the first, a ring every 8 and two sparks every 16.
   routine_2 and routine_3 are a random phase for their places. A shake_type 6 ends it. */
static void eft20_move(WORK *w)
{
    if (special_req_ck()) {
        return;
    }
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->timer0 = 0;
        w->in_screen = 0;
        w->routine_2 = Rnd();
        w->routine_3 = (w->routine_2 & 0xF0) >> 4;
        w->routine_3 %= 3;
        w->routine_2 &= 0xF;
        if (scroll_work.shake_type == 6) {
            w->routine_0 = 2;
        }
        break;
    case 1:
        if (w->timer0 <= 60) {
            if ((w->timer0 & 7) == 0) {
                ef_lvup_sub_set(w, 0);
            }
            if ((w->timer0 & 15) == 0) {
                ef_lvup_sub_set(w, 2);
                ef_lvup_sub_set(w, 3);
            }
        }
        if (w->timer0 % 6 == 0) {
            ef_lvup_sub_set(w, 1);
        }
        if (++w->timer0 > 120) {
            w->routine_0++;
        }
        if (scroll_work.shake_type == 6) {
            w->routine_0 = 2;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* one part of mw's level-up: 0 a ring, 1 a glow, 2 and 3 a spark behind and in front of the fighter */
static void ef_lvup_sub_set(WORK *mw, unsigned int type)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    switch (type) {
    case 0:
        w->jmp_addr = eft21_move;
        w->model_id = 13;
        w->id = 0;
        break;
    case 1:
        w->jmp_addr = eft22_move;
        w->model_id = 14;
        w->id = 0;
        break;
    case 2:
        w->jmp_addr = eft23_move;
        w->model_id = 112;
        w->id = 0;
        break;
    case 3:
        w->jmp_addr = eft23_move;
        w->model_id = 113;
        w->id = 1;
        break;
    }
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->timer1 = mw->timer0;
    w->routine_2 = mw->routine_2;
    w->routine_3 = mw->routine_3;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft21_move(WORK *w)
{
    static short pos_tbl[3][2] = { { -32, 32 }, { 0, 24 }, { 32, 16 } };

    if (special_req_ck()) {
        return;
    }
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x11;
        w->scale.x = 1.0f;
        w->scale.y = 0.2f;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->disp_pos.xx.w.h += pos_tbl[(w->routine_2 + w->timer1 / 8) % 3][0];
        w->disp_pos.yy.w.h += pos_tbl[(w->routine_2 + w->timer1 / 8) % 3][1];
        if (scroll_work.shake_type == 6) {
            w->routine_0 = 2;
        }
        break;
    case 1: {
        float scale_tbl[21][2] = {
            { 1.0f, 0.2f }, { 1.0f, 0.2f }, { 0.95f, 0.2947f }, { 0.9f, 0.3894f }, { 0.85f, 0.4841f },
            { 0.8f, 0.5788f }, { 0.75f, 0.6735f }, { 0.7f, 0.7682f }, { 0.65f, 0.8629f }, { 0.6f, 0.9576f },
            { 0.55f, 1.0523f }, { 0.5f, 1.147f }, { 0.45f, 1.2417f }, { 0.4f, 1.3364f }, { 0.35f, 1.4311f },
            { 0.3f, 1.5258f }, { 0.25f, 1.6205f }, { 0.2f, 1.7152f }, { 0.15f, 1.8099f }, { 0.1f, 1.9046f },
            { 0.05f, 2.0f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 21) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        if (scroll_work.shake_type == 6) {
            w->routine_0 = 2;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft22_move(WORK *w)
{
    if (special_req_ck()) {
        return;
    }
    switch (w->routine_0) {
    case 0:
        eft22_i(w);
        break;
    case 1:
        eft22_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* a glow somewhere on the fighter, half the time in front of it */
static void eft22_i(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;
    static short pos_tbl[16][2] = {
        { -16, 96 }, { 16, 64 }, { 32, 128 }, { -32, 32 }, { -16, 128 }, { 16, 32 }, { -32, 96 }, { 32, 64 },
        { -16, 64 }, { 16, 96 }, { 32, 32 }, { -32, 128 }, { 32, 96 }, { -32, 64 }, { 16, 128 }, { -16, 32 },
    };

    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x11;
    w->scale.x = 0.4f;
    w->scale.y = 0.4f;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + pos_tbl[(w->routine_2 + w->timer1 / 6) & 15][0];
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + pos_tbl[(w->routine_2 + w->timer1 / 6) & 15][1];
    if (Rnd() & 1) {
        w->obj_prio = plw->obj_prio + 2;
        w->prio_level = plw->prio_level + 1;
    }
    if (scroll_work.shake_type == 6) {
        w->routine_0 = 2;
    }
}
/* the spark swells, then shrinks away */
inline static void eft22_m(WORK *w)
{
    float scale_tbl[8][2] = {
        { 0.4f, 0.4f }, { 0.4f, 0.4f }, { 0.6f, 0.6f }, { 0.48f, 0.48f }, { 0.36f, 0.36f }, { 0.24f, 0.24f },
        { 0.12f, 0.12f }, { 0.0f, 0.0f },
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    if (++w->timer0 == 8) {
        w->routine_0++;
    }
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    if (scroll_work.shake_type == 6) {
        w->routine_0 = 2;
    }
}

static void eft23_move(WORK *w)
{
    if (special_req_ck()) {
        return;
    }
    switch (w->routine_0) {
    case 0:
        eft23_i(w);
        break;
    case 1: {
        float scale_tbl[32][2] = {
            { 0.2f, 0.2f }, { 0.2f, 0.2f }, { 0.3f, 0.3f }, { 0.4f, 0.4f }, { 0.5f, 0.5f }, { 0.525f, 0.525f },
            { 0.55f, 0.55f }, { 0.575f, 0.575f }, { 0.6f, 0.6f }, { 0.625f, 0.625f }, { 0.65f, 0.65f },
            { 0.675f, 0.675f }, { 0.7f, 0.7f }, { 0.725f, 0.725f }, { 0.75f, 0.75f }, { 0.7647f, 0.7647f },
            { 0.77941f, 0.77941f }, { 0.79411f, 0.79411f }, { 0.80882f, 0.80882f }, { 0.82352f, 0.82352f },
            { 0.83823f, 0.83823f }, { 0.85294f, 0.85294f }, { 0.86764f, 0.86764f }, { 0.88235f, 0.88235f },
            { 0.89705f, 0.89705f }, { 0.91176f, 0.91176f }, { 0.92647f, 0.92647f }, { 0.94117f, 0.94117f },
            { 0.95588f, 0.95588f }, { 0.97058f, 0.97058f }, { 0.98529f, 0.98529f }, { 1.0f, 1.0f },
        };
        float uv_tbl[33][2] = {
            { 0.125f, 0.0f }, { 0.125f, 0.0f }, { 0.125f, 0.00416f }, { 0.125f, 0.00833f }, { 0.125f, 0.0125f },
            { 0.125f, 0.01666f }, { 0.125f, 0.02083f }, { 0.125f, 0.025f }, { 0.125f, 0.02916f },
            { 0.125f, 0.03333f }, { 0.125f, 0.0375f }, { 0.125f, 0.04166f }, { 0.125f, 0.04583f }, { 0.125f, 0.05f },
            { 0.125f, 0.05416f }, { 0.125f, 0.05833f }, { 0.125f, 0.0625f }, { 0.125f, 0.06666f },
            { 0.125f, 0.07083f }, { 0.125f, 0.075f }, { 0.125f, 0.07916f }, { 0.125f, 0.08333f }, { 0.125f, 0.0875f },
            { 0.125f, 0.09166f }, { 0.125f, 0.09583f }, { 0.125f, 0.1f }, { 0.125f, 0.10416f }, { 0.125f, 0.10833f },
            { 0.125f, 0.1125f }, { 0.125f, 0.11666f }, { 0.125f, 0.12083f }, { 0.125f, 0.125f }, { 0.125f, 0.125f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
        if (++w->timer0 == 32) {
            w->routine_0++;
        }
        if (scroll_work.shake_type == 6) {
            w->routine_0 = 2;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft23_i(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;

    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x4011;
    w->u = 0.125f;
    w->v = 0.0f;
    w->scale.x = 0.2f;
    w->scale.y = 0.2f;
    if (w->id == 0) {
        w->obj_prio = 1;
        w->prio_level = -1;
    } else {
        w->prio_level = plw->prio_level + 1;
        w->obj_prio = plw->obj_prio + 2;
    }
    if (scroll_work.shake_type == 6) {
        w->routine_0 = 2;
    }
}

/* a super move's start: its flash, with an afterimage */
void pl_spcom_ef(PLW *plw, short x, short y)
{
    pl_spcom_ef2(plw, x, y);
    ef_zanzo_set(plw, 0);
}

/* a super move's start: the flash and cry of the fighter's game style */
void pl_spcom_ef2(PLW *plw, short x, short y)
{
    switch (plw->pl_game_type) {
    case 0:
    case 6:
        ef_spcomSF2_set(plw, x, y);
        CpSnd_cm_vo_Req(plw, 180);
        break;
    case 2:
        ef_spcomSF3_set(plw, x, y);
        CpSnd_cm_vo_Req(plw, 181);
        break;
    case 4:
        ef_spcomWZD_set(plw, x, y);
        CpSnd_cm_vo_Req(plw, 179);
        break;
    case 5:
        ef_spcomING_set(plw, x, y);
        CpSnd_cm_vo_Req(plw, 180);
        break;
    case 1:
        ef_spcomSFZ_set(plw, x, y);
        CpSnd_cm_vo_Req(plw, 176);
        break;
    }
    ef_spstart_set(plw, x, y);
}

/* the SFZ style's flash: a spinning ring that throws out two more */
void ef_spcomSFZ_set(PLW *plw, short x, short y)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft24_move;
    w->pl_type = plw->pl_type;
    w->pl_no = plw->pl_id;
    w->draw_type = 16;
    w->model_id = 16;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = (WORK *)plw;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* The ring shrinks as it spins and its texture scrolls. On frame 10 it sets off eft25's ring,
   and eft26's flashes every 4 frames to frame 30. */
static void eft24_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft24_i(w);
        break;
    case 1:
        if (w->timer0 == 10) {
            eft25_set(w);
        }
        if (w->timer0 >= 10 && w->timer0 < 30 && (w->timer0 - 10) % 4 == 0) {
            eft26_set(w);
        }
        w->scale.x -= w->speed.x;
        w->scale.y -= w->speed.x;
        w->u += w->speed.y;
        w->turnang = w->turnang - w->rate_x;
        if (++w->timer0 > 60) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft24_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x4019;
    w->u = 0.0f;
    w->v = 0.0f;
    w->scale.x = 1.0f;
    w->scale.y = 1.0f;
    w->speed.x = 0.005f;
    w->speed.y = 0.01f;
    w->turnang = 0;
    w->rate_x = 109;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    w->speed.x *= 3.0f;
}

static void eft25_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft25_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->model_id = 17;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft25_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4019;
        w->u = 0.0f;
        w->v = 0.0f;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->speed.y = 0.01f;
        w->turnang = 0;
        w->rate_x = 72;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1:
        w->u += w->speed.y;
        w->turnang = w->turnang - w->rate_x;
        if (++w->timer0 > 60) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft26_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft26_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->model_id = 26;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft26_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.a = 1.0f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        break;
    case 1: {
        float scale_tbl[12][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.1f, 1.1f }, { 1.2f, 1.2f }, { 1.3f, 1.3f }, { 1.4f, 1.4f },
            { 1.5f, 1.5f }, { 1.6f, 1.6f }, { 1.7f, 1.7f }, { 1.8f, 1.8f }, { 1.9f, 1.9f }, { 2.0f, 2.0f },
        };
        float alpha_tbl[12] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.84f, 0.68f, 0.52f, 0.36f, 0.2f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 12) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the SF2 style's flash: eft27 throws out its rings and sparks */
void ef_spcomSF2_set(PLW *plw, short x, short y)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft27_move;
    w->pl_type = plw->pl_type;
    w->pl_no = plw->pl_id;
    w->draw_type = 16;
    w->model_id = 0;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = (WORK *)plw;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* For 50 frames a ring every 6 frames and a flash every 8. */
static void eft27_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 0;
        break;
    case 1:
        if (w->timer0 % 6 == 0) {
            eft28_set(w);
        }
        if ((w->timer0 & 7) == 0) {
            eft29_set(w);
        }
        if (++w->timer0 > 50) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft28_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft28_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->model_id = 26;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft28_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        w->argb.a = 1.0f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[12][2] = {
            { 0.5f, 0.5f }, { 0.5f, 0.5f }, { 0.55f, 0.55f }, { 0.6f, 0.6f }, { 0.65f, 0.65f }, { 0.7f, 0.7f },
            { 0.75f, 0.75f }, { 0.8f, 0.8f }, { 0.85f, 0.85f }, { 0.9f, 0.9f }, { 0.95f, 0.95f }, { 1.0f, 1.0f },
        };
        float alpha_tbl[12] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.84f, 0.68f, 0.52f, 0.36f, 0.2f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 12) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft29_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft29_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->model_id = 6;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft29_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.2f;
        w->scale.y = 1.2f;
        w->argb.a = 0.2f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[17][2] = {
            { 1.2f, 1.2f }, { 1.2f, 1.2f }, { 1.13f, 1.13f }, { 1.06f, 1.06f }, { 1.0f, 1.0f }, { 0.93f, 0.93f },
            { 0.86f, 0.86f }, { 0.8f, 0.8f }, { 0.73f, 0.73f }, { 0.66f, 0.66f }, { 0.6f, 0.6f }, { 0.53f, 0.53f },
            { 0.46f, 0.46f }, { 0.4f, 0.4f }, { 0.33f, 0.33f }, { 0.26f, 0.26f }, { 0.2f, 0.2f },
        };
        float alpha_tbl[17] = {
            0.2f, 0.33f, 0.46f, 0.6f, 0.73f, 0.86f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 17) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the SF3 style's flash: eft2a sets off its rings and beams */
void ef_spcomSF3_set(PLW *plw, short x, short y)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft2a_move;
    w->pl_type = plw->pl_type;
    w->pl_no = plw->pl_id;
    w->draw_type = 16;
    w->model_id = 0;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = (WORK *)plw;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft2a_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 0;
        break;
    case 1:
        eft2a_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft2a_m(WORK *w)
{
    switch (w->timer0) {
    case 1:
        eft2b_set(w, 0);
        break;
    case 3:
        eft2c_set(w, 0);
        break;
    case 6:
        eft2b_set(w, 1);
        break;
    case 9:
        eft2c_set(w, 1);
        break;
    case 12:
        eft2b_set(w, 2);
        break;
    case 28:
        eft2def_set(w, 0);
        break;
    case 36:
        eft2def_set(w, 1);
        break;
    }
    if (++w->timer0 > 52) {
        w->routine_0++;
    }
}

static void eft2b_set(WORK *mw, char id)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft2b_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = id;
    w->model_id = 74;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* a ring that fades in as it shrinks away, over timer1 frames */
static void eft2b_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.a = 0.1f;
        w->speed.x = 0.0625f;
        w->speed.y = 0.14999999f;
        w->timer1 = 17;
        w->turnang = (Rnd() << 8) & 0xFF00;
        break;
    case 1:
        if (w->argb.a != 1.0f) {
            w->argb.a += w->speed.y;
            if (w->argb.a >= 1.0f) {
                w->argb.a = 1.0f;
            }
        }
        w->scale.x -= w->speed.x;
        if (w->scale.x <= 0.0f) {
            w->scale.x = 0.0f;
        }
        w->scale.y = w->scale.x;
        if (++w->timer0 == w->timer1) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft2c_set(WORK *mw, char id)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft2c_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = id;
    w->model_id = 75;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* a ring that fades in as it shrinks away, over timer1 frames */
static void eft2c_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.a = 0.1f;
        w->speed.x = 0.07692308f;
        w->speed.y = 0.14999999f;
        w->timer1 = 14;
        w->turnang = (Rnd() << 8) & 0xFF00;
        break;
    case 1:
        if (w->argb.a != 1.0f) {
            w->argb.a += w->speed.y;
            if (w->argb.a >= 1.0f) {
                w->argb.a = 1.0f;
            }
        }
        w->scale.x -= w->speed.x;
        if (w->scale.x <= 0.0f) {
            w->scale.x = 0.0f;
        }
        w->scale.y = w->scale.x;
        if (++w->timer0 == w->timer1) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* The beams: eft2d and eft2e across the screen (id 0) or up it (id 1), from mw's place; eft2f on it. */
static void eft2def_set(WORK *mw, char id)
{
    WORK *w;
    int i;

    for (i = 0; i < 3; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        switch (i) {
        case 0:
            w->jmp_addr = eft2d_move;
            w->model_id = 114;
            break;
        case 1:
            w->jmp_addr = eft2e_move;
            w->model_id = 115;
            break;
        case 2:
            w->jmp_addr = eft2f_move;
            w->model_id = 25;
            break;
        }
        w->pl_type = mw->pl_type;
        w->pl_no = mw->pl_no;
        w->draw_type = 16;
        w->id = id;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->master_add = mw->master_add;
        w->pos = pos_tbl;
        w->obj_prio = 1;
        w->prio_level = -1;
        if (i == 2) {
            w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
            w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
        } else if (w->id == 0) {
            w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
            w->disp_pos.yy.w.h = scroll_work.pos.yy.w.h + 96;
        } else {
            w->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
            w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
        }
        w->chr_dir = 0;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft2d_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4019;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->u = 0.0f;
        w->v = 0.0f;
        if (w->id) {
            w->turnang = 0x4000;
        }
        break;
    case 1: {
        float scale_tbl[9][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 0.875f, 0.875f }, { 0.75f, 0.75f }, { 0.602f, 0.8f }, { 0.454f, 0.85f },
            { 0.306f, 0.9f }, { 0.158f, 0.95f }, { 0.01f, 1.0f },
        };
        float uv_tbl[9][2] = {
            { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.1875f }, { 0.0f, 0.2125f }, { 0.0f, 0.2375f },
            { 0.0f, 0.2625f }, { 0.0f, 0.2875f }, { 0.0f, 0.3125f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft2e_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.a = 1.0f;
        if (w->id) {
            w->turnang = 0x4000;
        }
        break;
    case 1: {
        float scale_tbl[13][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 0.98181f, 1.00909f }, { 0.98363f, 1.01818f }, { 0.94545f, 1.02727f },
            { 0.92727f, 1.03636f }, { 0.90909f, 1.04545f }, { 0.8909f, 1.05454f }, { 0.87272f, 1.06363f },
            { 0.85454f, 1.07272f }, { 0.83636f, 1.08181f }, { 0.81818f, 1.0909f }, { 0.8f, 1.1f },
        };
        float alpha_tbl[13] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.83333f, 0.66666f, 0.5f, 0.33333f, 0.16666f, 0.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 13) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft2f_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x19;
        w->scale.x = 3.0f;
        w->scale.y = 3.0f;
        if (w->id) {
            w->turnang = 0x4000;
        }
        break;
    case 1: {
        float scale_tbl[7][2] = {
            { 3.0f, 3.0f }, { 3.0f, 3.0f }, { 4.5f, 4.5f }, { 6.0f, 6.0f }, { 4.8f, 4.8f }, { 3.6f, 3.6f },
            { 2.4f, 2.4f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 7) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the ING style's flash: two glows that turn opposite ways, a ring and a burst */
void ef_spcomING_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 4U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl30[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = i;
        w->model_id = eft_mdl_tbl30[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft30_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft30_i(w);
        break;
    case 1:
        eft30_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft30_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x39;
    w->argb.a = 0.8f;
    w->scale.x = 0.2f;
    w->scale.y = 0.2f;
    w->speed.x = 0.033333335f;
    w->speed.y = 0.04f;
    w->turnang = 0;
    w->rate_x = 3641;
    if (w->id) {
        w->scale.x = 0.32f;
        w->scale.y = 0.32f;
        w->speed.x = 0.0011111133f;
        w->speed.y = 0.08f;
        w->turnang = 5461;
        w->rate_x = 1820;
    }
    w->rate_x /= 60;
    w->routine_1 = 0;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    w->speed.x *= 3.0f;
}

/* The glow grows in three steps of speed and fades from frame 20 (id 1: 30), turning
   right (id 1: left). On frame 10 glow 0 sets off the burst. */
static void eft30_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 10) {
            w->routine_1++;
            w->speed.x = 0.08f;
            if (w->id) {
                w->speed.x = 0.174f;
            }
            w->speed.x *= 3.0f;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 15) {
            w->routine_1++;
            w->speed.x = 0.036f;
            if (w->id) {
                w->speed.x = -0.008000002f;
            }
            w->speed.x *= 3.0f;
        }
        break;
    case 3:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->id == 0) {
        if (w->timer0 >= 20 && w->argb.a != 0.0f) {
            w->argb.a -= w->speed.y;
            if (w->argb.a <= 0.0f) {
                w->argb.a = 0.0f;
            }
        }
    } else if (w->timer0 >= 30 && w->argb.a != 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (w->argb.a <= 0.0f) {
        w->argb.a = 0.0f;
    }
    if (w->id == 0) {
        w->turnang -= w->rate_x;
    } else {
        w->turnang += w->rate_x;
    }
    if (w->id == 0 && w->timer0 == 10) {
        ef_spcomING_sub_set(w);
    }
    if (++w->timer0 == 40) {
        w->routine_0++;
    }
}

static void eft31_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x31;
        w->argb.a = 1.0f;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->speed.x = 0.06666667f;
        w->speed.y = 0.071428575f;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        eft31_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* the ring grows fast to frame 10, then slowly, and fades from frame 26 */
static void eft31_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 10) {
            w->routine_1++;
            w->speed.x = 0.013333333f;
            w->speed.x *= 3.0f;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->timer0 >= 26 && w->argb.a != 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (++w->timer0 == 40) {
        w->routine_0++;
    }
}

static void eft32_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->argb.a = 1.0f;
        w->scale.x = 0.8f;
        w->scale.y = 0.8f;
        w->speed.x = 0.089999996f;
        w->speed.y = 0.07692308f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        eft32_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* the burst grows from frame 10, slower from 15, and fades from 22 */
static void eft32_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 10) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 15) {
            w->routine_1++;
            w->speed.x = 0.031f;
            w->speed.x *= 3.0f;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->timer0 >= 22 && w->argb.a != 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (++w->timer0 == 35) {
        w->routine_0++;
    }
}

/* the ING style's burst: two rings and a flash on mw's place */
static void ef_spcomING_sub_set(WORK *mw)
{
    WORK *w;
    char i;

    for (i = 0; i < 3; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        w->pl_type = mw->pl_type;
        w->pl_no = mw->pl_no;
        w->draw_type = 16;
        switch (i) {
        case 0:
            w->jmp_addr = eft33_move;
            w->model_id = 120;
            w->id = 0;
            break;
        case 1:
            w->jmp_addr = eft33_move;
            w->model_id = 120;
            w->id = 1;
            break;
        case 2:
            w->jmp_addr = eft34_move;
            w->model_id = 118;
            w->id = 0;
            break;
        }
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos = pos_tbl;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
        w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft33_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft33_i(w);
        break;
    case 1:
        eft33_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft33_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x39;
    w->argb.a = 1.0f;
    w->turnang = (Rnd() << 8) & 0xFF00;
    w->scale.x = 0.4f;
    w->scale.y = 0.4f;
    w->speed.x = 0.15714286f;
    w->speed.y = 0.125f;
    if (w->id == 0) {
        w->scale.x = 0.35f;
        w->scale.y = 0.35f;
        w->speed.x = 0.10555555f;
        w->speed.y = 0.1f;
    }
    w->routine_1 = 0;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    w->speed.x *= 3.0f;
}

/* The ring grows fast to frame 8 (id 1: 10), then slowly, fading from then on. */
static void eft33_m(WORK *w)
{
    if (w->id == 0) {
        switch (w->routine_1) {
        case 0:
            if (w->timer0 == 1) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.y = w->scale.x += w->speed.x;
            if (w->timer0 == 8) {
                w->routine_1++;
                w->speed.x = 0.0625f;
                w->speed.x *= 3.0f;
            }
            break;
        case 2:
            w->scale.y = w->scale.x += w->speed.x;
            break;
        }
    } else {
        switch (w->routine_1) {
        case 0:
            if (w->timer0 == 1) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.y = w->scale.x += w->speed.x;
            if (w->timer0 == 10) {
                w->routine_1++;
                w->speed.x = 0.030000007f;
                w->speed.x *= 3.0f;
            }
            break;
        case 2:
            w->scale.y = w->scale.x += w->speed.x;
            break;
        }
    }
    if (w->id == 0) {
        if (w->timer0 >= 8 && w->argb.a != 0.0f) {
            w->argb.a -= w->speed.y;
            if (w->argb.a <= 0.0f) {
                w->argb.a = 0.0f;
            }
        }
    } else if (w->timer0 >= 10 && w->argb.a != 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (w->id == 0) {
        if (++w->timer0 == 16) {
            w->routine_0++;
        }
    } else if (++w->timer0 == 20) {
        w->routine_0++;
    }
}

static void eft34_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x31;
        w->argb.a = 1.0f;
        w->scale.x = 0.42f;
        w->scale.y = 0.42f;
        w->speed.x = 0.019090908f;
        w->speed.y = 0.055555556f;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        eft34_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* the flash grows slowly to frame 22, then fast as it fades */
static void eft34_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 22) {
            w->routine_1++;
            w->speed.x = 0.06444445f;
            w->speed.x *= 3.0f;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->timer0 >= 22 && w->argb.a != 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (++w->timer0 == 40) {
        w->routine_0++;
    }
}

/* an original combo's start: the flash, its ring and its glow, with a cry */
void pl_oricom_ef(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 3U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        w->jmp_addr = eft_mv_tbl35[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = 0;
        w->master_add = (WORK *)plw;
        w->model_id = eft_mdl_tbl35[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
    CpSnd_cm_vo_Req(plw, 177);
}

/* a second ring on frame 5, then the blast on 25 and 27 */
static void eft35_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 0;
        break;
    case 1:
        switch (w->timer0) {
        case 5:
            eft36_set(w, 1);
            break;
        case 25:
            eft38_set(w);
            break;
        case 27:
            eft39_set(w);
            w->routine_0++;
            break;
        }
        w->timer0++;
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft36_set(WORK *mw, char id)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft36_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = id;
    w->model_id = 74;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft36_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        w->argb.a = 0.0f;
        w->speed.x = 0.029411765f;
        w->speed.y = 0.16666667f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        eft36_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* the ring closes in as it fades in */
static void eft36_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.x -= w->speed.x;
        if (w->scale.x <= 0.0f) {
            w->scale.x = 0.0f;
        }
        w->scale.y = w->scale.x;
        break;
    }
    if (w->argb.a < 1.0f) {
        w->argb.a += w->speed.y;
        if (w->argb.a >= 1.0f) {
            w->argb.a = 1.0f;
        }
    }
    if (++w->timer0 >= 18) {
        w->routine_0++;
    }
}

static void eft37_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x19;
        w->scale.x = 0.0f;
        w->scale.y = 0.0f;
        w->speed.x = 0.023809524f;
        w->rate_x = 0;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        eft37_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* The glow grows to half size by frame 21, then shrinks away. Its turn is always reset. */
static void eft37_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        w->scale.x += w->speed.x;
        if (w->scale.x >= 0.5f) {
            w->scale.x = 0.5f;
        }
        w->scale.y = w->scale.x;
        if (w->timer0 == 21) {
            w->routine_1++;
            w->speed.x = 0.0625f;
            w->speed.x *= 3.0f;
        }
        break;
    case 1:
        w->scale.x -= w->speed.x;
        if (w->scale.x <= 0.0f) {
            w->scale.x = 0.0f;
        }
        w->scale.y = w->scale.x;
        break;
    }
    w->turnang += w->rate_x;
    if (w->turnang >= 0) {
        w->turnang = 0;
    }
    if (++w->timer0 == 30) {
        w->routine_0++;
    }
}

static void eft38_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft38_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = 0;
    w->model_id = 25;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft38_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x11;
        w->scale.x = 0.0f;
        w->scale.y = 0.0f;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[6][2] = {
            { 0.0f, 0.0f }, { 0.8f, 0.8f }, { 1.4f, 1.4f }, { 2.0f, 2.0f }, { 2.05f, 2.05f }, { 2.1f, 2.1f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 6) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft39_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft39_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = 0;
    w->model_id = 72;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft39_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x31;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.a = 1.0f;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[15][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.43f, 1.43f }, { 1.86f, 1.86f }, { 2.3f, 2.3f }, { 2.35f, 2.35f },
            { 2.4f, 2.4f }, { 2.45f, 2.45f }, { 2.5f, 2.5f }, { 2.51f, 2.51f }, { 2.53f, 2.53f }, { 2.55f, 2.55f },
            { 2.56f, 2.56f }, { 2.58f, 2.58f }, { 2.6f, 2.6f },
        };
        float alpha_tbl[15] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f, 0.3f, 0.2f, 0.1f, 0.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 15) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* a super's hit on the ground: two flashes on the hit, two dust clouds on the floor around plw */
void ef_sp_gr_hit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 4; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        w->jmp_addr = eft3a_move;
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->type = i;
        w->in_screen = 0;
        switch (i) {
        case 0:
            w->model_id = 112;
            break;
        case 1:
            w->model_id = 116;
            break;
        case 2:
            w->model_id = 117;
            break;
        case 3:
            w->model_id = 113;
            break;
        }
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        if (i < 2) {
            w->obj_prio = 1;
            w->prio_level = -1;
        } else {
            w->prio_level = plw->prio_level + 1;
            w->obj_prio = plw->obj_prio + 2;
        }
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->land_pos + y;
        w->src_mode = 4;
        w->dst_mode = 5;
        w->scale = scale_tbl;
    }
}

/* Types 0 and 3 grow bigger than 1 and 2; all scroll their texture. */
static void eft3a_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4011;
        w->scale.x = 0.4f;
        w->scale.y = 0.4f;
        break;
    case 1: {
        /* 3.91666f breaks the run: 2.91666f is meant */
        float big_tbl[17][2] = {
            { 0.4f, 0.4f }, { 0.4f, 0.4f }, { 0.6f, 0.6f }, { 0.8f, 0.8f }, { 1.0f, 1.0f }, { 1.41666f, 1.41666f },
            { 1.83333f, 1.83333f }, { 2.25f, 2.25f }, { 2.33333f, 2.33333f }, { 2.41666f, 2.41666f }, { 2.5f, 2.5f },
            { 2.58333f, 2.58333f }, { 2.66666f, 2.66666f }, { 2.75f, 2.75f }, { 2.83333f, 2.83333f },
            { 3.91666f, 3.91666f }, { 3.0f, 3.0f },
        };
        float small_tbl[17][2] = {
            { 0.4f, 0.4f }, { 0.4f, 0.4f }, { 0.6f, 0.6f }, { 0.8f, 0.8f }, { 1.0f, 1.0f }, { 1.08333f, 1.08333f },
            { 1.16666f, 1.16666f }, { 1.25f, 1.25f }, { 1.33333f, 1.33333f }, { 1.41666f, 1.41666f }, { 1.5f, 1.5f },
            { 1.58333f, 1.58333f }, { 1.66666f, 1.66666f }, { 1.75f, 1.75f }, { 1.83333f, 1.83333f },
            { 1.91666f, 1.91666f }, { 2.0f, 2.0f },
        };
        float uv_tbl[17][2] = {
            { 0.0f, 0.0f }, { 0.0f, 0.0078125f }, { 0.0f, 0.015625f }, { 0.0f, 0.0234375f }, { 0.0f, 0.03125f },
            { 0.0f, 0.0390625f }, { 0.0f, 0.046875f }, { 0.0f, 0.0546875f }, { 0.0f, 0.0625f }, { 0.0f, 0.0703125f },
            { 0.0f, 0.078125f }, { 0.0f, 0.0859375f }, { 0.0f, 0.09375f }, { 0.0f, 0.1015625f }, { 0.0f, 0.109375f },
            { 0.0f, 0.1171875f }, { 0.0f, 0.125f },
        };

        switch (w->type) {
        case 0:
        case 3:
            w->scale.x = big_tbl[w->timer0][0];
            w->scale.y = big_tbl[w->timer0][1];
            break;
        case 1:
        case 2:
            w->scale.x = small_tbl[w->timer0][0];
            w->scale.y = small_tbl[w->timer0][1];
            break;
        }
        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
        if (++w->timer0 == 17) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* a super's hit spark, at x, y on the screen */
void eft_sp_hit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 5U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl3b[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        if (i == 2) {
            w->id = 1;
        } else {
            w->id = 0;
        }
        w->master_add = (WORK *)plw;
        w->model_id = eft_mdl_tbl3b[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

/* a super's hit spark x, y from plw */
void ef_psp_hit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 5U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl3b[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        if (i == 2) {
            w->id = 1;
        } else {
            w->id = 0;
        }
        w->master_add = (WORK *)plw;
        w->model_id = eft_mdl_tbl3b[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft3b_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft3b_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = 1;
    w->model_id = 119;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* the spark's star; the first sets off a second on frame 3 */
static void eft3b_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x19;
        w->scale.x = 0.45f;
        w->scale.y = 0.45f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[9][2] = {
            { 0.45f, 0.45f }, { 0.45f, 0.45f }, { 0.66f, 0.66f }, { 0.87f, 0.87f }, { 0.716f, 0.716f },
            { 0.562f, 0.562f }, { 0.408f, 0.408f }, { 0.254f, 0.254f }, { 0.1f, 0.1f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
        if (w->id == 0 && w->timer0 == 3) {
            eft3b_set(w);
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft3c_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft3c_i(w);
        break;
    case 1:
        eft3c_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft3c_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x439;
    if (w->id == 0) {
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        w->speed.x = 0.042857144f;
        w->speed.y = 0.125f;
    } else {
        w->scale.x = 0.35f;
        w->scale.y = 0.35f;
        w->speed.x = 0.03571429f;
        w->speed.y = 0.1f;
    }
    w->argb.r = 1.0f;
    w->argb.g = 0.7490196f;
    w->argb.b = 0.0f;
    w->argb.a = 1.0f;
    w->turnang = (Rnd() << 8) & 0xFF00;
    w->routine_1 = 0;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    w->speed.x *= 3.0f;
}

/* the glow grows fast to frame 8, then slowly, fading from frame 9 */
static void eft3c_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 8) {
            if (w->id == 0) {
                w->speed.x = 0.024999999f;
            } else {
                w->speed.x = 0.014999998f;
            }
            w->routine_1++;
            w->speed.x *= 3.0f;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->timer0 > 8 && w->argb.a > 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (w->id == 0) {
        if (++w->timer0 == 16) {
            w->routine_0++;
        }
    } else if (++w->timer0 == 18) {
        w->routine_0++;
    }
}

static void eft3d_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4019;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->u = 0.0f;
        w->v = 0.0f;
        w->routine_1 = 0;
        if (w->id == 1) {
            w->scale.x = 0.5f;
            w->scale.y = 0.5f;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float uv_tbl[9][2] = {
            { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0625f }, { 0.0f, 0.125f }, { 0.0f, 0.1875f }, { 0.0f, 0.25f },
            { 0.0f, 0.3125f }, { 0.0f, 0.375f }, { 0.0f, 0.4375f },
        };

        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft3e_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->speed.x = 0.3f;
        w->speed.y = 0.05f;
        w->argb.a = 1.0f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        eft3e_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* the ring grows in three steps of speed as it fades */
static void eft3e_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 5) {
            w->speed.x = 0.17999998f;
            w->routine_1++;
            w->speed.x *= 3.0f;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 10) {
            w->speed.x = 0.05500002f;
            w->routine_1++;
            w->speed.x *= 3.0f;
        }
        break;
    case 3:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->argb.a > 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (++w->timer0 == 20) {
        w->routine_0++;
    }
}

/* the WZD style's flash: eft3f times its rings and the closing burst */
void ef_spcomWZD_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 3U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl3f[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = 0;
        w->master_add = (WORK *)plw;
        w->model_id = eft_mdl_tbl3f[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

/* rings on frames 9, 17, 25 and 33, then the burst on 40 */
static void eft3f_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 0;
        break;
    case 1:
        switch (w->timer0) {
        case 9:
        case 17:
        case 25:
            eft40_set(w);
            eft41_set(w);
            break;
        case 33:
            eft40_set(w);
            break;
        case 40:
            w->routine_0++;
            eft423_set(w);
            break;
        }
        w->timer0++;
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft40_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft40_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = 1;
    w->model_id = 8;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* the ring closes in as it fades in */
static void eft40_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->argb.a = 0.0f;
        w->scale.x = 1.5f;
        w->scale.y = 1.5f;
        w->speed.x = -0.078947365f;
        w->speed.y = 0.083333336f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (w->timer0 == 1) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.y = w->scale.x += w->speed.x;
            break;
        }
        if (w->argb.a != 1.0f) {
            w->argb.a += w->speed.y;
            if (w->argb.a >= 1.0f) {
                w->argb.a = 1.0f;
            }
        }
        if (++w->timer0 == 20) {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft41_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft41_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = 1;
    w->model_id = 10;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

static void eft41_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->argb.a = 0.0f;
        w->scale.x = 0.5f;
        w->scale.y = 0.5f;
        w->speed.x = 0.03125f;
        w->speed.y = 0.16666667f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        w->speed.x *= 3.0f;
        break;
    case 1:
        eft41_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* the glow grows, fading in to frame 8 and out from frame 16 */
static void eft41_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 16) {
            w->speed.x = 0.025000006f;
            w->speed.y = 0.1f;
            w->routine_1++;
            w->speed.x *= 3.0f;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->timer0 < 8) {
        if (w->argb.a != 1.0f) {
            w->argb.a += w->speed.y;
            if (w->argb.a >= 1.0f) {
                w->argb.a = 1.0f;
            }
        }
    } else if (w->timer0 >= 16 && w->argb.a > 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    if (++w->timer0 == 24) {
        w->routine_0++;
    }
}

/* the WZD style's burst on mw's place: two glows and two rings, odd ones the second kind */
static void eft423_set(WORK *mw)
{
    WORK *w;
    int i;

    for (i = 0; i < 4U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl42[i];
        w->pl_type = mw->pl_type;
        w->pl_no = mw->pl_no;
        w->draw_type = 16;
        w->id = 0;
        w->master_add = mw->master_add;
        w->model_id = eft_mdl_tbl42[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->id = i & 1;
        w->pos = pos_tbl;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
        w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
        w->chr_dir = 0;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft42_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft42_i(w);
        break;
    case 1:
        eft42_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft42_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    if (w->id == 0) {
        w->draw_type |= 0x11;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->speed.x = -0.075f;
        w->speed.y = 0.0f;
    } else {
        w->draw_type |= 0x31;
        w->scale.x = 0.7f;
        w->scale.y = 0.7f;
        w->speed.x = 0.45000002f;
        w->speed.y = -0.16749999f;
    }
    w->argb.a = 1.0f;
    w->routine_1 = 0;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    w->speed.x *= 3.0f;
}

/* Glow 0 shrinks for 11 frames. Glow 1 grows and fades from frame 6, gone after 9 frames. */
static void eft42_m(WORK *w)
{
    if (w->id == 0) {
        switch (w->routine_1) {
        case 0:
            if (w->timer0 == 1) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.y = w->scale.x += w->speed.x;
            break;
        }
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
    } else {
        switch (w->routine_1) {
        case 0:
            if (w->timer0 == 1) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.y = w->scale.x += w->speed.x;
            if (w->timer0 == 16) {
                w->speed.x = 0.03333332f;
                w->routine_1++;
                w->speed.x *= 3.0f;
            }
            break;
        case 2:
            w->scale.y = w->scale.x += w->speed.x;
            break;
        }
        if (w->timer0 > 5 && w->argb.a > 0.0f) {
            w->argb.a += w->speed.y;
            if (w->argb.a <= 0.0f) {
                w->argb.a = 0.0f;
            }
        }
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
    }
}

static void eft43_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft43_i(w);
        break;
    case 1:
        eft43_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft43_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x39;
    if (w->id == 0) {
        w->scale.x = 0.3f;
        w->scale.y = 0.3f;
        w->speed.x = 0.125f;
        w->speed.y = -0.16749999f;
    } else {
        w->scale.x = 0.4f;
        w->scale.y = 0.4f;
        w->speed.x = 0.20000002f;
        w->speed.y = -0.16749999f;
    }
    w->turnang = (Rnd() << 8) & 0xFF00;
    w->argb.a = 1.0f;
    w->routine_1 = 0;
    w->scale.x *= 3.0f;
    w->scale.y *= 3.0f;
    w->speed.x *= 3.0f;
}

/* The ring grows to frame 5, then shrinks back as it fades. */
static void eft43_m(WORK *w)
{
    if (w->id == 0) {
        switch (w->routine_1) {
        case 0:
            if (w->timer0 == 1) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.y = w->scale.x += w->speed.x;
            if (w->timer0 == 5) {
                w->speed.x = -0.06666667f;
                w->routine_1++;
                w->speed.x *= 3.0f;
            }
            break;
        case 2:
            w->scale.y = w->scale.x += w->speed.x;
            break;
        }
        if (w->timer0 > 7 && w->argb.a > 0.0f) {
            w->argb.a += w->speed.y;
            if (w->argb.a <= 0.0f) {
                w->argb.a = 0.0f;
            }
        }
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
    } else {
        switch (w->routine_1) {
        case 0:
            if (w->timer0 == 1) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.y = w->scale.x += w->speed.x;
            if (w->timer0 == 5) {
                w->speed.x = -0.15f;
                w->routine_1++;
                w->speed.x *= 3.0f;
            }
            break;
        case 2:
            w->scale.y = w->scale.x += w->speed.x;
            break;
        }
        if (w->timer0 > 5 && w->argb.a > 0.0f) {
            w->argb.a += w->speed.y;
            if (w->argb.a <= 0.0f) {
                w->argb.a = 0.0f;
            }
        }
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
    }
}

/* the ice on a frozen fighter: four pairs of shards and glints at the points its animation marks */
static void ef_ice_set(PLW *plw)
{
    short x = plw->grd_hit_mark_x;
    short y = plw->grd_hit_mark_y;
    WORK *w;
    int i;

    for (i = 0; i < 8; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        if ((i & 1) == 0) {
            w->jmp_addr = eft44_move;
        } else {
            w->jmp_addr = eft45_move;
        }
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->chr_dir = plw->chr_dir;
        w->id = i / 2;
        w->type = 4;
        w->model_id = (i & 1) + 126;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->chr_dir = plw->chr_dir;
        w->master_add = (WORK *)plw;
        FIRE_DM(w) = plw->pl_dm_status;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft44_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft44_i(w);
        break;
    case 1:
        eft44_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft44_i(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;

    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x39;
    w->scale.x = 0.5f;
    w->scale.y = 0.5f;
    w->speed.x = 0.4f;
    w->speed.y = 0.041666668f;
    w->argb.a = 1.0f;
    w->rate_x = 121;
    w->turnang = 0;
    w->scale.x *= fire_scale_tbl[plw->pl_type];
    w->scale.y *= fire_scale_tbl[plw->pl_type];
    w->speed.x *= fire_scale_tbl[plw->pl_type];
    ef_fire_pos_sub(w);
    w->routine_1 = 0;
    if (fire_end_ck(w) == 1) {
        w->routine_0 = 2;
    }
}

/* the glint grows fast to frame 6, then slowly, turning and fading */
static void eft44_m(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;

    switch (w->routine_1) {
    case 0:
        if (w->timer0 == 1) {
            w->routine_1++;
        }
        break;
    case 1:
        w->scale.y = w->scale.x += w->speed.x;
        if (w->timer0 == 6) {
            w->speed.x = 0.0625f;
            w->speed.x *= fire_scale_tbl[plw->pl_type];
            w->routine_1++;
        }
        break;
    case 2:
        w->scale.y = w->scale.x += w->speed.x;
        break;
    }
    if (w->timer0 >= 6 && w->argb.a != 0.0f) {
        w->argb.a -= w->speed.y;
        if (w->argb.a <= 0.0f) {
            w->argb.a = 0.0f;
        }
    }
    w->turnang += w->rate_x;
    if (++w->timer0 == 30) {
        w->routine_0++;
    }
    ef_fire_pos_sub(w);
    if (fire_end_ck(w) == 1) {
        w->routine_0 = 2;
    }
}

/* the shard */
static void eft45_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        PLW *plw = (PLW *)w->master_add;

        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x31;
        w->scale.x = 0.6f;
        w->scale.y = 0.6f;
        w->argb.a = 1.0f;
        ef_fire_pos_sub(w);
        w->scale.x *= fire_scale_tbl[plw->pl_type];
        w->scale.y *= fire_scale_tbl[plw->pl_type];
        if (fire_end_ck(w) == 1) {
            w->routine_0 = 2;
        }
        break;
    }
    case 1: {
        PLW *plw = (PLW *)w->master_add;
        float scale_tbl[15][2] = {
            { 0.6f, 0.6f }, { 0.6f, 0.6f }, { 0.84f, 0.84f }, { 1.08f, 1.08f }, { 1.32f, 1.32f }, { 1.56f, 1.56f },
            { 1.8f, 1.8f }, { 1.925f, 1.925f }, { 2.05f, 2.05f }, { 2.175f, 2.175f }, { 2.3f, 2.3f },
            { 2.425f, 2.425f }, { 2.55f, 2.55f }, { 2.675f, 2.675f }, { 2.8f, 2.8f },
        };
        float alpha_tbl[15] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.875f, 0.75f, 0.625f, 0.5f, 0.375f, 0.25f, 0.125f, 0.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 15) {
            w->routine_0++;
        }
        ef_fire_pos_sub(w);
        w->scale.x *= fire_scale_tbl[plw->pl_type];
        w->scale.y *= fire_scale_tbl[plw->pl_type];
        if (fire_end_ck(w) == 1) {
            w->routine_0 = 2;
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* a super move's start, the part common to every style: rings, a flash and its star */
void ef_spstart_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 4U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl46[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = 0;
        w->master_add = (WORK *)plw;
        w->model_id = eft_mdl_tbl46[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h + (plw->chr_dir ? -x : x);
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

static void eft46_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x11;
        w->scale.x = 1.5f;
        w->scale.y = 1.5f;
        w->routine_1 = 0;
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    case 1: {
        float scale_tbl[11][2] = {
            { 1.5f, 1.5f }, { 1.5f, 1.5f }, { 1.333f, 1.333f }, { 1.166f, 1.166f }, { 1.0f, 1.0f },
            { 0.833f, 0.833f }, { 0.666f, 0.666f }, { 0.5f, 0.5f }, { 0.333f, 0.333f }, { 0.166f, 0.166f },
            { 0.0f, 0.0f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 11) {
            w->routine_0++;
        }
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft47_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x31;
        w->scale.x = 1.5f;
        w->scale.y = 1.5f;
        w->argb.a = 1.0f;
        w->routine_1 = 0;
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    case 1: {
        float scale_tbl[8][2] = {
            { 1.5f, 1.5f }, { 1.5f, 1.5f }, { 1.583f, 1.583f }, { 1.666f, 1.666f }, { 1.75f, 1.75f },
            { 1.833f, 1.833f }, { 1.916f, 1.916f }, { 2.0f, 2.0f },
        };
        float alpha_tbl[8] = {
            1.0f, 1.0f, 0.833f, 0.666f, 0.5f, 0.333f, 0.166f, 0.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 8) {
            w->routine_0++;
        }
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft48_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.a = 1.0f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    case 1: {
        float scale_tbl[13][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.227f, 1.227f }, { 1.454f, 1.454f }, { 1.681f, 1.681f },
            { 1.909f, 1.909f }, { 2.136f, 2.136f }, { 2.363f, 2.363f }, { 2.59f, 2.59f }, { 2.818f, 2.818f },
            { 3.045f, 3.045f }, { 3.272f, 3.272f }, { 3.5f, 3.5f },
        };
        float alpha_tbl[13] = {
            1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.833f, 0.666f, 0.5f, 0.333f, 0.166f, 0.0f,
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        w->argb.a = alpha_tbl[w->timer0];
        if (++w->timer0 == 13) {
            w->routine_0++;
        }
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

static void eft49_set(WORK *mw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft49_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = 1;
    w->model_id = 128;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->master_add = mw->master_add;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->chr_dir = 0;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* the star; the first sets off a second on frame 3 */
static void eft49_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4019;
        w->u = 0.0f;
        w->v = 0.5f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 2.0f;
        w->scale.y *= 2.0f;
        break;
    case 1: {
        float uv_tbl[9][2] = {
            { 0.0f, 0.5f }, { 0.0f, 0.5f }, { 0.0f, 0.5626f }, { 0.0f, 0.625f }, { 0.0f, 0.6875f }, { 0.0f, 0.75f },
            { 0.0f, 0.8125f }, { 0.0f, 0.875f }, { 0.0f, 0.9375f },
        };

        w->u = uv_tbl[w->timer0][0];
        w->v = uv_tbl[w->timer0][1];
        if (++w->timer0 == 9) {
            w->routine_0++;
        }
        if (w->id == 0 && w->timer0 == 3) {
            eft49_set(w);
        }
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the dust's drift: rate_gx slows rate_x down to a stop */
inline static void dust_drift(WORK *w)
{
    w->disp_pos.xx.l += w->rate_x;
    w->disp_pos.yy.l += w->rate_y;
    if (w->rate_gx != 0) {
        w->rate_x += w->rate_gx;
        if (w->rate_x * w->rate_gx >= 0) {
            w->rate_x = 0;
            w->rate_gx = 0;
        }
    }
}

/* three puffs of dust from mw's fighter's place, the last behind it */
static void eft4d_set(WORK *mw)
{
    WORK *w;
    char i;
    PLW *plw = (PLW *)mw->master_add;

    for (i = 0; i < 3; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        w->jmp_addr = eft4d_move;
        w->pl_type = mw->pl_type;
        w->pl_no = mw->pl_no;
        w->draw_type = 16;
        w->id = i;
        w->master_add = mw;
        w->model_id = 126;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos = pos_tbl;
        if (i != 2) {
            w->obj_prio = 1;
            w->prio_level = -1;
        } else {
            w->prio_level = mw->prio_level + 1;
            w->obj_prio = mw->obj_prio;
        }
        w->dir = mw->dir;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h;
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h;
        w->src_mode = 4;
        w->dst_mode = 5;
        w->scale = scale_tbl;
    }
}

/* The puff flies off, away from dir, slowing to a stop. */
static void eft4d_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 0.4f;
        w->scale.y = 0.4f;
        w->argb.a = 1.0f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->rate_x = 0x40000;
        w->rate_x += (w->turnang >> 1) & 0xFFF;
        w->rate_gx = -0x1000;
        w->rate_y = 0x18000;
        if (w->dir == 1) {
            w->rate_x = -w->rate_x;
            w->rate_gx = -w->rate_gx;
        }
        break;
    case 1:
        eft4d_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

static void eft4d_m(WORK *w)
{
    float scale_tbl[21][2] = {
        { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.1666f, 1.1555f }, { 1.3333f, 1.3111f }, { 1.5f, 1.4666f },
        { 1.6666f, 1.6222f }, { 1.8333f, 1.7777f }, { 2.0f, 1.9333f }, { 2.1666f, 2.0888f }, { 2.3333f, 2.2444f },
        { 2.5f, 2.4f }, { 2.75f, 2.64f }, { 3.0f, 2.88f }, { 3.25f, 3.12f }, { 3.5f, 3.36f }, { 3.75f, 3.6f },
        { 4.0f, 3.84f }, { 4.25f, 4.08f }, { 4.5f, 4.32f }, { 4.75f, 4.56f }, { 5.0f, 4.8f },
    };
    float alpha_tbl[21] = {
        1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.46666f, 0.43333f, 0.4f, 0.36666f, 0.33333f, 0.3f, 0.26666f, 0.23333f,
        0.2f, 0.16666f, 0.13333f, 0.1f, 0.06666f, 0.03333f, 0.0f,
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    w->argb.a = alpha_tbl[w->timer0];
    w->turnang += 182;
    if (++w->timer0 == 21) {
        w->routine_0++;
    }
    dust_drift(w);
    w->scale.x *= 0.5f;
    w->scale.y *= 0.5f;
}

/* the dust plw kicks up behind it; eft4e passes it on twice more */
void ef_back_dust_set(PLW *plw)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft4e_move;
    w->pl_type = plw->pl_type;
    w->pl_no = plw->pl_id;
    w->draw_type = 16;
    w->id = 0;
    w->master_add = (WORK *)plw;
    w->model_id = 126;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->chr_dir = plw->chr_dir;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h;
    w->src_mode = 4;
    w->dst_mode = 5;
    w->scale = scale_tbl;
}

static void eft4e_set(WORK *mw, char id)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft4e_move;
    w->pl_type = mw->pl_type;
    w->pl_no = mw->pl_no;
    w->draw_type = 16;
    w->id = id;
    w->master_add = mw->master_add;
    w->model_id = 126;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->pos = pos_tbl;
    w->obj_prio = 1;
    w->prio_level = -1;
    w->chr_dir = mw->chr_dir;
    w->disp_pos.xx.w.h = mw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = mw->disp_pos.yy.w.h;
    w->src_mode = 4;
    w->dst_mode = 5;
    w->scale = scale_tbl;
}

static void eft4e_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft4e_i(w);
        break;
    case 1:
        eft4e_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* the puff flies off behind the fighter, slowing to a stop */
static void eft4e_i(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x39;
    w->scale.x = 0.6f;
    w->scale.y = 0.6f;
    w->argb.a = 1.0f;
    w->turnang = (Rnd() << 8) & 0xFF00;
    w->rate_x = 0x10000;
    w->rate_x += (w->turnang >> 1) & 0xFFF;
    w->rate_gx = -0x800;
    w->rate_y = 0xC000;
    if (w->chr_dir == 0) {
        w->rate_x = -w->rate_x;
        w->rate_gx = -w->rate_gx;
    }
    w->scale.x *= 0.5f;
    w->scale.y *= 0.5f;
}

/* on frame 5 the puff sets off the next, three in all */
static void eft4e_m(WORK *w)
{
    float scale_tbl[21][2] = {
        { 0.6f, 0.6f }, { 0.735f, 0.725f }, { 0.87f, 0.85f }, { 1.005f, 0.975f }, { 1.14f, 1.1f }, { 1.275f, 1.225f },
        { 1.41f, 1.35f }, { 1.545f, 1.475f }, { 1.68f, 1.6f }, { 1.815f, 1.725f }, { 1.95f, 1.85f },
        { 2.085f, 1.975f }, { 2.22f, 2.1f }, { 2.355f, 2.225f }, { 2.49f, 2.35f }, { 2.625f, 2.475f },
        { 2.76f, 2.6f }, { 2.895f, 2.725f }, { 3.03f, 2.85f }, { 3.165f, 2.975f }, { 3.3f, 3.1f },
    };
    float alpha_tbl[21] = {
        1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.46666f, 0.43333f, 0.4f, 0.36666f, 0.33333f, 0.3f, 0.26666f, 0.23333f,
        0.2f, 0.16666f, 0.13333f, 0.1f, 0.06666f, 0.03333f, 0.0f,
    };

    w->scale.x = scale_tbl[w->timer0][0];
    w->scale.y = scale_tbl[w->timer0][1];
    w->argb.a = alpha_tbl[w->timer0];
    w->turnang += 182;
    if (w->id != 2 && w->timer0 == 5) {
        eft4e_set(w, w->id + 1);
    }
    if (++w->timer0 == 21) {
        w->routine_0++;
    }
    dust_drift(w);
    w->scale.x *= 0.5f;
    w->scale.y *= 0.5f;
}

/* the stars circling a dizzy fighter's head, in one of two kinds */
void ef_piyo_set(PLW *plw)
{
    WORK *w;
    char i;
    char type = Rnd() & 1;

    for (i = 0; i < 4; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            return;
        }
        w->jmp_addr = eft4f_move;
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        w->id = i;
        w->master_add = (WORK *)plw;
        w->model_id = type + 129;
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos = pos_tbl;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h;
        w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h;
        w->src_mode = 4;
        w->dst_mode = 5;
        w->scale = scale_tbl;
    }
}

static void eft4f_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        eft4f_i(w);
        break;
    case 1:
        eft4f_m(w);
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* The stars start a quarter turn apart (timer0 is the angle in degrees). */
static void eft4f_i(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;
#ifdef HOST_PORT /* hosts differ on a negative float made unsigned: some give 0 */
    short xx;
    short yy;
#else
    unsigned short xx;
    unsigned short yy;
#endif

    w->routine_0++;
    w->in_screen = 1;
    w->draw_type |= 0x11;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + 20;
    w->disp_pos.yy.w.h += piyo_pos_tbl[plw->pl_type];
    switch (w->id) {
    case 0:
        w->timer0 = 0;
        break;
    case 1:
        w->timer0 = 90;
        break;
    case 2:
        w->timer0 = 180;
        break;
    default:
        w->timer0 = 270;
        break;
    }
    xx = 32.0f * flSin(DEG_RAD(w->timer0));
    yy = 8.0f * flCos(DEG_RAD(w->timer0));
    w->disp_pos.xx.w.h += xx;
    w->disp_pos.yy.w.h -= yy;
    if (w->timer0 > 90 && w->timer0 < 270) {
        w->prio_level = plw->prio_level + 1;
        w->obj_prio = plw->obj_prio + 2;
    } else {
        w->obj_prio = 1;
        w->prio_level = -1;
    }
    if ((plw->chrno != 1 || plw->tblno != 26) && plw->pl_piyo_flag == 0) {
        w->routine_0 = 2;
        w->in_screen = 0;
    }
}

/* The stars circle the head, in front of the fighter on the near half of the circle, until it
   comes to or is thrown. */
static void eft4f_m(WORK *w)
{
    PLW *plw = (PLW *)w->master_add;
#ifdef HOST_PORT /* hosts differ on a negative float made unsigned: some give 0 */
    short xx;
    short yy;
#else
    unsigned short xx;
    unsigned short yy;
#endif

    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + 20;
    w->disp_pos.yy.w.h += piyo_pos_tbl[plw->pl_type];
    w->timer0 -= 6;
    if (w->timer0 < 0) {
        w->timer0 += 360;
    }
    xx = 32.0f * flSin(DEG_RAD(w->timer0));
    yy = 8.0f * flCos(DEG_RAD(w->timer0));
    w->disp_pos.xx.w.h += xx;
    w->disp_pos.yy.w.h -= yy;
    if (w->timer0 > 90 && w->timer0 < 270) {
        w->prio_level = plw->prio_level + 1;
        w->obj_prio = plw->obj_prio + 2;
    } else {
        w->obj_prio = 1;
        w->prio_level = -1;
    }
    if ((plw->chrno != 1 || plw->tblno != 26) && plw->pl_piyo_flag == 0) {
        w->routine_0 = 2;
        w->in_screen = 0;
    }
}

/* the smoke of a dash; eft50 sends out the puffs, away from dir */
void ef_smoke_dash_set(PLW *plw, unsigned char dir)
{
    WORK *w;

    if ((w = Pull_work(0, 3, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft50_move;
    w->pl_type = plw->pl_type;
    w->pl_no = plw->pl_id;
    w->draw_type = 16;
    w->id = 0;
    w->master_add = (WORK *)plw;
    w->model_id = 0;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->pos = pos_tbl;
    w->prio_level = plw->prio_level + 1;
    w->obj_prio = plw->obj_prio + 2;
    w->dir = dir;
    w->disp_pos.xx.w.h = plw->disp_pos.xx.w.h;
    w->disp_pos.yy.w.h = plw->disp_pos.yy.w.h + 8;
    w->src_mode = 4;
    w->dst_mode = 5;
    w->scale = scale_tbl;
}

/* puffs on frames 0, 3 and 6 */
static void eft50_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->timer0 = 0;
        eft4d_set(w);
        break;
    case 1:
        if (++w->timer0 < 7) {
            if (w->timer0 % 3 == 0) {
                eft4d_set(w);
            }
        } else {
            w->routine_0++;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

/* a super's slash spark, at x, y on the screen */
void eft_sp_slhit_set(PLW *plw, short x, short y)
{
    WORK *w;
    char i;

    for (i = 0; i < 5U; i++) {
        if ((w = Pull_work(0, 3, 0)) == 0) {
            break;
        }
        w->jmp_addr = eft_mv_tbl51[i];
        w->pl_type = plw->pl_type;
        w->pl_no = plw->pl_id;
        w->draw_type = 16;
        if (i == 2) {
            w->id = 1;
        } else {
            w->id = 0;
        }
        w->master_add = (WORK *)plw;
        w->model_id = eft_mdl_tbl51[i];
        w->obj = eft_mdlw_ptr[0];
        w->timer0 = 0;
        w->pos.x = x;
        w->pos.y = y;
        w->pos.z = -1.0f;
        w->obj_prio = 1;
        w->prio_level = -1;
        w->chr_dir = 0;
        w->disp_pos.xx.w.h = x;
        w->disp_pos.yy.w.h = y;
        w->src_mode = 4;
        w->dst_mode = 1;
        w->scale = scale_tbl;
    }
}

/* the slash */
static void eft51_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x19;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->turnang = (Rnd() << 8) & 0xFF00;
        w->routine_1 = 0;
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    case 1: {
        float scale_tbl[12][2] = {
            { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.75f, 1.9f }, { 2.5f, 2.8f }, { 2.375f, 3.225f }, { 2.25f, 3.65f },
            { 2.125f, 4.075f }, { 2.0f, 4.5f }, { 1.5125f, 4.625f }, { 1.025f, 4.75f }, { 0.5375f, 4.875f },
            { 0.05f, 5.0f },
        };

        w->scale.x = scale_tbl[w->timer0][0];
        w->scale.y = scale_tbl[w->timer0][1];
        if (++w->timer0 == 12) {
            w->routine_0++;
        }
        w->scale.x *= 3.0f;
        w->scale.y *= 3.0f;
        break;
    }
    case 2:
        Push_work(w);
        break;
    }
}

/* the ING style's dawn: a glow low on the screen */
void ef_ing_akebono_set(void)
{
    WORK *w;

    if ((w = Pull_work(0, 6, 0)) == 0) {
        return;
    }
    w->jmp_addr = eft52_move;
    w->pl_type = 0;
    w->pl_no = 0;
    w->draw_type = 16;
    w->id = 0;
    w->model_id = 118;
    w->obj = eft_mdlw_ptr[0];
    w->timer0 = 0;
    w->pos = pos_tbl;
    w->prio_level = 1;
    w->obj_prio = 7;
    w->disp_pos.xx.w.h = scroll_work.pos.xx.w.h;
    w->disp_pos.yy.w.h = scroll_work.pos.yy.w.h + 96;
    w->src_mode = 4;
    w->dst_mode = 1;
    w->scale = scale_tbl;
}

/* the glow holds for 90 frames, then swells as it fades */
static void eft52_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x39;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.a = 1.0f;
        w->timer0 = 90;
        w->routine_1 = 0;
        w->scale.x *= 5.0f;
        w->scale.y *= 5.0f;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 <= 0) {
                w->routine_1++;
            }
            break;
        case 1:
            w->scale.x += 0.05f;
            w->scale.y += 0.05f;
            w->argb.a -= 0.1f;
            if (w->argb.a <= 0.0f) {
                w->routine_0++;
                w->argb.a = 0.0f;
            }
            break;
        }
        break;
    case 2:
        Push_work(w);
        break;
    }
}

