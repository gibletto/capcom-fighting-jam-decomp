/* libgcc2.c's __udivmoddi4, which its 64-bit division routines each build in, with longlong.h's C versions of
   the 32-bit steps it divides in (the EE has no instruction for them), as gcc 2.96 has them: half-words in
   unsigned ints. */
#ifndef UDIVMODDI4_H
#define UDIVMODDI4_H

#include "libgcc2.h"

#define SI_TYPE_SIZE 32
#define __BITS4 (SI_TYPE_SIZE / 4)
#define __ll_B ((unsigned int)1 << (SI_TYPE_SIZE / 2))
#define __ll_lowpart(t) ((unsigned int)(t) & (__ll_B - 1))
#define __ll_highpart(t) ((unsigned int)(t) >> (SI_TYPE_SIZE / 2))

/* (sh,sl) = (ah,al) - (bh,bl) */
#define sub_ddmmss(sh, sl, ah, al, bh, bl)     \
    do {                                       \
        unsigned int __x;                      \
        __x = (al) - (bl);                     \
        (sh) = (ah) - (bh) - (__x > (al));     \
        (sl) = __x;                            \
    } while (0)

/* q and r of (n1,n0) / d, d normalised (its top bit set), a half-word at a time */
#define udiv_qrnnd(q, r, n1, n0, d)                       \
    do {                                                  \
        unsigned int __d1, __d0, __q1, __q0;              \
        unsigned int __r1, __r0, __m;                     \
        __d1 = __ll_highpart(d);                          \
        __d0 = __ll_lowpart(d);                           \
                                                          \
        __r1 = (n1) % __d1;                               \
        __q1 = (n1) / __d1;                               \
        __m = (unsigned int)__q1 * __d0;                  \
        __r1 = __r1 * __ll_B | __ll_highpart(n0);         \
        if (__r1 < __m) {                                 \
            __q1--, __r1 += (d);                          \
            if (__r1 >= (d)) { /* no carry into __r1 */   \
                if (__r1 < __m) {                         \
                    __q1--, __r1 += (d);                  \
                }                                         \
            }                                             \
        }                                                 \
        __r1 -= __m;                                      \
                                                          \
        __r0 = __r1 % __d1;                               \
        __q0 = __r1 / __d1;                               \
        __m = (unsigned int)__q0 * __d0;                  \
        __r0 = __r0 * __ll_B | __ll_lowpart(n0);          \
        if (__r0 < __m) {                                 \
            __q0--, __r0 += (d);                          \
            if (__r0 >= (d)) {                            \
                if (__r0 < __m) {                         \
                    __q0--, __r0 += (d);                  \
                }                                         \
            }                                             \
        }                                                 \
        __r0 -= __m;                                      \
                                                          \
        (q) = (unsigned int)__q1 * __ll_B | __q0;         \
        (r) = __r0;                                       \
    } while (0)

/* the leading zero bits of a 32-bit x, by byte, then a table */
#define count_leading_zeros(count, x)                                                     \
    do {                                                                                  \
        unsigned int __xr = (x);                                                          \
        unsigned int __a;                                                                 \
                                                                                          \
        if (SI_TYPE_SIZE <= 32) {                                                         \
            __a = __xr < ((unsigned int)1 << 2 * __BITS4)                                 \
                      ? (__xr < ((unsigned int)1 << __BITS4) ? 0 : __BITS4)               \
                      : (__xr < ((unsigned int)1 << 3 * __BITS4) ? 2 * __BITS4 : 3 * __BITS4); \
        } else {                                                                          \
            for (__a = SI_TYPE_SIZE - 8; __a > 0; __a -= 8) {                             \
                if (((__xr >> __a) & 0xff) != 0) {                                        \
                    break;                                                                \
                }                                                                         \
            }                                                                             \
        }                                                                                 \
                                                                                          \
        (count) = SI_TYPE_SIZE - (__clz_tab[__xr >> __a] + __a);                          \
    } while (0)

