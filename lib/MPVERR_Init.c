/* CRI MPV's errors: each handle keeps its last error and a routine to tell, and errors with no handle go to the
   library's own. */
#include "cri_mpv.h"
#include "stddef.h"

MPV_ERRINF mpverrinf = {0};

static void mpverr_SetCodeSub(MPV_ERRINF *errinf, Sint32 ecode);

void MPVERR_Init(void)
{
    MPVERR_InitErrInf(&mpverrinf);
}

void MPVERR_InitErrInf(MPV_ERRINF *errinf)
{
    errinf->func = NULL;
    errinf->obj = NULL;
    errinf->code = 0;
    errinf->nerr = 0;
    errinf->nrcvr = 0;
}

Sint32 MPV_SetErrFunc(MPV mpv, MPV_ERRFN func, void *obj)
{
    MPV_ERRINF *errinf;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_SETERRFUNC);
    }
    errinf = &mpv->errinf;
    errinf->func = func;
    errinf->obj = obj;
    return 0;
}

Sint32 MPV_GetErrInf(MPV mpv, MPV_ERRINF *errinf)
{
    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_GETERRINF);
    }
    *errinf = mpv->errinf;
    return 0;
}

Sint32 MPVERR_SetCode(MPV mpv, Sint32 ecode)
{
    if (mpv == NULL) {
        mpverr_SetCodeSub(&mpverrinf, ecode);
    } else {
        mpverr_SetCodeSub(&mpv->errinf, ecode);
    }
    return ecode;
}

static void mpverr_SetCodeSub(MPV_ERRINF *errinf, Sint32 ecode)
{
    errinf->code = ecode;
    if (ecode != 0 && errinf->func != NULL) {
        errinf->func(errinf->obj, ecode);
    }
}
