/* CRI M2V: what a handle has read of its stream. */
#include "cri_m2v.h"
#include "stddef.h"

void m2v_GetPicAtr(M2V m2v, M2V_PICATR *picatr)
{
    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_PICATR);
        return;
    }
    *picatr = m2v->picatr;
}

void m2v_GetBitRate(M2V m2v, Sint32 *bitrate)
{
    M2V_HDR *hdr = &m2v->hdr;

    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_GETBITRATE);
        return;
    }
    *bitrate = hdr->bit_rate;
}

void m2v_GetVbvBufSiz(M2V m2v, Sint32 *bsize, Sint32 *delay, Sint32 *flag)
{
    M2V_HDR *hdr = &m2v->hdr;

    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_GETVBVBUFSIZ);
        return;
    }
    *bsize = hdr->vbv_buffer_size << 11;
    *delay = hdr->vbv_delay;
    *flag = -1;
}

void m2v_GetLinkFlg(M2V m2v, Sint32 *closed_gop, Sint32 *broken_link)
{
    M2V_HDR *hdr = &m2v->hdr;

    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_GETLINKFLG);
        return;
    }
    *closed_gop = hdr->closed_gop;
    *broken_link = hdr->broken_link;
}
