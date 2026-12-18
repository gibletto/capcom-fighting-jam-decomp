/* CRI DTX: the EE's side of the RPC link to CRI's IOP modules. */
#ifndef CRI_DTX_H
#define CRI_DTX_H

#include "cri_xpt.h"

typedef struct _dtx_obj *DTX;

/* called with the buffer of a transfer: rcv as data arrives from the IOP, snd to fill one going to it */
typedef void (*DTX_CBF)(void *obj, void *buf, Sint32 bsize);

void DTX_Init(void);
void DTX_Finish(void);
void DTX_ExecServer(void);
DTX DTX_Open(Sint32 id);
void DTX_Close(DTX dtx);
DTX DTX_Create(Sint32 id, void *eewk, Sint32 iopwk, Sint32 wklen);
void DTX_Destroy(DTX dtx);
void DTX_SetRcvCbf(DTX dtx, DTX_CBF func, void *obj);
void DTX_SetSndCbf(DTX dtx, DTX_CBF func, void *obj);
void DTX_ExecHndl(DTX dtx);
/* runs IOP function fno with nsbuf words from sbuf; its nrbuf words of reply land in rbuf. Returns the reply's
   first word. */
Sint32 DTX_CallUrpc(Sint32 fno, Sint32 *sbuf, Sint32 nsbuf, Sint32 *rbuf, Sint32 nrbuf);

extern Sint32 dtx_send_sw; /* 1: the links may send to the IOP */

#endif
