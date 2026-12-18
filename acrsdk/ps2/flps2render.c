/* The foundation library's render states: flSetRenderState and the GS registers it sends, the texture registers,
   and the conversions from screen coordinates and colours to the GS's. */
#include "eestruct.h"
#include "flps2d3d.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2math.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "foundaps2.h"
#include "prilay.h"

/* Marks the frame as being drawn. */
int flBeginRender(void)
{
    flPs2State.SystemStatus = 1;
    return 1;
}

/* Marks the frame as drawn. */
int flEndRender(void)
{
    flPs2State.SystemStatus = 2;
    return 1;
}

/* Sends the fog colour (0x00RRGGBB). */
static inline int flPS2SendRenderState_FOGCOL(unsigned int fogcol)
{
    unsigned int qwc;
    unsigned int keep_ptr;
    QWORD *lpWork;

    lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x30, 16);
    qwc = 2;
    keep_ptr = (unsigned int)lpWork;
    lpWork->UI64[0] = (qwc + DMA_TAG_END) | DMA_TAG_IRQ;
    lpWork->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    lpWork->UI32[3] = SCE_VIF1_SET_DIRECTHL(qwc, 0);
    lpWork++;
    lpWork->UI64[0] = SCE_GIF_SET_TAG(qwc - 1, 1, 0, 0, SCE_GIF_PACKED, 1);
    lpWork->UI64[1] = SCE_GIF_PACKED_AD;
    lpWork++;
    lpWork->UI64[0] = SCE_GS_SET_FOGCOL((fogcol >> 16) & 0xFF, (fogcol >> 8) & 0xFF, fogcol & 0xFF);
    lpWork->UI64[1] = SCE_GS_FOGCOL;
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(keep_ptr), keep_ptr, &flPs2VIF1Control);
    return 1;
}

/* Sends the GS the system's starting render states, then sets the frame texture's scales and the identity
   matrix. */
int flPS2InitRenderState(void)
{
    int wk0;

    flInitPhaseStarted();
    flPS2SendRenderState_ALPHA(flSystemRenderOperation, 2);
    flPS2SendRenderState_TEST(flSystemRenderOperation, 2);
    flPS2SendRenderState_ZBUF(flSystemRenderOperation, 2);
    flPS2SendRenderState_SCISSOR(0, 0, flWidth, flHeight, 2);
    flPS2SendRenderState_FOGCOL(flFogColor);
    flPS2SendRenderState_TEX1(flSystemRenderOperation, 0);
    flPs2FBA = 0;
    flInitPhaseFinished();

    for (wk0 = 0; flWidth > (1 << wk0); wk0++) {
    }
    flPS2FrameTexScaleX = (float)flWidth / (float)(1 << wk0);
    for (wk0 = 0; flHeight > (1 << wk0); wk0++) {
    }
    flPS2FrameTexScaleY = (float)flHeight / (float)(1 << wk0);
    flPS2INITMATRIX.m._11 = 1.0f;
    flPS2INITMATRIX.m._12 = 0.0f;
    flPS2INITMATRIX.m._13 = 0.0f;
    flPS2INITMATRIX.m._14 = 0.0f;
    flPS2INITMATRIX.m._21 = 0.0f;
    flPS2INITMATRIX.m._22 = 1.0f;
    flPS2INITMATRIX.m._23 = 0.0f;
    flPS2INITMATRIX.m._24 = 0.0f;
    flPS2INITMATRIX.m._31 = 0.0f;
    flPS2INITMATRIX.m._32 = 0.0f;
    flPS2INITMATRIX.m._33 = 1.0f;
    flPS2INITMATRIX.m._34 = 0.0f;
    flPS2INITMATRIX.m._41 = 0.0f;
    flPS2INITMATRIX.m._42 = 0.0f;
    flPS2INITMATRIX.m._43 = 0.0f;
    flPS2INITMATRIX.m._44 = 1.0f;
    return 1;
}

/* Sends the texture th names (and its palette) to the GS as texture 1's registers. */
static inline int flPS2SendTextureRegister(unsigned int th)
{
    static unsigned long psTexture_data[16] = {
        DMA_TAG_END | 7,
        0,
        SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1),
        SCE_GIF_PACKED_AD,
        0,
        SCE_GS_TEXA,
        0,
        SCE_GS_TEX1_1,
        0,
        SCE_GS_TEX0_1,
        0,
        SCE_GS_CLAMP_1,
        0,
        SCE_GS_MIPTBP1_1,
        0,
        SCE_GS_MIPTBP2_1,
    };

    if (!flPS2SetTextureRegister(th, &psTexture_data[4], &psTexture_data[6], &psTexture_data[8], &psTexture_data[10],
                                 &psTexture_data[12], &psTexture_data[14], flSystemRenderOperation)) {
        return 0;
    }
    flPS2psAddQueue((QWORD *)psTexture_data);
    return 1;
}

