/* The foundation library's portable layer: memory copies and fills, and the allocator hooks. */
#ifndef PRILAY_H
#define PRILAY_H

#include "flps2vram.h"

void plMemmove(void *dst, void *src, int size);
void plMemset(void *dst, unsigned int pat, int size);
int plConvertContext(PLContext *dst, PLContext *src);

/* PLContext's desc */
#define PL_DESC_INDEXED 0x4       /* its pixels are palette indices */
#define PL_DESC_NIBBLE_LOW 0x10   /* 4-bit pixels, a byte's even pixel in its low half */
#define PL_DESC_NIBBLE_BYTE 0x40  /* 4-bit pixels, stored one to a byte */

/* a pixel: where it is and its color */
typedef struct {
    short x;
    short y;
    unsigned int c;  /* 0xAARRGGBB, or a palette index */
} PLPixel;

extern void (*plfree)(void *);
extern void *(*plmalloc)(int);

int plDrawPixel(PLContext *dst, PLPixel *ptr);
unsigned int plGetColor(int x, int y, PLContext *lpcontext);

#endif
