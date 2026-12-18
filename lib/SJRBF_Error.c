/* CRI SJ's ring buffer joint: the free line and the data line chase each other round bsize bytes. The xsize bytes
   past the end mirror the buffer's start, so a chunk may run over the end and still be read in one piece. */
#include "cri_sj.h"
#include "stddef.h"
#include "string.h"

#define SJRBF_MAX_OBJ 256

#define SJ_MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct {
    SJ_IF *vtbl;
    Sint32 used;
    const UUID *uuid;
    Sint32 ndata; /* bytes on the data line */
    Sint32 nfree; /* bytes on the free line */
    Sint32 fpos;  /* where the free line's next chunk starts */
    Sint32 dpos;  /* where the data line's next chunk starts */
    Sint8 *buf;
    Sint32 bsize;
    Sint32 xsize;
    Sint32 flowcnt[2][2]; /* bytes taken from and put on each line */
    SJ_ERRFN err_func;
    void *err_obj;
} SJRBF_OBJ;

typedef SJRBF_OBJ *SJRBF;

void SJRBF_Destroy(SJRBF sjrbf);
const UUID *SJRBF_GetUuid(SJRBF sjrbf);
void SJRBF_Reset(SJRBF sjrbf);
void SJRBF_GetChunk(SJRBF sjrbf, Sint32 id, Sint32 nbyte, SJCK *ck);
void SJRBF_UngetChunk(SJRBF sjrbf, Sint32 id, SJCK *ck);
void SJRBF_PutChunk(SJRBF sjrbf, Sint32 id, SJCK *ck);
Sint32 SJRBF_GetNumData(SJRBF sjrbf, Sint32 id);
Sint32 SJRBF_IsGetChunk(SJRBF sjrbf, Sint32 id, Sint32 nbyte, Sint32 *rbyte);
void SJRBF_EntryErrFunc(SJRBF sjrbf, SJ_ERRFN func, void *obj);