/* Sets render state func to value, which holds a pointer, a float or a colour as the state needs. */
int flSetRenderState(enum _FLSETRENDERSTATE func, unsigned int value)
{
    unsigned int work;
    unsigned int th;
    FLViewport *viewport;

    if (func >= FLRENDER_WORLD0 && func < FLRENDER_MATERIAL0) {
        if (value != 0) {
            flMATRIX[func - FLRENDER_WORLD0] = *(MTX *)value;
        }
        return 1;
    }
    if (func >= FLRENDER_MATERIAL0 && func < FLRENDER_LIGHT0) {
        flMATERIAL[func - FLRENDER_MATERIAL0] = *(FLMaterial *)value;
        return 1;
    }
    if (func >= FLRENDER_LIGHT0 && func < FLRENDER_SHADER) {
        flLIGHT[func - FLRENDER_LIGHT0] = *(FLLight *)value;
        flvecNormalize(&flLIGHT[func - FLRENDER_LIGHT0].direction);
        flLIGHT[func - FLRENDER_LIGHT0].diffuse.a = 0.0f;
        flLIGHT[func - FLRENDER_LIGHT0].specular.a = 0.0f;
        flPS2ATTENUATION1[func - FLRENDER_LIGHT0] = 1.0f / flLIGHT[func - FLRENDER_LIGHT0].Attenuation1;
        return 1;
    }

    switch (func) {
    case FLRENDER_CULL:
        flSystemRenderState &= ~0x60;
        flSystemRenderState |= value;
        break;
    case FLRENDER_WRAP:
        break;
    case FLRENDER_LIGHTING:
        flSystemRenderState &= ~0xF00;
        switch (value) {
        case 0x200:
            flSystemRenderState |= 0x200;
            break;
        case 0x100:
            flSystemRenderState |= 0x100;
            break;
        case 0x300:
            flSystemRenderState |= 0x300;
            break;
        case 0x400:
            flSystemRenderState |= 0x400;
            break;
        case 0x500:
            flSystemRenderState |= 0x500;
            break;
        case 0x600:
            flSystemRenderState |= 0x600;
            break;
        case 0x700:
            flSystemRenderState |= 0x700;
            break;
        case 0x800:
            flSystemRenderState |= 0x800;
            break;
        case 0:
            break;
        }
        break;
    case FLRENDER_SPECULAR:
        flSystemRenderState &= ~0x1C;
        switch (value) {
        case 4:
        case 8:
        case 12:
        case 16:
        case 20:
        case 24:
            flSystemRenderState |= value;
            break;
        default:
        case 0:
            break;
        }
        break;
    case FLRENDER_TEXSTAGE0:
    case FLRENDER_TEXSTAGE1:
    case FLRENDER_TEXSTAGE2:
    case FLRENDER_TEXSTAGE3:
        th = value;
        if (func == FLRENDER_TEXSTAGE0) {
            flReloadTexture(1, &th);
            flPS2SendTextureRegister(th);
            flCTH = th;
        }
        flTextureStage[func - FLRENDER_TEXSTAGE0] = th;
        break;
    case FLRENDER_TEXOPE0:
    case FLRENDER_TEXOPE1:
    case FLRENDER_TEXOPE2:
    case FLRENDER_TEXOPE3:
        break;
    case FLRENDER_SCISSOR:
        flSystemRenderState &= ~0x80;
        if (value == 1) {
            flSystemRenderState |= 0x80;
        }
        break;
    case FLRENDER_BLENDOPE:
        work = flSystemRenderOperation & 0xC00;
        if (work != value) {
            flSystemRenderOperation &= ~0xC00;
            flSystemRenderOperation |= value;
            flPS2SendRenderState_ALPHA(flSystemRenderOperation, 0);
        }
        break;
    case FLRENDER_ALPHABLENDMODE:
        work = flSystemRenderOperation & 0xFF;
        if (work != value) {
            flSystemRenderOperation &= ~0xFF;
            flSystemRenderOperation |= value;
            flPS2SendRenderState_ALPHA(flSystemRenderOperation, 0);
        }
        break;
    case FLRENDER_ALPHABLENDENABLE:
        work = flSystemRenderOperation & 0x1000000;
        if (work != value) {
            flSystemRenderOperation &= ~0x1000000;
            flSystemRenderOperation |= value;
            flPS2SendRenderState_ALPHA(flSystemRenderOperation, 0);
        }
        break;
    case FLRENDER_AMBIENT:
        flAmbient = (unsigned int)value;
        flPS2Ambient[0] = ((flAmbient >> 16) & 0xFF) / 255.0f;
        flPS2Ambient[1] = ((flAmbient >> 8) & 0xFF) / 255.0f;
        flPS2Ambient[2] = (flAmbient & 0xFF) / 255.0f;
        work = (flAmbient >> 24) & 0xFF;
        if (work == 0xFF) {
            flPS2Ambient[3] = 128.0f;
        } else if (work != 0) {
            work >>= 1;
            if (work == 0) {
                work = 1;
            }
            flPS2Ambient[3] = work;
        } else {
            flPS2Ambient[3] = 0.0f;
        }
        break;
    case FLRENDER_FOGCOLOR:
        if (flFogColor != value) {
            flFogColor = value;
            flPS2SendRenderState_FOGCOL(flFogColor);
        }
        break;
    case FLRENDER_FOGSTART:
        flFogStart = *(float *)&value;
        break;
    case FLRENDER_FOGEND:
        flFogEnd = *(float *)&value;
        break;
    case FLRENDER_FOGENABLE:
        flSystemRenderState &= ~0x18000;
        if (value == 0x8000) {
            flSystemRenderState |= 0x8000;
        }
        break;
    case FLRENDER_FLIP:
        break;
    case FLRENDER_BACKCOLOR:
        flPs2State.FrameClearColor = value;
        break;
    case FLRENDER_MATERIAL:
        flSystemRenderState &= ~3;
        if (value != 0 && value == 2) {
            flSystemRenderState |= 2;
        }
        break;
    case FLRENDER_VIEW:
        flMATRIX[FLMAT_VIEW] = *(MTX *)value;
        break;
    case FLRENDER_PROJ:
        flMATRIX[FLMAT_PROJ] = *(MTX *)value;
        flmatMul(&flPS2VIEWPROJ, &flMATRIX[FLMAT_PROJ], &flMATRIX[FLMAT_VIEWPORT]);
        flmatMul(&flACRVIEWPROJ, &flMATRIX[FLMAT_PROJ], &flACRVIEWPORT);
        break;
    case FLRENDER_VIEWPORT:
        viewport = (FLViewport *)value;
        flmatrMakeViewport(FLMAT_VIEWPORT, viewport->x, viewport->y, viewport->width, viewport->height,
                           viewport->min_z, viewport->max_z);
        break;
    case FLRENDER_UVSCRMATRIX:
        flMATRIX[FLMAT_TEXTURE] = *(MTX *)value;
        break;
    case FLRENDER_SHADER:
        flSystemRenderState &= 0xFFFFFF;
        flSystemRenderState |= value;
        break;
    case FLRENDER_ALPHATEST:
        switch (value) {
        case 2:
            value = 0x100000;
            break;
        case 5:
            value = 0x280000;
            break;
        case 4:
            value = 0x200000;
            break;
        case 6:
            value = 0x300000;
            break;
        case 0:
            value = 0;
            break;
        case 7:
            value = 0x380000;
            break;
        case 1:
            value = 0x80000;
            break;
        case 3:
            value = 0x180000;
            break;
        }
        work = flSystemRenderOperation & 0x380000;
        if (work != value) {
            flSystemRenderOperation &= ~0x380000;
            flSystemRenderOperation |= value;
            flPS2SendRenderState_TEST(flSystemRenderOperation, 0);
        }
        break;
    case FLRENDER_ALPHAREF:
        if (value != flAlphaRefValue) {
            flAlphaRefValue = value;
            flPS2SendRenderState_TEST(flSystemRenderOperation, 0);
        }
        break;
    case FLRENDER_UVSCROLL:
        flSystemRenderState &= ~0x4000;
        if (value != 0) {
            flSystemRenderState |= 0x4000;
        }
        break;
    case FLRENDER_TEXTUREFILTER:
        flSystemRenderOperation &= ~0x10000;
        if (value == 0x10000) {
            flSystemRenderOperation |= 0x10000;
        }
        flPS2SendRenderState_TEX1(flSystemRenderOperation, 0);
        break;
    case FLRENDER_TEXTUREADDRESSING:
        flSystemRenderOperation &= ~0x60000;
        if (value != 0 && value == 0x20000) {
            flSystemRenderOperation |= 0x20000;
        }
        break;
    case FLRENDER_RENDERTARGET:
        break;
    case FLRENDER_FADECOLORENABLE:
        flSystemRenderState &= ~0x20000;
        if (value == 1) {
            flSystemRenderState |= 0x20000;
        }
        break;
    case FLRENDER_FADECOLOR:
        flFadeColor = value;
        flPS2FadeColor[0] = ((flFadeColor >> 16) & 0xFF) / 255.0f;
        flPS2FadeColor[1] = ((flFadeColor >> 8) & 0xFF) / 255.0f;
        flPS2FadeColor[2] = (flFadeColor & 0xFF) / 255.0f;
        flPS2FadeColor[3] = ((flFadeColor >> 24) & 0xFF) / 255.0f;
        break;
    case FLRENDER_MIPMAPBIAS:
        break;
    case FLRENDER_MIPMAPARG1:
        flMipmapL = value;
        break;
    case FLRENDER_MIPMAPARG2:
        flMipmapK = value;
        break;
    case FLRENDER_MIPMAPFILTER:
        work = flSystemRenderOperation & 0xC00000;
        if (work != value) {
            flSystemRenderOperation &= ~0xC00000;
            flSystemRenderOperation |= value;
        }
        break;
    case FLRENDER_ZWRITE:
        if (value == 1) {
            value = 0x8000;
        } else {
            value = 0;
        }
        work = flSystemRenderOperation & 0x8000;
        if (work != value) {
            flSystemRenderOperation &= ~0x8000;
            flSystemRenderOperation |= value;
            flPS2SendRenderState_ZBUF(flSystemRenderOperation, 0);
        }
        break;
    case FLRENDER_ZOPE:
        switch (value) {
        case 2:
        case 4:
        case 5:
        case 6:
            break;
        case 0:
            value = 0;
            break;
        case 7:
            value = 0x7000;
            break;
        case 1:
            value = 0x1000;
            break;
        case 3:
            value = 0x3000;
            break;
        }
        work = flSystemRenderOperation & 0x7000;
        if (work != value) {
            flSystemRenderOperation &= ~0x7000;
            flSystemRenderOperation |= value;
            flPS2SendRenderState_TEST(flSystemRenderOperation, 0);
        }
        break;
    default:
        break;
    }
    return 1;
}

