/* Drawing the fighters and the effect works through the library: their melted sprites with shadows, models, and
   the flat rectangles over the screen for fades and wipes. */
#include "camera.h"
#include "drawsub.h"
#include "flps2d3d.h"
#include "flps2math.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "model.h"
#include "mtrans.h"
#include "player.h"
#include "screen.h"
#include "scroll.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

#define PI 3.1415927f
#define DEG_RAD(n) (PI * (float)(n) / 180.0f)
#define ANG_RAD(n) (6.2831855f * (n) / 65536.0f) /* a turnang, a whole turn in 65536 */
#define PRIO_STEP -0.00390625f /* how much nearer each sprite drawn puts the next at its obj_prio */

/* each fighter's sprite scale, by pl_type */
float pl_scale[48][2] = {
    { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 1.6666666f, 2.0f }, { 1.0f, 2.0f }, { 2.0f, 2.0f }, { 1.0f, 2.0f },
    { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 1.0f, 2.0f },
    { 1.0f, 2.0f }, { 2.0f, 2.0f }, { 1.0f, 2.0f }, { 2.0f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f },
    { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f },
    { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f },
    { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 1.6666666f, 2.0f }, { 2.0f, 2.0f },
    { 1.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f },
    { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 2.0f, 2.0f }, { 1.6666666f, 2.0f }, { 2.0f, 2.0f },
    { 2.0f, 2.0f }, { 1.0f, 2.0f },
};

static void cptrans_shd(WORK *wp, char id, Vec3 *pos, Vec3 *scl, short land_pos);
static void cptrans_sub(WORK *wp, char id, Vec3 *pos, Vec3 *scl, unsigned char mode);

/* where the 2D point (x, y) falls on screen, in whole pixels, at the depth of wp's obj_prio */
static inline void screen_pos(WORK *wp, Vec3 *pos, short x, short y)
{
    MTX mat;
    Vec3 tmp_vec;
    Vec4 trn;

    flmatInit(&mat);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&mat);
    tmp_vec.x = 1.625f * x;
    tmp_vec.y = 2.0f * y;
    tmp_vec.z = 58.0f;
    flvecrRotTransPers(&trn, &tmp_vec);
    pos->x = trn.x;
    pos->y = trn.y;
    pos->z = sys_obj_prio[wp->obj_prio];
    pos->x = (int)pos->x;
    pos->y = (int)pos->y;
}

/* ambience goes unused */
void draw_ambience_set(float ambience)
{
    flSetRenderState(FLRENDER_AMBIENT, 0);
}

/* bilinear texture filtering if flag is set, else the point sampling (0x10000) the sprites are drawn with */
void draw_bilinear_set(int flag)
{
    flSetRenderState(FLRENDER_TEXTUREFILTER, flag ? 0 : 0x10000);
}

/* the fade colour a model is drawn in: the work's argb, clamped */
static void draw_work_model_fade(WORK *work)
{
    unsigned char a;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    float tmp;

    a = r = g = b = 255;
    if (work->draw_type & 0x400) {
        tmp = work->argb.r;
        if (tmp > 1.0f) {
            tmp = 1.0f;
        } else if (tmp < 0.0f) {
            tmp = 0.0f;
        }
        r = 255.0f * tmp;
        tmp = work->argb.g;
        if (tmp > 1.0f) {
            tmp = 1.0f;
        } else if (tmp < 0.0f) {
            tmp = 0.0f;
        }
        g = 255.0f * tmp;
        tmp = work->argb.b;
        if (tmp > 1.0f) {
            tmp = 1.0f;
        } else if (tmp < 0.0f) {
            tmp = 0.0f;
        }
        b = 255.0f * tmp;
    }
    if (work->draw_type & 0x20) {
        tmp = work->argb.a;
        if (tmp > 1.0f) {
            tmp = 1.0f;
        } else if (tmp < 0.0f) {
            tmp = 0.0f;
        }
        a = 255.0f * tmp;
    }
    flSetRenderState(FLRENDER_FADECOLOR, a << 24 | r << 16 | g << 8 | b);
}

