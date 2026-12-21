/* The native renderer's copy of the decomp's acrsdk/ps2/flps2vram.c (NATIVE.md):
   what differs from it is the native path's. The textures' uploads and the texture cache's flush after them go
   through the native queue (native.h): the texels stay in the texture's buffer until the frame's send, as the
   upload packets' REF tags left them. */
/* The foundation library's textures and palettes: their handles, their VRAM areas, locking them for the CPU, and
   loading them into VRAM. */
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2vram.h"
#include "foundaps2.h"
#include "native.h"
#include "memfound.h"
#include "prilay.h"
#include "stddef.h"
#include "string.h"

/* lets auto_inline take flPS2CreateTextureHandle and flPS2CreatePaletteHandle */
#pragma inline_max_auto_size(20)

/* the GS's VRAM, in 256-byte blocks */
#define VRAM_BLOCK_MAX 0x4000

/* flPS2SearchVramSpace and flPS2SearchVramChange: nowhere fits */
#define VRAM_NONE ((FLVram *)-1)

/* flPS2SearchVramChange: there is room after the last area */
#define VRAM_AFTER_LAST ((FLVram *)1)

/* a pixel format: each channel's bit count, shift and mask */
#define SET_PIXELFORMAT(pf, rL, rS, rM, gL, gS, gM, bL, bS, bM, aL, aS, aM)                                          \
    ((pf).rl = (rL), (pf).rs = (rS), (pf).rm = (rM), (pf).gl = (gL), (pf).gs = (gS), (pf).gm = (gM), (pf).bl = (bL),  \
     (pf).bs = (bS), (pf).bm = (bM), (pf).al = (aL), (pf).as = (aS), (pf).am = (aM))

/* a context's formats, red highest */
#define PF_ARGB1555(pf) SET_PIXELFORMAT(pf, 5, 10, 0x1F, 5, 5, 0x1F, 5, 0, 0x1F, 1, 15, 1)
#define PF_RGB888(pf) SET_PIXELFORMAT(pf, 8, 16, 0xFF, 8, 8, 0xFF, 8, 0, 0xFF, 0, 0, 0)
#define PF_ARGB8888(pf) SET_PIXELFORMAT(pf, 8, 16, 0xFF, 8, 8, 0xFF, 8, 0, 0xFF, 8, 24, 0xFF)

/* the GS's, red lowest */
#define PF_ABGR1555(pf) (PF_ARGB1555(pf), (pf).rs = 0, (pf).bs = 10, (pf).gl = 5, (pf).gm = 0x1F)
#define PF_BGR888(pf) (PF_RGB888(pf), (pf).rs = 0, (pf).bs = 16)
#define PF_ABGR8888(pf) (PF_ARGB8888(pf), (pf).rs = 0, (pf).bs = 16)

static int flPS2ConvertTextureFromContext(PLContext *lpcontext, FLTexture *lpflTexture, unsigned int type);
static void flPS2VramTrans(FLTexture *lpflTexture);
static void Conv4to32(int width, int height, unsigned char *p_input, unsigned char *p_output);
static void PageConv4to32(unsigned char *p_input, unsigned char *p_output, int p_page_w);
static void BlockConv4to32(unsigned char *p_input, unsigned char *p_output, int p_page_w);
static void Conv8to32(int width, int height, unsigned char *p_input, unsigned char *p_output);
static void PageConv8to32(unsigned char *p_input, unsigned char *p_output, int p_page_w);
static void BlockConv8to32(unsigned char *p_input, unsigned char *p_output, int p_page_w);

/* The port's: each texture's and palette's texels in its system copy have a version, a new number each time they
   may have been written (made, locked, unlocked, or flPS2NativeTextureWritten), so a load from the system copy
   names them to the native sink by their texture, level and version: the same key, the same texels. */
static unsigned int texel_ver[2][FL_TEXTURE_MAX];
static unsigned int texel_ver_next;
/* a texture whose system copy flPS2NativeTextureWritten said was written, in its own layout (a movie's frame): sent
   again by flSFD.c (flPS2NativeResync) */
static unsigned char texel_other[FL_TEXTURE_MAX];

static void flPS2NativeTexelsWritten(FLTexture *lpflTexture)
{
    if (lpflTexture >= flPalette && lpflTexture < flPalette + FL_PALETTE_MAX) {
        texel_ver[1][lpflTexture - flPalette] = ++texel_ver_next;
    } else {
        texel_ver[0][lpflTexture - flTexture] = ++texel_ver_next;
        texel_other[lpflTexture - flTexture] = 0;
    }
}

void flPS2NativeTextureWritten(unsigned int th)
{
    flPS2NativeTexelsWritten(&flTexture[FL_TEXTURE_NO(th)]);
    texel_other[FL_TEXTURE_NO(th)] = 1;
}

/* lpflTexture's id for the host's textures (native.h): 1 + its number, past the textures' for a palette */
static native_u32 flPS2NativeId(FLTexture *lpflTexture)
{
    if (lpflTexture >= flPalette && lpflTexture < flPalette + FL_PALETTE_MAX) {
        return 1 + FL_TEXTURE_MAX + (lpflTexture - flPalette);
    }
    return 1 + (lpflTexture - flTexture);
}

/* the key of level lv of the texels in lpflTexture's system copy */
static native_u64 flPS2NativeTexelKey(FLTexture *lpflTexture, int lv)
{
    unsigned int no;
    unsigned int pal;

    pal = lpflTexture >= flPalette && lpflTexture < flPalette + FL_PALETTE_MAX;
    no = pal ? lpflTexture - flPalette : lpflTexture - flTexture;
    return (native_u64)texel_ver[pal][no] << 32 | (1 + no + pal * FL_TEXTURE_MAX + lv * 2 * FL_TEXTURE_MAX);
}

native_u64 flPS2NativeKey(unsigned int th)
{
    return flPS2NativeTexelKey(&flTexture[FL_TEXTURE_NO(th)], 0);
}

native_u32 flPS2NativeVerLast(void)
{
    return texel_ver_next;
}

void flPS2NativeResync(void)
{
    FLTexture *lpflTexture;
    native_u64 key;
    int no;
    int pal;

    for (pal = 0; pal < 2; pal++) {
        for (no = 0; no < FL_TEXTURE_MAX; no++) {
            lpflTexture = pal ? &flPalette[no] : &flTexture[no];
            /* (one in VRAM whose texels are in its system copy: the others have none to send) */
            if (!lpflTexture->be_flag || !lpflTexture->vram_on_flag || lpflTexture->mem_handle == 0 ||
                texel_ver[pal][no] == 0) {
                continue;
            }
            key = flPS2NativeTexelKey(lpflTexture, 0);
            if (!pal && texel_other[no]) {
                if (!native_tex_has(flPS2NativeId(lpflTexture), key)) {
                    flSfdNativeResent(no, key);
                }
            } else if (!native_tex_has(flPS2NativeId(lpflTexture), key)) {
                native_tex_resent(flPS2NativeId(lpflTexture), 0, lpflTexture->format,
                                  flPS2GetVramTransAdrs(lpflTexture, 0), lpflTexture->width, lpflTexture->height,
                                  flPS2GetSystemBuffAdrs(lpflTexture->mem_handle), key);
            }
        }
    }
}

/* a free VRAM list entry, counted in flVramNum */
static inline FLVram *flPS2PullVramWork(void)
{
    int i;

    for (i = 0; i < FL_VRAM_LIST_MAX; i++) {
        if (flVramControl[i].tbp == 0) {
            flVramNum++;
            return &flVramControl[i];
        }
    }
    return NULL;
}

/* links lpVram into the VRAM list after lpParent, or first */
static inline void flPS2ChainVramWork(FLVram *lpParent, FLVram *lpVram)
{
    FLVram *lpChild = NULL;

    if (lpParent != NULL) {
        lpChild = lpParent->child;
        lpParent->child = lpVram;
    } else if (flVramList == NULL) {
        flVramList = lpVram;
    } else {
        lpChild = flVramList;
        flVramList = lpVram;
    }
    lpVram->parent = lpParent;
    lpVram->child = lpChild;
    if (lpChild != NULL) {
        lpChild->parent = lpVram;
    }
}

