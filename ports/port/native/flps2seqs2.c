/* The native renderer's copy of the decomp's acrsdk/ps2/flps2seqs2.c (NATIVE.md):
   what differs from it is the native path's. A melted cell is sent to its page in VRAM by itself, not the whole
   page, and each cell's sprite is set register by register through the native queue, not queued as a packet. */
/* The foundation library's sequence sprites: sets of 16x16 cells, packed and compressed, that flTransSS melts
   into a cache of texture pages and draws as sprites. */
#include "flps2etc.h"
#include "flps2math.h"
#include "flps2ps.h"
#include "flps2seqs2.h"
#include "flps2vram.h"
#include "foundaps2.h"
#include "memfound.h"
#include "native.h"
#include "prilay.h"
#include "stddef.h"

/* the sets that can be loaded at once */
#define SS_HANDLE_MAX 2

/* each set's texture pages and palettes */
#define SS_TEXTURE_MAX 3
#define SS_PALETTE_MAX 2

/* the cells the texture pages hold: 256 to a page */
#define SS_CACHE_MAX 768

/* the frames a cell stays cached after it was last drawn */
#define SS_CACHE_TIME 6

/* a loaded set */
typedef struct {
    unsigned int hBin;       /* 0x00: the set's data, 0 when the handle is free */
    unsigned int hCCH;       /* 0x04: its SSCache */
    unsigned int hhTX;       /* 0x08: its texture handles */
    unsigned int hhPL;       /* 0x0C: its palette handles */
    unsigned int *ofs_tbl;   /* 0x10: each pattern's place in pat_tbl, and its palette */
    unsigned short *pat_tbl; /* 0x14 */
    unsigned char *cmp_tbl;  /* 0x18: the compressed cells */
    unsigned char *clt_tbl;  /* 0x1C: the palettes */
    unsigned short type;     /* 0x20 */
    unsigned short max;      /* 0x22: the last pattern */
    unsigned short dmy[6];   /* 0x24 */
} SSHandle;

/* the cells in the texture pages: each one's code (plus 1, 0 when free) and the frames it has left */
typedef struct {
    unsigned int cc32[SS_CACHE_MAX];
    unsigned char time[SS_CACHE_MAX];
} SSCache;

/* a set's data: the offsets of its tables from its top */
typedef struct {
    unsigned int id;      /* 0x00 */
    unsigned int type;    /* 0x04 */
    unsigned int ofs_tbl; /* 0x08 */
    unsigned int pat_tbl; /* 0x0C */
    unsigned int cmp_tbl; /* 0x10 */
    unsigned int clt_tbl; /* 0x14 */
    unsigned int dmy[4];  /* 0x18 */
    unsigned int ofs_len; /* 0x28: ofs_tbl's size in bytes */
} SSHeader;

/* a cell's sprite: its registers, then the four corners */
typedef struct {
    unsigned long prim;
    unsigned long tex0;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    float q;
    float v1s;
    float v1t;
    unsigned short v1x;
    unsigned short v1y;
    unsigned int v1z;
    float v2s;
    float v2t;
    unsigned short v2x;
    unsigned short v2y;
    unsigned int v2z;
    float v3s;
    float v3t;
    unsigned short v3x;
    unsigned short v3y;
    unsigned int v3z;
    float v4s;
    float v4t;
    unsigned short v4x;
    unsigned short v4y;
    unsigned int v4z;
} SSVertex;

/* the corner at src through the matrix at mat, its x and y as 12.4 fixed point, to dst */
#ifdef HOST_PORT
/* a host's: VU0's sums in C, x and y truncated to 12.4 as VFTOI4 does */
static inline int vu0_ftoi4(float f)
{
    float x = f * 16.0f;

    return x >= 2147483647.0f ? 0x7FFFFFFF : x <= -2147483648.0f ? (int)0x80000000 : (int)x;
}

