/* CRI SFH: reads the figures in a Sofdec stream's header. Each handle reads one header in place. */
#include "cri_sfh.h"
#include "string.h"
#include "stddef.h"

static const Char8 ver_str[] = " SFH Version 1.16SFH_VER_DATE";
static const Char8 cpy_str[] = "Copyright (c) 1999-2003 CRI-MW";
const Char8 SFH_sbver_str[] = "\nCRI SFH/PS2EE Ver.1.16 Build:Sep 18 2003 14:04:58\n";

/* the handles */
typedef struct {
    Sint32 nhn;
    Sint32 ncre; /* how many are created */
    SFH_OBJ *work;
} SFH_OBJINF;

static volatile const Char8 *sfhlib_version_dummy;
static SFH_OBJINF sfh_objinf;
static Sint32 sfh_init_cont;

static void clearObjInf(SFH_OBJINF *inf);
static void initObjInf(SFH_OBJINF *inf, Sint32 nhn, SFH_OBJ *work);
static void initSfhObj(SFH sfh);
static void setHnCreate(SFH sfh, void *hdr, Sint32 size);
static void initLibWork(Sint32 nhn, SFH_OBJ *work);
static Sint32 isFreeObj(SFH sfh);
static Sint32 isEffectiveVer(SFH sfh);
static Sint32 isEffectiveObj(SFH sfh);
static SFH_ELEM *searchStmId(SFH_HDR *hdr, Sint32 stmid);
static Sint32 getToolVer(Char8 *toolinf, Sint32 *ver, Sint32 *rev);
static Char8 *convAsciiToDigit(Char8 *str, Sint32 *val);
static SFH_ELEM *getElemInfPtr(SFH sfh, Sint32 stmid);
static Sint32 getPicRate(Sint32 code);
static Sint32 isEnableAudFtr(Sint32 stmid, SFH_ELEM *elem);
static Sint32 isEnableVidFtr(Sint32 stmid, SFH_ELEM *elem);
static Sint32 chkStmId(Sint32 stmid);

const Char8 *SFH_GetSbverStr(void)
{
    return SFH_sbver_str;
}

/* whether the caller was built against this library's handle */
Sint32 SFH_CheckStructSiz(Sint32 ver)
{
    return ver == 2;
}

void SFH_Init(Sint32 nhn, SFH_OBJ *work)
{
    if (sfh_init_cont > 0) {
        return;
    }
    sfh_init_cont++;
    sfhlib_version_dummy = SFH_GetSbverStr();
    initLibWork(nhn, work);
    initObjInf(&sfh_objinf, nhn, work);
}

void SFH_Finish(void)
{
    sfh_init_cont--;
    if (sfh_init_cont > 0) {
        return;
    }
    clearObjInf(&sfh_objinf);
}

/* takes a free handle for the header at hdr, of size bytes */
SFH SFH_Create(void *hdr, Sint32 size)
{
    SFH_OBJ *work;
    SFH sfh;
    Sint32 nhn;
    Sint32 ncre;
    Sint32 i;

    sfh = NULL;
    nhn = sfh_objinf.nhn;
    ncre = sfh_objinf.ncre;
    work = sfh_objinf.work;
    if (ncre >= nhn) {
        return NULL;
    }
    for (i = 0; i < nhn; i++) {
        sfh = &work[i];
        if (isFreeObj(sfh) != 0) {
            break;
        }
    }
    setHnCreate(sfh, hdr, size);
    sfh_objinf.ncre++;
    return sfh;
}

void SFH_Destroy(SFH sfh)
{
    initSfhObj(sfh);
    sfh_objinf.ncre--;
}

static void clearObjInf(SFH_OBJINF *inf)
{
    inf->nhn = 0;
    inf->ncre = 0;
    inf->work = NULL;
}

static void initObjInf(SFH_OBJINF *inf, Sint32 nhn, SFH_OBJ *work)
{
    inf->nhn = nhn;
    inf->ncre = 0;
    inf->work = work;
}

static void initSfhObj(SFH sfh)
{
    sfh->used = SFH_USED_FREE;
    sfh->hdr = NULL;
    sfh->size = 0;
    sfh->ver = 0;
}

static void setHnCreate(SFH sfh, void *hdr, Sint32 size)
{
    sfh->used = SFH_USED_CREATED;
    sfh->hdr = hdr;
    sfh->size = size;
}

static void initLibWork(Sint32 nhn, SFH_OBJ *work)
{
    Sint32 i;

    for (i = 0; i < nhn; i++) {
        initSfhObj(&work[i]);
    }
}

