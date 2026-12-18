/* The 3D camera and the screen shake. */
#ifndef CAMERA_H
#define CAMERA_H

#include "flps2render.h"
#include "work.h"

#define CAM_FOV 73.73978f              /* the cameras' field of view, in degrees */
#define CAM_ASPECT (640.0f / 448.0f) /* the screen's width over its height */

typedef struct _camera_work_ {
    Vec3 pos;            /* 0x00 */
    Vec3 tar;            /* 0x0C */
    Vec3 speed;          /* 0x18 */
    float tan;           /* 0x24 */
    float f_free0;       /* 0x28 */
    float f_free1;       /* 0x2C */
    float ang;           /* 0x30 */
    float shift_y;       /* 0x34 */
    unsigned short roll; /* 0x38 */
    char routine_0;      /* 0x3A */
    char routine_1;      /* 0x3B */
    short timer0;        /* 0x3C */
    short timer1;        /* 0x3E */
} CAMERA_WORK;

extern CAMERA_WORK cam_w[4];
extern FLViewport acr_viewport; /* the screen's viewport, set by AR_camera_init */

void AR_camera_init(void);
void camera_set_on_cockpit_grid(void);
void camera_set_on_player_grid(int type);
void camera_set_on_stage_grid(int type);
void cam_shake_move(void);
void cam_shake_set(unsigned char type);
void camera_move(int type);
void camera_init(int type);

#endif
