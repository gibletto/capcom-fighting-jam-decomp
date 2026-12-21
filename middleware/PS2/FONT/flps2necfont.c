/* The foundation library's system font: 22x22 Shift-JIS text, its glyphs cached in two textures and drawn as sprites. */
#include "eestruct.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2math.h"
#include "flps2necfont.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "foundaps2.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"

#pragma inline_depth(2)

#define NF_WORK_SIZE 0xD0000 /* the work flfntCreate is given */
#define NF_PAL_MAX 16        /* palettes, of 4 colours used out of 16 */
#define NF_PAL_BYTES 64
#define NF_CHAR_MAX 7808     /* glyphs in the font */
#define NF_CHAR_BYTES 100    /* a glyph: 20 rows of 20 pixels at 2 bits */
#define NF_STACK_MAX 5       /* stacks of strings, by depth */
#define NF_STACK_SIZE 128    /* strings in a stack */
#define NF_HEAP_SIZE 0x8000  /* the strings' text */
#define NF_CELL_SIZE 22      /* a glyph's cell in a texture */
#define NF_TEX_CELLS 121     /* cells in a texture: 11 by 11 */
#define NF_CELL_MAX 242      /* cells in both textures */
#define NF_CHK_EMPTY 0xFF    /* chk for a glyph not in a cell */

/* where flfntCreate puts each part of the work */
#define NF_PAL_TOP 0x4000
#define NF_FONT_TOP (NF_PAL_TOP + NF_PAL_MAX * NF_PAL_BYTES)
#define NF_STACK_TOP (NF_FONT_TOP + NF_CHAR_MAX * NF_CHAR_BYTES)
#define NF_HEAP_TOP (NF_STACK_TOP + NF_STACK_MAX * NF_STACK_SIZE * 16)

/* whether c is the first byte of a two-byte Shift-JIS character */
#define SJIS_LEAD(c) (((c) >= 0x80 && (c) <= 0x9F) || ((c) >= 0xE0 && (c) <= 0xFF))

/* a colour's blue, green and red into row n of col */
#define NF_COL_SET(col, n, c)                                                                                      \
    do {                                                                                                           \
        int row = (n);                                                                                             \
                                                                                                                   \
        (col)[row][0] = (c);                                                                                       \
        (col)[row][1] = (c) >> 8;                                                                                  \
        (col)[row][2] = (c) >> 16;                                                                                 \
    } while (0)

/* the GS registers a glyph's texture needs, sent ahead of the glyphs that use it */
typedef struct {
    QWORD vifcode; /* 0x00 */
    QWORD giftag;  /* 0x10 */
    QWORD tex0;    /* 0x20 */
    QWORD tex1;    /* 0x30 */
} NF_TEX_TAG;

/* a glyph's sprite */
typedef struct {
    QWORD vifcode;      /* 0x00 */
    QWORD giftag;       /* 0x10 */
    unsigned long prim; /* 0x20 */
    unsigned long color; /* 0x28 */
    unsigned long uv0;  /* 0x30 */
    unsigned long xyz0; /* 0x38 */
    unsigned long uv1;  /* 0x40 */
    unsigned long xyz1; /* 0x48 */
} NF_PRIM_TAG;

/* the end of a frame's packet */
typedef struct {
    QWORD dmatag0; /* 0x00 */
    QWORD vifcode; /* 0x10 */
} NF_TERM_TAG;

NF_WORK *np;

static unsigned int flfntMakeHandle(void);
static void flfntFontPuts(unsigned char *str, NF_DATA *nfd);
static void flfntFontPutc(unsigned int index, NF_DATA *nfd);
static void flfntDrawTerm(void);
static int flfntSjis2Jis(unsigned int code);
static void flnecReloadTexture(void);
static void flnecExpandFont(unsigned char *src, unsigned char *dst);
static int flnecCheckString(void);