static Sint32 isFreeObj(SFH sfh)
{
    return sfh->used == SFH_USED_FREE;
}

/* a Sofdec header from a tool of version 1.07, or 1.10 on */
static Sint32 isEffectiveVer(SFH sfh)
{
    if (isEffectiveObj(sfh) == 0) {
        return 0;
    }
    if (sfh->ver == 107 || sfh->ver >= 110) {
        return 1;
    }
    return 0;
}

/* a handle found to hold a Sofdec header */
static Sint32 isEffectiveObj(SFH sfh)
{
    switch (sfh->used) {
    case SFH_USED_NOTSFD:
    case SFH_USED_FREE:
    case SFH_USED_CREATED:
        return 0;
    }
    return 1;
}

Sint32 SFH_IsSfdHeader(SFH sfh, Sint32 *flg)
{
    Char8 *magic;
    Sint32 ver;
    Sint32 rev;

    *flg = 0;
    magic = sfh->hdr->magic;
    if (isFreeObj(sfh) == 1) {
        return 0;
    }
    if (sfh->size < sizeof(SFH_HDR)) {
        sfh->used = SFH_USED_NOTSFD;
        return 0;
    }
    if (memcmp(magic, "SofdecStream            ", 24) != 0) {
        sfh->used = SFH_USED_NOTSFD;
        return 0;
    }
    sfh->used = SFH_USED_SFD;
    if (SFH_AnlyHdrToolVer(sfh, &ver, &rev) == 0) {
        return 0;
    }
    sfh->ver = ver * 100 + rev;
    *flg = 1;
    return 1;
}

Sint32 SFH_IsExistStmId(SFH sfh, Uint8 stmid, Sint32 *flg)
{
    SFH_HDR *hdr;

    hdr = sfh->hdr;
    *flg = 0;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    if (searchStmId(hdr, stmid) != NULL) {
        *flg = 1;
    } else {
        *flg = 0;
    }
    return 1;
}

/* whether the header has the extra figures for the elementary stream stmid (from 1.10 on) */
Sint32 SFH_IsEffFtrInf(SFH sfh, Uint8 stmid, Sint32 *flg)
{
    SFH_ELEM *elem;

    if (sfh->ver < 110) {
        return 0;
    }
    switch (chkStmId(stmid)) {
    case SFH_STMID_AUD:
        elem = getElemInfPtr(sfh, stmid);
        if (elem == NULL) {
            return 0;
        }
        *flg = isEnableAudFtr(stmid, elem);
        return 1;
    case SFH_STMID_VID:
        elem = getElemInfPtr(sfh, stmid);
        if (elem == NULL) {
            return 0;
        }
        *flg = isEnableVidFtr(stmid, elem);
        return 1;
    }
    return 0;
}

static SFH_ELEM *searchStmId(SFH_HDR *hdr, Sint32 stmid)
{
    SFH_ELEM *found;
    SFH_ELEM *elem;
    Sint32 i;

    found = NULL;
    for (i = 0; i < SFH_ELEM_NUM; i++) {
        elem = &hdr->elem[i];
        if (elem->u.stmid == stmid) {
            found = elem;
            break;
        }
    }
    return found;
}

Sint32 SFH_AnlySfdFname(SFH sfh, Char8 *fname)
{
    Char8 *src;

    src = sfh->hdr->fname;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    memset(fname, 0, SFH_FNAME_LEN + 1);
    memcpy(fname, src, SFH_FNAME_LEN);
    return 1;
}

Sint32 SFH_AnlySfdTimStmp(SFH sfh, Char8 *timstmp)
{
    SFH_HDR *hdr;

    hdr = sfh->hdr;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    memset(timstmp, 0, SFH_TIMSTMP_LEN + 1);
    memcpy(timstmp, hdr->timstmp, SFH_TIMSTMP_LEN);
    return 1;
}

Sint32 SFH_AnlyHdrToolInf(SFH sfh, Char8 *toolinf)
{
    Char8 *src;

    src = sfh->hdr->toolinf;
    if (isEffectiveObj(sfh) == 0) {
        return 0;
    }
    memset(toolinf, 0, SFH_TOOLINF_LEN + 1);
    memcpy(toolinf, src, SFH_TOOLINF_LEN);
    return 1;
}

Sint32 SFH_AnlyHdrToolVer(SFH sfh, Sint32 *ver, Sint32 *rev)
{
    Char8 toolinf[SFH_TOOLINF_LEN + 1];

    if (SFH_AnlyHdrToolInf(sfh, toolinf) == 0) {
        return 0;
    }
    return getToolVer(toolinf, ver, rev) != 0;
}

