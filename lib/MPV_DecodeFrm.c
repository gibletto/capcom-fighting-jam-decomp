/* CRI MPV: decoding and skipping a frame, from a chunk in memory or a joint. Decoding is not linked here, so it
   decodes nothing; skipping moves on to the next header that starts a frame. */
#include "cri_mpv.h"
#include "stddef.h"

Sint32 MPV_DecodeFrm(MPV mpv, SJCK *ck, Sint32 *rbyte, void *frm)
{
    SJ sj;
    Sint32 ret;

    sj = SJMEM_Create(ck->data, ck->len);
    if (sj == NULL) {
        return -1;
    }
    ret = MPV_DecodeFrmSj(mpv, sj, frm);
    *rbyte = ck->len - sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
    sj->vtbl->Destroy(sj);
    return ret;
}

Sint32 MPV_SkipFrm(MPV mpv, SJCK *ck, Sint32 *rbyte)
{
    Sint8 *data;
    Sint32 len;
    Sint8 *next;
    Sint32 ecode;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_SKIPFRM);
    }
    data = ck->data;
    len = ck->len;
    next = MPV_SearchDelim(data, len, MPV_DLM_SEC | MPV_DLM_SHC | MPV_DLM_GSC | MPV_DLM_PSC);
    if (next == NULL) {
        *rbyte = len;
        ecode = MPV_ERR_NOFRM;
    } else {
        *rbyte = next - data;
        ecode = 0;
    }
    return MPVERR_SetCode(mpv, ecode);
}

void MPVFRM_Init(void)
{
}

Sint32 MPV_DecodeFrmSj(MPV mpv, SJ sj, void *frm)
{
    return -1;
}

Sint32 MPV_SkipFrmSj(MPV mpv, SJ sj)
{
    Sint32 ecode;
    Sint32 delim;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_SKIPFRM);
    }
    ecode = MPV_ERR_NOFRM;
    while (1) {
        delim = MPV_GoNextDelimSj(sj);
        if (delim == 0) {
            break;
        }
        if (delim & (MPV_DLM_SEC | MPV_DLM_SHC | MPV_DLM_GSC | MPV_DLM_PSC)) {
            ecode = 0;
            break;
        }
        if (MPV_MoveChunk(sj, SJ_LIN_DATA, 4) != 4) {
            break;
        }
    }
    return MPVERR_SetCode(mpv, ecode);
}