/* Empties the glyph cache. */
static inline void flfntCacheReset(void)
{
    int i;

    for (i = 0; i < NF_CHAR_MAX; i++) {
        np->chk[i] = NF_CHK_EMPTY;
    }
    np->ptr = 0;
    np->update_ptr = 0;
    np->update_next = 0;
}

/* Caches glyph index in the next cell, to be expanded into its texture. */
static inline void flfntCacheEntry(unsigned short index)
{
    if (np->chk[index] == NF_CHK_EMPTY) {
        np->chk[index] = np->ptr;
        np->ptr++;
        np->update[np->update_next] = index;
        np->update_next++;
    }
}

/* the Shift-JIS character for the one-byte character c */
static inline unsigned int flfntHan2Zen(unsigned char c)
{
    if (c < 0x21) {
        return 0x8140;
    }
    if (c < 0x60) {
        return c + 0x851F;
    }
    if (c < 0x80) {
        return c + 0x8520;
    }
    if (c == 0xA5) {
        return 0x85A3;
    }
    return c + 0x84FE;
}

/* the glyph of JIS character jis, or -1 if the font hasn't one */
static inline int flfntJisIndex(int jis)
{
    int index;

    index = ((jis >> 8) - 0x21) * 94;
    index += (jis & 0xFF) - 0x21;
    if (index >= NF_CHAR_MAX) {
        return -1;
    }
    return index;
}

/* Brings the cache up to date with the strings and starts the frame's packet. */
static inline void flfntDrawStart(void)
{
    np->pal_keep = -1;
    if (flnecCheckString()) {
        flfntCacheReset();
        flnecCheckString();
    }
    flnecReloadTexture();
    np->padrs_top = (unsigned char *)((flPs2State.SystemTmpBuffNow + 15) & ~15);
    np->padrs_cur = np->padrs_top;
    if (flPs2State.SystemTmpBuffEndAdrs - (unsigned int)np->padrs_cur >= sizeof(QWORD)) {
        np->padrs_cur += sizeof(QWORD);
        np->disp_str = 0;
        np->old_th = 0;
        np->old_sampling = -1;
    }
}

/* Sets the font up in free_work, flfntGetSystemMemorySize bytes. */
void flfntCreate(char *free_work)
{
    np = (NF_WORK *)free_work;
    memset(free_work, 0, NF_WORK_SIZE);
    np->pal_adrs = (unsigned char *)free_work + NF_PAL_TOP;
    np->font_adrs = (unsigned char *)free_work + NF_FONT_TOP;
    np->stack_ptr[0] = (NF_DATA *)(free_work + NF_STACK_TOP) + NF_STACK_SIZE * 0;
    np->stack_ptr[1] = (NF_DATA *)(free_work + NF_STACK_TOP) + NF_STACK_SIZE * 1;
    np->stack_ptr[2] = (NF_DATA *)(free_work + NF_STACK_TOP) + NF_STACK_SIZE * 2;
    np->stack_ptr[3] = (NF_DATA *)(free_work + NF_STACK_TOP) + NF_STACK_SIZE * 3;
    np->stack_ptr[4] = (NF_DATA *)(free_work + NF_STACK_TOP) + NF_STACK_SIZE * 4;
    np->heap_adrs = (unsigned char *)free_work + NF_HEAP_TOP;
    np->width = NF_CELL_SIZE;
    np->height = NF_CELL_SIZE;
    np->handle = flfntMakeHandle();
}

/* the work flfntCreate needs */
unsigned int flfntGetSystemMemorySize(void)
{
    return NF_WORK_SIZE;
}

