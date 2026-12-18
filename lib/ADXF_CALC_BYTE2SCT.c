/* CRI ADXF: partitions (AFS files' directories, loaded without waiting), and files opened by name or from a
   partition and read into a buffer or an SJ by an ADXSTM stream */
#include "cri_adxf.h"
#include "cri_adxm.h"
#include "cri_cvfs.h"
#include "cri_sj.h"
#include "eekernel.h"
#include "stddef.h"
#include "string.h"

#define ADXF_LDPT_BUF_SIZE 0x800 /* a partition loads through this much of adxf_ldpt_work */
#define ADXF_LDPT_WORK_SIZE 0x2100
#define ADXF_WAIT_1MS 50000
#define ADXF_STM_MAX_SCT 256
#define ADXF_BIND_NSCT 0xFFFFF /* a file opened by name: all of it */
#define ADXF_AFS_MAX_FILE 0x10000
#define ADXF_BUF_ALIGN 64

/* the little-endian word at p, as AFS files hold them */
#define ADXF_GET_LE32(p) ((p)[0] | ((p)[1] << 8) | ((p)[2] << 16) | ((p)[3] << 24))

Uint8 *adxf_ldpt_buf = NULL;
Sint32 adxf_ldpt_rdsct = 0;
Sint32 adxf_tcnt[10] = {0};
Sint32 adxf_chkp_tcnt[10] = {0};
Sint8 adxf_ldpt_work[ADXF_LDPT_WORK_SIZE] = {0};

Sint32 ADXF_CALC_BYTE2SCT(Sint32 nbyte)
{
    return nbyte / ADXF_DEF_SCT_SIZE + (nbyte % ADXF_DEF_SCT_SIZE > 0);
}

/* records a call (fg 0) or its return (fg 1) in the history */
void adxf_SetCmdHstry(Sint32 cmdid, Sint32 fg, Sint32 prm1, Sint32 prm2, Sint32 prm3)
{
    ADXF_CMD_HSTRY *hstry;

    adxf_hstry_no = adxf_hstry_no % ADXF_CMD_HSTRY_MAX;
    hstry = &adxf_cmd_hstry[adxf_hstry_no];
    if (fg == 0) {
        adxf_cmd_ncall[cmdid]++;
    }
    hstry->cmdid = cmdid;
    hstry->fg = fg;
    hstry->ncall = adxf_cmd_ncall[cmdid];
    hstry->prm[0] = prm1;
    hstry->prm[1] = prm2;
    hstry->prm[2] = prm3;
    adxf_hstry_no++;
}

void adxf_wait_1ms(void)
{
    Sint32 i;

    for (i = 0; i < ADXF_WAIT_1MS; i++) {
    }
}

Sint32 adxf_ChkPrmPt(Sint32 ptid, void *ptinfo)
{
    if (ptid < 0 || ptid >= ADXF_PART_MAX) {
        ADXERR_CallErrFunc1("E9040801:partition ID is range outside.(adxf_ChkPrmPt)");
        return ADXF_ERR_PRM;
    }
    if (ptinfo == NULL) {
        ADXERR_CallErrFunc1("E9040802:'ptinfo' is NULL.(adxf_ChkPrmPt)");
        return ADXF_ERR_PRM;
    }
    return 0;
}

Sint32 ADXF_LoadPartition(Sint32 ptid, Char8 *fname, void *ptinfo)
{
    return ADXF_LoadPartitionEx(ptid, fname, NULL, ptinfo);
}

/* loads the partition, waiting for it */
Sint32 ADXF_LoadPartitionEx(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo)
{
    Sint32 ret;
    Sint32 stat;

    ret = ADXF_LoadPartitionNw(ptid, fname, dir, ptinfo);
    if (ret < 0) {
        return ret;
    }
    while (1) {
        stat = ADXF_GetPtStat(ptid);
        if (stat == ADXF_STAT_READEND) {
            ret = 0;
            break;
        }
        if (stat == ADXF_STAT_ERROR) {
            ret = -1;
            break;
        }
        ADXM_ExecMain();
        adxf_wait_1ms();
    }
    return ret;
}

/* the partition loads read through adxf_ldpt_work, 64-byte aligned */
#define ADXF_LDPT_TMPBUF ((void *)(((Uint32)adxf_ldpt_work + ADXF_BUF_ALIGN) & ~(ADXF_BUF_ALIGN - 1)))