Sint32 SFH_AnalyHdrComment(SFH sfh, Char8 *comment)
{
    Char8 *src;

    src = sfh->hdr->comment;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    memset(comment, 0, SFH_COMMENT_LEN + 1);
    memcpy(comment, src, SFH_COMMENT_LEN);
    return 1;
}

Sint32 SFH_AnlyHdrSiz(SFH sfh, Sint32 *val)
{
    SFH_PACKINF *pack;

    pack = &sfh->hdr->pack;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = pack->hdrsiz;
    return 1;
}

Sint32 SFH_AnlyPackType(SFH sfh, Sint32 *val)
{
    SFH_PACKINF *pack;

    pack = &sfh->hdr->pack;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = pack->packtype;
    return 1;
}

Sint32 SFH_AnlyPketSizLen(SFH sfh, Sint32 *val)
{
    SFH_PACKINF *pack;

    pack = &sfh->hdr->pack;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = pack->pketsizlen;
    return 1;
}

Sint32 SFH_AnlyPackSiz(SFH sfh, Sint32 *val)
{
    SFH_PACKINF *pack;

    pack = &sfh->hdr->pack;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = pack->packsiz;
    return 1;
}

/* reads "Ver.V.R" in the tool's information */
static Sint32 getToolVer(Char8 *toolinf, Sint32 *ver, Sint32 *rev)
{
    Char8 *str;

    str = strstr(toolinf, "Ver.");
    if (str == NULL) {
        return 0;
    }
    str = convAsciiToDigit(str + 4, ver);
    convAsciiToDigit(str + 1, rev);
    return 1;
}

/* reads the decimal number at str, up to a '.', a space or the end; returns where it stopped */
static Char8 *convAsciiToDigit(Char8 *str, Sint32 *val)
{
    Sint32 n;
    Char8 c;

    n = 0;
    c = *str;
    while (c != '.' && c != ' ' && c != '\0' && (c >= '0' && c <= '9')) {
        n = n * 10 + c - '0';
        str++;
        c = *str;
    }
    *val = n;
    return str;
}

Sint32 SFH_AnlyNumElemTot(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = sys->nelem;
    return 1;
}

Sint32 SFH_AnlyNumElemAud(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = sys->naud;
    return 1;
}

Sint32 SFH_AnlyNumElemVid(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = sys->nvid;
    return 1;
}

Sint32 SFH_AnlyNumElemPrv(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = sys->nprv;
    return 1;
}

/* from 1.10 on */
Sint32 SFH_AnlyByteRate(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    if (sfh->ver < 110) {
        return 0;
    }
    *val = sys->brate;
    return 1;
}

Sint32 SFH_AnlyMaxPlyLenAud(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = sys->maxlen_aud;
    return 1;
}

Sint32 SFH_AnlyMaxPlyLenVid(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = sys->maxlen_vid;
    return 1;
}

Sint32 SFH_AnlyMaxFrmNum(SFH sfh, Sint32 *val)
{
    SFH_SYSINF *sys;

    sys = &sfh->hdr->sys;
    if (isEffectiveVer(sfh) == 0) {
        return 0;
    }
    *val = sys->maxfrm;
    return 1;
}

Sint32 SFH_AnlyElemFname(SFH sfh, Uint8 stmid, Char8 *fname)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    memset(fname, 0, SFH_FNAME_LEN + 1);
    memcpy(fname, elem->fname, SFH_FNAME_LEN);
    return 1;
}

Sint32 SFH_AnlyElemTimStmp(SFH sfh, Uint8 stmid, Char8 *timstmp)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    memset(timstmp, 0, SFH_TIMSTMP_LEN + 1);
    memcpy(timstmp, elem->timstmp, SFH_TIMSTMP_LEN);
    return 1;
}

static SFH_ELEM *getElemInfPtr(SFH sfh, Sint32 stmid)
{
    SFH_HDR *hdr;

    hdr = sfh->hdr;
    if (isEffectiveVer(sfh) == 0) {
        return NULL;
    }
    return searchStmId(hdr, stmid);
}

Sint32 SFH_AnlyElemCodecAud(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_AUD) {
        return 0;
    }
    *val = elem->u.aud.codec;
    return 1;
}

/* MPEG audio's layer */
Sint32 SFH_AnlyElemLayer(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_AUD) {
        return 0;
    }
    if (elem->u.aud.codec != 1) {
        return 0;
    }
    *val = elem->u.aud.layer;
    return 1;
}

Sint32 SFH_AnlyElemChNum(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_AUD) {
        return 0;
    }
    *val = elem->u.aud.nch;
    return 1;
}

