/* CRI SFH: reads the figures in a Sofdec stream's header. Each handle reads one header in place. */
#ifndef CRI_SFH_H
#define CRI_SFH_H

#include "cri_xpt.h"

#define SFH_FNAME_LEN 12
#define SFH_TIMSTMP_LEN 12
#define SFH_TOOLINF_LEN 32
#define SFH_COMMENT_LEN 64

/* the header's pack figures */
typedef struct {
    Sint32 hdrsiz;
    Uint8 packtype;
    Uint8 unused1[3];
    Sint16 pketsizlen;
    Sint16 unused2;
    Sint32 packsiz;
    Sint32 unused3[8];
} SFH_PACKINF;

/* the header's figures of the whole stream */
typedef struct {
    Uint8 nelem; /* the elementary streams */
    Uint8 naud;
    Uint8 nvid;
    Uint8 nprv;
    Sint32 brate; /* from 1.10 on */
    Sint32 maxlen_aud; /* the longest play of an audio stream */
    Sint32 maxlen_vid;
    Sint32 maxfrm;
    Sint32 unused[7];
} SFH_SYSINF;

/* an audio stream's figures */
typedef struct {
    Uint8 stmid;
    Uint8 codec;
    Uint8 layer;
    Uint8 nch;
    Sint32 sfreq;
    Uint8 ftr; /* 1 when the extra figures are there */
} SFH_AUDINF;

/* a video stream's figures */
typedef struct {
    Uint8 stmid;
    Uint8 codec;
    Uint16 brate; /* 0xFFFF when unknown */
    Uint8 picsz[3];
    Uint8 picrate; /* MPEG's frame_rate_code */
    Uint8 ftr; /* 1 when the extra figures below are there */
    Uint8 coltype;
    Uint8 pictype;
    Uint8 fixflg;
    Uint8 expand;
    Uint8 gopn; /* 64 or more when unknown */
    Uint8 gopm;
    Uint8 fxtype; /* from 2.10 on */
} SFH_VIDINF;

/* an elementary stream's entry */
typedef struct {
    Char8 fname[SFH_FNAME_LEN];
    Char8 timstmp[SFH_TIMSTMP_LEN];
    union {
        Uint8 stmid;
        SFH_AUDINF aud;
        SFH_VIDINF vid;
    } u;
    Uint8 unused[24];
} SFH_ELEM;

#define SFH_ELEM_NUM 26

/* a Sofdec header */
typedef struct {
    Uint8 unused1[32];
    Char8 magic[32]; /* "SofdecStream" padded with spaces */
    Char8 fname[SFH_FNAME_LEN];
    Char8 timstmp[SFH_TIMSTMP_LEN];
    Uint8 unused2[8];
    Char8 toolinf[SFH_TOOLINF_LEN]; /* holds "Ver.V.R" */
    SFH_PACKINF pack;
    SFH_SYSINF sys;
    Char8 comment[SFH_COMMENT_LEN];
    Uint8 unused3[96];
    SFH_ELEM elem[SFH_ELEM_NUM];
} SFH_HDR;

/* the handle states */
#define SFH_USED_NOTSFD -1 /* its header is not a Sofdec header */
#define SFH_USED_FREE 0
#define SFH_USED_CREATED 1
#define SFH_USED_SFD 2 /* its header is a Sofdec header */

/* a handle, from the work SFH_Init is given */
typedef struct {
    Sint32 used; /* SFH_USED_ */
    SFH_HDR *hdr;
    Uint32 size;
    Sint32 ver; /* the tool's version times 100 plus its revision */
} SFH_OBJ;

typedef SFH_OBJ *SFH;

/* the kinds of stream ID */
#define SFH_STMID_PRV 0xBD
#define SFH_STMID_AUD 0xC0
#define SFH_STMID_VID 0xE0

/* the readers of a figure of the whole stream, and of one of its elementary streams; each returns 0 when the
   header lacks it */
typedef Sint32 (*SFH_ANLYFN)(SFH sfh, Sint32 *val);
typedef Sint32 (*SFH_ANLYELEMFN)(SFH sfh, Uint8 stmid, Sint32 *val);

const Char8 *SFH_GetSbverStr(void);
Sint32 SFH_CheckStructSiz(Sint32 ver);
void SFH_Init(Sint32 nhn, SFH_OBJ *work);
void SFH_Finish(void);
SFH SFH_Create(void *hdr, Sint32 size);
void SFH_Destroy(SFH sfh);
Sint32 SFH_IsSfdHeader(SFH sfh, Sint32 *flg);
Sint32 SFH_IsExistStmId(SFH sfh, Uint8 stmid, Sint32 *flg);
Sint32 SFH_IsEffFtrInf(SFH sfh, Uint8 stmid, Sint32 *flg);
Sint32 SFH_AnlySfdFname(SFH sfh, Char8 *fname);
Sint32 SFH_AnlySfdTimStmp(SFH sfh, Char8 *timstmp);
Sint32 SFH_AnlyHdrToolInf(SFH sfh, Char8 *toolinf);
Sint32 SFH_AnlyHdrToolVer(SFH sfh, Sint32 *ver, Sint32 *rev);
Sint32 SFH_AnalyHdrComment(SFH sfh, Char8 *comment);
Sint32 SFH_AnlyHdrSiz(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyPackType(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyPketSizLen(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyPackSiz(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyNumElemTot(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyNumElemAud(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyNumElemVid(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyNumElemPrv(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyByteRate(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyMaxPlyLenAud(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyMaxPlyLenVid(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyMaxFrmNum(SFH sfh, Sint32 *val);
Sint32 SFH_AnlyElemFname(SFH sfh, Uint8 stmid, Char8 *fname);
Sint32 SFH_AnlyElemTimStmp(SFH sfh, Uint8 stmid, Char8 *timstmp);
Sint32 SFH_AnlyElemCodecAud(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyElemLayer(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyElemChNum(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyElemSmpHz(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyElemCodecVid(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyElemBitRate(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyElemPicSz(SFH sfh, Uint8 stmid, Sint32 *width, Sint32 *height);
Sint32 SFH_AnlyElemPicRate(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrColType(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrPicType(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrFixFlg(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrShcFixFlg(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrExpand(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrGopN(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrGopM(SFH sfh, Uint8 stmid, Sint32 *val);
Sint32 SFH_AnlyFtrFxType(SFH sfh, Uint8 stmid, Sint32 *val);

#endif
