/* CRI MPV: what a handle has read of its stream. */
#include "cri_mpv.h"
#include "stddef.h"

Sint32 MPV_GetPicAtr(MPV mpv, MPV_PICATR *picatr)
{
    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_PICATR);
    }
    *picatr = mpv->picatr;
    return 0;
}

Sint32 MPV_GetBitRate(MPV mpv, Sint32 *bitrate)
{
    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_GETBITRATE);
    }
    *bitrate = mpv->bit_rate;
    return 0;
}

/* the VBV buffer's size, the picture's vbv_delay, and the bytes the buffer holds when the picture is decoded, or
   -1 at a variable bit rate */
Sint32 MPV_GetVbvBufSiz(MPV mpv, Sint32 *bsize, Sint32 *delay, Sint32 *nbyte)
{
    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_GETVBVBUFSIZ);
    }
    *bsize = mpv->vbv_buffer_size << 11;
    *delay = mpv->vbv_delay;
    if (mpv->bit_rate == 0x3FFFF) {
        *nbyte = -1;
    } else {
        *nbyte = mpv->vbv_delay * mpv->bit_rate / 1800;
    }
    return 0;
}

Sint32 MPV_GetLinkFlg(MPV mpv, Sint32 *closed_gop, Sint32 *broken_link)
{
    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_GETLINKFLG);
    }
    *closed_gop = mpv->closed_gop;
    *broken_link = mpv->broken_link;
    return 0;
}