static inline void vu0_trans_ftoi4(Vec4 *dst, MTX *mat, Vec4 *src)
{
    Vec4 v = *src;
    float x = mat->m._11 * v.x + mat->m._21 * v.y + mat->m._31 * v.z + mat->m._41 * v.w;
    float y = mat->m._12 * v.x + mat->m._22 * v.y + mat->m._32 * v.z + mat->m._42 * v.w;

    /* (z and w, which calc_vertex never reads, left as they were) */
    *(int *)&dst->x = vu0_ftoi4(x);
    *(int *)&dst->y = vu0_ftoi4(y);
}

#define VU0_TRANS_FTOI4(dst, mat, src) vu0_trans_ftoi4(dst, mat, src)
#else
#define VU0_TRANS_FTOI4(dst, mat, src)                                                                         \
    __asm__ __volatile__("lqc2 vf4, 0x0(%0)\n"                                                              \
                         "lqc2 vf5, 0x0(%2)\n"                                                                 \
                         "lqc2 vf6, 0x10(%2)\n"                                                                \
                         "lqc2 vf7, 0x20(%2)\n"                                                                \
                         "lqc2 vf8, 0x30(%2)\n"                                                                \
                         "vmulax.xyzw ACC, vf5, vf4x\n"                                                        \
                         "vmadday.xyzw ACC, vf6, vf4y\n"                                                       \
                         "vmaddaz.xyzw ACC, vf7, vf4z\n"                                                       \
                         "vmaddw.xyzw vf4, vf8, vf4w\n"                                                        \
                         "vftoi4.xy vf4, vf4\n"                                                                \
                         "sqc2 vf4, 0x0(%1)\n"                                                            \
                         :                                                                                     \
                         : "r"(src), "r"(dst), "r"(mat))
#endif

/* a corner's coordinate once VU0_TRANS_FTOI4 has made it fixed point */
#define FIXED(f) (*(int *)&(f))

SSHandle SeqSpHandle[SS_HANDLE_MAX];

/* in 12.4 fixed point, the screen offset the corners come out at and the 2D offset they are placed at; dy is 1
   to halve y when the screen isn't interlaced */
int ox;
int oy;
int ex;
int ey;
int dy;

/* where cells are expanded, in the scratchpad */
unsigned char *MeltBuff = (unsigned char *)FL_SPR_ADRS;

static void palette_trans(SSHandle *lpSS, unsigned int *lphPL, unsigned int pl);
static int calc_vertex(MTX *mat, Vec4 *pos, SSVertex *vtx, float psz, int atr);

/* flUnlockTexture for page htx, locked to melt cell cde into it. The page is sent whole, as before, when it's out
   of VRAM or holds no other cell: then VRAM may not hold what its system copy does (a new page isn't sent until its
   first melt). Otherwise only the cell's 16x16 texels are sent, copied into the native queue, then a TEXFLUSH as
   flPS2VramTrans's: the page was sent whole when it was put in VRAM or when its first cell was melted, and each cell
   since. It's sent whole too when the host's copy hasn't the page's texels from before the lock (key before) to melt
   the cell into. */
static void unlock_cell(SSCache *lpCCH, unsigned int htx, unsigned short cde, PLContext *con, native_u64 before)
{
    FLTexture *lpflTexture = &flTexture[FL_TEXTURE_NO(htx)];
    unsigned int *cc32;
    unsigned char cell[16 * 16];
    unsigned char *s;
    unsigned char *d;
    int x;
    int y;

    cc32 = &lpCCH->cc32[cde & 0xF00];
    for (x = 0; x < 256; x++) {
        if (x != (cde & 0xFF) && cc32[x] != 0) {
            break;
        }
    }
    if (x == 256 || !lpflTexture->vram_on_flag || lpflTexture->flag == 1 || lpflTexture->flag == 4 ||
        !native_tex_has(FL_TEXTURE_ID(htx), before)) {
        flUnlockTexture(htx);
        return;
    }
    s = (unsigned char *)con->ptr + ((cde & 0xF0) << 8) + ((cde & 0xF) << 4);
    d = cell;
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            *d++ = *s++;
        }
        s += 256 - 16;
    }
    lpflTexture->desc &= ~2;
    native_load_image(lpflTexture->tbp, lpflTexture->width / 64, lpflTexture->format, (cde & 0xF) << 4, cde & 0xF0, 16,
                      16, cell);
    native_tex_sent(FL_TEXTURE_ID(htx), 0, lpflTexture->format, lpflTexture->tbp, lpflTexture->width,
                    lpflTexture->height, (cde & 0xF) << 4, cde & 0xF0, 16, 16, cell, flPS2NativeKey(htx), 1);
    native_reg(SCE_GS_TEXFLUSH, 0);
}

