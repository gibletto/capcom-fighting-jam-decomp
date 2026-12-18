/* gcc's fp-bit.c in SCE's build: floats (FLOAT defined) or doubles done in software, each unpacked into a class, a
   sign, an unbiased exponent and a fraction with its implicit 1 and guard bits below. Each routine is built from it
   on its own, under US_SOFTWARE_GOFAST's names (dpadd, dpmul, litodp...). SCE's build drops the denormals and the
   rounding: a number is truncated to its bits, and one too small for them is 0. Its floats are the EE's: no NaNs or
   infinities, and an exponent of 255 is a number. */
#ifndef FP_BIT_H
#define FP_BIT_H

#ifdef FLOAT
#define NGARDS 7L
#define EXPBITS 8
#define EXPBIAS 127
#define FRACBITS 23
#define EXPMAX (0xff)
#define FRAC_NBITS 32
#define pack_d __pack_f
#define unpack_d __unpack_f
typedef unsigned int fractype;
typedef unsigned short halffractype;
typedef float FLO_type;
typedef int intfrac;
#else
#define NGARDS 8L
#define EXPBITS 11
#define EXPBIAS 1023
#define FRACBITS 52
#define EXPMAX (0x7ff)
#define QUIET_NAN 0x8000000000000L
#define FRAC_NBITS 64
#define FRACHIGH 0x8000000000000000L
#define pack_d __pack_d
#define unpack_d __unpack_d
typedef unsigned long fractype;
typedef unsigned int halffractype;
typedef double FLO_type;
typedef long intfrac;
#endif

#define NORMAL_EXPMIN (-(EXPBIAS) + 1)
#define IMPLICIT_1 ((fractype)1 << (FRACBITS + NGARDS))
#define IMPLICIT_2 ((fractype)1 << (FRACBITS + 1 + NGARDS))

typedef enum {
    CLASS_SNAN,
    CLASS_QNAN,
    CLASS_ZERO,
    CLASS_NUMBER,
    CLASS_INFINITY
} fp_class_type;

/* a number unpacked */
typedef struct {
    fp_class_type class;
    unsigned int sign;
    int normal_exp;
    union {
        fractype ll;
        halffractype l[2];
    } fraction;
} fp_number_type;

/* a number packed, and its fields */
typedef union {
    FLO_type value;
    fractype value_raw;
    struct {
        fractype fraction : FRACBITS;
        unsigned int exp : EXPBITS;
        unsigned int sign : 1;
    } bits;
} FLO_union_type;

/* a fraction shifted right, its lowest bit kept sticky */
#define LSHIFT(a)                   \
    {                               \
        a = (a & 1) | (a >> 1);     \
    }

#define MAX_SI_INT ((int)((unsigned)(~0) >> 1))
#define MAX_USI_INT ((unsigned int)~0)

/* the bits between a float's fraction and a double's, guard bits included */
#define F_D_BITOFF (52 + 8 - (23 + 7))

FLO_type pack_d(fp_number_type *src);
void unpack_d(FLO_union_type *src, fp_number_type *dst);
int __fpcmp_parts_d(fp_number_type *a, fp_number_type *b);
float __make_fp(fp_class_type class, unsigned int sign, int exp, unsigned int frac);
double __make_dp(fp_class_type class, unsigned int sign, int exp, unsigned long frac);

#ifndef FLOAT
/* the NaN the double routines return */
extern const fp_number_type __thenan_df;

static inline fp_number_type *nan(void)
{
    return (fp_number_type *)(&__thenan_df);
}

static inline int isnan(fp_number_type *x)
{
    return x->class == CLASS_SNAN || x->class == CLASS_QNAN;
}

static inline int isinf(fp_number_type *x)
{
    return x->class == CLASS_INFINITY;
}
#endif

static inline int iszero(fp_number_type *x)
{
    return x->class == CLASS_ZERO;
}

#endif
