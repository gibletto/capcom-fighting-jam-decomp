/* CRI M2V: skipping a frame, by moving the stream on to the next header that starts one. */
#include "cri_m2v.h"
#include "cri_mpv.h"
#include "stddef.h"

void m2v_SkipFrm(M2V m2v, SJ sj)
{
    Sint32 ecode;
    Sint32 delim;

    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_SKIPFRM);
        return;
    }
    ecode = M2V_ERR_NOFRM;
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
    M2VERR_SetCode(m2v, ecode);
}

void m2v_DecodeFrm(void)
{
}
