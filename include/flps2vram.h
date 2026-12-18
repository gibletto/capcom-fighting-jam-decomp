#ifndef FLPS2VRAM_H
#define FLPS2VRAM_H

/* a texture or palette handle's texture */
typedef struct {
    unsigned int flag;      /* 0x00 */
    unsigned int desc;      /* 0x04 */
    unsigned int size;      /* 0x08 */
    unsigned int bitdepth;  /* 0x0C */
    short block_size;       /* 0x10 */
    short block_align;      /* 0x12 */
    short tbp;              /* 0x14 */
    short tw;               /* 0x16 */
    short th;               /* 0x18 */
    short width;            /* 0x1A */
    short height;           /* 0x1C */
    unsigned int format;    /* 0x20 */
    unsigned int mem_handle; /* 0x24 */
    short dma_width;        /* 0x28 */
    short dma_height;       /* 0x2A */
    unsigned int lock_ptr;  /* 0x2C */
    unsigned int tex_num;   /* 0x30 */
    char be_flag;           /* 0x34 */
    char vram_on_flag;      /* 0x35 */
    char dma_type;          /* 0x36 */
    unsigned char lock_flag; /* 0x37 */
} FLTexture;

/* a handle's texture number (from 1) and palette number (from 1, in the high half), 0 for none */
#define FL_TEXTURE_ID(th) ((th) & 0xFFFF)
#define FL_PALETTE_ID(th) (((th) & 0xFFFF0000) >> 16)

/* the texture a handle names, and the palette */
#define FL_TEXTURE_NO(th) (FL_TEXTURE_ID(th) - 1)
#define FL_PALETTE_NO(th) (FL_PALETTE_ID(th) - 1)

/* the textures and palettes there can be */
#define FL_TEXTURE_MAX 256
#define FL_PALETTE_MAX 256

/* the VRAM list's entries, and the areas kept for good */
#define FL_VRAM_LIST_MAX 512
#define FL_VRAM_STATIC_MAX 3

/* an area of VRAM a texture or palette takes, in the list of them by address */
typedef struct _FLVram {
    struct _FLVram *parent; /* 0x00 */
    struct _FLVram *child;  /* 0x04 */
    FLTexture *tex_ptr;     /* 0x08 */
    unsigned int desc;      /* 0x0C */
    unsigned int flag;      /* 0x10 */
    short tbp;              /* 0x14: its first block, 0 when the entry is free */
    short block_size;       /* 0x16 */
    short block_align;      /* 0x18 */
    unsigned short dummy;   /* 0x1A */
} FLVram;

/* an area of VRAM kept for good */
typedef struct {
    short be_flag;           /* 0x0 */
    short tbp;               /* 0x2 */
    unsigned int block_size; /* 0x4 */
} VRAMBlockHeader;

/* an area of a texture or palette, in texels */
typedef struct {
    short x1; /* 0x0 */
    short y1; /* 0x2 */
    short x2; /* 0x4 */
    short y2; /* 0x6 */
} FLRect;

/* how a locked texture's pixels are laid out: each channel's bit size, shift and mask */
typedef struct {
    int rl, rs, rm; /* 0x00 */
    int gl, gs, gm; /* 0x0C */
    int bl, bs, bm; /* 0x18 */
    int al, as, am; /* 0x24 */
} PixelFormat;

/* each channel's bit size, shift and mask: callers then swap red's and blue's shifts, as the GS keeps red low */
static inline void SetPixelFormat(PixelFormat *pf, int rl, int rs, int rm, int gl, int gs, int gm, int bl, int bs,
                                  int bm, int al, int as, int am)
{
    pf->rl = rl; pf->rs = rs; pf->rm = rm; pf->gl = gl; pf->gs = gs; pf->gm = gm;
    pf->bl = bl; pf->bs = bs; pf->bm = bm; pf->al = al; pf->as = as; pf->am = am;
}

/* a locked texture or palette: where its pixels are and how they are laid out */
typedef struct {
    unsigned int desc;       /* 0x00 */
    int width;               /* 0x04 */
    int height;              /* 0x08 */
    int pitch;               /* 0x0C */
    void *ptr;               /* 0x10 */
    int bitdepth;            /* 0x14 */
    PixelFormat pixelformat; /* 0x18 */
} PLContext;

void flReloadTexture(int count, unsigned int *texlist);
void flCompactVRAM(void);
int flUnlockPalette(unsigned int th);
int flUnlockTexture(unsigned int th);
int flLockPalette(FLRect *lprect, unsigned int th, PLContext *lpcontext, unsigned int flag);
int flLockTexture(FLRect *lprect, unsigned int th, PLContext *lpcontext, unsigned int flag);
int flReleasePaletteHandle(unsigned int palette_handle);
int flReleaseTextureHandle(unsigned int texture_handle);
unsigned int flCreateTextureHandle(PLContext *bits, unsigned int flag);
unsigned int flCreatePaletteHandle(PLContext *lpcontext, unsigned int flag);
unsigned int flPS2GetTextureHandle(void);
int flPS2CreateTextureHandle(unsigned int th, unsigned int flag);
short flPS2GetTextureBuffWidth(short width);
short flPS2GetTextureVramBlock(FLTexture *lpflTexture);
unsigned int flPS2GetTextureSize(unsigned int format, int dw, int dh, int bnum);
int flPS2GetVramTransAdrs(FLTexture *lpflTexture, int bnum);
unsigned short flPS2GetStaticVramArea(unsigned int size);
void flPS2ReleaseAllStaticVramArea(void);
int flPS2GetTextureInfoFromContext(PLContext *bits, int bnum, unsigned int th, unsigned int flag);
unsigned int flPS2GetPaletteHandle(void);
int flPS2CreatePaletteHandle(unsigned int ph, unsigned int flag);
int flPS2GetPaletteInfoFromContext(PLContext *bits, unsigned int ph, unsigned int flag);
int flPS2LockTexture(FLRect *lprect, FLTexture *lpflTexture, PLContext *lpcontext, unsigned int flag, int type);
int flPS2UnlockTexture(FLTexture *lpflTexture);
int flPS2ReloadTexture(int count, unsigned int *texlist);
int flPS2ConvertContext(PLContext *lpSrc, PLContext *lpDst, unsigned int direction, unsigned int type);
int flPS2Conv4_8_32(int width, int height, unsigned char *p_input, unsigned char *p_output, int n_bit);
void flPS2VramInit(void);
void flPS2PushVramWork(FLVram *lpVram);
int flPS2AddVramList(FLVram *lpVram, FLTexture *lpflTexture);
int flPS2RewriteVramList(FLVram *lpVram, FLTexture *lpflTexture);
int flPS2DeleteAllVramList(void);
int flPS2GetVramFreeArea(unsigned int *lpflhTexture, int tex_num);
FLVram *flPS2SearchVramSpace(unsigned int size, unsigned int align);
FLVram *flPS2SearchVramChange(FLTexture *lpflTexture, unsigned int *lpflhTexture, int tex_num);

#endif
