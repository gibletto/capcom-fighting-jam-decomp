/* Streams and disc loads through CRI ADX: the music's volume and fades, and a queue of files to load or routines to
   call in turn. */
#include "adxsub.h"
#include "common.h"
#include "cri_adxf.h"
#include "cri_adxt.h"
#include "cse.h"
#include "eekernel.h"
#include "fladx.h"
#include "flps2etc.h"
#include "flsfd.h"
#include "movie.h"
#include "string.h"
#include "system.h"

#define STR_MAX 1      /* streams */
#define LOAD_Q_MAX 64  /* queued loads */
#define VOL_MIN -999   /* the quietest volume ADXT_SetOutVol is given */

/* an AFS file number: its partition << 16 | its file */
#define AFS_PTID(no) (((no) >> 16) & 0xFFFF)
#define AFS_FLID(no) ((no) & 0xFFFF)

enum {
    LOAD_AFS = 0,  /* a file of an AFS partition */
    LOAD_FILE = 1, /* a file by name */
    LOAD_CALL = 2, /* a routine to call */
};

/* an AFS partition and the work area for its directory */
typedef struct {
    char *fname;
    char *ptinfo;
} AFS_TBL;

/* a stream's channels and work area size */
typedef struct {
    int ch;
    int size;
} SIZ_TBL;

/* a stream's volume and fade */
typedef struct {
    int stat;    /* 0x00: ADXT_GetStat's */
    short mvol;  /* 0x04: the master volume, a step of adx_vol_tbl */
    short cvol;  /* 0x06: the current volume */
    short cpan;  /* 0x08 */
    short fvols; /* 0x0A: the fade's start volume */
    short fvole; /* 0x0C: the fade's end volume */
    short ftmri; /* 0x0E: the fade's length */
    short ftmrc; /* 0x10: the fade's frames left */
} STR_W;

/* a queued load: LOAD_AFS reads file fnum to adrs, LOAD_FILE the file named in free, LOAD_CALL calls fnum with cnt of
   the words in free; flag is -1 while the entry is unused */
typedef struct {
    int flag;          /* 0x00 */
    unsigned int fnum; /* 0x04: an AFS file number, or the routine */
    unsigned int cnt;  /* 0x08 */
    char *adrs;        /* 0x0C */
    char free[240];    /* 0x10 */
} LOAD_Q;

/* the queue's reader */
typedef struct {
    char busy;   /* 0x00: entries are queued */
    char r_no;   /* 0x01: the entry's step: open, read, close */
    char rev[2]; /* 0x02 */
    int rd_idx;  /* 0x04 */
    int wr_idx;  /* 0x08 */
    ADXF adxf;   /* 0x0C: the file being read */
} LOAD_W;

LOAD_W load_w;
LOAD_Q load_q[LOAD_Q_MAX];
char *adxw[STR_MAX];
ADXT adxt[STR_MAX];
STR_W str_w[STR_MAX];
static char ptinfo00[380];
static char ptinfo01[6428];

static AFS_TBL afs_tbl[2] = {
    { "afs00.afs", ptinfo00 },
#ifdef TARGET_OVERSEAS
    { "a_data_e.afs", ptinfo01 }, /* the overseas discs' English data */
#else
    { "afs_data.afs", ptinfo01 },
#endif
};
static SIZ_TBL siz_tbl[2] = { { 2, 0x231E4 }, { 1, 0x159E4 } };

/* the stream volume for each step, in 0.1 dB */
short adx_vol_tbl[128] = {
    -999, -361, -326, -301, -281, -265, -252, -240, -230, -221, -213, -205, -198, -192, -186, -180,
    -175, -170, -165, -161, -156, -152, -149, -145, -141, -138, -135, -132, -128, -126, -123, -120,
    -117, -115, -112, -110, -107, -105, -103, -101, -98, -96, -94, -92, -90, -88, -87, -85,
    -83, -81, -79, -78, -76, -74, -73, -71, -70, -68, -67, -65, -64, -62, -61, -60,
    -58, -57, -56, -54, -53, -52, -51, -49, -48, -47, -46, -45, -44, -43, -41, -40,
    -39, -38, -37, -36, -35, -34, -33, -32, -31, -30, -29, -28, -27, -26, -25, -24,
    -24, -23, -22, -21, -20, -19, -18, -18, -17, -16, -15, -14, -13, -13, -12, -11,
    -10, -10, -9, -8, -7, -7, -6, -5, -4, -4, -3, -2, -2, -1, 0, 0,
};

/* the volume option's settings as steps of adx_vol_tbl */
unsigned char adx_cnfvol_tbl[8] = { 0, 18, 36, 54, 72, 90, 108, 127 };

/* sets port's volume to vol, no louder than its master volume */
static inline void str_set_vol(int port, int vol)
{
    STR_W *sw = &str_w[port];
    int out;

    if (sw->mvol < vol) {
        vol = sw->mvol;
    }
    sw->cvol = vol;
    out = (float)adx_vol_tbl[sw->cvol];
    if (out < VOL_MIN) {
        out = VOL_MIN;
    }
    ADXT_SetOutVol(adxt[port], out);
}