/* Sends the scissor rectangle, clipped to the screen, for context 1 (flag 0), 2 (flag 1) or both (flag 2). */
int flPS2SendRenderState_SCISSOR(int dx, int dy, int dw, int dh, unsigned int flag)
{
    int dx2;
    int dy2;
    unsigned int qwc;
    unsigned int keep_ptr;
    QWORD *lpWork;

    if (dx < 0) {
        dx = 0;
    }
    if (dx + dw > flWidth) {
        dw = flWidth - dx;
    }
    dx2 = dx + dw - 1;
    if (dy < 0) {
        dy = 0;
    }
    if (dy + dh > flHeight) {
        dh = flHeight - dy;
    }
    dy2 = dy + dh - 1;
    if (flag != 2) {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x30, 16);
        qwc = 2;
    } else {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x40, 16);
        qwc = 3;
    }
    keep_ptr = (unsigned int)lpWork;
    lpWork->UI64[0] = (qwc + DMA_TAG_END) | DMA_TAG_IRQ;
    lpWork->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    lpWork->UI32[3] = SCE_VIF1_SET_DIRECT(qwc, 0);
    lpWork++;
    lpWork->UI64[0] = SCE_GIF_SET_TAG(qwc - 1, 1, 0, 0, SCE_GIF_PACKED, 1);
    lpWork->UI64[1] = SCE_GIF_PACKED_AD;
    lpWork++;
    switch (flag) {
    case 0:
        flPs2State.RenderSCISSORValue1[0] = dx;
        flPs2State.RenderSCISSORValue1[1] = dy;
        flPs2State.RenderSCISSORValue1[2] = dx2;
        flPs2State.RenderSCISSORValue1[3] = dy2;
        flPs2State.RenderSCISSORStatus1 = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        lpWork->UI64[0] = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        lpWork->UI64[1] = SCE_GS_SCISSOR_1;
        break;
    case 1:
        flPs2State.RenderSCISSORValue2[0] = dx;
        flPs2State.RenderSCISSORValue2[1] = dy;
        flPs2State.RenderSCISSORValue2[2] = dx2;
        flPs2State.RenderSCISSORValue2[3] = dy2;
        flPs2State.RenderSCISSORStatus2 = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        lpWork->UI64[0] = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        lpWork->UI64[1] = SCE_GS_SCISSOR_2;
        break;
    case 2:
        flPs2State.RenderSCISSORValue1[0] = dx;
        flPs2State.RenderSCISSORValue1[1] = dy;
        flPs2State.RenderSCISSORValue1[2] = dx2;
        flPs2State.RenderSCISSORValue1[3] = dy2;
        flPs2State.RenderSCISSORStatus1 = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        flPs2State.RenderSCISSORValue2[0] = dx;
        flPs2State.RenderSCISSORValue2[1] = dy;
        flPs2State.RenderSCISSORValue2[2] = dx2;
        flPs2State.RenderSCISSORValue2[3] = dy2;
        flPs2State.RenderSCISSORStatus2 = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        lpWork->UI64[0] = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        lpWork->UI64[1] = SCE_GS_SCISSOR_1;
        lpWork++;
        lpWork->UI64[0] = SCE_GS_SET_SCISSOR(dx, dx2, dy, dy2);
        lpWork->UI64[1] = SCE_GS_SCISSOR_2;
        break;
    }
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(keep_ptr), keep_ptr, &flPs2VIF1Control);
    return 1;
}

