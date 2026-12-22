/*
 * cri_host.c  CRI's ADX and Sofdec as the game sees them, over the host's files (files.c). ADXF's AFS partitions
 * and reads finish at once; ADXT's streams play through port/snd/adx_play.c; Sofdec's movies through sfd_dec.c,
 * their sound on adx_play.c's movie stream. docs/DATA.md describes the reads' timing. The streams are outside the
 * state: what the game sees of them (an ADXT's end) is timed by the frames, and their starts and stops go through
 * port/snd/snd_req.c, which drops those a frame run again made before.
 */

#include <stdlib.h>

#include "decomp.h"
#include "host.h"

#include "adx_play.h"
#include "movie_ahead.h"
#include "native.h"
#include "sfd_dec.h"
#include "snd.h"
#include "snd_req.h"
#include "state.h"

/* ADXF's partitions: an AFS file's directory */
typedef struct {
    int handle;     /* the AFS file's disc_open handle, or -1 */
    uint32_t count;
    uint32_t *entry; /* each file's offset and size */
} PART;

static PART parts[ADXF_PART_MAX];

typedef struct {
    int used;
    int stat;
    int handle;
    int own;        /* the handle is the object's (ADXF_Open), to close with it */
    uint32_t ofst;  /* the file's first byte in handle's file */
    uint32_t size;
    uint32_t pos;   /* the next sector to read */
} HOST_ADXF;

static HOST_ADXF adxfs[ADXF_OBJ_MAX];

static uint32_t le32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

Sint32 ADXF_LoadPartitionNw(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo)
{
    PART *pt = &parts[ptid];
    uint8_t head[8];
    uint8_t *table;
    uint32_t i;

    (void)dir;
    (void)ptinfo;
    if (ptid < 0 || ptid >= ADXF_PART_MAX) {
        return ADXF_ERR_PRM;
    }
    if (pt->handle > 0) {
        disc_close(pt->handle - 1);
    }
    free(pt->entry);
    memset(pt, 0, sizeof *pt);
    pt->handle = disc_open(fname) + 1;
    if (pt->handle == 0 || disc_read(pt->handle - 1, 0, head, 8) != 8 || memcmp(head, "AFS", 4) != 0) {
        host_log("ADXF_LoadPartitionNw %d: %s is not an AFS file on the disc", ptid, fname);
        return ADXF_ERR_FATAL;
    }
    pt->count = le32(head + 4);
    table = malloc(pt->count * 8);
    pt->entry = malloc(pt->count * 8);
    disc_read(pt->handle - 1, 8, table, pt->count * 8);
    for (i = 0; i < pt->count * 2; i++) {
        pt->entry[i] = le32(table + i * 4);
    }
    free(table);
    host_log("ADXF partition %d: %s, %u files", ptid, fname, pt->count);
    return 0;
}

Sint32 ADXF_GetPtStat(Sint32 ptid)
{
    return parts[ptid].handle > 0 ? ADXF_STAT_READEND : ADXF_STAT_ERROR;
}

static ADXF new_adxf(int handle, int own, uint32_t ofst, uint32_t size)
{
    int i;

    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        if (!adxfs[i].used) {
            HOST_ADXF *f = &adxfs[i];

            f->used = 1;
            f->stat = ADXF_STAT_STOP;
            f->handle = handle;
            f->own = own;
            f->ofst = ofst;
            f->size = size;
            f->pos = 0;
            return (ADXF)f;
        }
    }
    host_log("ADXF: more than %d files open", ADXF_OBJ_MAX);
    return NULL;
}

ADXF ADXF_OpenAfs(Sint32 ptid, Sint32 flid)
{
    PART *pt = &parts[ptid];

    if (ptid < 0 || ptid >= ADXF_PART_MAX || pt->handle == 0 || flid < 0 || (uint32_t)flid >= pt->count) {
        host_log("ADXF_OpenAfs %d %d: no such file", ptid, flid);
        return NULL;
    }
    return new_adxf(pt->handle - 1, 0, pt->entry[flid * 2], pt->entry[flid * 2 + 1]);
}

ADXF ADXF_Open(Char8 *fname, void *atr)
{
    int h = disc_open(fname);
    ADXF f;

    (void)atr;
    if (h < 0) {
        host_log("ADXF_Open %s: no such file", fname);
        return NULL;
    }
    f = new_adxf(h, 1, 0, disc_size(h));
    if (f == NULL) {
        disc_close(h);
    }
    return f;
}

