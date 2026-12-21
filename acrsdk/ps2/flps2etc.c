/* The foundation library's odds and ends: system memory, the frame memory, CD files, IOP modules and TIM2 textures. */
#include "cri_adxm.h"
#include "fbms.h"
#include "flps2d3d.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2vram.h"
#include "foundaps2.h"
#include "memfound.h"
#include "pltim2.h"
#include "sifdev.h"
#include "stdio.h"
#include "string.h"

/* each of the two temporary buffers' size */
#define SYSTEM_TMP_BUFF_SIZE 0x80000

/* Loads an IOP module, retrying forever when type is 0, else up to type times. */
void flPS2IopModuleLoad(char *fname, int args, char *argp, int type)
{
    int lp0;

    if (type == 0) {
        while (sceSifLoadModule(fname, args, argp) < 0) {
        }
        return;
    }
    for (lp0 = 0; lp0 < type; lp0++) {
        if (sceSifLoadModule(fname, args, argp) > 0) {
            return;
        }
    }
    printf("Can't load module %s", fname);
}

/* Reads len bytes of a CD file into buf: 0 when it can't be opened. */
int flFileRead(char *filename, void *buf, int len)
{
    int fd;
    char temp[2048];
    char *p;

    strcpy(temp, "cdrom0:");
    p = &temp[strlen(temp)];
    strcat(temp, filename);
    strupr(p);
    strcat(temp, ";1");
    ADXM_Lock();
    fd = sceOpen(temp, SCE_RDONLY);
    if (fd < 0) {
        ADXM_Unlock();
        return 0;
    }
    sceRead(fd, buf, len);
    sceClose(fd);
    ADXM_Unlock();
    return 1;
}

/* Writes len bytes from buf to a new CD file: 0 when it can't be opened. */
int flFileWrite(char *filename, void *buf, int len)
{
    int fd;
    char temp[2048];
    char *p;

    strcpy(temp, "cdrom0:");
    p = &temp[strlen(temp)];
    strcat(temp, filename);
    strupr(p);
    strcat(temp, ";1");
    ADXM_Lock();
    if ((fd = sceOpen(temp, SCE_WRONLY | SCE_CREAT | SCE_TRUNC)) < 0) {
        ADXM_Unlock();
        return 0;
    }
    sceWrite(fd, buf, len);
    sceClose(fd);
    ADXM_Unlock();
    return 1;
}

/* Adds len bytes from buf to the end of a CD file: 0 when it can't be opened. */
int flFileAppend(char *filename, void *buf, int len)
{
    int fd;
    char temp[2048];
    char *p;

    strcpy(temp, "cdrom0:");
    p = &temp[strlen(temp)];
    strcat(temp, filename);
    strupr(p);
    strcat(temp, ";1");
    ADXM_Lock();
    if ((fd = sceOpen(temp, SCE_WRONLY)) < 0) {
        ADXM_Unlock();
        return 0;
    }
    sceLseek(fd, 0, SCE_SEEK_END);
    sceWrite(fd, buf, len);
    sceClose(fd);
    ADXM_Unlock();
    return 1;
}

/* A CD file's size: 0 when it can't be opened. */
int flFileSize(char *filename)
{
    int fd;
    int size;
    char temp[2048];
    char *p;

    strcpy(temp, "cdrom0:");
    p = &temp[strlen(temp)];
    strcat(temp, filename);
    strupr(p);
    strcat(temp, ";1");
    ADXM_Lock();
    if ((fd = sceOpen(temp, SCE_RDONLY)) < 0) {
        ADXM_Unlock();
        return 0;
    }
    size = sceLseek(fd, 0, SCE_SEEK_END);
    sceClose(fd);
    ADXM_Unlock();
    return size;
}

/* fills size bytes with pat */
void flMemset(void *dst, unsigned int pat, int size)
{
    int i;
    unsigned char *now = dst;

#ifdef HOST_PORT /* a host's: the library's, not a byte at a time */
    if (size > 0) {
        memset(dst, (unsigned char)pat, size);
    }
    return;
#endif
    for (i = 0; i < size; i++) {
        *now++ = pat;
    }
}