/* Sends ZBUF, its writes masked unless render_state has 0x8000, for context 1, 2 or both as flag says. */
int flPS2SendRenderState_ZBUF(unsigned int render_state, unsigned int flag)
{
    unsigned int qwc;
    unsigned int keep_ptr;
    unsigned long zbuf;
    QWORD *lpWork;
    int zbp;
    int psm;
    int zmsk;

    if ((render_state & 0x8000) == 0x8000) {
        zmsk = 0;
    } else {
        zmsk = 1;
    }
    zbp = flPs2State.ZBuffAdrs >> 5;
    psm = flPs2State.ZBuffForm;
    zbuf = SCE_GS_SET_ZBUF(zbp, psm, zmsk);
    if (flag != 2) {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x30, 16);
        qwc = 2;
    } else {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x40, 16);
        qwc = 3;
    }
    keep_ptr = (unsigned int)lpWork;
    lpWork->UI64[0] = (qwc + DMA_TAG_END) | DMA_TAG_IRQ;
    lpWork->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    lpWork->UI32[3] = SCE_VIF1_SET_DIRECT(qwc, 0);
    lpWork++;
    lpWork->UI64[0] = SCE_GIF_SET_TAG(qwc - 1, 1, 0, 0, SCE_GIF_PACKED, 1);
    lpWork->UI64[1] = SCE_GIF_PACKED_AD;
    lpWork++;
    switch (flag) {
    case 0:
        lpWork->UI64[0] = flPs2State.RenderZBUFStatus1 = zbuf;
        lpWork->UI64[1] = SCE_GS_ZBUF_1;
        break;
    case 1:
        lpWork->UI64[0] = flPs2State.RenderZBUFStatus2 = zbuf;
        lpWork->UI64[1] = SCE_GS_ZBUF_2;
        break;
    case 2:
        lpWork->UI64[0] = flPs2State.RenderZBUFStatus2 = flPs2State.RenderZBUFStatus1 = zbuf;
        lpWork->UI64[1] = SCE_GS_ZBUF_1;
        lpWork++;
        lpWork->UI64[0] = zbuf;
        lpWork->UI64[1] = SCE_GS_ZBUF_2;
        break;
    }
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(keep_ptr), keep_ptr, &flPs2VIF1Control);
    return 1;
}

