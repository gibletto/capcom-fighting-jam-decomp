/* CRI SJX: links an EE joint to one on the IOP. Each DTX transfer carries a batch of chunk messages: the EE
   sends what it gets from its joints' lines, and puts what the IOP sends back. */
#include "cri_sj.h"
#include "cri_dtx.h"
#include "eekernel.h"
#include "sifdev.h"
#include "stddef.h"
#include "string.h"

#define SJX_MAX_OBJ 32
#define SJX_MAX_MSG 128
#define SJX_WORK_SIZE 0x8D0
#define SJX_DTX_SIZE 0x880
#define SJX_ALIGN64(adr) (((adr) + 64) & ~63)

/* the IOP SJX server's functions */
enum {
    SJX_FNO_CREATE,
    SJX_FNO_DESTROY,
    SJX_FNO_RESERVED,
    SJX_FNO_START
};

struct _sjx_obj {
    Sint8 used;
    Uint16 rstcnt; /* how many times the link has been reset; sent with each chunk */
    SJ sj;
    SJ rsj;
    Sint32 id;   /* the line the link carries */
    Sint32 xsjx; /* the IOP's side of the link */
};

/* one chunk passed across */
typedef struct {
    Sint8 stat; /* 0: a chunk to put */
    Sint8 id;
    Uint16 rstcnt;
    SJX sjx; /* the receiving side's link */
    SJCK ck;
} SJX_MSG;

typedef struct {
    Sint32 nmsg;
    Sint32 reserved[3];
    SJX_MSG msg[SJX_MAX_MSG];
} SJX_PKT;

Char8 *sjx_build = "\nSJX Ver 1.05 Build:Sep 18 2003 09:59:53\n";
Sint32 sjx_init_cnt = 0;
Sint8 *sjx_eewk = NULL;
void *sjx_iopwk0 = NULL;
Sint32 sjx_iopwk = 0;
struct _sjx_obj sjx_obj[SJX_MAX_OBJ] = { { 0 } };
DTX sjx_dtx = NULL;
Sint32 sjx_wklen = 0;
Sint8 sjx_ee_work[SJX_WORK_SIZE] = { 0 };

void sjx_sndcbf(void *obj, SJX_PKT *pkt);
void sjx_sndcbf_iop(void *obj, SJX_PKT *pkt);

/* puts the chunks the IOP sent on their joints' lines */
void sjx_rcvcbf(void *obj, SJX_PKT *pkt)
{
    SJX_MSG *msg;
    SJX sjx;
    Sint32 i;
    Sint32 n;

    if (pkt == NULL) {
        for (;;) {
        }
    }
    n = pkt->nmsg;
    SJCRS_Lock();
    for (i = 0; i < n; i++) {
        msg = &pkt->msg[i];
        if (msg->stat == 0) {
            sjx = msg->sjx;
            sjx->sj->vtbl->PutChunk(sjx->sj, msg->id, &msg->ck);
        }
    }
    SJCRS_Unlock();
}

/* fills the packet with the chunks on the links' lines, up to SJX_MAX_MSG */
void sjx_sndcbf(void *obj, SJX_PKT *pkt)
{
    SJX_MSG *msg;
    SJX sjx;
    SJCK ck;
    Sint32 n = 0;
    Sint32 i;

    msg = pkt->msg;
    SJCRS_Lock();
    for (i = 0; i < SJX_MAX_OBJ; i++) {
        sjx = &sjx_obj[i];
        if (sjx->used != 1) {
            continue;
        }
        for (;;) {
            if (n == SJX_MAX_MSG) {
                goto end;
            }
            sjx->sj->vtbl->GetChunk(sjx->sj, sjx->id, SJCK_LEN_MAX, &ck);
            if (ck.len == 0) {
                break;
            }
            msg[n].stat = 0;
            msg[n].sjx = (SJX)sjx->xsjx;
            msg[n].id = sjx->id;
            msg[n].rstcnt = sjx->rstcnt;
            msg[n].ck = ck;
            n++;
        }
    }
end:
    SJCRS_Unlock();
    pkt->nmsg = n;
}

void sjx_rcvcbf_iop(void *obj, SJX_PKT *pkt)
{
    SJX_MSG *msg;
    SJX sjx;
    Sint32 i;
    Sint32 n;

    if (pkt == NULL) {
        for (;;) {
        }
    }
    n = pkt->nmsg;
    SJCRS_Lock();
    for (i = 0; i < n; i++) {
        msg = &pkt->msg[i];
        if (msg->stat == 0) {
            sjx = msg->sjx;
            sjx->sj->vtbl->PutChunk(sjx->sj, SJ_LIN_DATA, &msg->ck);
        }
    }
    SJCRS_Unlock();
}

