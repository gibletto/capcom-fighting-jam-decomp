/* CRI SFD's library: its setup and closing, its errors, and the checks on a handle. */
#include "cri_adxm.h"
#include "cri_mem.h"
#include "cri_sfd.h"
#include "cri_sj.h"
#include "cri_uty.h"
#include "stddef.h"

SFD sfd_hn_last = NULL; /* the handle last checked */
SFLIB_WORK SFLIB_libwork = {0};
Sint32 sflib_sizeof_sfdhn = 0;

const Char8 SFLIB_version_str[] = "\nCRI SFD/PS2EE Ver.1.868 Build:Sep 18 2003 14:04:46\n\0Append: GCC2096 SCE2810\n";

static const Char8 *volatile cri_verstr_ptr;

static Sint32 sflib_InitLibWork(SFD_INIPRM *iprm);
static void sflib_InitResetPara(SFLIB_WORK *libwork);
static void sflib_InitErr(SFD_ERRINF *errinf);
static void sflib_SetErrSub(SFD_ERRINF *errinf, Sint32 ecode);
static void sflib_SetErrFnSub(SFD_ERRINF *errinf, SFD_ERRFN func, void *obj);
static void sflib_InitBaseLib(void);
static void sflib_FinishBaseLib(void);
static void sflib_InitSub(void);
static void sflib_FinishSub(void);
static void sflib_InitCs(void);
static void sflib_FinishCs(void);

const Char8 *SFD_GetVersionStr(void)
{
    return SFLIB_version_str;
}

/* whether the caller was built against this library's handle */
Sint32 SFD_IsVersionCompatible(const Char8 *verstr, Sint32 hnsize)
{
    return hnsize == sizeof(SFD_OBJ);
}

Sint32 SFD_Init(SFD_INIPRM *iprm)
{
    Sint32 ecode;

    cri_verstr_ptr = SFLIB_version_str;
    sflib_sizeof_sfdhn = sizeof(SFD_OBJ);
    sflib_InitBaseLib();
    ecode = sflib_InitLibWork(iprm);
    if (ecode != 0) {
        return ecode;
    }
    sflib_InitSub();
    sflib_InitCs();
    return 0;
}

static Sint32 sflib_InitLibWork(SFD_INIPRM *iprm)
{
    SFLIB_WORK *libwork = &SFLIB_libwork;
    Sint32 ecode;
    Sint32 i;

    UTY_MemsetDword(libwork, 0, sizeof(SFLIB_WORK) / 4);
    MEM_Copy(libwork->cond, SFPLY_cond_dfl, sizeof(libwork->cond));
    libwork->iprm = *iprm;
    libwork->svrstat = SFD_SVRSTAT_IDLE;
    sflib_InitErr(&libwork->err);
    SFTIM_Init(&libwork->tim, iprm->vhz);
    SFBUF_Init(&libwork->buf);
    sflib_InitResetPara(libwork);
    for (i = 0; i < SFD_NHN; i++) {
        libwork->hn[i] = NULL;
    }
    ecode = SFTRN_Init(&SFLIB_libwork.trn, iprm->trentry);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

static void sflib_InitResetPara(SFLIB_WORK *libwork)
{
    Sint32 *para = libwork->reset_para;

    para[0] = 0;
    para[1] = 0;
}

Sint32 SFD_Finish(void)
{
    Sint32 ecode;
    Sint32 ret;
    Sint32 i;
    SFD *hn;

    ret = 0;
    hn = SFLIB_libwork.hn;
    for (i = 0; i < SFD_NHN; i++) {
        if (hn[i] != NULL) {
            ret = SFD_Destroy(hn[i]);
        }
    }
    SFTIM_Finish(&SFLIB_libwork.tim);
    SFBUF_Finish(&SFLIB_libwork.buf);
    ecode = SFTRN_Finish(&SFLIB_libwork.trn);
    sflib_FinishCs();
    sflib_FinishSub();
    sflib_FinishBaseLib();
    if (ecode != 0) {
        return ecode;
    }
    return ret;
}

static void sflib_InitErr(SFD_ERRINF *errinf)
{
    SFLIB_InitErrInf(errinf);
}

void SFLIB_InitErrInf(SFD_ERRINF *errinf)
{
    errinf->func = NULL;
    errinf->obj = NULL;
    errinf->code = 0;
    errinf->nerr = 0;
    errinf->nrcvr = 0;
}

/* keeps the first error and tells of each; a handle with an error stops */
Sint32 SFLIB_SetErr(SFD sfd, Sint32 ecode)
{
    if (ecode == 0) {
        return 0;
    }
    if (sfd == NULL) {
        sflib_SetErrSub(&SFLIB_libwork.err, ecode);
    } else {
        sflib_SetErrSub(&sfd->err, ecode);
        if (sfd->stat > 0) {
            sfd->stat = -sfd->stat;
        }
    }
    return ecode;
}

static void sflib_SetErrSub(SFD_ERRINF *errinf, Sint32 ecode)
{
    if (errinf->code == 0) {
        errinf->code = ecode;
    }
    if (ecode != 0 && errinf->func != NULL) {
        errinf->func(errinf->obj, ecode);
    }
}

Sint32 SFD_SetErrFn(SFD sfd, SFD_ERRFN func, void *obj)
{
    if (sfd == NULL) {
        sflib_SetErrFnSub(&SFLIB_libwork.err, func, obj);
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_SETERRFN);
        }
        sflib_SetErrFnSub(&sfd->err, func, obj);
    }
    return 0;
}

static void sflib_SetErrFnSub(SFD_ERRINF *errinf, SFD_ERRFN func, void *obj)
{
    errinf->func = func;
    errinf->obj = obj;
}

Sint32 SFD_GetErrInf(SFD sfd, SFD_ERRINF *errinf)
{
    if (sfd == NULL) {
        *errinf = SFLIB_libwork.err;
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_GETERRINF);
        }
        *errinf = sfd->err;
    }
    return 0;
}

Sint32 SFLIB_CheckHn(SFD sfd)
{
    sfd_hn_last = sfd;
    if (sfd == NULL) {
        return -1;
    }
    if (sfd->stat == 0) {
        return -1;
    }
    return 0;
}

static void sflib_InitBaseLib(void)
{
    SJRBF_Init();
}

static void sflib_FinishBaseLib(void)
{
    SJRBF_Finish();
}

static void sflib_InitSub(void)
{
    SFPLY_Init();
    SFHDS_Init();
}

static void sflib_FinishSub(void)
{
    SFHDS_Finish();
}

/* the critical section is ADXM's, which needs no setting up */
static void sflib_InitCs(void)
{
}

static void sflib_FinishCs(void)
{
}

void SFLIB_LockCs(SFLIB_CS *cs)
{
    ADXM_Lock();
}

void SFLIB_UnlockCs(SFLIB_CS *cs)
{
    ADXM_Unlock();
}