/* Empties the stacks and the text, and puts the cursor back to its defaults. Inlined in flfntInit. */
#pragma auto_inline on
void flfntStackReset(void)
{
    np->stack_num[0] = 0;
    np->stack_num[1] = 0;
    np->stack_num[2] = 0;
    np->stack_num[3] = 0;
    np->stack_num[4] = 0;
    np->pos_x = 0;
    np->pos_y = 0;
    np->pos_z = 10.0f;
    np->size_x = np->width;
    np->size_y = np->height;
    np->pal = 0;
    np->heap_num = 0;
    np->half_type = 1;
    np->update_next = np->update_ptr;
}
#pragma auto_inline reset

/* Resets the stacks and empties the glyph cache. */
void flfntInit(void)
{
    flfntStackReset();
    flfntCacheReset();
}

/* Sets palette no's colours 0 to 3 to c0 to c3 (0xAARRGGBB) and sends them to its palette, if it has one. With
   alpha in c0 all four are solid; without it, colour 0 and black ones are see-through. */
void flfntSetPalData(int no, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3)
{
    unsigned char *pal;
    unsigned char a;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char col[4][3];
    int i;
    PLContext context;
    unsigned int *src;
    unsigned int *dst;

    no %= NF_PAL_MAX;
    pal = np->pal_adrs + no * NF_PAL_BYTES;
    a = (c0 & 0xFF000000) ? 0x80 : 0;
    NF_COL_SET(col, 0, c0);
    NF_COL_SET(col, 1, c1);
    NF_COL_SET(col, 2, c2);
    NF_COL_SET(col, 3, c3);
    for (i = 0; i < 4; i++) {
        b = col[i][0];
        g = col[i][1];
        r = col[i][2];
        *pal++ = r;
        *pal++ = g;
        *pal++ = b;
        if (a | !i) {
            *pal++ = a;
        } else if (!r && !g && !b) {
            *pal++ = 0;
        } else {
            *pal++ = 0x80;
        }
    }
    if (np->pal_hd[no]) {
        unsigned int ph = np->pal_hd[no];

        flLockPalette(0, ph, &context, 2);
        src = (unsigned int *)(np->pal_adrs + no * NF_PAL_BYTES);
        dst = context.ptr;
        for (i = 0; i < 4; i++) {
            *dst++ = *src++;
        }
        flUnlockPalette(ph);
    }
}

/* Sets the size of the characters printed next. */
void flfntSetSize(unsigned char size_x, unsigned char size_y)
{
    np->size_x = size_x;
    np->size_y = size_y;
}

/* Moves the cursor to x, y. */
void flfntLocate(short x, short y)
{
    np->pos_x = x;
    np->pos_y = y;
}

/* Sets the depth of the text printed next, which picks its stack. */
void flfntSetZ(float z)
{
    np->pos_z = z;
}

/* Sets the palette of the text printed next. */
void flfntSetPalette(short pal)
{
    np->pal = pal % NF_PAL_MAX;
}

/* Prints str, formatted, at the cursor, onto the stack its depth picks. */
void flfntPrintf(char *str, ...)
{
    NF_DATA *nfd;
    int no;
    va_list va_ptr;

    no = 5.0f * (np->pos_z / 1000.0f);
    if (no < 0) {
        no = 0;
    }
    if (no >= NF_STACK_MAX) {
        no = NF_STACK_MAX - 1;
    }
    if (np->stack_num[no] < NF_STACK_SIZE) {
        nfd = &np->stack_ptr[no][np->stack_num[no]];
        np->stack_num[no]++;
        nfd->cx = np->pos_x;
        nfd->cy = np->pos_y;
        nfd->cz = np->pos_z;
        nfd->size_x = np->size_x;
        nfd->size_y = np->size_y;
        nfd->pal = np->pal;
        nfd->str = (char *)np->heap_adrs + np->heap_num;
        va_start(va_ptr, str);
        np->heap_num += vsprintf(nfd->str, str, va_ptr);
        if (np->heap_num >= NF_HEAP_SIZE) {
            np->heap_num = NF_HEAP_SIZE - 1;
        }
        np->heap_adrs[np->heap_num] = 0;
        np->heap_num++;
    }
}