/* a float's bits, as the GS's Q, S and T take them */
static inline unsigned long float_bits(float f)
{
    union {
        float f;
        unsigned int u;
    } v;

    v.f = f;
    return v.u;
}

/* a corner's ST and XYZ2 */
static inline void ss_corner(unsigned long *st, unsigned long *xyz, float s, float t, unsigned short x, unsigned short y,
                             unsigned int z)
{
    *st = float_bits(s) | (unsigned long)float_bits(t) << 32;
    *xyz = x | (unsigned long)y << 16 | (unsigned long)z << 32;
}

/* a cell's sprite set as its REGLIST packet set it: PRIM, TEX0_1, RGBAQ (the NOP between gone), then each corner */
static void ss_sprite(SSVertex *vtx)
{
    unsigned long st[4];
    unsigned long xyz[4];

    ss_corner(&st[0], &xyz[0], vtx->v1s, vtx->v1t, vtx->v1x, vtx->v1y, vtx->v1z);
    ss_corner(&st[1], &xyz[1], vtx->v2s, vtx->v2t, vtx->v2x, vtx->v2y, vtx->v2z);
    ss_corner(&st[2], &xyz[2], vtx->v3s, vtx->v3t, vtx->v3x, vtx->v3y, vtx->v3z);
    ss_corner(&st[3], &xyz[3], vtx->v4s, vtx->v4t, vtx->v4x, vtx->v4y, vtx->v4z);
    native_quad(vtx->prim, vtx->tex0,
                vtx->r | vtx->g << 8 | vtx->b << 16 | (unsigned long)vtx->a << 24 |
                    (unsigned long)float_bits(vtx->q) << 32,
                st, xyz);
}

unsigned int flCreateSSHandle(void *lpTop, unsigned int pl)
{
    unsigned int i;
    unsigned int j;
    SSHandle *lpSS;
    SSCache *lpCCH;
    unsigned int *lphTX;
    unsigned int *lphPL;
    PLContext con;
    PLContext pal;

    lpSS = SeqSpHandle;
    for (i = 0; i < SS_HANDLE_MAX; i++, lpSS++) {
        if (lpSS->hBin == 0) {
            lpSS->hCCH = mflRegisterC(sizeof(SSCache));
            lpSS->hhTX = mflRegisterC(sizeof(unsigned int) * SS_TEXTURE_MAX);
            lpSS->hhPL = mflRegisterC(sizeof(unsigned int) * SS_PALETTE_MAX);
            lpCCH = mflRetrieve(lpSS->hCCH);
            lphTX = mflRetrieve(lpSS->hhTX);
            lphPL = mflRetrieve(lpSS->hhPL);
            for (j = 0; j < SS_CACHE_MAX; j++) {
                lpCCH->cc32[j] = 0;
                lpCCH->time[j] = 0;
            }
            con.desc = PL_DESC_INDEXED;
            con.bitdepth = 1;
            con.ptr = NULL;
            con.width = 256;
            con.height = 256;
            con.pitch = 256;
            for (j = 0; j < SS_TEXTURE_MAX; j++) {
                lphTX[j] = flCreateTextureHandle(&con, 0);
            }
            pal.width = 256;
            pal.height = 1;
            pal.bitdepth = 2;
            pal.pitch = pal.width * pal.bitdepth;
            pal.ptr = NULL;
            pal.desc = 0;
            SetPixelFormat(&pal.pixelformat, 5, 10, 31, 5, 5, 31, 5, 0, 31, 1, 15, 1);
            for (j = 0; j < SS_PALETTE_MAX; j++) {
                lphPL[j] = flCreatePaletteHandle(&pal, 0);
            }
            lpSS->hBin = (unsigned int)lpTop;
            lpSS->ofs_tbl = (unsigned int *)((unsigned char *)lpTop + ((SSHeader *)lpTop)->ofs_tbl);
            lpSS->pat_tbl = (unsigned short *)((unsigned char *)lpTop + ((SSHeader *)lpTop)->pat_tbl);
            lpSS->cmp_tbl = (unsigned char *)lpTop + ((SSHeader *)lpTop)->cmp_tbl - 0x100;
            lpSS->clt_tbl = (unsigned char *)lpTop + ((SSHeader *)lpTop)->clt_tbl;
            lpSS->type = ((SSHeader *)lpTop)->type;
            lpSS->max = ((SSHeader *)lpTop)->ofs_len / sizeof(unsigned int) - 1;
            palette_trans(lpSS, lphPL, pl);
            return i + 1;
        }
    }
    return 0;
}