/* the VRAM list entry holding lpflTexture, or NULL */
static inline FLVram *flPS2SearchVramList(FLTexture *lpflTexture)
{
    FLVram *lpVram;

    for (lpVram = flVramList; lpVram != NULL; lpVram = lpVram->child) {
        if (lpVram->tex_ptr == lpflTexture) {
            return lpVram;
        }
    }
    return NULL;
}

/* takes lpflTexture out of VRAM */
static inline void flPS2DeleteVramList(FLTexture *lpflTexture)
{
    FLVram *lpVram = flPS2SearchVramList(lpflTexture);

    if (lpVram != NULL) {
        flPS2PushVramWork(lpVram);
    }
}

/* the VRAM blocks a palette takes */
static inline short flPS2GetPaletteVramBlock(FLTexture *lpflPalette)
{
    short vram_block;

    if (lpflPalette->height == 1) {
        vram_block = 2;
    } else {
        switch (lpflPalette->format) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            vram_block = 4;
            break;
        case SCE_GS_PSMCT16:
            vram_block = 4;
            break;
        }
    }
    return vram_block;
}

/* Keeps size bytes of VRAM after the textures' start for good, moving the start past it: its first block, or 0 when
   all three static areas are taken. */
unsigned short flPS2GetStaticVramArea(unsigned int size)
{
    int lp0;
    unsigned int block_size;
    VRAMBlockHeader *lpVramStatic;

    if (flVramStaticNum >= FL_VRAM_STATIC_MAX) {
        return 0;
    }
    flPS2DeleteAllVramList();
    block_size = (size + 0xFF) / 256;
    block_size = (block_size + 0x1F) & ~0x1F;
    lpVramStatic = flVramStatic;
    for (lp0 = 0; lp0 < FL_VRAM_STATIC_MAX; lp0++) {
        if (lpVramStatic->be_flag == 0) {
            break;
        }
        lpVramStatic++;
    }
    lpVramStatic->be_flag = 1;
    lpVramStatic->tbp = flPs2State.TextureStartAdrs;
    lpVramStatic->block_size = block_size;
    flVramStaticNum++;
    flPs2State.TextureStartAdrs += block_size;
    return lpVramStatic->tbp;
}

void flPS2ReleaseAllStaticVramArea(void)
{
    int lp0;

    flPS2DeleteAllVramList();
    for (lp0 = 0; lp0 < FL_VRAM_STATIC_MAX; lp0++) {
        flMemset(&flVramStatic[lp0], 0, sizeof(VRAMBlockHeader));
    }
    flVramStaticNum = 0;
    flPs2State.TextureStartAdrs = 0;
}

unsigned int flCreateTextureHandle(PLContext *bits, unsigned int flag)
{
    FLTexture *lpflTexture;
    unsigned int th = flPS2GetTextureHandle();

    if (th == 0) {
        return 0;
    }
    lpflTexture = &flTexture[FL_TEXTURE_NO(th)];
    flPS2GetTextureInfoFromContext(bits, 1, th, flag);
    if (bits->ptr == NULL) {
        flPS2GetVramFreeArea(&th, 1);
        lpflTexture->mem_handle = flPS2GetSystemMemoryHandle(lpflTexture->size, 2);
        flCTNum++;
    } else {
        flPS2ConvertTextureFromContext(bits, lpflTexture, 0);
        flPS2CreateTextureHandle(th, flag);
    }
    return th;
}

int flPS2GetTextureInfoFromContext(PLContext *bits, int bnum, unsigned int th, unsigned int flag)
{
    FLTexture *lpflTexture = &flTexture[FL_TEXTURE_NO(th)];

    lpflTexture->be_flag = 1;
    lpflTexture->flag = flag;
    lpflTexture->desc = bits->desc;
    lpflTexture->width = bits->width;
    lpflTexture->height = bits->height;
    lpflTexture->dma_type = 0;
    lpflTexture->mem_handle = 0;
    lpflTexture->lock_ptr = 0;
    lpflTexture->lock_flag = 0;
    lpflTexture->tex_num = bnum;
    switch (bits->bitdepth) {
    case 0:
        lpflTexture->format = SCE_GS_PSMT4;
        lpflTexture->bitdepth = 0;
        break;
    case 1:
        lpflTexture->format = SCE_GS_PSMT8;
        lpflTexture->bitdepth = 1;
        break;
    case 2:
        lpflTexture->format = SCE_GS_PSMCT16;
        lpflTexture->bitdepth = 2;
        break;
    case 3:
        lpflTexture->format = SCE_GS_PSMCT24;
        lpflTexture->bitdepth = 3;
        break;
    case 4:
        lpflTexture->format = SCE_GS_PSMCT32;
        lpflTexture->bitdepth = 4;
        break;
    }
    switch (bits->width) {
    case 0x400:
    case 0x200:
    case 0x100:
    case 0x80:
    case 0x40:
    case 0x20:
        break;
    default:
        flLogOut("Not supported width...%d @flPS2GetTextureInfoFromContext", bits->width);
        return 0;
    }
    lpflTexture->tw = flPS2GetTextureBuffWidth(lpflTexture->width);
    switch (bits->height) {
    case 0x400:
    case 0x200:
    case 0x100:
    case 0x80:
    case 0x40:
    case 0x20:
        break;
    default:
        flLogOut("Not supported height...%d @flPS2GetTextureInfoFromContext", bits->height);
        return 0;
    }
    lpflTexture->th = flPS2GetTextureBuffWidth(lpflTexture->height);
    lpflTexture->block_size = flPS2GetTextureVramBlock(lpflTexture);
    lpflTexture->block_align = 0x20;
    lpflTexture->size =
        flPS2GetTextureSize(lpflTexture->format, lpflTexture->width, lpflTexture->height, lpflTexture->tex_num);
    return 1;
}

#pragma auto_inline on
/* Puts texture th in VRAM unless flag keeps it out (1, 4): when there is no room, it stays out. */
int flPS2CreateTextureHandle(unsigned int th, unsigned int flag)
{
    FLTexture *lpflTexture = &flTexture[FL_TEXTURE_NO(th)];

    flPS2NativeTexelsWritten(lpflTexture);
    while (1) {
        switch (flag) {
        case 1:
        case 4:
            break;
        case 5:
        case 2:
        case 3:
        default:
            if (flPS2GetVramFreeArea(&th, 1) == 0) {
                lpflTexture->flag = 4;
                flag = 4;
                continue;
            }
            flPS2VramTrans(lpflTexture);
            native_reg(SCE_GS_TEXFLUSH, 0);
            break;
        }
        flCTNum++;
        return 1;
    }
}
#pragma auto_inline reset

/* Queues the upload of each of the texture's levels to its VRAM. */
static void flPS2VramTrans(FLTexture *lpflTexture)
{
    unsigned int pixel_ptr;
    int lp0;
    int dw;
    int dh;
    int tex_size;
    int tbp;

    pixel_ptr = (unsigned int)flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    dw = lpflTexture->width;
    dh = lpflTexture->height;
    for (lp0 = 0; lp0 < lpflTexture->tex_num; lp0++) {
        switch (lpflTexture->format) {
        case SCE_GS_PSMT4:
            tex_size = (dw * dh) >> 1;
            break;
        case SCE_GS_PSMT8:
            tex_size = dw * dh;
            break;
        case SCE_GS_PSMCT16:
            tex_size = dw * dh * 2;
            break;
        case SCE_GS_PSMCT24:
            tex_size = dw * dh * 4;
            break;
        case SCE_GS_PSMCT32:
            tex_size = dw * dh * 4;
            break;
        }
        tbp = flPS2GetVramTransAdrs(lpflTexture, lp0);
        if (lpflTexture->dma_type == 0) {
            flPS2NativeLoadImage(pixel_ptr, tex_size, tbp, dw / 64, lpflTexture->format, 0, 0, dw, dh,
                                 flPS2NativeTexelKey(lpflTexture, lp0));
        } else {
            flPS2NativeLoadImage(pixel_ptr, tex_size, tbp, lpflTexture->dma_width / 64, SCE_GS_PSMCT32, 0, 0,
                                 lpflTexture->dma_width, lpflTexture->dma_height, flPS2NativeTexelKey(lpflTexture, lp0));
        }
        native_tex_sent(flPS2NativeId(lpflTexture), lp0, lpflTexture->format, tbp, dw, dh, 0, 0, dw, dh,
                        (const void *)pixel_ptr, flPS2NativeTexelKey(lpflTexture, lp0), 0);
        dw >>= 1;
        dh >>= 1;
        pixel_ptr += tex_size;
    }
}

