/* The foundation library's base: starting the system, the GS's double buffer and display, and the frame's flip. */
#include "boot.h"
#include "eekernel.h"
#include "eeregs.h"
#include "eestruct.h"
#include "fladx.h"
#include "acrmw.h"
#include "flpad.h"
#include "flps2asm.h"
#include "flps2d3d.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "foundaps2.h"
#include "libcdvd.h"
#include "libdma.h"
#include "libgraph.h"
#include "libvu0.h"
#include "memfound.h"
#include "prilay.h"
#include "ps2pad.h"
#include "sifdev.h"
#include "sifrpc.h"
#include "stdarg.h"
#include "stddef.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

/* one register for each variable, for the whole routine */
#pragma opt_lifetimes off

#define FL_MAIN_MEMORY_SIZE 0x1A00000 /* the frame memory flFMS manages */
#define FL_SYSTEM_MEMORY_SIZE 0x600000

/* the packet drawing the frame's first things: clearing the frame buffer, then the render state to draw with */
typedef struct {
    QWORD dmatag;         /* 0x000 */
    QWORD giftag;         /* 0x010 */
    QWORD clr_fba;        /* 0x020 */
    QWORD clr_scissor;    /* 0x030 */
    QWORD clr_test;       /* 0x040 */
    QWORD clr_prim;       /* 0x050 */
    QWORD clr_rgbaq;      /* 0x060 */
    QWORD clr_xyz2_0;     /* 0x070 */
    QWORD clr_xyz2_1;     /* 0x080 */
    QWORD acr_scissor_1;  /* 0x090 */
    QWORD acr_scissor_2;  /* 0x0A0 */
    QWORD acr_test_1;     /* 0x0B0 */
    QWORD acr_test_2;     /* 0x0C0 */
    QWORD acr_zbuf_1;     /* 0x0D0 */
    QWORD acr_zbuf_2;     /* 0x0E0 */
    QWORD acr_fba_1;      /* 0x0F0 */
    QWORD acr_fba_2;      /* 0x100 */
    QWORD acr_pabe;       /* 0x110 */
    QWORD acr_prmodecont; /* 0x120 */
    QWORD acr_dimx;       /* 0x130 */
} FLPS2DrawStart;

/* the packet setting both contexts to draw to one of the two frame buffers (on the European disc's later library,
   after a sprite copying the drawn frame into the shown buffer, stretched to the display's height) */
typedef struct {
    QWORD dmatag;      /* 0x00 */
    QWORD giftag;      /* 0x10 */
#ifdef TARGET_EU
    QWORD cpy_frame;   /* 0x20 */
    QWORD cpy_scissor; /* 0x30 */
    QWORD cpy_test;    /* 0x40 */
    QWORD cpy_tex0;    /* 0x50 */
    QWORD cpy_tex1;    /* 0x60 */
    QWORD cpy_prim;    /* 0x70 */
    QWORD cpy_rgbaq;   /* 0x80 */
    QWORD cpy_uv_0;    /* 0x90 */
    QWORD cpy_xyz2_0;  /* 0xA0 */
    QWORD cpy_uv_1;    /* 0xB0 */
    QWORD cpy_xyz2_1;  /* 0xC0 */
#endif
    QWORD frame_1;     /* 0x20 (0xD0 on the European disc) */
    QWORD frame_2;     /* 0x30 */
    QWORD zbuf_1;      /* 0x40 */
    QWORD zbuf_2;      /* 0x50 */
    QWORD xyoffset_1;  /* 0x60 */
    QWORD xyoffset_2;  /* 0x70 */
    QWORD dthe;        /* 0x80 */
    QWORD colclamp;    /* 0x90 */
} FLPS2Db;

unsigned int flCTH;
int flCTNum;
int flWidth;
int flHeight;
int flFrame;
PLContext flFrameBuf;
unsigned int flLoadCount;
unsigned int flSystemRenderState;
unsigned int flSystemRenderOperation;
FL_FMS flFMS;
float flFogStart;
float flFogEnd;
unsigned int flFogColor;
unsigned int flAmbient;
unsigned int flFadeColor;
unsigned int flAlphaRefValue;
FLPS2State flPs2State;
FLPS2Db flPs2Db[2];
FLPS2DrawStart flPs2DrawStart;
FLPS2DmaControl flPs2VIF1Control;
int flPs2GsHandler;
FLVram flVramControl[FL_VRAM_LIST_MAX];
FLVram *flVramList;
int flVramNum;
int flPTNum;
VRAMBlockHeader flVramStatic[FL_VRAM_STATIC_MAX];
int flVramStaticNum;
FLTexture flTexture[FL_TEXTURE_MAX];
FLTexture flPalette[FL_PALETTE_MAX];
unsigned int flMipmapL;
unsigned int flMipmapK;
unsigned int flTextureStage[2];
MTX flMATRIX[36];
float flPS2Ambient[4];
float flPS2FadeColor[4];
MTX flPS2INITMATRIX;
MTX flACRVIEWPORT;
MTX flACRVIEWPROJ;
MTX flPS2VIEWPROJ;
MTX flPS2CLIPPROJ;
MTX flPS2VIEWPORT;
FLMaterial flMATERIAL[32];
FLLight flLIGHT[3];
float flPS2ATTENUATION1[3]; /* nothing refers to it: config/force_active.txt keeps it */
float flViewportDX;
float flViewportDY;
float flViewportDW;
float flViewportDH;
float flViewportCX;
float flViewportCY;
float flViewportLX;
float flViewportLY;
FLPS2Clay flPS2Clay[FL_CLAY_MAX];
int flClayNum;
unsigned int flPs2FBA;
float flPS2FrameTexScaleX;
float flPS2FrameTexScaleY;
int flPS2FlipCancelFlag;

static int system_work_init(void);
static int system_hard_init(void);
static void flPS2InitRenderBuff(unsigned int fbdepth, unsigned int zbdepth, unsigned int inter_mode,
                                unsigned int video_mode, unsigned int dispw);
