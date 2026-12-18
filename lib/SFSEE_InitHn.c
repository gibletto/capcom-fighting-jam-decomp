/* CRI SFD's seeking: a handle's seek information learns the stream's byte rate from its header (or from the
   decoders, or from the user's figures) and converts between times and positions with it */
#include "cri_sfd.h"
#include "cri_uty.h"
#include "stddef.h"

static void sfsee_InitSeekInf(SFSEE_SEEKINF *seek);
static void sfsee_InitHeadInf(SFSEE_SEEKINF *seek);
static void sfsee_IsHeadAnalyEnd(SFSEE_SEEKINF *seek, Sint32 *flg);
static void sfsee_ExecHeadAnaly(SFD sfd);
static Sint32 sfsee_IsAudioAnalyzing(SFD sfd, SFSEE_AUD *aud, Sint32 *flg);
static Sint32 sfsee_IsVideoAnalyzing(SFD sfd, SFSEE_VID *vid, Sint32 *flg);
static Sint32 sfsee_IsMpsStream(SFD sfd);
static void sfsee_IsSeekAble(SFSEE_SEEKINF *seek, Sint32 *flg);
static void sfsee_CnvTimeToPos(SFSEE_SEEKINF *seek, Sint32 time, Sint32 tunit, Sint32 *pos);
static void sfsee_SearchTimeToPos(void *tbl, Sint32 time, Sint32 tunit, Sint32 *pos);
static void sfsee_CnvPosToTime(SFSEE_SEEKINF *seek, Sint32 pos, Sint32 *time, Sint32 *tunit);
static void sfsee_SearchPosToTime(void *tbl, Sint32 pos, Sint32 *time, Sint32 *tunit);
static void sfsee_ExecFinAnaly(SFD sfd);
static Sint32 sfsee_GetInSjReadTot(SFD sfd);
static void sfsee_UpdateEByteRate(SFD sfd);

void SFSEE_InitHn(SFSEE_OBJ *see)
{
    SFSEE_POS *pos;

    pos = &see->pos;
    pos->unused = 0;
    pos->time = SFSEE_POS_NONE;
    pos->tunit = 1;
    see->seekinf = NULL;
}

void SFD_InitSeek(SFSEE_SEEKINF *seekinf, Sint32 n)
{
    Sint32 i;

    for (i = 0; i < n; i++) {
        sfsee_InitSeekInf(&seekinf[i]);
    }
}

static void sfsee_InitSeekInf(SFSEE_SEEKINF *seek)
{
    UTY_MemsetDword(seek, 0, sizeof(SFSEE_SEEKINF) / 4);
    sfsee_InitHeadInf(seek);
    seek->ebrate = 0;
    seek->fsize = 0;
    seek->time = -8;
    seek->tunit = 1;
    seek->vid_play = -1;
    seek->aud_play = -1;
    seek->tbl = NULL;
    seek->fsize_usr = 0;
    seek->time_usr = -8;
    seek->tunit_usr = 1;
    seek->brate_usr = 0;
    seek->seekpos = -1;
}

static void sfsee_InitHeadInf(SFSEE_SEEKINF *seek)
{
    SFSEE_MPS *mps;
    SFSEE_AUD *aud;
    SFSEE_VID *vid;

    mps = &seek->mps;
    aud = &seek->aud;
    vid = &seek->vid;
    seek->stat = 0;
    seek->brate = 0;
    seek->unit = 0;
    SFHDS_InitFhd(&seek->fhd);
    mps->flg = 0;
    mps->brate = 0;
    mps->unit = 0;
    mps->nvid = 0;
    mps->naud = 0;
    mps->vpts = 0;
    mps->pts = 0;
    mps->vch = 0;
    mps->ach = 0;
    vid->flg = 0;
    vid->brate = 0;
    vid->unit = 0;
    SFTIM_InitTtu(&vid->ttu, 0x7FFFFFFF);
    aud->flg = 0;
    aud->brate = 0;
    aud->nch = 0;
    aud->sfreq = 0;
    aud->nsmpl = 0;
    aud->unit = 1;
}

Sint32 SFD_EntrySeek(SFD sfd, SFSEE_SEEKINF *seekinf)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_ENTRYSEEK);
    }
    sfd->see.seekinf = seekinf;
    return 0;
}

