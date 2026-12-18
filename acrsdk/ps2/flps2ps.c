/* The foundation library's screen sprites, lines and triangles: each built in the scratchpad as a GS packet, then
   copied out and queued for VIF1. */
#include "eestruct.h"
#include "flps2asm.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "foundaps2.h"
#pragma inline_depth(4)

/* the packets are built at the scratchpad's start, and their colours and corners written in from the third
   quadword on */
#define PS_PACKET ((QWORD *)FL_SPR_ADRS)
#define PS_WORK ((unsigned long *)(FL_SPR_ADRS + 0x28))
#define PS_HEAD_QWC 3 /* the DMA tag, the GIF tag, and the prim with the first colour */

/* the GS's colour from flPS2ConvColor's 0xAARRGGBB */
#define PS_RGBAQ(c, q) SCE_GS_SET_RGBAQ((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF, (c >> 24) & 0xFF, q)

/* the bits of a float, as the GS's Q, S and T take it */
#define PS_FLOAT_BITS(f) (*(unsigned int *)&(f))

/* Copies the packet in dma_data out of the scratchpad and queues it for VIF1, which sends it on to the GS once the
   GIF's paths are free. */
#pragma auto_inline on /* Inlined in flps0008, flPS2DrawLine, flPS2DrawTriangle, flps0D00 and flps0F00. */
int flPS2psAddQueue(QWORD *dma_data)
{
    unsigned int qwc;
    unsigned int *dst;

    qwc = (dma_data->UI32[0] & 0x7FFF) + 1;
    dst = (unsigned int *)flPS2GetSystemTmpBuff(qwc * 16, 16);
    dma_data->UI32[0] |= DMA_TAG_IRQ;
    dma_data->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    dma_data->UI32[3] = SCE_VIF1_SET_DIRECTHL(qwc - 1, 0);
    flPS2_Mem_move16_16A(dma_data, dst, qwc);
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS((unsigned int)dst) | (FL_QUEUE_PRIMITIVE << 28), (unsigned int)dst, &flPs2VIF1Control);
    return 1;
}
#pragma auto_inline reset

/* Queues a textured sprite (FLStrip) from its UV corners, in the current texture flCTH. */
int flps0008(FLStrip *ptr)
{
    FLTexture *lpflTexture;
    unsigned long *work_ptr;
    short x;
    short y;
    unsigned int c;
    static unsigned long DrawSpr2TF_data[10] = {
        DMA_TAG_END | 4,
        0,
        SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_REGLIST, 6),
        SCE_GS_PRIM | SCE_GS_RGBAQ << 4 | SCE_GS_UV << 8 | SCE_GS_XYZ2 << 12 | SCE_GS_UV << 16 | SCE_GS_XYZ2 << 20,
        SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 1, 0, 1, 0, 0),
    };

    if (flPs2State.DrawDisable) {
        return 1;
    }
    flPS2_Mem_move16_16A(DrawSpr2TF_data, PS_PACKET, PS_HEAD_QWC);
    lpflTexture = &flTexture[FL_TEXTURE_NO(flCTH)];
    work_ptr = PS_WORK;
    c = flPS2ConvColor(ptr->c, 0);
    *work_ptr++ = PS_RGBAQ(c, 1);
    flPS2CheckUV(lpflTexture, (unsigned short *)&ptr->t1.u, (unsigned short *)&ptr->t1.v);
    *work_ptr++ = SCE_GS_SET_UV(ptr->t1.u << 4, ptr->t1.v << 4);
    x = flPS2ConvScreenX(ptr->x);
    y = flPS2ConvScreenY(ptr->y);
    *work_ptr++ = SCE_GS_SET_XYZ((flPs2State.D2dOffsetX + x) << 4, (flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)flPs2State.ZBuffMax);
    flPS2CheckUV(lpflTexture, (unsigned short *)&ptr->t2.u, (unsigned short *)&ptr->t2.v);
    *work_ptr++ = SCE_GS_SET_UV(ptr->t2.u << 4, ptr->t2.v << 4);
    x = flPS2ConvScreenX(ptr->x + ptr->w);
    y = flPS2ConvScreenY(ptr->y + ptr->h);
    *work_ptr++ = SCE_GS_SET_XYZ((flPs2State.D2dOffsetX + x) << 4, (flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)flPs2State.ZBuffMax);
    flPS2psAddQueue(PS_PACKET);
    return 1;
}