void ADXF_Close(ADXF adxf)
{
    HOST_ADXF *f = (HOST_ADXF *)adxf;

    if (f != NULL && f->used) {
        if (f->own) {
            disc_close(f->handle);
        }
        f->used = 0;
    }
}

Sint32 ADXF_GetFsizeSct(ADXF adxf)
{
    HOST_ADXF *f = (HOST_ADXF *)adxf;

    return (Sint32)((f->size + ADXF_DEF_SCT_SIZE - 1) / ADXF_DEF_SCT_SIZE);
}

Sint32 ADXF_GetFsizeByte(ADXF adxf)
{
    return (Sint32)((HOST_ADXF *)adxf)->size;
}

/* nsct sectors from the file's next: the file's bytes, then what follows it in the AFS file, as the drive reads */
Sint32 ADXF_ReadNw(ADXF adxf, Sint32 nsct, void *buf)
{
    HOST_ADXF *f = (HOST_ADXF *)adxf;
    uint32_t at = f->ofst + f->pos * ADXF_DEF_SCT_SIZE;
    uint32_t want = (uint32_t)nsct * ADXF_DEF_SCT_SIZE;
    int got = disc_read(f->handle, at, buf, want);

    if (got < 0) {
        f->stat = ADXF_STAT_ERROR;
        return ADXF_ERR_FATAL;
    }
    if ((uint32_t)got < want) {
        memset((uint8_t *)buf + got, 0, want - got);
    }
    f->pos += nsct;
    f->stat = ADXF_STAT_READEND;
    return nsct;
}

Sint32 ADXF_GetStat(ADXF adxf)
{
    return ((HOST_ADXF *)adxf)->stat;
}

Sint32 ADXF_StopNw(ADXF adxf)
{
    ((HOST_ADXF *)adxf)->stat = ADXF_STAT_STOP;
    return 0;
}

Sint32 ADXF_Stop(ADXF adxf)
{
    return ADXF_StopNw(adxf);
}

/* ADXT: the streams, adx_play.c's. The game sets volumes before it creates its streams (CS_ConfDefault): a null
   handle's call does nothing, where the PS2 wrote to low memory. */
static ADXT_OBJ talks[ADX_PLAY_MAX];
static int talk_count;

/* an ADXT's time as the game sees it: its file's samples (0: it loops), those played before a pause, and the blank
   from which it plays (while not paused). It ends at the blank its samples run out, as the stream heard would were it
   run with the frames: the first blank whose samples go past them */
static struct {
    uint32_t total, done;
    unsigned from;
    int paused;
} times[ADX_PLAY_MAX];

/* the samples made by the blanks before blank b */
static uint64_t blank_samples(unsigned b)
{
    return (uint64_t)b * SND_RATE * 1001 / 60000;
}

/* a start or stop of a stream, as snd_req.c matches them */
typedef struct {
    uint32_t what; /* 1 start, 2 stop */
    int32_t s, handle;
    uint32_t ofst, size;
    uintptr_t user;
} ADX_REQ;

static int stream_req(uint32_t what, int s, int handle, uint32_t ofst, uint32_t size, void *user)
{
    ADX_REQ r;

    memset(&r, 0, sizeof r);
    r.what = what;
    r.s = s;
    r.handle = handle;
    r.ofst = ofst;
    r.size = size;
    r.user = (uintptr_t)user;
    return snd_req(SND_REQ_ADX, &r, sizeof r);
}

static void stream_stop(int s)
{
    if (stream_req(2, s, 0, 0, 0, NULL)) {
        adx_play_stop(s);
    }
}

void ADXT_Init(void)
{
}

ADXT ADXT_Create(int maxnch, void *work, int worksize)
{
    (void)work;
    (void)worksize;
    if (talk_count == ADX_PLAY_MAX) {
        host_log("ADXT_Create: more than %d streams", ADX_PLAY_MAX);
        return NULL;
    }
    talks[talk_count].used = 1;
    talks[talk_count].stat = ADXT_STAT_STOP;
    talks[talk_count].maxnch = (Sint8)maxnch;
    return &talks[talk_count++];
}

void ADXT_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj)
{
    (void)func;
    (void)obj;
}