/* a work's model at its pos */
void draw_work_model_sub(WORK *wk)
{
    MTX pmat;
    MTX smat;
    MODEL_CLAY *clay;
    MDLW *model;

    flmatInit(&pmat);
    if (wk->turnang) {
        flmatRotZ33(&pmat, ANG_RAD(-wk->turnang & 0xFFFF));
    }
    if (wk->draw_type & 0x4) {
        flmatRotY33(&pmat, DEG_RAD(wk->ang.y));
    }
    if (wk->draw_type & 0x2) {
        flmatRotX33(&pmat, DEG_RAD(wk->ang.x));
    }
    flmatSetTrans(&pmat, wk->pos.x, wk->pos.y, wk->pos.z);
    if (wk->draw_type & 0x10) {
        flmatMakeScale(&smat, wk->scale.x, wk->scale.y, wk->scale.z);
        flmatMul33_2(&pmat, &smat);
    }
    draw_work_model_fade(wk);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&pmat);
    if (wk->draw_type & 0x4000) {
        flmatMakeTrans(&smat, wk->u, wk->v, 0.0f);
        flmatSetXYZ33(&smat, 0.0f, 0.0f, 0.0f);
    } else {
        flmatInit(&smat);
    }
    flSetRenderState(FLRENDER_UVSCRMATRIX, (unsigned int)&smat);
    model = wk->obj;
    clay = &model->model_ptr[wk->model_id];
    if (clay->clay_handle != -1) {
        clay_attr_set(clay->clay_attr);
        if (wk->src_mode | wk->dst_mode) {
            SetTrnslMode(wk->src_mode, wk->dst_mode);
        }
        flExecuteClay(clay->clay_handle, 0);
    }
    if (wk->src_mode | wk->dst_mode) {
        SetTrnslMode(4, 5);
    }
}

/* a fighter's sprite, with its shadow unless the scroll's shake_type is 6 */
void cptrans_player(PLW *pl)
{
    Vec3 pos;
    Vec3 scl;

    if (!pl->in_screen) {
        return;
    }
    if (pl->trans.pno == -1) {
        return;
    }
    screen_pos((WORK *)pl, &pos, pl->disp_pos.xx.w.h + pl->pl_yure_x, pl->disp_pos.yy.w.h);
    scl.x = pl->scale.x * pl_scale[pl->pl_type_buff][0];
    scl.y = pl->scale.y * pl_scale[pl->pl_type_buff][1];
    scl.z = 1.0f;
    SetTrnslMode(4, 5);
    flSetRenderState(FLRENDER_ZWRITE, 0);
    if (scroll_work.shake_type != 6) {
        cptrans_shd((WORK *)pl, pl->pl_id, &pos, &scl, pl->land_pos);
    }
    cptrans_sub((WORK *)pl, pl->pl_id, &pos, &scl, 1);
    flSetRenderState(FLRENDER_ZWRITE, 1);
    Sys->sys_transnum++;
    sys_obj_prio[pl->obj_prio] += PRIO_STEP;
}

/* an effect work drawn from fighter pl_no's sprites */
void cptrans_bdogef(WORK *wp)
{
    Vec3 pos;
    Vec3 scl;

    if (!wp->in_screen) {
        return;
    }
    if (wp->trans.pno == -1) {
        return;
    }
    screen_pos(wp, &pos, wp->disp_pos.xx.w.h, wp->disp_pos.yy.w.h);
    scl.x = wp->scale.x * pl_scale[wp->pl_type][0];
    scl.y = wp->scale.y * pl_scale[wp->pl_type][1];
    scl.z = 1.0f;
    SetTrnslMode(wp->src_mode, wp->dst_mode);
    flSetRenderState(FLRENDER_ZWRITE, 0);
    cptrans_sub(wp, wp->pl_no, &pos, &scl, 0);
    flSetRenderState(FLRENDER_ZWRITE, 1);
    SetTrnslMode(4, 5);
    Sys->sys_transnum++;
    sys_obj_prio[wp->obj_prio] += PRIO_STEP;
}

/* fighter id's sprite at pos, scaled by scl and tinted by the work's argb; mode 1 for the fighter's palette
   animation */
