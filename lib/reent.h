/* newlib's sys/reent.h: the per-thread state its C library keeps (errno, stdio's files, the Bigint pools). */
#ifndef REENT_H
#define REENT_H

struct _glue {
    struct _glue *_next;
    int _niobs;
    struct __sFILE *_iobs;
};

struct _Bigint {
    struct _Bigint *_next;
    int _k, _maxwds, _sign, _wds;
    unsigned int _x[1];
};

#define _ATEXIT_SIZE 32 /* at least 32, for ANSI */

struct _atexit {
    struct _atexit *_next;
    int _ind;                          /* the next free entry */
    void (*_fns[_ATEXIT_SIZE])(void);
};

struct __sbuf {
    unsigned char *_base;
    int _size;
};

typedef long _fpos_t;

struct __sFILE {
    unsigned char *_p;                 /* where the next byte goes in the buffer */
    int _r;                            /* bytes left to read */
    int _w;                            /* room left to write */
    short _flags;                      /* __SRD and the rest; 0 if the FILE is free */
    short _file;                       /* the descriptor, or -1 */
    struct __sbuf _bf;                 /* the buffer */
    int _lbfsize;                      /* 0, or -_bf._size for a line-buffered file */
    void *_cookie;                     /* what the four operations are passed */
    int (*_read)(void *cookie, char *buf, int n);
    int (*_write)(void *cookie, const char *buf, int n);
    _fpos_t (*_seek)(void *cookie, _fpos_t offset, int whence);
    int (*_close)(void *cookie);
    struct __sbuf _ub;                 /* ungetc's buffer */
    unsigned char *_up;                /* _p while _p points into ungetc's data */
    int _ur;                           /* _r likewise */
    unsigned char _ubuf[3];            /* ungetc's buffer when malloc fails */
    unsigned char _nbuf[1];            /* getc's likewise */
    struct __sbuf _lb;                 /* fgetline's buffer */
    int _blksize;                      /* the block size seeks align to */
    int _offset;                       /* the current lseek offset */
    struct _reent *_data;
};

struct tm {
    int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst;
};

#define _N_LISTS 30

struct _reent {
    int _errno;
    struct __sFILE *_stdin, *_stdout, *_stderr; /* point into __sf */
    int _inc;                          /* tmpnam's */
    char _emergency[25];
    int _current_category;             /* setlocale's */
    const char *_current_locale;
    int __sdidinit;                    /* 1 once stdio is set up */
    void (*__cleanup)(struct _reent *);
    struct _Bigint *_result;           /* the mprec routines' */
    int _result_k;
    struct _Bigint *_p5s;
    struct _Bigint **_freelist;
    int _cvtlen;                       /* the floating-point conversions' */
    char *_cvtbuf;
    union {
        struct {
            unsigned int _unused_rand;
            char *_strtok_last;
            char _asctime_buf[26];
            struct tm _localtime_buf;
            int _gamma_signgam;
            unsigned long long _rand_next;
        } _reent;
        struct { /* once malloc's, kept for the layout */
            unsigned char *_nextf[_N_LISTS];
            unsigned int _nmalloc[_N_LISTS];
        } _unused;
    } _new;
    struct _atexit *_atexit;           /* the head of atexit's stack */
    struct _atexit _atexit0;           /* the table ANSI guarantees */
    void (**_sig_func)(int);
    struct _glue __sglue;              /* the root of the FILE chain */
    struct __sFILE __sf[3];            /* stdin, stdout, stderr */
};

/* a thread's state as it starts: stdin, stdout and stderr in its own __sf, the "C" locale, rand's seed 1 */
#define _REENT_INIT(var)                                                                                  \
    {0, &(var).__sf[0], &(var).__sf[1], &(var).__sf[2], 0, "", 0, "C", 0, NULL, NULL, 0, NULL, NULL, 0, NULL, \
     {{0, NULL, "", {0, 0, 0, 0, 0, 0, 0, 0, 0}, 0, 1}}}

extern struct _reent *_impure_ptr;

/* the system calls, setting the thread's errno */
struct stat;
int _close_r(struct _reent *ptr, int fd);
int _fstat_r(struct _reent *ptr, int fd, struct stat *pstat);
long _lseek_r(struct _reent *ptr, int fd, long pos, int whence);
long _read_r(struct _reent *ptr, int fd, void *buf, unsigned int cnt);
void *_sbrk_r(struct _reent *ptr, unsigned int incr);
long _write_r(struct _reent *ptr, int fd, const void *buf, unsigned int cnt);

#define _REENT _impure_ptr

#endif
