/* newlib's vfscanf.c in SCE's build: scanf's conversions, read from a FILE's buffer as far as each conversion
   allows, with %[ scansets made by __sccl. */
#include "stdio.h"
#include "stdlib.h"
#include "ctype.h"
#include "local.h"

#define MAXEXP 308  /* the most digits in a double's exponent */
#define MAXFRACT 39 /* and in its fraction */
#define BUF (MAXEXP + MAXFRACT + 3) /* and a sign, a point and a NUL */

/* the most characters a long prints as in decimal (4 / 13 is about log10(2)), with one for rounding and one for
   the sign */
#define MAX_LONG_LEN ((8 * sizeof(long) - 1) * 4 / 13 + 2)

/* conversion flags */
#define LONG 0x01     /* l: a long or double */
#define LONGDBL 0x02  /* L: a long double */
#define SHORT 0x04    /* h: a short */
#define SUPPRESS 0x08 /* no assignment */
#define POINTER 0x10  /* %p, read as hex */
#define NOSKIP 0x20   /* blanks not skipped */

/* the numeric conversions' (SIGNOK, NDIGITS, DPTOK and EXPOK for floats; SIGNOK, NDIGITS, PFXOK and NZDIGITS for
   integers) */
#define SIGNOK 0x40    /* a sign is still allowed */
#define NDIGITS 0x80   /* no digits yet */
#define DPTOK 0x100    /* a point is still allowed */
#define EXPOK 0x200    /* an exponent is still allowed */
#define PFXOK 0x100    /* a 0x prefix is still allowed */
#define NZDIGITS 0x200 /* no zero digits yet */

/* conversion types */
#define CT_CHAR 0   /* %c */
#define CT_CCL 1    /* %[...] */
#define CT_STRING 2 /* %s */
#define CT_INT 3    /* an integer, as strtol or strtoul reads it */
#define CT_FLOAT 4  /* a float, as strtod reads it */

char *__sccl(char *tab, char *fmt);

#define BufferEmpty (fp->_r <= 0 && __srefill(fp))

