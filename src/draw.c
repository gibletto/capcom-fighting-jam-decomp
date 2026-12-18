/* Each screen's drawing: the stage, the works of its chains through their cameras, the draw stacks and fades. */
#include "camera.h"
#include "common.h"
#include "demo.h"
#include "draw.h"
#include "drawsub.h"
#include "flps2math.h"
#include "flps2render.h"
#include "font.h"
#include "foundaps2.h"
#include "loader.h"
#include "mtrans.h"
#include "o_over.h"
#include "player.h"
#include "plsub1.h"
#include "scrdisp.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

#define OBJ_PRIO_Z(n) (-0.85f + 0.25f * (n)) /* obj_prio n's depth before any sprite is drawn */

static void draw_stage(void);
static void draw_work_stack(void);
static void camera_pit_grid2(void);

/* ambient light full, bilinear filtering, and the usual blend */
static inline void draw_mode_init(void)
{
    draw_ambience_set(1.0f);
    draw_bilinear_set(1);
    SetTrnslMode(4, 5);
}

/* Sets the view from 300 in front of the origin looking down -z. */
static inline void camera_pit_grid(void)
{
    Vec3 pos;
    Vec3 tar;
    Vec3 up;
    MTX mat;
    FLViewport viewport;

    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 300.0f;
    tar.x = 0.0f;
    tar.y = 0.0f;
    tar.z = -1.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    viewport = acr_viewport;
    flmatrMakeProjection(FLMAT_PROJ, 3000.0f, 1.0f, DEG_RAD(CAM_FOV), CAM_ASPECT);
    flSetRenderState(FLRENDER_VIEWPORT, (unsigned int)&viewport);
    flmatMakeLookAt(&mat, &pos, &tar, &up);
    flSetRenderState(FLRENDER_VIEW, (unsigned int)&mat);
}

/* draws the works of chain on screen: as boards, or as their models */
static inline void draw_work_chain(int chain)
{
    WORK *wk;

    for (wk = Work_chain_top[chain]; wk; wk = wk->work_next) {
        if (wk->in_screen) {
            if (wk->draw_type & 0x10000) {
                draw_work_board_sub(wk);
            } else if (wk->draw_type & 0x40000) {
                draw_work_board_sub2(wk);
            } else if (wk->obj) {
                draw_work_model_sub(wk);
            }
        }
    }
}

void draw_game(void)
{
    draw_ambience_set(1.0f);
    draw_stage();
    if (!Sys->here_busy_flag) {
        FontPutSysStart();
        pl_score_disp();
    }
    if (Sys->akebono_type != 3 || !Sys->akebono_timer) {
        flClear(FLCLEAR_ZBUFFER, 0);
        flSetRenderState(FLRENDER_ZOPE, 3);
        camera_pit_grid();
        draw_work_chain(5);
    }
    draw_bilinear_set(0);
    draw_work_stack();
    if (!Sys->akebono_timer && (Sys->akebono_type || special_req_ck() != 1)) {
        flClear(FLCLEAR_ZBUFFER, 0);
        camera_set_on_stage_grid(0);
        draw_work_stage(8);
    }
    draw_bilinear_set(1);
    if (!Sys->pit_off_flag && (Sys->akebono_type != 3 || !Sys->akebono_timer)) {
        flClear(FLCLEAR_ZBUFFER, 0);
        camera_pit_grid();
        draw_work_chain(6);
    }
    flMeltTransUpdate(&pl_mt[0]);
    flMeltTransUpdate(&pl_mt[1]);
}

void draw_here(void)
{
    draw_mode_init();
    flClear(FLCLEAR_ZBUFFER, 0);
    camera_pit_grid();
    draw_work_chain(9);
}

void draw_dm00(void)
{
    draw_mode_init();
    flClear(FLCLEAR_ZBUFFER, 0);
    camera_pit_grid();
    draw_work_chain(6);
    flClear(FLCLEAR_ZBUFFER, 0);
    draw_work_chain(5);
}

/* The stage, and in a super's freeze its darkened screen by the asking fighter's gauge type, or for some fighters
   their own backdrop, set once and facing them. */