static void cptrans_sub(WORK *wp, char id, Vec3 *pos, Vec3 *scl, unsigned char mode)
{
    int obj_color;
    unsigned int a;
    unsigned int r;
    unsigned int g;
    unsigned int b;
    MTX mat;

    flmatMakeTrans(&mat, pos->x, pos->y, pos->z);
    if (wp->chr_dir) {
        flmatRotY33(&mat, PI);
    }
    if (wp->turnang) {
        flmatRotZ33(&mat, ANG_RAD(-wp->turnang & 0xFFFF));
    }
    flmatScaleFactor33(&mat, scl->x, scl->y, scl->z);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&mat);
    if (wp->draw_type & 0x20) {
        a = 255.0f * wp->argb.a;
        if (a > 255) {
            a = 255;
        }
    } else {
        a = 255;
    }
    if (wp->draw_type & 0x400) {
        r = 255.0f * wp->argb.r;
        g = 255.0f * wp->argb.g;
        b = 255.0f * wp->argb.b;
        if (r > 255) {
            r = 255;
        }
        if (g > 255) {
            g = 255;
        }
        if (b > 255) {
            b = 255;
        }
    } else {
        r = 255;
        g = 255;
        b = 255;
    }
    obj_color = wp->obj_color;
    if (obj_color >= 8) {
        obj_color = (short)(obj_color - 8);
    }
    if (mode) {
        flMeltTrans2(id, wp->trans.pno, obj_color,
                     (unsigned char)a << 24 | (unsigned char)r << 16 | (unsigned char)g << 8 | (unsigned char)b, 0);
    } else {
        flMeltTrans(&pl_mt[id], wp->trans.pno, obj_color,
                    (unsigned char)a << 24 | (unsigned char)r << 16 | (unsigned char)g << 8 | (unsigned char)b, 0);
    }
}

/* an effect work's model at its 2D position */
void cptrans_effect(WORK *wp)
{
    MTX mat;
    MTX smat;
    MDLW *model;
    FLMaterial *mtl;
    MODEL_CLAY *clay;
    int i;
    Vec3 pos;

    if (!wp->in_screen) {
        return;
    }
    if (wp->trans.pno == -1) {
        return;
    }
    screen_pos(wp, &pos, wp->disp_pos.xx.w.h, wp->disp_pos.yy.w.h);
    pos.x += cam_w[0].pos.x - 320.0f;
    pos.y = 480.0f - pos.y - 95.0f - (95.0f - cam_w[0].pos.y);
    flmatMakeScale(&mat, wp->scale.x, wp->scale.y, wp->scale.z);
    if (wp->turnang) {
        if (wp->chr_dir) {
            flmatRotZ33(&mat, ANG_RAD(0x8000 - wp->turnang & 0xFFFF));
        } else {
            flmatRotZ33(&mat, ANG_RAD(-wp->turnang & 0xFFFF));
        }
    } else if (wp->chr_dir) {
        flmatRotZ33(&mat, PI);
    }
    if (wp->draw_type & 0x4) {
        flmatRotY33(&mat, DEG_RAD(wp->ang.y));
    }
    if (wp->draw_type & 0x2) {
        flmatRotX33(&mat, DEG_RAD(wp->ang.x));
    }
    flmatSetTrans(&mat, pos.x, pos.y, pos.z);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&mat);
    if (wp->draw_type & 0x4000) {
        flmatMakeTrans(&smat, wp->u, wp->v, 0.0f);
        flmatSetXYZ33(&smat, 0.0f, 0.0f, 0.0f);
    } else {
        flmatInit(&smat);
    }
    flSetRenderState(FLRENDER_UVSCRMATRIX, (unsigned int)&smat);
    draw_work_model_fade(wp);
    model = wp->obj;
    clay = &model->model_ptr[wp->model_id];
    mtl = (FLMaterial *)model->material_ptr;
    if (clay->clay_handle != -1) {
        for (i = 0; i < clay->material_list_num; i++) {
            flSetRenderState(FLRENDER_MATERIAL0 + i, (unsigned int)&mtl[clay->material_list[i]]);
        }
        clay_attr_set(clay->clay_attr);
        if (wp->src_mode | wp->dst_mode) {
            SetTrnslMode(wp->src_mode, wp->dst_mode);
        }
        flSetRenderState(FLRENDER_ZWRITE, 0);
        flSetRenderState(FLRENDER_ZOPE, 7);
        flExecuteClay(clay->clay_handle, 0);
    }
    if (wp->src_mode | wp->dst_mode) {
        SetTrnslMode(4, 5);
    }
    Sys->sys_transnum++;
    sys_obj_prio[wp->obj_prio] += PRIO_STEP;
    flSetRenderState(FLRENDER_ZWRITE, 0);
    flSetRenderState(FLRENDER_ZOPE, 3);
}

