/* CRI SFD's Sofdec header: finding it at the start of the stream and reading its figures through SFH */
#include "cri_sfd.h"
#include "cri_mem.h"
#include "cri_sfh.h"
#include "stddef.h"

static Sint32 sfhds_IsPrvate2PketStart(Uint8 *adr);
static Sint32 sfhds_ReadLong(Uint8 *adr);
static Sint32 sfhds_SetHdrRaw(SFD sfd, Uint8 *adr, Sint32 size);
static void sfhds_SetHdrSeek(SFD sfd);
static void sfhds_CopyFhd(SFHDS_FHD *dst, SFHDS_FHD *src);
static SFHDS_FHD *sfhds_GetHd(SFD sfd);
static void sfhds_DoProcessHdr(SFH sfh, SFHDS_FHD *fhd);
static void sfhds_AnlyHead(SFH sfh, SFHDS_FHD *fhd);
static void sfhds_AnlySys(SFH sfh, SFHDS_SYS *sys);
static Sint32 sfhds_AnlyUsedStmid(SFH sfh, Sint32 first, Sint32 last);
static void sfhds_AnlyAudio(SFH sfh, Sint32 stmid, SFHDS_AUD *aud);
static void sfhds_AnlyVideo(SFH sfh, Sint32 stmid, SFHDS_VID *vid);
static Sint32 sfhds_CallN(SFH sfh, SFH_ANLYFN fn);
static Sint32 sfhds_CallS(SFH sfh, Sint32 stmid, SFH_ANLYELEMFN fn);
static void sfhds_SetMvInf(SFD sfd);

/* SFH's handles, for reading a header */
#define SFHDS_SFH_NUM 32
static SFH_OBJ sfhds_sfhlib_work[SFHDS_SFH_NUM];

void SFHDS_Init(void)
{
    SFH_Init(SFHDS_SFH_NUM, sfhds_sfhlib_work);
}

void SFHDS_Finish(void)
{
    SFH_Finish();
}

void SFHDS_InitFhd(SFHDS_FHD *fhd)
{
    fhd->flg = 0;
    fhd->ver = 0;
    fhd->rev = 0;
    fhd->brate = 0;
    fhd->size = 0;
}

void SFHDS_FinishFhd(SFHDS_FHD *fhd)
{
    fhd->flg = 0;
    fhd->brate = 0;
    fhd->size = 0;
}

/* takes the header from the start of a packet of the system decoder's stream type 2, private stream 2; *set is
   whether it is now the handle's */
Sint32 SFHDS_SetHdr(SFD sfd, Sint32 type, Uint8 *adr, Sint32 size, Sint32 *set)
{
    *set = 0;
    if (type != 2) {
        return 0;
    }
    adr -= 6;
    size += 6;
    if (sfhds_IsPrvate2PketStart(adr) == 0) {
        adr -= 2;
        size += 2;
        if (sfhds_IsPrvate2PketStart(adr) == 0) {
            return 0;
        }
    }
    adr -= 12;
    size += 12;
    if (SFHDS_IsSfdHeader(adr, size) == 0) {
        return 0;
    }
    *set = sfhds_SetHdrRaw(sfd, adr, size);
    return 1;
}

static Sint32 sfhds_IsPrvate2PketStart(Uint8 *adr)
{
    return sfhds_ReadLong(adr) == 0x1BF;
}

static Sint32 sfhds_ReadLong(Uint8 *adr)
{
    return ((((adr[0] << 8) | adr[1]) << 8 | adr[2]) << 8) | adr[3];
}

Sint32 SFHDS_IsSfdHeader(Uint8 *adr, Sint32 size)
{
    SFH sfh;
    Sint32 flg;

    sfh = SFH_Create(adr, size);
    if (sfh == NULL) {
        return 0;
    }
    if (SFH_IsSfdHeader(sfh, &flg) == 0) {
        flg = 0;
    }
    SFH_Destroy(sfh);
    return flg;
}

/* a handle keeps the first header it is given */
static Sint32 sfhds_SetHdrRaw(SFD sfd, Uint8 *adr, Sint32 size)
{
    SFHDS_FHD *fhd;
    Sint32 len;

    fhd = &sfd->fhd;
    if (fhd->flg != 0) {
        return 0;
    }
    len = (size > SFD_HDR_SIZE) ? SFD_HDR_SIZE : size;
    MEM_Copy(sfd->fhd.hdr, adr, len);
    fhd->size = len;
    SFHDS_ProcessHdr(fhd);
    sfhds_SetMvInf(sfd);
    sfhds_SetHdrSeek(sfd);
    return 1;
}

