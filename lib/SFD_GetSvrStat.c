/* CRI SFD's conditions (each handle's settings, and the library's for handles to come) and its information
   queries */
#include "cri_sfd.h"

#include "stddef.h"

static void sfset_SetCondAll(Sint32 id, Sint32 val);
static void sfset_SetUsrCond(SFD sfd, Sint32 id, Sint32 val);
static Sint32 sfset_IsCondValid(SFD sfd, Sint32 id, Sint32 val);

Sint32 SFD_GetSvrStat(void)
{
    return SFPLY_DecideSvrStat();
}

Sint32 SFD_GetHnStat(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_GETHNSTAT);
    }
    return sfd->stat;
}

/* with no handle, sets it for every handle and as the library's default */
Sint32 SFD_SetCond(SFD sfd, Sint32 id, Sint32 val)
{
    if (sfd == NULL) {
        sfset_SetCondAll(id, val);
        SFLIB_libwork.cond[id] = val;
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_SETCOND);
        }
        SFSET_SetCond(sfd, id, val);
        sfset_SetUsrCond(sfd, id, val);
    }
    return 0;
}

static void sfset_SetCondAll(Sint32 id, Sint32 val)
{
    SFD *hn;
    Sint32 i;

    hn = SFLIB_libwork.hn;
    for (i = 0; i < SFD_NHN; i++) {
        if (hn[i] != NULL) {
            SFSET_SetCond(hn[i], id, val);
        }
    }
}

void SFSET_SetCond(SFD sfd, Sint32 id, Sint32 val)
{
    if (sfset_IsCondValid(sfd, id, val)) {
        sfd->cond[id] = val;
    }
}

static void sfset_SetUsrCond(SFD sfd, Sint32 id, Sint32 val)
{
    if (sfset_IsCondValid(sfd, id, val)) {
        sfd->cond2[id] = val;
    }
}

/* video or audio can only be turned on when its decoder is there */
static Sint32 sfset_IsCondValid(SFD sfd, Sint32 id, Sint32 val)
{
    if (id == SFD_COND_AUDIO && val == 1 && SFTRN_IsSetup(sfd, SFTRN_AD) == 0) {
        return 0;
    }
    if (id == SFD_COND_VIDEO && val == 1 && SFTRN_IsSetup(sfd, SFTRN_VD) == 0) {
        return 0;
    }
    return 1;
}

Sint32 SFD_GetCond(SFD sfd, Sint32 id, Sint32 *val)
{
    if (sfd == NULL) {
        *val = SFLIB_libwork.cond[id];
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_GETCOND);
        }
        *val = SFSET_GetCond(sfd, id);
    }
    return 0;
}

Sint32 SFSET_GetCond(SFD sfd, Sint32 id)
{
    return sfd->cond[id];
}

Sint32 SFD_GetMvInf(SFD sfd, SFD_MVINF *mvinf)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETMVINF);
    }
    *mvinf = sfd->mvinf;
    return 0;
}

Sint32 SFD_GetPlyInf(SFD sfd, SFD_PLYINF *plyinf)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETPLYINF);
    }
    *plyinf = sfd->plyinf;
    return 0;
}

/* the sums, with the second to fourth also added into the first */
Sint32 SFD_GetTmrInf(SFD sfd, SFD_TMRINF *tmrinf)
{
    Sint32 i;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETTMRINF);
    }
    *tmrinf = sfd->tmrinf;
    for (i = 1; i < 4; i++) {
        tmrinf->tsum[0].sum += tmrinf->tsum[i].sum;
        tmrinf->tsum[0].min = (tmrinf->tsum[i].min < tmrinf->tsum[0].min) ? tmrinf->tsum[i].min : tmrinf->tsum[0].min;
        tmrinf->tsum[0].max = (tmrinf->tsum[i].max > tmrinf->tsum[0].max) ? tmrinf->tsum[i].max : tmrinf->tsum[0].max;
        tmrinf->tsum[0].count += tmrinf->tsum[i].count;
    }
    return 0;
}

Sint32 SFD_GetTrHn(SFD sfd, Sint32 trno, void **hn)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETTRHN);
    }
    SFSET_GetTrHn(sfd, trno, hn);
    return 0;
}

/* a transfer's handle: the first thing in its work */
void SFSET_GetTrHn(SFD sfd, Sint32 trno, void **hn)
{
    void **work;

    work = sfd->trn[trno].work.adr;
    if (work == NULL) {
        *hn = NULL;
    } else {
        *hn = *work;
    }
}

Sint32 SFD_GetSofdecHeader(SFD sfd, Uint8 **hdr, Sint32 *size)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETSOFDECHEADER);
    }
    if (sfd->fhd.flg != 0) {
        *hdr = sfd->fhd.hdr;
        *size = sfd->fhd.size;
    } else {
        *hdr = NULL;
        *size = 0;
    }
    return 0;
}
