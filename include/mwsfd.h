/* CRI Sofdec, the movie player library: a player handle and the calls the game makes on it. */
#ifndef MWSFD_H
#define MWSFD_H

#define MWSFD_FTYPE_NONE 0 /* none Sofdec plays */
#define MWSFD_FTYPE_SFD 1 /* a stream with video and audio */
#define MWSFD_FTYPE_MPV 2 /* video alone (M1V) */
#define MWSFD_FTYPE_VONLYSFD 3 /* a stream with video alone */

/* how frames are composed: the modes that need the additional information's joint */
#define MWSFD_COMPO_AUTO 0
#define MWSFD_COMPO_Z 0x101

typedef enum {
    MWSFD_STAT_STOP = 0,
    MWSFD_STAT_PREP = 1,
    MWSFD_STAT_PLAYING = 2,
    MWSFD_STAT_PLAYEND = 3,
    MWSFD_STAT_ERROR = 4,
} MwsfdStat;

typedef enum {
    MWSFD_BUFFMT_DEFAULT = 0,
    MWSFD_BUFFMT_MB_YCC420 = 1,
    MWSFD_BUFFMT_MB_ARGB8888 = 2,
    MWSFD_BUFFMT_PLN_YCC420 = 3,
} MwsfdBufFmt;

/* what the frames keep time with */
#define MWSFD_SYNCMODE_NONE 0 /* none: each frame is shown once decoded */
#define MWSFD_SYNCMODE_VSYNC 1
#define MWSFD_SYNCMODE_AUDIO 2 /* the audio, where the stream has it, else the vsyncs */

/* where the decoder runs */
typedef enum {
    MWSFD_DEC_SVR_IDLE = 0,
    MWSFD_DEC_SVR_MAIN = 1,
    MWSFD_DEC_SVR_END = 2,
} MwsfdDecSvr;

/* how the decoder runs: the vsync rate, and when frames are shown */
typedef struct {
    float vhz;        /* 0x00 */
    int disp_cycle;   /* 0x04 */
    int disp_latency; /* 0x08 */
    MwsfdDecSvr dec_svr; /* 0x0C */
    int rsv[4];       /* 0x10 */
} MwsfdInitPrm;

/* what a player is created for, and its work area */
typedef struct {
    int ftype;        /* 0x00 */
    int max_bps;      /* 0x04 */
    int max_width;    /* 0x08 */
    int max_height;   /* 0x0C */
    int nfrm_pool_wk; /* 0x10 */
    int max_stm;      /* 0x14 */
    char *work;       /* 0x18 */
    int wksize;       /* 0x1C */
    int compo_mode;   /* 0x20 */
    MwsfdBufFmt buffmt; /* 0x24 */
    int rsv[2];       /* 0x28 */
} MwsfdCrePrm;

/* a decoded frame */
typedef struct {
    unsigned char *bufadr; /* 0x00: 0 while no frame is ready */
    MwsfdBufFmt buffmt;    /* 0x04 */
    int width;             /* 0x08 */
    int height;            /* 0x0C */
    int x_mb;              /* 0x10 */
    int y_mb;              /* 0x14 */
    int ptype;             /* 0x18 */
    int fps;               /* 0x1C */
    int fno;               /* 0x20 */
    int time;              /* 0x24 */
    int tunit;             /* 0x28 */
    int concat_cnt;        /* 0x2C */
    int fno_per_file;      /* 0x30 */
    int time_per_file;     /* 0x34 */
    int errcnt;            /* 0x38 */
    int rcvcnt;            /* 0x3C */
    void *usrdatptr;       /* 0x40 */
    int usrdatsize;        /* 0x44 */
    int frmtype;           /* 0x48: MWSFD_FRMTYPE_ */
} MwsfdFrmInf;

/* a frame's picture types */
#define MWSFD_PTYPE_I 1
#define MWSFD_PTYPE_P 2
#define MWSFD_PTYPE_B 3
#define MWSFD_PTYPE_D 4

/* how a frame is shown: whole, or as its two fields */
#define MWSFD_FRMTYPE_FRAME 0
#define MWSFD_FRMTYPE_FIELD 2