Sint32 ADXF_LoadPartitionNw(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo)
{
    return ADXF_LoadPtNwEx(ptid, fname, dir, ptinfo, ADXF_LDPT_TMPBUF, ADXF_LDPT_BUF_SIZE);
}

Sint32 ADXF_LoadPartitionFromAfsNw(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo)
{
    return ADXF_LoadPtFromAfsNwEx(ptid, afs_ptid, afs_flid, ptinfo, ADXF_LDPT_TMPBUF, ADXF_LDPT_BUF_SIZE);
}

Sint32 ADXF_LoadPartitionFmgLongNw(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo)
{
    return ADXF_LoadPtFmgLongNwEx(ptid, fname, dir, ptinfo, ADXF_LDPT_TMPBUF, ADXF_LDPT_BUF_SIZE);
}

Sint32 ADXF_LoadPartitionFromAfsFmgLongNw(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo)
{
    return ADXF_LoadPtFromAfsFmgLongNwEx(ptid, afs_ptid, afs_flid, ptinfo, ADXF_LDPT_TMPBUF, ADXF_LDPT_BUF_SIZE);
}

Sint32 ADXF_LoadPtNwEx(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo, void *tmpbuf, Sint32 tbsize)
{
    return adxf_LoadPtBothNw(ptid, 0, 0, fname, dir, ptinfo, tmpbuf, tbsize, 0);
}

Sint32 ADXF_LoadPtFromAfsNwEx(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo, void *tmpbuf,
                              Sint32 tbsize)
{
    return adxf_LoadPtBothNw(ptid, afs_ptid, afs_flid, NULL, NULL, ptinfo, tmpbuf, tbsize, 0);
}

Sint32 ADXF_LoadPtFmgLongNwEx(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo, void *tmpbuf, Sint32 tbsize)
{
    return adxf_LoadPtBothNw(ptid, 0, 0, fname, dir, ptinfo, tmpbuf, tbsize, 1);
}

Sint32 ADXF_LoadPtFromAfsFmgLongNwEx(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo, void *tmpbuf,
                                     Sint32 tbsize)
{
    return adxf_LoadPtBothNw(ptid, afs_ptid, afs_flid, NULL, NULL, ptinfo, tmpbuf, tbsize, 1);
}

/* starts reading the AFS file (by name, or a file of a loaded partition when fname is NULL) into tmpbuf, for
   ADXF_GetPtStat to build the partition from */
Sint32 adxf_LoadPtBothNw(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, Char8 *fname, void *dir, void *ptinfo,
                         void *tmpbuf, Sint32 tbsize, Sint32 fmglong)
{
    ADXF_PTINFO *pt = ptinfo;
    Sint32 ofst;
    Sint32 fnsct;
    Sint32 ret;

    if (tmpbuf == NULL) {
        ADXERR_CallErrFunc1("E1110701:'tmpbuf' is null.(load partition)");
        return ADXF_ERR_PRM;
    }
    if (tbsize <= 0) {
        ADXERR_CallErrFunc1("E1110702:'tbsize' <= 0.(load partition)");
        return ADXF_ERR_PRM;
    }
    ret = adxf_ChkPrmPt(ptid, ptinfo);
    if (ret < 0) {
        return ret;
    }
    if (adxf_ldptnw_ptid >= 0) {
        ADXERR_CallErrFunc1("E0042401:multi-load partition.(load partition)");
        return ADXF_ERR_FATAL;
    }
    adxf_ldptnw_ptid = ptid;
    adxf_flno = 0;
    memset(pt, 0, sizeof(ADXF_PTINFO));
    adxf_ptinfo[ptid] = pt;
    pt->next = NULL;
    if (fname == NULL) {
        adxf_ldptnw_hn = ADXF_OpenAfs(afs_ptid, afs_flid);
        if (adxf_ldptnw_hn == NULL) {
            ADXERR_CallErrFunc1("E9040804:can't open file.(load partition)");
            return ADXF_ERR_FATAL;
        }
        ret = ADXF_GetFnameRangeEx(afs_ptid, afs_flid, pt->fname, &dir, &ofst, &fnsct);
        if (ret < 0) {
            return ret;
        }
        pt->ofst = ofst;
    } else {
        adxf_ldptnw_hn = ADXF_Open(fname, dir);
        if (adxf_ldptnw_hn == NULL) {
            ADXERR_CallErrFunc1("E9040804:can't open file.(load partition)");
            return ADXF_ERR_FATAL;
        }
        strncpy(pt->fname, fname, ADXF_FNAME_MAX);
    }
    pt->type = 0;
    pt->rev = fmglong;
    pt->curdir = dir;
    adxf_ldpt_buf = tmpbuf;
    adxf_ldpt_rdsct = tbsize / ADXF_DEF_SCT_SIZE;
    ret = ADXF_ReadNw(adxf_ldptnw_hn, adxf_ldpt_rdsct, tmpbuf);
    if (ret < 0) {
        ADXF_Close(adxf_ldptnw_hn);
        return ret;
    }
    pt->nfile = 0;
    return 0;
}

