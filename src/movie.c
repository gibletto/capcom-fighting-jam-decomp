/* The movies, played with Sofdec into a texture that movie_draw puts on the screen. */
#include "adxsub.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "flps2etc.h"
#include "flsfd.h"
#include "loader.h"
#include "movie.h"
#include "mwsfd.h"
#include "o_sub0.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"

#define MOVIE_TEX 480    /* the movie texture's slot in mem_tex */
#define SFD_VOL_MIN -960 /* the quietest volume Sofdec takes */

/* a movie: its file, type, bit rate in kbps, frame size, and its AFS file id (0 to open it by name) */
typedef struct {
    int fname;            /* 0x0 */
    int ftype;            /* 0x4 */
    unsigned short mbps;  /* 0x8 */
    unsigned short width; /* 0xA */
    unsigned short height; /* 0xC */
    unsigned short afs;   /* 0xE */
} SFD_TBL;

/* the movie playing */
typedef struct {
    unsigned int mw_frame; /* 0x00 */
    MWPLY mwhn;            /* 0x04 */
    MwsfdCrePrm cprm;      /* 0x08 */
    MwsfdFrmInf frm;       /* 0x38 */
    MwsfdStat stat;        /* 0x84 */
    unsigned int draw_ok;  /* 0x88: a frame is in the texture */
    unsigned int tex_id;   /* 0x8C */
    unsigned short w;      /* 0x90 */
    unsigned short h;      /* 0x92 */
    char bgm_on;           /* 0x94: the movie has sound */
    char movie_no;         /* 0x95 */
    unsigned short afs;    /* 0x96 */
} SFD_WORK;