static void flPS2SwapDBuff(int dbi, int irq_type);
static void flPS2DrawPreparation(void);
void flPS2SetFBA(unsigned int mode);

/* Zeroes the GS's memory, 64 lines of 1024 32-bit pixels at a time. */
static inline void flPS2ClearVram(void)
{
    sceGsLoadImage load_image;
    unsigned int handle;
    void *adrs;
    unsigned int i = 0;

    handle = flPS2GetSystemMemoryHandle(1024 * 64 * 4, 0);
    adrs = flPS2GetSystemBuffAdrs(handle);
    flPS2_Clear_Mem16_16A(adrs, 1024 * 64 * 4 / 16);
    for (; i < 16; i++) {
        sceGsSetDefLoadImage(&load_image, 0, 16, SCE_GS_PSMCT32, 0, i * 64, 1024, 64);
        FlushCache(WRITEBACK_DCACHE);
        sceGsExecLoadImage(&load_image, adrs);
        sceGsSyncPath(0, 0);
    }
    flPS2ReleaseSystemMemory(handle);
}

/* Starts the foundation library: its memory, the IOP and its modules, the GS in NTSC interlace, and the pads.
   Returns 0 when the memory can't be had. */
int flInitialize(void)
{
    if (system_work_init() == 0) {
        return 0;
    }
    if (system_hard_init() == 0) {
        return 0;
    }
    flPS2SystemTmpBuffInit();
    flPs2State.FrameCount = 0;
    flPs2State.FrameCountNext = 0;
    flPs2State.Irq_count = 0;
    flPS2ClearVram();
#if defined(TARGET_EU) && !defined(HOST_PORT) /* a host's display runs at 60 Hz: NTSC from the start */
    flPS2InitRenderBuff(4, 2, 1, 1, 0); /* PAL */
#else
    flPS2InitRenderBuff(4, 2, 1, 0, 0);
#endif
    flPS2SwapDBuff(0, 1);
    flPADInitialize();
    while ((flPs2State.Oddeven = sceGsSyncV(0)) != 0) {
    }
    *T1_MODE = T_MODE_CUE_M | T_MODE_CLKS_BUSCLK;
    *T1_COUNT = 0;
    return 1;
}

/* Clears flPs2State, allocates the frame memory and the system memory, and resets the library's counts. */
static int system_work_init(void)
{
    void *temp;

    flMemset(&flPs2State, 0, sizeof(FLPS2State));
    flPS2VramInit();
    temp = malloc(FL_MAIN_MEMORY_SIZE);
    if (temp == NULL) {
        return 0;
    }
    fmsInitialize(&flFMS, temp, FL_MAIN_MEMORY_SIZE, 64);
    flPs2State.system_memory_size = FL_SYSTEM_MEMORY_SIZE;
    temp = flAllocMemoryS(flPs2State.system_memory_size);
    flPs2State.system_memory_start = (unsigned int)temp;
    mflInit(temp, flPs2State.system_memory_size, 64);
    plmalloc = flAllocMemory;
    plfree = free;
    flLoadCount = 100;
    flPs2State.NowVu1Code = -1;
    flPs2State.NowVu1Size = 0;
    flSystemRenderState = 0x202;
    flSystemRenderOperation = 0x138B032;
    flCTNum = 0;
    flPTNum = 0;
    flClayNum = 0;
    flPS2FlipCancelFlag = 0;
    return 1;
}

/* Boots the IOP, starts the DVD drive and loads the sound modules, then resets the GS, DMA and VU0 and sets up the
   queue of packets to VIF1. */
static int system_hard_init(void)
{
    int i;

#ifdef TARGET_PS2
    sceSifInitRpc(0);
    sceSifInitIopHeap();
    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdDVD);
    while (!sceSifRebootIop("cdrom0:\\MODULES\\IOPRP280.IMG;1")) {
    }
    while (!sceSifSyncIop()) {
    }
    sceSifInitRpc(0);
    sceSifInitIopHeap();
#else
    while (iop_boot() != 1) {
    }
#endif
    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdDVD);
    sceFsReset();
#ifdef TARGET_PS2
    flPS2IopModuleLoad("cdrom0:\\MODULES\\SIO2MAN.IRX;1", 0, NULL, 0);
    flPS2PADModuleInit();
    flPS2IopModuleLoad("cdrom0:\\MODULES\\MCMAN.IRX;1", 0, NULL, 0);
    flPS2IopModuleLoad("cdrom0:\\MODULES\\MCSERV.IRX;1", 0, NULL, 0);
#endif
    flPS2IopModuleLoad("cdrom0:\\MODULES\\LIBSD.IRX;1", 0, NULL, 0);
    flAdxModuleInit();
#ifdef TARGET_PS2
    flPS2IopModuleLoad("cdrom0:\\MODULES\\CSELIB00.IRX;1", 8, "spudma=1", 0);
#else
    flPS2IopModuleLoad("cdrom0:\\MODULES\\CSELIB00.IRX;1", 0, NULL, 0);
#endif
    sceGsResetPath();
    sceDmaReset(1);
    for (i = 0; i < 10; i++) {
        flPs2State.DmaChan[i] = sceDmaGetChan(i);
    }
    sceVpu0Reset();
    flPs2VIF1Control.channel_id = DMAC_VIF1;
    flPS2DmaInitControl(&flPs2VIF1Control, 0x1000, flPS2DmaInterrupt);
    return 1;
}

/* The vblank handler: once the frame has been up its frames, shows the other buffer if a flip is waiting. */
void flPS2VSyncCallback(void)
{
    flPs2State.Irq_count++;
    if (flPs2State.Irq_count > flPs2State.FrameCount) {
        if (flPs2State.Db_change_enable == 1) {
            flPs2State.FrameCount = flPs2State.FrameCountNext;
            flPs2State.Db_change_enable = 0;
#ifdef TARGET_EU
            if (flPs2State.VideoMode != 1) { /* PAL's frames are all copied into buffer 0, which stays shown */
                flPs2State.Dbi ^= 1;
            }
#else
            flPs2State.Dbi ^= 1;
#endif
            flPS2SwapDBuff(flPs2State.Dbi, 0);
        }
    }
    flmwVSyncCallback();
    ExitHandler();
}

