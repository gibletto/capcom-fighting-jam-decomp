/* newlib's stdio/local.h: what its stdio routines share, with the FILE flags from its stdio.h. */
#ifndef LOCAL_H
#define LOCAL_H

#include "stdarg.h"
#include "reent.h"

typedef struct __sFILE FILE;

#define __SLBF 0x0001 /* line buffered */
#define __SNBF 0x0002 /* unbuffered */
#define __SRD 0x0004  /* OK to read */
#define __SWR 0x0008  /* OK to write */
#define __SRW 0x0010  /* open for reading and writing */
#define __SEOF 0x0020 /* found EOF */
#define __SERR 0x0040 /* found an error */
#define __SMBF 0x0080 /* _bf._base is from malloc */
#define __SAPP 0x0100 /* fdopen()ed in append mode: writes go to the end */
#define __SSTR 0x0200 /* an sprintf or snprintf string */
#define __SOPT 0x0400 /* do fseek's optimisation */
#define __SNPT 0x0800 /* do not do fseek's optimisation */
#define __SOFF 0x1000 /* _offset is correct */
#define __SMOD 0x2000 /* fgetline modified _p's text */

#define EOF (-1)
#define BUFSIZ 1024

int _fwalk(struct _reent *ptr, int (*function)(FILE *));
void __sinit(struct _reent *s);
int __srefill(FILE *fp);
void _cleanup_r(struct _reent *ptr);
void __smakebuf(FILE *fp);
int __swsetup(FILE *fp);
int __sread(void *cookie, char *buf, int n);
int __swrite(void *cookie, const char *buf, int n);
_fpos_t __sseek(void *cookie, _fpos_t offset, int whence);
int __sclose(void *cookie);
int __svfscanf(FILE *fp, const char *fmt, va_list ap);
int fflush(FILE *fp);
unsigned int fread(void *buf, unsigned int size, unsigned int count, FILE *fp);
int ungetc(int c, FILE *fp);
int vfprintf(FILE *fp, const char *fmt, va_list ap);
int _vfprintf_r(struct _reent *data, FILE *fp, const char *fmt, va_list ap);

/* ungetc's buffer in use, and freed (unless it is the FILE's own) */
#define HASUB(fp) ((fp)->_ub._base != 0)
#define FREEUB(fp)                                          \
    {                                                       \
        if ((fp)->_ub._base != (fp)->_ubuf) {               \
            _free_r((fp)->_data, (char *)(fp)->_ub._base);  \
        }                                                   \
        (fp)->_ub._base = 0;                                \
    }

/* a FILE's reentrancy structure, and stdio set up in it */
#define CHECK_INIT(fp)                  \
    do {                                \
        if ((fp)->_data == 0) {         \
            (fp)->_data = _REENT;       \
        }                               \
        if (!(fp)->_data->__sdidinit) { \
            __sinit((fp)->_data);       \
        }                               \
    } while (0)

#endif
