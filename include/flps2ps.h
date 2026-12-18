/* The foundation library's screen sprites. */
#ifndef FLPS2PS_H
#define FLPS2PS_H

#include "flps2dma.h"

/* a texel position */
typedef struct {
    short u; /* 0x0 */
    short v; /* 0x2 */
} FLTexCoord;

/* a textured rectangle on screen: its place and size, colour and the texture's corners */
typedef struct {
    short x;       /* 0x00 */
    short y;       /* 0x02 */
    short w;       /* 0x04 */
    short h;       /* 0x06 */
    unsigned int c; /* 0x08 */
    FLTexCoord t1; /* 0x0C */
    FLTexCoord t2; /* 0x10 */
} FLStrip;

/* a corner of a sprite: its place on screen, its depth and w */
typedef struct {
    float x; /* 0x0 */
    float y; /* 0x4 */
    float z; /* 0x8 */
    float w; /* 0xC */
} FLVertex;

/* a texture coordinate, as a fraction of the texture */
typedef struct {
    float s; /* 0x0 */
    float t; /* 0x4 */
} FLTexCoordF;

/* a textured rectangle at a depth: its corners, colour and the texture's corners */
typedef struct {
    FLVertex v1;    /* 0x00 */
    FLVertex v2;    /* 0x10 */
    unsigned int c; /* 0x20 */
    FLTexCoordF t1; /* 0x24 */
    FLTexCoordF t2; /* 0x2C */
} FLSprite;

/* an untextured rectangle at a depth: its corners and colour */
typedef struct {
    FLVertex v1;    /* 0x00 */
    FLVertex v2;    /* 0x10 */
    unsigned int c; /* 0x20 */
} FLFillRect;

/* an untextured line at a depth, shaded from one end's colour to the other's */
typedef struct {
    FLVertex v1;     /* 0x00 */
    FLVertex v2;     /* 0x10 */
    unsigned int c1; /* 0x20 */
    unsigned int c2; /* 0x24 */
} FLLine;

/* an untextured triangle at a depth, shaded between its corners' colours */
typedef struct {
    FLVertex v1;     /* 0x00 */
    FLVertex v2;     /* 0x10 */
    FLVertex v3;     /* 0x20 */
    unsigned int c1; /* 0x30 */
    unsigned int c2; /* 0x34 */
    unsigned int c3; /* 0x38 */
} FLTriangle;

int flps0008(FLStrip *ptr);
int flps0F00(FLSprite *ptr);
int flps0D00(FLFillRect *ptr);
int flPS2DrawTriangle(FLTriangle *ptr);
int flPS2DrawLine(FLLine *ptr);
int flPS2psAddQueue(QWORD *dma_data);

#endif