void adxf_CloseLdptnwHn(void)
{
    ADXF_Close(adxf_ldptnw_hn);
    adxf_ldptnw_hn = NULL;
    adxf_ldptnw_ptid = -1;
    adxf_flno = 0;
    adxf_ldpt_rdsct = 0;
}

void ADXF_StopPtLd(void)
{
    if (adxf_ldptnw_hn == NULL || adxf_ldptnw_ptid < 0) {
        return;
    }
    if (ADXF_GetStat(adxf_ldptnw_hn) != ADXF_STAT_STOP) {
        ADXF_Stop(adxf_ldptnw_hn);
    }
    adxf_CloseLdptnwHn();
}

Sint32 ADXF_GetPtStat(Sint32 ptid)
{
    return ADXF_GetPtStatEx(ptid);
}

/* the partition load's state: as each read of the AFS file ends, its header and file sizes go into the
   partition's table, and the next read starts until every file is in */
Sint32 ADXF_GetPtStatEx(Sint32 ptid)
{
    ADXF_PTINFO *pt;
    Sint32 stat;
    Sint32 i;
    Sint32 nword;
    Sint32 nfile;
    Sint32 sct;
    Uint16 *top_s = NULL;
    Sint32 *top_l = NULL;
    Uint16 *fsct_s = NULL;
    Sint32 *fsct_l = NULL;

    if (ptid != adxf_ldptnw_ptid) {
        ADXERR_CallErrFunc1("E0041303:illigal parameter 'ptid'.(ADXF_GetPtStat)");
        return ADXF_ERR_PRM;
    }
    stat = ADXF_GetStat(adxf_ldptnw_hn);
    if (stat != ADXF_STAT_READEND) {
        return stat;
    }
    pt = adxf_ptinfo[ptid];
    if (pt->rev == 1) {
        top_l = &pt->top;
        fsct_l = &pt->top + 1;
    } else {
        top_s = (Uint16 *)&pt->top;
        fsct_s = (Uint16 *)&pt->top + 1;
    }
    if (pt->nfile == 0) {
        if (memcmp(adxf_ldpt_buf, "AFS", 3) != 0) {
            ADXERR_CallErrFunc1("E0040701:Illigal format(not AFS).(ADXF_GetPtStat)");
            adxf_CloseLdptnwHn();
            return ADXF_STAT_ERROR;
        }
        i = 1;
        nfile = ADXF_GET_LE32(adxf_ldpt_buf + i * 4);
        if (nfile > ADXF_AFS_MAX_FILE) {
            ADXERR_CallErrFunc1("E0040702:Illigal number of file.(ADXF_GetPtStat)");
            adxf_CloseLdptnwHn();
            return ADXF_STAT_ERROR;
        }
        pt->nfile = pt->nentry = adxf_ldpt_buf[i * 4] | (adxf_ldpt_buf[i * 4 + 1] << 8);
        if (pt->rev == 1) {
            pt->size = sizeof(ADXF_PTINFO) + (pt->nfile + 1) * sizeof(Sint32);
        } else {
            pt->size = (sizeof(ADXF_PTINFO) + pt->nfile * sizeof(Uint16)) >> 2 << 2;
        }
        if (pt->rev == 1) {
            *top_l = ADXF_GET_LE32(adxf_ldpt_buf + 8) / ADXF_DEF_SCT_SIZE;
        } else {
            *top_s = ADXF_GET_LE32(adxf_ldpt_buf + 8) / ADXF_DEF_SCT_SIZE;
        }
        i = 3;
    } else {
        i = 1;
    }
    nword = adxf_ldpt_rdsct * (ADXF_DEF_SCT_SIZE / 4);
    for (; i < nword; i += 2) {
        if (pt->rev == 1) {
            fsct_l[adxf_flno++] = ADXF_CALC_BYTE2SCT(ADXF_GET_LE32(adxf_ldpt_buf + i * 4));
        } else {
            sct = ADXF_CALC_BYTE2SCT(ADXF_GET_LE32(adxf_ldpt_buf + i * 4));
            if (sct & 0xFFFF0000) {
                ADXERR_CallErrFunc1("E2122501:AFS file has 128MB or more of inside file.(ADXF_GetPtStat)");
                adxf_CloseLdptnwHn();
                return ADXF_STAT_ERROR;
            }
            fsct_s[adxf_flno++] = sct;
        }
        if (adxf_flno >= pt->nfile) {
            adxf_CloseLdptnwHn();
            stat = ADXF_STAT_READEND;
            break;
        }
    }
    if (i >= nword) {
        if (ADXF_ReadNw(adxf_ldptnw_hn, adxf_ldpt_rdsct, adxf_ldpt_buf) < 0) {
            adxf_CloseLdptnwHn();
            stat = ADXF_STAT_ERROR;
        } else {
            stat = adxf_ldptnw_hn->stat;
        }
    }
    return stat;
}