int flReleaseSSHandle(unsigned int hSS)
{
    int i;
    SSHandle *lpSS;
    unsigned int *lphTX;
    unsigned int *lphPL;

    if (--hSS >= SS_HANDLE_MAX) {
        return 0;
    }
    lpSS = &SeqSpHandle[hSS];
    if (lpSS->hBin == 0) {
        return 1;
    }
    lphPL = mflRetrieve(lpSS->hhPL);
    for (i = 0; i < SS_PALETTE_MAX; i++) {
        flReleasePaletteHandle(lphPL[i]);
    }
    mflRelease(lpSS->hhPL);
    lpSS->hhPL = 0;
    lphTX = mflRetrieve(lpSS->hhTX);
    for (i = 0; i < SS_TEXTURE_MAX; i++) {
        flReleaseTextureHandle(lphTX[i]);
    }
    mflRelease(lpSS->hhTX);
    lpSS->hhTX = 0;
    mflRelease(lpSS->hCCH);
    lpSS->hCCH = 0;
    lpSS->hBin = 0;
    return 1;
}

void flUpdateSSSystem(void)
{
    int i;
    int j;
    SSHandle *lpSS;
    SSCache *lpCCH;
    unsigned char tim;

    lpSS = SeqSpHandle;
    for (i = 0; i < SS_HANDLE_MAX; i++, lpSS++) {
        if (lpSS->hBin == 0) {
            continue;
        }
        if (lpSS->hCCH == 0) {
            continue;
        }
        lpCCH = mflRetrieve(lpSS->hCCH);
        for (j = 0; j < SS_CACHE_MAX; j++) {
            if (lpCCH->cc32[j] != 0) {
                if ((tim = lpCCH->time[j]) != 0) {
                    if (--tim != 0) {
                        lpCCH->time[j] = tim;
                    } else {
                        lpCCH->cc32[j] = 0;
                    }
                }
            }
        }
    }
}

/* The cache entry holding cell cno, marked 0x8000, or the free entry it now takes; 0xFFFF when none is free.
   Either way the entry's time starts again. */
static unsigned short check_cache(SSCache *lpCCH, unsigned int cno)
{
    int i;
    int cde;
    unsigned int *p;

    cde = -1;
    i = SS_CACHE_MAX - 1;
    p = &lpCCH->cc32[i];
    do {
        if (*p == cno + 1) {
            lpCCH->time[i] = SS_CACHE_TIME;
            return i | 0x8000;
        }
        if (cde < 0 && *p == 0) {
            cde = i;
        }
        p--;
    } while (--i >= 0);
    if (cde >= 0) {
        lpCCH->cc32[cde] = cno + 1;
        lpCCH->time[cde] = SS_CACHE_TIME;
        return cde;
    }
    return 0xFFFF;
}

