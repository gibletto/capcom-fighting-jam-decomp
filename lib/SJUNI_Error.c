/* CRI SJ's unified joint: each line is a list of chunks drawn from a pool of links in the caller's work area. */
#include "cri_sj.h"
#include "stddef.h"
#include "string.h"

#define SJUNI_MAX_OBJ 64
#define SJUNI_MAX_LIN 4
#define SJUNI_CHN_BYTES 16 /* sizeof (SJUNI_CHN), as a signed count */

/* a chunk on one of the lines, or a spare link in the pool */
typedef struct _sjuni_chn {
    struct _sjuni_chn *next;
    Sint32 unused;
    SJCK ck;
} SJUNI_CHN;

typedef struct {
    SJ_IF *vtbl;
    Sint8 used;
    Sint8 mode; /* SJUNI_MODE_SEPA or SJUNI_MODE_JOIN */
    const UUID *uuid;
    SJUNI_CHN *work;
    Sint32 nchn;
    SJUNI_CHN *pool;
    SJUNI_CHN *lin[SJUNI_MAX_LIN];
    SJ_ERRFN err_func;
    void *err_obj;
} SJUNI_OBJ;

typedef SJUNI_OBJ *SJUNI;

void SJUNI_Destroy(SJUNI sjuni);
const UUID *SJUNI_GetUuid(SJUNI sjuni);
void SJUNI_Reset(SJUNI sjuni);
void SJUNI_GetChunk(SJUNI sjuni, Sint32 id, Sint32 nbyte, SJCK *ck);
void SJUNI_UngetChunk(SJUNI sjuni, Sint32 id, SJCK *ck);
void SJUNI_PutChunk(SJUNI sjuni, Sint32 id, SJCK *ck);
Sint32 SJUNI_GetNumData(SJUNI sjuni, Sint32 id);
Sint32 SJUNI_IsGetChunk(SJUNI sjuni, Sint32 id, Sint32 nbyte, Sint32 *rbyte);
void SJUNI_EntryErrFunc(SJUNI sjuni, SJ_ERRFN func, void *obj);

static const UUID sjuni_uuid = { 0x2E534FA3, 0xAF97, 0x11D2, { 0xA5, 0x27, 0x00, 0x60, 0x08, 0x94, 0x48, 0xBC } };

SJ_IF sjuni_vtbl = {
    NULL,
    NULL,
    NULL,
    (void (*)(SJ))SJUNI_Destroy,
    (const UUID *(*)(SJ))SJUNI_GetUuid,
    (void (*)(SJ))SJUNI_Reset,
    (void (*)(SJ, Sint32, Sint32, SJCK *))SJUNI_GetChunk,
    (void (*)(SJ, Sint32, SJCK *))SJUNI_UngetChunk,
    (void (*)(SJ, Sint32, SJCK *))SJUNI_PutChunk,
    (Sint32 (*)(SJ, Sint32))SJUNI_GetNumData,
    (Sint32 (*)(SJ, Sint32, Sint32, Sint32 *))SJUNI_IsGetChunk,
    (void (*)(SJ, SJ_ERRFN, void *))SJUNI_EntryErrFunc,
};
Sint32 sjuni_init_cnt = 0;
SJUNI_OBJ sjuni_obj[SJUNI_MAX_OBJ] = { { 0 } };

void SJUNI_Error(void *obj, Sint32 ecode)
{
    SJERR_CallErr("SJUNI Error");
}