/* The VRAM block of the texture's level bnum, or -1. */
int flPS2GetVramTransAdrs(FLTexture *lpflTexture, int bnum)
{
    int lp0;
    int dw;
    int dh;
    int tbp;
    int tex_size;

    if (lpflTexture->tex_num <= bnum) {
        return -1;
    }
    dw = lpflTexture->width;
    dh = lpflTexture->height;
    tbp = lpflTexture->tbp;
    for (lp0 = 0; lp0 < bnum; lp0++) {
        switch (lpflTexture->format) {
        default:
            return -1;
        case SCE_GS_PSMT4:
            tex_size = (dw * dh) >> 1;
            break;
        case SCE_GS_PSMT8:
            tex_size = dw * dh;
            break;
        case SCE_GS_PSMCT16:
            tex_size = dw * dh * 2;
            break;
        case SCE_GS_PSMCT24:
            tex_size = dw * dh * 4;
            break;
        case SCE_GS_PSMCT32:
            tex_size = dw * dh * 4;
            break;
        }
        tbp += (tex_size + 0xFF) / 256;
        dw >>= 1;
        dh >>= 1;
    }
    return tbp;
}

#pragma auto_inline on
/* A free texture's handle (its number from 1). */
unsigned int flPS2GetTextureHandle(void)
{
    int i;

    for (i = 0; i < FL_TEXTURE_MAX; i++) {
        if (!flTexture[i].be_flag) {
            break;
        }
    }
    return i + 1;
}
#pragma auto_inline reset

unsigned int flCreatePaletteHandle(PLContext *lpcontext, unsigned int flag)
{
    FLTexture *lpflPalette;
    unsigned int ph = flPS2GetPaletteHandle();

    if (ph == 0) {
        return 0;
    }
    lpflPalette = &flPalette[FL_PALETTE_NO(ph)];
    flPS2GetPaletteInfoFromContext(lpcontext, ph, flag);
    if (lpcontext->ptr == NULL) {
        flPS2GetVramFreeArea(&ph, 1);
        lpflPalette->mem_handle = flPS2GetSystemMemoryHandle(lpflPalette->size, 2);
        flPTNum++;
    } else {
        if (lpcontext->width == 0x100) {
            flPS2ConvertTextureFromContext(lpcontext, lpflPalette, 1);
        } else {
            flPS2ConvertTextureFromContext(lpcontext, lpflPalette, 0);
        }
        flPS2CreatePaletteHandle(ph, flag);
    }
    return ph >> 16;
}

int flPS2GetPaletteInfoFromContext(PLContext *bits, unsigned int ph, unsigned int flag)
{
    FLTexture *lpflPalette = &flPalette[FL_PALETTE_NO(ph)];

    if (bits->height != 1) {
        flLogOut("Supported only 1 palette. Unallocatable. @flCreatePaletteHandle");
        return 0;
    }
    switch (bits->bitdepth) {
    default:
        flLogOut("Not supported texture bit depth @flCreatePaletteHandle");
        return 0;
    case 2:
        lpflPalette->format = SCE_GS_PSMCT16;
        lpflPalette->bitdepth = 2;
        break;
    case 3:
        lpflPalette->format = SCE_GS_PSMCT24;
        lpflPalette->bitdepth = 3;
        break;
    case 4:
        lpflPalette->format = SCE_GS_PSMCT32;
        lpflPalette->bitdepth = 4;
        break;
    }
    if (bits->width == 256) {
        lpflPalette->width = 16;
        lpflPalette->height = 16;
    } else {
        lpflPalette->width = 8;
        lpflPalette->height = 2;
    }
    lpflPalette->desc = bits->desc;
    lpflPalette->flag = flag;
    lpflPalette->be_flag = 1;
    lpflPalette->tw = flPS2GetTextureBuffWidth(lpflPalette->width);
    lpflPalette->th = flPS2GetTextureBuffWidth(lpflPalette->height);
    lpflPalette->dma_type = 0;
    lpflPalette->mem_handle = 0;
    lpflPalette->lock_ptr = 0;
    lpflPalette->lock_flag = 0;
    lpflPalette->tex_num = 1;
    lpflPalette->block_size = flPS2GetPaletteVramBlock(lpflPalette);
    lpflPalette->block_align = 1;
    lpflPalette->size =
        flPS2GetTextureSize(lpflPalette->format, lpflPalette->width, lpflPalette->height, lpflPalette->tex_num);
    return 1;
}

#pragma auto_inline on
int flPS2CreatePaletteHandle(unsigned int ph, unsigned int flag)
{
    FLTexture *lpflPalette = &flPalette[FL_PALETTE_NO(ph)];

    flPS2NativeTexelsWritten(lpflPalette);
    while (1) {
        switch (flag) {
        case 1:
        case 4:
            break;
        case 5:
        case 2:
        case 3:
        default:
            if (flPS2GetVramFreeArea(&ph, 1) == 0) {
                lpflPalette->flag = 4;
                flag = 4;
                continue;
            }
            flPS2VramTrans(lpflPalette);
            native_reg(SCE_GS_TEXFLUSH, 0);
            break;
        }
        flPTNum++;
        return 1;
    }
}

/* A free palette's handle (its number from 1, in the high half). */
unsigned int flPS2GetPaletteHandle(void)
{
    int i;

    for (i = 0; i < FL_PALETTE_MAX; i++) {
        if (!flPalette[i].be_flag) {
            break;
        }
    }
    return (i + 1) << 16;
}
#pragma auto_inline reset

int flReleaseTextureHandle(unsigned int texture_handle)
{
    FLTexture *lpflTexture = &flTexture[texture_handle - 1];

    if (texture_handle == 0) {
        return 0;
    }
    if (texture_handle > FL_TEXTURE_MAX) {
        return 0;
    }
    if (lpflTexture->be_flag == 0) {
        return 0;
    }
    flPS2DmaTerminate();
    flPS2DeleteVramList(lpflTexture);
    if (lpflTexture->mem_handle != 0) {
        flPS2ReleaseSystemMemory(lpflTexture->mem_handle);
    }
    flMemset(lpflTexture, 0, sizeof(FLTexture));
    flCTNum--;
    return 1;
}

int flReleasePaletteHandle(unsigned int palette_handle)
{
    FLTexture *lpflPalette = &flPalette[palette_handle - 1];

    if (palette_handle == 0) {
        return 0;
    }
    if (palette_handle > FL_PALETTE_MAX) {
        return 0;
    }
    if (lpflPalette->be_flag == 0) {
        return 0;
    }
    flPS2DmaTerminate();
    flPS2DeleteVramList(lpflPalette);
    if (lpflPalette->mem_handle != 0) {
        flPS2ReleaseSystemMemory(lpflPalette->mem_handle);
    }
    flMemset(lpflPalette, 0, sizeof(FLTexture));
    flPTNum--;
    return 1;
}

int flLockTexture(FLRect *lprect, unsigned int th, PLContext *lpcontext, unsigned int flag)
{
    FLTexture *lpflTexture = &flTexture[th - 1];

    if (th > FL_TEXTURE_MAX) {
        return 0;
    }
    if (!lpflTexture->be_flag) {
        return 0;
    }
    return flPS2LockTexture(lprect, lpflTexture, lpcontext, flag, 0);
}

int flLockPalette(FLRect *lprect, unsigned int th, PLContext *lpcontext, unsigned int flag)
{
    FLTexture *lpflPalette = &flPalette[th - 1];

    if (th > FL_PALETTE_MAX) {
        return 0;
    }
    if (!lpflPalette->be_flag) {
        return 0;
    }
    if (flPS2LockTexture(lprect, lpflPalette, lpcontext, flag, 1) == 0) {
        return 0;
    }
    if (lpflPalette->width == 16 && lpflPalette->height == 16) {
        lpcontext->width = 256;
        lpcontext->height = 1;
    } else {
        lpcontext->width = 16;
        lpcontext->height = 1;
    }
    return 1;
}

/* Fills in lpcontext with the texture's pixels for the CPU. flag's low bits: 0 converts them to the context's
   layout, 1 copies them, 2 and 3 hand over the system memory copy (or an empty buffer). */