#pragma auto_inline on
/* copies size bytes (inlined into flCreateTextureFromTim2_mem) */
void flMemcpy(void *dst, void *src, int size)
{
    int i;
    char *now[2];

#ifdef HOST_PORT /* a host's: the library's, not a byte at a time, where the two don't overlap (the bytes' order
                    decides what an overlap gives) */
    if (size > 0 && ((char *)dst + size <= (char *)src || (char *)src + size <= (char *)dst)) {
        memcpy(dst, src, size);
        return;
    }
#endif
    now[0] = dst;
    now[1] = src;
    for (i = 0; i < size; i++) {
        *now[0]++ = *now[1]++;
    }
}
#pragma auto_inline reset

/* size bytes from the bottom of the frame memory */
void *flAllocMemory(int size)
{
    return fmsAllocMemory(&flFMS, size, 0);
}

/* marks the frame memory's bottom, to be released back to with flReleaseFrame */
int flGetFrame(FMS_FRAME *frame)
{
    return fmsGetFrame(&flFMS, 0, frame);
}

void flReleaseFrame(FMS_FRAME *frame)
{
    fmsReleaseFrame(&flFMS, frame);
}

/* size bytes from the top of the frame memory */
void *flAllocMemoryS(int size)
{
    return fmsAllocMemory(&flFMS, size, 1);
}

#pragma auto_inline on
/* inlined into flPS2SystemTmpBuffInit and flCreateTextureFromTim2_mem */
unsigned int flPS2GetSystemMemoryHandle(int len)
{
    unsigned int handle;

    handle = mflRegisterS(len);
    if (handle == 0) {
        flCompact();
        handle = mflRegister(len);
    }
    return handle;
}
#pragma auto_inline reset

void flPS2ReleaseSystemMemory(unsigned int handle)
{
    mflRelease(handle);
}

#pragma auto_inline on
/* inlined into flPS2SystemTmpBuffFlush and flCreateTextureFromTim2_mem */
void *flPS2GetSystemBuffAdrs(unsigned int handle)
{
    return mflRetrieve(handle);
}
#pragma auto_inline reset

#pragma auto_inline on
/* inlined into flPS2GetSystemMemoryHandle */
void flCompact(void)
{
    flPS2DmaTerminate();
    mflCompact();
    flPS2ClayRetouchMaterialTag();
}
#pragma auto_inline reset

/* Takes the two temporary buffers from the system memory and starts on the current one. */
void flPS2SystemTmpBuffInit(void)
{
    int lp0;

    for (lp0 = 0; lp0 < 2; lp0++) {
        flPs2State.SystemTmpBuffHandle[lp0] = flPS2GetSystemMemoryHandle(SYSTEM_TMP_BUFF_SIZE);
    }
    flPS2SystemTmpBuffFlush();
}

#pragma auto_inline on
/* inlined into flPS2SystemTmpBuffInit */
void flPS2SystemTmpBuffFlush(void)
{
    switch (flPs2State.SystemStatus) {
    case 0:
    case 2:
    case 1:
        flPs2State.SystemTmpBuffStartAdrs =
            (unsigned int)flPS2GetSystemBuffAdrs(flPs2State.SystemTmpBuffHandle[flPs2State.SystemIndex]);
        flPs2State.SystemTmpBuffNow = flPs2State.SystemTmpBuffStartAdrs;
        flPs2State.SystemTmpBuffEndAdrs = flPs2State.SystemTmpBuffStartAdrs + SYSTEM_TMP_BUFF_SIZE;
        break;
    }
}
#pragma auto_inline reset

/* len bytes of the temporary buffer, aligned to align (a power of 2). When the buffer is full it waits for the DMA
   reading it to finish and starts again from the beginning. */
unsigned int flPS2GetSystemTmpBuff(int len, int align)
{
    unsigned int now;
    unsigned int new_now;

    now = flPs2State.SystemTmpBuffNow;
    now = (now + align - 1) & ~(align - 1);
    new_now = now + len;
    if (new_now > flPs2State.SystemTmpBuffEndAdrs) {
        flPS2DmaWait();
        now = flPs2State.SystemTmpBuffStartAdrs;
        new_now = now + len;
    }
    flPs2State.SystemTmpBuffNow = new_now;
    return now;
}

