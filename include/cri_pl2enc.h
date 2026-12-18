/* CRI PL2ENC: Dolby Pro Logic II encoding of a mono source into a stereo pair, placed by its position. */
#ifndef CRI_PL2ENC_H
#define CRI_PL2ENC_H

#include "cri_xpt.h"

#define PL2ENC_DLY_LEN 96   /* the longest delay, in samples */
#define PL2ENC_POS_MAX 127  /* a position runs from -127 to 127 on each axis */
#define PL2ENC_MIN_WKSIZE 0x400

typedef struct _pl2enc_obj {
    void *work;
    Sint32 wksize;
    Sint32 *dly_l; /* the surround signal's delay line, each side */
    Sint32 *dly_r;
    Sint32 sfreq;
    Sint32 dlypos; /* where the delay lines are read and written next */
    Sint32 dlylen; /* the surround delay: about 1.3 ms of samples */
    Sint32 gain_l; /* pl2enc_gain_tbl's indices: left and right from x */
    Sint32 gain_r;
    Sint32 gain_f; /* front and back from y */
    Sint32 gain_s;
} PL2ENC_OBJ;

typedef PL2ENC_OBJ *PL2ENC;

typedef void (*PL2ENC_ERRFN)(void *obj, Char8 *msg);

void PL2ENC_Lock(void);
void PL2ENC_Unlock(void);
void PL2ENC_SetCbErr(PL2ENC_ERRFN func, void *obj);
void PL2ENC_Init(void *prm);
void PL2ENC_Finish(void *prm);
PL2ENC PL2ENC_Create(void *work, Sint32 wksize);
void PL2ENC_Destroy(PL2ENC pl2);
void PL2ENC_Reset(PL2ENC pl2);
void PL2ENC_Encode(PL2ENC pl2, Sint16 smpl, Sint16 *l, Sint16 *r);
void PL2ENC_Encode32(PL2ENC pl2, Sint16 *smpl, Sint16 *l, Sint16 *r);
void PL2ENC_SetPos(PL2ENC pl2, Sint32 x, Sint32 y);
void PL2ENC_SetFrequency(PL2ENC pl2, Sint32 sfreq);

#endif
