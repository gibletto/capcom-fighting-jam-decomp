/* CRI SFD's video frames: the video decoder's frame pool, which the user can lock while showing a frame */
#include "cri_sfd.h"
#include "stddef.h"

static Sint32 sfmpvf_IsChkFirst(SFMPVF_FRM *first, SFMPVF_FRM *frm);

void SFD_LockFrm(SFD sfd, SFD_FRMINF *frminf)
{
    SFMPVF_FRM *frm;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_LOCKFRM);
        return;
    }
    frm = SFMPVF_SearchFrmObj(sfd, frminf);
    if (frm == NULL) {
        SFLIB_SetErr(sfd, SFD_ERR_LOCKFRM_NOFRM);
    } else {
        frm->lock++;
    }
    sfd->plyinf.nlock++;
}

void SFD_UnlockFrm(SFD sfd, SFD_FRMINF *frminf)
{
    SFMPVF_FRM *frm;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_UNLOCKFRM);
        return;
    }
    frm = SFMPVF_SearchFrmObj(sfd, frminf);
    if (frm == NULL) {
        SFLIB_SetErr(sfd, SFD_ERR_UNLOCKFRM_NOFRM);
    } else {
        frm->lock--;
        if (frm->lock < 0) {
            frm->lock = 0;
        }
    }
    sfd->plyinf.nlock--;
}

/* the frame shown as frminf */
SFMPVF_FRM *SFMPVF_SearchFrmObj(SFD sfd, SFD_FRMINF *frminf)
{
    SFMPV_OBJ *mpv;
    SFD_VFRM *vfrm;
    Sint32 i;

    mpv = sfd->trn[SFTRN_VD].work.adr;
    vfrm = sfd->vfrm;
    for (i = 0; i < SFD_VFRM_NUM; i++, vfrm++) {
        if (&vfrm->frminf == frminf) {
            return &mpv->frm[i];
        }
    }
    return NULL;
}

/* the video frame data of frmobj */
SFD_VFRM *SFMPVF_SearchVfrmData(SFD sfd, SFMPVF_FRM *frmobj)
{
    SFMPV_OBJ *mpv;
    SFMPVF_FRM *frm;
    Sint32 i;

    mpv = sfd->trn[SFTRN_VD].work.adr;
    frm = mpv->frm;
    for (i = 0; i < mpv->nfrm; i++, frm++) {
        if (frm == frmobj) {
            return &sfd->vfrm[i];
        }
    }
    return NULL;
}

void SFMPVF_TermDec(SFD sfd)
{
    SFMPV_OBJ *mpv;

    mpv = sfd->trn[SFTRN_VD].work.adr;
    mpv->termdec = 1;
}

Sint32 SFMPVF_IsTermDec(SFD sfd)
{
    SFMPV_OBJ *mpv;

    mpv = sfd->trn[SFTRN_VD].work.adr;
    return mpv->termdec;
}

void SFMPVF_SetGopStat(SFD sfd, Sint32 stat)
{
    SFMPV_OBJ *mpv;

    mpv = sfd->trn[SFTRN_VD].work.adr;
    mpv->gopstat = stat;
}

/* the frames waiting to be shown, or -1 when there are none and decoding has ended */
Sint32 SFMPVF_GetNumFrm(SFD sfd)
{
    SFLIB_CS cs;
    SFMPV_OBJ *mpv;
    SFMPVF_FRM *frm;
    Sint32 i;
    Sint32 n;

    SFLIB_LockCs(&cs);
    mpv = sfd->trn[SFTRN_VD].work.adr;
    n = 0;
    frm = mpv->frm;
    for (i = 0; i < mpv->nfrm; i++, frm++) {
        if (frm->stat == SFMPVF_STAT_STBY || frm->stat == SFMPVF_STAT_REFSTBY) {
            n++;
        }
    }
    if (mpv->termdec == 1 && n == 0) {
        n = -1;
    }
    SFLIB_UnlockCs(&cs);
    return n;
}

/* a free frame, unlocked, to decode into */
SFMPVF_FRM *SFMPVF_AllocFrm(SFD sfd)
{
    SFLIB_CS cs;
    SFMPV_OBJ *mpv;
    SFMPVF_FRM *frm;
    Sint32 i;
    Sint32 nfrm;

    SFLIB_LockCs(&cs);
    mpv = sfd->trn[SFTRN_VD].work.adr;
    nfrm = mpv->nfrm;
    frm = mpv->frm;
    for (i = 0; i < nfrm; i++, frm++) {
        if (frm->stat == SFMPVF_STAT_FREE && frm->lock == 0) {
            frm->stat = SFMPVF_STAT_DEC;
            break;
        }
    }
    if (i == nfrm) {
        frm = NULL;
    }
    SFLIB_UnlockCs(&cs);
    return frm;
}

