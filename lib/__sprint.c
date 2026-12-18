/* newlib's vfprintf.c: printf's formatting, the output gathered in I/O vectors and written out by __sfvwrite. */
#include "stdlib.h"
#include "string.h"
#include "math.h"
#include "locale.h"
#include "local.h"
#include "fvwrite.h"
#include "mprec.h"

/* the vectors written out, and emptied for reuse */
static int __sprint(FILE *fp, struct __suio *uio)
{
    int err;

    if (uio->uio_resid == 0) {
        uio->uio_iovcnt = 0;
        return (0);
    }
    err = __sfvwrite(fp, uio);
    uio->uio_resid = 0;
    uio->uio_iovcnt = 0;
    return (err);
}

/* fprintf to an unbuffered file, through a buffer on the stack (write-only files only, so ungetc's buffer and
   the like are no worry) */
static int __sbprintf(FILE *fp, const char *fmt, va_list ap)
{
    int ret;
    FILE fake;
    unsigned char buf[BUFSIZ];

    /* what matters copied */
    fake._data = fp->_data;
    fake._flags = fp->_flags & ~__SNBF;
    fake._file = fp->_file;
    fake._cookie = fp->_cookie;
    fake._write = fp->_write;

    /* the buffer */
    fake._bf._base = fake._p = buf;
    fake._bf._size = fake._w = sizeof(buf);
    fake._lbfsize = 0; /* unused, to be safe */

    /* the error, if any, copied back */
    ret = vfprintf(&fake, fmt, ap);
    if (ret >= 0 && fflush(&fake)) {
        ret = EOF;
    }
    if (fake._flags & __SERR) {
        fp->_flags |= __SERR;
    }
    return (ret);
}

#define MAXEXP 308   /* the most digits in a double's exponent */
#define MAXFRACT 39  /* and in its fraction */
#define BUF (MAXEXP + MAXFRACT + 1) /* and the point */
#define DEFPREC 6

static char *cvt(struct _reent *data, double value, int ndigits, int flags, char *sign, int *decpt, int ch,
                 int *length);
static int exponent(char *p0, int exp, int fmtch);

/* digits as letters and back */
#define to_digit(c) ((c) - '0')
#define is_digit(c) ((unsigned)to_digit(c) <= 9)
#define to_char(n) ((n) + '0')

/* conversion flags */
#define ALT 0x001       /* the alternate form */
#define HEXPREFIX 0x002 /* a 0x or 0X prefix */
#define LADJUST 0x004   /* left-adjusted */
#define LONGDBL 0x008   /* a long double */
#define LONGINT 0x010   /* a long */
#define QUADINT 0x020   /* a long long */
#define SHORTINT 0x040  /* a short */
#define ZEROPAD 0x080   /* padded with zeros, not blanks */
#define FPT 0x100       /* a floating-point number */

/* the written-to file not readable or not set up */
#define cantwrite(fp) ((((fp)->_flags & __SWR) == 0 || (fp)->_bf._base == 0) && __swsetup(fp))

int vfprintf(FILE *fp, const char *fmt0, va_list ap)
{
    CHECK_INIT(fp);
    return _vfprintf_r(fp->_data, fp, fmt0, ap);
}

