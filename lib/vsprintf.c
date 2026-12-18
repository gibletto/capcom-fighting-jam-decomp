/* newlib's vsprintf.c in SCE's build: sprintf with the arguments as a va_list. */
#include "stdio.h"
#include "local.h"

int vsprintf(char *str, const char *fmt, va_list ap)
{
    int ret;
    FILE f;

    f._flags = __SWR | __SSTR;
    f._bf._base = f._p = (unsigned char *)str;
    f._bf._size = f._w = 0x7fffffff;
    f._data = _REENT;
    ret = vfprintf(&f, fmt, ap);
    *f._p = 0;
    return ret;
}

int vsprintf_r(struct _reent *ptr, char *str, const char *fmt, va_list ap)
{
    int ret;
    FILE f;

    f._flags = __SWR | __SSTR;
    f._bf._base = f._p = (unsigned char *)str;
    f._bf._size = f._w = 0x7fffffff;
    f._data = ptr;
    ret = vfprintf(&f, fmt, ap);
    *f._p = 0;
    return ret;
}
