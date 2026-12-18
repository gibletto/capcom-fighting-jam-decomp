/* CRI SJ's remote joints: joints made on the IOP, each call passed over DTX to the IOP's SJ server. */
#include "cri_sj.h"
#include "cri_dtx.h"
#include "stddef.h"

/* the IOP SJ server's functions */
enum {
    SJRMT_FNO_RBF_CREATE = 0x20,
    SJRMT_FNO_MEM_CREATE,
    SJRMT_FNO_UNI_CREATE,
    SJRMT_FNO_DESTROY,
    SJRMT_FNO_GET_UUID,
    SJRMT_FNO_RESET,
    SJRMT_FNO_GET_CHUNK,
    SJRMT_FNO_UNGET_CHUNK,
    SJRMT_FNO_PUT_CHUNK,
    SJRMT_FNO_GET_NUM_DATA,
    SJRMT_FNO_IS_GET_CHUNK
};

#define SJRMT_BUF_WORDS 64

Char8 *volatile sjrmt_build = "\nSJRMT Ver 1.01 Build:Sep 18 2003 09:59:53\n";
Sint32 sjrmt_init_cnt = 0;

/* SIF DMA moves them, so they sit on 64-byte lines */
static Sint32 sjrmt_sbuf[SJRMT_BUF_WORDS] __attribute__((aligned(64)));
static Sint32 sjrmt_rbuf[SJRMT_BUF_WORDS] __attribute__((aligned(64)));

SJ SJRBF_CreateRmt(Sint8 *buf, Sint32 bsize, Sint32 xsize)
{
    sjrmt_sbuf[0] = (Sint32)buf;
    sjrmt_sbuf[1] = bsize;
    sjrmt_sbuf[2] = xsize;
    DTX_CallUrpc(SJRMT_FNO_RBF_CREATE, sjrmt_sbuf, 3, sjrmt_rbuf, 1);
    return (SJ)sjrmt_rbuf[0];
}

SJ SJMEM_CreateRmt(Sint8 *buf, Sint32 bsize)
{
    sjrmt_sbuf[0] = (Sint32)buf;
    sjrmt_sbuf[1] = bsize;
    DTX_CallUrpc(SJRMT_FNO_MEM_CREATE, sjrmt_sbuf, 2, sjrmt_rbuf, 1);
    return (SJ)sjrmt_rbuf[0];
}

SJ SJUNI_CreateRmt(Sint32 mode, Sint8 *work, Sint32 wksize)
{
    sjrmt_sbuf[0] = mode;
    sjrmt_sbuf[1] = (Sint32)work;
    sjrmt_sbuf[2] = wksize;
    DTX_CallUrpc(SJRMT_FNO_UNI_CREATE, sjrmt_sbuf, 3, sjrmt_rbuf, 1);
    return (SJ)sjrmt_rbuf[0];
}

void SJRMT_Destroy(SJ sj)
{
    sjrmt_sbuf[0] = (Sint32)sj;
    DTX_CallUrpc(SJRMT_FNO_DESTROY, sjrmt_sbuf, 1, NULL, 0);
}

const UUID *SJRMT_GetUuid(SJ sj)
{
    static Sint32 uuid[4]; /* the UUID, as the IOP sends it */

    sjrmt_sbuf[0] = (Sint32)sj;
    DTX_CallUrpc(SJRMT_FNO_GET_UUID, sjrmt_sbuf, 1, sjrmt_rbuf, 4);
    uuid[0] = sjrmt_rbuf[0];
    uuid[1] = sjrmt_rbuf[1];
    uuid[2] = sjrmt_rbuf[2];
    uuid[3] = sjrmt_rbuf[3];
    return (const UUID *)uuid;
}

void SJRMT_Reset(SJ sj)
{
    sjrmt_sbuf[0] = (Sint32)sj;
    DTX_CallUrpc(SJRMT_FNO_RESET, sjrmt_sbuf, 1, NULL, 0);
}

void SJRMT_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck)
{
    sjrmt_sbuf[0] = (Sint32)sj;
    sjrmt_sbuf[1] = id;
    sjrmt_sbuf[2] = nbyte;
    DTX_CallUrpc(SJRMT_FNO_GET_CHUNK, sjrmt_sbuf, 3, sjrmt_rbuf, 2);
    ck->data = (Sint8 *)sjrmt_rbuf[0];
    ck->len = sjrmt_rbuf[1];
}

void SJRMT_UngetChunk(SJ sj, Sint32 id, SJCK *ck)
{
    sjrmt_sbuf[0] = (Sint32)sj;
    sjrmt_sbuf[1] = id;
    sjrmt_sbuf[2] = (Sint32)ck->data;
    sjrmt_sbuf[3] = ck->len;
    DTX_CallUrpc(SJRMT_FNO_UNGET_CHUNK, sjrmt_sbuf, 4, NULL, 0);
}

void SJRMT_PutChunk(SJ sj, Sint32 id, SJCK *ck)
{
    sjrmt_sbuf[0] = (Sint32)sj;
    sjrmt_sbuf[1] = id;
    sjrmt_sbuf[2] = (Sint32)ck->data;
    sjrmt_sbuf[3] = ck->len;
    DTX_CallUrpc(SJRMT_FNO_PUT_CHUNK, sjrmt_sbuf, 4, NULL, 0);
}

Sint32 SJRMT_GetNumData(SJ sj, Sint32 id)
{
    sjrmt_sbuf[0] = (Sint32)sj;
    sjrmt_sbuf[1] = id;
    DTX_CallUrpc(SJRMT_FNO_GET_NUM_DATA, sjrmt_sbuf, 2, sjrmt_rbuf, 1);
    return sjrmt_rbuf[0];
}

/* the reply's second word, *rbyte, comes back though only one word is asked for */
Sint32 SJRMT_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
    sjrmt_sbuf[0] = (Sint32)sj;
    sjrmt_sbuf[1] = id;
    sjrmt_sbuf[2] = nbyte;
    DTX_CallUrpc(SJRMT_FNO_IS_GET_CHUNK, sjrmt_sbuf, 3, sjrmt_rbuf, 1);
    *rbyte = sjrmt_rbuf[1];
    return sjrmt_rbuf[0];
}

void SJRMT_Init(void)
{
    sjrmt_build;
    if (sjrmt_init_cnt == 0) {
        DTX_Init();
    }
    sjrmt_init_cnt++;
}

void SJRMT_Finish(void)
{
    if (--sjrmt_init_cnt == 0) {
        DTX_Finish();
    }
}