/* Expands a cell of l pixels from b to d: a b below 0x100 is the colour of every pixel (both nibbles of it for a
   4-bit cell of 0x80 bytes); otherwise it's LZ data, each flag bit picking a byte or a copy of 2 to 17 earlier
   ones. Returns the compressed size. */
static int lz_ext3(unsigned char *b, unsigned char *d, unsigned int l)
{
    unsigned char *s;
    unsigned char *e;
    unsigned char *t;
    int flag;
    int fbit;
    unsigned int sadd;
    unsigned int slen;
    unsigned short i;
    unsigned char beta;

    s = b;
    e = d + l;
    fbit = 0;
    if ((unsigned int)b < 0x100) {
        beta = (unsigned int)b;
        if (l == 0x80) {
            beta |= beta << 4;
        }
        for (i = 0; i < l; i++) {
            *d++ = beta;
        }
    } else {
        do {
            if (fbit == 0) {
                fbit = 0x80;
                flag = (char)*s++;
            }
            if (flag & fbit) {
                sadd = *s++;
                slen = sadd & 0xF;
                t = d - ((sadd >> 4) + 1);
                *d++ = *t++;
                do {
                    *d++ = *t++;
                } while (slen--);
            } else {
                *d++ = *s++;
            }
            fbit >>= 1;
        } while (d < e);
    }
    return s - b;
}

static void tm2data8_2(unsigned char *s, unsigned short cde, PLContext *con, unsigned int pl)
{
    int x;
    int y;
    unsigned char *d;
    unsigned char beta;

    d = (unsigned char *)con->ptr + ((cde & 0xF0) << 8) + ((cde & 0xF) << 4);
    if ((unsigned int)s < 0x100) {
        beta = (unsigned char)s + pl;
        for (y = 0; y < 16; y++) {
            for (x = 0; x < 16; x++) {
                *d++ = beta;
            }
            d += 256 - 16;
        }
    } else {
        for (y = 0; y < 16; y++) {
            for (x = 0; x < 16; x++) {
                *d++ = pl + *s++;
            }
            d += 256 - 16;
        }
    }
}

static void palette_trans(SSHandle *lpSS, unsigned int *lphPL, unsigned int pl)
{
    unsigned short i;
    unsigned short j;
    unsigned short k;
    unsigned short *dst;
    unsigned short *src;
    PLContext pal;
    unsigned short max[SS_PALETTE_MAX] = { 16, 8 };

    src = (unsigned short *)lpSS->clt_tbl + (pl & 1) * 0x180;
    for (i = 0; i < SS_PALETTE_MAX; i++) {
        flLockPalette(NULL, *lphPL, &pal, 3);
        dst = pal.ptr;
        for (j = 0; j < max[i]; j++) {
            for (k = 0; k < 16; k++) {
                *dst++ = *src++;
            }
        }
        flUnlockPalette(*lphPL);
        lphPL++;
    }
}

static void pl_change(unsigned int *lphPL, unsigned short *src, unsigned int flg)
{
    unsigned short i;
    unsigned short *dst;
    PLContext pal;
    unsigned char tbl[32] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x10, 0x11, 0x12,
                              0x13, 0x14, 0x15, 0x16, 0x17, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D,
                              0x0E, 0x0F, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };

    flLockPalette(NULL, lphPL[0], &pal, 3);
    dst = pal.ptr;
    if (flg & 1) {
        for (i = 0; i < 64; i++) {
            *dst++ = *src++;
        }
    } else {
        for (i = 0; i < 16; i++) {
            dst[tbl[i]] = *src++;
        }
    }
    flUnlockPalette(lphPL[0]);
}

/* a 4-bit cell from lztbl into MeltBuff, a byte to each pixel: expanded to the buffer's second half first */
static inline void tm2data4(unsigned char *lztbl)
{
    unsigned char *d;
    unsigned char *s;
    unsigned short i;

    d = MeltBuff;
    s = d + 0x100;
    lz_ext3(lztbl, s, 0x80);
    for (i = 0; i < 0x80; i++) {
        *d++ = *s >> 4;
        *d++ = *s++ & 0xF;
    }
}