Sint32 SFH_AnlyElemSmpHz(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_AUD) {
        return 0;
    }
    *val = elem->u.aud.sfreq;
    return 1;
}

Sint32 SFH_AnlyElemCodecVid(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_VID) {
        return 0;
    }
    *val = elem->u.vid.codec;
    return 1;
}

/* 0 when the header has 0xFFFF, for unknown */
Sint32 SFH_AnlyElemBitRate(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;
    Sint32 brate;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_VID) {
        return 0;
    }
    brate = elem->u.vid.brate;
    if (brate == 0xFFFF) {
        brate = 0;
    }
    *val = brate;
    return 1;
}

/* the picture size: 12 bits of width, then 12 of height */
Sint32 SFH_AnlyElemPicSz(SFH sfh, Uint8 stmid, Sint32 *width, Sint32 *height)
{
    SFH_ELEM *elem;
    Uint8 *sz;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_VID) {
        return 0;
    }
    sz = elem->u.vid.picsz;
    *width = sz[0];
    *width = (*width << 4) | (sz[1] >> 4);
    *height = sz[1];
    *height = ((*height << 8) | sz[2]) & 0xFFF;
    return 1;
}

Sint32 SFH_AnlyElemPicRate(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (chkStmId(stmid) != SFH_STMID_VID) {
        return 0;
    }
    *val = getPicRate(elem->u.vid.picrate);
    return 1;
}

Sint32 SFH_AnlyFtrColType(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    *val = elem->u.vid.coltype;
    return 1;
}

Sint32 SFH_AnlyFtrPicType(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    *val = elem->u.vid.pictype;
    return 1;
}

Sint32 SFH_AnlyFtrFixFlg(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    *val = elem->u.vid.fixflg & 1;
    return 1;
}

Sint32 SFH_AnlyFtrShcFixFlg(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;
    Sint32 flg;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    flg = elem->u.vid.fixflg & 0x10;
    *val = flg != 0;
    return 1;
}

Sint32 SFH_AnlyFtrExpand(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    *val = elem->u.vid.expand;
    return 1;
}

/* -1 when unknown */
Sint32 SFH_AnlyFtrGopN(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    *val = elem->u.vid.gopn;
    if (*val >= 64) {
        *val = -1;
    }
    return 1;
}

Sint32 SFH_AnlyFtrGopM(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    *val = elem->u.vid.gopm;
    if (*val >= 64) {
        *val = -1;
    }
    return 1;
}

/* from 2.10 on */
Sint32 SFH_AnlyFtrFxType(SFH sfh, Uint8 stmid, Sint32 *val)
{
    SFH_ELEM *elem;

    elem = getElemInfPtr(sfh, stmid);
    if (elem == NULL) {
        return 0;
    }
    if (isEnableVidFtr(stmid, elem) == 0) {
        return 0;
    }
    if (sfh->ver < 210) {
        return 0;
    }
    *val = elem->u.vid.fxtype;
    return 1;
}

/* the picture rate in 1/1000 Hz, from MPEG's frame_rate_code */
static Sint32 getPicRate(Sint32 code)
{
    switch (code) {
    case 1:
        return 23976;
    case 2:
        return 24000;
    case 3:
        return 25000;
    case 4:
        return 29970;
    case 5:
        return 30000;
    case 6:
        return 50000;
    case 7:
        return 59940;
    case 8:
        return 60000;
    }
    return 0;
}

static Sint32 isEnableAudFtr(Sint32 stmid, SFH_ELEM *elem)
{
    if (chkStmId(stmid) != SFH_STMID_AUD) {
        return 0;
    }
    return (elem->u.aud.ftr < 2) ? (elem->u.aud.ftr > 0) : 0;
}

static Sint32 isEnableVidFtr(Sint32 stmid, SFH_ELEM *elem)
{
    if (chkStmId(stmid) != SFH_STMID_VID) {
        return 0;
    }
    return (elem->u.vid.ftr < 2) ? (elem->u.vid.ftr > 0) : 0;
}

/* the kind of the stream ID: SFH_STMID_AUD, _VID or _PRV, or 0 */
static Sint32 chkStmId(Sint32 stmid)
{
    if (stmid >= 0xC0 && stmid < 0xE0) {
        return SFH_STMID_AUD;
    }
    if (stmid >= 0xE0 && stmid < 0xF0) {
        return SFH_STMID_VID;
    }
    if (stmid == 0xBD || stmid == 0xBF) {
        return SFH_STMID_PRV;
    }
    return 0;
}
