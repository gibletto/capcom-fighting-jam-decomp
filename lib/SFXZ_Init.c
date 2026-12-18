/* CRI SFX's Z: handles that keep a frame's Z tags and the clip, and make the tables that turn its Z into the Z
   buffer's */
#include "cri_sfx.h"
#include "cri_sj.h"
#include "stdio.h"
#include "string.h"
#include "stddef.h"

static void sfxzmv_InitLibWork(void);
static SFXZ sfxzmv_SearchFreeHn(void);
static void sfxzmv_InitHn(SFXZ sfxz);
static void sfxzmv_SetTagGrp(SFXZ sfxz);
static void sfxzmv_GetZfrmInf(SFXZ sfxz, Char8 *name, Char8 *endname, Sint8 **buf, Sint32 *len);
static void sfxzmv_MakeOrgZ32Tbl(SFXZ sfxz, Uint32 zmin, Uint32 zmax, Uint32 *tbl);
static void sfxzmv_MakeOrgZ32TblByDirect(SFXZ sfxz, Uint32 zmin, Uint32 zmax, Uint32 *tbl);
static void sfxzmv_MakeCnvZ16Tbl(SFXZ sfxz, Sint32 zmin, Sint32 zmax, Uint16 *tbl);
static void sfxzmv_MakeZ16TblFromOrgZ32(SFXZ sfxz, Uint32 *org, Uint16 *tbl);
static void sfxzmv_MakeCnvZ32Tbl(SFXZ sfxz, Sint32 zmin, Sint32 zmax, Uint32 *tbl);
static void sfxzmv_MakeZ32TblFromOrgZ32(SFXZ sfxz, Uint32 *org, Uint32 *tbl);
static Sint32 sfxzmv_IsOkZclip(Float32 znear, Float32 zfar);

SFXZ_WORK sfxz_work = {0};

void SFXZ_Init(void)
{
    sfxzmv_InitLibWork();
}

static void sfxzmv_InitLibWork(void)
{
    memset(&sfxz_work, 0, sizeof(SFXZ_WORK));
    sfxz_work.nhn = SFXZ_HN_NUM;
    SFXZ_SetZbufType(0);
}

void SFXZ_Finish(void)
{
}

SFXZ SFXZ_Create(void)
{
    SFXZ sfxz;

    sfxz = sfxzmv_SearchFreeHn();
    if (sfxz == NULL) {
        return NULL;
    }
    sfxzmv_InitHn(sfxz);
    sfxz_work.ncre++;
    sfxz->used = 1;
    return sfxz;
}

static SFXZ sfxzmv_SearchFreeHn(void)
{
    Sint32 nhn;
    SFXZ sfxz;
    Sint32 i;
    SFXZ hn;

    nhn = sfxz_work.nhn;
    hn = sfxz_work.hn;
    for (i = 0; i < nhn; i++) {
        sfxz = &hn[i];
        if (sfxz->used == 0) {
            return sfxz;
        }
    }
    return NULL;
}

static void sfxzmv_InitHn(SFXZ sfxz)
{
    sfxz->znear = 0.0f;
    sfxz->zfar = 0.0f;
}

void SFXZ_Destroy(SFXZ sfxz)
{
    if (sfxz == NULL) {
        return;
    }
    sfxz->used = 0;
    sfxz_work.ncre--;
}

/* the stream's tags: the Z header's and the frames' are found in them */
void SFXZ_SetTagInf(SFXZ sfxz, Sint8 *buf, Sint32 len)
{
    SFXZ_TAG *inf;

    inf = &sfxz->taginf;
    inf->set = 1;
    inf->buf = buf;
    inf->len = len;
    sfxzmv_SetTagGrp(sfxz);
}

static void sfxzmv_SetTagGrp(SFXZ sfxz)
{
    SFXZ_TAG *inf;
    SFXZ_TAG *hdr;
    SFXZ_TAG *vfrm;
    SJCK ck;
    SJCK tag;

    inf = &sfxz->taginf;
    hdr = &sfxz->hdr;
    vfrm = &sfxz->vfrm;
    if (inf->buf == NULL) {
        hdr->set = 1;
        hdr->buf = NULL;
        hdr->len = 0;
        vfrm->set = 1;
        vfrm->buf = NULL;
        vfrm->len = 0;
        return;
    }
    ck.data = inf->buf;
    ck.len = inf->len;
    SJ_SearchTag(&ck, "ZMHDR", "SFXINFE", &tag);
    hdr->set = 1;
    hdr->buf = tag.data;
    hdr->len = tag.len;
    SJ_SearchTag(&ck, "ZMVFRM", "SFXINFE", &tag);
    vfrm->set = 1;
    vfrm->buf = tag.data;
    vfrm->len = tag.len;
}