Sint32 ADXF_GetPtinfoSize(Sint32 ptid)
{
    return adxf_ptinfo[ptid]->size;
}

ADXF adxf_AllocAdxFs(void)
{
    Sint32 i;
    ADXF adxf = NULL;

    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        if (adxf_obj[i].used == 0) {
            adxf = &adxf_obj[i];
            break;
        }
    }
    return adxf;
}

ADXF adxf_CreateAdxFs(void)
{
    ADXF adxf;

    adxf = adxf_AllocAdxFs();
    if (adxf == NULL) {
        return NULL;
    }
    adxf->stm = ADXSTM_Create(NULL, ADXF_STM_MAX_SCT);
    if (adxf->stm == NULL) {
        ADXERR_CallErrFunc1("E02111001:can't create stm handle (adxf_CreateAdxFs)");
        return NULL;
    }
    adxf->stat = ADXF_STAT_STOP;
    adxf->rdstpos = 0;
    adxf->rqrdsct = 0;
    adxf->rdsct = 0;
    adxf->sjflag = 0;
    adxf->rqsct = ADXF_DEF_REQ_RD_SCT;
    adxf->used = 1;
    adxf->sj = NULL;
    adxf->stopnw_flg = 0;
    return adxf;
}

Sint32 adxf_SetFileInfoEx(ADXF adxf, Char8 *fname, void *dir)
{
    if (fname == NULL) {
        ADXERR_CallErrFunc1("E9081901:illigal parameter fname=null.(ADXF_Open)");
        return ADXF_ERR_FATAL;
    }
    adxf->dir = dir;
    adxf->fname = fname;
    adxf->skpos = 0;
    ADXSTM_BindFile(adxf->stm, fname, dir, 0, ADXF_BIND_NSCT);
    if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERROR) {
        ADXSTM_ReleaseFile(adxf->stm);
        return ADXF_ERR_FATAL;
    }
    adxf->fsize = ADXSTM_GetFileLen(adxf->stm);
    adxf->fnsct = ADXSTM_GetFileSct(adxf->stm);
    adxf->fofst = 0;
    adxf->fnsct2 = adxf->fnsct;
    return 0;
}

ADXF ADXF_Open(Char8 *fname, void *atr)
{
    ADXF adxf;

    adxf_SetCmdHstry(ADXF_CMD_OPEN, 0, (Sint32)fname, (Sint32)atr, -1);
    adxf = adxf_CreateAdxFs();
    if (adxf != NULL && adxf_SetFileInfoEx(adxf, fname, atr) < 0) {
        ADXF_Close(adxf);
        adxf = NULL;
    }
    adxf_SetCmdHstry(ADXF_CMD_OPEN, 1, (Sint32)fname, (Sint32)atr, -1);
    return adxf;
}

