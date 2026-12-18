/* CRI CFT: the library's start and its work. The plane conversions here are empty in this build; only the Z of
   an ARGB8888 macroblock picture is made. */
#include "cri_cft.h"
#include "string.h"

CFT_LIBWORK cftlibwork = {0};

const Char8 cft_ver_str[] = "\nCRI CFT/PS2EE Ver.1.33 Build:Sep 18 2003 14:05:02\n\0Append: GCC2096 SCE2810\n";

static const Char8 *volatile cri_verstr_ptr;

void CFT_Init(void)
{
    CFT_LIBWORK *work;

    cri_verstr_ptr = cft_ver_str;
    work = CFT_GetLibWorkPtr();
    memset(work, 0, sizeof(CFT_LIBWORK));
    CFT_SetMaxAlpha(0x80);
}

void CFT_Finish(void)
{
}

CFT_LIBWORK *CFT_GetLibWorkPtr(void)
{
    return &cftlibwork;
}

void CFT_SetMaxAlpha(Sint32 alpha)
{
    CFT_LIBWORK *work;

    work = CFT_GetLibWorkPtr();
    work->maxalpha = alpha;
}

Sint32 CFT_GetMaxAlpha(void)
{
    CFT_LIBWORK *work;

    work = CFT_GetLibWorkPtr();
    return work->maxalpha;
}

void CFT_InitYcc420plnToArgb8888(void)
{
}

void CFT_Ycc420plnToArgb8888(CFT_YCC420PLN *src, CFT_PIX *dst)
{
}

void CFT_Ycc420plnToArgb8888UserTable(CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl)
{
}

void CFT_Ycc420rgbToArgb8888(void)
{
}

void CFT_Ycc420plnToYcc422pix2(CFT_YCC420PLN *src, CFT_PIX *dst)
{
}

void CFT_Ycc420plnToY84C44(CFT_YCC420PLN *src, Uint8 *ybuf, Uint8 *cbuf, Sint32 pitch, Sint32 nrow)
{
}

void CFT_InitYcc420mbToArgb8888(void)
{
}

void CFT_Ycc420mbToYcc422pix2(void)
{
}

void CFT_Argb420ToArgb8(Uint8 *src, Uint8 *buf, Sint32 pitch, Sint32 nrow)
{
}

void CFT_Ycc420plnToA3V(void)
{
}

void CFT_Ycc420plnToA256V(CFT_YCC420PLN *src, CFT_PIX *dst)
{
}

void CFT_Ycc420plnToA256UserTable(CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl)
{
}

void CFT_Ycc420plnToZ16(CFT_YCC420PLN *src, CFT_ZBUF *dst, void *tbl)
{
}

void CFT_Ycc420plnToZ32(CFT_YCC420PLN *src, CFT_ZBUF *dst, void *tbl)
{
}

void CFT_Ycc420mbToZ32(void)
{
}

/* a macroblock's row of sixteen pixels: the Z for each pixel's first byte */
#define CFT_Z32_ROW(dp, sp, tbl) \
    (dp)[0] = (tbl)[(sp)[0]]; \
    (dp)[1] = (tbl)[(sp)[4]]; \
    (dp)[2] = (tbl)[(sp)[8]]; \
    (dp)[3] = (tbl)[(sp)[12]]; \
    (dp)[4] = (tbl)[(sp)[16]]; \
    (dp)[5] = (tbl)[(sp)[20]]; \
    (dp)[6] = (tbl)[(sp)[24]]; \
    (dp)[7] = (tbl)[(sp)[28]]; \
    (dp)[8] = (tbl)[(sp)[32]]; \
    (dp)[9] = (tbl)[(sp)[36]]; \
    (dp)[10] = (tbl)[(sp)[40]]; \
    (dp)[11] = (tbl)[(sp)[44]]; \
    (dp)[12] = (tbl)[(sp)[48]]; \
    (dp)[13] = (tbl)[(sp)[52]]; \
    (dp)[14] = (tbl)[(sp)[56]]; \
    (dp)[15] = (tbl)[(sp)[60]]; \
    (sp) += 64

/* the Z buffer from the picture's lower half. The macroblocks go down each column. */
void CFT_Argb8888mbToZ32(CFT_ARGB8888MB *src, CFT_ZBUF *dst, Uint32 *tbl)
{
    Uint8 *sp;
    Uint32 *dp;
    Uint32 *col;
    Sint32 mbw;
    Sint32 mbh;
    Sint32 x;
    Sint32 y;

    mbw = dst->width / 16;
    mbh = dst->height / 16;
    sp = src->ptr;
    col = dst->buf;
    for (x = 0; x < mbw; x++) {
        dp = col;
        sp += mbh * 0x400;
        for (y = 0; y < mbh; y++) {
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
            CFT_Z32_ROW(dp, sp, tbl);
            dp += dst->pitch;
        }
        col += 16;
    }
}