/* a white rectangle over the whole screen, drawn with blend op 0x400 */
void draw_reverse_screen(void)
{
    FLFillRect prim;
    float z = calc_2d_zpos(-0.1f);

    prim.v1.x = 0.0f;
    prim.v1.y = 0.0f;
    prim.v1.z = z;
    prim.v2.x = 640.0f;
    prim.v2.y = 448.0f;
    prim.v2.z = z;
    prim.c = 0xFFFFFFFF;
    SetTrnslMode(1, 1);
    flSetRenderState(FLRENDER_BLENDOPE, 0x400);
    flps0D00(&prim);
    flSetRenderState(FLRENDER_BLENDOPE, 0);
    SetTrnslMode(4, 5);
}

/* a black rectangle over the whole screen */
void draw_reverse_screen2(void)
{
    FLFillRect prim;
    float z = calc_2d_zpos(-0.1f);

    prim.v1.x = 0.0f;
    prim.v1.y = 0.0f;
    prim.v1.z = z;
    prim.v2.x = 640.0f;
    prim.v2.y = 448.0f;
    prim.v2.z = z;
    prim.c = 0x90000000;
    flps0D00(&prim);
}

/* fighter id's shadow: its sprite upside down and flattened, below land_pos by a third of its height above it */
static void cptrans_shd(WORK *wp, char id, Vec3 *pos, Vec3 *scl, short land_pos)
{
    Vec3 shdscl;
    int y;
    MTX mat;
    Vec3 shdpos;

    y = (wp->disp_pos.yy.w.h - land_pos) / 3;
    screen_pos(wp, &shdpos, wp->disp_pos.xx.w.h, land_pos - y);
    shdscl = *scl;
    shdscl.y = 0.7f;
    flmatMakeTrans(&mat, pos->x, shdpos.y, shdpos.z);
    if (!wp->chr_dir) {
        flmatRotY33(&mat, PI);
    }
    flmatRotZ33(&mat, PI);
    flmatScaleFactor33(&mat, shdscl.x, shdscl.y, shdscl.z);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&mat);
    /* what was done for the colours from 8 up, as cptrans_sub has, is compiled out, leaving only the test */
    if (wp->obj_color >= 8) {
    } else {
    }
    flMeltTrans(&pl_mt[id], wp->trans.pno, wp->obj_color, 0x40010101, 0);
}

/* fills the screen with color */
void draw_fade_screen(unsigned int color)
{
    FLFillRect strip;
    float z = calc_2d_zpos(-0.1f);

    strip.v1.x = 0.0f;
    strip.v2.x = 640.0f;
    strip.v1.y = 0.0f;
    strip.v2.y = 448.0f;
    strip.v1.z = strip.v2.z = z;
    strip.v1.w = strip.v2.w = 1.0f;
    strip.c = color;
    flps0D00(&strip);
}

/* black bars yy high over the top and the bottom of the screen: timer's share of count for SCREEN_OPEN, what is
   left of it otherwise */