/* Sends TEST: the alpha test against flAlphaRefValue and the depth test render_state asks for. */
int flPS2SendRenderState_TEST(unsigned int render_state, unsigned int flag)
{
    unsigned int qwc;
    unsigned int keep_ptr;
    QWORD *lpWork;
    unsigned long test;
    int ate;
    int atst;
    int aref;
    int afail;
    int date;
    int datm;
    int zte;
    int ztst;

    ate = 1;
    afail = 0;
    aref = flAlphaRefValue;
    if (aref == 0xFF) {
        aref = 0x80;
    } else if (aref != 0) {
        aref >>= 1;
        if (aref == 0) {
            aref = 1;
        }
    }
    switch (render_state & 0x380000) {
    case 0:
        atst = 0;
        break;
    case 0x380000:
        atst = 1;
        break;
    case 0x80000:
        atst = 2;
        break;
    case 0x180000:
        atst = 3;
        break;
    case 0x100000:
        atst = 4;
        break;
    case 0x300000:
        atst = 5;
        break;
    case 0x200000:
        atst = 6;
        break;
    case 0x280000:
        atst = 7;
        break;
    }
    date = 0;
    datm = 0;
    zte = 1;
    switch (render_state & 0x7000) {
    case 0x1000:
        ztst = 3;
        break;
    case 0x3000:
        ztst = 2;
        break;
    case 0x7000:
        ztst = 1;
        break;
    case 0:
        ztst = 0;
        break;
    case 0x2000:
    case 0x5000:
    case 0x4000:
    case 0x6000:
        ztst = 1;
        break;
    }
    test = SCE_GS_SET_TEST(ate, atst, aref, afail, date, datm, zte, ztst);
    if (flag != 2) {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x30, 16);
        qwc = 2;
    } else {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x40, 16);
        qwc = 3;
    }
    keep_ptr = (unsigned int)lpWork;
    lpWork->UI64[0] = (qwc + DMA_TAG_END) | DMA_TAG_IRQ;
    lpWork->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    lpWork->UI32[3] = SCE_VIF1_SET_DIRECT(qwc, 0);
    lpWork++;
    lpWork->UI64[0] = SCE_GIF_SET_TAG(qwc - 1, 1, 0, 0, SCE_GIF_PACKED, 1);
    lpWork->UI64[1] = SCE_GIF_PACKED_AD;
    lpWork++;
    switch (flag) {
    case 0:
        flPs2State.RenderTESTStatus1 = test;
        lpWork->UI64[0] = test;
        lpWork->UI64[1] = SCE_GS_TEST_1;
        break;
    case 1:
        flPs2State.RenderTESTStatus2 = test;
        lpWork->UI64[0] = test;
        lpWork->UI64[1] = SCE_GS_TEST_2;
        break;
    case 2:
        flPs2State.RenderTESTStatus1 = test;
        flPs2State.RenderTESTStatus2 = test;
        lpWork->UI64[0] = test;
        lpWork->UI64[1] = SCE_GS_TEST_1;
        lpWork++;
        lpWork->UI64[0] = test;
        lpWork->UI64[1] = SCE_GS_TEST_2;
        break;
    }
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(keep_ptr), keep_ptr, &flPs2VIF1Control);
    return 1;
}