Sint32 SFD_SetSeekPosTbl(SFD sfd, void *tbl)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETSEEKPOSTBL);
    }
    sfd->see.seekinf->tbl = tbl;
    return 0;
}

/* reads the header, standing by */
Sint32 SFD_StartHeadAnaly(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_STARTHEADANALY);
    }
    SFSET_SetCond(sfd, SFD_COND_HEADANALY, 1);
    return SFPL2_Standby(sfd);
}

Sint32 SFD_IsHeadAnalyEnd(SFD sfd, Sint32 *flg)
{
    *flg = 0;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_ISHEADANALYEND);
    }
    sfsee_IsHeadAnalyEnd(sfd->see.seekinf, flg);
    return 0;
}

static void sfsee_IsHeadAnalyEnd(SFSEE_SEEKINF *seek, Sint32 *flg)
{
    Sint32 stat;

    stat = seek->stat;
    if (stat != 1) {
        stat = 0;
    }
    *flg = stat;
}

/* whether the stream has video and audio, where the play had not decided */
void SFSEE_FixAvPlay(SFD sfd, Sint32 vid, Sint32 aud)
{
    SFSEE_SEEKINF *seek;

    seek = sfd->see.seekinf;
    if (seek == NULL) {
        return;
    }
    if (seek->vid_play < 0) {
        seek->vid_play = vid;
    }
    if (seek->aud_play < 0) {
        seek->aud_play = aud;
    }
}

void SFSEE_ExecServer(SFD sfd)
{
    if (sfd->see.seekinf == NULL) {
        return;
    }
    sfsee_ExecHeadAnaly(sfd);
    sfsee_ExecFinAnaly(sfd);
}

/* once the decoders have read their headers, takes the byte rate from the system stream's header, or from the
   video's or the audio's */
static void sfsee_ExecHeadAnaly(SFD sfd)
{
    SFSEE_SEEKINF *seek;
    SFHDS_FHD *fhd;
    SFSEE_MPS *mps;
    SFSEE_VID *vid;
    SFSEE_AUD *aud;
    Sint32 audflg;
    Sint32 vidflg;
    Sint32 brate;
    Sint32 unit;
    Sint32 fsize;
    Sint32 len;

    seek = sfd->see.seekinf;
    fhd = &seek->fhd;
    mps = &seek->mps;
    vid = &seek->vid;
    aud = &seek->aud;
    if (seek->stat != 0) {
        return;
    }
    if (sfsee_IsAudioAnalyzing(sfd, aud, &audflg) != 0) {
        return;
    }
    if (sfsee_IsVideoAnalyzing(sfd, vid, &vidflg) != 0) {
        return;
    }
    if (sfsee_IsMpsStream(sfd) != 0) {
        mps->flg = 1;
        if (fhd->flg == 0) {
            brate = mps->brate;
        } else if (fhd->brate > 0) {
            fsize = seek->fsize_usr;
            len = fhd->sys.maxlen_vid;
            if (fsize > 0 && len > 0) {
                /* the user's file size over the video's length, in milliseconds */
                brate = UTY_MulDiv(fsize, 1000, len);
            } else {
                brate = fhd->brate;
            }
        } else if (SFHDS_GetMuxVerNum(sfd) < 108) {
            /* before 1.08 the rate was in units of 2018 / 2048 bytes */
            brate = (mps->brate << 11) / 2018;
        } else {
            brate = mps->brate;
        }
        unit = mps->unit;
    } else if (vidflg != 0) {
        brate = vid->brate;
        unit = vid->unit;
    } else if (audflg != 0) {
        brate = aud->brate;
        unit = aud->unit;
    } else {
        return;
    }
    seek->brate = brate;
    seek->unit = unit;
    seek->stat = 1;
    sfsee_UpdateEByteRate(sfd);
}

/* whether the audio decoder is still reading its header; *flg is whether there is audio */
static Sint32 sfsee_IsAudioAnalyzing(SFD sfd, SFSEE_AUD *aud, Sint32 *flg)
{
    Sint32 cond;

    if (SFTRN_IsSetup(sfd, SFTRN_AD) != 0) {
        cond = SFSET_GetCond(sfd, SFD_COND_AUDIO);
        if (cond == 1) {
            *flg = cond;
            return aud->flg == 0;
        }
    }
    *flg = 0;
    return 0;
}