/* Ends the frame: waits for its packets, sends the queued ones, reads the I/O and starts the next frame. */
int flFlip(void)
{
    flPS2DmaWait();
    flmwFlip();
    *T0_MODE = T_MODE_CUE_M | T_MODE_CLKS_HBLNK;
    *T0_COUNT = 0;
    flPs2State.Irq_count = 0;
    flFrame++;
    flPS2DmaSend();
#ifndef TARGET_PS2
    jvs_update();
#endif
    flPS2SystemTmpBuffFlush();
    flPS2DrawPreparation();
    flPs2State.NowVu1Code = -1;
    flPs2State.NowVu1Size = 0;
    return 1;
}

/* Sets the GS up: the video mode and screen size, the frame and Z buffers' formats and places in VRAM, the
   double buffer's packets, and the start of frame packet. fbdepth and zbdepth are in bytes; inter_mode is 0
   (interlaced frames), 1 (interlaced fields) or 2 (progressive); video_mode 0 (NTSC), 1 (PAL at 224 lines) or 2 (PAL
   at 256); dispw 1 for a 512 pixel wide screen, else 640. */
static void flPS2InitRenderBuff(unsigned int fbdepth, unsigned int zbdepth, unsigned int inter_mode,
                                unsigned int video_mode, unsigned int dispw)
{
    FLPS2Db *db0;
    FLPS2Db *db1;
    unsigned int size;
    unsigned int i;
    int width;
    int height;
    int disp_height;
#ifdef TARGET_EU
    int x0;
    int y0;
    int x1;
    int y1;
#endif

    flPs2State.VideoMode = video_mode;
    flPs2State.InterlaceMode = inter_mode;
    flPs2State.FrameBitDepth = fbdepth;
    flPs2State.ZBuffBitDepth = zbdepth;
    flPs2State.ScreenAdjustX = 0;
    flPs2State.ScreenAdjustY = 0;
    switch (inter_mode) {
    case 0:
        switch (dispw) {
        case 0:
        default:
            width = 640;
            flPs2State.MAGH = 3;
            break;
        case 1:
            width = 512;
            flPs2State.MAGH = 4;
            break;
        }
        switch (video_mode) {
        case 0:
        default:
            sceGsResetGraph(SCE_GS_INIT_RESET, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
            height = 224;
            disp_height = 448;
            flPs2State.ScreenDispX = 636;
            flPs2State.ScreenDispY = 50;
            break;
        case 1:
            sceGsResetGraph(SCE_GS_INIT_RESET, SCE_GS_INTERLACE, SCE_GS_PAL, SCE_GS_FRAME);
            height = 224;
            disp_height = 448;
            flPs2State.ScreenDispX = 656;
            flPs2State.ScreenDispY = 98;
            break;
        case 2:
            sceGsResetGraph(SCE_GS_INIT_RESET, SCE_GS_INTERLACE, SCE_GS_PAL, SCE_GS_FRAME);
            height = 256;
            disp_height = 512;
            flPs2State.ScreenDispX = 656;
            flPs2State.ScreenDispY = 72;
            break;
        }
        break;
    case 1:
        switch (dispw) {
        case 0:
        default:
            width = 640;
            flPs2State.MAGH = 3;
            break;
        case 1:
            width = 512;
            flPs2State.MAGH = 4;
            break;
        }
        switch (video_mode) {
        case 0:
        default:
            sceGsResetGraph(SCE_GS_INIT_RESET, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FIELD);
            height = 448;
            disp_height = height;
            flPs2State.ScreenDispX = 636;
            flPs2State.ScreenDispY = 50;
            break;
        case 1:
            sceGsResetGraph(SCE_GS_INIT_RESET, SCE_GS_INTERLACE, SCE_GS_PAL, SCE_GS_FIELD);
#ifdef TARGET_EU
            height = 448;
            disp_height = 512; /* the frame stretched to PAL's lines */
            flPs2State.ScreenDispX = 656;
            flPs2State.ScreenDispY = 72;
#else
            height = 448;
            disp_height = height;
            flPs2State.ScreenDispX = 656;
            flPs2State.ScreenDispY = 98;
#endif
            break;
        case 2:
            sceGsResetGraph(SCE_GS_INIT_RESET, SCE_GS_INTERLACE, SCE_GS_PAL, SCE_GS_FIELD);
            height = 512;
            disp_height = height;
            flPs2State.ScreenDispX = 656;
            flPs2State.ScreenDispY = 72;
            break;
        }
        break;
    case 2:
        switch (dispw) {
        default:
        case 0:
            width = 640;
            flPs2State.MAGH = 1;
            break;
        case 1:
            width = 512;
            flPs2State.MAGH = 2;
            break;
        }
        sceGsResetGraph(SCE_GS_INIT_RESET, SCE_GS_NOINTERLACE, SCE_GS_DTV480P, SCE_GS_FIELD);
        height = 448;
        disp_height = height;
        flPs2State.ScreenDispX = 318;
        flPs2State.ScreenDispY = 50;
        break;
    }
    flWidth = width;
    flHeight = height;
    flPs2State.DispWidth = width;
    flPs2State.DispHeight = disp_height;
    flPS2SetFBA(zbdepth == 2);
    switch (flPs2State.FrameBitDepth) {
    case 2:
        flPs2State.FrameBuffForm = SCE_GS_PSMCT16;
        flPs2State.FrameBuffPageX = 64;
        flPs2State.FrameBuffPageY = 64;
        break;
    case 3:
        flPs2State.FrameBuffForm = SCE_GS_PSMCT24;
        flPs2State.FrameBuffPageX = 64;
        flPs2State.FrameBuffPageY = 32;
        break;
    case 4:
    default:
        flPs2State.FrameBuffForm = SCE_GS_PSMCT32;
        flPs2State.FrameBuffPageX = 64;
        flPs2State.FrameBuffPageY = 32;
        break;
    }
#ifdef TARGET_EU
    /* buffer 0 is shown, at the display's height; buffer 1 is drawn, at the frame's */
    size = (width + flPs2State.FrameBuffPageX - 1) / flPs2State.FrameBuffPageX * flPs2State.FrameBuffPageX *
           ((disp_height + flPs2State.FrameBuffPageY - 1) / flPs2State.FrameBuffPageY) * flPs2State.FrameBuffPageY *
           fbdepth;
    flPs2State.FrameBuffAdrs0 = flPS2GetStaticVramArea(size);
    size = (width + flPs2State.FrameBuffPageX - 1) / flPs2State.FrameBuffPageX * flPs2State.FrameBuffPageX *
           ((height + flPs2State.FrameBuffPageY - 1) / flPs2State.FrameBuffPageY) * flPs2State.FrameBuffPageY * fbdepth;
    flPs2State.FrameBuffAdrs1 = flPS2GetStaticVramArea(size);
#else
    size = (width + flPs2State.FrameBuffPageX - 1) / flPs2State.FrameBuffPageX * flPs2State.FrameBuffPageX *
           ((height + flPs2State.FrameBuffPageY - 1) / flPs2State.FrameBuffPageY) * flPs2State.FrameBuffPageY * fbdepth;
    flPs2State.FrameBuffAdrs0 = flPS2GetStaticVramArea(size);
    flPs2State.FrameBuffAdrs1 = flPS2GetStaticVramArea(size);
#endif
    switch (flPs2State.ZBuffBitDepth) {
    case 2:
        if (flPs2State.FrameBitDepth == 2) {
            flPs2State.ZBuffForm = SCE_GS_PSMZ16;
        } else {
            flPs2State.ZBuffForm = SCE_GS_PSMZ16S;
        }
        flPs2State.ZBuffPageX = 64;
        flPs2State.ZBuffPageY = 64;
        flPs2State.ZBuffMax = 65535.0f;
        break;
    case 3:
        flPs2State.ZBuffForm = SCE_GS_PSMZ24;
        flPs2State.ZBuffPageX = 64;
        flPs2State.ZBuffPageY = 32;
        flPs2State.ZBuffMax = 16777000.0f;
        break;
    case 4:
    default:
        if (flPs2State.FrameBitDepth == 2) {
            flPs2State.FrameBuffForm = SCE_GS_PSMCT16S;
        }
        flPs2State.ZBuffForm = SCE_GS_PSMZ32;
        flPs2State.ZBuffPageX = 64;
        flPs2State.ZBuffPageY = 32;
        flPs2State.ZBuffMax = 16777000.0f;
        break;
    }
    flPs2State.ZBuffAdrs = flPS2GetStaticVramArea(
        (width + flPs2State.ZBuffPageX - 1) / flPs2State.ZBuffPageX * flPs2State.ZBuffPageX *
        ((height + flPs2State.ZBuffPageY - 1) / flPs2State.ZBuffPageY * flPs2State.ZBuffPageY) * zbdepth);
    flPs2State.D2dOffsetX = 2048 - (width >> 1);
    flPs2State.D2dOffsetY = 2048 - (height >> 1);
    flPs2State.ScreenOffsetX = 0;
    flPs2State.ScreenOffsetY = 0;
    flFrameBuf.width = width;
    flFrameBuf.height = height;
    flFrameBuf.ptr = NULL;
    flFrameBuf.bitdepth = flPs2State.FrameBitDepth;
    flFrameBuf.pitch = width * flPs2State.FrameBitDepth;
    flFrameBuf.desc = 0;
    switch (flPs2State.FrameBitDepth) {
    case 2:
        SetPixelFormat(&flFrameBuf.pixelformat, 5, 10, 31, 5, 5, 31, 5, 0, 31, 1, 15, 1);
        flFrameBuf.pixelformat.rs = 0;
        flFrameBuf.pixelformat.bs = 10;
        flFrameBuf.pixelformat.gl = 5;
        flFrameBuf.pixelformat.gm = 31;
        break;
    case 3:
        SetPixelFormat(&flFrameBuf.pixelformat, 8, 16, 255, 8, 8, 255, 8, 0, 255, 0, 0, 0);
        flFrameBuf.pixelformat.rs = 0;
        flFrameBuf.pixelformat.bs = 16;
        break;
    case 4:
        SetPixelFormat(&flFrameBuf.pixelformat, 8, 16, 255, 8, 8, 255, 8, 0, 255, 8, 24, 255);
        flFrameBuf.pixelformat.rs = 0;
        flFrameBuf.pixelformat.bs = 16;
        break;
    }
    flPS2InitRenderState();
    flPs2State.Dbi = 0;
    flPs2State.Oddeven = 1;
    db0 = &flPs2Db[0];
    db1 = &flPs2Db[1];
    flPS2DmaAddEndTag((unsigned int)db0, sizeof(FLPS2Db) / sizeof(QWORD) - 1, 0, 0);
    flPS2DmaAddEndTag((unsigned int)db1, sizeof(FLPS2Db) / sizeof(QWORD) - 1, 0, 0);
    db0->giftag.UI64[0] = SCE_GIF_SET_TAG(sizeof(FLPS2Db) / sizeof(QWORD) - 2, 1, 0, 0, SCE_GIF_PACKED, 1);
    db1->giftag.UI64[0] = SCE_GIF_SET_TAG(sizeof(FLPS2Db) / sizeof(QWORD) - 2, 1, 0, 0, SCE_GIF_PACKED, 1);
    db0->giftag.UI64[1] = SCE_GIF_PACKED_AD;
    db1->giftag.UI64[1] = SCE_GIF_PACKED_AD;
#ifdef TARGET_EU
    db0->cpy_frame.UI64[0] = SCE_GS_SET_FRAME(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 1);
    db1->cpy_frame.UI64[0] = SCE_GS_SET_FRAME(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 1);
    db0->cpy_frame.UI64[1] = SCE_GS_FRAME_1;
    db1->cpy_frame.UI64[1] = SCE_GS_FRAME_1;
    db0->cpy_scissor.UI64[0] = SCE_GS_SET_SCISSOR(0, width - 1, 0, disp_height - 1);
    db1->cpy_scissor.UI64[0] = SCE_GS_SET_SCISSOR(0, width - 1, 0, disp_height - 1);
    db0->cpy_scissor.UI64[1] = SCE_GS_SCISSOR_1;
    db1->cpy_scissor.UI64[1] = SCE_GS_SCISSOR_1;
    if (flPs2State.VideoMode == 1) {
        db0->cpy_test.UI64[0] = SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, 1);
        db1->cpy_test.UI64[0] = SCE_GS_SET_TEST(1, 0, 0, 1, 0, 0, 1, 1);
    } else {
        db0->cpy_test.UI64[0] = SCE_GS_SET_TEST(1, 0, 0, 0, 0, 0, 1, 1);
        db1->cpy_test.UI64[0] = SCE_GS_SET_TEST(1, 0, 0, 0, 0, 0, 1, 1);
    }
    db0->cpy_test.UI64[1] = SCE_GS_TEST_1;
    db1->cpy_test.UI64[1] = SCE_GS_TEST_1;
    db0->cpy_tex0.UI64[0] =
        SCE_GS_SET_TEX0(flPs2State.FrameBuffAdrs1, flWidth / 64, flPs2State.FrameBuffForm, 10, 10, 0, 0, 0, 0, 0, 0, 0);
    db1->cpy_tex0.UI64[0] =
        SCE_GS_SET_TEX0(flPs2State.FrameBuffAdrs1, flWidth / 64, flPs2State.FrameBuffForm, 10, 10, 0, 0, 0, 0, 0, 0, 0);
    db0->cpy_tex0.UI64[1] = SCE_GS_TEX0_1;
    db1->cpy_tex0.UI64[1] = SCE_GS_TEX0_1;
    db0->cpy_tex1.UI64[0] = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
    db1->cpy_tex1.UI64[0] = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
    db0->cpy_tex1.UI64[1] = SCE_GS_TEX1_1;
    db1->cpy_tex1.UI64[1] = SCE_GS_TEX1_1;
    db0->cpy_prim.UI64[0] = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 0, 0, 1, 0, 0);
    db1->cpy_prim.UI64[0] = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 0, 0, 1, 0, 0);
    db0->cpy_prim.UI64[1] = SCE_GS_PRIM;
    db1->cpy_prim.UI64[1] = SCE_GS_PRIM;
    db0->cpy_rgbaq.UI64[0] = SCE_GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x3F800000); /* Q 1.0f */
    db1->cpy_rgbaq.UI64[0] = SCE_GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x3F800000);
    db0->cpy_rgbaq.UI64[1] = SCE_GS_RGBAQ;
    db1->cpy_rgbaq.UI64[1] = SCE_GS_RGBAQ;
    /* the sprite spans the drawing area; the far corner kept in GS units */
    x0 = flPs2State.D2dOffsetX;
    y0 = flPs2State.D2dOffsetY;
    x1 = (x0 + flPs2State.DispWidth) << 4;
    y1 = (y0 + flPs2State.DispHeight) << 4;
    db0->cpy_uv_0.UI64[0] = SCE_GS_SET_UV(8, 8);
    db1->cpy_uv_0.UI64[0] = SCE_GS_SET_UV(8, 8);
    db0->cpy_uv_0.UI64[1] = SCE_GS_UV;
    db1->cpy_uv_0.UI64[1] = SCE_GS_UV;
    db0->cpy_xyz2_0.UI64[0] = SCE_GS_SET_XYZ(x0 << 4, y0 << 4, 0);
    db1->cpy_xyz2_0.UI64[0] = SCE_GS_SET_XYZ(x0 << 4, y0 << 4, 0);
    db0->cpy_xyz2_0.UI64[1] = SCE_GS_XYZ2;
    db1->cpy_xyz2_0.UI64[1] = SCE_GS_XYZ2;
    db0->cpy_uv_1.UI64[0] = SCE_GS_SET_UV((flWidth << 4) - 8, (flHeight << 4) - 8);
    db1->cpy_uv_1.UI64[0] = SCE_GS_SET_UV((flWidth << 4) - 8, (flHeight << 4) - 8);
    db0->cpy_uv_1.UI64[1] = SCE_GS_UV;
    db1->cpy_uv_1.UI64[1] = SCE_GS_UV;
    db0->cpy_xyz2_1.UI64[0] = SCE_GS_SET_XYZ(x1, y1, 0);
    db1->cpy_xyz2_1.UI64[0] = SCE_GS_SET_XYZ(x1, y1, 0);
    db0->cpy_xyz2_1.UI64[1] = SCE_GS_XYZ2;
    db1->cpy_xyz2_1.UI64[1] = SCE_GS_XYZ2;
