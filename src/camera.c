/* The 3D cameras: set up for a scene, the fight's camera following the scroll, and the screen's shake. */
#include "camera.h"
#include "common.h"
#include "flps2math.h"
#include "flps2render.h"
#include "scroll.h"
#include "sysdemo.h"
#include "work.h"

#define ROLL_RAD(n) (PI * 2.0f * (int)(n) / 65536.0f) /* a roll of 0x10000 is a full turn */

#define HALF_TAN(ang) flTan(DEG_RAD((float)(ang) / 2.0f)) /* the tangent of half a field of view */
#define SHAKE_END 0xFF /* scroll_work.shake_type while the screen is still */

static const Vec3 default_cam_pos = { 0.0f, 0.0f, 0.0f };
static const Vec3 default_cam_tar = { 0.0f, 0.0f, -1.0f };

/* each stage's field of view in the fight, in degrees */
float stage_camera_tbl[10] = {
    29.917732f, 29.917732f, 29.917732f, 29.917732f, 29.917732f,
    29.917732f, 29.917732f, 29.917732f, 29.917732f, 29.917732f,
};

/* the shakes' steps, the screen's offset in each, to -1 */
static const char shake_tbl00[11] = { 4, 0, 3, 0, 2, 0, 1, 0, 1, 0, -1 };
static const char shake_tbl01[15] = { 8, 0, 6, 0, 4, 0, 4, 0, 4, 0, 3, 0, 3, 0, -1 };
static const char shake_tbl02[18] = { 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, -1 };
static const char shake_tbl03[85] = {
    8, 0, 6, 0, 4, 0, 4, 0, 4, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0,
    3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0,
    3, 0, 3, 0, 3, 0, 3, 0, -1,
};

static const char *shake_tbl_tbl[8] = {
    shake_tbl00, shake_tbl01, shake_tbl00, shake_tbl01, shake_tbl00, shake_tbl01, shake_tbl02, shake_tbl03,
};

/* each shake's frames a step: 0, 1, 4, 5 and 7 shake up and down, 2 and 3 side to side, 6 drops the screen */
static const char shake_time_tbl[8] = { 2, 2, 2, 2, 4, 4, 127, 2 };

/* Sets up the four cameras, then the first for the scene: 1 the fight, 3 and 4 at fixed heights. */
void camera_init(int type)
{
    int i;

    for (i = 0; i < 4; i++) {
        cam_w[i].pos = default_cam_pos;
        cam_w[i].tar = default_cam_tar;
        cam_w[i].speed = default_cam_pos;
        cam_w[i].tan = 0.0f;
        cam_w[i].ang = CAM_FOV;
        cam_w[i].tan = HALF_TAN(cam_w[i].ang);
        cam_w[i].shift_y = 0.0f;
        cam_w[i].roll = 0;
        cam_w[i].routine_0 = 0;
        cam_w[i].routine_1 = 0;
        cam_w[i].timer0 = 0;
        cam_w[i].timer1 = 0;
    }
    scroll_work.shake_type = SHAKE_END;
    switch (type) {
    case 1:
        cam_w[0].ang = stage_camera_tbl[stage_type];
        cam_w[0].tan = HALF_TAN(cam_w[0].ang);
        cam_w[0].pos.y = cam_w[0].tar.y = 95.0f;
        cam_w[0].pos.z = 240.0f / HALF_TAN(cam_w[0].ang);
        cam_w[0].shift_y = -0.41f;
        break;
    case 3:
        cam_w[0].tar.y = cam_w[0].pos.y = 60.0f;
        break;
    case 4:
        cam_w[0].tar.y = cam_w[0].pos.y = 4.0f;
        break;
    case 0:
        break;
    }
}

/* The camera's frame: in the fight it follows the scroll and its shake. */
void camera_move(int type)
{
    switch (type) {
    case 1:
        cam_shake_move();
        cam_w[0].pos.x = cam_w[0].tar.x = (scroll_work.pos.xx.w.h + scroll_work.shake_x) * 1.625f;
        cam_w[0].pos.y = cam_w[0].tar.y = (scroll_work.pos.yy.w.h + scroll_work.shake_y) + 95.0f;
        break;
    case 0:
        break;
    }
}

void cam_shake_set(unsigned char type)
{
    scroll_work.shake_type = type;
    scroll_work.shake_idx = 0;
    scroll_work.shake_timer0 = shake_time_tbl[type];
    scroll_work.shake_timer1 = shake_time_tbl[type];
}

/* The shake's frame: its step's offset, till its table's end. */
void cam_shake_move(void)
{
    if (scroll_work.shake_type == SHAKE_END) return;
    if (--scroll_work.shake_timer0 <= 0) {
        scroll_work.shake_timer0 = scroll_work.shake_timer1;
        scroll_work.shake_idx++;
        if (shake_tbl_tbl[scroll_work.shake_type][scroll_work.shake_idx] == -1) {
            scroll_work.shake_type = SHAKE_END;
            scroll_work.shake_idx = 0;
            scroll_work.shake_x = 0;
            scroll_work.shake_y = 0;
            return;
        }
    }
    switch (scroll_work.shake_type) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 7:
        if (scroll_work.pos.yy.w.h < 16) {
            scroll_work.shake_y = shake_tbl_tbl[scroll_work.shake_type][scroll_work.shake_idx] * 2;
        } else {
            scroll_work.shake_y = -(shake_tbl_tbl[scroll_work.shake_type][scroll_work.shake_idx] * 2);
        }
        break;
    case 2:
    case 3:
        if (scroll_work.pos.xx.w.h < 0) {
            scroll_work.shake_x = shake_tbl_tbl[scroll_work.shake_type][scroll_work.shake_idx];
        } else {
            scroll_work.shake_x = -shake_tbl_tbl[scroll_work.shake_type][scroll_work.shake_idx];
        }
        break;
    case 6:
        scroll_work.shake_timer0 = 2;
        if (scroll_work.shake_y > -272) {
            scroll_work.shake_y -= 16;
        } else {
            scroll_work.shake_y = -272;
        }
        break;
    }
}