/* the same, from the IOP's side */
void sjx_sndcbf_iop(void *obj, SJX_PKT *pkt)
{
    SJX_MSG *msg;
    SJX sjx;
    SJCK ck;
    Sint32 n = 0;
    Sint32 i;

    msg = pkt->msg;
    SJCRS_Lock();
    for (i = 0; i < SJX_MAX_OBJ; i++) {
        sjx = &sjx_obj[i];
        if (sjx->used != 1) {
            continue;
        }
        for (;;) {
            if (n == SJX_MAX_MSG) {
                goto end;
            }
            sjx->sj->vtbl->GetChunk(sjx->sj, sjx->id, SJCK_LEN_MAX, &ck);
            if (ck.len == 0) {
                break;
            }
            msg[n].stat = 0;
            msg[n].sjx = (SJX)sjx->xsjx;
            msg[n].id = sjx->id;
            msg[n].rstcnt = sjx->rstcnt;
            msg[n].ck = ck;
            n++;
        }
    }
end:
    SJCRS_Unlock();
    pkt->nmsg = n;
}

void SJX_ExecServer(void)
{
    DTX_ExecServer();
}

void SJX_Init(void)
{
    if (sjx_init_cnt == 0) {
        memset(sjx_ee_work, 0, sizeof(sjx_ee_work));
        DTX_Init();
        sjx_wklen = SJX_DTX_SIZE;
        sjx_eewk = (Sint8 *)SJX_ALIGN64((Sint32)sjx_ee_work);
        if (sjx_iopwk0 == NULL) {
            sjx_iopwk0 = sceSifAllocIopHeap(SJX_WORK_SIZE);
            if (sjx_iopwk0 == NULL) {
                scePrintf("E0100301: SJX_Init can't allocate IOP Heap\n");
                for (;;) {
                }
            }
        }
        sjx_iopwk = SJX_ALIGN64((Sint32)sjx_iopwk0);
        sjx_dtx = DTX_Create(0, sjx_eewk, sjx_iopwk, sjx_wklen);
        if (sjx_dtx == NULL) {
            scePrintf("E0100302: SJX_Init can't create DTX\n");
            for (;;) {
            }
        }
        DTX_SetRcvCbf(sjx_dtx, (DTX_CBF)sjx_rcvcbf, NULL);
        DTX_SetSndCbf(sjx_dtx, (DTX_CBF)sjx_sndcbf, NULL);
        DTX_CallUrpc(SJX_FNO_START, NULL, 0, NULL, 0);
    }
    sjx_init_cnt++;
}

void SJX_Finish(void)
{
    if (--sjx_init_cnt == 0) {
        DTX_Destroy(sjx_dtx);
        sjx_dtx = NULL;
        if (sjx_iopwk0 != NULL) {
            sceSifFreeIopHeap(sjx_iopwk0);
            sjx_iopwk0 = NULL;
        }
        DTX_Finish();
    }
}

SJX SJX_Create(SJ sj, SJ rsj, Sint32 id)
{
    SJX sjx;
    Sint32 sbuf[4];
    Sint32 i;

    for (i = 0; i < SJX_MAX_OBJ; i++) {
        sjx = &sjx_obj[i];
        if (sjx->used == 0) {
            break;
        }
    }
    if (i == SJX_MAX_OBJ) {
        return NULL;
    }
    memset(sjx, 0, sizeof(struct _sjx_obj));
    sjx->sj = sj;
    sjx->id = id;
    sjx->rsj = rsj;
    sbuf[0] = (Sint32)sj;
    sbuf[1] = (Sint32)rsj;
    sbuf[2] = id;
    sbuf[3] = (Sint32)sjx;
    sjx->xsjx = DTX_CallUrpc(SJX_FNO_CREATE, sbuf, 4, sbuf, 1);
    if (sjx->xsjx == 0) {
        scePrintf("E0100401: can't create SJX of IOP\n");
        return NULL;
    }
    sjx->used = 1;
    return sjx;
}

void SJX_Destroy(SJX sjx)
{
    Sint32 sbuf[1];

    sbuf[0] = sjx->xsjx;
    DTX_CallUrpc(SJX_FNO_DESTROY, sbuf, 1, NULL, 0);
    sjx->used = 0;
}

void SJX_Reset(SJX sjx)
{
    sjx->rstcnt++;
}