/* the bits a byte needs */
static const unsigned char __clz_tab[] = {
    0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

/* -u, a half at a time */
static inline long __negdi2(long u)
{
    DIunion w;
    DIunion uu;

    uu.ll = u;

    w.s.low = -uu.s.low;
    w.s.high = -uu.s.high - ((unsigned int)w.s.low > 0);

    return w.ll;
}

/* n / d, and n % d through rp unless it is 0 */
static inline unsigned long __udivmoddi4(unsigned long n, unsigned long d, unsigned long *rp)
{
    DIunion ww;
    DIunion nn, dd;
    DIunion rr;
    unsigned int d0, d1, n0, n1, n2;
    unsigned int q0, q1;
    unsigned int b, bm;

    nn.ll = n;
    dd.ll = d;

    d0 = dd.s.low;
    d1 = dd.s.high;
    n0 = nn.s.low;
    n1 = nn.s.high;

    if (d1 == 0) {
        if (d0 > n1) {
            /* 0q = nn / 0D */
            count_leading_zeros(bm, d0);
            if (bm != 0) {
                /* normalised: the denominator's top bit set */
                d0 = d0 << bm;
                n1 = (n1 << bm) | (n0 >> (SI_TYPE_SIZE - bm));
                n0 = n0 << bm;
            }
            udiv_qrnnd(q0, n0, n1, n0, d0);
            q1 = 0;
            /* the remainder is n0 >> bm */
        } else {
            /* qq = NN / 0d */
            if (d0 == 0) {
                d0 = 1 / d0; /* divide by zero, on purpose */
            }
            count_leading_zeros(bm, d0);
            if (bm == 0) {
                /* n1 >= d0 and d0's top bit is set, so n1's is, and q1 is 1. Not an optimisation: a shift by
                   SI_TYPE_SIZE is undefined. */
                n1 -= d0;
                q1 = 1;
            } else {
                /* normalised */
                b = SI_TYPE_SIZE - bm;
                d0 = d0 << bm;
                n2 = n1 >> b;
                n1 = (n1 << bm) | (n0 >> b);
                n0 = n0 << bm;
                udiv_qrnnd(q1, n1, n2, n1, d0);
            }
            /* n1 != d0... */
            udiv_qrnnd(q0, n0, n1, n0, d0);
            /* the remainder is n0 >> bm */
        }
        if (rp != 0) {
            rr.s.low = n0 >> bm;
            rr.s.high = 0;
            *rp = rr.ll;
        }
    } else {
        if (d1 > n1) {
            /* 00 = nn / DD */
            q0 = 0;
            q1 = 0;
            /* the remainder is n1n0 */
            if (rp != 0) {
                rr.s.low = n0;
                rr.s.high = n1;
                *rp = rr.ll;
            }
        } else {
            /* 0q = NN / dd */
            count_leading_zeros(bm, d1);
            if (bm == 0) {
                /* n1 >= d1 and d1's top bit is set, so n1's is, and q0 is 0 or 1. Not an optimisation. The test
                   uses n1 >= d1. */
                if (n1 > d1 || n0 >= d0) {
                    q0 = 1;
                    sub_ddmmss(n1, n0, n1, n0, d1, d0);
                } else {
                    q0 = 0;
                }
                q1 = 0;
                if (rp != 0) {
                    rr.s.low = n0;
                    rr.s.high = n1;
                    *rp = rr.ll;
                }
            } else {
                unsigned int m1, m0;
                /* normalised */
                b = SI_TYPE_SIZE - bm;
                d1 = (d1 << bm) | (d0 >> b);
                d0 = d0 << bm;
                n2 = n1 >> b;
                n1 = (n1 << bm) | (n0 >> b);
                n0 = n0 << bm;
                udiv_qrnnd(q0, n1, n2, n1, d1);
                umul_ppmm(m1, m0, q0, d0);
                if (m1 > n1 || (m1 == n1 && m0 > n0)) {
                    q0--;
                    sub_ddmmss(m1, m0, m1, m0, d1, d0);
                }
                q1 = 0;
                /* the remainder is (n1n0 - m1m0) >> bm */
                if (rp != 0) {
                    sub_ddmmss(n1, n0, n1, n0, m1, m0);
                    rr.s.low = (n1 << b) | (n0 >> bm);
                    rr.s.high = n1 >> bm;
                    *rp = rr.ll;
                }
            }
        }
    }

    ww.s.low = q0;
    ww.s.high = q1;
    return ww.ll;
}

#endif
