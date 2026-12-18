/* CRI SJ's memory joint: a fixed buffer read from the front, its data line all of it to begin with. */
#include "cri_sj.h"
#include "stddef.h"
#include "string.h"

#define SJMEM_MAX_OBJ 32

typedef struct {
    SJ_IF *vtbl;
    Sint32 used;
    const UUID *uuid;
    Sint32 ndata; /* bytes not yet read */
    Sint32 rpos;  /* where the next read starts */
    Sint8 *buf;
    Sint32 bsize;
    SJ_ERRFN err_func;
    void *err_obj;
} SJMEM_OBJ;

typedef SJMEM_OBJ *SJMEM;

void SJMEM_Destroy(SJMEM sjmem);
const UUID *SJMEM_GetUuid(SJMEM sjmem);
void SJMEM_Reset(SJMEM sjmem);
void SJMEM_GetChunk(SJMEM sjmem, Sint32 id, Sint32 nbyte, SJCK *ck);
void SJMEM_UngetChunk(SJMEM sjmem, Sint32 id, SJCK *ck);
void SJMEM_PutChunk(SJMEM sjmem, Sint32 id, SJCK *ck);
Sint32 SJMEM_GetNumData(SJMEM sjmem, Sint32 id);
Sint32 SJMEM_IsGetChunk(SJMEM sjmem, Sint32 id, Sint32 nbyte, Sint32 *rbyte);
void SJMEM_EntryErrFunc(SJMEM sjmem, SJ_ERRFN func, void *obj);

static const UUID sjmem_uuid = { 0xDD9EEE41, 0x1679, 0x11D2, { 0x93, 0x6C, 0x00, 0x60, 0x08, 0x94, 0x48, 0xBC } };

SJ_IF sjmem_vtbl = {
    NULL,
    NULL,
    NULL,
    (void (*)(SJ))SJMEM_Destroy,
    (const UUID *(*)(SJ))SJMEM_GetUuid,
    (void (*)(SJ))SJMEM_Reset,
    (void (*)(SJ, Sint32, Sint32, SJCK *))SJMEM_GetChunk,
    (void (*)(SJ, Sint32, SJCK *))SJMEM_UngetChunk,
    (void (*)(SJ, Sint32, SJCK *))SJMEM_PutChunk,
    (Sint32 (*)(SJ, Sint32))SJMEM_GetNumData,
    (Sint32 (*)(SJ, Sint32, Sint32, Sint32 *))SJMEM_IsGetChunk,
    (void (*)(SJ, SJ_ERRFN, void *))SJMEM_EntryErrFunc,
};
Sint32 sjmem_init_cnt = 0;
SJMEM_OBJ sjmem_obj[SJMEM_MAX_OBJ] = { { 0 } };

void SJMEM_Error(void *obj, Sint32 ecode)
{
    SJERR_CallErr("SJMEM Error");
}

Char8 *volatile sj_build = "\nSJ/PS2EE Ver.6.18 Build:Sep 18 2003 09:59:52\n";

void SJMEM_Init(void)
{
    if (sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
    sjmem_init_cnt++;
}

void SJMEM_Finish(void)
{
    if (--sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
}

SJ SJMEM_Create(Sint8 *buf, Sint32 bsize)
{
    SJMEM sjmem;
    Sint32 i;

    for (i = 0; i < SJMEM_MAX_OBJ; i++) {
        if (sjmem_obj[i].used == 0) {
            break;
        }
    }
    if (i == SJMEM_MAX_OBJ) {
        return NULL;
    }
    sjmem = &sjmem_obj[i];
    sjmem->used = 1;
    sjmem->vtbl = &sjmem_vtbl;
    sjmem->buf = buf;
    sjmem->bsize = bsize;
    sjmem->uuid = &sjmem_uuid;
    sjmem->err_func = SJMEM_Error;
    sjmem->err_obj = sjmem;
    SJMEM_Reset(sjmem);
    return (SJ)sjmem;
}

void SJMEM_Destroy(SJMEM sjmem)
{
    if (sjmem != NULL) {
        memset(sjmem, 0, sizeof(SJMEM_OBJ));
        sjmem->used = 0;
    }
}

const UUID *SJMEM_GetUuid(SJMEM sjmem)
{
    return sjmem->uuid;
}

void SJMEM_EntryErrFunc(SJMEM sjmem, SJ_ERRFN func, void *obj)
{
    sjmem->err_func = func;
    sjmem->err_obj = obj;
}

void SJMEM_Reset(SJMEM sjmem)
{
    sjmem->ndata = sjmem->bsize;
    sjmem->rpos = 0;
}

Sint32 SJMEM_GetNumData(SJMEM sjmem, Sint32 id)
{
    if (id == SJ_LIN_DATA) {
        return sjmem->ndata;
    }
    if (id == SJ_LIN_FREE) {
        return 0;
    }
    if (sjmem->err_func != NULL) {
        sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
    }
    return 0;
}

void SJMEM_GetChunk(SJMEM sjmem, Sint32 id, Sint32 nbyte, SJCK *ck)
{
    SJCRS_Lock();
    if (id == SJ_LIN_FREE) {
        ck->len = 0;
        ck->data = NULL;
    } else if (id == SJ_LIN_DATA) {
        ck->len = (sjmem->ndata < nbyte) ? sjmem->ndata : nbyte;
        ck->data = sjmem->buf + sjmem->rpos;
        sjmem->rpos += ck->len;
        sjmem->ndata -= ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    }
    SJCRS_Unlock();
}

void SJMEM_PutChunk(SJMEM sjmem, Sint32 id, SJCK *ck)
{
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    SJCRS_Lock();
    if (id != SJ_LIN_FREE) {
        if (id != SJ_LIN_DATA) {
            ck->len = 0;
            ck->data = NULL;
            if (sjmem->err_func != NULL) {
                sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
            }
        }
    }
    SJCRS_Unlock();
}

void SJMEM_UngetChunk(SJMEM sjmem, Sint32 id, SJCK *ck)
{
    Sint32 rpos;
    Sint32 ndata;

    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    SJCRS_Lock();
    if (id == SJ_LIN_FREE) {
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    } else if (id == SJ_LIN_DATA) {
        rpos = sjmem->rpos - ck->len;
        if (rpos < 0) {
            rpos = 0;
        }
        sjmem->rpos = rpos;
        ndata = sjmem->ndata + ck->len;
        if (ndata > sjmem->bsize) {
            ndata = sjmem->bsize;
        }
        sjmem->ndata = ndata;
        if (sjmem->rpos != ck->data - sjmem->buf && sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    }
    SJCRS_Unlock();
}

Sint32 SJMEM_IsGetChunk(SJMEM sjmem, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
    Sint32 n;

    SJCRS_Lock();
    if (id == SJ_LIN_FREE) {
        n = 0;
    } else if (id == SJ_LIN_DATA) {
        n = (sjmem->ndata < nbyte) ? sjmem->ndata : nbyte;
    } else {
        n = 0;
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    }
    *rbyte = n;
    SJCRS_Unlock();
    return n == nbyte;
}

Sint8 *SJMEM_GetBufPtr(SJMEM sjmem)
{
    return sjmem->buf;
}

Sint32 SJMEM_GetBufSize(SJMEM sjmem)
{
    return sjmem->bsize;
}
