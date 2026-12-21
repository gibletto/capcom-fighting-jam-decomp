/* The native renderer's copy of the decomp's acrsdk/ps2/flps2ps.c (NATIVE.md):
   what differs from it is the native path's. The sprites, lines and triangles are each one primitive command in the
   native queue (native.h's native_prim), their vertices' registers as their packets listed them; flPS2psAddQueue
   sets those of the packet another module builds (bootsub.c's box, a REGLIST) through native_reg. */
/* The foundation library's screen sprites, lines and triangles: each built in the scratchpad as a GS packet, then
   copied out and queued for VIF1. */
#include "eestruct.h"
#include "flps2asm.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "foundaps2.h"
#include "native.h"
#pragma inline_depth(4)

/* the GS's colour from flPS2ConvColor's 0xAARRGGBB */
#define PS_RGBAQ(c, q) SCE_GS_SET_RGBAQ((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF, (c >> 24) & 0xFF, q)

/* the bits of a float, as the GS's Q, S and T take it */
#define PS_FLOAT_BITS(f) (*(unsigned int *)&(f))

/* the registers of a packet's REGLIST GIF tags, from tag to end, through the native queue as the GIF would write
   them (each tag's PRE first, NOPs passed over), if set: 1 if that's all the packet is, else 0 */
static int ps_reglist(unsigned long *tag, unsigned long *end, int set)
{
    for (;;) {
        unsigned long *data = tag + 2;
        unsigned int nloop;
        unsigned int nreg;
        unsigned int i;
        unsigned int k;

        if (tag + 2 > end || (tag[0] >> 58 & 3) != SCE_GIF_REGLIST) {
            return 0;
        }
        nloop = tag[0] & 0x7FFF;
        nreg = tag[0] >> 60 & 0xF;
        if (nreg == 0) {
            nreg = 16;
        }
        if (data + nloop * nreg > end) {
            return 0;
        }
        if (set && (tag[0] >> 46 & 1)) {
            native_reg(SCE_GS_PRIM, tag[0] >> 47 & 0x7FF);
        }
        for (i = 0; i < nloop; i++) {
            for (k = 0; k < nreg; k++, data++) {
                int reg = tag[1] >> (k * 4) & 0xF;

                if (reg == 0xE) {
                    return 0; /* (an A+D: PACKED's only) */
                }
                if (set && reg != 0xF) {
                    native_reg(reg, *data);
                }
            }
        }
        if (tag[0] >> 15 & 1) {
            return 1;
        }
        tag = data + (nloop * nreg & 1);
    }
}

/* Copies the packet in dma_data out of the scratchpad and queues it for VIF1, which sends it on to the GS once the
   GIF's paths are free; a packet of REGLISTs (bootsub.c's box) only sets their registers through the native queue. */
#pragma auto_inline on /* Inlined in flps0008, flPS2DrawLine, flPS2DrawTriangle, flps0D00 and flps0F00. */
int flPS2psAddQueue(QWORD *dma_data)
{
    unsigned int qwc;
    unsigned int *dst;

    qwc = (dma_data->UI32[0] & 0x7FFF) + 1;
    dma_data->UI32[0] |= DMA_TAG_IRQ;
    dma_data->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    dma_data->UI32[3] = SCE_VIF1_SET_DIRECTHL(qwc - 1, 0);
    if (ps_reglist((unsigned long *)(dma_data + 1), (unsigned long *)(dma_data + qwc), 0)) {
        ps_reglist((unsigned long *)(dma_data + 1), (unsigned long *)(dma_data + qwc), 1);
        return 1;
    }
    dst = (unsigned int *)flPS2GetSystemTmpBuff(qwc * 16, 16);
    flPS2_Mem_move16_16A(dma_data, dst, qwc);
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS((unsigned int)dst) | (FL_QUEUE_PRIMITIVE << 28), (unsigned int)dst, &flPs2VIF1Control);
    return 1;
}
#pragma auto_inline reset

/* Queues a textured sprite (FLStrip) from its UV corners, in the current texture flCTH. */
int flps0008(FLStrip *ptr)
{
    FLTexture *lpflTexture;
    short x;
    short y;
    unsigned int c;
    NativeVertex v[2];

    if (flPs2State.DrawDisable) {
        return 1;
    }
    lpflTexture = &flTexture[FL_TEXTURE_NO(flCTH)];
    c = flPS2ConvColor(ptr->c, 0);
    v[0].flags = NATIVE_V_RGBAQ | NATIVE_V_UV;
    v[0].rgbaq = PS_RGBAQ(c, 1);
    flPS2CheckUV(lpflTexture, (unsigned short *)&ptr->t1.u, (unsigned short *)&ptr->t1.v);
    v[0].uv = SCE_GS_SET_UV(ptr->t1.u << 4, ptr->t1.v << 4);
    x = flPS2ConvScreenX(ptr->x);
    y = flPS2ConvScreenY(ptr->y);
    v[0].xyz = SCE_GS_SET_XYZ((flPs2State.D2dOffsetX + x) << 4, (flPs2State.D2dOffsetY + y) << 4,
                              (unsigned int)flPs2State.ZBuffMax);
    flPS2CheckUV(lpflTexture, (unsigned short *)&ptr->t2.u, (unsigned short *)&ptr->t2.v);
    v[1].flags = NATIVE_V_UV;
    v[1].uv = SCE_GS_SET_UV(ptr->t2.u << 4, ptr->t2.v << 4);
    x = flPS2ConvScreenX(ptr->x + ptr->w);
    y = flPS2ConvScreenY(ptr->y + ptr->h);
    v[1].xyz = SCE_GS_SET_XYZ((flPs2State.D2dOffsetX + x) << 4, (flPs2State.D2dOffsetY + y) << 4,
                              (unsigned int)flPs2State.ZBuffMax);
    native_prim(SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 1, 0, 1, 0, 0), 2, v);
    return 1;
}