void ADXT_StartAfs(ADXT adxt, int patid, int fid)
{
    PART *pt = &parts[patid];
    int s;

    if (adxt == NULL) {
        return;
    }
    s = (int)(adxt - talks);
    if (patid < 0 || patid >= ADXF_PART_MAX || pt->handle == 0 || fid < 0 || (uint32_t)fid >= pt->count) {
        host_log("ADXT_StartAfs %d %d: no such file", patid, fid);
        adxt->stat = ADXT_STAT_ERROR;
        return;
    }
    if (adx_play_length(pt->handle - 1, NULL, NULL, pt->entry[fid * 2], pt->entry[fid * 2 + 1], &times[s].total) !=
        ADX_PLAY_PLAYING) {
        adxt->stat = ADXT_STAT_ERROR;
        stream_stop(s);
        return;
    }
    adxt->stat = ADXT_STAT_PLAYING;
    times[s].done = 0;
    times[s].from = host_vsyncs;
    if (stream_req(1, s, pt->handle - 1, pt->entry[fid * 2], pt->entry[fid * 2 + 1], NULL)) {
        adx_play_start(s, pt->handle - 1, pt->entry[fid * 2], pt->entry[fid * 2 + 1]);
        snd_req_started(adx_play_started(s));
    }
}

/* (the game's seamless list is never filled: nothing plays) */
void ADXT_StartSeamless(ADXT adxt)
{
    if (adxt != NULL) {
        stream_stop((int)(adxt - talks));
        times[adxt - talks].total = 0;
        adxt->stat = ADXT_STAT_PLAYING;
    }
}

void ADXT_Stop(ADXT adxt)
{
    if (adxt != NULL) {
        stream_stop((int)(adxt - talks));
        adxt->stat = ADXT_STAT_STOP;
    }
}

int ADXT_GetStat(ADXT adxt)
{
    if (adxt == NULL) {
        return ADXT_STAT_STOP;
    }
    if (adxt->stat == ADXT_STAT_PLAYING && times[adxt - talks].total != 0) {
        int s = (int)(adxt - talks);
        uint64_t played = times[s].done;

        if (!times[s].paused) {
            played += blank_samples(host_vsyncs) - blank_samples(times[s].from);
        }

        if (played > times[s].total) {
            adxt->stat = ADXT_STAT_PLAYEND;
        }
    }
    return adxt->stat;
}

void ADXT_Pause(ADXT adxt, int sw)
{
    if (adxt != NULL) {
        int s = (int)(adxt - talks);

        if (sw && !times[s].paused) {
            times[s].done += (uint32_t)(blank_samples(host_vsyncs) - blank_samples(times[s].from));
        } else if (!sw && times[s].paused) {
            times[s].from = host_vsyncs;
        }
        times[s].paused = sw != 0;
        adx_play_pause(s, sw);
    }
}

void ADXT_SetOutVol(ADXT adxt, int vol)
{
    if (adxt != NULL) {
        adxt->outvol = (Sint16)vol;
        adx_play_volume((int)(adxt - talks), vol);
    }
}

void ADXT_SetOutputMono(int flag)
{
    adx_play_mono(flag);
}

/* Sofdec: a player of the disc's SFD files (sfd_dec.c), timed by the vertical blanks since its start, never the
   host's clock. Frame k (from 0) is the one to show from the blank after k frame times have passed (at 29.97 frames
   a second, blank 2k + 1); a frame the game hasn't taken by then is dropped. The sound plays on adx_play.c's movie
   stream from the start's blank. The play ends once the video's frames are shown and the sound's length has
   passed, so the end doesn't depend on whether the sound is heard. */
#define MOVIE_MAX_W 320
#define MOVIE_MAX_H 512

typedef struct {
    int handle;
    uint32_t ofst;
} MOVIE_SRC;

typedef struct {
    MwsfdIf *vtbl;
    int width;          /* the frames the game takes (the player's largest) */
    int height;
    MwsfdStat stat;
    SFD_DEC *dec;
    int far;            /* movie_ahead plays it, not dec */
    const uint32_t *rows; /* and its frame last come due */
    MOVIE_SRC src;
    uint32_t size;
    int own;            /* src.handle is the player's, to close */
    int loop;           /* mwPlyStartAfsLp's: from the start again at the end */
    MOVIE_SRC entry;    /* the file queued for mwPlyStartSeamless, handle -1 if none */
    uint32_t entry_size;
    unsigned start;     /* host_vsyncs at the start */
    uint32_t rate_num;  /* the video's frame rate, rate_num / rate_den */
    uint32_t rate_den;
    uint32_t decoded;   /* frames decoded */
    int fresh;          /* the last decoded isn't taken yet */
    int video_end;
    uint32_t sound_blanks; /* the sound's length in vertical blanks */
    int ahead;          /* the next frame, a blank before it's due: 1 decoded, 2 begun, -1 none there (the end) */
    unsigned busy;      /* host_vsyncs + 1 when a frame was last decoded or came due */
} PLAYER;

