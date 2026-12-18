/* CRI DTR: moves a joint's data to the IOP by SIF DMA, chunk by chunk, into a joint whose buffer is on the IOP. */
#ifndef CRI_DTR_H
#define CRI_DTR_H

#include "cri_sj.h"
#include "cri_xpt.h"

/* a transfer's status */
#define DTR_STAT_STOP 0
#define DTR_STAT_EXEC 1

typedef struct _dtr_obj *DTR;

void DTR_Init(void);
void DTR_Finish(void);
void DTR_ExecServer(void);
DTR DTR_Create(SJ sjs, SJ sjd);
void DTR_Destroy(DTR dtr);
void DTR_Start(DTR dtr);
void DTR_Stop(DTR dtr);
Sint32 DTR_GetStat(DTR dtr);
void DTR_ExecHndl(DTR dtr);

#endif
