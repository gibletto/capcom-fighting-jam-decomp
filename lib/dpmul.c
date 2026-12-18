/* gcc's fp-bit.c, multiply for doubles: the fractions' 128-bit product, normalised and truncated. */
#include "fp-bit.h"

static inline fp_number_type *_fpmul_parts(fp_number_type *a, fp_number_type *b, fp_number_type *tmp)
{
    fractype low = 0;
    fractype high = 0;

    if (isnan(a)) {
        a->sign = a->sign != b->sign;
        return a;
    }
    if (isnan(b)) {
        b->sign = a->sign != b->sign;
        return b;
    }
    if (isinf(a)) {
        if (iszero(b)) {
            return nan();
        }
        a->sign = a->sign != b->sign;
        return a;
    }
    if (isinf(b)) {
        if (iszero(a)) {
            return nan();
        }
        b->sign = a->sign != b->sign;
        return b;
    }
    if (iszero(a)) {
        a->sign = a->sign != b->sign;
        return a;
    }
    if (iszero(b)) {
        b->sign = a->sign != b->sign;
        return b;
    }

    /* 64 by 64 bits to 128, from four 32 by 32 products */
    {
        unsigned long nl = a->fraction.ll & 0xffffffff;
        unsigned long nh = a->fraction.ll >> 32;
        unsigned long ml = b->fraction.ll & 0xffffffff;
        unsigned long mh = b->fraction.ll >> 32;
        unsigned long pp_ll = ml * nl;
        unsigned long pp_hl = mh * nl;
        unsigned long pp_lh = ml * nh;
        unsigned long pp_hh = mh * nh;
        unsigned long res2 = 0;
        unsigned long res0 = 0;
        unsigned long ps_hh__ = pp_hl + pp_lh;

        if (ps_hh__ < pp_hl) {
            res2 += 0x100000000L;
        }
        pp_hl = (ps_hh__ << 32) & 0xffffffff00000000L;
        res0 = pp_ll + pp_hl;
        if (res0 < pp_ll) {
            res2++;
        }
        res2 += ((ps_hh__ >> 32) & 0xffffffffL) + pp_hh;
        high = res2;
        low = res0;
    }

    tmp->normal_exp = a->normal_exp + b->normal_exp;
    tmp->sign = a->sign != b->sign;
    tmp->normal_exp += 4;
    while (high >= IMPLICIT_2) {
        tmp->normal_exp++;
        if (high & 1) {
            low >>= 1;
            low |= FRACHIGH;
        }
        high >>= 1;
    }
    while (high < IMPLICIT_1) {
        tmp->normal_exp--;

        high <<= 1;
        if (low & FRACHIGH) {
            high |= 1;
        }
        low <<= 1;
    }
    /* truncated: no rounding */
    tmp->fraction.ll = high;
    tmp->class = CLASS_NUMBER;
    return tmp;
}

double dpmul(double arg_a, double arg_b)
{
    fp_number_type a;
    fp_number_type b;
    fp_number_type tmp;
    fp_number_type *res;
    FLO_union_type au, bu;

    au.value = arg_a;
    bu.value = arg_b;

    unpack_d(&au, &a);
    unpack_d(&bu, &b);

    res = _fpmul_parts(&a, &b, &tmp);

    return pack_d(res);
}