/* the frame the game copies (flSfdReloadTexture): static, so that its address in the game's state is the build's.
   Not in the state: written whole for each fresh picture (mwPlyGetCurFrm) and copied by the game in the same call,
   read nowhere after */
static uint32_t movie_pix[MOVIE_MAX_W * MOVIE_MAX_H] __attribute__((aligned(16)));

const MOVIE_AHEAD *movie_ahead;
#if MOVIE_PAD != NATIVE_FRAME_PAD
#error the padding of a frame is not what the renderer takes
#endif

static int movie_read(void *user, uint32_t ofst, void *buf, uint32_t size)
{
    MOVIE_SRC *src = user;

    return disc_read(src->handle, src->ofst + ofst, buf, size);
}

/* the movie's sound as it's heard: its own reader of the file, outside the state as the stream is, so what it has
   read never changes the decoder's (sfd_dec.c) */
static MOVIE_SRC heard_src;
static SFD_AUDIO *heard;

/* the movie's sound's length in blanks, from its ADX file as read gives it: 0 if it has none */
static uint32_t sound_blanks(SFD_READ read, void *a)
{
    uint8_t h[16];
    uint32_t len, n = 0;

    if (adx_play_length(-1, read, a, 0, UINT32_MAX, &len) == ADX_PLAY_PLAYING &&
        read(a, 0, h, sizeof h) == (int)sizeof h) {
        uint32_t rate = (uint32_t)h[8] << 24 | h[9] << 16 | h[10] << 8 | h[11];
        uint32_t total = (uint32_t)h[12] << 24 | h[13] << 16 | h[14] << 8 | h[15];

        /* blanks of 1001 / 60000 s */
        n = rate ? (uint32_t)(((uint64_t)total * 60000 + (uint64_t)rate * 1001 - 1) / ((uint64_t)rate * 1001)) : 0;
    }
    return n;
}

static void movie_close(PLAYER *p)
{
    stream_stop(ADX_PLAY_MOVIE);
    sfd_dec_close(p->dec);
    p->dec = NULL;
    if (p->far) {
        movie_ahead->close();
        p->far = 0;
    }
    if (p->own) {
        disc_close(p->src.handle);
        p->own = 0;
    }
}

static void movie_open(PLAYER *p, int handle, uint32_t ofst, uint32_t size, int own, const char *name)
{
    int w, ht;
    SFD_AUDIO *a;

    movie_close(p);
    p->src.handle = handle;
    p->src.ofst = ofst;
    p->size = size;
    p->own = own;
    p->decoded = 0;
    p->fresh = 0;
    p->video_end = 0;
    p->ahead = 0;
    p->sound_blanks = 0;
    p->start = host_vsyncs;
    if (movie_ahead != NULL) {
        p->far = 1;
        ht = movie_ahead->open(handle, ofst, size, p->width, p->height);
    } else {
        p->dec = sfd_dec_open(movie_read, &p->src, size);
        ht = p->dec != NULL;
    }
    if (!ht) {
        host_log("movie %s: not a movie", name);
        p->stat = MWSFD_STAT_ERROR;
        return;
    }
    if (p->far) {
        movie_ahead->info(&w, &ht, &p->rate_num, &p->rate_den);
        p->sound_blanks = sound_blanks(movie_ahead->sound, NULL);
        adx_play_stop(ADX_PLAY_MOVIE);
        adx_play_start_read(ADX_PLAY_MOVIE, movie_ahead->sound, NULL);
        goto playing;
    }
    sfd_dec_info(p->dec, &w, &ht, &p->rate_num, &p->rate_den);
    if (stream_req(1, ADX_PLAY_MOVIE, handle, ofst, size, p->dec)) {
        adx_play_stop(ADX_PLAY_MOVIE); /* (before its reader goes) */
        sfd_audio_close(heard);
        heard_src = p->src;
        heard = sfd_audio_open(movie_read, &heard_src, size);
        if (heard != NULL) {
            adx_play_start_read(ADX_PLAY_MOVIE, sfd_audio_read, heard);
            snd_req_started(adx_play_started(ADX_PLAY_MOVIE));
        }
    }
    a = sfd_audio_open(movie_read, &p->src, size);
    p->sound_blanks = a != NULL ? sound_blanks(sfd_audio_read, a) : 0;
    sfd_audio_close(a);
playing:
    host_log("movie %s: %dx%d at %u/%u frames a second, sound %u blanks", name, w, ht, p->rate_num, p->rate_den,
             p->sound_blanks);
    p->stat = MWSFD_STAT_PLAYING;
}