#endif
    db0->frame_1.UI64[0] = SCE_GS_SET_FRAME(flPs2State.FrameBuffAdrs1 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 1);
    db0->frame_2.UI64[0] = SCE_GS_SET_FRAME(flPs2State.FrameBuffAdrs1 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 1);
    db0->frame_1.UI64[1] = SCE_GS_FRAME_1;
    db0->frame_2.UI64[1] = SCE_GS_FRAME_2;
    db1->frame_1.UI64[0] = SCE_GS_SET_FRAME(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 1);
    db1->frame_2.UI64[0] = SCE_GS_SET_FRAME(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 1);
    db1->frame_1.UI64[1] = SCE_GS_FRAME_1;
    db1->frame_2.UI64[1] = SCE_GS_FRAME_2;
    db0->zbuf_1.UI64[0] = SCE_GS_SET_ZBUF(flPs2State.ZBuffAdrs >> 5, flPs2State.ZBuffForm, 0);
    db0->zbuf_2.UI64[0] = SCE_GS_SET_ZBUF(flPs2State.ZBuffAdrs >> 5, flPs2State.ZBuffForm, 0);
    db0->zbuf_1.UI64[1] = SCE_GS_ZBUF_1;
    db0->zbuf_2.UI64[1] = SCE_GS_ZBUF_2;
    db1->zbuf_1.UI64[0] = SCE_GS_SET_ZBUF(flPs2State.ZBuffAdrs >> 5, flPs2State.ZBuffForm, 0);
    db1->zbuf_2.UI64[0] = SCE_GS_SET_ZBUF(flPs2State.ZBuffAdrs >> 5, flPs2State.ZBuffForm, 0);
    db1->zbuf_1.UI64[1] = SCE_GS_ZBUF_1;
    db1->zbuf_2.UI64[1] = SCE_GS_ZBUF_2;
    db0->xyoffset_1.UI64[0] = SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4);
    db0->xyoffset_2.UI64[0] = SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4);
    db0->xyoffset_1.UI64[1] = SCE_GS_XYOFFSET_1;
    db0->xyoffset_2.UI64[1] = SCE_GS_XYOFFSET_2;
    db1->xyoffset_1.UI64[0] = SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4);
    db1->xyoffset_2.UI64[0] = SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4);
    db1->xyoffset_1.UI64[1] = SCE_GS_XYOFFSET_1;
    db1->xyoffset_2.UI64[1] = SCE_GS_XYOFFSET_2;
    if (flPs2State.FrameBitDepth == 2) {
        db0->dthe.UI64[0] = 1;
        db1->dthe.UI64[0] = 1;
    } else {
        db0->dthe.UI64[0] = 0;
        db1->dthe.UI64[0] = 0;
    }
    db0->dthe.UI64[1] = SCE_GS_DTHE;
    db1->dthe.UI64[1] = SCE_GS_DTHE;
    db0->colclamp.UI64[0] = 1;
    db1->colclamp.UI64[0] = 1;
    db0->colclamp.UI64[1] = SCE_GS_COLCLAMP;
    db1->colclamp.UI64[1] = SCE_GS_COLCLAMP;
    flPS2DmaAddEndTag((unsigned int)&flPs2DrawStart, sizeof(FLPS2DrawStart) / sizeof(QWORD) - 1, 1, 0);
    flPs2DrawStart.dmatag.UI32[2] = SCE_VIF1_SET_FLUSHA(0);
    flPs2DrawStart.dmatag.UI32[3] = SCE_VIF1_SET_DIRECTHL(sizeof(FLPS2DrawStart) / sizeof(QWORD) - 1, 0);
    flPs2DrawStart.giftag.UI64[0] = SCE_GIF_SET_TAG(18, 1, 0, 0, SCE_GIF_PACKED, 1);
    flPs2DrawStart.giftag.UI64[1] = SCE_GIF_PACKED_AD;
    flPs2DrawStart.clr_fba.UI64[0] = 0;
    flPs2DrawStart.clr_fba.UI64[1] = SCE_GS_FBA_1;
    flPs2DrawStart.clr_scissor.UI64[0] = 0;
    flPs2DrawStart.clr_scissor.UI64[1] = SCE_GS_SCISSOR_1;
    flPs2DrawStart.clr_test.UI64[0] = SCE_GS_SET_TEST(1, 1, 0, 0, 0, 0, 1, 1);
    flPs2DrawStart.clr_test.UI64[1] = SCE_GS_TEST_1;
    flPs2DrawStart.clr_prim.UI64[0] = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 0, 0, 0, 0, 0);
    flPs2DrawStart.clr_prim.UI64[1] = SCE_GS_PRIM;
    flPs2DrawStart.clr_rgbaq.UI64[0] = 0;
    flPs2DrawStart.clr_rgbaq.UI64[1] = SCE_GS_RGBAQ;
    flPs2DrawStart.clr_xyz2_0.UI64[0] = 0;
    flPs2DrawStart.clr_xyz2_0.UI64[1] = SCE_GS_XYZ2;
    flPs2DrawStart.clr_xyz2_1.UI64[0] = 0;
    flPs2DrawStart.clr_xyz2_1.UI64[1] = SCE_GS_XYZ2;
    flPs2DrawStart.acr_scissor_1.UI64[0] = 0;
    flPs2DrawStart.acr_scissor_1.UI64[1] = SCE_GS_SCISSOR_1;
    flPs2DrawStart.acr_scissor_2.UI64[0] = 0;
    flPs2DrawStart.acr_scissor_2.UI64[1] = SCE_GS_SCISSOR_2;
    flPs2DrawStart.acr_test_1.UI64[0] = 0;
    flPs2DrawStart.acr_test_1.UI64[1] = SCE_GS_TEST_1;
    flPs2DrawStart.acr_test_2.UI64[0] = 0;
    flPs2DrawStart.acr_test_2.UI64[1] = SCE_GS_TEST_2;
    flPs2DrawStart.acr_zbuf_1.UI64[0] = 0;
    flPs2DrawStart.acr_zbuf_1.UI64[1] = SCE_GS_ZBUF_1;
    flPs2DrawStart.acr_zbuf_2.UI64[0] = 0;
    flPs2DrawStart.acr_zbuf_2.UI64[1] = SCE_GS_ZBUF_2;
    flPs2DrawStart.acr_fba_1.UI64[0] = 0;
    flPs2DrawStart.acr_fba_1.UI64[1] = SCE_GS_FBA_1;
    flPs2DrawStart.acr_fba_2.UI64[0] = 0;
    flPs2DrawStart.acr_fba_2.UI64[1] = SCE_GS_FBA_2;
    flPs2DrawStart.acr_pabe.UI64[0] = 0;
    flPs2DrawStart.acr_pabe.UI64[1] = SCE_GS_PABE;
    flPs2DrawStart.acr_prmodecont.UI64[0] = 1;
    flPs2DrawStart.acr_prmodecont.UI64[1] = SCE_GS_PRMODECONT;
    flPs2DrawStart.acr_dimx.UI64[0] = SCE_GS_SET_DIMX(4, 2, 5, 3, 0, 6, 1, 7, 5, 3, 4, 2, 1, 7, 0, 6);
    flPs2DrawStart.acr_dimx.UI64[1] = SCE_GS_DIMX;
    for (i = 0; i < 20; i++) {
        sceGsSyncV(0);
    }
    sceGsSyncVCallback((int (*)(int))flPS2VSyncCallback);
}