void SFXZ_GetTagInf(SFXZ sfxz, Sint8 **buf, Sint32 *len)
{
    SFXZ_TAG *inf;

    inf = &sfxz->taginf;
    if (inf->set != 1) {
        *buf = NULL;
        *len = 0;
    } else {
        *buf = inf->buf;
        *len = inf->len;
    }
}

/* frame nfrm's Z range, from its line in the ZMFDATA tag */
void SFXZ_GetZfrmRange(SFXZ sfxz, Sint32 nfrm, Sint32 *zmin, Sint32 *zmax)
{
    Sint8 *buf;
    Sint32 len;
    Sint32 fsize;
    Sint32 no;
    Sint32 min;
    Sint32 max;

    sfxzmv_GetZfrmInf(sfxz, "ZMFSIZE", "SFXINFE", &buf, &len);
    if (buf == NULL) {
        *zmin = 0;
        *zmax = 0x7FFFFFFF;
        return;
    }
    sscanf((Char8 *)buf, "%x", &fsize);
    sfxzmv_GetZfrmInf(sfxz, "ZMFDATA", "SFXINFE", &buf, &len);
    if (buf == NULL) {
        *zmin = 0x7FFFFFFF;
        return;
    }
    sscanf((Char8 *)buf + fsize * nfrm, "%x %x %x", &no, &min, &max);
    *zmin = min;
    *zmax = max;
}

/* a tag in the frames' tags */
static void sfxzmv_GetZfrmInf(SFXZ sfxz, Char8 *name, Char8 *endname, Sint8 **buf, Sint32 *len)
{
    SFXZ_TAG *vfrm;
    SJCK ck;
    SJCK tag;

    vfrm = &sfxz->vfrm;
    if (vfrm->set != 1) {
        *buf = NULL;
        *len = 0;
        return;
    }
    if (vfrm->buf == NULL) {
        *buf = NULL;
        *len = 0;
        return;
    }
    ck.data = vfrm->buf;
    ck.len = vfrm->len;
    SJ_SearchTag(&ck, name, endname, &tag);
    *buf = tag.data;
    *len = tag.len;
}

static void sfxzmv_MakeOrgZ32Tbl(SFXZ sfxz, Uint32 zmin, Uint32 zmax, Uint32 *tbl)
{
    sfxzmv_MakeOrgZ32TblByDirect(sfxz, zmin, zmax, tbl);
}

/* the Z of each of the 256 values: 0 below 9, zmin to 17, then up to zmax at 224, past the far clip from 240 */
static void sfxzmv_MakeOrgZ32TblByDirect(SFXZ sfxz, Uint32 zmin, Uint32 zmax, Uint32 *tbl)
{
    Sint32 i;

    if (zmax == 0x80000000) {
        zmax = 0x7FFFFFFF;
    }
    if (zmin == 0x80000000) {
        zmin = 0x7FFFFFFF;
    }
    for (i = 8; i >= 0; i--) {
        tbl[i] = 0;
    }
    for (i = 9; i < 17; i++) {
        tbl[i] = zmin;
    }
    if (zmin == zmax) {
        for (i = 17; i < 224; i++) {
            tbl[i] = zmin;
        }
    } else {
        for (i = 17; i < 224; i++) {
            tbl[i] = (zmax - zmin) / 207 * (i - 17) + zmin;
        }
    }
    for (i = 224; i < 240; i++) {
        tbl[i] = zmax;
    }
    for (i = 240; i < 256; i++) {
        tbl[i] = 0x7FFFFFFF;
    }
}

void SFXZ_MakeCnvZ16Tbl(SFXZ sfxz, Sint32 nfrm, Uint16 *tbl)
{
    Sint32 zmin;
    Sint32 zmax;

    tbl[0] = 0;
    SFXZ_GetZfrmRange(sfxz, nfrm, &zmin, &zmax);
    sfxzmv_MakeCnvZ16Tbl(sfxz, zmin, zmax, tbl);
}