static Sint32 sfsee_IsVideoAnalyzing(SFD sfd, SFSEE_VID *vid, Sint32 *flg)
{
    Sint32 cond;

    if (SFTRN_IsSetup(sfd, SFTRN_VD) != 0) {
        cond = SFSET_GetCond(sfd, SFD_COND_VIDEO);
        if (cond == 1) {
            *flg = cond;
            return vid->flg == 0;
        }
    }
    *flg = 0;
    return 0;
}

static Sint32 sfsee_IsMpsStream(SFD sfd)
{
    return SFTRN_IsSetup(sfd, SFTRN_SD) != 0;
}

Sint32 SFD_IsSeekAble(SFD sfd, Sint32 *flg)
{
    *flg = 0;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_ISSEEKABLE);
    }
    sfsee_IsSeekAble(sfd->see.seekinf, flg);
    return 0;
}

/* with the header read, through the position table or the byte rate */
static void sfsee_IsSeekAble(SFSEE_SEEKINF *seek, Sint32 *flg)
{
    Sint32 end;

    *flg = 0;
    if (seek == NULL) {
        return;
    }
    sfsee_IsHeadAnalyEnd(seek, &end);
    if (end == 0) {
        return;
    }
    if (seek->tbl != NULL || seek->ebrate > 0) {
        *flg = 1;
    }
}

Sint32 SFD_CnvTimeToPos(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *pos)
{
    SFSEE_OBJ *see;
    Sint32 able;

    *pos = 0;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_CNVTIMETOPOS);
    }
    see = &sfd->see;
    sfsee_IsSeekAble(see->seekinf, &able);
    if (able == 0) {
        return 0;
    }
    sfsee_CnvTimeToPos(see->seekinf, time, tunit, pos);
    return 0;
}

static void sfsee_CnvTimeToPos(SFSEE_SEEKINF *seek, Sint32 time, Sint32 tunit, Sint32 *pos)
{
    if (seek->tbl != NULL) {
        sfsee_SearchTimeToPos(seek->tbl, time, tunit, pos);
        return;
    }
    *pos = UTY_MulDiv(seek->ebrate, time, tunit);
}

static void sfsee_SearchTimeToPos(void *tbl, Sint32 time, Sint32 tunit, Sint32 *pos)
{
    *pos = 0;
}

Sint32 SFD_CnvPosToTime(SFD sfd, Sint32 pos, Sint32 *time, Sint32 *tunit)
{
    SFSEE_OBJ *see;
    Sint32 able;

    *time = 0;
    *tunit = 1;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_CNVPOSTOTIME);
    }
    see = &sfd->see;
    sfsee_IsSeekAble(see->seekinf, &able);
    if (able == 0) {
        return 0;
    }
    sfsee_CnvPosToTime(see->seekinf, pos, time, tunit);
    return 0;
}

static void sfsee_CnvPosToTime(SFSEE_SEEKINF *seek, Sint32 pos, Sint32 *time, Sint32 *tunit)
{
    if (seek->tbl != NULL) {
        sfsee_SearchPosToTime(seek->tbl, pos, time, tunit);
        return;
    }
    if (seek->ebrate <= 0) {
        *time = 0;
    } else {
        *time = UTY_MulDiv(pos, 1000, seek->ebrate);
    }
    *tunit = 1000;
}

static void sfsee_SearchPosToTime(void *tbl, Sint32 pos, Sint32 *time, Sint32 *tunit)
{
    *time = 0;
    *tunit = 1000;
}

/* stops, then restarts from pos with the kinds of stream the seek information found */
Sint32 SFD_Seek(SFD sfd, SFSEE_POS *pos)
{
    SFSEE_SEEKINF *seek;
    Sint32 ecode;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SEEK);
    }
    seek = sfd->see.seekinf;
    if (seek == NULL) {
        return 0;
    }
    ecode = SFPLY_Stop(sfd);
    if (ecode != 0) {
        return ecode;
    }
    SFSET_SetCond(sfd, SFD_COND_HEADANALY, 0);
    if (seek->vid_play == 0) {
        SFSET_SetCond(sfd, SFD_COND_VIDEO, 0);
    }
    if (seek->aud_play == 0) {
        SFSET_SetCond(sfd, SFD_COND_AUDIO, 0);
    }
    sfd->see.pos = *pos;
    return SFTRN_CallTrSetup(sfd, SFTRN_FN_SEEK);
}