Sint32 adxf_SetAfsFileInfo(ADXF adxf, Sint32 ptid, Sint32 flid)
{
    Char8 fname[ADXF_FNAME_MAX];
    void *dir;
    Sint32 ofst;
    Sint32 fnsct;

    if (ADXF_GetFnameRangeEx(ptid, flid, fname, &dir, &ofst, &fnsct) < 0) {
        return ADXF_ERR_PRM;
    }
    adxf->ofst = ofst;
    adxf->dir = dir;
    adxf->fname = ADXF_GetFnameFromPt(ptid);
    adxf->skpos = 0;
    adxf->fnsct2 = fnsct;
    adxf->fofst = ofst;
    ADXSTM_BindFile(adxf->stm, adxf->fname, adxf->dir, ofst, fnsct);
    if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERROR) {
        ADXSTM_ReleaseFile(adxf->stm);
        return ADXF_ERR_FATAL;
    }
    adxf->fnsct = fnsct;
    adxf->fsize = fnsct * ADXF_DEF_SCT_SIZE;
    return 0;
}

ADXF ADXF_OpenAfs(Sint32 ptid, Sint32 flid)
{
    ADXF adxf;

    adxf_SetCmdHstry(ADXF_CMD_OPEN_AFS, 0, ptid, flid, -1);
    adxf = adxf_CreateAdxFs();
    if (adxf != NULL && adxf_SetAfsFileInfo(adxf, ptid, flid) < 0) {
        ADXF_Close(adxf);
        adxf = NULL;
    }
    adxf_SetCmdHstry(ADXF_CMD_OPEN_AFS, 1, ptid, flid, -1);
    return adxf;
}

/* destroys the SJ ADXF_ReadNw made, unless the caller gave it */
void adxf_CloseSjStm(ADXF adxf)
{
    SJ sj;

    sj = adxf->sj;
    if (sj == NULL || adxf->sjflag != 0) {
        return;
    }
    if (adxf_ocbi_fg == 1) {
        ADXF_Ocbi(adxf->buf, adxf->bsize);
        sj = adxf->sj;
    }
    adxf->sj = NULL;
    sj->vtbl->Destroy(sj);
}

void ADXF_Close(ADXF adxf)
{
    ADXSTM stm;

    adxf_SetCmdHstry(ADXF_CMD_CLOSE, 0, (Sint32)adxf, -1, -1);
    if (adxf == NULL) {
        return;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        ADXF_Stop(adxf);
    }
    stm = adxf->stm;
    if (stm != NULL) {
        adxf->used = 0;
        adxf->stm = NULL;
        ADXSTM_ReleaseFile(stm);
        ADXSTM_Destroy(stm);
    }
    memset(adxf, 0, sizeof(ADXF_OBJ));
    adxf_SetCmdHstry(ADXF_CMD_CLOSE, 1, (Sint32)adxf, -1, -1);
}

void ADXF_CloseAll(void)
{
    Sint32 i;
    ADXF adxf;

    for (i = 0, adxf = adxf_obj; i < ADXF_OBJ_MAX; i++, adxf++) {
        if (adxf->used == 1) {
            ADXF_Close(adxf);
        }
    }
}

/* starts the stream reading up to nsct sectors from the seek position into sj; returns how many it asked for */
Sint32 adxf_read_sj32(ADXF adxf, Sint32 nsct, SJ sj)
{
    Sint32 rqsct;
    Sint32 ret;

    if (ADXSTM_GetStat(adxf->stm) != ADXSTM_STAT_STOP) {
        ADXSTM_Stop(adxf->stm);
    }
    ADXCRS_Lock();
    rqsct = adxf->fnsct - adxf->skpos;
    if (nsct < rqsct) {
        rqsct = nsct;
    }
    adxf->rdsct = 0;
    adxf->rdstpos = adxf->ofst + adxf->skpos;
    adxf->rqrdsct = rqsct;
    if (rqsct == 0) {
        adxf->stat = ADXF_STAT_READEND;
        ret = 0;
    } else {
        ADXSTM_SetEos(adxf->stm, -1);
        ADXSTM_SetSj(adxf->stm, sj);
        ADXSTM_SetReqRdSize(adxf->stm, adxf->rqsct);
        adxf->stat = ADXF_STAT_READING;
        adxf->stopnw_flg = 0;
        ADXSTM_SetPause(adxf->stm, 0);
        ADXSTM_Seek(adxf->stm, adxf->skpos);
        ADXSTM_Start2(adxf->stm, adxf->rqrdsct);
        ret = adxf->rqrdsct;
    }
    ADXCRS_Unlock();
    return ret;
}