/* the seek information keeps a copy */
static void sfhds_SetHdrSeek(SFD sfd)
{
    SFHDS_FHD *hd;

    hd = sfhds_GetHd(sfd);
    if (hd != NULL) {
        sfhds_CopyFhd(hd, &sfd->fhd);
    }
}

static void sfhds_CopyFhd(SFHDS_FHD *dst, SFHDS_FHD *src)
{
    *dst = *src;
}

/* takes the header back from the seek information's copy */
void SFHDS_ReprocessHdr(SFD sfd)
{
    SFHDS_FHD *fhd;
    SFHDS_FHD *hd;

    fhd = &sfd->fhd;
    hd = sfhds_GetHd(sfd);
    if (hd != NULL) {
        sfhds_CopyFhd(fhd, hd);
        SFHDS_ProcessHdr(fhd);
        sfhds_SetMvInf(sfd);
    }
}

/* the seek information's copy, but not during concatenated play */
static SFHDS_FHD *sfhds_GetHd(SFD sfd)
{
    if (sfd->see.seekinf == NULL) {
        return NULL;
    }
    if (SFMPS_GetConcatCnt(sfd) > 0) {
        return NULL;
    }
    return &sfd->see.seekinf->fhd;
}

void SFHDS_ProcessHdr(SFHDS_FHD *fhd)
{
    SFH sfh;

    sfh = SFH_Create(fhd->hdr, fhd->size);
    if (sfh != NULL) {
        sfhds_DoProcessHdr(sfh, fhd);
        SFH_Destroy(sfh);
    }
}

static void sfhds_DoProcessHdr(SFH sfh, SFHDS_FHD *fhd)
{
    Sint32 flg;
    Sint32 ver;
    Sint32 rev;
    Sint32 brate;
    Sint32 muxver;

    if (SFH_IsSfdHeader(sfh, &flg) == 0) {
        flg = 0;
    }
    if (flg == 0) {
        return;
    }
    if (SFH_AnlyHdrToolVer(sfh, &ver, &rev) == 0) {
        ver = 0;
        rev = 0;
    }
    fhd->ver = ver;
    fhd->rev = rev;
    muxver = ver * 100 + rev;
    if (SFH_AnlyByteRate(sfh, &brate) == 0) {
        brate = 0;
    }
    /* before 1.10 the rate was the other way round */
    if (muxver < 110) {
        brate = -brate;
    }
    fhd->brate = brate;
    sfhds_AnlyHead(sfh, fhd);
    sfhds_AnlySys(sfh, &fhd->sys);
    fhd->stmid_prv1 = sfhds_AnlyUsedStmid(sfh, 0xBD, 0xBD);
    fhd->stmid_prv2 = sfhds_AnlyUsedStmid(sfh, 0xBF, 0xBF);
    fhd->stmid_aud = sfhds_AnlyUsedStmid(sfh, 0xC0, 0xDF);
    fhd->stmid_vid = sfhds_AnlyUsedStmid(sfh, 0xE0, 0xEF);
    sfhds_AnlyAudio(sfh, fhd->stmid_aud, &fhd->aud);
    sfhds_AnlyVideo(sfh, fhd->stmid_vid, &fhd->vid);
    fhd->flg = 1;
}

static void sfhds_AnlyHead(SFH sfh, SFHDS_FHD *fhd)
{
    fhd->hdrsiz = sfhds_CallN(sfh, SFH_AnlyHdrSiz);
    fhd->packtype = sfhds_CallN(sfh, SFH_AnlyPackType);
    fhd->pketsizlen = sfhds_CallN(sfh, SFH_AnlyPketSizLen);
    if (fhd->pketsizlen == -1) {
        fhd->pketsizlen = 2;
    }
    fhd->packsiz = sfhds_CallN(sfh, SFH_AnlyPackSiz);
}

static void sfhds_AnlySys(SFH sfh, SFHDS_SYS *sys)
{
    sys->nelem = sfhds_CallN(sfh, SFH_AnlyNumElemTot);
    sys->naud = sfhds_CallN(sfh, SFH_AnlyNumElemAud);
    sys->nvid = sfhds_CallN(sfh, SFH_AnlyNumElemVid);
    sys->nprv = sfhds_CallN(sfh, SFH_AnlyNumElemPrv);
    sys->maxlen_aud = sfhds_CallN(sfh, SFH_AnlyMaxPlyLenAud);
    sys->maxlen_vid = sfhds_CallN(sfh, SFH_AnlyMaxPlyLenVid);
    sys->maxfrm = sfhds_CallN(sfh, SFH_AnlyMaxFrmNum);
}

