/* newlib's mprec.h (David M. Gay's): the big integers its float conversions use, and the IEEE double's fields
   (little-endian). */
#ifndef MPREC_H
#define MPREC_H

#include "reent.h"

/* float.h's, for the double */
#define FLT_RADIX 2
#define FLT_ROUNDS 0 /* toward zero, as the EE's FPU rounds */
#define DBL_DIG 15
#define DBL_MAX_EXP 1024
#define DBL_MAX_10_EXP 308

typedef struct _Bigint _Bigint;

/* a double's words: word0 has the sign, exponent and high fraction */
union double_union {
    double d;
    unsigned int i[2];
};
#define word0(x) (x.i[1])
#define word1(x) (x.i[0])

/* two halfwords stored, the high one first, and a moved on */
#define Storeinc(a, b, c)                    \
    (((unsigned short *)a)[1] = (unsigned short)b, \
     ((unsigned short *)a)[0] = (unsigned short)c, a++)

#define Exp_shift 20
#define Exp_shift1 20
#define Exp_msk1 ((unsigned int)0x100000L)
#define Exp_msk11 ((unsigned int)0x100000L)
#define Exp_mask ((unsigned int)0x7ff00000L)
#define P 53
#define Bias 1023
#define IEEE_Arith
#define Emin (-1022)
#define Exp_1 ((unsigned int)0x3ff00000L)
#define Exp_11 ((unsigned int)0x3ff00000L)
#define Ebits 11
#define Frac_mask ((unsigned int)0xfffffL)
#define Frac_mask1 ((unsigned int)0xfffffL)
#define Ten_pmax 22
#define Bletch 0x10
#define Bndry_mask ((unsigned int)0xfffffL)
#define Bndry_mask1 ((unsigned int)0xfffffL)
#define LSB 1
#define Sign_bit ((unsigned int)0x80000000L)
#define Log2P 1
#define Tiny0 0
#define Tiny1 1
#define Quick_max 14
#define Int_max 14
#define Infinite(x) (word0(x) == ((unsigned int)0x7ff00000L)) /* enough of a test for here */

#define Big0 (Frac_mask1 | Exp_msk1 * (DBL_MAX_EXP + Bias - 1))
#define Big1 ((unsigned int)0xffffffffL)

_Bigint *_Balloc(struct _reent *p, int k);
void _Bfree(struct _reent *p, _Bigint *v);
_Bigint *_multadd(struct _reent *p, _Bigint *b, int m, int a);
_Bigint *_s2b(struct _reent *p, const char *s, int nd0, int nd, unsigned int y9);
int _hi0bits(unsigned int x);
int _lo0bits(unsigned int *y);
_Bigint *_i2b(struct _reent *p, int i);
_Bigint *_multiply(struct _reent *p, _Bigint *a, _Bigint *b);
_Bigint *_pow5mult(struct _reent *p, _Bigint *b, int k);
_Bigint *_lshift(struct _reent *p, _Bigint *b, int k);
int __mcmp(_Bigint *a, _Bigint *b);
_Bigint *__mdiff(struct _reent *p, _Bigint *a, _Bigint *b);
double _ulp(double x);
double _b2d(_Bigint *a, int *e);
_Bigint *_d2b(struct _reent *p, double d, int *e, int *bits);
double _ratio(_Bigint *a, _Bigint *b);
double _mprec_log10(int dig);
char *_dtoa_r(struct _reent *ptr, double d, int mode, int ndigits, int *decpt, int *sign, char **rve);

/* y's value and sign copied to x */
#define Bcopy(x, y) memcpy((char *)&x->_sign, (char *)&y->_sign, y->_wds * sizeof(int) + 2 * sizeof(int))

#define n_bigtens 5
extern const double __mprec_tinytens[];
extern const double __mprec_bigtens[];
extern const double __mprec_tens[];

#endif