Sint32 ADXF_ReadSj32(ADXF adxf, Sint32 nsct, SJ sj)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040811:'adxf' is NULL.(ADXF_ReadSj32)");
        return ADXF_ERR_PRM;
    }
    if (nsct < 0) {
        ADXERR_CallErrFunc1("E9040812:'nsct'is negative.(ADXF_ReadSj32)");
        return ADXF_ERR_PRM;
    }
    if (sj == NULL) {
        ADXERR_CallErrFunc1("E9040813:'sj'is NULL.(ADXF_ReadSj32)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        return 0;
    }
    nsct = adxf_read_sj32(adxf, nsct, sj);
    adxf->sjflag = 1;
    return nsct;
}

Sint32 ADXF_ReadSj(ADXF adxf, Sint32 nsct, SJ sj)
{
    return ADXF_ReadSj32(adxf, nsct, sj);
}

/* starts reading nsct sectors into buf, through an SJ of its own */
Sint32 ADXF_ReadNw32(ADXF adxf, Sint32 nsct, void *buf)
{
    SJ sj;
    Sint32 bsize;
    Sint32 ret;

    adxf_SetCmdHstry(ADXF_CMD_READ_NW32, 0, (Sint32)adxf, nsct, (Sint32)buf);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040816:'adxf' is NULL.(ADXF_ReadNw32)");
        return ADXF_ERR_PRM;
    }
    if (nsct < 0) {
        ADXERR_CallErrFunc1("E9040817:'nsct' is negative.(ADXF_ReadNw32)");
        return ADXF_ERR_PRM;
    }
    if (buf == NULL) {
        ADXERR_CallErrFunc1("E9040818:'buf' is NULL.(ADXF_ReadNw32)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        return 0;
    }
    if (adxf->sj != NULL) {
        ADXERR_CallErrFunc1("E9040821:'sj' must be NULL.(ADXF_ReadNw32)");
        return ADXF_ERR_FATAL;
    }
    bsize = nsct * ADXF_DEF_SCT_SIZE;
    sj = SJRBF_Create(buf, bsize, 0);
    if (sj == NULL) {
        return ADXF_ERR_INTERNAL;
    }
    ADXCRS_Lock();
    adxf->buf = buf;
    adxf->sj = sj;
    adxf->bsize = bsize;
    if (adxf_ocbi_fg == 1) {
        ADXF_Ocbi(buf, bsize);
    }
    ADXCRS_Unlock();
    ret = adxf_read_sj32(adxf, nsct, adxf->sj);
    if (ret <= 0) {
        ADXCRS_Lock();
        if (adxf->sj != NULL) {
            adxf->sj->vtbl->Destroy(adxf->sj);
            adxf->sj = NULL;
        }
        ADXCRS_Unlock();
    }
    adxf->sjflag = 0;
    adxf_SetCmdHstry(ADXF_CMD_READ_NW32, 1, (Sint32)adxf, nsct, (Sint32)buf);
    return ret;
}

Sint32 ADXF_ReadNw(ADXF adxf, Sint32 nsct, void *buf)
{
    if ((Uint32)buf % ADXF_BUF_ALIGN != 0) {
        ADXERR_CallErrFunc1("E0120401:'buf' isn't 64byte alignment.(ADXF_ReadNw)");
        return ADXF_ERR_PRM;
    }
    return ADXF_ReadNw32(adxf, nsct, buf);
}

Sint32 ADXF_Stop(ADXF adxf)
{
    adxf_SetCmdHstry(ADXF_CMD_STOP, 0, (Sint32)adxf, -1, -1);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040822:'adxf' is NULL.(ADXF_Stop)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_STOP) {
        return adxf->skpos;
    }
    if (adxf->stat == ADXF_STAT_READEND) {
        adxf->stat = ADXF_STAT_STOP;
        return adxf->skpos;
    }
    if (adxf->stm == NULL) {
        ADXERR_CallErrFunc1("E9040823:'adxf->stm' is NULL.(ADXF_Stop)");
        return ADXF_ERR_FATAL;
    }
    ADXSTM_Stop(adxf->stm);
    ADXCRS_Lock();
    adxf->rdsct = ADXSTM_Tell(adxf->stm) - adxf->skpos;
    adxf_CloseSjStm(adxf);
    adxf->stat = ADXF_STAT_STOP;
    ADXCRS_Unlock();
    adxf_SetCmdHstry(ADXF_CMD_STOP, 1, (Sint32)adxf, -1, -1);
    return adxf->skpos;
}