/* Shows frame buffer dbi: sends its drawing packet, then points the display circuits at it. irq_type is 0 from
   the vblank handler. */
static void flPS2SwapDBuff(int dbi, int irq_type)
{
    FLPS2Db *db = &flPs2Db[dbi];
    int disp_x;
    int disp_y;

#ifdef TARGET_PS2
    if (flPs2State.InterlaceMode == 0) {
#else
    if (flPs2State.InterlaceMode != 1) {
#endif
        if (flPs2State.Oddeven == 1) {
            db->xyoffset_1.UI64[0] = SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4);
            db->xyoffset_2.UI64[0] = SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4);
        } else {
            db->xyoffset_1.UI64[0] =
                SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, (flPs2State.D2dOffsetY << 4) + 8);
            db->xyoffset_2.UI64[0] =
                SCE_GS_SET_XYOFFSET(flPs2State.D2dOffsetX << 4, (flPs2State.D2dOffsetY << 4) + 8);
        }
    }
    if (irq_type == 0) {
        iFlushCache(WRITEBACK_DCACHE);
    } else {
        FlushCache(WRITEBACK_DCACHE);
    }
    sceDmaSend(flPs2State.DmaChan[SCE_DMA_GIF], db);
    while (sceDmaSync(flPs2State.DmaChan[SCE_DMA_GIF], 1, 0)) {
    }
    disp_x = flPs2State.ScreenDispX + flPs2State.ScreenAdjustX * flPs2State.MAGH;
    disp_y = flPs2State.ScreenDispY + flPs2State.ScreenAdjustY;
    switch (flPs2State.InterlaceMode) {
    case 0:
        *GS_SMODE2 = SCE_GS_SET_SMODE2(1, 1, 0);
        *GS_PMODE = SCE_GS_SET_PMODE(0, 1, 1, 1, 0, 0);
        if (dbi == 0) {
            *GS_DISPFB2 = SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
        } else {
            *GS_DISPFB2 = SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs1 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
        }
        *GS_DISPLAY2 = SCE_GS_SET_DISPLAY(disp_x, disp_y, flPs2State.MAGH, 0, 2559, flPs2State.DispHeight - 1);
        break;
    case 1:
#ifdef TARGET_EU
        if (flPs2State.DisplayMode == 0 && flPs2State.VideoMode != 1) {
#else
        if (flPs2State.DisplayMode == 0) {
#endif
            *GS_SMODE2 = SCE_GS_SET_SMODE2(1, 0, 0);
            *GS_PMODE = SCE_GS_SET_PMODE(1, 1, 1, 0, 0, 0x7F);
            if (dbi == 0) {
                *GS_DISPFB1 =
                    SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
                *GS_DISPFB2 =
                    SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
            } else {
                *GS_DISPFB1 =
                    SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs1 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
                *GS_DISPFB2 =
                    SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs1 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
            }
            *GS_DISPLAY1 = SCE_GS_SET_DISPLAY(disp_x, disp_y + 1, flPs2State.MAGH, 0, 2559, flPs2State.DispHeight - 1);
            *GS_DISPLAY2 = SCE_GS_SET_DISPLAY(disp_x, disp_y, flPs2State.MAGH, 0, 2559, flPs2State.DispHeight - 1);
        } else {
            *GS_SMODE2 = SCE_GS_SET_SMODE2(1, 0, 0);
            *GS_PMODE = SCE_GS_SET_PMODE(0, 1, 1, 1, 0, 0);
            if (dbi == 0) {
                *GS_DISPFB2 =
                    SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
            } else {
                *GS_DISPFB2 =
                    SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs1 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
            }
            *GS_DISPLAY2 = SCE_GS_SET_DISPLAY(disp_x, disp_y, flPs2State.MAGH, 0, 2559, flPs2State.DispHeight - 1);
        }
        break;
    case 2:
        *GS_SMODE2 = SCE_GS_SET_SMODE2(0, 0, 0);
        *GS_PMODE = SCE_GS_SET_PMODE(0, 1, 1, 1, 0, 0);
        if (dbi == 0) {
            *GS_DISPFB2 = SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs0 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
        } else {
            *GS_DISPFB2 = SCE_GS_SET_DISPFB(flPs2State.FrameBuffAdrs1 >> 5, flWidth / 64, flPs2State.FrameBuffForm, 0, 0);
        }
        *GS_DISPLAY2 = SCE_GS_SET_DISPLAY(disp_x, disp_y, flPs2State.MAGH, 0, 1279, flPs2State.DispHeight - 1);
        break;
    }
    *GS_EXTWRITE = 0;
}