static const UUID sjrbf_uuid = { 0x3B9A9E81, 0x0DBB, 0x11D2, { 0xA6, 0xBF, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

SJ_IF sjrbf_vtbl = {
    NULL,
    NULL,
    NULL,
    (void (*)(SJ))SJRBF_Destroy,
    (const UUID *(*)(SJ))SJRBF_GetUuid,
    (void (*)(SJ))SJRBF_Reset,
    (void (*)(SJ, Sint32, Sint32, SJCK *))SJRBF_GetChunk,
    (void (*)(SJ, Sint32, SJCK *))SJRBF_UngetChunk,
    (void (*)(SJ, Sint32, SJCK *))SJRBF_PutChunk,
    (Sint32 (*)(SJ, Sint32))SJRBF_GetNumData,
    (Sint32 (*)(SJ, Sint32, Sint32, Sint32 *))SJRBF_IsGetChunk,
    (void (*)(SJ, SJ_ERRFN, void *))SJRBF_EntryErrFunc,
};
Sint32 sjrbf_init_cnt = 0;
SJRBF_OBJ sjrbf_obj[SJRBF_MAX_OBJ] = { { 0 } };

void SJRBF_Error(void *obj, Sint32 ecode)
{
    SJERR_CallErr("SJRBF Error");
}

void SJRBF_Init(void)
{
    sj_build;
    SJCRS_Lock();
    if (sjrbf_init_cnt == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
    sjrbf_init_cnt++;
    SJCRS_Unlock();
}

void SJRBF_Finish(void)
{
    SJCRS_Lock();
    if (--sjrbf_init_cnt == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
    SJCRS_Unlock();
}

SJ SJRBF_Create(Sint8 *buf, Sint32 bsize, Sint32 xsize)
{
    SJRBF sjrbf;
    Sint32 i;

    SJCRS_Lock();
    for (i = 0; i < SJRBF_MAX_OBJ; i++) {
        if (sjrbf_obj[i].used == 0) {
            break;
        }
    }
    if (i == SJRBF_MAX_OBJ) {
        sjrbf = NULL;
    } else {
        sjrbf = &sjrbf_obj[i];
        sjrbf->used = 1;
        sjrbf->vtbl = &sjrbf_vtbl;
        sjrbf->buf = buf;
        sjrbf->bsize = bsize;
        sjrbf->xsize = xsize;
        sjrbf->uuid = &sjrbf_uuid;
        sjrbf->err_func = SJRBF_Error;
        sjrbf->err_obj = sjrbf;
        SJRBF_Reset(sjrbf);
    }
    SJCRS_Unlock();
    return (SJ)sjrbf;
}

void SJRBF_Destroy(SJRBF sjrbf)
{
    SJCRS_Lock();
    if (sjrbf != NULL) {
        memset(sjrbf, 0, sizeof(SJRBF_OBJ));
        sjrbf->used = 0;
    }
    SJCRS_Unlock();
}

const UUID *SJRBF_GetUuid(SJRBF sjrbf)
{
    return sjrbf->uuid;
}

void SJRBF_EntryErrFunc(SJRBF sjrbf, SJ_ERRFN func, void *obj)
{
    sjrbf->err_func = func;
    sjrbf->err_obj = obj;
}

void SJRBF_Reset(SJRBF sjrbf)
{
    SJCRS_Lock();
    sjrbf->nfree = sjrbf->bsize;
    sjrbf->ndata = 0;
    sjrbf->fpos = 0;
    sjrbf->dpos = 0;
    sjrbf->flowcnt[SJ_LIN_FREE][0] = 0;
    sjrbf->flowcnt[SJ_LIN_FREE][1] = 0;
    sjrbf->flowcnt[SJ_LIN_DATA][0] = 0;
    sjrbf->flowcnt[SJ_LIN_DATA][1] = 0;
    SJCRS_Unlock();
}

Sint32 SJRBF_GetNumData(SJRBF sjrbf, Sint32 id)
{
    if (id == SJ_LIN_DATA) {
        return sjrbf->ndata;
    }
    if (id == SJ_LIN_FREE) {
        return sjrbf->nfree;
    }
    if (sjrbf->err_func != NULL) {
        sjrbf->err_func(sjrbf->err_obj, SJ_ERR_PRM);
    }
    return 0;
}

void SJRBF_GetChunk(SJRBF sjrbf, Sint32 id, Sint32 nbyte, SJCK *ck)
{
    SJCRS_Lock();
    if (id == SJ_LIN_FREE) {
        ck->len = SJ_MIN(SJ_MIN(sjrbf->nfree, sjrbf->bsize - sjrbf->fpos + sjrbf->xsize), nbyte);
        ck->data = sjrbf->buf + sjrbf->fpos;
        sjrbf->fpos = (sjrbf->fpos + ck->len) % sjrbf->bsize;
        sjrbf->nfree -= ck->len;
        sjrbf->flowcnt[SJ_LIN_FREE][0] += ck->len;
    } else if (id == SJ_LIN_DATA) {
        ck->len = SJ_MIN(SJ_MIN(sjrbf->ndata, sjrbf->bsize - sjrbf->dpos + sjrbf->xsize), nbyte);
        ck->data = sjrbf->buf + sjrbf->dpos;
        sjrbf->dpos = (sjrbf->dpos + ck->len) % sjrbf->bsize;
        sjrbf->ndata -= ck->len;
        sjrbf->flowcnt[SJ_LIN_DATA][0] += ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjrbf->err_func != NULL) {
            sjrbf->err_func(sjrbf->err_obj, SJ_ERR_PRM);
        }
    }
    SJCRS_Unlock();
}

void SJRBF_PutChunk(SJRBF sjrbf, Sint32 id, SJCK *ck)
{
    Sint32 ofs; /* where the chunk starts, then where it ends */
    Sint32 n;

    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    SJCRS_Lock();
    if (id == SJ_LIN_DATA) {
        sjrbf->ndata += ck->len;
        /* data put at the start is copied to the mirror past the end, data put past the end back to the start */
        ofs = ck->data - sjrbf->buf;
        if (ofs < sjrbf->xsize) {
            memcpy(&sjrbf->buf[sjrbf->bsize + ofs], ck->data, SJ_MIN(ck->len, sjrbf->xsize - ofs));
        }
        ofs = ck->data - sjrbf->buf + ck->len;
        if (sjrbf->bsize < ofs) {
            n = SJ_MIN(ck->len, ofs - sjrbf->bsize);
            memcpy(sjrbf->buf, &sjrbf->buf[ofs - n], n);
        }
        sjrbf->flowcnt[SJ_LIN_DATA][1] += ck->len;
    } else if (id == SJ_LIN_FREE) {
        sjrbf->nfree += ck->len;
        sjrbf->flowcnt[SJ_LIN_FREE][1] += ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjrbf->err_func != NULL) {
            sjrbf->err_func(sjrbf->err_obj, SJ_ERR_PRM);
        }
    }
    SJCRS_Unlock();
}

void SJRBF_UngetChunk(SJRBF sjrbf, Sint32 id, SJCK *ck)
{
    Sint32 pos;

    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    SJCRS_Lock();
    if (id == SJ_LIN_FREE) {
        pos = (sjrbf->fpos + sjrbf->bsize - ck->len) % sjrbf->bsize;
        if (pos == (ck->data - sjrbf->buf) % sjrbf->bsize) {
            sjrbf->fpos = pos;
            sjrbf->nfree += ck->len;
        } else if (sjrbf->err_func != NULL) {
            sjrbf->err_func(sjrbf->err_obj, SJ_ERR_PRM);
        }
        sjrbf->flowcnt[SJ_LIN_FREE][0] -= ck->len;
    } else if (id == SJ_LIN_DATA) {
        pos = (sjrbf->dpos + sjrbf->bsize - ck->len) % sjrbf->bsize;
        if (pos == (ck->data - sjrbf->buf) % sjrbf->bsize) {
            sjrbf->dpos = pos;
            sjrbf->ndata += ck->len;
        } else if (sjrbf->err_func != NULL) {
            sjrbf->err_func(sjrbf->err_obj, SJ_ERR_PRM);
        }
        sjrbf->flowcnt[SJ_LIN_DATA][0] -= ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjrbf->err_func != NULL) {
            sjrbf->err_func(sjrbf->err_obj, SJ_ERR_PRM);
        }
    }
    SJCRS_Unlock();
}

Sint32 SJRBF_IsGetChunk(SJRBF sjrbf, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
    Sint32 n;

    SJCRS_Lock();
    if (id == SJ_LIN_FREE) {
        n = sjrbf->bsize - sjrbf->fpos + sjrbf->xsize;
        n = (sjrbf->nfree < n) ? sjrbf->nfree : n;
        n = (n < nbyte) ? n : nbyte;
    } else if (id == SJ_LIN_DATA) {
        n = sjrbf->bsize - sjrbf->dpos + sjrbf->xsize;
        n = (sjrbf->ndata < n) ? sjrbf->ndata : n;
        n = (n < nbyte) ? n : nbyte;
    } else {
        n = 0;
        if (sjrbf->err_func != NULL) {
            sjrbf->err_func(sjrbf->err_obj, SJ_ERR_PRM);
        }
    }
    *rbyte = n;
    SJCRS_Unlock();
    return n == nbyte;
}

/* the buffer, for a decoder that writes into it directly */
Sint8 *SJRBF_GetBufPtr(SJ sj)
{
    return ((SJRBF)sj)->buf;
}

Sint32 SJRBF_GetBufSize(SJ sj)
{
    return ((SJRBF)sj)->bsize;
}

Sint32 SJRBF_GetXtrSize(SJ sj)
{
    return ((SJRBF)sj)->xsize;
}

void SJRBF_SetFlowCnt(SJ sj, Sint32 id, Sint32 dir, Sint32 cnt)
{
    ((SJRBF)sj)->flowcnt[id][dir] = cnt;
}

Sint32 SJRBF_GetFlowCnt(SJ sj, Sint32 id, Sint32 dir)
{
    return ((SJRBF)sj)->flowcnt[id][dir];
}