int flPS2LockTexture(FLRect *lprect, FLTexture *lpflTexture, PLContext *lpcontext, unsigned int flag, int type)
{
    unsigned char *buff_ptr;
    unsigned char *buff_ptr1;
    PLContext src;

    flPS2NativeTexelsWritten(lpflTexture);
    lpflTexture->lock_flag = flag;
    lpcontext->desc = lpflTexture->desc;
    lpcontext->width = lpflTexture->width;
    lpcontext->height = lpflTexture->height;
    switch (flag & 3) {
    case 0:
        if (lpflTexture->mem_handle == 0) {
            buff_ptr1 = mflTemporaryUse(lpflTexture->size * 2);
            buff_ptr = buff_ptr1 + lpflTexture->size;
            flPS2StoreImageB((unsigned int)buff_ptr1, lpflTexture->size, lpflTexture->tbp, lpflTexture->width / 64,
                             lpflTexture->format, 0, 0, lpflTexture->width, lpflTexture->height);
        } else {
            buff_ptr = mflTemporaryUse(lpflTexture->size);
            buff_ptr1 = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
        }
        lpflTexture->lock_ptr = (unsigned int)buff_ptr;
        lpcontext->ptr = buff_ptr;
        src.desc = lpcontext->desc;
        src.width = lpcontext->width;
        src.height = lpcontext->height;
        src.ptr = buff_ptr1;
        switch (lpflTexture->format) {
        case SCE_GS_PSMT4:
            lpcontext->bitdepth = 0;
            lpcontext->pitch = lpcontext->width / 2;
            flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
            break;
        case SCE_GS_PSMT8:
            lpcontext->bitdepth = 1;
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
            break;
        case SCE_GS_PSMCT16:
            lpcontext->bitdepth = 2;
            PF_ARGB1555(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            src.bitdepth = 2;
            PF_ABGR1555(src.pixelformat);
            src.pitch = src.width * src.bitdepth;
            plConvertContext(lpcontext, &src);
            break;
        case SCE_GS_PSMCT24:
            lpcontext->bitdepth = 3;
            PF_RGB888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            src.bitdepth = 3;
            PF_BGR888(src.pixelformat);
            src.pitch = src.width * src.bitdepth;
            plConvertContext(lpcontext, &src);
            break;
        case SCE_GS_PSMCT32:
            lpcontext->bitdepth = 4;
            PF_ARGB8888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            src.bitdepth = 4;
            PF_ABGR8888(src.pixelformat);
            src.pitch = src.width * src.bitdepth;
            plConvertContext(lpcontext, &src);
            break;
        }
        break;
    case 1:
        buff_ptr = mflTemporaryUse(lpflTexture->size);
        if (lpflTexture->mem_handle == 0) {
            flPS2StoreImageB((unsigned int)buff_ptr, lpflTexture->size, lpflTexture->tbp, lpflTexture->width / 64,
                             lpflTexture->format, 0, 0, lpflTexture->width, lpflTexture->height);
        } else {
            buff_ptr1 = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
            flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
        }
        lpflTexture->lock_ptr = (unsigned int)buff_ptr;
        lpcontext->ptr = buff_ptr;
        switch (lpflTexture->format) {
        case SCE_GS_PSMT4:
            lpcontext->bitdepth = 0;
            lpcontext->pitch = lpcontext->width / 2;
            break;
        case SCE_GS_PSMT8:
            lpcontext->bitdepth = 1;
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT16:
            lpcontext->bitdepth = 2;
            PF_ABGR1555(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT24:
            lpcontext->bitdepth = 3;
            PF_BGR888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT32:
            lpcontext->bitdepth = 4;
            PF_ABGR8888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        }
        break;
    case 2:
        if (lpflTexture->mem_handle == 0) {
            buff_ptr = mflTemporaryUse(lpflTexture->size);
        } else {
            buff_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
        }
        lpflTexture->lock_ptr = (unsigned int)buff_ptr;
        lpcontext->ptr = buff_ptr;
        switch (lpflTexture->format) {
        case SCE_GS_PSMT4:
            lpcontext->bitdepth = 0;
            lpcontext->pitch = lpcontext->width / 2;
            break;
        case SCE_GS_PSMT8:
            lpcontext->bitdepth = 1;
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT16:
            lpcontext->bitdepth = 2;
            PF_ABGR1555(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT24:
            lpcontext->bitdepth = 3;
            PF_BGR888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT32:
            lpcontext->bitdepth = 4;
            PF_ABGR8888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        }
        break;
    case 3:
        if (lpflTexture->mem_handle == 0) {
            buff_ptr = mflTemporaryUse(lpflTexture->size);
        } else {
            buff_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
        }
        lpflTexture->lock_ptr = (unsigned int)buff_ptr;
        lpcontext->ptr = buff_ptr;
        switch (lpflTexture->format) {
        case SCE_GS_PSMT4:
            lpcontext->bitdepth = 0;
            lpcontext->pitch = lpcontext->width / 2;
            break;
        case SCE_GS_PSMT8:
            lpcontext->bitdepth = 1;
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT16:
            lpcontext->bitdepth = 2;
            PF_ABGR1555(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT24:
            lpcontext->bitdepth = 3;
            PF_BGR888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        case SCE_GS_PSMCT32:
            lpcontext->bitdepth = 4;
            PF_ABGR8888(lpcontext->pixelformat);
            lpcontext->pitch = lpcontext->width * lpcontext->bitdepth;
            break;
        }
        break;
    }
    lpcontext->desc |= 2;
    return 1;
}

int flUnlockTexture(unsigned int th)
{
    FLTexture *lpflTexture = &flTexture[th - 1];

    if (th > FL_TEXTURE_MAX) {
        return 0;
    }
    if (!lpflTexture->be_flag) {
        return 0;
    }
    return flPS2UnlockTexture(lpflTexture);
}

int flUnlockPalette(unsigned int th)
{
    FLTexture *lpflPalette = &flPalette[th - 1];

    if (th > FL_PALETTE_MAX) {
        return 0;
    }
    if (!lpflPalette->be_flag) {
        return 0;
    }
    return flPS2UnlockTexture(lpflPalette);
}

/* Takes back a locked texture's pixels and queues their upload to VRAM. */
int flPS2UnlockTexture(FLTexture *lpflTexture)
{
    native_u64 key;
    unsigned int trans_ptr;
    unsigned char *buff_ptr;
    unsigned char *buff_ptr1;
    PLContext src;
    PLContext dst;

    trans_ptr = 0;
    switch (lpflTexture->lock_flag & 3) {
    case 0:
        if (lpflTexture->mem_handle != 0) {
            buff_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
            buff_ptr1 = (unsigned char *)lpflTexture->lock_ptr;
            trans_ptr = (unsigned int)buff_ptr;
        } else {
            buff_ptr = mflTemporaryUse(lpflTexture->size);
            buff_ptr1 = (unsigned char *)lpflTexture->lock_ptr;
            trans_ptr = (unsigned int)buff_ptr;
        }
        src.desc = lpflTexture->desc;
        src.width = lpflTexture->width;
        src.height = lpflTexture->height;
        src.ptr = buff_ptr1;
        dst.desc = lpflTexture->desc;
        dst.width = lpflTexture->width;
        dst.height = lpflTexture->height;
        dst.ptr = buff_ptr;
        switch (lpflTexture->format) {
        case SCE_GS_PSMT4:
        case SCE_GS_PSMT8:
            flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
            break;
        case SCE_GS_PSMCT16:
            src.bitdepth = 2;
            PF_ARGB1555(src.pixelformat);
            src.pitch = src.width * src.bitdepth;
            dst.bitdepth = 2;
            PF_ABGR1555(dst.pixelformat);
            dst.pitch = dst.width * dst.bitdepth;
            plConvertContext(&dst, &src);
            break;
        case SCE_GS_PSMCT24:
            src.bitdepth = 3;
            PF_RGB888(src.pixelformat);
            src.pitch = src.width * src.bitdepth;
            dst.bitdepth = 3;
            PF_BGR888(dst.pixelformat);
            dst.pitch = dst.width * dst.bitdepth;
            plConvertContext(&dst, &src);
            break;
        case SCE_GS_PSMCT32:
            src.bitdepth = 4;
            PF_ARGB8888(src.pixelformat);
            src.pitch = src.width * src.bitdepth;
            dst.bitdepth = 4;
            PF_ABGR8888(dst.pixelformat);
            dst.pitch = dst.width * dst.bitdepth;
            plConvertContext(&dst, &src);
            break;
        }
        break;
    case 1:
        if (lpflTexture->mem_handle != 0) {
            buff_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
            buff_ptr1 = (unsigned char *)lpflTexture->lock_ptr;
            flMemcpy(buff_ptr, buff_ptr1, lpflTexture->size);
            trans_ptr = (unsigned int)buff_ptr;
        } else {
            buff_ptr = (unsigned char *)lpflTexture->lock_ptr;
            trans_ptr = (unsigned int)buff_ptr;
        }
        break;
    case 2:
        trans_ptr = lpflTexture->lock_ptr;
        break;
    case 3:
        trans_ptr = lpflTexture->lock_ptr;
        break;
    }
    lpflTexture->desc &= ~2;
    flPS2NativeTexelsWritten(lpflTexture);
    if (trans_ptr != 0) {
        if (lpflTexture->flag == 1 || lpflTexture->flag == 4) {
            flPS2DeleteVramList(lpflTexture);
            return 1;
        }
        /* (named by its key when it's the system copy) */
        key = lpflTexture->mem_handle != 0 && trans_ptr == (unsigned int)flPS2GetSystemBuffAdrs(lpflTexture->mem_handle)
                  ? flPS2NativeTexelKey(lpflTexture, 0)
                  : 0;
        if (lpflTexture->dma_type == 0) {
            flPS2NativeLoadImage(trans_ptr, lpflTexture->size, lpflTexture->tbp, lpflTexture->width / 64,
                                 lpflTexture->format, 0, 0, lpflTexture->width, lpflTexture->height, key);
        } else {
            flPS2NativeLoadImage(trans_ptr, lpflTexture->size, lpflTexture->tbp, lpflTexture->dma_width / 64,
                                 SCE_GS_PSMCT32, 0, 0, lpflTexture->dma_width, lpflTexture->dma_height, key);
        }
        native_tex_sent(flPS2NativeId(lpflTexture), 0, lpflTexture->format, lpflTexture->tbp, lpflTexture->width,
                        lpflTexture->height, 0, 0, lpflTexture->width, lpflTexture->height, (const void *)trans_ptr, key,
                        0);
        native_reg(SCE_GS_TEXFLUSH, 0);
    }
    return 1;
}

/* Empties VRAM: each texture is loaded again when next used. */
void flCompactVRAM(void)
{
    flPS2DeleteAllVramList();
}

void flReloadTexture(int count, unsigned int *texlist)
{
    flPS2ReloadTexture(count, texlist);
}

/* Loads each texture and palette of texlist that is out of VRAM, making room by moving others out: how many. */
int flPS2ReloadTexture(int count, unsigned int *texlist)
{
    FLVram *lpVram;
    FLTexture *lpflTexture;
    FLTexture *lpflKeep;
    unsigned int th;
    int i;
    int j;
    int trans_ctr;

    lpflKeep = NULL;
    trans_ctr = 0;
    for (i = 0; i < count; i++) {
        th = texlist[i];
        for (j = 0; j < 2; j++) {
            if (j == 0) {
                if (FL_TEXTURE_ID(th) != 0 && FL_TEXTURE_ID(th) < FL_TEXTURE_MAX) {
                    lpflTexture = &flTexture[FL_TEXTURE_NO(th)];
                } else {
                    continue;
                }
            } else if (FL_PALETTE_ID(th) != 0 && FL_PALETTE_ID(th) < FL_PALETTE_MAX) {
                lpflTexture = &flPalette[FL_PALETTE_NO(th)];
            } else {
                continue;
            }
            if (lpflTexture->vram_on_flag == 0) {
                if ((lpVram = flPS2SearchVramSpace(lpflTexture->block_size, lpflTexture->block_align)) != VRAM_NONE) {
                    flPS2AddVramList(lpVram, lpflTexture);
                } else {
                    while ((lpVram = flPS2SearchVramChange(lpflTexture, texlist, count)) == VRAM_NONE) {
                    }
                    flPS2RewriteVramList(lpVram, lpflTexture);
                }
                flPS2VramTrans(lpflTexture);
                lpflKeep = lpflTexture;
                trans_ctr++;
            }
        }
    }
    if (lpflKeep != NULL) {
        native_reg(SCE_GS_TEXFLUSH, 0);
    }
    return trans_ctr;
}

#pragma auto_inline on
/* log2 of the power of two that holds width, from 2 to 1024 (1 for more) */
short flPS2GetTextureBuffWidth(short width)
{
    int i = 1;

    while (1) {
        if ((1 << i) >= width) {
            return i;
        }
        i++;
        if (i > 10) {
            return 1;
        }
    }
}
#pragma auto_inline reset

/* The bytes of a texture of format with bnum levels from dw by dh. */
unsigned int flPS2GetTextureSize(unsigned int format, int dw, int dh, int bnum)
{
    unsigned int tex_size;
    int lp0;

    tex_size = 0;
    for (lp0 = 0; lp0 < bnum; lp0++) {
        switch (format) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            tex_size += dw * dh * 4;
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            tex_size += dw * dh * 2;
            break;
        case SCE_GS_PSMT8:
            tex_size += dw * dh;
            break;
        case SCE_GS_PSMT4:
            tex_size += (dw * dh) >> 1;
            break;
        }
        dw >>= 1;
        dh >>= 1;
    }
    return tex_size;
}

/* The VRAM blocks the texture takes, each level a whole number of pages. */
short flPS2GetTextureVramBlock(FLTexture *lpflTexture)
{
    short vram_block;
    short w;
    short h;
    short dw;
    short dh;
    int lp0;

    switch (lpflTexture->format) {
    case SCE_GS_PSMCT32:
    case SCE_GS_PSMCT24:
        w = 0x40;
        h = 0x20;
        break;
    case SCE_GS_PSMCT16:
    case SCE_GS_PSMCT16S:
        w = 0x40;
        h = 0x40;
        break;
    case SCE_GS_PSMT8:
        w = 0x80;
        h = 0x40;
        break;
    case SCE_GS_PSMT4:
        w = 0x80;
        h = 0x80;
        break;
    }
    dw = lpflTexture->width;
    dh = lpflTexture->height;
    vram_block = 0;
    for (lp0 = 0; lp0 < lpflTexture->tex_num; lp0++) {
        vram_block += ((dw + w - 1) / w) * ((dh + h - 1) / h) << 5;
        dw >>= 1;
        dh >>= 1;
    }
    return vram_block;
}

/* Copies the context's pixels, each level in turn, into a new system memory copy of the texture in the GS's
   layout. type 1 swizzles a 256-colour palette as the GS keeps it. */
static int flPS2ConvertTextureFromContext(PLContext *lpcontext, FLTexture *lpflTexture, unsigned int type)
{
    int lp0;
    int dw;
    int dh;
    PLContext tcon;
    unsigned char *dst_ptr;
    int tex_size;

    lpflTexture->mem_handle = flPS2GetSystemMemoryHandle(lpflTexture->size, 2);
    dst_ptr = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    tcon.bitdepth = lpcontext->bitdepth;
    tcon.desc = lpcontext->desc;
    dw = lpflTexture->width;
    dh = lpflTexture->height;
    for (lp0 = 0; lp0 < lpflTexture->tex_num; lp0++) {
        tcon.width = dw;
        tcon.height = dh;
        tcon.pitch = tcon.width * tcon.bitdepth;
        switch (lpflTexture->format) {
        default:
            flLogOut("Not supported texture bit depth @flPS2ConvertTextureFromContext");
            break;
        case SCE_GS_PSMT4:
            tex_size = (dw * dh) >> 1;
            if (lpflTexture->dma_type == 0) {
                flMemcpy(dst_ptr, lpcontext->ptr, lpflTexture->size);
            } else {
                tcon.ptr = mflTemporaryUse(tex_size);
                flMemcpy(tcon.ptr, lpcontext->ptr, tex_size);
                flPS2Conv4_8_32(dw, dh, tcon.ptr, dst_ptr, 0);
            }
            break;
        case SCE_GS_PSMT8:
            tex_size = dw * dh;
            if (lpflTexture->dma_type == 0) {
                flMemcpy(dst_ptr, lpcontext->ptr, lpflTexture->size);
            } else {
                tcon.ptr = mflTemporaryUse(tex_size);
                flMemcpy(tcon.ptr, lpcontext->ptr, tex_size);
                flPS2Conv4_8_32(dw, dh, tcon.ptr, dst_ptr, 1);
            }
            break;
        case SCE_GS_PSMCT16:
            tex_size = dw * dh * 2;
            tcon.ptr = dst_ptr;
            PF_ABGR1555(tcon.pixelformat);
            flPS2ConvertContext(lpcontext, &tcon, 0, type);
            break;
        case SCE_GS_PSMCT24:
            tex_size = dw * dh * 4;
            tcon.ptr = dst_ptr;
            PF_BGR888(tcon.pixelformat);
            flPS2ConvertContext(lpcontext, &tcon, 0, type);
            break;
        case SCE_GS_PSMCT32:
            tex_size = dw * dh * 4;
            tcon.ptr = dst_ptr;
            PF_ABGR8888(tcon.pixelformat);
            flPS2ConvertContext(lpcontext, &tcon, 0, type);
            break;
        }
        dst_ptr += tex_size;
        dw >>= 1;
        dh >>= 1;
        lpcontext++;
    }
    return 1;
}

/* Copies lpSrc's pixels into lpDst's format. direction 0 goes to the GS (alpha 0xFF becomes 0x80), 1 comes back;
   type 1 is a 256-colour palette, swizzled on the GS's side. */
int flPS2ConvertContext(PLContext *lpSrc, PLContext *lpDst, unsigned int direction, unsigned int type)
{
    int x;
    int y;
    unsigned int r;
    unsigned int g;
    unsigned int b;
    unsigned int a;
    unsigned int color;
    unsigned int wk0;
    unsigned int wk1;
    unsigned char *keep_src;
    unsigned char *keep_dst;
    unsigned char *src;
    unsigned char *dst;
    /* a 256-colour palette's order on the GS: in each 32 colours, the second and third eight swap places */
    static unsigned char clut_tbl[32] = { 0, 1, 2,  3,  4,  5,  6,  7,  16, 17, 18, 19, 20, 21, 22, 23,
                                          8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 28, 29, 30, 31 };

    keep_src = lpSrc->ptr;
    keep_dst = lpDst->ptr;
    wk0 = 0;
    wk1 = 0;
    for (y = 0; y < lpDst->height; y++) {
        for (x = 0; x < lpDst->width; x++) {
            if (type == 1 && direction == 1) {
                src = keep_src;
                src += lpSrc->bitdepth * ((wk0 & 0xE0) + clut_tbl[wk0 & 0x1F]);
            } else {
                src = keep_src + wk1;
                wk1 += lpSrc->bitdepth;
            }
            switch (lpSrc->bitdepth) {
            case 2:
                color = *(unsigned short *)src;
                break;
            case 3:
                color = (src[2] << 16) | (src[1] << 8) | src[0];
                break;
            case 4:
                color = *(unsigned int *)src;
                break;
            }
            r = (lpSrc->pixelformat.rm & (color >> lpSrc->pixelformat.rs)) << (8 - lpSrc->pixelformat.rl);
            g = (lpSrc->pixelformat.gm & (color >> lpSrc->pixelformat.gs)) << (8 - lpSrc->pixelformat.gl);
            b = (lpSrc->pixelformat.bm & (color >> lpSrc->pixelformat.bs)) << (8 - lpSrc->pixelformat.bl);
            a = (lpSrc->pixelformat.am & (color >> lpSrc->pixelformat.as)) << (8 - lpSrc->pixelformat.al);
            if (type == 1 && direction == 0) {
                dst = keep_dst;
                dst += lpDst->bitdepth * ((wk0 & 0xE0) + clut_tbl[wk0 & 0x1F]);
            } else {
                dst = keep_dst + lpDst->pitch * y + lpDst->bitdepth * x;
            }
            if (lpSrc->bitdepth == 4) {
                if (direction == 0) {
                    if (a == 0xFF) {
                        a = 0x80;
                    } else if (a != 0) {
                        a >>= 1;
                        if (a == 0) {
                            a = 1;
                        }
                    }
                } else if (a == 0x80) {
                    a = 0xFF;
                } else {
                    a *= 2;
                }
            }
            color = ((lpDst->pixelformat.am & (a >> (8 - lpDst->pixelformat.al))) << lpDst->pixelformat.as) |
                    (((lpDst->pixelformat.bm & (b >> (8 - lpDst->pixelformat.bl))) << lpDst->pixelformat.bs) |
                     (((lpDst->pixelformat.rm & (r >> (8 - lpDst->pixelformat.rl))) << lpDst->pixelformat.rs) |
                      ((lpDst->pixelformat.gm & (g >> (8 - lpDst->pixelformat.gl))) << lpDst->pixelformat.gs)));
            switch (lpSrc->bitdepth) {
            case 2:
                *(unsigned short *)dst = color;
                break;
            case 3:
                dst[0] = r;
                dst[1] = g;
                dst[2] = b;
                break;
            case 4:
                *(unsigned int *)dst = color;
                break;
            }
            wk0++;
        }
    }
    return 1;
}

/* Where a 4- or 8-bit page's pixels go when it is sent as a 32-bit one. Each block's place in the 32-bit page, across
   and down: */
static int idx32_h[32] = { 0, 1, 0, 1, 2, 3, 2, 3, 0, 1, 0, 1, 2, 3, 2, 3, 4, 5, 4, 5, 6, 7, 6, 7, 4, 5, 4, 5, 6, 7, 6, 7 };
static int idx32_v[32] = { 0, 0, 1, 1, 0, 0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3, 0, 0, 1, 1, 0, 0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3 };

/* the page's blocks in the order they are read: */
static int block_table4[32] = { 0,  2,  8,  10, 1,  3,  9,  11, 4,  6,  12, 14, 5,  7,  13, 15,
                                16, 18, 24, 26, 17, 19, 25, 27, 20, 22, 28, 30, 21, 23, 29, 31 };
static int block_table8[32] = { 0, 1, 4,  5,  16, 17, 20, 21, 2,  3,  6,  7,  18, 19, 22, 23,
                                8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31 };

/* each pixel's byte (8-bit) or nibble (4-bit) in a column, for even and odd columns: */
static int column_tbl4[2][128] = {
    { 0,   260, 8,   268, 16,  276, 24,  284, 1,   261, 9,   269, 17,  277, 25,  285, 2,   262, 10,  270, 18,  278,
      26,  286, 3,   263, 11,  271, 19,  279, 27,  287, 4,   256, 12,  264, 20,  272, 28,  280, 5,   257, 13,  265,
      21,  273, 29,  281, 6,   258, 14,  266, 22,  274, 30,  282, 7,   259, 15,  267, 23,  275, 31,  283, 128, 388,
      136, 396, 144, 404, 152, 412, 129, 389, 137, 397, 145, 405, 153, 413, 130, 390, 138, 398, 146, 406, 154, 414,
      131, 391, 139, 399, 147, 407, 155, 415, 132, 384, 140, 392, 148, 400, 156, 408, 133, 385, 141, 393, 149, 401,
      157, 409, 134, 386, 142, 394, 150, 402, 158, 410, 135, 387, 143, 395, 151, 403, 159, 411 },
    { 4,   256, 12,  264, 20,  272, 28,  280, 5,   257, 13,  265, 21,  273, 29,  281, 6,   258, 14,  266, 22,  274,
      30,  282, 7,   259, 15,  267, 23,  275, 31,  283, 0,   260, 8,   268, 16,  276, 24,  284, 1,   261, 9,   269,
      17,  277, 25,  285, 2,   262, 10,  270, 18,  278, 26,  286, 3,   263, 11,  271, 19,  279, 27,  287, 132, 384,
      140, 392, 148, 400, 156, 408, 133, 385, 141, 393, 149, 401, 157, 409, 134, 386, 142, 394, 150, 402, 158, 410,
      135, 387, 143, 395, 151, 403, 159, 411, 128, 388, 136, 396, 144, 404, 152, 412, 129, 389, 137, 397, 145, 405,
      153, 413, 130, 390, 138, 398, 146, 406, 154, 414, 131, 391, 139, 399, 147, 407, 155, 415 },
};
static int *clm_tbl4_ptr[4] = { column_tbl4[0], column_tbl4[1], column_tbl4[0], column_tbl4[1] };
static int column_tbl8[2][64] = {
    { 0,   260, 8,   268, 1,   261, 9,   269, 2,   262, 10,  270, 3,   263, 11,  271, 4,   256, 12,  264, 5,   257,
      13,  265, 6,   258, 14,  266, 7,   259, 15,  267, 128, 388, 136, 396, 129, 389, 137, 397, 130, 390, 138, 398,
      131, 391, 139, 399, 132, 384, 140, 392, 133, 385, 141, 393, 134, 386, 142, 394, 135, 387, 143, 395 },
    { 4,   256, 12,  264, 5,   257, 13,  265, 6,   258, 14,  266, 7,   259, 15,  267, 0,   260, 8,   268, 1,   261,
      9,   269, 2,   262, 10,  270, 3,   263, 11,  271, 132, 384, 140, 392, 133, 385, 141, 393, 134, 386, 142, 394,
      135, 387, 143, 395, 128, 388, 136, 396, 129, 389, 137, 397, 130, 390, 138, 398, 131, 391, 139, 399 },
};
static int *clm_tbl8_ptr[4] = { column_tbl8[0], column_tbl8[1], column_tbl8[0], column_tbl8[1] };

#pragma auto_inline on
/* Rearranges a 4-bit (n_bit 0) or 8-bit (1) texture so that it can be sent as a 32-bit one: 0, or -1. */
int flPS2Conv4_8_32(int width, int height, unsigned char *p_input, unsigned char *p_output, int n_bit)
{
    switch (n_bit) {
    case 0:
        Conv4to32(width, height, p_input, p_output);
        return 0;
    case 1:
        Conv8to32(width, height, p_input, p_output);
        return 0;
    default:
        return -1;
    }
}
#pragma auto_inline reset

static void Conv4to32(int width, int height, unsigned char *p_input, unsigned char *p_output)
{
    int i;
    int j;
    int k;
    int n_page_h;
    int n_page_w;
    int p_page_w;
    unsigned char *pi0;
    unsigned char *pi1;
    unsigned char input_page[8192];

    n_page_w = p_page_w = (width - 1) / 128 + 1;
    n_page_h = (height - 1) / 128 + 1;
    for (i = 0; i < n_page_h; i++) {
        for (j = 0; j < n_page_w; j++) {
            pi0 = p_input + 0x40 * 0x80 * i * n_page_w + j * 0x40;
            pi1 = input_page;
            for (k = 0; k < 0x80; k++) {
                memcpy(pi1, pi0, 0x40);
                pi0 += 0x40 * n_page_w;
                pi1 += 0x40;
            }
            PageConv4to32(input_page, p_output + 0x100 * 0x20 * i * n_page_w + j * 0x100, p_page_w);
        }
    }
}

static void PageConv4to32(unsigned char *p_input, unsigned char *p_output, int p_page_w)
{
    int i;
    int j;
    int nb;
    int *tbl;
    unsigned char *pi;
    unsigned char *po;
    int n_width = 4;
    int n_height = 8;
    int i_size = 0x40;
    int o_size = 0x100;

    tbl = block_table4;
    for (i = 0; i < n_height; i++) {
        for (j = 0; j < n_width; j++) {
            nb = *tbl++;
            pi = p_input + (i * 0x10 * i_size) + (j * 0x10);
            po = p_output + (idx32_v[nb] * 8 * o_size * p_page_w) + (idx32_h[nb] << 5);
            BlockConv4to32(pi, po, p_page_w);
        }
    }
}

static void BlockConv4to32(unsigned char *p_input, unsigned char *p_output, int p_page_w)
{
    int i;
    int j;
    int k;
    int cno;
    int **pTbl;
    int *tbl;
    unsigned char *pIn;
    unsigned char *pOut;
    unsigned char ld;
    unsigned char ud;

    pIn = p_input;
    pOut = p_output;
    pTbl = clm_tbl4_ptr;
    for (k = 0; k < 4; k++) {
        tbl = *pTbl++;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 0x20; j++) {
                cno = *tbl++;
                if ((cno & 1) == 0) {
                    ld = pIn[cno / 2] & 0xF;
                } else {
                    ld = (pIn[cno / 2] & 0xF0) >> 4;
                }
                cno = *tbl++;
                if ((cno & 1) == 0) {
                    ud = (pIn[cno / 2] & 0xF) << 4;
                } else {
                    ud = pIn[cno / 2] & 0xF0;
                }
                *pOut++ = ld | ud;
            }
            pOut += (p_page_w << 8) - 0x20;
        }
        pIn += 0x100;
    }
}

static void Conv8to32(int width, int height, unsigned char *p_input, unsigned char *p_output)
{
    int i;
    int j;
    int k;
    int n_page_h;
    int n_page_w;
    int p_page_w;
    unsigned char *pi0;
    unsigned char *pi1;
    unsigned char input_page[8192];

    p_page_w = n_page_w = (width - 1) / 128 + 1;
    n_page_h = (height - 1) / 64 + 1;
    for (i = 0; i < n_page_h; i++) {
        for (j = 0; j < n_page_w; j++) {
            pi0 = p_input + 0x80 * 0x40 * i * n_page_w + j * 0x80;
            pi1 = input_page;
            for (k = 0; k < 0x40; k++) {
                memcpy(pi1, pi0, 0x80);
                pi0 += 0x80 * n_page_w;
                pi1 += 0x80;
            }
            PageConv8to32(input_page, p_output + 0x100 * 0x20 * i * n_page_w + j * 0x100, p_page_w);
        }
    }
}

static void PageConv8to32(unsigned char *p_input, unsigned char *p_output, int p_page_w)
{
    int i;
    int j;
    int nb;
    int *tbl;
    unsigned char *pi;
    unsigned char *po;
    int n_width = 8;
    int n_height = 4;
    int i_size = 0x80;
    int o_size = 0x100;

    tbl = block_table8;
    for (i = 0; i < n_height; i++) {
        for (j = 0; j < n_width; j++) {
            nb = *tbl++;
            pi = p_input + (i * 0x10 * i_size) + (j * 0x10);
            po = p_output + (idx32_v[nb] * 8 * o_size * p_page_w) + (idx32_h[nb] << 5);
            BlockConv8to32(pi, po, p_page_w);
        }
    }
}

static void BlockConv8to32(unsigned char *p_input, unsigned char *p_output, int p_page_w)
{
    int i;
    int j;
    int k;
    int **pTbl;
    int *tbl;
    unsigned char *pIn;
    unsigned char *pOut;

    pIn = p_input;
    pOut = p_output;
    pTbl = clm_tbl8_ptr;
    for (k = 0; k < 4; k++) {
        tbl = *pTbl++;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 0x20; j++) {
                *pOut++ = pIn[*tbl++];
            }
            pOut += (p_page_w << 8) - 0x20;
        }
        pIn += 0x200;
    }
}