/* Draws every stack back to front in one packet, with the render states the font needs and without setting the view. */
void flfntDrawAll(void)
{
    NF_DATA *nfd;
    int i;
    int no;

    flSetRenderState(FLRENDER_ALPHABLENDENABLE, 0x1000000);
    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_ALPHATEST, 5);
    flSetRenderState(FLRENDER_ALPHAREF, 0);
    flSetRenderState(FLRENDER_ZWRITE, 0);
    flfntDrawStart();
    for (no = NF_STACK_MAX - 1; no >= 0; no--) {
        nfd = np->stack_ptr[no];
        for (i = 0; i < np->stack_num[no]; i++, nfd++) {
            flfntFontPuts((unsigned char *)nfd->str, nfd);
        }
    }
    flfntDrawTerm();
    flSetRenderState(FLRENDER_ZWRITE, 1);
}

/* Makes the font's two textures and sixteen palettes, sets palette 0 and empties the cache; returns the first texture. */
static unsigned int flfntMakeHandle(void)
{
    static PLContext tex = { 4, 256, 256, 128, 0, 0, { 8, 0, 0xFF, 8, 8, 0xFF, 8, 16, 0xFF, 8, 24, 0xFF } };
    static PLContext pal = { 0, 16, 1, 64, 0, 4, { 8, 0, 0xFF, 8, 8, 0xFF, 8, 16, 0xFF, 8, 24, 0xFF } };
    unsigned int th;
    unsigned int ph;
    int i;

    for (i = 0; i < 2; i++) {
        th = flCreateTextureHandle(&tex, 4);
        np->tex_hd[i] = th;
    }
    for (i = 0; i < NF_PAL_MAX; i++) {
        pal.ptr = np->pal_adrs + i * NF_PAL_BYTES;
        ph = flCreatePaletteHandle(&pal, 4);
        np->pal_hd[i] = ph;
    }
    flfntSetPalData(0, 0, 0xFF333333, 0xFF999999, 0xFFFFFFFF);
    flfntCacheReset();
    return np->tex_hd[0];
}

/* Draws str with nfd's position, size and palette, starting a new line at each '\n'. */
static void flfntFontPuts(unsigned char *str, NF_DATA *nfd)
{
    int han_f;
    unsigned int code;

    np->cur_x = nfd->cx;
    np->cur_y = nfd->cy;
    while (1) {
        code = *str++;
        if (code == 0) {
            return;
        }
        if (code == '\n') {
            np->cur_x = nfd->cx;
            np->cur_y += nfd->size_y;
            continue;
        }
        if (SJIS_LEAD(code)) {
            if (*str == 0) {
                return;
            }
            code <<= 8;
            code |= *str++;
            han_f = 0;
        } else {
            code = flfntHan2Zen(code);
            han_f = 1;
        }
        if (code != 0x8140) {
            code = flfntJisIndex(flfntSjis2Jis(code));
            if ((int)code >= 0) {
                flfntFontPutc(code, nfd);
            }
        }
        if (!han_f) {
            np->cur_x += nfd->size_x;
        } else if (np->half_type) {
            np->cur_x += nfd->size_x / 2;
        } else {
            np->cur_x += nfd->size_x * 2 / 3;
        }
    }
}