/* Queues a Gouraud-shaded line. */
int flPS2DrawLine(FLLine *ptr)
{
    unsigned long *work_ptr;
    float x;
    float y;
    float z;
    unsigned int c;
    static unsigned long DrawLine_data[10] = {
        DMA_TAG_END | 4,
        0,
        SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_REGLIST, 5),
        SCE_GS_PRIM | SCE_GS_RGBAQ << 4 | SCE_GS_XYZ2 << 8 | SCE_GS_RGBAQ << 12 | SCE_GS_XYZ2 << 16,
        SCE_GS_SET_PRIM(SCE_GS_PRIM_LINE, 1, 0, 0, 1, 0, 0, 0, 0),
    };

    if (flPs2State.DrawDisable) {
        return 1;
    }
    flPS2_Mem_move16_16A(DrawLine_data, PS_PACKET, PS_HEAD_QWC);
    work_ptr = PS_WORK;
    c = flPS2ConvColor(ptr->c1, 1);
    *work_ptr++ = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    x = flPS2ConvScreenFX(ptr->v1.x);
    y = flPS2ConvScreenFY(ptr->v1.y);
    z = flPS2ConvScreenFZ(ptr->v1.z);
    *work_ptr++ = SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)z);
    c = flPS2ConvColor(ptr->c2, 1);
    *work_ptr++ = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v2.w));
    x = flPS2ConvScreenFX(ptr->v2.x);
    y = flPS2ConvScreenFY(ptr->v2.y);
    z = flPS2ConvScreenFZ(ptr->v2.z);
    *work_ptr++ = SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)z);
    flPS2psAddQueue(PS_PACKET);
    return 1;
}

/* Queues a Gouraud-shaded triangle. */
int flPS2DrawTriangle(FLTriangle *ptr)
{
    unsigned long *work_ptr;
    float x;
    float y;
    float z;
    unsigned int c;
    static unsigned long DrawTriangle_data[12] = {
        DMA_TAG_END | 5,
        0,
        SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_REGLIST, 7),
        SCE_GS_PRIM | SCE_GS_RGBAQ << 4 | SCE_GS_XYZ2 << 8 | SCE_GS_RGBAQ << 12 | SCE_GS_XYZ2 << 16 |
            SCE_GS_RGBAQ << 20 | SCE_GS_XYZ2 << 24,
        SCE_GS_SET_PRIM(SCE_GS_PRIM_TRI, 1, 0, 0, 1, 0, 0, 0, 0),
    };

    if (flPs2State.DrawDisable) {
        return 1;
    }
    flPS2_Mem_move16_16A(DrawTriangle_data, PS_PACKET, PS_HEAD_QWC);
    work_ptr = PS_WORK;
    c = flPS2ConvColor(ptr->c1, 1);
    *work_ptr++ = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    x = flPS2ConvScreenFX(ptr->v1.x);
    y = flPS2ConvScreenFY(ptr->v1.y);
    z = flPS2ConvScreenFZ(ptr->v1.z);
    *work_ptr++ = SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)z);
    c = flPS2ConvColor(ptr->c2, 1);
    *work_ptr++ = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v2.w));
    x = flPS2ConvScreenFX(ptr->v2.x);
    y = flPS2ConvScreenFY(ptr->v2.y);
    z = flPS2ConvScreenFZ(ptr->v2.z);
    *work_ptr++ = SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)z);
    c = flPS2ConvColor(ptr->c3, 1);
    *work_ptr++ = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    x = flPS2ConvScreenFX(ptr->v3.x);
    y = flPS2ConvScreenFY(ptr->v3.y);
    z = flPS2ConvScreenFZ(ptr->v3.z);
    *work_ptr++ = SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)z);
    flPS2psAddQueue(PS_PACKET);
    return 1;
}

