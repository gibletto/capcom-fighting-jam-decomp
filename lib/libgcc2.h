/* gcc's libgcc2.c: what its routines share. Each is built from it on its own; they work on a 64-bit long as two
   32-bit halves. */
#ifndef LIBGCC2_H
#define LIBGCC2_H

struct DIstruct {
    int low, high;
};

/* a long, and its halves */
typedef union {
    struct DIstruct s;
    long ll;
} DIunion;

/* longlong.h's: the 64-bit product of two 32-bit unsigned ints, as its halves, and as a long */
#define umul_ppmm(w1, w0, u, v)                                                                        \
    __asm__("multu %2,%3" : "=l"((unsigned int)(w0)), "=h"((unsigned int)(w1)) : "d"((unsigned int)(u)), \
            "d"((unsigned int)(v)))
#define __umulsidi3(u, v)                       \
    ({                                          \
        DIunion __w;                            \
        umul_ppmm(__w.s.high, __w.s.low, u, v); \
        __w.ll;                                 \
    })

long __fixunssfdi(float a);
long __fixunsdfdi(double a);

#endif