/* Adds glyph index's sprite at the cursor to the packet, preceded by its texture's registers when they change. */
static void flfntFontPutc(unsigned int index, NF_DATA *nfd)
{
    unsigned int th;
    unsigned int m;
    int i;
    NF_TEX_TAG *tex_tag;
    NF_PRIM_TAG *prim_tag;
    FLTexture *lpflTexture;
    FLTexture *lpflPalette;
    unsigned int u;
    unsigned int v;
    unsigned int x0;
    unsigned int x1;
    unsigned int y0;
    unsigned int y1;
    unsigned int ox;
    unsigned int oy;

    i = np->chk[index];
    th = np->tex_hd[i / NF_TEX_CELLS] | (np->pal_hd[nfd->pal] << 16);
    m = !(nfd->size_x == NF_CELL_SIZE && nfd->size_y == NF_CELL_SIZE);
    if (th != np->old_th || m != np->old_sampling) {
        np->old_th = th;
        np->old_sampling = m;
        lpflTexture = &flTexture[(th & 0xFFFF) - 1];
        lpflPalette = &flPalette[((th & 0xFFFF0000) >> 16) - 1];
        if (flPs2State.SystemTmpBuffEndAdrs - (unsigned int)np->padrs_cur < sizeof(NF_TEX_TAG)) {
            return;
        }
        tex_tag = (NF_TEX_TAG *)np->padrs_cur;
        tex_tag->vifcode.UI32[0] = 0;
        tex_tag->vifcode.UI32[1] = 0;
        tex_tag->vifcode.UI32[2] = 0;
        tex_tag->vifcode.UI32[3] = SCE_VIF1_SET_DIRECT(3, 0);
        tex_tag->giftag.UI64[0] = SCE_GIF_SET_TAG(2, 1, 0, 0, SCE_GIF_PACKED, 1);
        tex_tag->giftag.UI64[1] = SCE_GIF_PACKED_AD;
        tex_tag->tex0.UI64[0] = SCE_GS_SET_TEX0(lpflTexture->tbp, 4, lpflTexture->format, lpflTexture->tw,
                                                lpflTexture->th, 1, 0, lpflPalette->tbp, lpflPalette->format, 0, 0, 2);
        tex_tag->tex0.UI64[1] = SCE_GS_TEX0_1;
        tex_tag->tex1.UI64[0] = SCE_GS_SET_TEX1(0, 0, m, m, 0, 0, 0);
        tex_tag->tex1.UI64[1] = SCE_GS_TEX1_1;
        np->padrs_cur += sizeof(NF_TEX_TAG);
    }
    np->disp_str++;
    if (flPs2State.SystemTmpBuffEndAdrs - (unsigned int)np->padrs_cur < sizeof(NF_PRIM_TAG)) {
        return;
    }
    prim_tag = (NF_PRIM_TAG *)np->padrs_cur;
    prim_tag->vifcode.UI32[0] = 0;
    prim_tag->vifcode.UI32[1] = 0;
    prim_tag->vifcode.UI32[2] = 0;
    prim_tag->vifcode.UI32[3] = SCE_VIF1_SET_DIRECT(4, 0);
    prim_tag->giftag.UI64[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_REGLIST, 6);
    prim_tag->giftag.UI64[1] = SCE_GS_PRIM | SCE_GS_RGBAQ << 4 | SCE_GS_UV << 8 | SCE_GS_XYZ2 << 12 |
                               SCE_GS_UV << 16 | SCE_GS_XYZ2 << 20;
    prim_tag->prim = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 1, 0, 1, 0, 0);
    prim_tag->color = SCE_GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 1);
    i %= NF_TEX_CELLS;
    u = i % 11 * NF_CELL_SIZE + 1;
    v = i / 11 * NF_CELL_SIZE + 1;
    prim_tag->uv0 = SCE_GS_SET_UV(u << 4, v << 4);
#ifdef TARGET_PS2
    ox = (4096 - flWidth) / 2 << 4;
    oy = (4096 - flHeight) / 2 << 4;
    x0 = 16.0f * (np->cur_x * (flWidth / 640.0f));
    y0 = np->cur_y;
    x1 = 16.0f * ((flWidth / 640.0f) * (np->cur_x + nfd->size_x));
#else
    ox = (4096 - flPs2State.DispWidth) / 2 << 4;
    oy = (4096 - flPs2State.DispHeight) / 2 << 4;
    x0 = 16.0f * (np->cur_x * (flPs2State.DispWidth / 640.0f));
    y0 = np->cur_y;
    x1 = 16.0f * ((flPs2State.DispWidth / 640.0f) * (np->cur_x + nfd->size_x));