/* Queues an untextured rectangle (FLFillRect). */
int flps0D00(FLFillRect *ptr)
{
    unsigned long *work_ptr;
    float x;
    float y;
    float z;
    unsigned int c;
    static unsigned long DrawSpr3DF_data[8] = {
        DMA_TAG_END | 3,
        0,
        SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_REGLIST, 4),
        SCE_GS_PRIM | SCE_GS_RGBAQ << 4 | SCE_GS_XYZ2 << 8 | SCE_GS_XYZ2 << 12,
        SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 1, 0, 0, 0, 0),
    };

    if (flPs2State.DrawDisable) {
        return 1;
    }
    flPS2_Mem_move16_16A(DrawSpr3DF_data, PS_PACKET, PS_HEAD_QWC);
    work_ptr = PS_WORK;
    c = flPS2ConvColor(ptr->c, 1);
    *work_ptr++ = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    x = flPS2ConvScreenFX(ptr->v1.x);
    y = flPS2ConvScreenFY(ptr->v1.y);
    z = flPS2ConvScreenFZ(ptr->v1.z);
    *work_ptr++ = SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)z);
    x = flPS2ConvScreenFX(ptr->v2.x);
    y = flPS2ConvScreenFY(ptr->v2.y);
    z = flPS2ConvScreenFZ(ptr->v2.z);
    *work_ptr++ = SCE_GS_SET_XYZ((int)(flPs2State.D2dOffsetX + x) << 4, (int)(flPs2State.D2dOffsetY + y) << 4,
                                 (unsigned int)z);
    flPS2psAddQueue(PS_PACKET);
    return 1;
}

/* Queues a textured sprite (FLSprite), its corners' texture coordinates sent as S and T. */
int flps0F00(FLSprite *ptr)
{
    unsigned long *work_ptr;
    float s;
    float t;
    unsigned int c;
    float x;
    static unsigned long DrawSpr3DTF_data[10] = {
        DMA_TAG_END | 4,
        0,
        SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_REGLIST, 6),
        SCE_GS_PRIM | SCE_GS_RGBAQ << 4 | SCE_GS_ST << 8 | SCE_GS_XYZ2 << 12 | SCE_GS_ST << 16 | SCE_GS_XYZ2 << 20,
        SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 1, 0, 0, 0, 0),
    };

    if (flPs2State.DrawDisable) {
        return 1;
    }
    flPS2_Mem_move16_16A(DrawSpr3DTF_data, PS_PACKET, PS_HEAD_QWC);
    work_ptr = PS_WORK;
    c = flPS2ConvColor(ptr->c, 0);
    *work_ptr++ = PS_RGBAQ(c, PS_FLOAT_BITS(ptr->v1.w));
    s = ptr->t1.s * ptr->v1.w;
    t = ptr->t1.t * ptr->v1.w;
    *work_ptr++ = SCE_GS_SET_ST(PS_FLOAT_BITS(s), PS_FLOAT_BITS(t));
    x = ptr->v1.x - flPs2State.ScreenOffsetX;
    *work_ptr++ = SCE_GS_SET_XYZ(
        (int)(flPs2State.D2dOffsetX + x) << 4,
        (int)(flPs2State.D2dOffsetY + (flPs2State.InterlaceMode == 0 ? 0.5f * (ptr->v1.y - flPs2State.ScreenOffsetY)
                                                                     : ptr->v1.y - flPs2State.ScreenOffsetY))
            << 4,
        (unsigned int)(-0.5f * (ptr->v1.z - 1.0f) * flPs2State.ZBuffMax));
    s = ptr->t2.s * ptr->v2.w;
    t = ptr->t2.t * ptr->v2.w;
    *work_ptr++ = SCE_GS_SET_ST(PS_FLOAT_BITS(s), PS_FLOAT_BITS(t));
    x = ptr->v2.x - flPs2State.ScreenOffsetX;
    *work_ptr++ = SCE_GS_SET_XYZ(
        (int)(flPs2State.D2dOffsetX + x) << 4,
        (int)(flPs2State.D2dOffsetY + (flPs2State.InterlaceMode == 0 ? 0.5f * (ptr->v2.y - flPs2State.ScreenOffsetY)
                                                                     : ptr->v2.y - flPs2State.ScreenOffsetY))
            << 4,
        (unsigned int)(-0.5f * (ptr->v2.z - 1.0f) * flPs2State.ZBuffMax));
    flPS2psAddQueue(PS_PACKET);
    return 1;
}
