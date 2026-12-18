/* The foundation library's movie textures: Sofdec's decoded frames copied into a texture. */
#include "common.h"
#include "cri_adxm.h"
#include "eestruct.h"
#include "flps2asm.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2vram.h"
#include "flsfd.h"
#include "foundaps2.h"
#include "mwsfd.h"
#include "string.h"

/* the start of an image upload: the GS registers saying where the image goes */
typedef struct {
    QWORD dmatag0;
    QWORD giftag0;
    QWORD bitbltbuf;
    QWORD trxreg;
} SFD_IMAGE_HEAD;

/* one 16x16 block of an image upload */
typedef struct {
    QWORD dmatag0;
    QWORD giftag0;
    QWORD trxpos;
    QWORD trxdir;
    QWORD giftag1;
    QWORD dmatag1; /* points at the block's pixels */
} SFD_IMAGE_BLOCK;

/* Sofdec's error callback: stops here. */
static void _Sfd_err(void *obj, char *msg)
{
    HANG();
}

/* Sets Sofdec up for PAL's 50 Hz if pal_flag is set, else NTSC's 59.94 Hz. */
void flSfdCrisofdecInit(int pal_flag)
{
    MwsfdInitPrm iprm;

    memset(&iprm, 0, sizeof(iprm));
    if (pal_flag) {
        iprm.vhz = 50.0f;
    } else {
        iprm.vhz = 59.94f;
    }
    iprm.disp_cycle = 1;
    iprm.disp_latency = 1;
    iprm.dec_svr = MWSFD_DEC_SVR_IDLE;
    ADXM_SetCbErr(_Sfd_err, 0);
    mwPlyInitSfdFx(&iprm);
}

/* Builds at dma_ptr the packet uploading the w by h image at data_ptr to the VRAM at dbp, in 16x16 blocks. */
static void SfdMakeLoadImage(unsigned int dma_ptr, unsigned int data_ptr, short dbp, short w, short h)
{
    SFD_IMAGE_HEAD *img0;
    SFD_IMAGE_BLOCK *img1;
    int i;
    int j;

    img0 = (SFD_IMAGE_HEAD *)dma_ptr;
    img0->dmatag0.UI32[0] = DMA_TAG_CNT | 3;
    img0->dmatag0.UI32[1] = 0;
    img0->dmatag0.UI32[2] = 0;
    img0->dmatag0.UI32[3] = SCE_VIF1_SET_DIRECTHL(3, 0);
    img0->giftag0.UI64[0] = SCE_GIF_SET_TAG(2, 0, 0, 0, 0, 1);
    img0->giftag0.UI64[1] = SCE_GIF_PACKED_AD;
    img0->bitbltbuf.UI64[0] = SCE_GS_SET_BITBLTBUF(0, 0, 0, dbp, w / 64, 0);
    img0->bitbltbuf.UI64[1] = SCE_GS_BITBLTBUF;
    img0->trxreg.UI64[0] = SCE_GS_SET_TRXREG(16, 16);
    img0->trxreg.UI64[1] = SCE_GS_TRXREG;
    img1 = (SFD_IMAGE_BLOCK *)(img0 + 1);
    for (i = 0; i < w / 16; i++) {
        for (j = 0; j < h / 16; j++) {
            img1->dmatag0.UI32[0] = DMA_TAG_CNT | 4;
            img1->dmatag0.UI32[1] = 0;
            img1->dmatag0.UI32[2] = 0;
            img1->dmatag0.UI32[3] = SCE_VIF1_SET_DIRECTHL(4, 0);
            img1->giftag0.UI64[0] = SCE_GIF_SET_TAG(2, 0, 0, 0, 0, 1);
            img1->giftag0.UI64[1] = SCE_GIF_PACKED_AD;
            img1->trxpos.UI64[0] = SCE_GS_SET_TRXPOS(0, 0, i * 16, j * 16, 0);
            img1->trxpos.UI64[1] = SCE_GS_TRXPOS;
            img1->trxdir.UI64[0] = SCE_GS_SET_TRXDIR(0);
            img1->trxdir.UI64[1] = SCE_GS_TRXDIR;
            if (i == w / 16 - 1 && j == h / 16 - 1) {
                img1->giftag1.UI64[0] = SCE_GIF_SET_TAG(64, 1, 0, 0, SCE_GIF_IMAGE, 0);
            } else {
                img1->giftag1.UI64[0] = SCE_GIF_SET_TAG(64, 0, 0, 0, SCE_GIF_IMAGE, 0);
            }
            img1->giftag1.UI64[1] = 0;
            img1->dmatag1.UI32[0] = DMA_TAG_REF | 64;
            img1->dmatag1.UI32[1] = data_ptr;
            img1->dmatag1.UI32[2] = 0;
            img1->dmatag1.UI32[3] = SCE_VIF1_SET_DIRECTHL(64, 0);
            data_ptr += 16 * 16 * 4;
            img1++;
        }
    }
}

/* Copies frame frm, w by h pixels, into texture tex and uploads it. */
void flSfdReloadTexture(unsigned int tex, MwsfdFrmInf *frm, int w, int h)
{
    FLTexture *lpflTexture;
    unsigned int tbp;
    unsigned int pixel_ptr;
    unsigned int dma_ptr;
    unsigned int src;

    lpflTexture = &flTexture[FL_TEXTURE_NO(tex)];
    pixel_ptr = (unsigned int)flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    src = (unsigned int)frm->bufadr;
    flPS2_Mem_move64((void *)src, (void *)pixel_ptr, w * h * 4 / 64);
    tbp = flPS2GetVramTransAdrs(lpflTexture, 0);
    dma_ptr = flPS2GetSystemTmpBuff((w / 16) * (h / 16) * sizeof(SFD_IMAGE_BLOCK) + sizeof(SFD_IMAGE_HEAD), 16);
    SfdMakeLoadImage(dma_ptr, pixel_ptr, tbp, w, h);
    flPS2DmaAddQueue((dma_ptr & 0x0FFFFFFF) | DMA_TAG_CNT, &flPs2VIF1Control);
}

/* Makes a w by h texture for a movie's frames, returning its handle, or 0 if there are none left. */
unsigned int flSfdCreateTextureEX(MWPLY *mwply, int w, int h)
{
    FLTexture *lpflTexture;
    unsigned int th;

    th = flPS2GetTextureHandle();
    if (th == 0) {
        return 0;
    }
    lpflTexture = &flTexture[FL_TEXTURE_NO(th)];
    lpflTexture->be_flag = 1;
    lpflTexture->flag = 3;
    lpflTexture->desc = 0;
    lpflTexture->width = w;
    lpflTexture->height = h;
    lpflTexture->dma_type = 0;
    lpflTexture->mem_handle = 0;
    lpflTexture->lock_ptr = 0;
    lpflTexture->lock_flag = 0;
    lpflTexture->tex_num = 1;
    lpflTexture->format = 0;
    lpflTexture->bitdepth = 4;
    lpflTexture->tw = flPS2GetTextureBuffWidth(lpflTexture->width);
    lpflTexture->th = flPS2GetTextureBuffWidth(lpflTexture->height);
    lpflTexture->block_size = flPS2GetTextureVramBlock(lpflTexture);
    lpflTexture->block_align = 32;
    lpflTexture->size = flPS2GetTextureSize(lpflTexture->format, lpflTexture->width, lpflTexture->height,
                                            lpflTexture->tex_num);
    lpflTexture->mem_handle = flPS2GetSystemMemoryHandle(lpflTexture->size, 2);
    flPS2CreateTextureHandle(th, 3);
    return th;
}