/* Sets the view and projection from camera type; camera 0 is raised and tilted for the stage. */
void camera_set_on_stage_grid(int type)
{
    static float stage_angle_tbl[20] = {
        7.0f, 0.0f, 7.0f, 0.0f, 7.0f, 0.0f, 7.0f, 0.0f, 7.0f, 0.0f,
        7.0f, 0.0f, 7.0f, 0.0f, 7.0f, 0.0f, 7.0f, 0.0f, 7.0f, 0.0f,
    };
    CAMERA_WORK *cam;
    Vec3 pos;
    Vec3 tar;
    Vec3 up;
    MTX mat;
    FLViewport viewport;
    float x;
    float y;
    float z;
    float dz;

    cam = &cam_w[type];
    pos.x = cam->pos.x;
    pos.y = cam->pos.y;
    pos.z = cam->pos.z;
    tar.x = cam->tar.x;
    tar.y = cam->tar.y;
    tar.z = cam->tar.z;
    if (type == 0) {
        x = tar.x - pos.x;
        z = tar.z - pos.z;
        dz = flSqrt(x * x + z * z);
        y = dz * flTan(DEG_RAD(stage_angle_tbl[stage_type * 2]));
        tar.y += y;
        y = dz * flTan(DEG_RAD(stage_angle_tbl[stage_type * 2 + 1]));
        pos.y += y;
    }
    up.x = flSin(ROLL_RAD(cam->roll));
    up.y = flCos(ROLL_RAD(cam->roll));
    up.z = 0.0f;
    viewport = acr_viewport;
    flmatrMakeProjection(FLMAT_PROJ, 120000.0f, 1.0f, DEG_RAD(cam->ang), CAM_ASPECT);
    flSetRenderState(FLRENDER_VIEWPORT, (unsigned int)&viewport);
    flmatMakeLookAt(&mat, &pos, &tar, &up);
    flSetRenderState(FLRENDER_VIEW, (unsigned int)&mat);
}

/* Sets the view and projection from camera type, raised and tilted for the players. */
void camera_set_on_player_grid(int type)
{
    static float pl_angle_tbl[20] = {
        5.75f, 0.0f, 5.75f, 0.0f, 5.75f, 0.0f, 5.75f, 0.0f, 5.75f, 0.0f,
        5.75f, 0.0f, 5.75f, 0.0f, 5.75f, 0.0f, 5.75f, 0.0f, 5.75f, 0.0f,
    };
    static float pl_cam_tbl[10] = {
        29.618f, 29.618f, 29.618f, 29.618f, 29.618f, 29.618f, 29.618f, 29.618f, 29.618f, 29.618f,
    };
    CAMERA_WORK *cam;
    Vec3 pos;
    Vec3 tar;
    Vec3 up;
    MTX mat;
    float x;
    float y;
    float z;
    float dz;

    cam = &cam_w[type];
    pos.x = cam->pos.x;
    pos.y = cam->pos.y;
    pos.z = cam->pos.z;
    tar.x = cam->tar.x;
    tar.y = cam->tar.y;
    tar.z = cam->tar.z;
    x = tar.x - pos.x;
    z = tar.z - pos.z;
    dz = flSqrt(x * x + z * z);
    y = dz * flTan(DEG_RAD(pl_angle_tbl[stage_type * 2]));
    tar.y += y;
    y = dz * flTan(DEG_RAD(pl_angle_tbl[stage_type * 2 + 1]));
    pos.y += y;
    up.x = flSin(ROLL_RAD(cam->roll));
    up.y = flCos(ROLL_RAD(cam->roll));
    up.z = 0.0f;
    flmatrMakeProjection(FLMAT_PROJ, 1000.0f, 0.1f, DEG_RAD(pl_cam_tbl[stage_type]), CAM_ASPECT);
    flSetRenderState(FLRENDER_VIEWPORT, (unsigned int)&acr_viewport);
    flmatMakeLookAt(&mat, &pos, &tar, &up);
    flSetRenderState(FLRENDER_VIEW, (unsigned int)&mat);
}

/* Sets the view from the origin looking down -z. */
void camera_set_on_cockpit_grid(void)
{
    Vec3 pos;
    Vec3 tar;
    Vec3 up;
    MTX mat;
    FLViewport viewport;

    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    tar.x = 0.0f;
    tar.y = 0.0f;
    tar.z = -1.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    viewport = acr_viewport;
    flmatrMakeProjection(FLMAT_PROJ, 12000.0f, 0.1f, DEG_RAD(CAM_FOV), CAM_ASPECT);
    flSetRenderState(FLRENDER_VIEWPORT, (unsigned int)&viewport);
    flmatMakeLookAt(&mat, &pos, &tar, &up);
    flSetRenderState(FLRENDER_VIEW, (unsigned int)&mat);
}

/* Sets the projection and the full-screen viewport. */
void AR_camera_init(void)
{
    flmatrMakeProjection(FLMAT_PROJ, 3000.0f, 1.0f, DEG_RAD(CAM_FOV), CAM_ASPECT);
    acr_viewport.x = 0;
    acr_viewport.y = 0;
    acr_viewport.width = 640;
    acr_viewport.height = 448;
    acr_viewport.min_z = 0.0f;
    acr_viewport.max_z = 1.0f;
    flSetRenderState(FLRENDER_VIEWPORT, (unsigned int)&acr_viewport);
}