/* a screen vertex's corner, as the lines, triangles and untextured rectangles send it */
static unsigned long ps_xyz(float vx, float vy, float vz)
{
    float x = flPS2ConvScreenFX(vx);
    float y = flPS2ConvScreenFY(vy);
    float z = flPS2ConvScreenFZ(vz);

    return SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                          (unsigned int)z);
}

/* Queues a Gouraud-shaded line. */
int flPS2DrawLine(FLLine *ptr)
{
    unsigned int c;
    NativeVertex v[2];

    if (flPs2State.DrawDisable) {
        return 1;
    }
    c = flPS2ConvColor(ptr->c1, 1);
    v[0].flags = NATIVE_V_RGBAQ;
    v[0].rgbaq = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    v[0].xyz = ps_xyz(ptr->v1.x, ptr->v1.y, ptr->v1.z);
    c = flPS2ConvColor(ptr->c2, 1);
    v[1].flags = NATIVE_V_RGBAQ;
    v[1].rgbaq = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v2.w));
    v[1].xyz = ps_xyz(ptr->v2.x, ptr->v2.y, ptr->v2.z);
    native_prim(SCE_GS_SET_PRIM(SCE_GS_PRIM_LINE, 1, 0, 0, 1, 0, 0, 0, 0), 2, v);
    return 1;
}

/* Queues a Gouraud-shaded triangle. */
int flPS2DrawTriangle(FLTriangle *ptr)
{
    unsigned int c;
    NativeVertex v[3];

    if (flPs2State.DrawDisable) {
        return 1;
    }
    c = flPS2ConvColor(ptr->c1, 1);
    v[0].flags = NATIVE_V_RGBAQ;
    v[0].rgbaq = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    v[0].xyz = ps_xyz(ptr->v1.x, ptr->v1.y, ptr->v1.z);
    c = flPS2ConvColor(ptr->c2, 1);
    v[1].flags = NATIVE_V_RGBAQ;
    v[1].rgbaq = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v2.w));
    v[1].xyz = ps_xyz(ptr->v2.x, ptr->v2.y, ptr->v2.z);
    c = flPS2ConvColor(ptr->c3, 1);
    v[2].flags = NATIVE_V_RGBAQ;
    v[2].rgbaq = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    v[2].xyz = ps_xyz(ptr->v3.x, ptr->v3.y, ptr->v3.z);
    native_prim(SCE_GS_SET_PRIM(SCE_GS_PRIM_TRI, 1, 0, 0, 1, 0, 0, 0, 0), 3, v);
    return 1;
}

/* Queues an untextured rectangle (FLFillRect). */
int flps0D00(FLFillRect *ptr)
{
    unsigned int c;
    NativeVertex v[2];

    if (flPs2State.DrawDisable) {
        return 1;
    }
    c = flPS2ConvColor(ptr->c, 1);
    v[0].flags = NATIVE_V_RGBAQ;
    v[0].rgbaq = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    v[0].xyz = ps_xyz(ptr->v1.x, ptr->v1.y, ptr->v1.z);
    v[1].flags = 0;
    v[1].xyz = ps_xyz(ptr->v2.x, ptr->v2.y, ptr->v2.z);
    native_prim(SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 1, 0, 0, 0, 0), 2, v);
    return 1;
}

/* a sprite's corner sent as S and T: its screen place, its depth from v's */
static unsigned long ps_xyz_st(float vx, float vy, float vz)
{
    float x = vx - flPs2State.ScreenOffsetX;

    return SCE_GS_SET_XYZ(
        (int)(flPs2State.D2dOffsetX + x) << 4,
        (int)(flPs2State.D2dOffsetY + (flPs2State.InterlaceMode == 0 ? 0.5f * (vy - flPs2State.ScreenOffsetY)
                                                                     : vy - flPs2State.ScreenOffsetY))
            << 4,
        (unsigned int)(-0.5f * (vz - 1.0f) * flPs2State.ZBuffMax));
}

/* Queues a textured sprite (FLSprite), its corners' texture coordinates sent as S and T. */
int flps0F00(FLSprite *ptr)
{
    float s;
    float t;
    unsigned int c;
    NativeVertex v[2];

    if (flPs2State.DrawDisable) {
        return 1;
    }
    c = flPS2ConvColor(ptr->c, 0);
    v[0].flags = NATIVE_V_RGBAQ | NATIVE_V_ST;
    v[0].rgbaq = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    s = ptr->t1.s * ptr->v1.w;
    t = ptr->t1.t * ptr->v1.w;
    v[0].st = SCE_GS_SET_ST(PS_FLOAT_BITS(s), PS_FLOAT_BITS(t));
    v[0].xyz = ps_xyz_st(ptr->v1.x, ptr->v1.y, ptr->v1.z);
    s = ptr->t2.s * ptr->v2.w;
    t = ptr->t2.t * ptr->v2.w;
    v[1].flags = NATIVE_V_ST;
    v[1].st = SCE_GS_SET_ST(PS_FLOAT_BITS(s), PS_FLOAT_BITS(t));
    v[1].xyz = ps_xyz_st(ptr->v2.x, ptr->v2.y, ptr->v2.z);
    native_prim(SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 1, 0, 0, 0, 0), 2, v);
    return 1;
}