/* Sends ALPHA: the blend render_state asks for, for context 1, 2 or both as flag says. */
int flPS2SendRenderState_ALPHA(unsigned int render_state, unsigned int flag)
{
    unsigned int qwc;
    unsigned int keep_ptr;
    unsigned long alpha;
    QWORD *lpWork;
    unsigned int blend_ope;

    if (flag != 2) {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x30, 16);
        qwc = 2;
    } else {
        lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x40, 16);
        qwc = 3;
    }
    keep_ptr = (unsigned int)lpWork;
    lpWork->UI64[0] = (qwc + DMA_TAG_END) | DMA_TAG_IRQ;
    lpWork->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    lpWork->UI32[3] = SCE_VIF1_SET_DIRECT(qwc, 0);
    lpWork++;
    lpWork->UI64[0] = SCE_GIF_SET_TAG(qwc - 1, 1, 0, 0, SCE_GIF_PACKED, 1);
    lpWork->UI64[1] = SCE_GIF_PACKED_AD;
    lpWork++;
    blend_ope = render_state & 0xC00;
    if (blend_ope == 0) {
        switch (render_state & 0xF) {
        case 1:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(0, 2, 2, 1, 128);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(0, 2, 2, 2, 128);
                break;
            case 0x20:
                alpha = SCE_GS_SET_ALPHA(1, 2, 0, 0, 0);
                break;
            case 0x30:
                alpha = SCE_GS_SET_ALPHA(2, 1, 0, 0, 0);
                break;
            case 0x40:
                alpha = SCE_GS_SET_ALPHA(1, 2, 1, 0, 0);
                break;
            case 0x50:
                alpha = SCE_GS_SET_ALPHA(2, 1, 1, 0, 0);
                break;
            default:
                return 0;
            }
            break;
        case 0:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(2, 2, 2, 1, 128);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 2, 2, 2, 128);
                break;
            case 0x20:
                alpha = SCE_GS_SET_ALPHA(1, 2, 0, 2, 0);
                break;
            case 0x30:
                alpha = SCE_GS_SET_ALPHA(2, 1, 0, 1, 0);
                break;
            case 0x40:
                alpha = SCE_GS_SET_ALPHA(1, 2, 1, 2, 0);
                break;
            case 0x50:
                alpha = SCE_GS_SET_ALPHA(2, 1, 1, 1, 0);
                break;
            default:
                return 0;
            }
            break;
        case 2:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(0, 2, 0, 1, 0);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(0, 2, 0, 2, 0);
                break;
            case 0x30:
                alpha = SCE_GS_SET_ALPHA(0, 1, 0, 1, 0);
                break;
            default:
                return 0;
            }
            break;
        case 3:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 0, 0, 0, 0);
                break;
            case 0x20:
                alpha = SCE_GS_SET_ALPHA(1, 0, 0, 0, 0);
                break;
            default:
                return 0;
            }
            break;
        case 4:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(0, 2, 1, 1, 0);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(0, 2, 1, 2, 0);
                break;
            case 0x50:
                alpha = SCE_GS_SET_ALPHA(0, 1, 1, 1, 0);
                break;
            default:
                return 0;
            }
            break;
        case 5:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 0, 1, 0, 0);
                break;
            case 0x40:
                alpha = SCE_GS_SET_ALPHA(1, 0, 1, 0, 0);
                break;
            default:
                return 0;
            }
            break;
        default:
            return 0;
        }
    } else if (blend_ope == 0x400) {
        switch (render_state & 0xF) {
        case 1:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(0, 9, 8, 0, 128);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 10, 2, 0, 128);
                break;
            default:
                return 0;
            }
            break;
        case 0:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(2, 9, 8, 0, 128);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 10, 8, 0, 128);
                break;
            case 0x20:
                alpha = SCE_GS_SET_ALPHA(2, 1, 0, 2, 0);
                break;
            case 0x40:
                alpha = SCE_GS_SET_ALPHA(2, 1, 1, 2, 0);
                break;
            default:
                return 0;
            }
            break;
        case 2:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(0, 2, 0, 2, 0);
                break;
            case 0x20:
                alpha = SCE_GS_SET_ALPHA(0, 1, 0, 2, 0);
                break;
            default:
                return 0;
            }
            break;
        case 3:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 0, 0, 0, 0);
                break;
            default:
                return 0;
            }
            break;
        case 4:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(0, 2, 1, 2, 0);
                break;
            case 0x40:
                alpha = SCE_GS_SET_ALPHA(0, 1, 1, 2, 0);
                break;
            default:
                return 0;
            }
            break;
        case 5:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 1, 1, 1, 0);
                break;
            default:
                return 0;
            }
            break;
        default:
            return 0;
        }
    } else if (blend_ope == 0x800) {
        switch (render_state & 0xF) {
        case 1:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(1, 0, 2, 2, 128);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 0, 2, 2, 128);
                break;
            default:
                return 0;
            }
            break;
        case 0:
            switch (render_state & 0xF0) {
            case 0x10:
                alpha = SCE_GS_SET_ALPHA(1, 2, 2, 2, 128);
                break;
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 2, 2, 2, 128);
                break;
            case 0x20:
                alpha = SCE_GS_SET_ALPHA(1, 2, 0, 2, 0);
                break;
            case 0x30:
                alpha = SCE_GS_SET_ALPHA(2, 1, 0, 1, 0);
                break;
            case 0x40:
                alpha = SCE_GS_SET_ALPHA(1, 2, 1, 2, 0);
                break;
            case 0x50:
                alpha = SCE_GS_SET_ALPHA(2, 1, 1, 1, 0);
                break;
            default:
                return 0;
            }
            break;
        case 2:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 0, 0, 2, 0);
                break;
            case 0x20:
                alpha = SCE_GS_SET_ALPHA(1, 0, 0, 2, 0);
                break;
            default:
                return 0;
            }
            break;
        case 4:
            switch (render_state & 0xF0) {
            case 0:
                alpha = SCE_GS_SET_ALPHA(2, 0, 1, 2, 0);
                break;
            case 0x40:
                alpha = SCE_GS_SET_ALPHA(1, 0, 1, 2, 0);
                break;
            default:
                return 0;
            }
            break;
        default:
            return 0;
        }
    }
    if (!(render_state & 0x1000000)) {
        alpha = SCE_GS_SET_ALPHA(0, 2, 2, 2, 128);
    }
    switch (flag) {
    case 0:
        lpWork->UI64[0] = alpha;
        lpWork->UI64[1] = SCE_GS_ALPHA_1;
        break;
    case 1:
        lpWork->UI64[0] = alpha;
        lpWork->UI64[1] = SCE_GS_ALPHA_2;
        break;
    case 2:
        lpWork->UI64[0] = alpha;
        lpWork->UI64[1] = SCE_GS_ALPHA_1;
        lpWork++;
        lpWork->UI64[0] = alpha;
        lpWork->UI64[1] = SCE_GS_ALPHA_2;
        break;
    }
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(keep_ptr), keep_ptr, &flPs2VIF1Control);
    return 1;
}