void flPS2VramInit(void)
{
    int i;

    flCTH = 1;
    flVramStaticNum = 0;
    for (i = 0; i < FL_VRAM_STATIC_MAX; i++) {
        flMemset(&flVramStatic[i], 0, sizeof(VRAMBlockHeader));
    }
    flVramNum = 0;
    flVramList = NULL;
    for (i = 0; i < FL_VRAM_LIST_MAX; i++) {
        flMemset(&flVramControl[i], 0, sizeof(FLVram));
    }
}

/* Takes lpVram out of the VRAM list, its texture out of VRAM. */
void flPS2PushVramWork(FLVram *lpVram)
{
    FLVram *lpParent = lpVram->parent;
    FLVram *lpChild = lpVram->child;

    if (lpParent != NULL) {
        lpParent->child = lpChild;
    } else if (lpChild != NULL) {
        flVramList = lpChild;
    } else {
        flVramList = NULL;
    }
    if (lpChild != NULL) {
        lpChild->parent = lpParent;
    }
    if (lpVram->tex_ptr != NULL) {
        lpVram->tex_ptr->vram_on_flag = 0;
        lpVram->tex_ptr->flag = 4;
    }
    flMemset(lpVram, 0, sizeof(FLVram));
    flVramNum--;
}

/* Puts lpflTexture in VRAM after lpVram's texture, or at the start: 0 when the list is full. */
int flPS2AddVramList(FLVram *lpVram, FLTexture *lpflTexture)
{
    short next_tbp;
    FLVram *lpVramNew;

    if (lpVram == NULL) {
        if ((lpVramNew = flPS2PullVramWork()) == NULL) {
            return 0;
        }
        flPS2ChainVramWork(lpVram, lpVramNew);
        next_tbp = flPs2State.TextureStartAdrs;
    } else {
        if ((lpVramNew = flPS2PullVramWork()) == NULL) {
            return 0;
        }
        flPS2ChainVramWork(lpVram, lpVramNew);
        next_tbp = ~(lpflTexture->block_align - 1) & (lpflTexture->block_align - 1 + (lpVram->tbp + lpVram->block_size));
    }
    lpflTexture->tbp = next_tbp;
    lpflTexture->vram_on_flag = 1;
    lpVramNew->tex_ptr = lpflTexture;
    lpVramNew->desc = lpflTexture->desc;
    lpVramNew->flag = lpflTexture->flag;
    lpVramNew->tbp = next_tbp;
    lpVramNew->block_size = lpflTexture->block_size;
    lpVramNew->block_align = lpflTexture->block_align;
    return 1;
}