void SFMPVF_FreeFrm(SFMPVF_FRM *frm)
{
    if (frm != NULL) {
        frm->stat = SFMPVF_STAT_FREE;
    }
}

void SFMPVF_StbyFrm(SFMPVF_FRM *frm)
{
    if (frm != NULL) {
        frm->stat = SFMPVF_STAT_STBY;
    }
}

void SFMPVF_RefStbyFrm(SFMPVF_FRM *frm)
{
    if (frm != NULL) {
        frm->stat = SFMPVF_STAT_REFSTBY;
    }
}

/* shown: kept while a later frame refers to it */
void SFMPVF_EndDrawFrm(SFMPVF_FRM *frm)
{
    if (frm != NULL) {
        if (frm->stat == SFMPVF_STAT_REFSTBY) {
            frm->stat = SFMPVF_STAT_REF;
        } else {
            frm->stat = SFMPVF_STAT_FREE;
        }
    }
}

/* no longer referred to: kept while waiting to be shown */
void SFMPVF_EndRefFrm(SFMPVF_FRM *frm)
{
    if (frm != NULL) {
        if (frm->stat == SFMPVF_STAT_REFSTBY) {
            frm->stat = SFMPVF_STAT_STBY;
        } else {
            frm->stat = SFMPVF_STAT_FREE;
        }
    }
}

/* the first of the frames waiting to be shown; *last is set when it is the last one decoded */
SFMPVF_FRM *SFMPVF_HoldFrm(SFD sfd, Sint32 *last)
{
    SFLIB_CS cs;
    SFMPV_OBJ *mpv;
    SFMPVF_FRM *frm;
    SFMPVF_FRM *first;
    Sint32 i;
    Sint32 nfrm;
    Sint32 n;

    first = NULL;
    n = 0;
    SFLIB_LockCs(&cs);
    mpv = sfd->trn[SFTRN_VD].work.adr;
    nfrm = mpv->nfrm;
    frm = mpv->frm;
    *last = 0;
    for (i = 0; i < nfrm; i++, frm++) {
        if (frm->stat == SFMPVF_STAT_STBY || frm->stat == SFMPVF_STAT_REFSTBY) {
            if (sfmpvf_IsChkFirst(first, frm) != 0) {
                first = frm;
            }
            n++;
        }
    }
    if (n == 1 && mpv->termdec != 0) {
        *last = 1;
    }
    SFLIB_UnlockCs(&cs);
    return first;
}

/* whether the frame after the first waiting one is due */
Sint32 SFMPVF_IsNextFrmReady(SFD sfd)
{
    SFLIB_CS cs;
    SFMPV_OBJ *mpv;
    SFMPVF_FRM *frm;
    SFMPVF_FRM *first;
    SFMPVF_FRM *next;
    Sint32 i;
    Sint32 nfrm;
    Sint32 n;
    Sint32 ready;

    next = NULL;
    first = NULL;
    n = 0;
    SFLIB_LockCs(&cs);
    mpv = sfd->trn[SFTRN_VD].work.adr;
    nfrm = mpv->nfrm;
    frm = mpv->frm;
    for (i = 0; i < nfrm; i++, frm++) {
        if (frm->stat == SFMPVF_STAT_STBY || frm->stat == SFMPVF_STAT_REFSTBY) {
            n++;
            if (sfmpvf_IsChkFirst(first, frm) != 0) {
                next = first;
                first = frm;
            } else if (sfmpvf_IsChkFirst(next, frm) != 0) {
                next = frm;
            }
        }
    }
    ready = 0;
    if (sfd->stat == SFD_STAT_PLAYING && n >= 2) {
        if (SFSET_GetCond(sfd, SFD_COND_TMODE) == SFTIM_TMODE_NONE) {
            ready = 1;
        } else {
            ready = SFTIM_IsGetFrmTimeTunit(sfd, next->time, next->tunit) != 0;
        }
    }
    SFLIB_UnlockCs(&cs);
    return ready;
}

/* whether frm comes before first, or there is no first yet */
static Sint32 sfmpvf_IsChkFirst(SFMPVF_FRM *first, SFMPVF_FRM *frm)
{
    if (first == NULL) {
        return 1;
    }
    return first->time > frm->time;
}