/* an expanded cell from s into its place cde on a locked texture page, each pixel offset by pl */
static inline void tm2data8(unsigned char *s, unsigned short cde, PLContext *con, unsigned int pl)
{
    int x;
    int y;
    unsigned char *d;

    d = (unsigned char *)con->ptr + ((cde & 0xF0) << 8) + ((cde & 0xF) << 4);
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            *d++ = pl + *s++;
        }
        d += 256 - 16;
    }
}

/* TEX0 for a cell on texture page htx with palette hpl */
static inline unsigned long ss_tex0(unsigned int htx, unsigned int hpl)
{
    FLTexture *lpflTexture = &flTexture[FL_TEXTURE_NO(htx)];
    FLTexture *lpflPalette = &flPalette[FL_TEXTURE_NO(hpl)];

    return SCE_GS_SET_TEX0(lpflTexture->tbp, lpflTexture->width / 64, lpflTexture->format, lpflTexture->tw,
                           lpflTexture->th, 1, 0, lpflPalette->tbp, lpflPalette->format, 0, 0, 2);
}

/* Draws pattern pno of set hSS through mat in colour col: each cell is melted into the texture pages unless
   cached, then queued as a sprite. ofs, when set, is a palette change for pl_change. */
int flTransSS(unsigned int hSS, int pno, MTX *mat, unsigned int col, int ofs, unsigned int flg)
{
    Vec4 pos[4];
    SSVertex vtx;
    SSHandle *lpSS;
    SSCache *lpCCH;
    unsigned int *lphTX;
    unsigned int *lphPL;
    unsigned int *ofs_tbl;
    unsigned short *ptntbl;
    unsigned short *ofstbl;
    unsigned char *lztbl;
    short ptncnt;
    short xpos;
    short ypos;
    unsigned int cltpl;
    unsigned char cltno;
    unsigned int htx;
    unsigned int bound_tx = 0; /* the texture and palette last named to the host (native_tex_bind) */
    unsigned int bound_pl = 0;
    native_u64 before; /* a page's key before its lock (unlock_cell) */
    unsigned int pallist;
    unsigned char pal;
    unsigned int texlist;
    PLContext con;
    int i;

    if (flPs2State.DrawDisable) {
        return 1;
    }
    if (--hSS >= SS_HANDLE_MAX) {
        return 0;
    }
    lpSS = &SeqSpHandle[hSS];
    if (lpSS->hBin == 0) {
        return 0;
    }
    lpCCH = mflRetrieve(lpSS->hCCH);
    lphTX = mflRetrieve(lpSS->hhTX);
    lphPL = mflRetrieve(lpSS->hhPL);
    ofs_tbl = lpSS->ofs_tbl;
    ptntbl = (unsigned short *)((unsigned char *)lpSS->pat_tbl + (ofs_tbl[pno] & 0xFFFFFF));
    ptncnt = (unsigned short)(((ofs_tbl[pno + 1] & 0xFFFFFF) - (ofs_tbl[pno] & 0xFFFFFF)) / 2);
    cltno = (ofs_tbl[pno] & 0xFF000000) >> 20;
    cltpl = (ofs_tbl[pno] & 0xFF000000) << 2;
    pal = (ofs_tbl[pno] & 0xFF000000) >> 28;
    pallist = lphPL[pal] << 16;
    for (i = 0; i < SS_TEXTURE_MAX; i++) {
        texlist = pallist | lphTX[i];
        flReloadTexture(1, &texlist);
    }
    vtx.prim = SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 0, 1, 0, 1, 0, 0, 0, 0);
    vtx.r = ((col >> 16 & 0xFF) + 1) >> 1;
    vtx.g = ((col >> 8 & 0xFF) + 1) >> 1;
    vtx.b = ((col & 0xFF) + 1) >> 1;
    vtx.a = ((col >> 24 & 0xFF) + 1) >> 1;
    vtx.q = 1.0f;
    vtx.v1z = vtx.v2z = vtx.v3z = vtx.v4z = (mat->m._43 - 1.0f) * -0.5f * flPs2State.ZBuffMax;
    ox = flPs2State.ScreenOffsetX << 4;
    oy = flPs2State.ScreenOffsetY << 4;
    ex = flPs2State.D2dOffsetX << 4;
    ey = flPs2State.D2dOffsetY << 4;
    dy = flPs2State.InterlaceMode == 0;
    ofstbl = ptntbl;
    do {
        int i;
        float pox;
        float poy;
        unsigned int code;
        unsigned short cde;
        unsigned short cnt;

        cnt = (*ptntbl >> 12) + 1;
        if (*ptntbl & 0x800) {
            xpos = *ptntbl++ | 0xF000;
        } else {
            xpos = *ptntbl++ & 0xFFF;
        }
        ypos = *ptntbl++;
        pox = xpos;
        poy = ypos;
        for (i = 0; i < cnt; i++) {
            code = *(unsigned int *)ptntbl;
            cde = check_cache(lpCCH, (code & 0x0FFFFFFF) | cltpl);
            if (cde != 0xFFFF) {
                htx = lphTX[(cde >> 8) & 0xF];
                if (!(cde & 0x8000)) {
                    before = flPS2NativeKey(htx);
                    flLockTexture(NULL, htx, &con, 3);
                    if ((code & 0xFFFFFF) < 0x100) {
                        lztbl = (unsigned char *)(code & 0xFFFFFF);
                    } else {
                        lztbl = lpSS->cmp_tbl + (code & 0xFFFFFF);
                    }
                    if (flg & 0x80000000) {
                        tm2data8_2(lztbl, cde, &con, ((code & 0x0F000000) >> 20) | cltno);
                    } else {
                        if (code & 0x10000000) {
                            tm2data4(lztbl);
                        } else {
                            lz_ext3(lztbl, MeltBuff, 0x100);
                        }
                        tm2data8(MeltBuff, cde, &con, ((code & 0x0F000000) >> 20) | cltno);
                    }
                    unlock_cell(lpCCH, htx, cde, &con, before);
                }
                pos[0].x = pox;
                pos[0].y = poy;
                vtx.v1s = 1.0f / 256 * ((cde & 0xF) << 4);
                vtx.v1t = 1.0f / 256 * (cde & 0xF0);
                vtx.tex0 = ss_tex0(htx, lphPL[pal]);
                if (calc_vertex(mat, pos, &vtx, 16.0f, (unsigned short)((code >> 16) & 0xC000))) {
                    if (htx != bound_tx || lphPL[pal] != bound_pl) {
                        bound_tx = htx;
                        bound_pl = lphPL[pal];
                        native_tex_bind(FL_TEXTURE_ID(htx), FL_TEXTURE_ID(lphPL[pal]) + FL_TEXTURE_MAX);
                    }
                    ss_sprite(&vtx);
                }
            }
            ptntbl += 2;
            pox += 16.0f;
        }
    } while ((unsigned short)(ptntbl - ofstbl) < ptncnt);
    if (ofs) {
        pl_change(lphPL, (unsigned short *)ofs, flg);
    }
    return 1;
}