static SFD_TBL sfd_tbl[16] = {
    { 0, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },  { 1, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
    { 2, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },  { 3, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
    { 4, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },  { 5, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
    { 6, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },  { 7, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
    { 8, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },  { 9, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
    { 10, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 }, { 11, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
    { 12, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 }, { 13, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
    { 14, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 }, { 15, MWSFD_FTYPE_SFD, 8000, 320, 448, 0 },
};

#ifdef TARGET_PS2
/* the console has the attract movie alone */
static char *sfd_file[1] = {
#ifdef TARGET_US
    "movie\\all_d1_e.sfd",
#elif defined(TARGET_EU)
    "movie\\all_d1_p.sfd", /* the PAL movie */
#else
    "movie\\all_d1.sfd",
#endif
};
#else
static char *sfd_file[16] = {
    "movie\\all_d1.sfd",   "movie\\sf2mjc02.sfd", "movie\\sf2mjc03.sfd", "movie\\sf2mjc04.sfd",
    "movie\\sf2mjc05.sfd", "movie\\sf2mjc06.sfd", "movie\\sf2mjc07.sfd", "movie\\sf2mjc08.sfd",
    "movie\\sf2mjc09.sfd", "movie\\sf2mjc10.sfd", "movie\\sf2mjc11.sfd", "movie\\sf2mjc12.sfd",
    "movie\\sf2mjc13.sfd", "movie\\sf2mjc14.sfd", "movie\\sf2mjc15.sfd", "movie\\sf2mjc16.sfd",
};
#endif

SFD_WORK sfd_work;

/* Takes the frame off the screen and stops the player. */
static inline void movie_stop(SFD_WORK *sfd)
{
    sfd_work.draw_ok = 0;
    if (sfd_work.mwhn) mwPlyStop(sfd->mwhn);
}

/* Queues movie no after the one playing. */
static inline void movie_entry(SFD_TBL *stbl)
{
    SFD_WORK *sfd = &sfd_work;

    if (sfd_work.afs) mwPlyEntryAfs(sfd->mwhn, sfd->afs, stbl->fname);
    else mwPlyEntryFname(sfd->mwhn, sfd_file[stbl->fname]);
}

void movie_reset(void)
{
    memset(&sfd_work, 0, sizeof(sfd_work));
}

/* Creates the player and its texture for movie no: 0, or -1 if either fails. */
int movie_start(int no)
{
    MwsfdCrePrm *cprm;
    SFD_WORK *sfd;
    unsigned short width;
    unsigned short height;
    SFD_TBL *stbl;

    stbl = &sfd_tbl[no];
    flCompactVRAM();
    flCompact();
    sfd = &sfd_work;
    sfd_work.movie_no = no;
    cprm = &sfd_work.cprm;
    memset(cprm, 0, sizeof(*cprm));
    cprm->compo_mode = 17;
    cprm->ftype = stbl->ftype;
    cprm->max_bps = stbl->mbps * 1000;
    cprm->max_width = width = stbl->width;
    cprm->max_height = height = stbl->height;
    cprm->nfrm_pool_wk = 3;
    cprm->max_stm = 4;
    cprm->wksize = (mwPlyCalcWorkCprmSfd(cprm) + 63) & ~63;
    cprm->work = RAM_FREE_WORK_START;
    memset(cprm->work, 0, cprm->wksize);
    sfd_work.mwhn = mwPlyCreateSofdec(cprm);
    if (!sfd_work.mwhn) return -1;
    sfd->tex_id = flSfdCreateTextureEX(&sfd->mwhn, width, height);
    if (sfd->tex_id == 0) return -1;
    mem_tex[MOVIE_TEX] = sfd->tex_id;
    sfd->w = width;
    sfd->h = height;
    if (stbl->ftype == MWSFD_FTYPE_SFD) sfd->bgm_on = 1;
    else sfd->bgm_on = 0;
    sfd->afs = stbl->afs;
    return 0;
}

/* Starts movie no, or with file_list queues it after the one playing, at the volume of the options' BGM level. */
void movie_request(int no, int file_list)
{
    static char sfd_vol[5] = { 0, 2, 4, 6, 7 };
    SFD_WORK *sfd;
    short vol;
    unsigned char tbl;
    SFD_TBL *stbl;

    stbl = &sfd_tbl[no];
    sfd = &sfd_work;
    movie_stop(sfd);
    if (file_list == 0) {
        if (sfd->afs) mwPlyStartAfsLp(sfd->mwhn, sfd->afs, stbl->fname);
        else mwPlyStartFname(sfd->mwhn, sfd_file[stbl->fname]);
    } else {
        movie_entry(stbl);
        mwPlyStartSeamless(sfd->mwhn);
    }
    if (sfd->bgm_on == 1) {
        tbl = sfd_vol[Sys->bgm_volume];
        switch (Sys->demo_sound) {
        case 1:
            tbl /= 2;
            break;
        case 2:
            tbl = 0;
            break;
        }
        vol = adx_vol_tbl[adx_cnfvol_tbl[tbl]];
        if (vol < SFD_VOL_MIN) vol = SFD_VOL_MIN;
        mwPlySetOutVol(sfd->mwhn, vol);
    }
}

/* Ends the movie: with sw, keeps the player and only lets go of the texture. */
void movie_exit2(unsigned char sw)
{
    SFD_WORK *sfd;

    sfd = &sfd_work;
    if (sw == 0) {
        if (sfd->mwhn) {
            movie_stop(sfd);
            mwPlyDestroy(sfd->mwhn);
        }
        memset(&sfd_work, 0, sizeof(sfd_work));
    } else {
        if (sfd->mwhn) {
            if (sfd->tex_id) release_texture(MOVIE_TEX, 1);
            sfd->draw_ok = 0;
            sfd->mwhn = 0;
        }
        memset(&sfd_work, 0, sizeof(sfd_work));
    }
}

void movie_exit(void)
{
    SFD_WORK *sfd;

    sfd = &sfd_work;
    movie_stop(sfd);
    if (sfd->mwhn) {
        if (sfd->tex_id) release_texture(MOVIE_TEX, 1);
        mwPlyDestroy(sfd->mwhn);
        sfd->draw_ok = 0;
        sfd->mwhn = 0;
    }
    memset(&sfd_work, 0, sizeof(sfd_work));
}

int movie_status_ck(void)
{
    return mwPlyGetStat(sfd_work.mwhn);
}

/* Copies the player's newest frame into the texture: whether there is one to draw. */
int movie_server(void)
{
    MwsfdFrmInf frm;
    SFD_WORK *sfd;

    sfd = &sfd_work;
    if (!sfd_work.mwhn) return 0;
    mwPlyGetCurFrm(sfd->mwhn, &frm);
    if (frm.bufadr) {
        sfd->frm = frm;
        sfd->draw_ok = 1;
        flSfdReloadTexture(sfd->tex_id, &sfd->frm, sfd->w, sfd->h);
        mwPlyRelCurFrm(sfd->mwhn);
    }
    return sfd->draw_ok;
}

/* Draws the movie for one frame, whether or not the server has a new one. */
void movie_draw2(void)
{
    sfd_work.draw_ok = 1;
    movie_draw();
    sfd_work.draw_ok = 0;
}

void movie_draw(void)
{
    SFD_WORK *sfd;
    FLStrip spr;

    sfd = &sfd_work;
    if (sfd_work.tex_id == 0) return;
    if (sfd->draw_ok == 0) return;
    SetFilterMode(1);
    flSetRenderState(FLRENDER_TEXSTAGE0, sfd->tex_id);
    flSetRenderState(FLRENDER_ALPHAREF, 0);
    flSetRenderState(FLRENDER_ZOPE, 7);
    SetTrnslMode(1, 0);
    flSetRenderState(FLRENDER_TEXTUREADDRESSING, 0x20000);
    flSetRenderState(FLRENDER_ZWRITE, 0);
    spr.x = -1;
    spr.y = -1;
    spr.w = 640;
    spr.h = 448;
    spr.t1.u = 0;
    spr.t1.v = 0;
    spr.t2.u = sfd->w - 1;
    spr.t2.v = sfd->h - 1;
    spr.c = 0xFFFFFFFF;
    flps0008(&spr);
    flSetRenderState(FLRENDER_ZOPE, 3);
    flSetRenderState(FLRENDER_TEXTUREADDRESSING, 0);
    flSetRenderState(FLRENDER_ZWRITE, 1);
}