/* Queues the frame's start packet: the clear of the frame buffer, and the render state the frame starts with. */
static void flPS2DrawPreparation(void)
{
    unsigned int *dst;

    flPs2DrawStart.clr_scissor.UI64[0] = SCE_GS_SET_SCISSOR(0, flWidth - 1, 0, flHeight - 1);
    flPs2DrawStart.clr_rgbaq.UI64[0] =
        SCE_GS_SET_RGBAQ((flPs2State.FrameClearColor >> 16) & 0xFF, (flPs2State.FrameClearColor >> 8) & 0xFF,
                         flPs2State.FrameClearColor & 0xFF, (flPs2State.FrameClearColor >> 24) & 0xFF, 1);
    flPs2DrawStart.clr_xyz2_0.UI64[0] = SCE_GS_SET_XYZ(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4, 0);
    flPs2DrawStart.clr_xyz2_1.UI64[0] =
        SCE_GS_SET_XYZ((flPs2State.D2dOffsetX + flWidth) << 4, (flPs2State.D2dOffsetY + flHeight) << 4, 0);
    flPs2DrawStart.acr_scissor_1.UI64[0] = flPs2State.RenderSCISSORStatus1;
    flPs2DrawStart.acr_scissor_2.UI64[0] = flPs2State.RenderSCISSORStatus2;
    flPs2DrawStart.acr_test_1.UI64[0] = flPs2State.RenderTESTStatus1;
    flPs2DrawStart.acr_test_2.UI64[0] = flPs2State.RenderTESTStatus2;
    flPs2DrawStart.acr_zbuf_1.UI64[0] = flPs2State.RenderZBUFStatus1;
    flPs2DrawStart.acr_zbuf_2.UI64[0] = flPs2State.RenderZBUFStatus2;
    flPs2DrawStart.acr_fba_1.UI64[0] = flPs2FBA;
    flPs2DrawStart.acr_fba_2.UI64[0] = flPs2FBA;
    dst = (unsigned int *)flPS2GetSystemTmpBuff(sizeof(FLPS2DrawStart), 16);
    flPS2_Mem_move16_16A(&flPs2DrawStart, dst, sizeof(FLPS2DrawStart) / sizeof(QWORD));
    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS((unsigned int)dst), (unsigned int)dst, &flPs2VIF1Control);
}

