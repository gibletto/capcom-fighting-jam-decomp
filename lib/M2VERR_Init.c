/* CRI M2V's errors: each handle keeps its last error and a routine to tell, and errors with no handle go to the
   library's own. */
#include "cri_m2v.h"
#include "stddef.h"

M2V_ERRINF m2verrinf = {0};

static void m2verr_SetCodeSub(M2V_ERRINF *errinf, Sint32 ecode);

void M2VERR_Init(void)
{
    M2VERR_InitErrInf(&m2verrinf);
}

void M2VERR_InitErrInf(M2V_ERRINF *errinf)
{
    errinf->func = NULL;
    errinf->obj = NULL;
    errinf->code = 0;
    errinf->unused1 = 0;
    errinf->unused2 = 0;
}

void m2v_SetErrFunc(M2V m2v, M2V_ERRFN func, void *obj)
{
    M2V_ERRINF *errinf;

    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_SETERRFUNC);
        return;
    }
    errinf = &m2v->errinf;
    errinf->func = func;
    errinf->obj = obj;
}

void m2v_GetErrInf(M2V m2v, M2V_ERRINF *errinf)
{
    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_GETERRINF);
        return;
    }
    *errinf = m2v->errinf;
}

Sint32 M2VERR_SetCode(M2V m2v, Sint32 ecode)
{
    if (m2v == NULL) {
        m2verr_SetCodeSub(&m2verrinf, ecode);
    } else {
        m2verr_SetCodeSub(&m2v->errinf, ecode);
    }
    return ecode;
}

static void m2verr_SetCodeSub(M2V_ERRINF *errinf, Sint32 ecode)
{
    errinf->code = ecode;
    if (ecode != 0 && errinf->func != NULL) {
        errinf->func(errinf->obj, ecode);
    }
}
