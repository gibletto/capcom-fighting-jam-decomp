/* newlib's strtod.c (David M. Gay's): a string's number as the double nearest it, got from a double approximation
   by Bigint arithmetic. */
#include "string.h"
#include "math.h"
#include "errno.h"
#include "mprec.h"

double _strtod_r(struct _reent *ptr, const char *s00, char **se)
{
    int bb2, bb5, bbe, bd2, bd5, bbbits, bs2, c, dsign, e1, esign, i, j, k, nd, nd0, nf, nz, nz0, sign;
    long e;
    const char *s, *s0, *s1;
    double aadj, aadj1, adj;
    long L;
    unsigned long z;
    unsigned int y;
    union double_union rv, rv0;
    _Bigint *bb, *bb1, *bd, *bd0, *bs, *delta;

    sign = nz0 = nz = 0;
    rv.d = 0.;
    for (s = s00;; s++) {
        switch (*s) {
        case '-':
            sign = 1;
            /* fall through */
        case '+':
            if (*++s) {
                goto break2;
            }
            /* fall through */
        case 0:
            s = s00;
            goto ret;
        case '\t':
        case '\n':
        case '\v':
        case '\f':
        case '\r':
        case ' ':
            continue;
        default:
            goto break2;
        }
    }
break2:
    if (*s == '0') {
        nz0 = 1;
        while (*++s == '0') {
        }
        if (!*s) {
            goto ret;
        }
    }
    s0 = s;
    y = z = 0;
    for (nd = nf = 0; (c = *s) >= '0' && c <= '9'; nd++, s++) {
        if (nd < 9) {
            y = 10 * y + c - '0';
        } else if (nd < 16) {
            z = 10 * z + c - '0';
        }
    }
    nd0 = nd;
    if (c == '.') {
        c = *++s;
        if (!nd) {
            for (; c == '0'; c = *++s) {
                nz++;
            }
            if (c > '0' && c <= '9') {
                s0 = s;
                nf += nz;
                nz = 0;
                goto have_dig;
            }
            goto dig_done;
        }
        for (; c >= '0' && c <= '9'; c = *++s) {
        have_dig:
            nz++;
            if (c -= '0') {
                nf += nz;
                for (i = 1; i < nz; i++) {
                    if (nd++ < 9) {
                        y *= 10;
                    } else if (nd <= DBL_DIG + 1) {
                        z *= 10;
                    }
                }
                if (nd++ < 9) {
                    y = 10 * y + c;
                } else if (nd <= DBL_DIG + 1) {
                    z = 10 * z + c;
                }
                nz = 0;
            }
        }
    }
dig_done:
    e = 0;
    if (c == 'e' || c == 'E') {
        if (!nd && !nz && !nz0) {
            s = s00;
            goto ret;
        }
        s00 = s;
        esign = 0;
        switch (c = *++s) {
        case '-':
            esign = 1;
        case '+':
            c = *++s;
        }
        if (c >= '0' && c <= '9') {
            while (c == '0') {
                c = *++s;
            }
            if (c > '0' && c <= '9') {
                e = c - '0';
                s1 = s;
                while ((c = *++s) >= '0' && c <= '9') {
                    e = 10 * e + c - '0';
                }
                if (s - s1 > 8) {
                    /* an exponent so big that e might overflow */
                    e = 9999999L;
                }
                if (esign) {
                    e = -e;
                }
            } else {
                e = 0;
            }
        } else {
            s = s00;
        }
    }
    if (!nd) {
        if (!nz && !nz0) {
            s = s00;
        }
        goto ret;
    }
    e1 = e -= nf;

    /* the number is the nd0 digits at s0, a point, then nd - nd0 more digits, times 10^e */

    if (!nd0) {
        nd0 = nd;
    }
    k = nd < DBL_DIG + 1 ? nd : DBL_DIG + 1;
    rv.d = y;
    if (k > 9) {
        rv.d = __mprec_tens[k - 9] * rv.d + z;
    }
    bd0 = 0;
    if (nd <= DBL_DIG && FLT_ROUNDS == 1) {
        if (!e) {
            goto ret;
        }
        if (e > 0) {
            if (e <= Ten_pmax) {
                rv.d *= __mprec_tens[e];
                goto ret;
            }
            i = DBL_DIG - nd;
            if (e <= Ten_pmax + i) {
                /* a cleverer test would let bigger i through */
                e -= i;
                rv.d *= __mprec_tens[i];
                rv.d *= __mprec_tens[e];
                goto ret;
            }
        } else if (e >= -Ten_pmax) {
            rv.d /= __mprec_tens[-e];
            goto ret;
        }
    }
    e1 += nd - k;

    /* the first approximation, rv.d * 10^e1 */

    if (e1 > 0) {
        if ((i = e1 & 15) != 0) {
            rv.d *= __mprec_tens[i];
        }
        if (e1 &= ~15) {
            if (e1 > DBL_MAX_10_EXP) {
            ovfl:
                ptr->_errno = ERANGE;
                rv.d = HUGE_VAL;
                if (bd0) {
                    goto retfree;
                }
                goto ret;
            }
            if (e1 >>= 4) {
                for (j = 0; e1 > 1; j++, e1 >>= 1) {
                    if (e1 & 1) {
                        rv.d *= __mprec_bigtens[j];
                    }
                }
                /* the last multiplication could overflow */
                word0(rv) -= P * Exp_msk1;
                rv.d *= __mprec_bigtens[j];
                if ((z = word0(rv) & Exp_mask) > Exp_msk1 * (DBL_MAX_EXP + Bias - P)) {
                    goto ovfl;
                }
                if (z > Exp_msk1 * (DBL_MAX_EXP + Bias - 1 - P)) {
                    /* the biggest double (DBL_MAX can't be trusted) */
                    word0(rv) = Big0;
                    word1(rv) = Big1;
                } else {
                    word0(rv) += P * Exp_msk1;
                }
            }
        }
    } else if (e1 < 0) {
        e1 = -e1;
        if ((i = e1 & 15) != 0) {
            rv.d /= __mprec_tens[i];
        }
        if (e1 &= ~15) {
            e1 >>= 4;
            if (e1 >= 1 << n_bigtens) {
                goto undfl;
            }
            for (j = 0; e1 > 1; j++, e1 >>= 1) {
                if (e1 & 1) {
                    rv.d *= __mprec_tinytens[j];
                }
            }
            /* the last multiplication could underflow */
            rv0.d = rv.d;
            rv.d *= __mprec_tinytens[j];
            if (!rv.d) {
                rv.d = 2. * rv0.d;
                rv.d *= __mprec_tinytens[j];
                if (!rv.d) {
                undfl:
                    rv.d = 0.;
                    ptr->_errno = ERANGE;
                    if (bd0) {
                        goto retfree;
                    }
                    goto ret;
                }
                word0(rv) = Tiny0;
                word1(rv) = Tiny1;
                /* put right below */
            }
        }
    }

    /* rv put right: the digits in bd, the true value bd * 10^e */

    bd0 = _s2b(ptr, s0, nd0, nd, y);

    for (;;) {
        bd = _Balloc(ptr, bd0->_k);
        Bcopy(bd, bd0);
        bb = _d2b(ptr, rv.d, &bbe, &bbbits); /* rv.d = bb * 2^bbe */
        bs = _i2b(ptr, 1);

        if (e >= 0) {
            bb2 = bb5 = 0;
            bd2 = bd5 = e;
        } else {
            bb2 = bb5 = -e;
            bd2 = bd5 = 0;
        }
        if (bbe >= 0) {
            bb2 += bbe;
        } else {
            bd2 -= bbe;
        }
        bs2 = bb2;
        i = bbe + bbbits - 1; /* logb(rv.d) */
        if (i < Emin) { /* denormal */
            j = bbe + (P - Emin);
        } else {
            j = P + 1 - bbbits;
        }
        bb2 += j;
        bd2 += j;
        i = bb2 < bd2 ? bb2 : bd2;
        if (i > bs2) {
            i = bs2;
        }
        if (i > 0) {
            bb2 -= i;
            bd2 -= i;
            bs2 -= i;
        }
        if (bb5 > 0) {
            bs = _pow5mult(ptr, bs, bb5);
            bb1 = _multiply(ptr, bs, bb);
            _Bfree(ptr, bb);
            bb = bb1;
        }
        if (bb2 > 0) {
            bb = _lshift(ptr, bb, bb2);
        }
        if (bd5 > 0) {
            bd = _pow5mult(ptr, bd, bd5);
        }
        if (bd2 > 0) {
            bd = _lshift(ptr, bd, bd2);
        }
        if (bs2 > 0) {
            bs = _lshift(ptr, bs, bs2);
        }
        delta = __mdiff(ptr, bb, bd);
        dsign = delta->_sign;
        delta->_sign = 0;
        i = __mcmp(delta, bs);
        if (i < 0) {
            /* under half an ulp out, unless the fraction is a power of two */
            if (dsign || word1(rv) || word0(rv) & Bndry_mask) {
                break;
            }
            delta = _lshift(ptr, delta, Log2P);
            if (__mcmp(delta, bs) > 0) {
                goto drop_down;
            }
            break;
        }
        if (i == 0) {
            /* exactly half way */
            if (dsign) {
                if ((word0(rv) & Bndry_mask1) == Bndry_mask1 && word1(rv) == 0xffffffff) {
                    /* on a boundary: the exponent up */
                    word0(rv) = (word0(rv) & Exp_mask) + Exp_msk1;
                    word1(rv) = 0;
                    break;
                }
            } else if (!(word0(rv) & Bndry_mask) && !word1(rv)) {
            drop_down:
                /* on a boundary: the exponent down */
                L = (word0(rv) & Exp_mask) - Exp_msk1;
                word0(rv) = L | Bndry_mask1;
                word1(rv) = 0xffffffff;
                break;
            }
            if (!(word1(rv) & LSB)) {
                break;
            }
            if (dsign) {
                rv.d += _ulp(rv.d);
            } else {
                rv.d -= _ulp(rv.d);
                if (!rv.d) {
                    goto undfl;
                }
            }
            break;
        }
        if ((aadj = _ratio(delta, bs)) <= 2.) {
            if (dsign) {
                aadj = aadj1 = 1.;
            } else if (word1(rv) || word0(rv) & Bndry_mask) {
                if (word1(rv) == Tiny1 && !word0(rv)) {
                    goto undfl;
                }
                aadj = 1.;
                aadj1 = -1.;
            } else {
                /* to be rounded down to a power of FLT_RADIX */
                if (aadj < 2. / FLT_RADIX) {
                    aadj = 1. / FLT_RADIX;
                } else {
                    aadj *= 0.5;
                }
                aadj1 = -aadj;
            }
        } else {
            aadj *= 0.5;
            aadj1 = dsign ? aadj : -aadj;
            if (FLT_ROUNDS == 0) {
                aadj1 += 0.5;
            }
        }
        y = word0(rv) & Exp_mask;

        /* overflow */
        if (y == Exp_msk1 * (DBL_MAX_EXP + Bias - 1)) {
            rv0.d = rv.d;
            word0(rv) -= P * Exp_msk1;
            adj = aadj1 * _ulp(rv.d);
            rv.d += adj;
            if ((word0(rv) & Exp_mask) >= Exp_msk1 * (DBL_MAX_EXP + Bias - P)) {
                if (word0(rv0) == Big0 && word1(rv0) == Big1) {
                    goto ovfl;
                }
                word0(rv) = Big0;
                word1(rv) = Big1;
                goto cont;
            } else {
                word0(rv) += P * Exp_msk1;
            }
        } else {
            /* adj such that IEEE rounding of rv.d + adj is right in some half-way cases: if
               rv.d * ulp(rv.d) is denormal (y <= (P - 1) * Exp_msk1), aadj is put right for the bits lost to
               that (1.2e-307, say) */
            if (y <= (P - 1) * Exp_msk1 && aadj >= 1.) {
                aadj1 = (double)(int)(aadj + 0.5);
                if (!dsign) {
                    aadj1 = -aadj1;
                }
            }
            adj = aadj1 * _ulp(rv.d);
            rv.d += adj;
        }
        z = word0(rv) & Exp_mask;
        if (y == z) {
            /* done? (the tolerances are safe ones) */
            L = aadj;
            aadj -= L;
            if (dsign || word1(rv) || word0(rv) & Bndry_mask) {
                if (aadj < .4999999 || aadj > .5000001) {
                    break;
                }
            } else if (aadj < .4999999 / FLT_RADIX) {
                break;
            }
        }
    cont:
        _Bfree(ptr, bb);
        _Bfree(ptr, bd);
        _Bfree(ptr, bs);
        _Bfree(ptr, delta);
    }
retfree:
    _Bfree(ptr, bb);
    _Bfree(ptr, bd);
    _Bfree(ptr, bs);
    _Bfree(ptr, bd0);
    _Bfree(ptr, delta);
ret:
    if (se) {
        *se = (char *)s;
    }
    return sign ? -rv.d : rv.d;
}

double strtod(const char *s00, char **se)
{
    return _strtod_r(_REENT, s00, se);
}

float strtodf(const char *s00, char **se)
{
    return strtod(s00, se);
}