/* Makes a texture, and a palette if it has one, from a TIM2 image in memory: the texture handle, or'd with the
   palette's, or 0 when the image can't be read. */
unsigned int flCreateTextureFromTim2_mem(void *mem, unsigned int flag)
{
    unsigned char *dst;
    unsigned char *src;
    PLContext context[7];
    PLContext pal_context;
    unsigned int th;
    unsigned int ph;
    FLTexture *lpflTexture;
    FLTexture *lpflPalette;
    int mip_num;
    int lp0;
    int dw;
    int dh;
    int tex_size;

    ph = 0;
    th = flPS2GetTextureHandle();
    lpflTexture = &flTexture[FL_TEXTURE_NO(th)];
    mip_num = plTIM2GetMipmapTextureNum(mem);
    if (plTIM2SetContextFromImage(context, mem) == 0) {
        return 0;
    }
    flPS2GetTextureInfoFromContext(context, mip_num + 1, th, flag);
    lpflTexture->mem_handle = flPS2GetSystemMemoryHandle(lpflTexture->size);
    dst = flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    dw = lpflTexture->width;
    dh = lpflTexture->height;
    for (lp0 = 0; lp0 <= mip_num; lp0++) {
        switch (context[lp0].bitdepth) {
        case 0:
            tex_size = dw * dh >> 1;
            src = plTIM2GetPixelAddressFromImage(mem, lp0);
            if (lpflTexture->dma_type == 0) {
                flMemcpy(dst, src, tex_size);
            } else {
                flPS2Conv4_8_32(dw, dh, src, dst, 0);
            }
            break;
        case 1:
            tex_size = dw * dh;
            src = plTIM2GetPixelAddressFromImage(mem, lp0);
            if (lpflTexture->dma_type == 0) {
                flMemcpy(dst, src, tex_size);
            } else {
                flPS2Conv4_8_32(dw, dh, src, dst, 1);
            }
            break;
        case 2:
            tex_size = dw * dh * 2;
            src = plTIM2GetPixelAddressFromImage(mem, lp0);
            flMemcpy(dst, src, tex_size);
            break;
        case 3:
            tex_size = dw * dh * 4;
            src = plTIM2GetPixelAddressFromImage(mem, lp0);
            flMemcpy(dst, src, tex_size);
            break;
        case 4:
            tex_size = dw * dh * 4;
            src = plTIM2GetPixelAddressFromImage(mem, lp0);
            flMemcpy(dst, src, tex_size);
            flPS2ConvertAlpha(dst, dw, dh);
            break;
        }
        dw >>= 1;
        dh >>= 1;
        dst += tex_size;
    }
    flPS2CreateTextureHandle(th, flag);
    if (lpflTexture->format == SCE_GS_PSMT4 || lpflTexture->format == SCE_GS_PSMT8) {
        ph = flPS2GetPaletteHandle();
        lpflPalette = &flPalette[FL_PALETTE_NO(ph)];
        plTIM2SetPaletteContextFromImage(&pal_context, mem);
        flPS2GetPaletteInfoFromContext(&pal_context, ph, flag);
        lpflPalette->mem_handle = flPS2GetSystemMemoryHandle(lpflPalette->size);
        dst = flPS2GetSystemBuffAdrs(lpflPalette->mem_handle);
        src = plTIM2GetPaletteAddressFromImage(mem);
        flMemcpy(dst, src, lpflPalette->size);
        if (pal_context.bitdepth == 4) {
            flPS2ConvertAlpha(dst, lpflPalette->width, lpflPalette->height);
        }
        flPS2CreatePaletteHandle(ph, flag);
    }
    return th | ph;
}

/* Halves the alpha of width x height 32-bit pixels, from the PC's 0 to 255 to the GS's 0 to 128, keeping any
   that aren't 0 above 0. */
void flPS2ConvertAlpha(void *lpPtr, int width, int height)
{
    int x;
    int y;
    unsigned char *ptr = lpPtr;
    unsigned char alpha;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            alpha = ptr[3];
            if (alpha == 0xFF) {
                alpha = 0x80;
            } else if (alpha != 0) {
                alpha >>= 1;
                if (alpha == 0) {
                    alpha = 1;
                }
            }
            ptr[3] = alpha;
            ptr += 4;
        }
    }
}