/* the planes of a 4:2:0 frame */
typedef struct {
    signed char *y_ptr;  /* 0x00 */
    signed char *cb_ptr; /* 0x04 */
    signed char *cr_ptr; /* 0x08 */
    int y_width;           /* 0x0C */
    int cb_width;          /* 0x10 */
    int cr_width;          /* 0x14 */
} MwsfdYccPlane;

/* what a stream's start says about it */
typedef struct {
    int playable; /* 0x00 */
    int ftype;    /* 0x04 */
    int width;    /* 0x08 */
    int height;   /* 0x0C */
    int fps;      /* 0x10: frames in 1000 seconds */
    int sfreq;    /* 0x14: the audio's sampling rate */
    int nch;      /* 0x18: and channels */
    int frmnum;   /* 0x1C: the frames, -1 if the header doesn't say */
} MwsfdHdrInf;

/* the frames a play has lost so far */
typedef struct {
    int ndrop;        /* 0x00: skipped in decoding or dropped from the display */
    int nskip_dec;    /* 0x04 */
    int nskip_disp;   /* 0x08 */
    int nskip_emptyb; /* 0x0C: the empty B pictures skipped */
    int nbpa;         /* 0x10: the pauses for the buffers */
} MwsfdPlyInf;

typedef struct _mwsfd_if MwsfdIf;

/* a player: its handle is opaque, and starts with its methods */
typedef struct _mwply_obj MWPLY_OBJ, *MWPLY;
#define MWPLY_VTBL(mwply) (*(MwsfdIf **)(mwply))

/* a player's methods */
struct _mwsfd_if {
    void (*QueryInterface)();                          /* 0x00 */
    void (*AddRef)();                                  /* 0x04 */
    void (*Release)();                                 /* 0x08 */
    void (*VsyncHndl)(MWPLY mwply);                    /* 0x0C */
    int (*ExecSvrHndl)(MWPLY mwply);                   /* 0x10 */
    void (*Destroy)(MWPLY mwply);                      /* 0x14 */
    void (*StartFname)(MWPLY mwply, char *fname);      /* 0x18 */
    void (*Stop)(MWPLY mwply);                         /* 0x1C */
    MwsfdStat (*GetStat)(MWPLY mwply);                 /* 0x20 */
    void (*GetTime)(MWPLY mwply, int *ncount, int *tscale); /* 0x24 */
    void (*Pause)(MWPLY mwply, int sw);                /* 0x28 */
    void (*SetOutVol)(MWPLY mwply, int vol);           /* 0x2C */
    int (*GetOutVol)(MWPLY mwply);                     /* 0x30 */
    void (*SetOutPan)(MWPLY mwply, int chno, int pan); /* 0x34 */
    int (*GetOutPan)(MWPLY mwply, int chno);           /* 0x38 */
    void (*StartSj)(MWPLY mwply, void *sji);           /* 0x3C */
    void (*StartMem)(MWPLY mwply, void *addr, int len); /* 0x40 */
};

#define mwPlyDestroy(mwply) (MWPLY_VTBL(mwply)->Destroy(mwply))
#define mwPlyStartFname(mwply, fname) (MWPLY_VTBL(mwply)->StartFname(mwply, fname))
#define mwPlyStop(mwply) (MWPLY_VTBL(mwply)->Stop(mwply))
#define mwPlyGetStat(mwply) (MWPLY_VTBL(mwply)->GetStat(mwply))
#define mwPlySetOutVol(mwply, vol) (MWPLY_VTBL(mwply)->SetOutVol(mwply, vol))

void mwPlyInitSfdFx(MwsfdInitPrm *iprm);
void mwPlySwitchToIdle(void);
int mwPlyCalcWorkCprmSfd(MwsfdCrePrm *cprm);
MWPLY mwPlyCreateSofdec(MwsfdCrePrm *cprm);
void mwPlyGetCurFrm(MWPLY mwply, MwsfdFrmInf *frm);
void mwPlyRelCurFrm(MWPLY mwply);
void mwPlyEntryFname(MWPLY mwply, char *fname);
void mwPlyEntryAfs(MWPLY mwply, int patid, int fid);
void mwPlyStartAfsLp(MWPLY mwply, int patid, int fid);
void mwPlyStartSeamless(MWPLY mwply);

#endif