/* stops the stream and clears its volumes */
static inline void str_reset(void)
{
    int i;
    STR_W *sw;
    ADXT *adx;

    for (i = 0, sw = str_w, adx = adxt; i < STR_MAX; i++, sw++, adx++) {
        ADXT_Stop(*adx);
        ADXT_Pause(*adx, 0);
        memset(sw, 0, sizeof(STR_W));
    }
}

/* empties the load queue */
static inline void load_reset(void)
{
    int i;

    memset(&load_w, 0, sizeof(load_w));
    for (i = 0; i < LOAD_Q_MAX; i++) {
        load_q[i].flag = -1;
    }
}

/* frees lq and moves on to the next entry, the queue idle once it is empty */
static inline void load_next(LOAD_Q *lq)
{
    LOAD_W *lw = &load_w;
    int idx;

    lq->flag = -1;
    idx = ++lw->rd_idx;
    lw->rd_idx = idx % LOAD_Q_MAX;
    if (load_q[lw->rd_idx].flag < 0) {
        lw->busy = 0;
    }
}

static void call_func(LOAD_Q *lq);

static void adx_error(void *obj, char *msg)
{
}

/* Sets up ADX: the stream, the AFS partitions, the movie player and the sound driver. */
void Adx_init(void)
{
    AFS_TBL *at;
    SIZ_TBL *st;
    int i;
    int ret;

    flAdxInitialize("\\");
    ADXT_Init();
    ADXT_EntryErrFunc(adx_error, 0);
    for (st = siz_tbl, i = 0; i < STR_MAX; i++, st++) {
        adxw[i] = flAllocMemory(st->size);
        adxt[i] = ADXT_Create(st->ch, adxw[i], st->size);
        if (!adxt[i]) {
            scePrintf("adxt[%d] create error.\n", i);
            HANG();
        }
    }
    for (i = 0, at = afs_tbl; i < 2; i++, at++) {
        ret = ADXF_LoadPartitionNw(i, at->fname, 0, at->ptinfo);
        if (ret < 0) {
            scePrintf("load partition error, %d.\n", ret);
            HANG();
        }
        while (1) {
            ret = ADXF_GetPtStat(i);
            if (ret == ADXF_STAT_READEND) break;
            if (ret == ADXF_STAT_ERROR) {
                scePrintf("get pt stat error.\n");
                HANG();
            }
        }
    }
    scePrintf("Adx_init OK !!\n");
    str_reset();
    movie_reset();
    flSfdCrisofdecInit(0);
    cseInitSndDrv();
    load_reset();
}

/* The frame's stream fade and loads. */
void Adx_server(void)
{
    int i;

    for (i = 0; i < STR_MAX; i++) {
        STR_W *sw = &str_w[i];

        if (sw->ftmrc > 0 && sw->stat == ADXT_STAT_PLAYING) {
            sw->ftmrc--;
            str_set_vol(i, sw->fvols + (sw->fvole - sw->fvols) * (sw->ftmri - sw->ftmrc) / sw->ftmri);
        }
        sw->stat = ADXT_GetStat(adxt[i]);
    }
    load_task();
}

/* Reads AFS file no to adrs at once, trying up to 12 times; returns its size in bytes. */
int load_bin(unsigned int no, char *adrs)
{
    int err;
    int nsct;
    int stat;
    ADXF adxf;

    for (err = 0;; err++) {
        adxf = ADXF_OpenAfs(AFS_PTID(no), AFS_FLID(no));
        if (adxf != 0) {
            nsct = ADXF_GetFsizeSct(adxf);
            ADXF_ReadNw(adxf, nsct, adrs);
            do {
                stat = ADXF_GetStat(adxf);
            } while (stat == ADXF_STAT_READING);
            ADXF_Close(adxf);
            if (stat == ADXF_STAT_READEND) break;
        }
        if (err >= 11) break;
    }
    return nsct * ADXF_DEF_SCT_SIZE;
}

/* Queues AFS file no to be read to adrs. */
void load_bin_req(unsigned int no, char *adrs)
{
    LOAD_W *lw = &load_w;
    LOAD_Q *lq = &load_q[lw->wr_idx];
    int idx;

    if (lq->flag >= 0) {
        scePrintf("load queue overflow.\n");
        HANG();
    }
    lq->flag = LOAD_AFS;
    lq->fnum = no;
    lq->adrs = adrs;
    lw->busy = 1;
    idx = ++lw->wr_idx;
    lw->wr_idx = idx % LOAD_Q_MAX;
}

int load_busy_ck(void)
{
    return load_w.busy;
}

/* Stops the read in progress and empties the queue. */
void load_req_kill(void)
{
    LOAD_W *lw = &load_w;

    if (lw->adxf) {
        ADXF_StopNw(lw->adxf);
        ADXF_Close(lw->adxf);
        load_reset();
    }
}