Sint32 SFD_SetFileSize(SFD sfd, Sint32 fsize)
{
    SFSEE_SEEKINF *seek;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETFILESIZE);
    }
    seek = sfd->see.seekinf;
    if (seek == NULL) {
        return 0;
    }
    seek->fsize_usr = fsize;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

Sint32 SFD_SetTotTime(SFD sfd, Sint32 time, Sint32 tunit)
{
    SFSEE_SEEKINF *seek;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETTOTTIME);
    }
    seek = sfd->see.seekinf;
    if (seek == NULL) {
        return 0;
    }
    seek->time_usr = time;
    seek->tunit_usr = tunit;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

Sint32 SFD_SetByteRate(SFD sfd, Sint32 brate)
{
    SFSEE_SEEKINF *seek;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETBYTERATE);
    }
    seek = sfd->see.seekinf;
    if (seek == NULL) {
        return 0;
    }
    seek->brate_usr = brate;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

Sint32 SFD_SetSeekPos(SFD sfd, Sint32 pos)
{
    SFSEE_SEEKINF *seek;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETSEEKPOS);
    }
    seek = sfd->see.seekinf;
    if (seek != NULL) {
        seek->seekpos = pos;
    }
    return 0;
}

/* at the end of the stream: its size from what the input read, its length from the timer */
static void sfsee_ExecFinAnaly(SFD sfd)
{
    SFSEE_SEEKINF *seek;
    SFTIM_TTU *ttu;
    SFSEE_POS *pos;
    Sint32 upd;
    Sint32 ofs;
    Sint32 tot;

    ttu = &sfd->tim.ttu[2]; /* the video's length, which the video transfer fixes at its end */
    pos = &sfd->see.pos;
    seek = sfd->see.seekinf;
    if (SFCON_IsEndcodeSkip(sfd) != 0) {
        return;
    }
    upd = 0;
    if (seek->fsize <= 0) {
        if (pos->time == SFSEE_POS_NONE) {
            ofs = 0;
        } else {
            ofs = seek->seekpos;
        }
        if (ofs >= 0) {
            tot = sfsee_GetInSjReadTot(sfd);
            if (tot != -1) {
                upd = 1;
                seek->fsize = ofs + tot;
            }
        }
    }
    if (seek->time <= 0 && ttu->time > 0) {
        seek->time = ttu->time;
        upd = 1;
        seek->tunit = ttu->tunit;
    }
    if (upd == 0) {
        return;
    }
    sfsee_UpdateEByteRate(sfd);
}

/* the bytes read from the input transfer's buffer, or -1 */
static Sint32 sfsee_GetInSjReadTot(SFD sfd)
{
    SFTRN_OBJ *trn;
    SFBUF_OBJ *buf;
    Sint32 tot;

    trn = sfd->trn;
    buf = &sfd->buf[trn[SFTRN_IN].obuf[0]];
    trn = &trn[buf->rtrn];
    tot = trn->rtot;
    if (tot < 0) {
        tot = -1;
    }
    return tot;
}

/* the user's byte rate, else the one from the user's size and length, else the header's, else the one from the
   size and length found */
static void sfsee_UpdateEByteRate(SFD sfd)
{
    SFSEE_SEEKINF *seek;
    Sint32 fsize;
    Sint32 time;
    Sint32 tunit;

    seek = sfd->see.seekinf;
    if (seek->brate_usr > 0) {
        seek->ebrate = seek->brate_usr;
        return;
    }
    fsize = seek->fsize_usr;
    time = seek->time_usr;
    tunit = seek->tunit_usr;
    if (fsize <= 0 || time <= 0) {
        if (seek->brate > 0) {
            seek->ebrate = seek->brate;
            return;
        }
        if (fsize <= 0) {
            fsize = seek->fsize;
        }
        if (time <= 0) {
            time = seek->time;
            tunit = seek->tunit;
        }
        if (fsize <= 0 || time <= 0) {
            seek->ebrate = seek->brate;
            return;
        }
    }
    seek->ebrate = UTY_MulDiv(fsize, tunit, time);
}
