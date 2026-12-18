/* newlib's fdlibm.h: the IEEE word access its maths routines use, and their internal entry points. */
#ifndef FDLIBM_H
#define FDLIBM_H

#include "math.h"

/* The EE's single-precision floats: the largest exponent is a normal number (no Inf or NaN), and there are no
   denormals (_FLT_LARGEST_EXPONENT_IS_NORMAL and _FLT_NO_DENORMALS). x is a float's word without its sign. */
#define FLT_UWORD_IS_FINITE(x) 1
#define FLT_UWORD_IS_NAN(x) 0
#define FLT_UWORD_IS_INFINITE(x) 0
#define FLT_UWORD_MAX 0x7fffffff
#define FLT_UWORD_EXP_MAX 0x43010000
#define FLT_UWORD_LOG_MAX 0x42b2d4fc
#define FLT_UWORD_LOG_2MAX 0x42b437e0
#define FLT_UWORD_HALF_MAX (FLT_UWORD_MAX - (1 << 23))
#define FLT_LARGEST_EXP (FLT_UWORD_MAX >> 23) /* the largest biased exponent of a finite float */
#define FLT_UWORD_IS_ZERO(x) ((x) < 0x00800000L)
#define FLT_UWORD_IS_SUBNORMAL(x) 0
#define FLT_UWORD_MIN 0x00800000
#define FLT_UWORD_EXP_MIN 0x42fc0000
#define FLT_UWORD_LOG_MIN 0x42aeac50
#define FLT_SMALLEST_EXP 1 /* the smallest float's exponent, unbiased */

/* a double and its two 32-bit words, little-endian */
typedef union {
    double value;
    struct {
        unsigned int lsw;
        unsigned int msw;
    } parts;
} ieee_double_shape_type;

/* a float and its 32-bit word */
typedef union {
    float value;
    unsigned int word;
} ieee_float_shape_type;

#define EXTRACT_WORDS(ix0, ix1, d)  \
    do {                            \
        ieee_double_shape_type ew_u; \
        ew_u.value = (d);           \
        (ix0) = ew_u.parts.msw;     \
        (ix1) = ew_u.parts.lsw;     \
    } while (0)

#define GET_HIGH_WORD(i, d)         \
    do {                            \
        ieee_double_shape_type gh_u; \
        gh_u.value = (d);           \
        (i) = gh_u.parts.msw;       \
    } while (0)

#define GET_LOW_WORD(i, d)          \
    do {                            \
        ieee_double_shape_type gl_u; \
        gl_u.value = (d);           \
        (i) = gl_u.parts.lsw;       \
    } while (0)

#define INSERT_WORDS(d, ix0, ix1)   \
    do {                            \
        ieee_double_shape_type iw_u; \
        iw_u.parts.msw = (ix0);     \
        iw_u.parts.lsw = (ix1);     \
        (d) = iw_u.value;           \
    } while (0)

#define SET_HIGH_WORD(d, v)         \
    do {                            \
        ieee_double_shape_type sh_u; \
        sh_u.value = (d);           \
        sh_u.parts.msw = (v);       \
        (d) = sh_u.value;           \
    } while (0)

#define SET_LOW_WORD(d, v)          \
    do {                            \
        ieee_double_shape_type sl_u; \
        sl_u.value = (d);           \
        sl_u.parts.lsw = (v);       \
        (d) = sl_u.value;           \
    } while (0)

#define GET_FLOAT_WORD(i, d)        \
    do {                            \
        ieee_float_shape_type gf_u; \
        gf_u.value = (d);           \
        (i) = gf_u.word;            \
    } while (0)

#define SET_FLOAT_WORD(d, i)        \
    do {                            \
        ieee_float_shape_type sf_u; \
        sf_u.word = (i);            \
        (d) = sf_u.value;           \
    } while (0)

double __ieee754_sqrt(double x);
double __ieee754_log(double x);
double __ieee754_atan2(double y, double x);
float __ieee754_sqrtf(float x);
int __ieee754_rem_pio2f(float x, float *y);
float __kernel_sinf(float x, float y, int iy);
float __kernel_cosf(float x, float y);
float __kernel_tanf(float x, float y, int iy);
int __kernel_rem_pio2f(float *x, float *y, int e0, int nx, int prec, const int *ipio2);

#endif
