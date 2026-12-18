/* The foundation library's reader of TIM2 image files: where a picture's pixels and palette are, and their layout. */
#include "pltim2.h"
#include "prilay.h"
#pragma inline_depth(4)

/* a TIM2 file's header */
typedef struct {
    unsigned char FileId[4];     /* "TIM2" */
    unsigned char FormatVersion;
    unsigned char FormatId;      /* 0: its parts are aligned to 16 bytes, else to 128 */
    unsigned short Pictures;
    unsigned char Reserved[8];
} TIM2_FILEHEADER;

/* a picture's header: its mipmaps' header follows if it has more than one, then its pixels, then its palette */
typedef struct {
    unsigned int TotalSize;        /* 0x00 */
    unsigned int ClutSize;         /* 0x04 */
    unsigned int ImageSize;        /* 0x08 */
    unsigned short HeaderSize;     /* 0x0C */
    unsigned short ClutColors;     /* 0x0E */
    unsigned char PictFormat;      /* 0x10 */
    unsigned char MipMapTextures;  /* 0x11 */
    unsigned char ClutType;        /* 0x12: TIM2_* */
    unsigned char ImageType;       /* 0x13: TIM2_* */
    unsigned short ImageWidth;     /* 0x14 */
    unsigned short ImageHeight;    /* 0x16 */
    unsigned int GsTex0[2];        /* 0x18 */
    unsigned int GsTex1[2];        /* 0x20 */
    unsigned int GsTexaFbaPabe;    /* 0x28 */
    unsigned int GsTexClut;        /* 0x2C */
} TIM2_PICTUREHEADER;

/* the mipmaps' header, after the picture's own when it has more than one mipmap */
typedef struct {
    unsigned long GsMiptbp1;
    unsigned long GsMiptbp2;
    unsigned int MMImageSize[0];  /* each mipmap's pixels' size */
} TIM2_MIPMAPHEADER;

/* pixels' and palette colors' types */
#define TIM2_RGB16 1
#define TIM2_RGB24 2
#define TIM2_RGB32 3
#define TIM2_IDTEX4 4
#define TIM2_IDTEX8 5

#define TIM2_MIPMAP_MAX 7  /* a picture's mipmaps */

/* size rounded up to the alignment of a file of FormatId */
static inline int AlignTim2(int size, unsigned int FormatId)
{
    unsigned int align = FormatId == 0 ? 16 : 128;

    if (size % align) {
        size += align - (size - size / align * align) % align;
    }
    return size;
}

/* the first picture's header: it follows the file's header */
static inline TIM2_PICTUREHEADER *GetTim2PictureHead(void *lpbas)
{
    TIM2_FILEHEADER *lpTim2FileHead = lpbas;
    unsigned char *lpData = lpbas;

    lpData += AlignTim2(sizeof(TIM2_FILEHEADER), lpTim2FileHead->FormatId);
    return (TIM2_PICTUREHEADER *)lpData;
}

static int CheckTIM2FileHeader(TIM2_FILEHEADER *lpTim2FileHead);
static unsigned char *GetTim2PictureData(TIM2_FILEHEADER *lpFile, int Picture, int Mipmap);
static unsigned char *GetTim2ClutData(TIM2_FILEHEADER *lpFile, int Picture);

/* the first picture's mipmaps besides its full-size one: 0 when lpbas is not a TIM2 file this reads */
int plTIM2GetMipmapTextureNum(void *lpbas)
{
    TIM2_PICTUREHEADER *lpTim2PictureHead;

    if (CheckTIM2FileHeader(lpbas) == 0) {
        return 0;
    }
    lpTim2PictureHead = GetTim2PictureHead(lpbas);
    return (unsigned char)(lpTim2PictureHead->MipMapTextures - 1);
}