int _vfprintf_r(struct _reent *data, FILE *fp, const char *fmt0, va_list ap)
{
    char *fmt;                 /* the format */
    int ch;                    /* a character of it */
    int n, m;                  /* for short-term use */
    char *cp;                  /* likewise */
    struct __siov *iovp;       /* for PRINT */
    int flags;                 /* the flags above */
    int ret;                   /* the count so far */
    int width;                 /* the width (%8d), or 0 */
    int prec;                  /* the precision (%.3d), or -1 */
    char sign;                 /* the sign prefix (' ', '+', '-' or '\0') */
    int wc;
    char *decimal_point = localeconv()->decimal_point;
    char softsign;             /* a float's minus sign, for now */
    double _double;            /* a %[eEfgG] argument */
    int expt;                  /* the exponent */
    int expsize;               /* expstr's characters */
    int ndig;                  /* the digits cvt returned */
    char expstr[7];            /* the exponent as a string */
    unsigned long _uquad;      /* a %[diouxX] argument */
    enum { OCT, DEC, HEX } base; /* the base for [diouxX] */
    int dprec;                 /* prec for [diouxX], else 0 */
    int realsz;                /* the field's size with dprec */
    int size;                  /* the converted field's size */
    char *xdigs;               /* the digits for [xX] */
#define NIOV 8
    struct __suio uio;         /* the output */
    struct __siov iov[NIOV];   /* in vectors */
    char buf[BUF];             /* for %c, %[diouxX] and %[eEfgG] */
    char ox[2];                /* for the 0x prefix */
    int state = 0;             /* the library's mbtowc calls must not change the state */

    /* the padding's chunks: bigger ones would suit wide fields better */
#define PADSIZE 16
    static const char blanks[PADSIZE] = {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
                                         ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    static const char zeroes[PADSIZE] = {'0', '0', '0', '0', '0', '0', '0', '0',
                                         '0', '0', '0', '0', '0', '0', '0', '0'};

    /* these goto error on an error, and PAD uses n */
#define PRINT(ptr, len)                     \
    {                                       \
        iovp->iov_base = (ptr);             \
        iovp->iov_len = (len);              \
        uio.uio_resid += (len);             \
        iovp++;                             \
        if (++uio.uio_iovcnt >= NIOV) {     \
            if (__sprint(fp, &uio)) {       \
                goto error;                 \
            }                               \
            iovp = iov;                     \
        }                                   \
    }
#define PAD(howmany, with)                  \
    {                                       \
        if ((n = (howmany)) > 0) {          \
            while (n > PADSIZE) {           \
                PRINT(with, PADSIZE);       \
                n -= PADSIZE;               \
            }                               \
            PRINT(with, n);                 \
        }                                   \
    }
#define FLUSH()                                         \
    {                                                   \
        if (uio.uio_resid && __sprint(fp, &uio)) {      \
            goto error;                                 \
        }                                               \
        uio.uio_iovcnt = 0;                             \
        iovp = iov;                                     \
    }

    /* the argument, sign- or zero-extended from a short */
#define SARG()                                          \
    (flags & LONGINT    ? va_arg(ap, long)              \
     : flags & SHORTINT ? (long)(short)va_arg(ap, int)  \
                        : (long)va_arg(ap, int))
#define UARG()                                                            \
    (flags & LONGINT    ? va_arg(ap, unsigned long)                       \
     : flags & SHORTINT ? (unsigned long)(unsigned short)va_arg(ap, int)  \
                        : (unsigned long)va_arg(ap, unsigned int))

    /* fprintf to a read-only file returns EOF, even for "" */
    if (cantwrite(fp)) {
        return (EOF);
    }

    /* unbuffered files (stderr, say) go through a buffer */
    if ((fp->_flags & (__SNBF | __SWR | __SRW)) == (__SNBF | __SWR) && fp->_file >= 0) {
        return (__sbprintf(fp, fmt0, ap));
    }

    fmt = (char *)fmt0;
    uio.uio_iov = iovp = iov;
    uio.uio_resid = 0;
    uio.uio_iovcnt = 0;
    ret = 0;

    /* the format, to each % */
    for (;;) {
        cp = fmt;
        while ((n = _mbtowc_r(_REENT, &wc, fmt, MB_CUR_MAX, &state)) > 0) {
            fmt += n;
            if (wc == '%') {
                fmt--;
                break;
            }
        }
        if ((m = fmt - cp) != 0) {
            PRINT(cp, m);
            ret += m;
        }
        if (n <= 0) {
            goto done;
        }
        fmt++; /* past the % */

        flags = 0;
        dprec = 0;
        width = 0;
        prec = -1;
        sign = '\0';

    rflag:
        ch = *fmt++;
    reswitch:
        switch (ch) {
        case ' ':
            /* "If the space and + flags both appear, the space flag will be ignored." (ANSI X3J11) */
            if (!sign) {
                sign = ' ';
            }
            goto rflag;
        case '#':
            flags |= ALT;
            goto rflag;
        case '*':
            /* "A negative field width argument is taken as a - flag followed by a positive field width."
               (ANSI X3J11), widths read from arguments too */
            if ((width = va_arg(ap, int)) >= 0) {
                goto rflag;
            }
            width = -width;
            /* fall through */
        case '-':
            flags |= LADJUST;
            goto rflag;
        case '+':
            sign = '+';
            goto rflag;
        case '.':
            if ((ch = *fmt++) == '*') {
                n = va_arg(ap, int);
                prec = n < 0 ? -1 : n;
                goto rflag;
            }
            n = 0;
            while (is_digit(ch)) {
                n = 10 * n + to_digit(ch);
                ch = *fmt++;
            }
            prec = n < 0 ? -1 : n;
            goto reswitch;
        case '0':
            /* "Note that 0 is taken as a flag, not as the beginning of a field width." (ANSI X3J11) */
            flags |= ZEROPAD;
            goto rflag;
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            n = 0;
            do {
                n = 10 * n + to_digit(ch);
                ch = *fmt++;
            } while (is_digit(ch));
            width = n;
            goto reswitch;
        case 'L':
            flags |= LONGDBL;
            goto rflag;
        case 'h':
            flags |= SHORTINT;
            goto rflag;
        case 'l':
            if (*fmt == 'l') {
                fmt++;
                flags |= QUADINT;
            } else {
                flags |= LONGINT;
            }
            goto rflag;
        case 'q':
            flags |= QUADINT;
            goto rflag;
        case 'c':
            *(cp = buf) = va_arg(ap, int);
            size = 1;
            sign = '\0';
            break;
        case 'D':
            flags |= LONGINT;
            /* fall through */
        case 'd':
        case 'i':
            _uquad = SARG();
            if ((long)_uquad < 0) {
                _uquad = -_uquad;
                sign = '-';
            }
            base = DEC;
            goto number;
        case 'e':
        case 'E':
        case 'f':
        case 'g':
        case 'G':
            if (prec == -1) {
                prec = DEFPREC;
            } else if ((ch == 'g' || ch == 'G') && prec == 0) {
                prec = 1;
            }

            if (flags & LONGDBL) {
                _double = (double)va_arg(ap, long double);
            } else {
                _double = va_arg(ap, double);
            }

            /* before the precision changes */
            if (isinf(_double)) {
                if (_double < 0) {
                    sign = '-';
                }
                cp = "Inf";
                size = 3;
                break;
            }
            if (isnan(_double)) {
                cp = "NaN";
                size = 3;
                break;
            }

            flags |= FPT;
            cp = cvt(data, _double, prec, flags, &softsign, &expt, ch, &ndig);
            if (ch == 'g' || ch == 'G') {
                if (expt <= -4 || expt > prec) {
                    ch = (ch == 'g') ? 'e' : 'E';
                } else {
                    ch = 'g';
                }
            }
            if (ch <= 'e') { /* e or E */
                --expt;
                expsize = exponent(expstr, expt, ch);
                size = expsize + ndig;
                if (ndig > 1 || flags & ALT) {
                    ++size;
                }
            } else if (ch == 'f') {
                if (expt > 0) {
                    size = expt;
                    if (prec || flags & ALT) {
                        size += prec + 1;
                    }
                } else { /* 0.X */
                    size = prec + 2;
                }
            } else if (expt >= ndig) { /* g, fixed */
                size = expt;
                if (flags & ALT) {
                    ++size;
                }
            } else {
                size = ndig + (expt > 0 ? 1 : 2 - expt);
            }

            if (softsign) {
                sign = '-';
            }
            break;
        case 'n':
            if (flags & LONGINT) {
                *va_arg(ap, long *) = ret;
            } else if (flags & SHORTINT) {
                *va_arg(ap, short *) = ret;
            } else {
                *va_arg(ap, int *) = ret;
            }
            continue; /* no output */
        case 'O':
            flags |= LONGINT;
            /* fall through */
        case 'o':
            _uquad = UARG();
            base = OCT;
            goto nosign;
        case 'p':
            /* "The argument shall be a pointer to void. The value of the pointer is converted to a sequence of
               printable characters, in an implementation-defined manner." (ANSI X3J11) */
            _uquad = (unsigned long)(int)va_arg(ap, void *);
            base = HEX;
            xdigs = "0123456789abcdef";
            flags |= HEXPREFIX;
            ch = 'x';
            goto nosign;
        case 's':
            if ((cp = va_arg(ap, char *)) == 0) {
                cp = "(null)";
            }
            if (prec >= 0) {
                /* the NUL only in the first prec characters, which strlen would look past */
                char *p = memchr(cp, 0, prec);

                if (p != 0) {
                    size = p - cp;
                    if (size > prec) {
                        size = prec;
                    }
                } else {
                    size = prec;
                }
            } else {
                size = strlen(cp);
            }
            sign = '\0';
            break;
        case 'U':
            flags |= LONGINT;
            /* fall through */
        case 'u':
            _uquad = UARG();
            base = DEC;
            goto nosign;
        case 'X':
            xdigs = "0123456789ABCDEF";
            goto hex;
        case 'x':
            xdigs = "0123456789abcdef";
        hex:
            _uquad = UARG();
            base = HEX;
            /* 0x only if not 0 */
            if (flags & ALT && _uquad != 0) {
                flags |= HEXPREFIX;
            }

            /* unsigned */
        nosign:
            sign = '\0';
            /* "... diouXx conversions ... if a precision is specified, the 0 flag will be ignored."
               (ANSI X3J11) */
        number:
            if ((dprec = prec) >= 0) {
                flags &= ~ZEROPAD;
            }

            /* "The result of converting a zero value with an explicit precision of zero is no characters."
               (ANSI X3J11) */
            cp = buf + BUF;
            if (_uquad != 0 || prec != 0) {
                /* a switch, as unsigned mod by a constant is easier than by a variable */
                switch (base) {
                case OCT:
                    do {
                        *--cp = to_char(_uquad & 7);
                        _uquad >>= 3;
                    } while (_uquad);
                    /* the leading 0 */
                    if (flags & ALT && *cp != '0') {
                        *--cp = '0';
                    }
                    break;

                case DEC:
                    /* many numbers are 1 digit */
                    while (_uquad >= 10) {
                        *--cp = to_char(_uquad % 10);
                        _uquad /= 10;
                    }
                    *--cp = to_char(_uquad);
                    break;

                case HEX:
                    do {
                        *--cp = xdigs[_uquad & 15];
                        _uquad >>= 4;
                    } while (_uquad);
                    break;

                default:
                    cp = "bug in vfprintf: bad base";
                    size = strlen(cp);
                    goto skipsize;
                }
            }
            size = buf + BUF - cp;
        skipsize:
            break;
        default: /* %? prints ?, unless it is NUL */
            if (ch == '\0') {
                goto done;
            }
            /* as %c with ch */
            cp = buf;
            *cp = ch;
            size = 1;
            sign = '\0';
            break;
        }

        /* Every format comes here, with cp the string to pad to width (unless left-adjusted). With ZEROPAD the
           sign or prefix comes first, else the blanks do. Then come the zeros of a [diouxX] precision, the
           string, the zeros of a float's precision, and the blanks of a left adjustment. size is without the
           decimal precision, realsz with it. */
        realsz = dprec > size ? dprec : size;
        if (sign) {
            realsz++;
        } else if (flags & HEXPREFIX) {
            realsz += 2;
        }

        /* blanks on the left */
        if ((flags & (LADJUST | ZEROPAD)) == 0) {
            PAD(width - realsz, blanks);
        }

        /* the prefix */
        if (sign) {
            PRINT(&sign, 1);
        } else if (flags & HEXPREFIX) {
            ox[0] = '0';
            ox[1] = ch;
            PRINT(ox, 2);
        }

        /* zeros on the left */
        if ((flags & (LADJUST | ZEROPAD)) == ZEROPAD) {
            PAD(width - realsz, zeroes);
        }

        /* the decimal precision's zeros */
        PAD(dprec - size, zeroes);

        /* the string or number */
        if ((flags & FPT) == 0) {
            PRINT(cp, size);
        } else { /* a float's pieces */
            if (ch >= 'f') { /* f or g */
                if (_double == 0) {
                    /* dtoa returns "0" */
                    PRINT("0", 1);
                    if (expt < ndig || (flags & ALT) != 0) {
                        PRINT(decimal_point, 1);
                        PAD(ndig - 1, zeroes);
                    }
                } else if (expt <= 0) {
                    PRINT("0", 1);
                    if (expt || ndig) {
                        PRINT(decimal_point, 1);
                        PAD(-expt, zeroes);
                        PRINT(cp, ndig);
                    }
                } else if (expt >= ndig) {
                    PRINT(cp, ndig);
                    PAD(expt - ndig, zeroes);
                    if (flags & ALT) {
                        PRINT(".", 1);
                    }
                } else {
                    PRINT(cp, expt);
                    cp += expt;
                    PRINT(".", 1);
                    PRINT(cp, ndig - expt);
                }
            } else { /* e or E */
                if (ndig > 1 || flags & ALT) {
                    ox[0] = *cp++;
                    ox[1] = '.';
                    PRINT(ox, 2);
                    if (_double) {
                        PRINT(cp, ndig - 1);
                    } else { /* 0.0..., as dtoa returns "0" */
                        PAD(ndig - 1, zeroes);
                    }
                } else { /* XeYYY */
                    PRINT(cp, 1);
                }
                PRINT(expstr, expsize);
            }
        }

        /* blanks on the right */
        if (flags & LADJUST) {
            PAD(width - realsz, blanks);
        }

        ret += width > realsz ? width : realsz;

        FLUSH(); /* the vectors written out */
    }
done:
    FLUSH();
error:
    return ((fp->_flags & __SERR) ? EOF : ret);
}

/* value's digits from dtoa (ndigits of them after the point for f, else ndigits significant ones, one more for
   e), with trailing zeros unless it is g without #; its sign and point in *sign and *decpt, and their count in
   *length */
static char *cvt(struct _reent *data, double value, int ndigits, int flags, char *sign, int *decpt, int ch,
                 int *length)
{
    int mode, dsgn;
    char *digits, *bp, *rve;
    union double_union tmp;

    if (ch == 'f') {
        mode = 3; /* ndigits after the point */
    } else {
        /* ndigits after the point for e and E is ndigits + 1 significant ones */
        if (ch == 'e' || ch == 'E') {
            ndigits++;
        }
        mode = 2; /* ndigits significant */
    }

    tmp.d = value;
    if (word0(tmp) & Sign_bit) { /* below 0, and -0.0 */
        value = -value;
        *sign = '-';
    } else {
        *sign = '\000';
    }
    digits = _dtoa_r(data, value, mode, ndigits, decpt, &dsgn, &rve);
    if ((ch != 'g' && ch != 'G') || flags & ALT) { /* the trailing zeros */
        bp = digits + ndigits;
        if (ch == 'f') {
            if (*digits == '0' && value) {
                *decpt = -ndigits + 1;
            }
            bp += *decpt;
        }
        if (value == 0) { /* dtoa returns "0" */
            rve = bp;
        }
        while (rve < bp) {
            *rve++ = '0';
        }
    }
    *length = rve - digits;
    return (digits);
}

/* exp as fmtch, its sign, and at least two digits at p0; the count */
static int exponent(char *p0, int exp, int fmtch)
{
    char *p, *t;
    char expbuf[MAXEXP];

    p = p0;
    *p++ = fmtch;
    if (exp < 0) {
        exp = -exp;
        *p++ = '-';
    } else {
        *p++ = '+';
    }
    t = expbuf + MAXEXP;
    if (exp > 9) {
        do {
            *--t = to_char(exp % 10);
        } while ((exp /= 10) > 9);
        *--t = to_char(exp);
        for (; t < expbuf + MAXEXP; *p++ = *t++) {
        }
    } else {
        *p++ = '0';
        *p++ = to_char(exp);
    }
    return (p - p0);
}