/* Puts lpflTexture in VRAM at lpVram's place, moving out its texture and those after it that are in the way, or at
   the start: 0 when the list is full. */
int flPS2RewriteVramList(FLVram *lpVram, FLTexture *lpflTexture)
{
    FLVram *lpVramNext;

    if (lpVram == NULL) {
        if ((lpVram = flPS2PullVramWork()) == NULL) {
            return 0;
        }
        flPS2ChainVramWork(NULL, lpVram);
        lpVram->tbp = flPs2State.TextureStartAdrs;
    } else if (lpVram->child != NULL) {
        lpVramNext = lpVram->child;
        while (lpVramNext->tbp - lpVram->tbp < lpflTexture->block_size) {
            flPS2PushVramWork(lpVramNext);
            if (lpVram->child == NULL) {
                break;
            }
            lpVramNext = lpVram->child;
        }
    }
    if (lpVram->tex_ptr != NULL) {
        lpVram->tex_ptr->vram_on_flag = 0;
        lpVram->tex_ptr->flag = 4;
    }
    lpflTexture->tbp = lpVram->tbp;
    lpflTexture->vram_on_flag = 1;
    lpVram->tex_ptr = lpflTexture;
    lpVram->desc = lpflTexture->desc;
    lpVram->flag = lpflTexture->flag;
    lpVram->block_size = lpflTexture->block_size;
    lpVram->block_align = lpflTexture->block_align;
    return 1;
}