Sint32 ADXF_StopNw(ADXF adxf)
{
    adxf_SetCmdHstry(ADXF_CMD_STOP_NW, 0, (Sint32)adxf, -1, -1);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E2092301:'adxf' is NULL.(ADXF_StopNw)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_STOP) {
        return adxf->skpos;
    }
    if (adxf->stat == ADXF_STAT_READEND) {
        adxf->stat = ADXF_STAT_STOP;
        return adxf->skpos;
    }
    if (adxf->stm == NULL) {
        ADXERR_CallErrFunc1("E2092302:'adxf->stm' is NULL.(ADXF_StopNw)");
        return ADXF_ERR_FATAL;
    }
    ADXSTM_StopNw(adxf->stm);
    adxf->stopnw_flg = 1;
    adxf_SetCmdHstry(ADXF_CMD_STOP_NW, 1, (Sint32)adxf, -1, -1);
    return adxf->skpos;
}

/* follows a file's stream: a read that has ended (or failed) moves the seek position on and frees the SJ */
void adxf_ExecOne(ADXF adxf)
{
    Sint32 stat;

    if (adxf->stat == ADXF_STAT_READING) {
        adxf->stat = ADXSTM_GetStat(adxf->stm);
        adxf->rdsct = ADXSTM_Tell(adxf->stm) - adxf->skpos;
        if (adxf->stat == ADXF_STAT_READEND || adxf->stat == ADXF_STAT_ERROR) {
            adxf->skpos += adxf->rdsct;
            adxf_CloseSjStm(adxf);
        }
    }
    if (adxf->stopnw_flg == 1) {
        stat = ADXSTM_GetStat(adxf->stm);
        if (stat == ADXSTM_STAT_STOP) {
            adxf->rdsct = ADXSTM_Tell(adxf->stm) - adxf->skpos;
            adxf_CloseSjStm(adxf);
            adxf->stat = stat;
            adxf->stopnw_flg = 0;
        }
    }
}

void ADXF_ExecServer(void)
{
    Sint32 i;
    ADXF adxf;

    ADXCRS_Lock();
    for (i = 0, adxf = adxf_obj; i < ADXF_OBJ_MAX; i++, adxf++) {
        if (adxf->used == 1) {
            adxf_ExecOne(adxf);
        }
    }
    ADXCRS_Unlock();
}

Sint32 ADXF_Seek(ADXF adxf, Sint32 pos, Sint32 type)
{
    adxf_SetCmdHstry(ADXF_CMD_SEEK, 0, (Sint32)adxf, pos, type);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040825:'adxf' is NULL.(ADXF_Seek)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        ADXF_Stop(adxf);
    }
    if (type == ADXF_SEEK_SET) {
        adxf->skpos = pos;
    } else if (type == ADXF_SEEK_CUR) {
        adxf->skpos += pos;
    } else if (type == ADXF_SEEK_END) {
        adxf->skpos = adxf->fnsct + pos;
    } else {
        ADXERR_CallErrFunc1("E9040826:'type' is illigal.(ADXF_Seek)");
        return ADXF_ERR_PRM;
    }
    if (adxf->skpos < 0) {
        adxf->skpos = 0;
    } else if (adxf->skpos > adxf->fnsct) {
        adxf->skpos = adxf->fnsct;
    }
    adxf_SetCmdHstry(ADXF_CMD_SEEK, 1, (Sint32)adxf, pos, type);
    return adxf->skpos;
}

Sint32 ADXF_Tell(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040827:'adxf' is NULL.(ADXF_Tell)");
        return ADXF_ERR_PRM;
    }
    return adxf->skpos;
}

/* the file's size in sectors; a file bound whole (by name) is opened to find it */
Sint32 ADXF_GetFsizeSct(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040828:'adxf' is NULL.(ADXF_GetFsizeSct)");
        return ADXF_ERR_PRM;
    }
    if (adxf->fnsct >= ADXF_BIND_NSCT) {
        ADXSTM_OpenCvfs(adxf->stm);
        if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERROR) {
            return ADXF_ERR_FSIZE;
        }
    }
    adxf->fnsct = ADXSTM_GetFileSct(adxf->stm);
    return adxf->fnsct;
}