/* the frames due by now decoded */
static void movie_advance(PLAYER *p)
{
    uint32_t elapsed, due;

    if (p->stat != MWSFD_STAT_PLAYING || (p->dec == NULL && !p->far)) {
        return;
    }
    elapsed = host_vsyncs - p->start;
    /* frames whose time has come: elapsed blanks of 1001 / 60000 s against frames of rate_den / rate_num s */
    due = elapsed == 0 ? 0
                       : (uint32_t)(((uint64_t)(elapsed - 1) * p->rate_num * 1001) /
                                    ((uint64_t)p->rate_den * 60000)) + 1;
    while (!p->video_end && p->decoded < due) {
        int got;

        if (p->far) {
            p->rows = movie_ahead->frame(p->decoded);
            got = p->rows != NULL;
        } else if (p->ahead == 1 || p->ahead == -1) {
            got = p->ahead > 0;
        } else {
            got = sfd_dec_next(p->dec); /* (one begun ahead finished) */
        }
        p->ahead = 0;
        p->busy = host_vsyncs + 1;
        if (got) {
            p->decoded++;
            p->fresh = 1;
        } else {
            p->video_end = 1;
        }
    }
    /* in a blank where none came due, the next frame begun ahead of its time once the last is taken: a frame's
       work shared between its two blanks (at 29.97 frames a second, one due every other blank), half its
       macroblocks decoded here, the rest and its pixels in the blank it's due */
    if (!p->far && !p->video_end && p->ahead == 0 && !p->fresh && p->busy != host_vsyncs + 1) {
        int got = sfd_dec_part(p->dec, 1, 2);

        p->ahead = got < 0 ? 2 : got > 0 ? 1 : -1;
        p->busy = host_vsyncs + 1;
    }
    if (p->video_end && elapsed >= p->sound_blanks) {
        if (p->loop) {
            int own = p->own;

            p->own = 0; /* the handle kept open for the next */
            movie_open(p, p->src.handle, p->src.ofst, p->size, own, "(again)");
            p->loop = 1;
        } else {
            movie_close(p);
            p->stat = MWSFD_STAT_PLAYEND;
        }
    }
}

static void ply_nop(void)
{
}

static void ply_stop(MWPLY mwply)
{
    PLAYER *p = (PLAYER *)mwply;

    movie_close(p);
    p->stat = MWSFD_STAT_STOP;
    p->loop = 0;
}

static void ply_start_fname(MWPLY mwply, char *fname)
{
    PLAYER *p = (PLAYER *)mwply;
    int h = disc_open(fname);

    p->loop = 0;
    if (h < 0) {
        host_log("movie %s: no such file", fname);
        movie_close(p);
        p->stat = MWSFD_STAT_ERROR;
        return;
    }
    movie_open(p, h, 0, disc_size(h), 1, fname);
}

static MwsfdStat ply_get_stat(MWPLY mwply)
{
    PLAYER *p = (PLAYER *)mwply;

    movie_advance(p);
    return p->stat;
}

static void ply_set_out_vol(MWPLY mwply, int vol)
{
    (void)mwply;
    adx_play_volume(ADX_PLAY_MOVIE, vol);
}

static MwsfdIf ply_if = {
    ply_nop, ply_nop, ply_nop, NULL, NULL, ply_stop, ply_start_fname, ply_stop, ply_get_stat, NULL, NULL,
    ply_set_out_vol,
};

static PLAYER player = { &ply_if };

Sint32 mwPlyCalcWorkCprmSfd(MwsfdCrePrm *cprm)
{
    (void)cprm;
    return 64;
}