/* the 32-bit Z table goes after the 16-bit one, in its buffer */
static void sfxzmv_MakeCnvZ16Tbl(SFXZ sfxz, Sint32 zmin, Sint32 zmax, Uint16 *tbl)
{
    Uint32 *org;

    org = (Uint32 *)(tbl + 256);
    sfxzmv_MakeOrgZ32Tbl(sfxz, zmin, zmax, org);
    sfxzmv_MakeZ16TblFromOrgZ32(sfxz, org, tbl);
}

/* the Z buffer's 16-bit values: the top bits, or the depth between the clips */
static void sfxzmv_MakeZ16TblFromOrgZ32(SFXZ sfxz, Uint32 *org, Uint16 *tbl)
{
    Float32 znear;
    Float32 zfar;
    Float64 n;
    Float64 f;
    Float64 r;
    Float64 a;
    Float64 b;
    Sint32 i;
    Uint16 *dst;

    znear = sfxz->znear;
    zfar = sfxz->zfar;
    if (SFXZ_GetZbufType() == 1) {
        for (i = 0; i < 256; i++) {
            tbl[i] = org[i] >> 15;
        }
        return;
    }
    n = znear;
    f = zfar;
    r = 1.0 / (f - n);
    a = f * 65535.0 * r;
    b = r * 65535.0 * n * f;
    dst = tbl;
    for (i = 0; i < 256; i++) {
        if (*org == 0) {
            *org = 1;
        }
        *dst = a - b / (f * *org / 2147483647.0);
        org++;
        dst++;
    }
}

void SFXZ_MakeCnvZ32Tbl(SFXZ sfxz, Sint32 nfrm, Uint32 *tbl)
{
    Sint32 zmin;
    Sint32 zmax;

    tbl[0] = 0;
    SFXZ_GetZfrmRange(sfxz, nfrm, &zmin, &zmax);
    sfxzmv_MakeCnvZ32Tbl(sfxz, zmin, zmax, tbl);
}

static void sfxzmv_MakeCnvZ32Tbl(SFXZ sfxz, Sint32 zmin, Sint32 zmax, Uint32 *tbl)
{
    Uint32 *org;

    org = tbl + 256;
    sfxzmv_MakeOrgZ32Tbl(sfxz, zmin, zmax, org);
    sfxzmv_MakeZ32TblFromOrgZ32(sfxz, org, tbl);
}

static void sfxzmv_MakeZ32TblFromOrgZ32(SFXZ sfxz, Uint32 *org, Uint32 *tbl)
{
    Float32 zfar;
    Sint32 i;

    zfar = sfxz->zfar;
    if (SFXZ_GetZbufType() == 1) {
        for (i = 0; i < 256; i++) {
            tbl[i] = (org[i] & 0x7FFFFF80) << 1;
        }
        return;
    }
    for (i = 0; i < 256; i++) {
        if (org[i] == 0) {
            org[i] = 1;
        }
        tbl[i] = 16777215.0f / (zfar * org[i] / 2147483520.0f);
    }
}

void SFXZ_SetZclip(SFXZ sfxz, Float32 znear, Float32 zfar)
{
    if (sfxzmv_IsOkZclip(znear, zfar) != 1) {
        SFXLIB_Error(NULL, NULL, "E201314: SFXZ_SetZclip : zclip is invalid.");
    }
    sfxz->znear = znear;
    sfxz->zfar = zfar;
}

static Sint32 sfxzmv_IsOkZclip(Float32 znear, Float32 zfar)
{
    Sint32 ok;

    ok = 1;
    if (zfar <= znear) {
        ok = 0;
    }
    if (zfar - znear < -14.0f) {
        ok = 0;
    }
    return ok;
}

void SFXZ_GetZclip(SFXZ sfxz, Float32 *znear, Float32 *zfar)
{
    *znear = sfxz->znear;
    *zfar = sfxz->zfar;
}

Sint32 SFXZ_IsSetZclip(SFXZ sfxz)
{
    Float32 znear;
    Float32 zfar;
    Sint32 set;

    znear = sfxz->znear;
    zfar = sfxz->zfar;
    set = 1;
    if (znear == 0.0f && zfar == 0.0f) {
        set = 0;
    }
    return set;
}

void SFXZ_SetZbufType(Sint32 type)
{
    sfxz_work.zbuftype = type;
}

Sint32 SFXZ_GetZbufType(void)
{
    return sfxz_work.zbuftype;
}