#pragma auto_inline on
/* Empties VRAM. */
int flPS2DeleteAllVramList(void)
{
    while (flVramList != NULL) {
        flPS2PushVramWork(flVramList);
    }
    return 1;
}
#pragma auto_inline reset

/* Puts each texture and palette of lpflhTexture's tex_num handles that is out of VRAM into a free area: 0 when one
   doesn't fit. */
int flPS2GetVramFreeArea(unsigned int *lpflhTexture, int tex_num)
{
    FLVram *lpVram;
    FLTexture *lpflTexture;
    FLTexture *lpflPalette;
    unsigned int th;
    int i;

    for (i = 0; i < tex_num; i++) {
        th = *lpflhTexture++;
        if (FL_TEXTURE_ID(th)) {
            lpflTexture = &flTexture[FL_TEXTURE_NO(th)];
            if (lpflTexture->vram_on_flag == 0) {
                if ((lpVram = flPS2SearchVramSpace(lpflTexture->block_size, lpflTexture->block_align)) == VRAM_NONE) {
                    return 0;
                }
                if (flPS2AddVramList(lpVram, lpflTexture) == 0) {
                    return 0;
                }
            }
        }
        if (FL_PALETTE_ID(th)) {
            lpflPalette = &flPalette[FL_PALETTE_NO(th)];
            if (lpflPalette->vram_on_flag == 0) {
                if ((lpVram = flPS2SearchVramSpace(lpflPalette->block_size, lpflPalette->block_align)) == VRAM_NONE) {
                    return 0;
                }
                if (flPS2AddVramList(lpVram, lpflPalette) == 0) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

/* The VRAM list entry after which size blocks aligned to align are free, NULL for the start, or VRAM_NONE. */
FLVram *flPS2SearchVramSpace(unsigned int size, unsigned int align)
{
    FLVram *lpVram = flVramList;
    FLVram *lpChild;
    unsigned int next_tbp;

    if (lpVram == NULL) {
        return NULL;
    }
    if (lpVram->tbp != flPs2State.TextureStartAdrs && lpVram->tbp - flPs2State.TextureStartAdrs >= size) {
        return NULL;
    }
    while (1) {
        lpChild = lpVram->child;
        next_tbp = lpVram->tbp + lpVram->block_size;
        next_tbp = ~(align - 1) & (next_tbp + (align - 1));
        if (lpChild == NULL) {
            if (lpVram->tbp + lpVram->block_size >= VRAM_BLOCK_MAX) {
                return VRAM_NONE;
            }
            if (next_tbp + size >= VRAM_BLOCK_MAX) {
                return VRAM_NONE;
            }
            return lpVram;
        }
        if (next_tbp < lpChild->tbp && lpChild->tbp - next_tbp >= size) {
            return lpVram;
        }
        lpVram = lpChild;
    }
}

/* The VRAM list entry whose place lpflTexture can take by moving out textures that lpflhTexture's tex_num handles
   don't need, NULL for the start. Textures that are only in VRAM (flag 1, 4) are tried first. */
FLVram *flPS2SearchVramChange(FLTexture *lpflTexture, unsigned int *lpflhTexture, int tex_num)
{
    int i;
    FLVram *lpVram;
    FLVram *lpVramNext;
    FLVram *lpVramKeep;
    FLVram *lpVramOld;
    unsigned int th;
    int loop_num = 0;
    unsigned int next_tbp;

    while (1) {
        lpVram = flVramList;
        if (lpVram == NULL) {
            return NULL;
        }
        while (1) {
            if (loop_num != 0 || lpVram->flag == 1 || lpVram->flag == 4) {
                for (i = 0; i < tex_num; i++) {
                    th = lpflhTexture[i];
                    if (FL_TEXTURE_ID(th) && &flTexture[FL_TEXTURE_NO(th)] == lpVram->tex_ptr) {
                        goto next;
                    }
                    if (FL_PALETTE_ID(th) && &flPalette[FL_PALETTE_NO(th)] == lpVram->tex_ptr) {
                        goto next;
                    }
                }
                next_tbp = ~(lpflTexture->block_align - 1) & (lpVram->tbp + (lpflTexture->block_align - 1));
                if (lpVram->tbp == next_tbp) {
                    if (lpVram->child == NULL) {
                        if (VRAM_BLOCK_MAX - next_tbp >= lpflTexture->block_size) {
                            return lpVram;
                        }
                        goto next;
                    }
                    lpVramKeep = lpVram;
                    lpVramNext = lpVram->child;
                    while (lpVramNext->tbp - next_tbp < lpflTexture->block_size) {
                        lpVram = lpVramNext;
                        if (loop_num == 0 && lpVram->flag != 1 && lpVram->flag != 4) {
                            goto next;
                        }
                        for (i = 0; i < tex_num; i++) {
                            th = lpflhTexture[i];
                            if (FL_TEXTURE_ID(th) && &flTexture[FL_TEXTURE_NO(th)] == lpVram->tex_ptr) {
                                goto next;
                            }
                            if (FL_PALETTE_ID(th) && &flPalette[FL_PALETTE_NO(th)] == lpVram->tex_ptr) {
                                goto next;
                            }
                        }
                        if (lpVram->child == NULL) {
                            if (VRAM_BLOCK_MAX - next_tbp < lpflTexture->block_size) {
                                goto next;
                            }
                            return lpVramKeep;
                        }
                        lpVramNext = lpVram->child;
                    }
                    return lpVramKeep;
                }
            }
        next:
            lpVramOld = lpVram;
            lpVram = lpVram->child;
            if (lpVram == NULL) {
                break;
            }
        }
        if (VRAM_BLOCK_MAX - (lpVramOld->tbp + lpVramOld->block_size) >= lpflTexture->block_size) {
            return VRAM_AFTER_LAST;
        }
        if (loop_num != 0) {
            break;
        }
        loop_num++;
    }
    return VRAM_NONE;
}
