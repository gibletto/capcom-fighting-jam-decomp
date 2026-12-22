/* The native renderer's copy of the decomp's middleware/PS2/ADX/flSFD.c (NATIVE.md):
   what differs from it is the native path's. A frame still goes into the texture's copy in main RAM, as the game's
   state has it, but not to VRAM: the host's copy of the texture is sent it whole, as rows (native_tex_sent), and
   the sprite drawn from it. No packet is queued, so the packets after it aren't drawn twice as the decomp's were
   (its last REF tag ran on into them). */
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
#include "native.h"
#include "string.h"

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

/* the frame as rows, which the host's copy of the texture is sent from (native_tex_sent): made from the system copy
   at each send and carried into the queue there, so not in the state */
#define SFD_ROWS_MAX (320 * 512)
static unsigned int sfd_rows[SFD_ROWS_MAX] __attribute__((aligned(16)));

/* The frame, w by h pixels, in texture lpflTexture's system copy as rows in sfd_rows: Sofdec's frame is 16x16 blocks
   of 32-bit pixels, each block's rows together, the blocks down each column of blocks and then across. */
static void flSfdNativeRows(FLTexture *lpflTexture, int w, int h)
{
    unsigned int *block;
    int i;
    int j;
    int y;

    block = (unsigned int *)flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    for (i = 0; i < w / 16; i++) {
        for (j = 0; j < h / 16; j++) {
            for (y = 0; y < 16; y++) {
                memcpy(&sfd_rows[(j * 16 + y) * w + i * 16], block, 16 * 4);
                block += 16;
            }
        }
    }
}

/* Copies frame frm, w by h pixels, into texture tex and sends it to the host. */
void flSfdReloadTexture(unsigned int tex, MwsfdFrmInf *frm, int w, int h)
{
    FLTexture *lpflTexture;
    unsigned int *block;

    lpflTexture = &flTexture[FL_TEXTURE_NO(tex)];
    if (frm->buffmt == NATIVE_SFD_ROWS) {
        flPS2NativeTextureWritten(tex);
        native_tex_frame(FL_TEXTURE_ID(tex), flPS2GetVramTransAdrs(lpflTexture, 0), w, h, frm->bufadr,
                         flPS2NativeKey(tex));
        return;
    }
    block = (unsigned int *)flPS2GetSystemBuffAdrs(lpflTexture->mem_handle);
    flPS2_Mem_move64(frm->bufadr, block, w * h * 4 / 64);
    flPS2NativeTextureWritten(tex);
    if (w * h > SFD_ROWS_MAX) {
        return;
    }
    flSfdNativeRows(lpflTexture, w, h);
    native_tex_sent(FL_TEXTURE_ID(tex), 0, SCE_GS_PSMCT32, flPS2GetVramTransAdrs(lpflTexture, 0), w, h, 0, 0, w, h,
                    sfd_rows, flPS2NativeKey(tex), 1);
}

void flSfdNativeResent(int no, native_u64 key)
{
    FLTexture *lpflTexture;

    lpflTexture = &flTexture[no];
    if (lpflTexture->width * lpflTexture->height > SFD_ROWS_MAX) {
        return;
    }
    flSfdNativeRows(lpflTexture, lpflTexture->width, lpflTexture->height);
    native_tex_resent(1 + no, 0, SCE_GS_PSMCT32, flPS2GetVramTransAdrs(lpflTexture, 0), lpflTexture->width,
                      lpflTexture->height, sfd_rows, key);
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