#endif
    y1 = np->cur_y + nfd->size_y;
    y0 <<= 4;
    y1 <<= 4;
    if (!flPs2State.InterlaceMode) {
        y0 >>= 1;
        y1 >>= 1;
    }
    x0 += ox;
    y0 += oy;
    x1 += ox;
    y1 += oy;
    prim_tag->xyz0 = SCE_GS_SET_XYZ(x0, y0, 0xFFFFFFFF);
    prim_tag->uv1 = SCE_GS_SET_UV((u + NF_CELL_SIZE) << 4, (v + NF_CELL_SIZE) << 4);
    prim_tag->xyz1 = SCE_GS_SET_XYZ(x1, y1, 0xFFFFFFFF);
    np->padrs_cur += sizeof(NF_PRIM_TAG);
}

/* Ends the frame's packet and queues it, if it drew anything. */
static void flfntDrawTerm(void)
{
    QWORD *dmatag;
    NF_TERM_TAG *tep;

    if (np->disp_str) {
        dmatag = (QWORD *)np->padrs_top;
        dmatag->UI32[0] = DMA_TAG_CNT | ((unsigned int)(np->padrs_cur - np->padrs_top) / 16 - 1);
        dmatag->UI32[1] = 0;
        dmatag->UI32[2] = 0;
        dmatag->UI32[3] = 0;
        tep = (NF_TERM_TAG *)np->padrs_cur;
        tep->dmatag0.UI32[0] = DMA_TAG_IRQ | DMA_TAG_END | 1;
        tep->dmatag0.UI32[1] = 0;
        tep->dmatag0.UI32[2] = 0;
        tep->dmatag0.UI32[3] = 0;
        QWORD_CLEAR(tep->vifcode.UI128);
        np->padrs_cur += sizeof(NF_TERM_TAG);
        flPS2GetSystemTmpBuff(np->padrs_cur - np->padrs_top, 16);
        flPS2DmaAddQueue2(0, (unsigned int)np->padrs_top & 0x0FFFFFFF, (unsigned int)tep, &flPs2VIF1Control);
    }
}

/* the JIS character for Shift-JIS character code */
static int flfntSjis2Jis(unsigned int code)
{
    unsigned int ih;
    unsigned int il;

    ih = (code >> 8) & 0xFF;
    il = code & 0xFF;
    if (ih >= 0x81L && ih < 0xA0L) {
        ih -= 0x81;
    } else if (ih >= 0xE0L && ih < 0xF0L) {
        ih = ih - 0xC1L;
    }
    ih *= 2;
    if (il >= 0x40L && il < 0x7FL) {
        il -= 0x40;
    } else if (il >= 0x80L && il < 0x9FL) {
        il = il - 0x41L;
    } else if (il >= 0x9FL && il < 0xFDL) {
        il -= 0x9F;
        ih++;
    }
    return ((ih + 1L) << 8) + il + 0x2021L;
}

/* Expands the cells cached since the last frame into their textures, and reloads the textures and palettes. */
static void flnecReloadTexture(void)
{
    PLContext context;
    unsigned int th;
    int t;
    int lp0;
    unsigned int reload_th[2 + NF_PAL_MAX];

    if (np->update_ptr != np->update_next) {
        for (t = np->update_ptr / NF_TEX_CELLS; t <= np->update_next / NF_TEX_CELLS; t++) {
            th = np->tex_hd[t];
            flLockTexture(0, th, &context, 2);
            while (1) {
                if (np->update_ptr / NF_TEX_CELLS != t || np->update_ptr >= NF_CELL_MAX ||
                    np->update_ptr == np->update_next) {
                    break;
                }
                flnecExpandFont(np->font_adrs + np->update[np->update_ptr] * NF_CHAR_BYTES,
                                (unsigned char *)context.ptr +
                                    (np->update_ptr % 11 * NF_CELL_SIZE + 2 + 2 * 256 +
                                     np->update_ptr % NF_TEX_CELLS / 11 * NF_CELL_SIZE * 256) / 2);
                np->update_ptr++;
            }
            flUnlockTexture(th);
        }
    }
    t = 0;
    for (lp0 = 0; lp0 < 2; lp0++) {
        reload_th[t] = np->tex_hd[t];
        t++;
    }
    for (lp0 = 0; lp0 < NF_PAL_MAX; lp0++) {
        reload_th[t++] = np->pal_hd[lp0] << 16;
    }
    flReloadTexture(t, reload_th);
}

