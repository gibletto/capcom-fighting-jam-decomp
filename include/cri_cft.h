/* CRI CFT: the colour conversions between Sofdec's decoded pictures and the frame formats SFX gives out. This
   build's plane conversions are empty: only the macroblock ones and the tables do anything. */
#ifndef CRI_CFT_H
#define CRI_CFT_H

#include "cri_xpt.h"

/* a picture in YCC 4:2:0 planes */
typedef struct {
    Uint8 *y;
    Uint8 *cb;
    Uint8 *cr;
    Sint32 y_pitch;
    Sint32 cb_pitch;
    Sint32 cr_pitch;
    void *opt; /* cleared for the Z conversions */
    Sint32 unused;
} CFT_YCC420PLN;

/* a picture in YCC 4:2:0 macroblocks, which go down each column: a macroblock is 256 bytes of Y, 64 of Cb and
   64 of Cr */
typedef struct {
    Uint8 *ptr;
    Sint32 width;
    Sint32 height;
    Sint32 unused;
} CFT_YCC420MB;

/* a picture in ARGB8888 macroblocks of 16 by 16 pixels */
typedef struct {
    Uint8 *ptr;
    Sint32 width;
    Sint32 height;
    Sint32 pitch; /* a macroblock row's bytes */
    Sint32 unused[4];
} CFT_ARGB8888MB;

/* the pixels a conversion writes */
typedef struct {
    Uint8 *buf;
    Sint32 width;
    Sint32 height;
    Sint32 pitch;
    Sint32 unused1[2];
    Sint32 nrow; /* the buffer's rows */
    Sint32 unused2;
} CFT_PIX;

typedef enum {
    CFT_ZBIT_NONE,
    CFT_ZBIT_16,
    CFT_ZBIT_24,
    CFT_ZBIT_32
} CFT_ZBIT;

/* the Z buffer a conversion writes */
typedef struct {
    CFT_ZBIT zbit;
    void *buf;
    Sint32 pitch;
    Sint32 nrow;
    Sint32 width;
    Sint32 height;
    Sint32 unused[2];
} CFT_ZBUF;

/* what a sample adds to a pixel, in 1/64ths */
typedef struct {
    Sint16 r;
    Sint16 g;
    Sint16 b;
    Sint16 a;
} CFT_COL;

/* a conversion table: what each Y, Cb and Cr adds */
typedef struct {
    CFT_COL y[256];
    CFT_COL cb[256];
    CFT_COL cr[256];
} CFT_YCCTBL;

/* the library's work */
typedef struct {
    Sint32 maxalpha; /* the alpha of an opaque pixel */
} CFT_LIBWORK;

extern CFT_LIBWORK cftlibwork;
extern const Char8 cft_ver_str[];

void CFT_Init(void);
void CFT_Finish(void);
CFT_LIBWORK *CFT_GetLibWorkPtr(void);
void CFT_SetMaxAlpha(Sint32 alpha);
Sint32 CFT_GetMaxAlpha(void);
void CFT_InitYcc420plnToArgb8888(void);
void CFT_Ycc420plnToArgb8888(CFT_YCC420PLN *src, CFT_PIX *dst);
void CFT_Ycc420plnToArgb8888UserTable(CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl);
void CFT_Ycc420rgbToArgb8888(void);
void CFT_Ycc420plnToYcc422pix2(CFT_YCC420PLN *src, CFT_PIX *dst);
void CFT_Ycc420plnToYcc422pix2UserTable(CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl);
void CFT_Ycc420plnToY84C44(CFT_YCC420PLN *src, Uint8 *ybuf, Uint8 *cbuf, Sint32 pitch, Sint32 nrow);
void CFT_InitYcc420mbToArgb8888(void);
void CFT_Ycc420mbToYcc422pix2(void);
void CFT_Argb420ToArgb8(Uint8 *src, Uint8 *buf, Sint32 pitch, Sint32 nrow);
void CFT_Ycc420plnToA3V(void);
void CFT_Ycc420plnToA256V(CFT_YCC420PLN *src, CFT_PIX *dst);
void CFT_Ycc420plnToA256UserTable(CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl);
void CFT_Ycc420plnToZ16(CFT_YCC420PLN *src, CFT_ZBUF *dst, void *tbl);
void CFT_Ycc420plnToZ32(CFT_YCC420PLN *src, CFT_ZBUF *dst, void *tbl);
void CFT_Ycc420mbToZ32(void);
void CFT_Argb8888mbToZ32(CFT_ARGB8888MB *src, CFT_ZBUF *dst, Uint32 *tbl);

void CFT_Ycc420mbToArgb8888mb(CFT_YCC420MB *src, CFT_PIX *dst);
void CFT_Ycc420mbToArgb8888mbUserTable(CFT_YCC420MB *src, CFT_PIX *dst, void *tbl);
void CFT_Ycc420mbToArgb8888(CFT_YCC420MB *src, CFT_PIX *dst);
void CFT_Ycc420mbToArgb8888UserTable(CFT_YCC420MB *src, CFT_PIX *dst, void *tbl);

void CFT_MakeArgb8888AlpLumiTbl(Sint32 rev, Sint32 lumi1, Sint32 lumi2, void *tbl);
void CFT_MakeArgb8888Alp3Tbl(void *tbl);
void CFT_MakeYcc422ColAdjTbl(void *tbl);
void CFT_MakeArgb8888ColAdjTbl(void *tbl);
void CFT_Argb8888mbToA256V(CFT_ARGB8888MB *src, CFT_PIX *dst);
void CFT_Ycc420mbToA256UserTable(CFT_YCC420MB *src, CFT_PIX *dst, void *tbl);
void CFT_Ycc420mbToA256mbUserTable(CFT_YCC420MB *src, CFT_PIX *dst, void *tbl);

#endif
