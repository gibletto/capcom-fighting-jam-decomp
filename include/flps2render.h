/* The foundation library's render states. */
#ifndef FLPS2RENDER_H
#define FLPS2RENDER_H

#include "flps2vram.h"

enum _FLSETRENDERSTATE {
    FLRENDER_CULL = 0,
    FLRENDER_LIGHTING = 1,
    FLRENDER_SPECULAR = 2,
    FLRENDER_WRAP = 3,
    FLRENDER_TEXSTAGE0 = 4,
    FLRENDER_TEXSTAGE1 = 5,
    FLRENDER_TEXSTAGE2 = 6,
    FLRENDER_TEXSTAGE3 = 7,
    FLRENDER_TEXOPE0 = 8,
    FLRENDER_TEXOPE1 = 9,
    FLRENDER_TEXOPE2 = 10,
    FLRENDER_TEXOPE3 = 11,
    FLRENDER_SCISSOR = 12,
    FLRENDER_BLENDOPE = 13,
    FLRENDER_AMBIENT = 14,
    FLRENDER_FOGCOLOR = 15,
    FLRENDER_FOGSTART = 16,
    FLRENDER_FOGEND = 17,
    FLRENDER_FOGENABLE = 18,
    FLRENDER_FLIP = 19,
    FLRENDER_BACKCOLOR = 20,
    FLRENDER_MATERIAL = 21,
    FLRENDER_VIEW = 22,
    FLRENDER_PROJ = 23,
    FLRENDER_VIEWPORT = 24,
    FLRENDER_UVSCRMATRIX = 25,
    FLRENDER_WORLD0 = 26,  /* to FLRENDER_WORLD31 = 57 */
    FLRENDER_MATERIAL0 = 58, /* to FLRENDER_MATERIAL31 = 89 */
    FLRENDER_LIGHT0 = 90,
    FLRENDER_LIGHT1 = 91,
    FLRENDER_LIGHT2 = 92,
    FLRENDER_SHADER = 93,
    FLRENDER_ALPHABLENDMODE = 94,
    FLRENDER_ALPHATEST = 95,
    FLRENDER_ALPHAREF = 96,
    FLRENDER_ALPHABLENDENABLE = 97,
    FLRENDER_UVSCROLL = 98,
    FLRENDER_TEXTUREFILTER = 99,
    FLRENDER_TEXTUREADDRESSING = 100,
    FLRENDER_RENDERTARGET = 101,
    FLRENDER_FADECOLORENABLE = 102,
    FLRENDER_FADECOLOR = 103,
    FLRENDER_MIPMAPBIAS = 104,
    FLRENDER_MIPMAPARG1 = 105,
    FLRENDER_MIPMAPARG2 = 106,
    FLRENDER_MIPMAPFILTER = 107,
    FLRENDER_ZWRITE = 108,
    FLRENDER_ZOPE = 109,
};

/* the screen's rectangle and depth range, as FLRENDER_VIEWPORT takes it */
typedef struct {
    int x;       /* 0x00 */
    int y;       /* 0x04 */
    int width;   /* 0x08 */
    int height;  /* 0x0C */
    float min_z; /* 0x10 */
    float max_z; /* 0x14 */
} FLViewport;

int flSetRenderState(enum _FLSETRENDERSTATE func, unsigned int value);
int flPS2InitRenderState(void);
int flBeginRender(void);
int flEndRender(void);
void flAdjustScreen(int x, int y);
int flPS2SendRenderState_SCISSOR(int dx, int dy, int dw, int dh, unsigned int flag);
int flPS2SendRenderState_ZBUF(unsigned int render_state, unsigned int flag);
int flPS2SendRenderState_TEST(unsigned int render_state, unsigned int flag);
int flPS2SendRenderState_ALPHA(unsigned int render_state, unsigned int flag);
int flPS2SendRenderState_TEX1(unsigned int render_state, unsigned int flag);
int flPS2SetTextureRegister(unsigned int th, unsigned long *texA, unsigned long *tex1, unsigned long *tex0,
                            unsigned long *clamp, unsigned long *miptbp1, unsigned long *miptbp2, unsigned int render_ope);
void flPS2CheckUV(FLTexture *lpflTexture, unsigned short *u, unsigned short *v);
short flPS2ConvScreenX(short x);
short flPS2ConvScreenY(short y);
float flPS2ConvScreenFX(float x);
float flPS2ConvScreenFY(float y);
float flPS2ConvScreenFZ(float z);
unsigned int flPS2ConvColor(unsigned int c, int type);

#endif
