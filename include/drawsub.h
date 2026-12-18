/* 2D drawing helpers. */
#ifndef DRAWSUB_H
#define DRAWSUB_H

#include "work.h"

/* one corner of a flat-coloured rectangle */
typedef struct {
    Vec3 pos;           /* 0x00 */
    struct {
        float u;
        float v;
    } uv;               /* 0x0C */
    unsigned int col;   /* 0x14 */
} BETA_VTX;

#include "player.h"

float calc_2d_zpos(float z);
void cpBeta(BETA_VTX *spr);
void draw_work_board_sub2(WORK *work);
void draw_work_board_sub(WORK *work);
void draw_fade_screen2(void);
void draw_fade_screen(unsigned int color);
void draw_reverse_screen2(void);
void draw_reverse_screen(void);
void cptrans_effect(WORK *wp);
void cptrans_bdogef(WORK *wp);
void cptrans_player(PLW *pl);
void draw_work_model_sub(WORK *wk);
void draw_bilinear_set(int flag);
void draw_ambience_set(float ambience);

#endif
