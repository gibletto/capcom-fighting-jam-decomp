/* gcc's fp-bit.c, __thenan_df: the NaN the double routines return. */
#include "fp-bit.h"

const fp_number_type __thenan_df = {CLASS_SNAN, 0, 0, {0}};