static void draw_stage(void)
{
    char flag;
    char type;
    unsigned char pl;
    unsigned char dir;

    if (!Sys->akebono_timer) {
        flag = 0;
        if (!Sys->akebono_type && special_req_ck() == 1) {
            flag = 1;
        }
        flClear(FLCLEAR_ZBUFFER, 0);
        camera_set_on_stage_grid(0);
        draw_work_stage(7);
        if (flag == 0) {
            Sys->special_req = 0;
        } else if (!Sys->here_busy_flag) {
            pl = !player_work[0].pl_special_req;
            if (pl == 0) {
                dir = 0;
            } else {
                dir = 0x80;
            }
            type = 0;
            if (player_work[pl].pl_type_buff == PL_LEO) type = 7;
            if (player_work[pl].pl_type_buff == PL_KENJI) type = 5;
            if (player_work[pl].pl_type_buff == PL_HAUZER) type = 6;
            if (player_work[pl].pl_type_buff == PL_HYDRON) type = 4;
            if (type == 0) {
                if (player_work[pl].gauge_type == 0) {
                    draw_reverse_screen();
                } else if (player_work[pl].gauge_type != 3) {
                    draw_reverse_screen2();
                }
            } else if (!Sys->special_req) {
                ak_com_set(type | dir);
            }
            Sys->special_req = 1;
        }
    }
}

static void draw_work_stack(void)
{
    WORK *w;
    int trans_level;
    int ctr;
    int n;

    flSetRenderState(FLRENDER_ZOPE, 3);
    sys_obj_prio[0] = OBJ_PRIO_Z(0);
    sys_obj_prio[1] = OBJ_PRIO_Z(1);
    sys_obj_prio[2] = OBJ_PRIO_Z(2);
    sys_obj_prio[3] = OBJ_PRIO_Z(3);
    sys_obj_prio[4] = OBJ_PRIO_Z(4);
    sys_obj_prio[5] = OBJ_PRIO_Z(5);
    sys_obj_prio[6] = OBJ_PRIO_Z(6);
    sys_obj_prio[7] = OBJ_PRIO_Z(7);
    camera_set_on_player_grid(0);
    for (trans_level = TRANS_PRIO_MAX - 1; trans_level >= 0; trans_level--) {
        n = Trans_stk_ctr[trans_level];
        if (n) {
            for (ctr = 0; ctr < n; ctr++) {
                w = Trans_stk_ptr[trans_level][ctr];
                switch (w->chain_no) {
                case 0xFF:
                    cptrans_player((PLW *)w);
                    break;
                case 3:
                case 4:
                    cptrans_effect(w);
                    break;
                default:
                    cptrans_bdogef(w);
                    break;
                }
            }
        }
    }
    flSetRenderState(FLRENDER_ZOPE, 3);
}

void draw_screen(void)
{
    draw_mode_init();
    camera_set_on_cockpit_grid();
    draw_fade_screen(ScreenWork.color);
}

void draw_screen2(void)
{
    draw_mode_init();
    camera_set_on_cockpit_grid();
    draw_fade_screen2();
}

/* the wipe's works are all drawn with the first wipe model, loaded first if need be */
void draw_wipe(void)
{
    WORK *wk;

    draw_mode_init();
    flClear(FLCLEAR_ZBUFFER, 0);
    camera_pit_grid();
    if (!wip_mdlw_ptr[0]) {
        wip_load_model();
    }
    for (wk = Work_chain_top[10]; wk; wk = wk->work_next) {
        if (wk->in_screen) {
            if (wk->draw_type & 0x10000) {
                draw_work_board_sub(wk);
            } else if (wk->draw_type & 0x40000) {
                draw_work_board_sub2(wk);
            } else if (wk->obj) {
                wk->obj = wip_mdlw_ptr[0];
                draw_work_model_sub(wk);
            }
        }
    }
}

void draw_ending(void)
{
    draw_mode_init();
    flClear(FLCLEAR_ZBUFFER, 0);
    camera_pit_grid2();
    draw_work_chain(7);
}

/* Sets the view from camera 2. */
static void camera_pit_grid2(void)
{
    Vec3 pos;
    Vec3 tar;
    Vec3 up;
    MTX mat;
    FLViewport viewport;
    CAMERA_WORK *cam;

    cam = &cam_w[2];
    pos.x = cam->pos.x;
    pos.y = cam->pos.y;
    pos.z = cam->pos.z;
    tar.x = cam->tar.x;
    tar.y = cam->tar.y;
    tar.z = cam->tar.z;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    viewport = acr_viewport;
    flmatrMakeProjection(FLMAT_PROJ, 3000.0f, 1.0f, DEG_RAD(CAM_FOV), CAM_ASPECT);
    flSetRenderState(FLRENDER_VIEWPORT, (unsigned int)&viewport);
    flmatMakeLookAt(&mat, &pos, &tar, &up);
    flSetRenderState(FLRENDER_VIEW, (unsigned int)&mat);
}