void SJUNI_Init(void)
{
    if (sjuni_init_cnt == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
    sjuni_init_cnt++;
}

void SJUNI_Finish(void)
{
    if (--sjuni_init_cnt == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
}

SJ SJUNI_Create(Sint32 mode, Sint8 *work, Sint32 wksize)
{
    SJUNI sjuni;
    Sint32 i;

    for (i = 0; i < SJUNI_MAX_OBJ; i++) {
        if (sjuni_obj[i].used == 0) {
            break;
        }
    }
    if (i == SJUNI_MAX_OBJ) {
        return NULL;
    }
    sjuni = &sjuni_obj[i];
    sjuni->used = 1;
    sjuni->vtbl = &sjuni_vtbl;
    sjuni->mode = mode;
    sjuni->uuid = &sjuni_uuid;
    sjuni->work = (SJUNI_CHN *)work;
    sjuni->nchn = wksize / SJUNI_CHN_BYTES;
    sjuni->err_func = SJUNI_Error;
    sjuni->err_obj = sjuni;
    SJUNI_Reset(sjuni);
    return (SJ)sjuni;
}

void SJUNI_Destroy(SJUNI sjuni)
{
    if (sjuni != NULL) {
        memset(sjuni, 0, sizeof(SJUNI_OBJ));
        sjuni->used = 0;
    }
}

const UUID *SJUNI_GetUuid(SJUNI sjuni)
{
    return sjuni->uuid;
}

void SJUNI_EntryErrFunc(SJUNI sjuni, SJ_ERRFN func, void *obj)
{
    sjuni->err_func = func;
    sjuni->err_obj = obj;
}

void SJUNI_Reset(SJUNI sjuni)
{
    SJUNI_CHN *chn;
    Sint32 i;

    chn = sjuni->work;
    sjuni->pool = chn;
    for (i = 0; i < sjuni->nchn - 1; i++) {
        chn[i].ck.len = 0;
        chn[i].ck.data = NULL;
        chn[i].next = &chn[i + 1];
    }
    chn[i].next = NULL;
    chn[i].ck.data = NULL;
    chn[i].ck.len = 0;
    for (i = 0; i < SJUNI_MAX_LIN; i++) {
        sjuni->lin[i] = NULL;
    }
}

Sint32 SJUNI_GetNumData(SJUNI sjuni, Sint32 id)
{
    SJUNI_CHN *chn;
    Sint32 n;

    if (id < 0 || id >= SJUNI_MAX_LIN) {
        if (sjuni->err_func != NULL) {
            sjuni->err_func(sjuni->err_obj, SJ_ERR_PRM);
        }
        return 0;
    }
    n = 0;
    for (chn = sjuni->lin[id]; chn != NULL; chn = chn->next) {
        n += chn->ck.len;
    }
    return n;
}

void SJUNI_GetChunk(SJUNI sjuni, Sint32 id, Sint32 nbyte, SJCK *ck)
{
    SJUNI_CHN *chn;
    SJCK ck1;
    SJCK ck2;

    if (id < 0 || id >= SJUNI_MAX_LIN) {
        if (sjuni->err_func != NULL) {
            sjuni->err_func(sjuni->err_obj, SJ_ERR_PRM);
        }
        ck->data = NULL;
        ck->len = 0;
        return;
    }
    SJCRS_Lock();
    chn = sjuni->lin[id];
    if (chn != NULL) {
        ck1 = chn->ck;
        if (ck1.len <= nbyte) {
            sjuni->lin[id] = chn->next;
            *ck = ck1;
            chn->next = sjuni->pool;
            sjuni->pool = chn;
        } else if (sjuni->mode == SJUNI_MODE_JOIN) {
            SJ_SplitChunk(&ck1, nbyte, &ck1, &ck2);
            *ck = ck1;
            chn->ck = ck2;
        } else {
            ck->data = NULL;
            ck->len = 0;
        }
    } else {
        ck->data = NULL;
        ck->len = 0;
    }
    SJCRS_Unlock();
}

void SJUNI_PutChunk(SJUNI sjuni, Sint32 id, SJCK *ck)
{
    SJUNI_CHN *chn;
    SJUNI_CHN **link;

    if (id < 0 || id >= SJUNI_MAX_LIN) {
        if (sjuni->err_func != NULL) {
            sjuni->err_func(sjuni->err_obj, SJ_ERR_PRM);
        }
        return;
    }
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    SJCRS_Lock();
    chn = NULL;
    link = &sjuni->lin[id];
    while (*link != NULL) {
        chn = *link;
        link = &chn->next;
    }
    if (sjuni->mode == SJUNI_MODE_JOIN && chn != NULL && chn->ck.data + chn->ck.len == ck->data) {
        chn->ck.len += ck->len;
    } else {
        chn = sjuni->pool;
        if (chn == NULL) {
            if (sjuni->err_func != NULL) {
                sjuni->err_func(sjuni->err_obj, SJ_ERR_PRM);
            }
        } else {
            chn->ck = *ck;
            sjuni->pool = chn->next;
            chn->next = NULL;
            *link = chn;
        }
    }
    SJCRS_Unlock();
}

void SJUNI_UngetChunk(SJUNI sjuni, Sint32 id, SJCK *ck)
{
    SJUNI_CHN *chn;

    if (id < 0 || id >= SJUNI_MAX_LIN) {
        if (sjuni->err_func != NULL) {
            sjuni->err_func(sjuni->err_obj, SJ_ERR_PRM);
        }
        return;
    }
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    SJCRS_Lock();
    chn = sjuni->lin[id];
    if (sjuni->mode == SJUNI_MODE_JOIN && chn != NULL && ck->data + ck->len == chn->ck.data) {
        chn->ck.data = ck->data;
        chn->ck.len += ck->len;
    } else {
        chn = sjuni->pool;
        if (chn == NULL) {
            if (sjuni->err_func != NULL) {
                sjuni->err_func(sjuni->err_obj, SJ_ERR_PRM);
            }
        } else {
            chn->ck = *ck;
            sjuni->pool = chn->next;
            /* unlinked from the pool first, then linked at the head of the line */
            chn->next = NULL;
            chn->next = sjuni->lin[id];
            sjuni->lin[id] = chn;
        }
    }
    SJCRS_Unlock();
}

Sint32 SJUNI_IsGetChunk(SJUNI sjuni, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
    SJUNI_CHN *chn;
    SJCK ck;

    *rbyte = 0;
    if (id < 0 || id >= SJUNI_MAX_LIN) {
        if (sjuni->err_func != NULL) {
            sjuni->err_func(sjuni->err_obj, SJ_ERR_PRM);
        }
        return 0;
    }
    chn = sjuni->lin[id];
    if (chn == NULL) {
        return 0;
    }
    ck = chn->ck;
    *rbyte = ck.len;
    /* a joining joint can split the chunk; the other kind must take it whole */
    if (sjuni->mode == SJUNI_MODE_JOIN) {
        if (ck.len >= nbyte) {
            return 1;
        }
        return 0;
    }
    return ck.len == nbyte;
}

Sint32 SJUNI_GetNumChunk(SJUNI sjuni, Sint32 id)
{
    SJUNI_CHN *chn;
    Sint32 n;

    n = 0;
    for (chn = sjuni->lin[id]; chn != NULL; chn = chn->next) {
        n++;
    }
    return n;
}

Sint32 SJUNI_GetNumChainPool(SJUNI sjuni)
{
    SJUNI_CHN *chn;
    Sint32 n;

    n = 0;
    for (chn = sjuni->pool; chn != NULL; chn = chn->next) {
        n++;
    }
    return n;
}