/* the first stream id from first to last that the stream uses, or 0 */
static Sint32 sfhds_AnlyUsedStmid(SFH sfh, Sint32 first, Sint32 last)
{
    Sint32 stmid;
    Sint32 flg;

    for (stmid = first; stmid <= last; stmid++) {
        if (SFH_IsExistStmId(sfh, stmid, &flg) != 0 && flg != 0) {
            return stmid;
        }
    }
    return 0;
}

static void sfhds_AnlyAudio(SFH sfh, Sint32 stmid, SFHDS_AUD *aud)
{
    if (stmid == 0) {
        return;
    }
    aud->codec = sfhds_CallS(sfh, stmid, SFH_AnlyElemCodecAud);
    aud->layer = sfhds_CallS(sfh, stmid, SFH_AnlyElemLayer);
    aud->nch = sfhds_CallS(sfh, stmid, SFH_AnlyElemChNum);
    aud->sfreq = sfhds_CallS(sfh, stmid, SFH_AnlyElemSmpHz);
}

static void sfhds_AnlyVideo(SFH sfh, Sint32 stmid, SFHDS_VID *vid)
{
    Sint32 flg;

    vid->codec = sfhds_CallS(sfh, stmid, SFH_AnlyElemCodecVid);
    vid->brate = sfhds_CallS(sfh, stmid, SFH_AnlyElemBitRate);
    if (SFH_AnlyElemPicSz(sfh, stmid, &vid->width, &vid->height) == 0) {
        vid->width = -1;
        vid->height = -1;
    }
    vid->picrate = sfhds_CallS(sfh, stmid, SFH_AnlyElemPicRate);
    if (SFH_IsEffFtrInf(sfh, stmid, &flg) == 0) {
        flg = 0;
    }
    vid->ftr_flg = flg != 0;
    if (flg == 0) {
        return;
    }
    vid->coltype = sfhds_CallS(sfh, stmid, SFH_AnlyFtrColType);
    vid->pictype = sfhds_CallS(sfh, stmid, SFH_AnlyFtrPicType);
    vid->fixflg = sfhds_CallS(sfh, stmid, SFH_AnlyFtrFixFlg);
    vid->shcfixflg = sfhds_CallS(sfh, stmid, SFH_AnlyFtrShcFixFlg);
    vid->expand = sfhds_CallS(sfh, stmid, SFH_AnlyFtrExpand);
    vid->gopn = sfhds_CallS(sfh, stmid, SFH_AnlyFtrGopN);
    vid->gopm = sfhds_CallS(sfh, stmid, SFH_AnlyFtrGopM);
}

/* fn's figure, or -1 when the header lacks it */
static Sint32 sfhds_CallN(SFH sfh, SFH_ANLYFN fn)
{
    Sint32 val;

    if (fn(sfh, &val) == 0) {
        return -1;
    }
    return val;
}

static Sint32 sfhds_CallS(SFH sfh, Sint32 stmid, SFH_ANLYELEMFN fn)
{
    Sint32 val;

    if (fn(sfh, stmid, &val) == 0) {
        return -1;
    }
    return val;
}

static void sfhds_SetMvInf(SFD sfd)
{
    SFHDS_SYS *sys;
    SFD_MVINF *mvinf;

    sys = &sfd->fhd.sys;
    mvinf = &sfd->mvinf;
    mvinf->naud = sys->naud;
    mvinf->nvid = sys->nvid;
    mvinf->nprv = sys->nprv;
}

Sint32 SFHDS_GetPketLenField(void)
{
    return 2;
}

/* the muxer's version, times 100 */
Sint32 SFHDS_GetMuxVerNum(SFD sfd)
{
    SFHDS_FHD *fhd;

    fhd = &sfd->fhd;
    if (fhd->flg == 0) {
        return 0;
    }
    return fhd->ver * 100 + fhd->rev;
}

Sint32 SFHDS_GetColType(SFD sfd)
{
    SFHDS_VID *vid;

    vid = &sfd->fhd.vid;
    if (sfd->fhd.flg == 0) {
        return -1;
    }
    if (vid->ftr_flg == 0) {
        return -1;
    }
    return vid->coltype;
}