/* Writes the formatted message, with a line end, to acrout.txt on the host; the first call starts the file. */
int flLogOut(char *format, ...)
{
    va_list va_ptr;
    char str[2048];
    char *lp;
    static int bflLogOutFirst = 1;

    va_start(va_ptr, format);
    vsprintf(str, format, va_ptr);
    lp = str + strlen(str);
    lp[0] = '\r';
    lp[1] = '\n';
    lp = (char *)((short *)lp + 1);
    *lp = '\0';
    if (bflLogOutFirst) {
        flFileWrite("acrout.txt", "Debug Message Output for PS2\r\n", strlen("Debug Message Output for PS2\r\n"));
        bflLogOutFirst = 0;
    }
    flFileAppend("acrout.txt", str, strlen(str));
    return 1;
}

/* Clears the Z buffer or the back buffer to src (0xRRGGBB) with a sprite over the screen. */
int flClear(enum _FLCLEAR target, unsigned int src)
{
    static unsigned long flClear_prim[16] = {
        DMA_TAG_END | 7,
        0,
        SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1),
        SCE_GIF_PACKED_AD,
        0,
        SCE_GS_TEST_1,
        SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 0, 0, 0, 0, 0),
        SCE_GS_PRIM,
        0,
        SCE_GS_RGBAQ,
        0,
        SCE_GS_XYZ2,
        0,
        SCE_GS_XYZ2,
        0,
        SCE_GS_TEST_1,
    };

    switch (target) {
    case FLCLEAR_ZBUFFER:
        flClear_prim[4] = SCE_GS_SET_TEST(1, 7, 0, 2, 0, 0, 1, 1);
        break;
    case FLCLEAR_BACKBUFFER:
        flClear_prim[4] = SCE_GS_SET_TEST(1, 1, 0, 0, 0, 0, 1, 1);
        break;
    default:
        return 0;
    }
    flClear_prim[8] = SCE_GS_SET_RGBAQ((src >> 16) & 0xFF, (src >> 8) & 0xFF, src & 0xFF, 0, 1);
    flClear_prim[10] = SCE_GS_SET_XYZ(flPs2State.D2dOffsetX << 4, flPs2State.D2dOffsetY << 4, 0);
    flClear_prim[12] = SCE_GS_SET_XYZ((flPs2State.D2dOffsetX + flWidth) << 4, (flPs2State.D2dOffsetY + flHeight) << 4, 0);
    flClear_prim[14] = flPs2State.RenderTESTStatus1;
    flPS2psAddQueue((QWORD *)flClear_prim);
    return 0;
}