/* Places a cell's sprite: pos[0] is its top left corner and psz its size. The four corners go through mat to the
   screen, and the texture coordinates follow atr's flips; where those differ from the flips mat makes, the first
   corner's are nudged back a fraction of a texel. Returns 1. */
static int calc_vertex(MTX *mat, Vec4 *pos, SSVertex *vtx, float psz, int atr)
{
    float pst;
    float sst;
    int flp;
    unsigned int v1x;
    unsigned int v1y;
    unsigned int v2x;
    unsigned int v2y;
    unsigned int v3x;
    unsigned int v3y;
    unsigned int v4x;
    unsigned int v4y;

    pos[1].x = pos[0].x + psz;
    pos[1].y = pos[0].y;
    pos[2].x = pos[0].x;
    pos[2].y = pos[0].y + psz;
    pos[3].x = pos[0].x + psz;
    pos[3].y = pos[0].y + psz;
    pos[0].z = pos[1].z = pos[2].z = pos[3].z = 0.0f;
    pos[0].w = pos[1].w = pos[2].w = pos[3].w = 1.0f;
    VU0_TRANS_FTOI4(&pos[0], mat, &pos[0]);
    VU0_TRANS_FTOI4(&pos[1], mat, &pos[1]);
    VU0_TRANS_FTOI4(&pos[2], mat, &pos[2]);
    VU0_TRANS_FTOI4(&pos[3], mat, &pos[3]);
    v1x = ex + (FIXED(pos[0].x) - ox);
    v1y = ey + (FIXED(pos[0].y) - oy >> dy);
    v2x = ex + (FIXED(pos[1].x) - ox);
    v2y = ey + (FIXED(pos[1].y) - oy >> dy);
    v3x = ex + (FIXED(pos[2].x) - ox);
    v3y = ey + (FIXED(pos[2].y) - oy >> dy);
    v4x = ex + (FIXED(pos[3].x) - ox);
    v4y = ey + (FIXED(pos[3].y) - oy >> dy);
    psz = 1.0f / 16;
    flp = 0;
    if (v1x == v2x) {
        if (v2y < v1y) {
            flp |= 0x8000;
        }
        if (v3x < v1x) {
            flp |= 0x4000;
        }
    }
    if (v1x == v3x) {
        if (v3y < v1y) {
            flp |= 0x4000;
        }
        if (v2x < v1x) {
            flp |= 0x8000;
        }
    }
    if ((atr ^ flp) & 0xC000) {
        pst = (unsigned short)FIXED(pos[1].x) - (unsigned short)FIXED(pos[0].x) >> 4;
        sst = (unsigned short)FIXED(pos[1].y) - (unsigned short)FIXED(pos[0].y) >> 4;
        sst = pst * pst + sst * sst;
        sst = 1.0f / 256 * (psz / flSqrt(sst));
    }
    if ((atr ^ flp) & 0x8000) {
        vtx->v1s -= sst;
    }
    if ((atr ^ flp) & 0x4000) {
        vtx->v1t -= sst;
    }
    switch (atr & 0xC000) {
    case 0:
        vtx->v2s = vtx->v1s + psz;
        vtx->v2t = vtx->v1t;
        vtx->v3s = vtx->v1s;
        vtx->v3t = vtx->v1t + psz;
        vtx->v4s = vtx->v1s + psz;
        vtx->v4t = vtx->v1t + psz;
        break;
    case 0x8000:
        vtx->v2s = vtx->v1s;
        vtx->v2t = vtx->v1t;
        vtx->v1s = vtx->v1s + psz;
        vtx->v1t = vtx->v1t;
        vtx->v4s = vtx->v2s;
        vtx->v4t = vtx->v2t + psz;
        vtx->v3s = vtx->v2s + psz;
        vtx->v3t = vtx->v2t + psz;
        break;
    case 0x4000:
        vtx->v3s = vtx->v1s;
        vtx->v3t = vtx->v1t;
        vtx->v4s = vtx->v1s + psz;
        vtx->v4t = vtx->v1t;
        vtx->v1s = vtx->v1s;
        vtx->v1t = vtx->v1t + psz;
        vtx->v2s = vtx->v3s + psz;
        vtx->v2t = vtx->v3t + psz;
        break;
    case 0xC000:
        vtx->v4s = vtx->v1s;
        vtx->v4t = vtx->v1t;
        vtx->v3s = vtx->v1s + psz;
        vtx->v3t = vtx->v1t;
        vtx->v2s = vtx->v1s;
        vtx->v2t = vtx->v1t + psz;
        vtx->v1s = vtx->v1s + psz;
        vtx->v1t = vtx->v1t + psz;
        break;
    }
    vtx->v1x = v1x;
    vtx->v1y = v1y;
    vtx->v2x = v2x;
    vtx->v2y = v2y;
    vtx->v3x = v3x;
    vtx->v3y = v3y;
    vtx->v4x = v4x;
    vtx->v4y = v4y;
    return 1;
}