/* dst[n]: the first picture's nth mipmap's size and pixel layout. 0 when lpbas is not a TIM2 file this reads */
int plTIM2SetContextFromImage(PLContext *dst, void *lpbas)
{
    TIM2_PICTUREHEADER *lpTim2PictureHead;
    int lp0;
    int dw;
    int dh;

    if (CheckTIM2FileHeader(lpbas) == 0) {
        return 0;
    }
    lpTim2PictureHead = GetTim2PictureHead(lpbas);
    if (lpTim2PictureHead->MipMapTextures > TIM2_MIPMAP_MAX) {
        return 0;
    }
    dw = lpTim2PictureHead->ImageWidth;
    dh = lpTim2PictureHead->ImageHeight;
    for (lp0 = 0; lp0 < lpTim2PictureHead->MipMapTextures; lp0++) {
        dst->desc = 0;
        dst->width = dw;
        dst->height = dh;
        switch (lpTim2PictureHead->ImageType) {
        case TIM2_IDTEX4:
            dst->desc |= PL_DESC_NIBBLE_LOW | PL_DESC_INDEXED;
            dst->bitdepth = 0;
            dst->pitch = dst->width >> 1;
            dst->pixelformat.rs = 0;
            dst->pixelformat.rl = 0;
            dst->pixelformat.rm = 0;
            dst->pixelformat.gs = 0;
            dst->pixelformat.gl = 0;
            dst->pixelformat.gm = 0;
            dst->pixelformat.bs = 0;
            dst->pixelformat.bl = 0;
            dst->pixelformat.bm = 0;
            dst->pixelformat.as = 0;
            dst->pixelformat.al = 0;
            dst->pixelformat.am = 0;
            break;
        case TIM2_IDTEX8:
            dst->desc |= PL_DESC_INDEXED;
            dst->bitdepth = 1;
            dst->pitch = dst->bitdepth * dst->width;
            dst->pixelformat.rs = 0;
            dst->pixelformat.rl = 0;
            dst->pixelformat.rm = 0;
            dst->pixelformat.gs = 0;
            dst->pixelformat.gl = 0;
            dst->pixelformat.gm = 0;
            dst->pixelformat.bs = 0;
            dst->pixelformat.bl = 0;
            dst->pixelformat.bm = 0;
            dst->pixelformat.as = 0;
            dst->pixelformat.al = 0;
            dst->pixelformat.am = 0;
            break;
        case TIM2_RGB16:
            dst->bitdepth = 2;
            dst->pitch = dst->bitdepth * dst->width;
            SetPixelFormat(&dst->pixelformat, 5, 10, 31, 5, 5, 31, 5, 0, 31, 1, 15, 1);
            dst->pixelformat.rs = 0;
            dst->pixelformat.bs = 10;
            break;
        case TIM2_RGB24:
            dst->bitdepth = 3;
            dst->pitch = dst->bitdepth * dst->width;
            SetPixelFormat(&dst->pixelformat, 8, 16, 255, 8, 8, 255, 8, 0, 255, 0, 0, 0);
            dst->pixelformat.rs = 0;
            dst->pixelformat.bs = 16;
            break;
        case TIM2_RGB32:
            dst->bitdepth = 4;
            dst->pitch = dst->bitdepth * dst->width;
            SetPixelFormat(&dst->pixelformat, 8, 16, 255, 8, 8, 255, 8, 0, 255, 8, 24, 255);
            dst->pixelformat.rs = 0;
            dst->pixelformat.bs = 16;
            break;
        }
        dst++;
        dw >>= 1;
        dh >>= 1;
    }
    return 1;
}

/* dst: the first picture's palette's size and color layout. 0 when it has no palette this reads */
int plTIM2SetPaletteContextFromImage(PLContext *dst, void *lpbas)
{
    TIM2_PICTUREHEADER *lpTim2PictureHead;

    if (CheckTIM2FileHeader(lpbas) == 0) {
        return 0;
    }
    lpTim2PictureHead = GetTim2PictureHead(lpbas);
    if (lpTim2PictureHead->MipMapTextures > TIM2_MIPMAP_MAX) {
        return 0;
    }
    dst->desc = 0;
    switch (lpTim2PictureHead->ClutType) {
    case TIM2_RGB16:
        dst->bitdepth = 2;
        SetPixelFormat(&dst->pixelformat, 5, 10, 31, 5, 5, 31, 5, 0, 31, 1, 15, 1);
        dst->pixelformat.rs = 0;
        dst->pixelformat.bs = 10;
        break;
    case TIM2_RGB24:
        dst->bitdepth = 3;
        SetPixelFormat(&dst->pixelformat, 8, 16, 255, 8, 8, 255, 8, 0, 255, 0, 0, 0);
        dst->pixelformat.rs = 0;
        dst->pixelformat.bs = 16;
        break;
    case TIM2_RGB32:
        dst->bitdepth = 4;
        SetPixelFormat(&dst->pixelformat, 8, 16, 255, 8, 8, 255, 8, 0, 255, 8, 24, 255);
        dst->pixelformat.rs = 0;
        dst->pixelformat.bs = 16;
        break;
    default:
        return 0;
    }
    switch (lpTim2PictureHead->ImageType) {
    case TIM2_IDTEX4:
        if (lpTim2PictureHead->ClutColors != 16) {
            return 0;
        }
        dst->width = 16;
        dst->height = 1;
        break;
    case TIM2_IDTEX8:
        if (lpTim2PictureHead->ClutColors != 256) {
            return 0;
        }
        dst->width = 256;
        dst->height = 1;
        break;
    default:
        return 0;
    }
    dst->pitch = dst->bitdepth * dst->width;
    return 1;
}