static void flnecExpandFont(unsigned char *src, unsigned char *dst)
{
    int i;
    int j;
    unsigned char c;

    for (i = 0; i < 20; i++) {
        for (j = 0; j < 5; j++) {
            c = *src++;
            *dst++ = ((c >> 6) & 3) | (((c >> 4) & 3) << 4);
            *dst++ = ((c >> 2) & 3) | ((c & 3) << 4);
        }
        *dst++ = 0;
        dst += 117;
    }
    for (i = 20; i < 22; i++) {
        for (j = 0; j < 11; j++) {
            *dst++ = 0;
        }
        dst += 117;
    }
}

/* Caches the glyphs of every string on the stacks; returns 1 if the cache filled before they were all in. */
static int flnecCheckString(void)
{
    NF_DATA *nfd;
    int i;
    int j;
    unsigned char *str;
    unsigned int code;

    for (j = 0; j < NF_STACK_MAX; j++) {
        nfd = np->stack_ptr[j];
        for (i = 0; i < np->stack_num[j]; i++, nfd++) {
            str = (unsigned char *)nfd->str;
            while (1) {
                code = *str++;
                if (code == 0) {
                    break;
                }
                if (code == '\n') {
                    continue;
                }
                if (SJIS_LEAD(code)) {
                    if (*str == 0) {
                        break;
                    }
                    code <<= 8;
                    code |= *str++;
                } else {
                    code = flfntHan2Zen(code);
                }
                if (code == 0x8140) {
                    continue;
                }
                code = flfntJisIndex(flfntSjis2Jis(code));
                if ((int)code >= 0 && (int)code < NF_CHAR_MAX) {
                    flfntCacheEntry(code);
                    if (np->update_next >= NF_CELL_MAX) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* Sets the font's view: a 45-degree projection over the 640x448 screen, from z 10 towards the origin. Inlined in
   FontDrawAll_sub. */
#pragma auto_inline on
void FontViewSet(void)
{
    Vec3 pos;
    Vec3 tar;
    Vec3 up;
    MTX mat;
    FLViewport viewport;

    pos.x = pos.y = 0.0f;
    pos.z = 10.0f;
    tar.x = tar.y = tar.z = up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    viewport.x = viewport.y = 0;
    viewport.width = 640;
    viewport.height = 448;
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    flmatrMakeProjection(32, 1500.0f, 1.0f, 3.1415927f / 4.0f, 640.0f / 480.0f);
    flSetRenderState(FLRENDER_VIEWPORT, (unsigned int)&viewport);
    flmatMakeLookAt(&mat, &pos, &tar, &up);
    flSetRenderState(FLRENDER_VIEW, (unsigned int)&mat);
}
#pragma auto_inline reset

/* Draws stack no's strings in a packet of their own, with the font's view. */
void FontDrawAll_sub(int no)
{
    NF_DATA *nfd;
    int i;

    FontViewSet();
    flfntDrawStart();
    nfd = np->stack_ptr[no];
    for (i = 0; i < np->stack_num[no]; i++, nfd++) {
        flfntFontPuts((unsigned char *)nfd->str, nfd);
    }
    flfntDrawTerm();
}