/* The queue's frame: opens the next entry's file and starts its read, waits for it, and closes it. */
void load_task(void)
{
    int nsct;
    int stat;
    LOAD_W *lw = &load_w;
    LOAD_Q *lq = &load_q[lw->rd_idx];

    switch (lw->r_no) {
    case 0:
        if (!lw->busy) break;
        if (lw->adxf) {
            ADXF_StopNw(lw->adxf);
            ADXF_Close(lw->adxf);
        }
        if (lq->flag == LOAD_AFS) {
            lw->adxf = ADXF_OpenAfs(AFS_PTID(lq->fnum), AFS_FLID(lq->fnum));
            if (!lw->adxf) break;
            nsct = ADXF_GetFsizeSct(lw->adxf);
            ADXF_ReadNw(lw->adxf, nsct, lq->adrs);
            lw->r_no++;
        } else if (lq->flag == LOAD_CALL) {
            call_func(lq);
            load_next(lq);
        } else if (lq->flag == LOAD_FILE) {
            lw->adxf = ADXF_Open(lq->free, 0);
            if (!lw->adxf) break;
            nsct = ADXF_GetFsizeSct(lw->adxf);
            ADXF_ReadNw(lw->adxf, nsct, lq->adrs);
            lw->r_no++;
        }
        /* what both branches did is compiled out, leaving only the test */
        if (lw->r_no) {
        } else {
        }
        break;
    case 1:
        stat = ADXF_GetStat(lw->adxf);
        if (stat == ADXF_STAT_READING) break;
        if (stat == ADXF_STAT_ERROR) {
            ADXF_StopNw(lw->adxf);
            ADXF_Close(lw->adxf);
            lw->adxf = 0;
            lw->r_no = 0;
            break;
        }
        lw->r_no++;
        ADXF_StopNw(lw->adxf);
        break;
    case 2:
        stat = ADXF_GetStat(lw->adxf);
        if (stat == ADXF_STAT_STOP) {
            ADXF_Close(lw->adxf);
            lw->adxf = 0;
            load_next(lq);
            lw->r_no = 0;
        }
        break;
    }
}

/* calls lq's routine with its cnt arguments */
static void call_func(LOAD_Q *lq)
{
    void (*func)() = (void (*)())lq->fnum;
    unsigned int *arg = (unsigned int *)lq->free;
    unsigned int a0 = arg[0];
    unsigned int a1 = arg[1];
    unsigned int a2 = arg[2];
    unsigned int a3 = arg[3];

    if (lq->cnt == 0) {
        func();
    } else if (lq->cnt == 1) {
        func(a0);
    } else if (lq->cnt == 2) {
        func(a0, a1);
    } else if (lq->cnt == 3) {
        func(a0, a1, a2);
    } else if (lq->cnt == 4) {
        func(a0, a1, a2, a3);
    }
}

/* Starts port's stream: AFS file fid, or the seamless list if fid is negative. */
void str_play(int port, int fid)
{
    int vol = str_w[port].mvol;
    STR_W *sw = &str_w[port];
    ADXT *adx = &adxt[port];

    ADXT_Pause(*adx, 0);
    str_set_vol(port, vol);
    sw->ftmrc = 0;
    if (fid >= 0) {
        ADXT_StartAfs(*adx, 0, fid);
    } else {
        ADXT_StartSeamless(*adx);
    }
}

void str_pause(int port, int mode)
{
    ADXT_Pause(adxt[port], mode);
}

void str_stop(int port)
{
    ADXT_Stop(adxt[port]);
}

/* Takes the master volume from the volume option, and with type 1 sets it at once. */
void str_master_vol(int type)
{
    STR_W *sw;
    int i;

    for (i = 0; i < STR_MAX; i++) {
        sw = &str_w[i];
        sw->mvol = adx_cnfvol_tbl[Sys->bgm_volume];
        if (type == 1) {
            str_set_vol(i, str_w[i].mvol);
        }
    }
}

/* The master volume in the attract demo: by the demo sound option, full, half or none. */
void str_vol_demo(void)
{
    int i;
    STR_W *sw = &str_w[0];
    unsigned char b_vol = Sys->bgm_volume;

    switch (Sys->demo_sound) {
    case 1:
        b_vol /= 2;
        break;
    case 2:
        b_vol = 0;
        break;
    }
    sw->mvol = adx_cnfvol_tbl[b_vol];
    for (i = 0; i < STR_MAX; i++) {
        str_set_vol(i, sw->mvol);
    }
}

/* Fades port's stream out over timer frames. */
void str_fadeout(int port, int timer)
{
    STR_W *sw = &str_w[port];

    sw->fvols = sw->cvol;
    sw->fvole = 0;
    sw->ftmrc = timer;
    sw->ftmri = timer;
}

/* Fades port's stream from its volume to its master volume over timer frames. */
void str_fadein(int port, int timer)
{
    STR_W *sw = &str_w[port];

    sw->fvols = sw->cvol;
    sw->fvole = sw->mvol;
    sw->ftmrc = timer;
    sw->ftmri = timer;
}