MWPLY mwPlyCreateSofdec(MwsfdCrePrm *cprm)
{
    PLAYER *p = &player;

    if (cprm->max_width > MOVIE_MAX_W || cprm->max_height > MOVIE_MAX_H || cprm->max_width % 16 ||
        cprm->max_height % 16) {
        host_log("mwPlyCreateSofdec: %dx%d frames not made", cprm->max_width, cprm->max_height);
        return NULL;
    }
    movie_close(p);
    memset(p, 0, sizeof *p);
    p->vtbl = &ply_if;
    p->width = cprm->max_width;
    p->height = cprm->max_height;
    p->stat = MWSFD_STAT_STOP;
    p->entry.handle = -1;
    return (MWPLY)p;
}

void mwPlyGetCurFrm(MWPLY mwply, MwsfdFrmInf *frm)
{
    PLAYER *p = (PLAYER *)mwply;

    memset(frm, 0, sizeof *frm);
    movie_advance(p);
    if (p->fresh && (p->dec != NULL || p->far)) {
        if (p->far) {
            frm->bufadr = (unsigned char *)(uintptr_t)p->rows;
            frm->buffmt = NATIVE_SFD_ROWS;
        } else {
            sfd_dec_blocks(p->dec, movie_pix, p->width, p->height);
            frm->bufadr = (unsigned char *)movie_pix;
            frm->buffmt = MWSFD_BUFFMT_MB_ARGB8888;
        }
        frm->width = p->width;
        frm->height = p->height;
        frm->x_mb = p->width / 16;
        frm->y_mb = p->height / 16;
        frm->fno = (int)p->decoded - 1;
    }
}

void mwPlyRelCurFrm(MWPLY mwply)
{
    ((PLAYER *)mwply)->fresh = 0;
}

static int afs_file(int patid, int fid, uint32_t *ofst, uint32_t *size)
{
    PART *pt = &parts[patid];

    if (patid < 0 || patid >= ADXF_PART_MAX || pt->handle == 0 || fid < 0 || (uint32_t)fid >= pt->count) {
        host_log("movie %d/%d: no such file", patid, fid);
        return -1;
    }
    *ofst = pt->entry[fid * 2];
    *size = pt->entry[fid * 2 + 1];
    return pt->handle - 1;
}

void mwPlyEntryAfs(MWPLY mwply, int patid, int fid)
{
    PLAYER *p = (PLAYER *)mwply;

    p->entry.handle = afs_file(patid, fid, &p->entry.ofst, &p->entry_size);
}

void mwPlyEntryFname(MWPLY mwply, char *fname)
{
    PLAYER *p = (PLAYER *)mwply;

    if (p->entry.handle >= 0 && p->entry_size == 0) {
        disc_close(p->entry.handle);
    }
    /* a file of its own: entry_size 0 marks the handle as the player's */
    p->entry.handle = disc_open(fname);
    p->entry.ofst = 0;
    p->entry_size = 0;
}

void mwPlyStartAfsLp(MWPLY mwply, int patid, int fid)
{
    PLAYER *p = (PLAYER *)mwply;
    uint32_t ofst, size;
    int h = afs_file(patid, fid, &ofst, &size);

    if (h < 0) {
        movie_close(p);
        p->stat = MWSFD_STAT_ERROR;
        return;
    }
    movie_open(p, h, ofst, size, 0, "(AFS)");
    p->loop = 1;
}

void mwPlyStartSeamless(MWPLY mwply)
{
    PLAYER *p = (PLAYER *)mwply;
    int h = p->entry.handle;

    p->loop = 0;
    p->entry.handle = -1;
    if (h < 0) {
        movie_close(p);
        p->stat = MWSFD_STAT_ERROR;
        return;
    }
    if (p->entry_size == 0) {
        movie_open(p, h, 0, disc_size(h), 1, "(queued)");
    } else {
        movie_open(p, h, p->entry.ofst, p->entry_size, 0, "(queued)");
    }
}

/* the flip's wait for the vertical blank (acrmw.c's flmwFlip): the host's frame */
void mwPlySwitchToIdle(void)
{
    host_vsync_wait();
}

/* the state's CRI side: the partitions, the open files, the streams' players and the movie's */
void cri_host_state(void)
{
    state_add(parts, sizeof parts, "ADXF partitions");
    state_add(adxfs, sizeof adxfs, "ADXF files");
    state_add(talks, sizeof talks, "ADXT players");
    state_add(&talk_count, sizeof talk_count, "ADXT count");
    state_add(times, sizeof times, "ADXT times");
    state_add(&player, sizeof player, "movie player");
    sfd_dec_state();
}