void draw_fade_screen2(void)
{
    FLFillRect strip;
    float yy;
    float z = calc_2d_zpos(-0.1f);

    if (ScreenWork.type == SCREEN_OPEN) {
        yy = 224.0f * ScreenWork.timer / ScreenWork.count;
    } else {
        yy = 224.0f * (ScreenWork.count - ScreenWork.timer) / ScreenWork.count;
    }
    strip.v1.x = 0.0f;
    strip.v2.x = 640.0f;
    strip.v1.y = 0.0f;
    strip.v2.y = yy;
    strip.v1.z = strip.v2.z = z;
    strip.v1.w = strip.v2.w = 1.0f;
    strip.c = 0xFF000000;
    flps0D00(&strip);
    strip.v1.x = 0.0f;
    strip.v2.x = 640.0f;
    strip.v1.y = 448.0f - yy;
    strip.v2.y = 448.0f;
    strip.v1.z = strip.v2.z = z;
    strip.v1.w = strip.v2.w = 1.0f;
    strip.c = 0xFF000000;
    flps0D00(&strip);
}

/* a rectangle over the whole screen in the work's argb (black by default), at the depth of -pos.z */
void draw_work_board_sub(WORK *work)
{
    FLFillRect strip;
    unsigned int col;
    float z = calc_2d_zpos(-work->pos.z);

    SetTrnslMode(1, 1);
    col = 0x80000000;
    if (work->draw_type & 0x20) {
        if (work->argb.a < 1.0f) {
            col = (unsigned char)(127.0f * work->argb.a) << 24;
        }
    }
    if (work->draw_type & 0x400) {
        col |= (unsigned char)(255.0f * work->argb.r) << 16;
        col |= (unsigned char)(255.0f * work->argb.g) << 8;
        col |= (unsigned char)(255.0f * work->argb.b);
    }
    strip.v1.x = 0.0f;
    strip.v2.x = 640.0f;
    strip.v1.y = 0.0f;
    strip.v2.y = 448.0f;
    strip.v1.z = strip.v2.z = z;
    strip.v1.w = strip.v2.w = 1.0f;
    strip.c = col;
    flps0D00(&strip);
    SetTrnslMode(4, 5);
}

/* draw_work_board_sub at the depth of pos.z */
void draw_work_board_sub2(WORK *work)
{
    FLFillRect strip;
    unsigned int col;
    float z = calc_2d_zpos(work->pos.z);

    SetTrnslMode(1, 1);
    col = 0x80000000;
    if (work->draw_type & 0x20) {
        if (work->argb.a < 1.0f) {
            col = (unsigned char)(127.0f * work->argb.a) << 24;
        }
    }
    if (work->draw_type & 0x400) {
        col |= (unsigned char)(255.0f * work->argb.r) << 16;
        col |= (unsigned char)(255.0f * work->argb.g) << 8;
        col |= (unsigned char)(255.0f * work->argb.b);
    }
    strip.v1.x = 0.0f;
    strip.v2.x = 640.0f;
    strip.v1.y = 0.0f;
    strip.v2.y = 448.0f;
    strip.v1.z = strip.v2.z = z;
    strip.v1.w = strip.v2.w = 1.0f;
    strip.c = col;
    flps0D00(&strip);
    SetTrnslMode(4, 5);
}

/* the flat rectangle between spr[0] and spr[1], at the depth of -spr[0].pos.z */
void cpBeta(BETA_VTX *spr)
{
    FLFillRect strip;
    float z = calc_2d_zpos(-spr[0].pos.z);

    strip.v1.x = spr[0].pos.x;
    strip.v2.x = spr[1].pos.x;
    strip.v1.y = spr[0].pos.y;
    strip.v2.y = spr[1].pos.y;
    strip.v1.z = strip.v2.z = z;
    strip.v1.w = strip.v2.w = 1.0f;
    strip.c = spr[0].col;
    flps0D00(&strip);
}

/* the depth on screen of the point z in front of the camera. Inlined in the routines above. */
#pragma auto_inline on
float calc_2d_zpos(float z)
{
    MTX mat;
    Vec3 tmp_vec;
    Vec4 trn;

    flmatInit(&mat);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&mat);
    tmp_vec.x = 0.0f;
    tmp_vec.y = 0.0f;
    tmp_vec.z = z;
    flvecrRotTransPers(&trn, &tmp_vec);
    return trn.z;
}
#pragma auto_inline reset