/* the first picture's Mipmap'th mipmap's pixels */
unsigned char *plTIM2GetPixelAddressFromImage(void *lpbas, int Mipmap)
{
    unsigned char *lpData;

    lpData = GetTim2PictureData(lpbas, 0, Mipmap);
    return lpData;
}

/* the first picture's palette: 0 when it has none */
unsigned char *plTIM2GetPaletteAddressFromImage(void *lpbas)
{
    unsigned char *lpData;

    lpData = GetTim2ClutData(lpbas, 0);
    return lpData;
}

/* 1 when lpTim2FileHead is a TIM2 file's header of a version this reads, with one picture */
static int CheckTIM2FileHeader(TIM2_FILEHEADER *lpTim2FileHead)
{
    unsigned char FormatId;

    if (lpTim2FileHead->FileId[0] != 'T' || lpTim2FileHead->FileId[1] != 'I' || lpTim2FileHead->FileId[2] != 'M'
        || lpTim2FileHead->FileId[3] != '2') {
        return 0;
    }
    FormatId = lpTim2FileHead->FormatId;
    if (lpTim2FileHead->FormatVersion != 3 && (lpTim2FileHead->FormatVersion != 4 || FormatId > 1U)) {
        return 0;
    }
    if (lpTim2FileHead->Pictures != 1) {
        return 0;
    }
    return 1;
}

/* the first picture's Mipmap'th mipmap's pixels: Picture is not read */
static unsigned char *GetTim2PictureData(TIM2_FILEHEADER *lpFile, int Picture, int Mipmap)
{
    int header_size;
    int mipmap_header_size;
    int lp0;
    int image_size;
    TIM2_PICTUREHEADER *lpTim2PictureHead;
    unsigned char *lpImage;
    unsigned int *lpTim2MipmapSubHead[TIM2_MIPMAP_MAX];
    unsigned int pixel_size;

    lpTim2PictureHead = GetTim2PictureHead(lpFile);
    header_size = sizeof(TIM2_PICTUREHEADER);
    if (lpTim2PictureHead->MipMapTextures > 1) {
        for (lp0 = 0; lp0 < lpTim2PictureHead->MipMapTextures - 1; lp0++) {
            lpTim2MipmapSubHead[lp0] =
                &((TIM2_MIPMAPHEADER *)(lpTim2PictureHead + 1))->MMImageSize[(unsigned int)lp0];
        }
        if (lpTim2PictureHead->MipMapTextures < 5) {
            mipmap_header_size = 32;
        } else {
            mipmap_header_size = 48;
        }
        header_size += mipmap_header_size;
    }
    header_size = AlignTim2(header_size, lpFile->FormatId);
    lpImage = (unsigned char *)lpTim2PictureHead + header_size;
    if (lpTim2PictureHead->MipMapTextures > 1) {
        image_size = 0;
        for (lp0 = 0; lp0 < Mipmap; lp0++) {
            pixel_size = *lpTim2MipmapSubHead[lp0];
            pixel_size = AlignTim2(pixel_size, lpFile->FormatId);
            image_size += pixel_size;
        }
        return lpImage + image_size;
    }
    return lpImage;
}

/* the first picture's palette, 0 when it has none: Picture is not read */
static unsigned char *GetTim2ClutData(TIM2_FILEHEADER *lpFile, int Picture)
{
    int header_size;
    int mipmap_header_size;
    TIM2_PICTUREHEADER *lpTim2PictureHead;
    unsigned char *lpData;
    unsigned char *lpClut;

    lpTim2PictureHead = GetTim2PictureHead(lpFile);
    header_size = sizeof(TIM2_PICTUREHEADER);
    if (lpTim2PictureHead->MipMapTextures > 1) {
        if (lpTim2PictureHead->MipMapTextures < 5) {
            mipmap_header_size = 32;
        } else {
            mipmap_header_size = 48;
        }
        header_size += mipmap_header_size;
    }
    header_size = AlignTim2(header_size, lpFile->FormatId);
    lpData = (unsigned char *)lpTim2PictureHead + header_size;
    if (lpTim2PictureHead->ClutSize) {
        lpClut = lpData + lpTim2PictureHead->ImageSize;
    } else {
        return 0;
    }
    return lpClut;
}