/* Marks the library as starting up. */
void flInitPhaseStarted(void)
{
    flPs2State.SystemStatus = 0;
}

/* Marks the library's start-up as done. */
void flInitPhaseFinished(void)
{
    flPs2State.SystemStatus = 2;
}

/* Sets the FBA register of both contexts to mode, when the frame buffer is 16-bit: 1 keeps the alpha bit set. */
void flPS2SetFBA(unsigned int mode)
{
    unsigned int keep_ptr;
    QWORD *lpWork;

    if (flPs2State.FrameBitDepth == 2) {
        if (flPs2FBA != mode) {
            flPs2FBA = mode;
            lpWork = (QWORD *)flPS2GetSystemTmpBuff(64, 16);
            keep_ptr = (unsigned int)lpWork;
            lpWork->UI64[0] = (unsigned int)(DMA_TAG_IRQ | DMA_TAG_END | 3);
            lpWork->UI32[2] = SCE_VIF1_SET_FLUSHA(0);
            lpWork->UI32[3] = SCE_VIF1_SET_DIRECTHL(3, 0);
            lpWork++;
            lpWork->UI64[0] = SCE_GIF_SET_TAG(2, 1, 0, 0, SCE_GIF_PACKED, 1);
            lpWork->UI64[1] = SCE_GIF_PACKED_AD;
            lpWork++;
            lpWork->UI64[0] = mode;
            lpWork->UI64[1] = SCE_GS_FBA_1;
            lpWork++;
            lpWork->UI64[0] = mode;
            lpWork->UI64[1] = SCE_GS_FBA_2;
            flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(keep_ptr), keep_ptr, &flPs2VIF1Control);
        }
    }
}

/* Changes the video mode: drops every texture from VRAM, clears it and sets the GS up again. */
void flPS2ChangeGraphicMode(unsigned int fbdepth, unsigned int zbdepth, unsigned int inter_mode, unsigned int video_mode,
                            unsigned int dispw)
{
    flPS2DmaTerminate();
    flPS2DeleteAllVramList();
    flPS2ReleaseAllStaticVramArea();
    flPS2ClearVram();
    flPS2InitRenderBuff(fbdepth, zbdepth, inter_mode, video_mode, dispw);
    flPS2SwapDBuff(0, 1);
}
