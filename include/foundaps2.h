/* The foundation library's frame buffers. */
#ifndef FOUNDAPS2_H
#define FOUNDAPS2_H

#include "fbms.h"
#include "flps2d3d.h"
#include "flps2dma.h"
#include "flps2vram.h"
#include "libdma.h"
#include "libgraph.h"
#include "work.h"

/* the GS's display and frame buffer setup, the double buffer, and the system memory */
typedef struct {
    unsigned int VideoMode;              /* 0x000 */
    unsigned int InterlaceMode;          /* 0x004 */
    unsigned int DisplayMode;            /* 0x008 */
    int DispWidth;                       /* 0x00C */
    int DispHeight;                      /* 0x010 */
    unsigned int MAGH;                   /* 0x014 */
    unsigned int FrameBitDepth;          /* 0x018 */
    unsigned int FrameBuffForm;          /* 0x01C */
    unsigned int FrameBuffPageX;         /* 0x020 */
    unsigned int FrameBuffPageY;         /* 0x024 */
    unsigned int FrameBuffAdrs0;         /* 0x028 */
    unsigned int FrameBuffAdrs1;         /* 0x02C */
    unsigned int ZBuffBitDepth;          /* 0x030 */
    unsigned int ZBuffForm;              /* 0x034 */
    unsigned int ZBuffPageX;             /* 0x038 */
    unsigned int ZBuffPageY;             /* 0x03C */
    unsigned int ZBuffAdrs;              /* 0x040 */
    float ZBuffMax;                      /* 0x044 */
    unsigned int TextureStartAdrs;       /* 0x048 */
    int Oddeven;                         /* 0x04C: the field being shown */
    int Dbi;                             /* 0x050 */
    int FrameCount;                      /* 0x054 */
    int FrameCountNext;                  /* 0x058 */
    int Irq_count;                       /* 0x05C */
    int Db_change_enable;                /* 0x060: set to swap the buffers at the next vblank */
    sceGsDBuffDc Db;                     /* 0x070 */
    unsigned int FrameClearColor;        /* 0x3A0 */
    int D2dOffsetX;                      /* 0x3A4 */
    int D2dOffsetY;                      /* 0x3A8 */
    int ScreenOffsetX;                   /* 0x3AC */
    int ScreenOffsetY;                   /* 0x3B0 */
    int ScreenDispX;                     /* 0x3B4 */
    int ScreenDispY;                     /* 0x3B8 */
    int ScreenAdjustX;                   /* 0x3BC */
    int ScreenAdjustY;                   /* 0x3C0 */
    sceDmaChan *DmaChan[10];             /* 0x3C4 */
    int NowVu1Code;                      /* 0x3EC */
    int NowVu1Size;                      /* 0x3F0 */
    int DrawDisable;                     /* 0x3F4 */
    unsigned int system_memory_start;    /* 0x3F8 */
    int system_memory_size;              /* 0x3FC */
    unsigned int SystemStatus;           /* 0x400 */
    int SystemIndex;                     /* 0x404 */
    unsigned int SystemTmpBuffStartAdrs; /* 0x408 */
    unsigned int SystemTmpBuffEndAdrs;   /* 0x40C */
    unsigned int SystemTmpBuffNow;       /* 0x410 */
    unsigned int SystemTmpBuffHandle[2]; /* 0x414 */
    unsigned long RenderTESTStatus1;     /* 0x420 */
    unsigned long RenderTESTStatus2;     /* 0x428 */
    unsigned long RenderZBUFStatus1;     /* 0x430 */
    unsigned long RenderZBUFStatus2;     /* 0x438 */
    unsigned long RenderSCISSORStatus1;  /* 0x440 */
    int RenderSCISSORValue1[4];          /* 0x448 */
    unsigned long RenderSCISSORStatus2;  /* 0x458 */
    int RenderSCISSORValue2[4];          /* 0x460 */
} FLPS2State;

enum _FLCLEAR {
    FLCLEAR_ZBUFFER = 0,
    FLCLEAR_BACKBUFFER = 1,
};

extern FLPS2State flPs2State;
extern int flPS2FlipCancelFlag; /* frames left to skip swapping the buffers */
extern FLPS2Clay flPS2Clay[FL_CLAY_MAX];
extern int flClayNum; /* the clay handles made */
extern FLTexture flPalette[256];
extern FLTexture flTexture[256];
extern FLPS2DmaControl flPs2VIF1Control;
extern int flPs2GsHandler; /* the GS interrupt handler's id */
extern FLVram *flVramList; /* the VRAM's textures and palettes by address */
extern FLVram flVramControl[FL_VRAM_LIST_MAX];
extern int flVramNum;
extern VRAMBlockHeader flVramStatic[FL_VRAM_STATIC_MAX];
extern int flVramStaticNum;
extern unsigned int flCTH;
extern int flCTNum; /* the textures made */
extern int flPTNum; /* the palettes made */
extern FL_FMS flFMS;
extern MTX flMATRIX[36];
extern MTX flPS2INITMATRIX;
extern MTX flPS2CLIPPROJ;
extern MTX flPS2VIEWPROJ;
extern MTX flACRVIEWPROJ;
extern MTX flACRVIEWPORT;
extern MTX flPS2VIEWPORT;
extern float flPS2Ambient[4];
extern float flPS2FadeColor[4];
extern int flWidth;
extern int flHeight;
extern unsigned int flSystemRenderState;     /* the FLRENDER_ states kept for the shaders */
extern unsigned int flSystemRenderOperation; /* the FLRENDER_ states sent to the GS */
extern float flFogStart;
extern float flFogEnd;
extern unsigned int flFogColor;
extern unsigned int flAmbient;
extern unsigned int flFadeColor;
extern unsigned int flAlphaRefValue;
extern unsigned int flMipmapL;
extern unsigned int flMipmapK;
extern unsigned int flTextureStage[2];
extern FLMaterial flMATERIAL[32];
extern FLLight flLIGHT[3];
extern float flPS2ATTENUATION1[3];
extern unsigned int flPs2FBA;
extern float flPS2FrameTexScaleX;
extern float flPS2FrameTexScaleY;
extern float flViewportDX;
extern float flViewportDY;
extern float flViewportDW;
extern float flViewportDH;
extern float flViewportCX;
extern float flViewportCY;
extern float flViewportLX;
extern float flViewportLY;

int flClear(enum _FLCLEAR target, unsigned int src);
int flLogOut(char *format, ...);
int flInitialize(); /* takes nothing, though main passes the screen size */
int flFlip();       /* takes nothing, though main passes 0 */
void flPS2ChangeGraphicMode(unsigned int fbdepth, unsigned int zbdepth, unsigned int inter_mode, unsigned int video_mode,
                            unsigned int dispw);
void flInitPhaseFinished(void);
void flInitPhaseStarted(void);

#endif
