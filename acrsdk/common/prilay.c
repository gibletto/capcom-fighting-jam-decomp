/* The foundation library's portable layer: a context's pixels read and written, memory copies and fills, and the
   allocator hooks. */
/* Portions adapted from third-party AGPL-3.0 code; see NOTICE.md. */
#include "prilay.h"
#pragma inline_depth(4)

void *(*plmalloc)(int);
void (*plfree)(void *);

/* the address of lpcontext's pixel at x, y: 0 when that is outside it */
static inline void *plCalcAddress(int x, int y, PLContext *lpcontext)
{
    if (x < 0 || y < 0 || x >= lpcontext->width || y >= lpcontext->height) {
        return 0;
    }
    if (lpcontext->bitdepth == 0) {
        if (lpcontext->desc & PL_DESC_NIBBLE_BYTE) {
            return (unsigned char *)lpcontext->ptr + lpcontext->pitch * y + x;
        }
        return (unsigned char *)lpcontext->ptr + lpcontext->pitch * y + x / 2;
    }
    return (unsigned char *)lpcontext->ptr + lpcontext->pitch * y + x * lpcontext->bitdepth;
}

/* v, a channel from 0 to 255, scaled to 0 to m */
static inline int plScaleChannel(int v, int m)
{
    return v * m / 255;
}

/* fills size bytes with pat */
void plMemset(void *dst, unsigned int pat, int size)
{
    int i;
    char *now = dst;

    for (i = 0; i < size; i++) {
        *now++ = pat;
    }
}

/* copies size bytes, from the top down when dst overlaps the source from above */
void plMemmove(void *dst, void *src, int size)
{
    int i;
    char *now[2];

    now[0] = dst;
    now[1] = src;
    if (src < dst && now[1] + size > now[0]) {
        now[0] += size - 1;
        now[1] += size - 1;
        for (i = 0; i < size; i++) {
            *now[0]-- = *now[1]--;
        }
    } else {
        for (i = 0; i < size; i++) {
            *now[0]++ = *now[1]++;
        }
    }
}

int plDrawPixel(PLContext *dst, PLPixel *ptr)
{
    unsigned char *lp;
    int r;
    unsigned int color;

    lp = plCalcAddress(ptr->x, ptr->y, dst);
    if (lp == 0) {
        return 0;
    }
    if (dst->desc & PL_DESC_INDEXED) {
        switch (dst->bitdepth) {
        case 4:
            *(unsigned int *)lp = ptr->c;
            break;
        case 2:
            *(unsigned short *)lp = ptr->c;
            break;
        case 1:
            *lp = ptr->c;
            break;
        case 0:
            if (dst->desc & PL_DESC_NIBBLE_BYTE) {
                *lp = ptr->c;
                break;
            }
            r = *lp;
            color = ptr->c;
            if ((ptr->x & 1) ^ (dst->desc & PL_DESC_NIBBLE_LOW ? 1 : 0)) {
                r &= 0xF0;
                color &= 0xF;
            } else {
                color = (color & 0xF) << 4;
                r &= 0xF;
            }
            *lp = r | color;
            break;
        }
    } else {
        color = ptr->c;
        color = (plScaleChannel((color >> 16) & 0xFF, dst->pixelformat.rm) << dst->pixelformat.rs)
              | (plScaleChannel((color >> 8) & 0xFF, dst->pixelformat.gm) << dst->pixelformat.gs)
              | (plScaleChannel(color & 0xFF, dst->pixelformat.bm) << dst->pixelformat.bs)
              | (plScaleChannel((color >> 24) & 0xFF, dst->pixelformat.am) << dst->pixelformat.as);
        switch (dst->bitdepth) {
        case 2:
            *(unsigned short *)lp = color;
            break;
        case 3:
            lp[0] = color;
            lp[1] = color >> 8;
            lp[2] = color >> 16;
            break;
        case 4:
            *(unsigned int *)lp = color;
            break;
        }
    }
    return 1;
}

/* draws color at x, y */
static inline int plDrawPixel_3(PLContext *dst, int x, int y, unsigned int color)
{
    PLPixel pixel;

    pixel.x = x;
    pixel.y = y;
    pixel.c = color;
    return plDrawPixel(dst, &pixel);
}

unsigned int plGetColor(int x, int y, PLContext *lpcontext)
{
    unsigned char *lp;
    unsigned int color;
    int r;
    int g;
    int b;
    int a;

    lp = plCalcAddress(x, y, lpcontext);
    if (lp == 0) {
        return 0;
    }
    if (lpcontext->desc & PL_DESC_INDEXED) {
        switch (lpcontext->bitdepth) {
        case 0:
            if (lpcontext->desc & PL_DESC_NIBBLE_BYTE) {
                color = *lp;
                break;
            }
            color = *lp;
            if ((x & 1) ^ (lpcontext->desc & PL_DESC_NIBBLE_LOW ? 1 : 0)) {
                color &= 0xF;
            } else {
                color = (color >> 4) & 0xF;
            }
            break;
        case 1:
            color = *lp;
            break;
        case 2:
            color = *(unsigned short *)lp;
            break;
        case 4:
            color = *(unsigned int *)lp;
            break;
        }
        return color;
    }
    switch (lpcontext->bitdepth) {
    case 2:
        color = *(unsigned short *)lp;
        break;
    case 3:
        color = lp[0] | (lp[2] << 16 | lp[1] << 8);
        break;
    case 4:
        color = *(unsigned int *)lp;
        break;
    }
    if (lpcontext->pixelformat.al) {
        a = ((color >> lpcontext->pixelformat.as) & lpcontext->pixelformat.am) * 255 / lpcontext->pixelformat.am;
    } else {
        a = 255;
    }
    if (lpcontext->pixelformat.rl) {
        r = ((color >> lpcontext->pixelformat.rs) & lpcontext->pixelformat.rm) * 255 / lpcontext->pixelformat.rm;
    } else {
        r = 0;
    }
    if (lpcontext->pixelformat.gl) {
        g = ((color >> lpcontext->pixelformat.gs) & lpcontext->pixelformat.gm) * 255 / lpcontext->pixelformat.gm;
    } else {
        g = 0;
    }
    if (lpcontext->pixelformat.bl) {
        b = ((color >> lpcontext->pixelformat.bs) & lpcontext->pixelformat.bm) * 255 / lpcontext->pixelformat.bm;
    } else {
        b = 0;
    }
    return a << 24 | r << 16 | g << 8 | b;
}

/* dst's pixels from src's, each converted to dst's layout */
int plConvertContext(PLContext *dst, PLContext *src)
{
    int x;
    int y;
    unsigned int color;

    for (y = 0; y < dst->height; y++) {
        for (x = 0; x < dst->width; x++) {
            color = plGetColor(x, y, src);
            plDrawPixel_3(dst, x, y, color);
        }
    }
    return 1;
}
