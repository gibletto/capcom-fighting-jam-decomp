/* The EE's 128-bit integer, as Sony's eetypes.h has it. */
#ifndef EETYPES_H
#define EETYPES_H

#ifdef HOST_PORT
#if __BITINT_MAXWIDTH__ >= 128
/* a host's 128-bit integer, aligned as the EE's */
typedef signed _BitInt(128) long128 __attribute__((aligned(16)));
#else
/* a host without one: four words */
typedef struct {
    unsigned int w[4];
} __attribute__((aligned(16))) long128;
#endif
#else
typedef int long128 __attribute__((mode(TI)));
#endif

#endif
