/* CRI LSC's error callback. */
#include "cri_lsc.h"
#include "stdarg.h"
#include "stddef.h"
#include "stdio.h"

LSC_ERRFN lsc_err_func = NULL;
void *lsc_err_obj = NULL;
Char8 lsc_err_msg[256] = { 0 };

void LSC_EntryErrFunc(LSC_ERRFN func, void *obj)
{
    if (func == NULL) {
        lsc_err_func = NULL;
        lsc_err_obj = NULL;
    } else {
        lsc_err_func = func;
        lsc_err_obj = obj;
    }
}

void LSC_CallErrFunc(const Char8 *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsprintf(lsc_err_msg, fmt, ap);
    va_end(ap);
    if (lsc_err_func != NULL) {
        lsc_err_func(lsc_err_obj, lsc_err_msg);
    }
}
