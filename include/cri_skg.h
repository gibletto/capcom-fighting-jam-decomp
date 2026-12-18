/* CRI SKG: the key that scrambles ADX data, generated from a string. Its routines and counters are static: each
   module that includes this (ADXB's, the encoder's) has its own copy. The table of primes is one, ADXB's. */
#ifndef CRI_SKG_H
#define CRI_SKG_H

#include "cri_xpt.h"
#include "stddef.h"

#define SKG_PRIM_TBL_LEN 1024

extern const Sint16 skg_prim_tbl[]; /* the 1024 primes from 16411 */

static Sint32 skg_init_count = 0;
static void (*skg_err_func)(void *obj, Char8 *msg) = NULL;
static void *skg_err_obj = NULL;

static Sint32 SKG_NopFunc(void)
{
    return 0;
}

static Sint32 SKG_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj)
{
    skg_err_func = func;
    skg_err_obj = obj;
    return 0;
}

static Sint32 SKG_CallErrFunc(Char8 *msg)
{
    if (skg_err_func != NULL) {
        skg_err_func(skg_err_obj, msg);
    }
    return 0;
}

static Sint32 SKG_Init(void)
{
    skg_init_count++;
    return 0;
}

static Sint32 SKG_Finish(void)
{
    skg_init_count--;
    return 0;
}

/* The key's three parts: each starts at its own prime, and each character of str steps it through the table. */
static Sint32 SKG_GenerateKey(Char8 *str, Sint32 len, Sint16 *k0, Sint16 *km, Sint16 *ka)
{
    Sint32 i;
    Sint16 key0;
    Sint16 keym;
    Sint16 keya;

    if (skg_init_count == 0) {
        SKG_Init();
    }
    *k0 = 0;
    *km = 0;
    *ka = 0;
    if (str == NULL && len <= 0) {
        return 0;
    }
    key0 = skg_prim_tbl[0x100];
    for (i = 0; i < len; i++) {
        key0 = skg_prim_tbl[key0 * skg_prim_tbl[str[i] + 0x80] % SKG_PRIM_TBL_LEN];
    }
    keym = skg_prim_tbl[0x200];
    for (i = 0; i < len; i++) {
        keym = skg_prim_tbl[keym * skg_prim_tbl[str[i] + 0x80] % SKG_PRIM_TBL_LEN];
    }
    keya = skg_prim_tbl[0x300];
    for (i = 0; i < len; i++) {
        keya = skg_prim_tbl[keya * skg_prim_tbl[str[i] + 0x80] % SKG_PRIM_TBL_LEN];
    }
    *k0 = key0;
    *km = keym;
    *ka = keya;
    return 0;
}

static Sint32 SKG_GetDefKey(Sint16 *k0, Sint16 *km, Sint16 *ka)
{
    if (skg_init_count == 0) {
        SKG_Init();
    }
    SKG_GenerateKey("CRI-MW", 6, k0, km, ka);
    return 0;
}

/* the key for the next block */
static Sint32 SKG_GetNextKey(Sint16 *k0, Sint16 *km, Sint16 *ka)
{
    *k0 = *k0 * *km + *ka;
    return 0;
}

#endif
