/* CRI SJ: stream joints, the chunked queues CRI's libraries pass data through. Every kind of joint (memory,
   ring buffer, unified chunk list) sits behind the same table of calls. */
#ifndef CRI_SJ_H
#define CRI_SJ_H

#include "cri_xpt.h"

/* a joint's two lines: its free space and its data */
#define SJ_LIN_FREE 0
#define SJ_LIN_DATA 1

#define SJ_ERR_PRM -3 /* the error code for a line that doesn't exist */

#define SJCK_LEN_MAX 0x7FFFFFFF /* a GetChunk length: all there is */

/* an interface's identity */
typedef struct {
    Uint32 data1;
    Uint16 data2;
    Uint16 data3;
    Uint8 data4[8];
} UUID;

/* a piece of a line: len bytes at data */
typedef struct {
    Sint8 *data;
    Sint32 len;
} SJCK;

typedef struct _sj_if SJ_IF;

/* every joint starts with its table of calls */
typedef struct _sj_obj {
    SJ_IF *vtbl;
} *SJ;

typedef void (*SJ_ERRFN)(void *obj, Sint32 ecode);

struct _sj_if {
    void *QueryInterface; /* unused */
    void *AddRef;         /* unused */
    void *Release;        /* unused */
    void (*Destroy)(SJ sj);
    const UUID *(*GetUuid)(SJ sj);
    void (*Reset)(SJ sj);
    void (*GetChunk)(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck);
    void (*UngetChunk)(SJ sj, Sint32 id, SJCK *ck);
    void (*PutChunk)(SJ sj, Sint32 id, SJCK *ck);
    Sint32 (*GetNumData)(SJ sj, Sint32 id);
    Sint32 (*IsGetChunk)(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte);
    void (*EntryErrFunc)(SJ sj, SJ_ERRFN func, void *obj);
};

void SJCRS_Init(void);
void SJCRS_Lock(void);
void SJCRS_Unlock(void);
void SJERR_CallErr(const Char8 *msg);

extern Char8 *volatile sj_build; /* SJ's version string, read by the joints' Init to keep it linked */

void SJMEM_Init(void);
void SJMEM_Finish(void);
SJ SJMEM_Create(Sint8 *buf, Sint32 bsize);

void SJRBF_Init(void);
void SJRBF_Finish(void);
SJ SJRBF_Create(Sint8 *buf, Sint32 bsize, Sint32 xsize);
Sint8 *SJRBF_GetBufPtr(SJ sj);
Sint32 SJRBF_GetBufSize(SJ sj);
Sint32 SJRBF_GetXtrSize(SJ sj);
void SJRBF_SetFlowCnt(SJ sj, Sint32 id, Sint32 dir, Sint32 cnt);
Sint32 SJRBF_GetFlowCnt(SJ sj, Sint32 id, Sint32 dir);

/* how a unified joint treats its chunks: kept as they were put, or joined to their neighbours and split to fit */
#define SJUNI_MODE_SEPA 0
#define SJUNI_MODE_JOIN 1

void SJUNI_Init(void);
void SJUNI_Finish(void);
SJ SJUNI_Create(Sint32 mode, Sint8 *work, Sint32 wksize);

/* joints made on the IOP, worked through DTX */
void SJRMT_Init(void);
void SJRMT_Finish(void);
SJ SJRBF_CreateRmt(Sint8 *buf, Sint32 bsize, Sint32 xsize);
SJ SJMEM_CreateRmt(Sint8 *buf, Sint32 bsize);
SJ SJUNI_CreateRmt(Sint32 mode, Sint8 *work, Sint32 wksize);
void SJRMT_Destroy(SJ sj);
const UUID *SJRMT_GetUuid(SJ sj);
void SJRMT_Reset(SJ sj);
void SJRMT_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck);
void SJRMT_UngetChunk(SJ sj, Sint32 id, SJCK *ck);
void SJRMT_PutChunk(SJ sj, Sint32 id, SJCK *ck);
Sint32 SJRMT_GetNumData(SJ sj, Sint32 id);
Sint32 SJRMT_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte);

/* SJX: a link that carries a joint's chunks between the EE and the IOP over DTX */
typedef struct _sjx_obj *SJX;

void SJX_Init(void);
void SJX_Finish(void);
void SJX_ExecServer(void);
SJX SJX_Create(SJ sj, SJ rsj, Sint32 id);
void SJX_Destroy(SJX sjx);
void SJX_Reset(SJX sjx);

/* ck1 gets the first nbyte bytes of cki (all of it if shorter) and ck2 the rest */
void SJ_SplitChunk(SJCK *cki, Sint32 nbyte, SJCK *ck1, SJCK *ck2);

/* A tag is a 16-byte header: its name (7 characters) at the start, then its content's length as 7 hex digits at
   SJ_TAG_LEN_OFS. Its content follows it. */
#define SJ_TAG_NAME_LEN 7
#define SJ_TAG_LEN_OFS 8
#define SJ_TAG_HDR_SIZE 16

void SJ_MakeTag(SJCK *ck, const Char8 *name);
void SJ_GetTagContent(Char8 *tag, SJCK *ck);
Char8 *SJ_SearchTag(SJCK *ck, const Char8 *name, const Char8 *endname, SJCK *content);

#endif