/* Sends TEX1, point or bilinear filtered as render_state's 0x10000 bit says, for context 1 (flag 0) or 2. */
int flPS2SendRenderState_TEX1(unsigned int render_state, unsigned int flag)
{
    unsigned int keep_ptr;
    QWORD *lpWork;
    unsigned int qwc;

    lpWork = (QWORD *)flPS2GetSystemTmpBuff(0x30, 16);
    qwc = 2;
    keep_ptr = (unsigned int)lpWork;
    lpWork->UI64[0] = (qwc + DMA_TAG_END) | DMA_TAG_IRQ;
    lpWork->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    lpWork->UI32[3] = SCE_VIF1_SET_DIRECT(qwc, 0);
    lpWork++;
    lpWork->UI64[0] = SCE_GIF_SET_TAG(qwc - 1, 1, 0, 0, SCE_GIF_PACKED, 1);
    lpWork->UI64[1] = SCE_GIF_PACKED_AD;
    lpWork++;
    if ((render_state & 0x10000) == 0x10000) {
        lpWork->UI64[0] = SCE_GS_SET_TEX1(0, 0, 0, 0, 0, 0, 0);
    } else {
        lpWork->UI64[0] = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
    }
    if (flag == 0) {
        lpWork->UI64[1] = SCE_GS_TEX1_1;
    } else {
        lpWork->UI64[1] = SCE_GS_TEX1_2;
    }
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(keep_ptr), keep_ptr, &flPs2VIF1Control);
    return 1;
}

/* Fills in the TEXA, TEX1, TEX0, CLAMP, MIPTBP1 and MIPTBP2 values for texture th (and its palette), filtered and
   wrapped as render_ope's FLRENDER_TEXTUREFILTER (0x10000), FLRENDER_TEXTUREADDRESSING (0x60000) and
   FLRENDER_MIPMAPFILTER (0xC00000) bits say. Returns 0 if the texture or its palette is not in VRAM. */
int flPS2SetTextureRegister(unsigned int th, unsigned long *texA, unsigned long *tex1, unsigned long *tex0,
                            unsigned long *clamp, unsigned long *miptbp1, unsigned long *miptbp2, unsigned int render_ope)
{
    FLTexture *lpflTexture;
    FLTexture *lpflPalette;
    short dbw;
    unsigned int lp0;
    int dw;
    int mip_tbp[6];
    int mip_dbw[6];

    lpflTexture = &flTexture[FL_TEXTURE_NO(th)];
    if (FL_TEXTURE_ID(th) == 0) {
        return 0;
    }
    if (lpflTexture->tbp == 0) {
        return 0;
    }
    if (lpflTexture->vram_on_flag == 0) {
        return 0;
    }
    if (lpflTexture->desc & PL_DESC_INDEXED) {
        if (FL_PALETTE_ID(th) == 0) {
            return 0;
        }
        lpflPalette = &flPalette[FL_PALETTE_NO(th)];
        if (lpflPalette->tbp == 0) {
            return 0;
        }
        if (lpflPalette->vram_on_flag == 0) {
            return 0;
        }
    }

    if (!(render_ope & 0xC00000) || lpflTexture->tex_num == 1) {
        if ((render_ope & 0x10000) == 0x10000) {
            tex1[0] = SCE_GS_SET_TEX1(0, 0, 0, 0, 0, 0, 0);
        } else {
            tex1[0] = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
        }
    } else if ((render_ope & 0xC00000) == 0x400000) {
        if ((render_ope & 0x10000) == 0x10000) {
            tex1[0] = SCE_GS_SET_TEX1(0, lpflTexture->tex_num - 1, 0, 2, 0, flMipmapL, (flMipmapK << 4) & 0xFFF);
        } else {
            tex1[0] = SCE_GS_SET_TEX1(0, lpflTexture->tex_num - 1, 1, 4, 0, flMipmapL, (flMipmapK << 4) & 0xFFF);
        }
    } else {
        if ((render_ope & 0x10000) == 0x10000) {
            tex1[0] = SCE_GS_SET_TEX1(0, lpflTexture->tex_num - 1, 0, 3, 0, flMipmapL, (flMipmapK << 4) & 0xFFF);
        } else {
            tex1[0] = SCE_GS_SET_TEX1(0, lpflTexture->tex_num - 1, 1, 5, 0, flMipmapL, (flMipmapK << 4) & 0xFFF);
        }
    }

    dbw = lpflTexture->width / 64;
    if (dbw == 0) {
        dbw = 1;
    }
    if (lpflTexture->desc & PL_DESC_INDEXED) {
        lpflPalette = &flPalette[FL_PALETTE_NO(th)];
        if (lpflPalette->bitdepth == 3) {
            texA[0] = SCE_GS_SET_TEXA(0x80, 0, 0x80);
        } else {
            texA[0] = SCE_GS_SET_TEXA(0, 0, 0x80);
        }
        tex0[0] = SCE_GS_SET_TEX0(lpflTexture->tbp, dbw, lpflTexture->format, lpflTexture->tw, lpflTexture->th, 1, 0,
                                  lpflPalette->tbp, lpflPalette->format, 0, 0, 2);
    } else {
        if (lpflTexture->bitdepth == 3) {
            texA[0] = SCE_GS_SET_TEXA(0x80, 0, 0x80);
        } else {
            texA[0] = SCE_GS_SET_TEXA(0, 0, 0x80);
        }
        tex0[0] = SCE_GS_SET_TEX0(lpflTexture->tbp, dbw, lpflTexture->format, lpflTexture->tw, lpflTexture->th, 1, 0,
                                  0, 0, 0, 0, 0);
    }

    switch (render_ope & 0x60000) {
    case 0:
        clamp[0] = 0;
        break;
    case 0x20000:
    default:
        clamp[0] = SCE_GS_SET_CLAMP(2, 2, 0, lpflTexture->width, 0, lpflTexture->height);
        break;
    }

    miptbp1[0] = 0;
    miptbp2[0] = 0;
    if (lpflTexture->tex_num > 1) {
        for (lp0 = 0; lp0 < 6; lp0++) {
            mip_tbp[lp0] = 0;
            mip_dbw[lp0] = 0;
        }
        dw = lpflTexture->width >> 1;
        for (lp0 = 0; lp0 < lpflTexture->tex_num - 1; lp0++) {
            mip_tbp[lp0] = flPS2GetVramTransAdrs(lpflTexture, lp0 + 1);
            mip_dbw[lp0] = dw / 64;
            if (mip_dbw[lp0] == 0) {
                mip_dbw[lp0] = 1;
            }
            dw >>= 1;
        }
        miptbp1[0] = SCE_GS_SET_MIPTBP1(mip_tbp[0], mip_dbw[0], mip_tbp[1], mip_dbw[1], mip_tbp[2], mip_dbw[2]);
        miptbp2[0] = SCE_GS_SET_MIPTBP2(mip_tbp[3], mip_dbw[3], mip_tbp[4], mip_dbw[4], mip_tbp[5], mip_dbw[5]);
    }
    return 1;
}

