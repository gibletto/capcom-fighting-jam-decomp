/*
 * fl_asm.c  The foundation library's memory moves (acrsdk/ps2/flps2asm.s) in C: a quadword (or word) at a time,
 * forward, as the EE's loops go, so overlapping moves come out the same. The EE's loops run at least once; a count
 * of 0 (2^32 there) is logged and does nothing.
 */

#include <ctype.h>

#include "decomp.h"
#include "host.h"

static int zero_count(const char *name)
{
    host_log("%s with a count of 0", name);
    return 0;
}

void flPS2_Mem_move16_16A(void *src, void *dst, unsigned int n)
{
    const uint8_t *s = src;
    uint8_t *d = dst;

    if (n == 0) {
        zero_count("flPS2_Mem_move16_16A");
        return;
    }
    do {
        uint8_t q[16];

        memcpy(q, s, 16);
        memcpy(d, q, 16);
        s += 16;
        d += 16;
    } while (--n != 0);
}

void flPS2_Mem_move64(void *src, void *dst, unsigned int n)
{
    const uint8_t *s = src;
    uint8_t *d = dst;

    if (n == 0) {
        zero_count("flPS2_Mem_move64");
        return;
    }
    do {
        uint8_t q[64];

        memcpy(q, s, 64);
        memcpy(d, q, 64);
        s += 64;
        d += 64;
    } while (--n != 0);
}

void flPS2_Clear_Mem(void *adrs, int n)
{
    if (n == 0) {
        zero_count("flPS2_Clear_Mem");
        return;
    }
    memset(adrs, 0, (size_t)(unsigned int)n * 4);
}

void flPS2_Clear_Mem16_16A(void *adrs, int n)
{
    if (n == 0) {
        zero_count("flPS2_Clear_Mem16_16A");
        return;
    }
    memset(adrs, 0, (size_t)(unsigned int)n * 16);
}

/* newlib's, which the host's C library may lack */
char *strupr(char *s)
{
    char *p;

    for (p = s; *p; p++) {
        *p = (char)toupper((unsigned char)*p);
    }
    return s;
}