int __svfscanf(FILE *fp, const char *fmt0, va_list ap)
{
    char *fmt = (char *)fmt0;
    int c;              /* a character of the format, or the conversion */
    unsigned int width; /* the field width, or 0 */
    char *p;            /* into all kinds of strings */
    int n;              /* for short-term use */
    int flags;          /* the flags above */
    char *p0;           /* p's first value, when needed */
    int nassigned;      /* the fields assigned */
    int nread;          /* the characters read from fp */
    int base = 0;       /* strtol's or strtoul's base */
    int nbytes = 1;     /* the bytes of the format read */
    int wc;             /* the format's character */
    unsigned long (*ccfn)(const char *s, char **ptr, int base) = 0; /* strtol or strtoul */
    char ccltab[256];   /* the %[...] scanset */
    char buf[BUF];      /* for the numeric conversions */
    char *lptr;         /* into a literal */
    short *sp;
    int *ip;
    float *flp;
    long double *ldp;
    double *dp;
    long *lp;

    /* the integer scanner's base, without ifs */
    static const short basefix[17] = {10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

    nassigned = 0;
    nread = 0;
    for (;;) {
        wc = *fmt;
        fmt += nbytes;
        if (wc == 0) {
            return nassigned;
        }
        if (nbytes == 1 && isspace(wc)) {
            for (;;) {
                if (BufferEmpty) {
                    return nassigned;
                }
                if (!isspace(*fp->_p)) {
                    break;
                }
                nread++, fp->_r--, fp->_p++;
            }
            continue;
        }
        if (wc != '%') {
            goto literal;
        }
        width = 0;
        flags = 0;

        /* the format: continue if done, break with the conversion found */
    again:
        c = *fmt++;
        switch (c) {
        case '%':
        literal:
            lptr = fmt - nbytes;
            for (n = 0; n < nbytes; ++n) {
                if (BufferEmpty) {
                    goto input_failure;
                }
                if (*fp->_p != *lptr) {
                    goto match_failure;
                }
                fp->_r--, fp->_p++;
                nread++;
                ++lptr;
            }
            continue;

        case '*':
            flags |= SUPPRESS;
            goto again;
        case 'l':
            flags |= LONG;
            goto again;
        case 'L':
            flags |= LONGDBL;
            goto again;
        case 'h':
            flags |= SHORT;
            goto again;

        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            width = width * 10 + c - '0';
            goto again;

        /* the conversions; the "compat" ones are 4.[123]BSD's (ANSI's E, G and X are e, g and x) */
        case 'D': /* compat */
            flags |= LONG;
            /* fall through */
        case 'd':
            c = CT_INT;
            ccfn = (unsigned long (*)(const char *, char **, int))strtol;
            base = 10;
            break;

        case 'i':
            c = CT_INT;
            ccfn = (unsigned long (*)(const char *, char **, int))strtol;
            base = 0;
            break;

        case 'O': /* compat */
            flags |= LONG;
            /* fall through */
        case 'o':
            c = CT_INT;
            ccfn = strtoul;
            base = 8;
            break;

        case 'u':
            c = CT_INT;
            ccfn = strtoul;
            base = 10;
            break;

        case 'X': /* compat */
        case 'x':
            flags |= PFXOK; /* 0x allowed */
            c = CT_INT;
            ccfn = strtoul;
            base = 16;
            break;

        case 'E': /* compat */
        case 'G': /* compat */
        case 'e':
        case 'f':
        case 'g':
            c = CT_FLOAT;
            break;

        case 's':
            c = CT_STRING;
            break;

        case '[':
            fmt = __sccl(ccltab, fmt);
            flags |= NOSKIP;
            c = CT_CCL;
            break;

        case 'c':
            flags |= NOSKIP;
            c = CT_CHAR;
            break;

        case 'p': /* as hex */
            flags |= POINTER | PFXOK;
            c = CT_INT;
            ccfn = strtoul;
            base = 16;
            break;

        case 'n':
            if (flags & SUPPRESS) {
                continue;
            }
            if (flags & SHORT) {
                sp = va_arg(ap, short *);
                *sp = nread;
            } else if (flags & LONG) {
                lp = va_arg(ap, long *);
                *lp = nread;
            } else {
                ip = va_arg(ap, int *);
                *ip = nread;
            }
            continue;

        /* old compatibility */
        case '\0': /* compat */
            return EOF;

        default: /* compat */
            if (isupper(c)) {
                flags |= LONG;
            }
            c = CT_INT;
            ccfn = (unsigned long (*)(const char *, char **, int))strtol;
            base = 10;
            break;
        }

        /* a conversion that needs input */
        if (BufferEmpty) {
            goto input_failure;
        }

        /* the leading white space, unless the format keeps it */
        if ((flags & NOSKIP) == 0) {
            while (isspace(*fp->_p)) {
                nread++;
                if (--fp->_r > 0) {
                    fp->_p++;
                } else if (__srefill(fp)) {
                    goto input_failure;
                }
            }
            /* there is a character in the buffer, so the conversions without NOSKIP can no longer fail for
               input */
        }

        /* the conversion */
        switch (c) {
        case CT_CHAR:
            /* any characters (NOSKIP) */
            if (width == 0) {
                width = 1;
            }
            if (flags & SUPPRESS) {
                unsigned int sum = 0;

                for (;;) {
                    if ((n = fp->_r) < width) {
                        sum += n;
                        width -= n;
                        fp->_p += n;
                        if (__srefill(fp)) {
                            if (sum == 0) {
                                goto input_failure;
                            }
                            break;
                        }
                    } else {
                        sum += width;
                        fp->_r -= width;
                        fp->_p += width;
                        break;
                    }
                }
                nread += sum;
            } else {
                unsigned int r = fread((void *)va_arg(ap, char *), 1, width, fp);

                if (r == 0) {
                    goto input_failure;
                }
                nread += r;
                nassigned++;
            }
            break;

        case CT_CCL:
            /* a character class, not empty (NOSKIP) */
            if (width == 0) {
                width = ~0; /* no limit */
            }
            /* only what is in the class */
            if (flags & SUPPRESS) {
                n = 0;
                while (ccltab[*fp->_p]) {
                    n++, fp->_r--, fp->_p++;
                    if (--width == 0) {
                        break;
                    }
                    if (BufferEmpty) {
                        if (n == 0) {
                            goto input_failure;
                        }
                        break;
                    }
                }
                if (n == 0) {
                    goto match_failure;
                }
            } else {
                p0 = p = va_arg(ap, char *);
                while (ccltab[*fp->_p]) {
                    fp->_r--;
                    *p++ = *fp->_p++;
                    if (--width == 0) {
                        break;
                    }
                    if (BufferEmpty) {
                        if (p == p0) {
                            goto input_failure;
                        }
                        break;
                    }
                }
                n = p - p0;
                if (n == 0) {
                    goto match_failure;
                }
                *p = 0;
                nassigned++;
            }
            nread += n;
            break;

        case CT_STRING:
            /* as CCL, but it may be empty, and not NOSKIP */
            if (width == 0) {
                width = ~0;
            }
            if (flags & SUPPRESS) {
                n = 0;
                while (!isspace(*fp->_p)) {
                    n++, fp->_r--, fp->_p++;
                    if (--width == 0) {
                        break;
                    }
                    if (BufferEmpty) {
                        break;
                    }
                }
                nread += n;
            } else {
                p0 = p = va_arg(ap, char *);
                while (!isspace(*fp->_p)) {
                    fp->_r--;
                    *p++ = *fp->_p++;
                    if (--width == 0) {
                        break;
                    }
                    if (BufferEmpty) {
                        break;
                    }
                }
                *p = 0;
                nread += p - p0;
                nassigned++;
            }
            continue;

        case CT_INT:
            /* an integer, as strtol or strtoul reads it (width is unsigned, so one test does) */
            if (--width > sizeof(buf) - 2) {
                width = sizeof(buf) - 2;
            }
            width++;
            flags |= SIGNOK | NDIGITS | NZDIGITS;
            for (p = buf; width; width--) {
                c = *fp->_p;
                /* goto ok if c is part of the number */
                switch (c) {
                /* 0 is always allowed but special: with only signs read (base 0 for %i), it makes the base 8 and
                   allows 0x; before any zero, it leaves the prefix allowed (a nonzero digit disallows it) */
                case '0':
                    if (base == 0) {
                        base = 8;
                        flags |= PFXOK;
                    }
                    if (flags & NZDIGITS) {
                        flags &= ~(SIGNOK | NZDIGITS | NDIGITS);
                    } else {
                        flags &= ~(SIGNOK | PFXOK | NDIGITS);
                    }
                    goto ok;

                /* 1 to 7 always */
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                    base = basefix[base];
                    flags &= ~(SIGNOK | PFXOK | NDIGITS);
                    goto ok;

                /* 8 and 9 in decimal or hex */
                case '8':
                case '9':
                    base = basefix[base];
                    if (base <= 8) {
                        break; /* not here */
                    }
                    flags &= ~(SIGNOK | PFXOK | NDIGITS);
                    goto ok;

                /* letters in hex */
                case 'A':
                case 'B':
                case 'C':
                case 'D':
                case 'E':
                case 'F':
                case 'a':
                case 'b':
                case 'c':
                case 'd':
                case 'e':
                case 'f':
                    /* the base needs no fixing */
                    if (base <= 10) {
                        break; /* not here */
                    }
                    flags &= ~(SIGNOK | PFXOK | NDIGITS);
                    goto ok;

                /* a sign first only */
                case '+':
                case '-':
                    if (flags & SIGNOK) {
                        flags &= ~SIGNOK;
                        goto ok;
                    }
                    break;

                /* x second, if still allowed */
                case 'x':
                case 'X':
                    if (flags & PFXOK && p == buf + 1) {
                        base = 16; /* for %i */
                        flags &= ~PFXOK;
                        goto ok;
                    }
                    break;
                }

                /* c is not part of a number: the digits end */
                break;
            ok:
                /* c kept, and the next looked at */
                *p++ = c;
                if (--fp->_r > 0) {
                    fp->_p++;
                } else if (__srefill(fp)) {
                    break; /* EOF */
                }
            }

            /* Only a sign is no good: it is pushed back. An x at the end was [sign] 0 x: the x is pushed back
               and it is read as [sign] 0. */
            if (flags & NDIGITS) {
                if (p > buf) {
                    (void)ungetc(*(char *)--p, fp);
                }
                goto match_failure;
            }
            c = ((char *)p)[-1];
            if (c == 'x' || c == 'X') {
                --p;
                ungetc(c, fp);
            }
            if ((flags & SUPPRESS) == 0) {
                unsigned long res;

                *p = 0;
                res = (*ccfn)(buf, (char **)0, base);
                if (flags & POINTER) {
                    *(va_arg(ap, void **)) = (void *)(unsigned int)res;
                } else if (flags & SHORT) {
                    sp = va_arg(ap, short *);
                    *sp = res;
                } else if (flags & LONG) {
                    lp = va_arg(ap, long *);
                    *lp = res;
                } else {
                    ip = va_arg(ap, int *);
                    *ip = res;
                }
                nassigned++;
            }
            nread += p - buf;
            break;

        case CT_FLOAT: {
            /* A float, as strtod reads it, exact however many leading zeros there are (ANSI C sets no limit): they
               are counted, not kept. */
            long leading_zeroes;
            long zeroes, exp_adjust;
            char *exp_start;

            if (--width > sizeof(buf) - 2) {
                width = sizeof(buf) - 2;
            }
            width++;
            flags |= SIGNOK | NDIGITS | DPTOK | EXPOK;
            zeroes = 0;
            exp_adjust = 0;
            for (p = buf; width;) {
                c = *fp->_p;
                /* as for integers, but simpler */
                switch (c) {
                case '0':
                    if (flags & NDIGITS) {
                        flags &= ~SIGNOK;
                        zeroes++;
                        goto fskip;
                    }
                    /* fall through */
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    flags &= ~(SIGNOK | NDIGITS);
                    goto fok;

                case '+':
                case '-':
                    if (flags & SIGNOK) {
                        flags &= ~SIGNOK;
                        goto fok;
                    }
                    break;
                case '.':
                    if (flags & DPTOK) {
                        flags &= ~(SIGNOK | DPTOK);
                        leading_zeroes = zeroes;
                        goto fok;
                    }
                    break;
                case 'e':
                case 'E':
                    /* an exponent only after digits */
                    if ((flags & (NDIGITS | EXPOK)) == EXPOK || ((flags & EXPOK) && zeroes)) {
                        if (!(flags & DPTOK)) {
                            exp_adjust = zeroes - leading_zeroes;
                            exp_start = p;
                        }
                        flags = (flags & ~(EXPOK | DPTOK)) | SIGNOK | NDIGITS;
                        zeroes = 0;
                        goto fok;
                    }
                    break;
                }
                break;
            fok:
                *p++ = c;
                width--;
            fskip:
                ++nread;
                if (--fp->_r > 0) {
                    fp->_p++;
                } else if (__srefill(fp)) {
                    break; /* EOF */
                }
            }
            if (zeroes) {
                flags &= ~NDIGITS;
            }

            /* No digits: either the exponent's are missing (the exponent is pushed back) or all are, after a
               sign or point. */
            if (flags & NDIGITS) {
                if (flags & EXPOK) {
                    /* no digits at all */
                    while (p > buf) {
                        ungetc(*(char *)--p, fp);
                        --nread;
                    }
                    goto match_failure;
                }
                /* only a bad exponent (e and perhaps a sign) */
                c = *(char *)--p;
                --nread;
                if (c != 'e' && c != 'E') {
                    (void)ungetc(c, fp); /* the sign */
                    c = *(char *)--p;
                    --nread;
                }
                (void)ungetc(c, fp);
            }
            if ((flags & SUPPRESS) == 0) {
                double res;
                long new_exp;

                *p = 0;
                if ((flags & (DPTOK | EXPOK)) == EXPOK) {
                    exp_adjust = zeroes - leading_zeroes;
                    new_exp = -exp_adjust;
                    exp_start = p;
                } else if (exp_adjust) {
                    new_exp = atol(exp_start + 1) - exp_adjust;
                }
                if (exp_adjust) {
                    /* digits off the end, if the new exponent might not fit */
                    if (exp_start >= buf + sizeof(buf) - MAX_LONG_LEN) {
                        exp_start = buf + sizeof(buf) - MAX_LONG_LEN - 1;
                    }
                    sprintf(exp_start, "e%ld", new_exp);
                }
                res = atof(buf);
                if (flags & LONG) {
                    dp = va_arg(ap, double *);
                    *dp = res;
                } else if (flags & LONGDBL) {
                    ldp = va_arg(ap, long double *);
                    *ldp = res;
                } else {
                    flp = va_arg(ap, float *);
                    *flp = res;
                }
                nassigned++;
            }
            break;
        }
        }
    }
input_failure:
    return nassigned ? nassigned : -1;
match_failure:
    return nassigned;
}

/* The scanset at fmt (after the [) in tab: 1 for each character in it. The character after the ] returned. */
char *__sccl(char *tab, char *fmt)
{
    int c, n, v;

    /* the whole table cleared */
    c = *fmt++; /* a first ^ negates the set */
    if (c == '^') {
        v = 1;      /* all in */
        c = *fmt++; /* the new first */
    } else {
        v = 0; /* all out */
    }
    for (n = 0; n < 256; n++) {
        tab[n] = v;
    }
    if (c == 0) {
        return fmt - 1; /* the format ended before the ] */
    }

    /* Those in the set flipped. The first may be ] (or -) and the last may be -, not special. */
    v = 1 - v;
    for (;;) {
        tab[c] = v; /* c taken */
    doswitch:
        n = *fmt++; /* and the next looked at */
        switch (n) {
        case 0: /* the format ended too soon */
            return fmt - 1;

        case '-':
            /* [01+-] is 0, 1, + and -, but [a-zA-Z0-9] is for the implementation to define. As V7 Unix's scanf,
               a-z is a range unless what follows the - is the ] (as ANSI requires) or not above c (a-a is a, -
               and a). */
            n = *fmt;
            if (n == ']' || n < c) {
                c = '-';
                break; /* back to the for */
            }
            fmt++;
            do { /* the range */
                tab[++c] = v;
            } while (c < n);
            /* and as V7's (which the standard allows), [a-c-e] is a to e */
            goto doswitch;

        case ']': /* the set's end */
            return fmt;

        default: /* another character */
            c = n;
            break;
        }
    }
}