Sint32 ADXF_GetFsizeByte(ADXF adxf)
{
    return ADXF_GetFsizeSct(adxf) * ADXF_DEF_SCT_SIZE;
}

Sint32 ADXF_GetNumReqSct(ADXF adxf, Sint32 *seekpos)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040830:'adxf' is NULL.(ADXF_GetNumReqSct)");
        *seekpos = 0;
        return ADXF_ERR_PRM;
    }
    *seekpos = adxf->rdstpos;
    return adxf->rqrdsct;
}

Sint32 ADXF_GetNumReadSct(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040831:'adxf' is NULL.(ADXF_GetNumReadSct)");
        return ADXF_ERR_PRM;
    }
    return adxf->rdsct;
}

Sint32 ADXF_GetStat(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040832:'adxf' is NULL.(ADXF_GetStat)");
        return ADXF_ERR_PRM;
    }
    return adxf->stat;
}

Sint32 adxf_ChkPrmGfr(Sint32 ptid, Sint32 flid)
{
    if (ptid < 0 || ptid >= ADXF_PART_MAX) {
        ADXERR_CallErrFunc1("E9040828:'ptid' is range outside.");
        return ADXF_ERR_PRM;
    }
    if (adxf_ptinfo[ptid] == NULL) {
        ADXERR_CallErrFunc1("E9040828:'ptid' is range outside.");
        return ADXF_ERR_PRM;
    }
    if (flid < 0 || flid >= adxf_ptinfo[ptid]->nfile) {
        ADXERR_CallErrFunc1("E9040828:'flid' is range outside.");
        return ADXF_ERR_PRM;
    }
    return 0;
}

Sint32 ADXF_GetFnameRange(Sint32 ptid, Sint32 flid, Char8 *fname, Sint32 *ofst, Sint32 *fnsct)
{
    void *dir;

    return ADXF_GetFnameRangeEx(ptid, flid, fname, &dir, ofst, fnsct);
}

/* the AFS file's name and directory, and the file's first sector and length in it */
Sint32 ADXF_GetFnameRangeEx(Sint32 ptid, Sint32 flid, Char8 *fname, void **dir, Sint32 *ofst, Sint32 *fnsct)
{
    ADXF_PTINFO *pt;
    Sint32 ret;
    Sint32 sct;
    Sint32 i;

    ret = adxf_ChkPrmGfr(ptid, flid);
    if (ret < 0) {
        *dir = NULL;
        *ofst = -1;
        *fnsct = -1;
        return ret;
    }
    pt = adxf_ptinfo[ptid];
    if (pt->rev == 1) {
        Sint32 *fsct;

        sct = pt->top;
        fsct = &pt->top + 1;
        for (i = 0; i < flid; i++) {
            sct += fsct[i];
        }
        *fnsct = fsct[flid];
    } else {
        Uint16 *fsct;

        sct = *(Uint16 *)&pt->top;
        fsct = (Uint16 *)&pt->top + 1;
        for (i = 0; i < flid; i++) {
            sct += fsct[i];
        }
        *fnsct = fsct[flid];
    }
    strncpy(fname, pt->fname, ADXF_FNAME_MAX);
    *dir = pt->curdir;
    *ofst = pt->ofst + sct;
    return ret;
}

Char8 *ADXF_GetFnameFromPt(Sint32 ptid)
{
    return adxf_ptinfo[ptid]->fname;
}

void ADXF_SetOcbiSw(Sint32 sw)
{
    adxf_ocbi_fg = sw;
}

void ADXF_SetReqRdSct(ADXF adxf, Sint32 nsct)
{
    if (adxf->stat == ADXF_STAT_READING) {
        ADXERR_CallErrFunc1("E0041201:state is reading(ADXF_SetReqRdSct)");
        return;
    }
    adxf->rqsct = nsct;
}

Sint32 ADXF_GetStatRead(ADXF adxf)
{
    ADXSTM stm;

    if (adxf == NULL) {
        return 0;
    }
    stm = adxf->stm;
    if (stm == NULL) {
        return 0;
    }
    return ADXSTM_GetReadFlg(stm);
}

Sint32 ADXF_GetFileSize(Char8 *fname)
{
    return cvFsGetFileSize(fname);
}