/* Clamps a texel position to the texture. */
void flPS2CheckUV(FLTexture *lpflTexture, unsigned short *u, unsigned short *v)
{
    if (*u > lpflTexture->width) {
        *u = lpflTexture->width;
    }
    if (*v > lpflTexture->height) {
        *v = lpflTexture->height;
    }
}

/* The GS's x and y for a screen position: a field is half the height when not interlaced. */
short flPS2ConvScreenX(short x)
{
    x -= flPs2State.ScreenOffsetX;
    return x;
}

short flPS2ConvScreenY(short y)
{
    y -= flPs2State.ScreenOffsetY;
    if (flPs2State.InterlaceMode == 0) {
        y >>= 1;
    }
    return y;
}

float flPS2ConvScreenFX(float x)
{
    x -= flPs2State.ScreenOffsetX;
    return x;
}

float flPS2ConvScreenFY(float y)
{
    y -= flPs2State.ScreenOffsetY;
    if (flPs2State.InterlaceMode == 0) {
        y *= 0.5f;
    }
    return y;
}

/* The GS's depth for z: 1 gives 0 and -1 gives ZBuffMax. */
float flPS2ConvScreenFZ(float z)
{
    z -= 1.0f;
    z *= -0.5f;
    z *= flPs2State.ZBuffMax;
    return z;
}

/* The GS's colour for c (0xAARRGGBB): its alpha, and for type 0 its red, green and blue too, halved to the GS's 0 to
   0x80. */
unsigned int flPS2ConvColor(unsigned int c, int type)
{
    int lp0;
    unsigned char col[4];

    col[0] = c >> 16;
    col[1] = c >> 8;
    col[2] = c;
    col[3] = c >> 24;
    if (type == 0) {
        for (lp0 = 0; lp0 < 4; lp0++) {
            if (col[lp0] == 0xFF) {
                col[lp0] = 0x80;
            } else if (col[lp0] != 0) {
                col[lp0] >>= 1;
                if (col[lp0] == 0) {
                    col[lp0] = 1;
                }
            }
        }
    } else {
        if (col[3] == 0xFF) {
            col[3] = 0x80;
        } else if (col[3] != 0) {
            col[3] >>= 1;
            if (col[3] == 0) {
                col[3] = 1;
            }
        }
    }
    return (col[3] << 24) | (col[0] << 16) | (col[1] << 8) | col[2];
}

/* Moves the picture on the display, by even lines when not interlaced. */
void flAdjustScreen(int x, int y)
{
    if (flPs2State.InterlaceMode == 0) {
        y &= ~1;
    }
    flPs2State.ScreenAdjustX = x;
    flPs2State.ScreenAdjustY = y;
}
