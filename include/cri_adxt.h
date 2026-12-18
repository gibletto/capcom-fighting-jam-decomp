/* CRI ADX, the streaming sound library: a talk (player) handle and the calls the game makes on it. */
#ifndef CRI_ADXT_H
#define CRI_ADXT_H

#include "cri_cvfs.h"
#include "cri_sj.h"
#include "cri_xpt.h"

/* a talk's state, ADXT_GetStat */
enum {
    ADXT_STAT_STOP = 0,
    ADXT_STAT_DECINFO = 1, /* reading the header */
    ADXT_STAT_PREP = 2,    /* filling the buffers */
    ADXT_STAT_PLAYING = 3,
    ADXT_STAT_DECEND = 4,  /* all decoded, the rest still playing */
    ADXT_STAT_PLAYEND = 5,
    ADXT_STAT_ERROR = 6,
};

/* where a talk's data comes from */
enum {
    ADXT_PMODE_FNAME = 0,
    ADXT_PMODE_AFS = 1,
    ADXT_PMODE_MEM = 2,
    ADXT_PMODE_SJ = 3,
    ADXT_PMODE_SLFILE = 4, /* a seamless loop: LSC's queue of files */
};

typedef struct _adx_talk *ADXT;

void ADXT_Init(void);
ADXT ADXT_Create(int maxnch, void *work, int worksize);
void ADXT_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj);
void ADXT_StartAfs(ADXT adxt, int patid, int fid);
void ADXT_StartSeamless(ADXT adxt);
void ADXT_Stop(ADXT adxt);
int ADXT_GetStat(ADXT adxt);
void ADXT_Pause(ADXT adxt, int sw);
void ADXT_SetOutVol(ADXT adxt, int vol);
void ADXT_SetOutputMono(int flag);

/* a stream: one file read into an SJ */
typedef struct _adxstm_obj *ADXSTM;

enum {
    ADXSTM_STAT_STOP = 1,
    ADXSTM_STAT_READING = 2,
    ADXSTM_STAT_READEND = 3,
    ADXSTM_STAT_ERROR = 4,
};

#define ADXSTM_MAX_OBJ 40
#define ADXSTM_NSCT_ALL 0xFFFFF /* a file's sectors when bound by name: all of it; to Start, no limit */

typedef struct _adxstm_obj {
    Sint8 used;
    Sint8 stat;
    Sint8 rdflg; /* 1: a read is out */
    Sint8 nrtry; /* failed reads in a row */
    SJ sj;
    CVFS cvfs;
    Sint32 ofst; /* the file's first sector */
    Sint32 flen;
    Sint32 fsct;
    Sint32 bsize_max; /* the most it asks the SJ for at a time */
    Sint32 bsize_min; /* it reads only while the SJ holds less data than this */
    Sint32 rdsct;     /* the read that is out */
    SJCK ck;          /* and the chunk it goes into */
    Sint32 rqsct;     /* the most a read asks for */
    Sint32 eos;       /* the sector it calls eosfn at */
    Uint32 rdbyte;    /* read since Start */
    void (*eosfn)(void *obj);
    void *eosobj;
    Sint32 bsize; /* the SJ's free space and data together */
    Sint8 pause;
    Sint8 bindflg;  /* 1: the server is to open fname */
    Sint8 closeflg; /* 1: and to close it */
    Sint8 startflg;
    Sint8 stopflg;
    Sint8 opened;
    Sint8 rsv[6]; /* unused */
    Char8 *fname;
    void *dir;
    Sint32 cursct; /* the next sector to read, from ofst */
    Uint32 maxsct; /* how much Start2 reads */
} ADXSTM_OBJ;

/* the decoder: ADX data from one SJ, samples out to one per channel */
typedef struct _adxsjd_obj *ADXSJD;

/* the amplitude meter */
typedef struct _adxamp_obj *ADXAMP;

enum {
    ADXSJD_STAT_STOP = 0,
    ADXSJD_STAT_DECINFO = 1, /* waiting for the header */
    ADXSJD_STAT_DECODE = 2,
    ADXSJD_STAT_DECEND = 3,
    ADXSJD_STAT_ERROR = 4, /* a header it can't decode */
};

#define ADXT_MAX_OBJ 16
#define ADXT_MAX_NCH 2
#define ADXT_PAN_AUTO (-128) /* the pan the data's header gives, else centre */
#define ADXT_PAN_LEFT (-15)  /* hard left and right, a stereo voice's pans when neither gives one */
#define ADXT_PAN_RIGHT 15
#define ADXT_SCT_LEN 2048 /* bytes in a sector of the stream */

/* an ACX file: ADX data one after another, its numbers big-endian */
typedef struct {
    Sint32 id;
    Sint32 nfile;
    struct {
        Sint32 ofst; /* from the start of the file */
        Sint32 len;
    } file[1];
} ADXT_ACX;

/* a talk */
typedef struct _adx_talk {
    Sint8 used;
    Sint8 stat;
    Sint8 pmode;
    Sint8 maxnch;
    ADXSJD sjd;
    ADXSTM stm;
    struct _ps2rna_obj *rna; /* cri_adxps2.h's ADXRNA */
    SJ sjf;                  /* the stream's ring buffer, over ibuf */
    SJ sji;                  /* what the decoder reads: sjf, or the caller's */
    SJ sjo[ADXT_MAX_NCH];    /* the decoded samples, over obuf */
    Sint8 *ibuf;
    Sint32 ibufbsize;
    Sint32 ibufxsize;
    Sint16 *obuf;
    Sint32 obufsize; /* samples a channel's ring buffer holds */
    Sint32 obufdist; /* and how far apart the channels' are */
    Sint32 svrfreq;
    Sint16 maxsct; /* sectors the stream buffers */
    Sint16 minsct; /* and the fewest it lets the buffer fall to */
    Sint16 outvol;
    Sint16 outpan[ADXT_MAX_NCH];
    Sint16 outbalance;
    Sint32 maxdecsmpl;
    Sint32 lpcnt;
    Sint32 lp_skiplen;
    Sint32 trp;
    Sint32 wpos;
    Sint32 mofst;
    Sint16 ercode;
    Sint32 edecpos;
    Sint16 edeccnt;
    Sint16 eshrtcnt;
    Sint8 lpflg;
    Sint8 autorcvr; /* restart by itself after an error */
    Sint8 fltmode;
    Sint8 execflag;
    Sint8 pstwait_flag;  /* wait for ADXT_IsReadyPlayStart's caller to start playing */
    Sint8 pstready_flag;
    Sint8 pause_flag;
    ADXAMP amp;
    SJ ampsji[ADXT_MAX_NCH];
    SJ ampsjo[ADXT_MAX_NCH];
    Sint32 time_ofst;
    Sint32 lesct;
    Sint32 trpnsmpl;
    struct _lsc_obj *lsc; /* cri_lsc.h's LSC */
    Sint8 lnkflg;
    Sint8 rsv;
    Sint16 rsv2;
    Uint32 tvofst; /* the time when paused or last measured */
    Uint32 svcnt;  /* adxt_vsync_cnt then */
    Sint32 decofst;
    Sint32 padsmpl;  /* samples of silence put out after the data ended */
    Sint8 stmstart;  /* the stream is still to be started, from the following */
    Char8 *fnbuf;    /* room for the file name, after ibuf */
    Char8 *fname;
    void *dir;
    Sint32 ofst;
    Sint32 nsct;
} ADXT_OBJ;

ADXT ADXT_Create3D(void *work, Sint32 worksize);
void ADXT_Destroy(ADXT adxt);
void ADXT_DestroyAll(void);
void ADXT_StartSj(ADXT adxt, SJ sj);
void ADXT_StopWithoutLsc(ADXT adxt);
void adxt_start_sj(ADXT adxt, SJ sj);
void adxt_start_stm(ADXT adxt, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
void ADXT_StartFname(ADXT adxt, Char8 *fname);
void ADXT_StartMem(ADXT adxt, void *adxdat);
void ADXT_StartMem2(ADXT adxt, void *adxdat, Sint32 datlen);
void ADXT_StartMemIdx(ADXT adxt, ADXT_ACX *acx, Sint32 no);
void ADXT_EntryFname(ADXT adxt, Char8 *fname);
void ADXT_EntryAfs(ADXT adxt, Sint32 ptid, Sint32 flid);
void ADXT_SetSeamlessLp(ADXT adxt, Sint32 flg);
void ADXT_StartFnameLp(ADXT adxt, Char8 *fname);
void ADXT_ReleaseSeamless(ADXT adxt);
Sint32 ADXT_GetNumFiles(ADXT adxt);
void ADXT_ResetEntry(ADXT adxt);
void ADXT_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale);
Sint32 ADXT_GetNumSmpl(ADXT adxt);
Sint32 ADXT_GetSfreq(ADXT adxt);
Sint32 ADXT_GetNumChan(ADXT adxt);
Sint32 ADXT_GetNumSmplObuf(ADXT adxt, Sint32 ch);
void ADXT_SetTranspose(ADXT adxt, Sint32 transps, Sint32 detune);
void ADXT_GetTranspose(ADXT adxt, Sint32 *transps, Sint32 *detune);
void adxt_trap_entry_lps(void *obj);
void adxt_trap_entry(void *obj);
void adxt_eos_entry(void *obj);
void adxt_set_outpan(ADXT adxt);
void adxt_nlp_trap_entry(void *obj);
void adxt_stat_decinfo(ADXT adxt);
void adxt_stat_prep(ADXT adxt);
void adxt_stat_playing(ADXT adxt);
void adxt_stat_decend(ADXT adxt);
void adxt_stat_playend(ADXT adxt);
void adxt_RcvrReplay(ADXT adxt);
void ADXT_ExecErrChk(ADXT adxt);
void ADXT_ExecRdErrChk(ADXT adxt);
void ADXT_ExecRdCompChk(ADXT adxt);
Sint32 ADXT_GetStatRead(ADXT adxt);
void ADXT_ExecServer(void);
void ADXT_ExecHndl(ADXT adxt);
void ADXT_SetDefSvrFreq(Sint32 freq);
void ADXT_SetLnkSw(ADXT adxt, Sint32 sw);
void ADXT_ExecFsSvr(void);
void ADXT_ExecFsServer(void);
Sint32 ADXT_IsActiveFsSvr(void);
void ADXT_ConfigVsyncSvr(Sint32 flag);
void ADXT_VsyncProc(void);
void ADXT_ResetLibrary(void);
void ADXT_Finish(void);
void ADXT_AttachDolbyProLogicII(ADXT adxt, void *work, Sint32 wksize);
void ADXT_DetachDolbyProLogicII(ADXT adxt);
void ADXT_SetOutPos(ADXT adxt, Sint32 x, Sint32 y);
void ADXT_InsertHdrSfa(ADXT adxt, Sint32 nch, Sint32 sfreq, Sint32 nsmpl);
void ADXT_SetOutPan(ADXT adxt, Sint32 ch, Sint32 pan);
Sint32 ADXT_GetOutPan(ADXT adxt, Sint32 ch);
Sint32 ADXT_GetOutVol(ADXT adxt);
void ADXT_SetSvrFreq(ADXT adxt, Sint32 freq);
void ADXT_SetAutoRcvr(ADXT adxt, Sint32 rcvr);
Sint32 ADXT_GetErrCode(ADXT adxt);
Sint32 ADXT_DiscardSmpl(ADXT adxt, Sint32 nsmpl);
void ADXT_SetTimeOfst(ADXT adxt, Sint32 ofst);
Sint32 ADXT_IsHeader(Uint8 *buf, Sint32 bsize, Sint32 *hdrlen);
Sint32 ADXT_IsEndcode(Uint8 *buf, Sint32 bsize, Sint32 *endlen);
Sint32 ADXT_InsertSilence(ADXT adxt, Sint32 nch, Sint32 nsmpl);

extern volatile Sint32 adxt_fssvr_enter_cnt; /* the step the file system server is at, 0 when it isn't running */
extern Char8 *volatile adxt_build;
extern Sint32 adxt_init_cnt;
extern Sint32 adxt_vsync_svr_flag; /* 1: ADXT_Init puts the servers on the threads' callbacks */
extern Sint32 adxt_vsync_cnt; /* fields since ADXT_Init */
extern ADXT_OBJ adxt_obj[ADXT_MAX_OBJ];

void ADXT_SetupRtimeNumStm(Sint32 num);
void ADXT_SetupNrmlNumStm(Sint32 num);
void ADXT_SetNumRetry(Sint32 num);
Sint32 ADXSTM_Init(void);
void ADXSTM_Reset(void);
void ADXSTM_Finish(void);
ADXSTM ADXSTM_Create(SJ sj, Sint32 maxsct);
void ADXSTM_Destroy(ADXSTM stm);
void ADXSTM_BindFileNw(ADXSTM stm, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
void ADXSTM_BindFile(ADXSTM stm, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
void ADXSTM_ReleaseFileNw(ADXSTM stm);
void ADXSTM_ReleaseFile(ADXSTM stm);
Sint32 ADXSTM_IsOpenedFile(ADXSTM stm);
Sint32 ADXSTM_GetStat(ADXSTM stm);
Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 pos);
Sint32 ADXSTM_Tell(ADXSTM stm);
Sint32 ADXSTM_Start(ADXSTM stm);
Sint32 ADXSTM_Start2(ADXSTM stm, Sint32 nsct);
void ADXSTM_StopNw(ADXSTM stm);
void ADXSTM_Stop(ADXSTM stm);
void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj);
void ADXSTM_SetEos(ADXSTM stm, Sint32 eos);
void ADXSTM_ExecServer(void);
Sint32 ADXSTM_GetCurOfst(ADXSTM stm, Sint32 *ofst);
Sint32 ADXSTM_GetBufSize(ADXSTM stm, Sint32 *min, Sint32 *max);
SJ ADXSTM_GetSj(ADXSTM stm);
Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 min, Sint32 max);
Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 nsct);
void ADXSTM_EntryErrFunc(ADXSTM stm, void (*func)(void *obj, Char8 *msg), void *obj);
Sint32 ADXSTM_GetFileLen(ADXSTM stm);
Sint32 ADXSTM_GetFileSct(ADXSTM stm);
void ADXSTM_SetPause(ADXSTM stm, Sint32 sw);
Sint32 ADXSTM_GetPause(ADXSTM stm);
void ADXSTM_GetCvdfsStat(ADXSTM stm, Sint32 *stat);
Sint32 ADXSTM_GetFad(ADXSTM stm, Sint32 *fad);
Sint32 ADXSTM_GetFsizeSct(Char8 *fname, Sint32 *nsct);
Sint32 ADXSTM_GetFsizeByte(Char8 *fname, Sint32 *nbyte);
void ADXSTM_SetSj(ADXSTM stm, SJ sj);
void ADXSTM_SetRdSct(ADXSTM stm, Sint32 nsct);
void ADXSTM_SetOfst(ADXSTM stm, Sint32 ofst);
Sint32 ADXSTM_GetReadFlg(ADXSTM stm);
void ADXSTM_OpenCvfs(ADXSTM stm);

/* ADXPD: the ADPCM expander, a frame of blocks at a time into one buffer a channel */
typedef struct _adxpd_obj *ADXPD;

enum {
    ADXPD_STAT_STOP = 0,
    ADXPD_STAT_START = 1,
    ADXPD_STAT_EXEC = 2,
    ADXPD_STAT_END = 3,
};

typedef struct _adxpd_obj {
    Sint32 used;
    Sint32 id; /* its place in adxpd_obj */
    Sint32 mode;
    Sint32 stat;
    Sint32 ndecblk; /* blocks expanded */
    Sint32 nch;
    Sint8 *ibuf;
    Sint32 nblk;
    Sint16 *obuf[ADXT_MAX_NCH];
    Sint16 dly[ADXT_MAX_NCH][2]; /* each channel's last two samples */
    Sint16 k0;                   /* the prediction's coefficients */
    Sint16 k1;
    Sint16 ext_k0; /* the key the data is scrambled with: its current value, multiplier and addend */
    Sint16 ext_km;
    Sint16 ext_ka;
} ADXPD_OBJ;

void ADXPD_Init(void);
void ADXPD_Finish(void);
ADXPD ADXPD_Create(void);
void ADXPD_SetCoef(ADXPD xpd, Sint32 sfreq, Sint32 cof);
void ADXPD_SetDly(ADXPD xpd, Sint16 *dly1, Sint16 *dly2);
void ADXPD_GetDly(ADXPD xpd, Sint16 *dly1, Sint16 *dly2);
void ADXPD_SetExtPrm(ADXPD xpd, Sint16 k0, Sint16 km, Sint16 ka);
void ADXPD_GetExtPrm(ADXPD xpd, Sint16 *k0, Sint16 *km, Sint16 *ka);
void ADXPD_Destroy(ADXPD xpd);
void ADXPD_SetMode(ADXPD xpd, Sint32 mode);
Sint32 ADXPD_GetStat(ADXPD xpd);
/* mono's obuf_r is NULL; Pro Logic II's is where ADXB's encoder puts the right channel */
Sint32 ADXPD_EntryMono(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r);
Sint32 ADXPD_EntrySte(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r);
Sint32 ADXPD_EntryPl2(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r);
void ADXPD_Start(ADXPD xpd);
void ADXPD_Stop(ADXPD xpd);
void ADXPD_Reset(ADXPD xpd);
Sint32 ADXPD_GetNumBlk(ADXPD xpd);
void ADXPD_ExecHndl(ADXPD xpd);
void ADXPD_ExecServer(void);
void adxpd_error(void);

/* the predictor's coefficients for a cutoff frequency at a sampling rate */
void ADX_GetCoefficient(Sint32 cof, Sint32 sfreq, Sint16 *k0, Sint16 *k1);
/* Expand nblk blocks of ibuf with the history in dly and the key from *ext_k0 (both kept up to date); give the
   blocks done. Stereo's blocks alternate between the channels. */
Sint32 ADX_DecodeMono4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *dly, Sint16 k0, Sint16 k1, Sint16 *ext_k0,
                       Sint16 ext_km, Sint16 ext_ka);
Sint32 ADX_DecodeSte4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                      Sint16 k0, Sint16 k1, Sint16 *ext_k0, Sint16 ext_km, Sint16 ext_ka);
Sint32 ADX_DecodeSte4AsSte(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                           Sint16 k0, Sint16 k1, Sint16 *ext_k0, Sint16 ext_km, Sint16 ext_ka);
Sint32 ADX_DecodeSte4AsMono(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                            Sint16 k0, Sint16 k1, Sint16 *ext_k0, Sint16 ext_km, Sint16 ext_ka);
/* The same with float arithmetic, without the key */
Sint32 ADX_DecodeMonoFloat(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *dly, Sint16 k0, Sint16 k1);
Sint32 ADX_DecodeSteFloat(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                          Sint16 k0, Sint16 k1);
Sint32 ADX_DecodeSteFloatAsSte(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                               Sint16 k0, Sint16 k1);
Sint32 ADX_DecodeSteFloatAsMono(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                                Sint16 k0, Sint16 k1);
extern Sint32 adx_decode_output_mono_flag; /* 1: ADX_DecodeSte4 and ADX_DecodeSteFloat mix stereo to mono */

/* ADXB: one stream's decoder, whatever its format; it writes the samples where its get_wr callback says */
typedef struct _adxb_obj *ADXB;

/* the formats ADXB_DecodeHeader recognises */
enum {
    ADXB_FMT_ADX = 0,
    ADXB_FMT_WAV = 1,
    ADXB_FMT_SPSD = 2,
    ADXB_FMT_AIFF = 3,
    ADXB_FMT_AU = 4,
    ADXB_FMT_AHX = 10,
    ADXB_FMT_AC3 = 15,
};

enum {
    ADXB_STAT_STOP = 0,
    ADXB_STAT_START = 1,
    ADXB_STAT_EXEC = 2,
    ADXB_STAT_DECEND = 3,
};

/* where to decode next: wpos samples into the buffer, room for nroom, and no more than nreq wanted */
typedef Sint16 *(*ADXB_GETWRFN)(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *nreq);
/* the samples decoded, from len bytes of data */
typedef void (*ADXB_ADDWRFN)(void *obj, Sint32 len, Sint32 nsmpl);

typedef struct _adxb_obj {
    Sint16 used;
    Sint16 hdrdec; /* 1 once a header has been decoded */
    Sint32 stat;
    ADXPD xpd;
    Sint8 enctype; /* the ADX header's: 3 and 4 ADX, 5 on AHX */
    Sint8 nbits;
    Sint8 nch;
    Sint8 blklen;
    Sint32 blksmpl;
    Sint32 sfreq;
    Sint32 nsmpl;
    Sint16 cof;
    Sint32 lpinsnsmpl; /* silence put before the data to align the loop */
    Sint16 nloop;
    Sint16 lptype;
    Sint32 lpspos;
    Sint32 lpsofst;
    Sint32 lpepos;
    Sint32 lpeofst;
    Sint32 maxnch;
    Sint16 *pcmbuf;
    Sint32 pcmbsize; /* samples a channel */
    Sint32 pcmbdist; /* and how far apart the channels are */
    struct _adxb_ent {
        Sint8 *data;
        Sint32 nblk;
        Sint32 nch;
        Sint32 blklen;
        Sint32 blksmpl;
        Sint16 *pcmbuf;
        Sint32 pcmbsize;
        Sint32 pcmbdist;
        Sint32 wpos;
        Sint32 nroom;
        Sint32 nreq;
    } ent; /* the data entered and where its samples go */
    Sint32 nblkdec;
    ADXB_GETWRFN get_wr;
    void *get_wr_obj;
    ADXB_ADDWRFN add_wr;
    void *add_wr_obj;
    Sint32 ndecsmpl; /* samples decoded since the header, with the default callbacks */
    Sint32 wpos;     /* where the default callbacks write next */
    Sint32 decnsmpl; /* the last decode's samples */
    Sint32 decdtlen; /* and bytes */
    Sint16 format;
    Sint16 pcmtype; /* WAV's and SPSD's sample width */
    Sint16 k0;      /* the key the data is scrambled with */
    Sint16 km;
    Sint16 ka;
    Sint16 snap_k0; /* ADXB_TakeSnapshot's copy of the expander's key and history */
    Sint16 snap_km;
    Sint16 snap_ka;
    Sint16 snap_dly1[ADXT_MAX_NCH];
    Sint16 snap_dly2[ADXT_MAX_NCH];
    void *ahx; /* the AHX decoder, when one is attached */
    Sint32 ahx_decsmpl;
    Sint32 ahx_decfrm;
    void *ac3; /* the AC-3 decoder, when one is attached */
    Sint32 ac3_decsmpl;
    Sint32 ac3_decfrm;
    Sint32 ainflen; /* the header's AINF chunk */
    Uint8 dataid[16];
    Sint16 defoutvol;
    Sint16 defpan[ADXT_MAX_NCH];
    struct _pl2enc_obj *pl2; /* the Dolby Pro Logic II encoder, when one is attached (cri_pl2enc.h's PL2ENC) */
    Sint32 pl2_x;            /* and the position ADXT_SetOutPos gave it */
    Sint32 pl2_y;
} ADXB_OBJ;

void ADXB_Init(void);
void ADXB_Finish(void);
ADXB ADXB_Create(Sint32 maxnch, Sint16 *pcmbuf, Sint32 pcmbsize, Sint32 pcmbdist);
void ADXB_Destroy(ADXB adxb);
Sint32 ADXB_DecodeHeaderAdx(ADXB adxb, Uint8 *buf, Sint32 bsize);
Sint32 ADXB_DecodeHeader(ADXB adxb, Uint8 *buf, Sint32 bsize);
void ADXB_EntryGetWrFunc(ADXB adxb, ADXB_GETWRFN func, void *obj);
void ADXB_EntryAddWrFunc(ADXB adxb, ADXB_ADDWRFN func, void *obj);
Sint16 *ADXB_GetPcmBuf(ADXB adxb);
Sint32 ADXB_GetFormat(ADXB adxb);
Sint32 ADXB_GetSfreq(ADXB adxb);
Sint32 ADXB_GetNumChan(ADXB adxb);
Sint32 ADXB_GetFmtBps(ADXB adxb);
Sint32 ADXB_GetOutBps(ADXB adxb);
Sint32 ADXB_GetBlkSmpl(ADXB adxb);
Sint32 ADXB_GetBlkLen(ADXB adxb);
Sint32 ADXB_GetTotalNumSmpl(ADXB adxb);
Sint32 ADXB_GetCof(ADXB adxb);
Sint32 ADXB_GetLpInsNsmpl(ADXB adxb);
Sint32 ADXB_GetNumLoop(ADXB adxb);
Sint32 ADXB_GetLpStartPos(ADXB adxb);
Sint32 ADXB_GetLpStartOfst(ADXB adxb);
Sint32 ADXB_GetLpEndPos(ADXB adxb);
Sint32 ADXB_GetLpEndOfst(ADXB adxb);
Sint32 ADXB_GetAinfLen(ADXB adxb);
Sint16 ADXB_GetDefOutVol(ADXB adxb);
Sint16 ADXB_GetDefPan(ADXB adxb, Sint32 ch);
Uint8 *ADXB_GetDataId(ADXB adxb);
void ADXB_TakeSnapshot(ADXB adxb);
void ADXB_RestoreSnapshot(ADXB adxb);
void ADXB_SetExtString(ADXB adxb, Char8 *str);
void ADXB_SetDefExtString(Char8 *str);
Sint32 ADXB_GetStat(ADXB adxb);
void ADXB_EntryData(ADXB adxb, Sint8 *data, Sint32 len);
void ADXB_Start(ADXB adxb);
void ADXB_Stop(ADXB adxb);
void ADXB_Reset(ADXB adxb);
Sint32 ADXB_GetDecDtLen(ADXB adxb);
Sint32 ADXB_GetDecNumSmpl(ADXB adxb);
ADXPD ADXB_GetAdxpd(ADXB adxb);
void ADXB_EvokeExpandMono(ADXB adxb, Sint32 nblk);
void ADXB_EvokeExpandSte(ADXB adxb, Sint32 nblk);
void ADXB_EvokeExpandPl2(ADXB adxb, Sint32 nblk);
void ADXB_EvokeDecode(ADXB adxb);
void ADXB_CopyExtraBufSte(Sint16 *buf, Sint32 bsize, Sint32 bdist, Sint32 nsmpl);
void ADXB_CopyExtraBufMono(Sint16 *buf, Sint32 bsize, Sint32 bdist, Sint32 nsmpl);
void ADXB_EndDecode(ADXB adxb);
void ADXB_ExecOneAdx(ADXB adxb);
void ADXB_ExecHndl(ADXB adxb);
void ADXB_ExecServer(void);
/* the key for a header's version and flags */
Sint32 adxb_get_key(ADXB adxb, Uint8 ver, Uint8 flag, Sint32 nsmpl, Sint16 *k0, Sint16 *km, Sint16 *ka);

/* the other formats' pieces, in their own modules */
Sint32 ADXB_CheckSpsd(Uint8 *buf);
Sint32 ADXB_CheckWav(Uint8 *buf);
Sint32 ADXB_CheckAiff(Uint8 *buf);
Sint32 ADXB_CheckAu(Uint8 *buf);
Sint32 ADXB_CheckAc3(Uint8 *buf);
Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Uint8 *buf, Sint32 bsize);
Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Uint8 *buf, Sint32 bsize);
Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Uint8 *buf, Sint32 bsize);
Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Uint8 *buf, Sint32 bsize);
Sint32 ADXB_DecodeHeaderAc3(ADXB adxb, Uint8 *buf, Sint32 bsize);
void ADXB_ExecOneSpsd(ADXB adxb);
void ADXB_ExecOneWav(ADXB adxb);
void ADXB_ExecOneWav16(ADXB adxb);
void ADXB_ExecOneWav8(ADXB adxb);
void ADXB_ExecOneWav4(ADXB adxb);
void ADXB_ExecOneAiff(ADXB adxb);
void ADXB_ExecOneAiff16(ADXB adxb);
void ADXB_ExecOneAiff8(ADXB adxb);
void ADXB_ExecOneAu(ADXB adxb);
void ADXB_ExecOneAu16(ADXB adxb);
void ADXB_ExecOneAu8(ADXB adxb);
void ADXB_ExecOneAuUlaw(ADXB adxb);
void ADXB_ExecOneAhx(ADXB adxb);
void ADXB_ExecOneAc3(ADXB adxb);
void ADXB_SetAhxInSj(ADXB adxb, SJ sj);
void ADXB_SetAhxDecSmpl(ADXB adxb, Sint32 nsmpl);
void ADXB_AhxTermSupply(ADXB adxb);
void ADXB_SetAc3InSj(ADXB adxb, SJ sj);
void ADXB_SetAc3DecSmpl(ADXB adxb, Sint32 nsmpl);
void ADXB_Ac3TermSupply(ADXB adxb);

/* hooks the AHX and AC-3 decoders and the Pro Logic II encoder fill in when they're attached */
extern void (*ahxsetextfunc)(void *ahx, Sint16 *key);
extern void (*pl2encodefunc)(ADXB adxb, Sint16 smpl, Sint16 *l, Sint16 *r);
extern void (*pl2resetfunc)(); /* PL2LINK_Reset when attached; ADXB_Stop calls it with no arguments */
extern void (*pl2detachfunc)(ADXT adxt);
extern void (*pl2setsfreqfunc)(ADXB adxb, Sint32 sfreq);
extern void (*ahxsetsjifunc)(void *ahx, SJ sj);
extern void (*ahxsetdecsmplfunc)(void *ahx, Sint32 nsmpl);
extern void (*ahxtermsupplyfunc)(void *ahx);
extern void (*ahxexecfunc)(ADXB adxb);
extern void (*ac3setsjifunc)(void *ac3, SJ sj);
extern void (*ac3termsupplyfunc)(void *ac3);
extern void (*ac3execfunc)(ADXB adxb);

#define ADXSJD_SPSDINFO_LEN 64

typedef struct _adxsjd_obj {
    Sint8 used;
    Sint8 stat;
    Sint8 maxnch;
    Sint8 tilleos; /* the data has no length (AU): it ends with the input */
    ADXB adxb;
    SJ sji;
    SJ sjo[ADXT_MAX_NCH];
    SJCK ick;                /* the data being decoded */
    SJCK ock[ADXT_MAX_NCH];  /* and where its samples go */
    Sint32 decnsmpl;
    Sint32 decdtlen;
    Sint32 decpos;
    Sint32 maxdecsmpl;
    Sint32 trapnsmpl; /* the trap fires when trapcnt reaches it; -1: never */
    Sint32 trapcnt;
    Sint32 trapdtlen;
    void (*trapfunc)(void *obj);
    void *trapobj;
    void (*fltfunc)(void *obj, Sint32 ch, Sint8 *data, Sint32 len); /* sees each channel's samples */
    void *fltobj;
    Sint8 spsdinfo[ADXSJD_SPSDINFO_LEN]; /* an SPSD stream's header, for the IOP */
    Sint32 hdrlen;
    Sint32 lnksw; /* go on to the ADX data after the footer */
} ADXSJD_OBJ;

void ADXSJD_Init(void);
void ADXSJD_Finish(void);
ADXSJD ADXSJD_Create(SJ sji, Sint32 maxnch, SJ *sjo);
void ADXSJD_Destroy(ADXSJD sjd);
Sint32 ADXSJD_GetStat(ADXSJD sjd);
void ADXSJD_SetInSj(ADXSJD sjd, SJ sji);
void ADXSJD_SetOutSj(ADXSJD sjd, Sint32 ch, SJ sjo);
void ADXSJD_SetMaxDecSmpl(ADXSJD sjd, Sint32 nsmpl);
void ADXSJD_TermSupply(ADXSJD sjd);
void ADXSJD_Start(ADXSJD sjd);
void ADXSJD_Stop(ADXSJD sjd);
void ADXSJD_ExecHndl(ADXSJD sjd);
void ADXSJD_ExecServer(void);
Sint32 ADXSJD_GetDecDtLen(ADXSJD sjd);
Sint32 ADXSJD_GetDecNumSmpl(ADXSJD sjd);
void ADXSJD_SetDecPos(ADXSJD sjd, Sint32 pos);
Sint32 ADXSJD_GetDecPos(ADXSJD sjd);
void ADXSJD_SetLnkSw(ADXSJD sjd, Sint32 sw);
Sint32 ADXSJD_GetLnkSw(ADXSJD sjd);
void ADXSJD_SetExtString(ADXSJD sjd, Char8 *str);
void ADXSJD_SetDefExtString(Char8 *str);
void ADXSJD_EntryFltFunc(ADXSJD sjd, void *func, void *obj);
void ADXSJD_EntryTrapFunc(ADXSJD sjd, void (*func)(void *obj), void *obj);
void ADXSJD_SetTrapNumSmpl(ADXSJD sjd, Sint32 nsmpl);
Sint32 ADXSJD_GetTrapNumSmpl(ADXSJD sjd);
void ADXSJD_SetTrapCnt(ADXSJD sjd, Sint32 cnt);
Sint32 ADXSJD_GetTrapCnt(ADXSJD sjd);
void ADXSJD_SetTrapDtLen(ADXSJD sjd, Sint32 len);
Sint32 ADXSJD_GetTrapDtLen(ADXSJD sjd);
Sint32 ADXSJD_GetFormat(ADXSJD sjd);
Sint32 ADXSJD_GetSfreq(ADXSJD sjd);
Sint32 ADXSJD_GetNumChan(ADXSJD sjd);
Sint32 ADXSJD_GetOutBps(ADXSJD sjd);
Sint32 ADXSJD_GetBlkSmpl(ADXSJD sjd);
Sint32 ADXSJD_GetBlkLen(ADXSJD sjd);
Sint32 ADXSJD_GetTotalNumSmpl(ADXSJD sjd);
Sint32 ADXSJD_GetCof(ADXSJD sjd);
Sint32 ADXSJD_GetNumLoop(ADXSJD sjd);
Sint32 ADXSJD_GetLpInsNsmpl(ADXSJD sjd);
Sint32 ADXSJD_GetLpStartPos(ADXSJD sjd);
Sint32 ADXSJD_GetLpStartOfst(ADXSJD sjd);
Sint32 ADXSJD_GetLpEndPos(ADXSJD sjd);
Sint32 ADXSJD_GetLpEndOfst(ADXSJD sjd);
Sint32 ADXSJD_GetAinfLen(ADXSJD sjd);
Sint16 ADXSJD_GetDefOutVol(ADXSJD sjd);
Sint16 ADXSJD_GetDefPan(ADXSJD sjd, Sint32 ch);
Uint8 *ADXSJD_GetDataId(ADXSJD sjd);
Sint32 ADXSJD_GetHdrLen(ADXSJD sjd);
Sint32 ADXSJD_GetFmtBps(ADXSJD sjd);
void *ADXSJD_GetSpsdInfo(ADXSJD sjd);
void ADXSJD_TakeSnapshot(ADXSJD sjd);
void ADXSJD_RestoreSnapshot(ADXSJD sjd);
/* ADXSJD_ExecHndl's step that starts the decode */
void adxsjd_decexec_start(ADXSJD sjd);

/* the encoder's filters. IIRFLT predicts a sample from the last two; PFLT keeps what the prediction misses over a
   block (the residual), its peak and the gain that brings it to full scale. */
typedef struct {
    Sint8 used;
    Sint8 rsv[3];
    Sint16 k0; /* the coefficients, 4.12 */
    Sint16 k1;
    Sint16 d0; /* the last two samples */
    Sint16 d1;
} IIRFLT_OBJ, *IIRFLT;

#define IIRFLT_MAX_OBJ 16

#define PFLT_MAX_NSMPL 32

typedef struct {
    Sint8 used;
    Sint8 rsv[3];
    Sint16 k0;
    Sint16 k1;
    Sint16 d0;
    Sint16 d1;
    Sint32 rsv2[2];
    Sint32 nsmpl;                  /* a block's samples */
    Sint16 rsig[PFLT_MAX_NSMPL];   /* the residual */
    Sint8 rsig_q[PFLT_MAX_NSMPL];  /* and its 4-bit codes */
    Sint32 peak;                   /* the residual's largest size */
    Sint16 scale;                  /* the block's scale: a code's step */
    Float64 gain;                  /* 32767 / peak */
    IIRFLT iir;                    /* the decoder's predictor, run on the codes */
} PFLT_OBJ, *PFLT;

#define PFLT_MAX_OBJ 16

/* the encoder: samples from one SJ a channel, ADX data out to another */
typedef struct _adxsje_obj {
    Sint8 used;
    Sint8 stat;
    Sint8 maxnch;
    Sint8 eos; /* ADXSJE_Stop: the samples have ended */
    SJ sji[ADXT_MAX_NCH];
    SJ sjo;
    SJCK rsv[3];
    Sint32 encnsmpl; /* only ever cleared */
    Sint32 encdtlen;
    Sint32 encpos;
    Sint32 maxencsmpl; /* only ever set */
    Sint32 rsv2;       /* only ever cleared */
    Sint32 endpos;     /* the samples encoded */
    Sint32 rsv3;       /* only ever set */
    Sint32 blksmpl;
    Sint32 hdinfolen; /* the header's length */
    Sint32 fmt;       /* the header's fields */
    Sint32 blklen;
    Sint32 outbps;
    Sint32 nch;
    Sint32 sfreq;
    Sint32 totalnsmpl;
    Sint32 cof;
    Sint32 lpinsnsmpl;
    Sint32 nloop;
    Sint32 lpspos;
    Sint32 lpsofst;
    Sint32 lpepos;
    Sint32 lpeofst;
    PFLT pflt[ADXT_MAX_NCH];
    Sint16 dly0[ADXT_MAX_NCH]; /* each channel's last two samples, as the decoder will have them */
    Sint16 dly1[ADXT_MAX_NCH];
    Sint16 sbuf[ADXT_MAX_NCH][PFLT_MAX_NSMPL]; /* a block's samples */
    Sint16 res[ADXT_MAX_NCH][PFLT_MAX_NSMPL];  /* their residual */
    Sint16 sres[ADXT_MAX_NCH][PFLT_MAX_NSMPL]; /* at full scale */
    Sint16 qres[ADXT_MAX_NCH][PFLT_MAX_NSMPL]; /* and as the codes give it back */
    Sint16 scale[ADXT_MAX_NCH];
    Float64 gain[ADXT_MAX_NCH];
    Uint8 adpcm[ADXT_MAX_NCH][16]; /* the block's codes */
    Sint16 idly0[ADXT_MAX_NCH];    /* the history the header starts with */
    Sint16 idly1[ADXT_MAX_NCH];
    Sint16 k0; /* the key */
    Sint16 km;
    Sint16 ka;
    Sint8 ainf; /* the header has an AINF chunk */
    Char8 dataid[16];
    Sint16 defoutvol;
    Sint16 defpan[ADXT_MAX_NCH];
} ADXSJE_OBJ, *ADXSJE;

#define ADXSJE_MAX_OBJ 8

/* the filters' objects, defined after their code in lib/SKG_NopFunc_2.c */
extern IIRFLT_OBJ adxsje_iirflt_obj[IIRFLT_MAX_OBJ];
extern PFLT_OBJ adxsje_prdflt_obj[PFLT_MAX_OBJ];

Sint32 ADXSJE_GetVersion(void);
Char8 *ADXSJE_GetVerStr(void);
Sint32 adxsje_nsmpl_to_ofst(Sint32 nch, Sint32 hdrlen, Sint32 nsmpl);
void ADXSJE_CalcLpInfo(Sint32 nch, Sint32 lpspos, Sint32 lpepos, Sint32 *hdrlen, Sint32 *lpinsnsmpl, Sint32 *lpsofst,
                       Sint32 *lpeofst);
Sint32 ADXSJE_GetInfo(Uint8 *buf, Sint32 bsize, Sint32 *nbits, Sint32 *nch, Sint32 *sfreq, Sint32 *nsmpl);
Sint32 adxsje_write68(void *buf, Sint32 size, Sint32 n, SJ sj);
void iirflt_init(void);
IIRFLT iirflt_create(void);
void iirflt_destroy(IIRFLT flt);
void iirflt_set_coef(IIRFLT flt, Sint16 k0, Sint16 k1);
void iirflt_set_delay(IIRFLT flt, Sint16 d0, Sint16 d1);
void iirflt_get_delay(IIRFLT flt, Sint16 *d0, Sint16 *d1);
Sint16 iirflt_put_sig(IIRFLT flt, Sint16 sig);
PFLT pflt_create(Sint32 nsmpl);
void pflt_destroy(PFLT flt);
void pflt_set_coef(PFLT flt, Sint16 k0, Sint16 k1);
void pflt_calc_coef(PFLT flt, Sint32 cof, Sint32 sfreq);
void pflt_set_delay(PFLT flt, Sint16 d0, Sint16 d1);
void pflt_put_sig(PFLT flt, Sint32 i, Sint16 sig);
void pflt_calc_gain(PFLT flt);
Sint16 pflt_get_rsig(PFLT flt, Sint32 i);
Sint8 pflt_get_rsig_q(PFLT flt, Sint32 i);
void pflt_set_rsig_q(PFLT flt, Sint32 i, Sint8 q);
Sint32 adxsje_get_pcm_data(ADXSJE sje, Sint32 pos, Sint32 nsmpl, Sint16 **pcm);
Sint32 adxsje_calc_rsig(ADXSJE sje, Sint32 ch);
void adxsje_set_rsig(ADXSJE sje, Sint32 ch);
Sint32 adxsje_encode_blk(ADXSJE sje);
Sint32 adxsje_output_sdata(ADXSJE sje);
Sint32 adxsje_encode_data(ADXSJE sje);
Sint32 adxsje_write_end_code(ADXSJE sje);
Sint32 adxsje_output_header(ADXSJE sje, SJ sjo);
void ADXSJE_Init(void);
void ADXSJE_Finish(void);
ADXSJE ADXSJE_Create(Sint32 nch, SJ *sji, SJ sjo);
void ADXSJE_Destroy(ADXSJE sje);
Sint32 ADXSJE_GetStat(ADXSJE sje);
void ADXSJE_Start(ADXSJE sje);
void ADXSJE_Stop(ADXSJE sje);
void ADXSJE_SetSfreq(ADXSJE sje, Sint32 sfreq);
void ADXSJE_SetHdInfoSize(ADXSJE sje, Sint32 size);
void ADXSJE_SetNumChan(ADXSJE sje, Sint32 nch);
void ADXSJE_SetOutBps(ADXSJE sje, Sint32 bps);
void ADXSJE_SetBlkSmpl(ADXSJE sje, Sint32 nsmpl);
void ADXSJE_SetBlkLen(ADXSJE sje, Sint32 len);
void ADXSJE_SetTotalNumSmpl(ADXSJE sje, Sint32 nsmpl);
void ADXSJE_SetCof(ADXSJE sje, Sint32 cof);
void ADXSJE_SetNumLoop(ADXSJE sje, Sint32 nloop);
void ADXSJE_SetLpInsNsmpl(ADXSJE sje, Sint32 nsmpl);
void ADXSJE_SetLpStartPos(ADXSJE sje, Sint32 pos);
void ADXSJE_SetLpStartOfst(ADXSJE sje, Sint32 ofst);
void ADXSJE_SetLpEndPos(ADXSJE sje, Sint32 pos);
void ADXSJE_SetLpEndOfst(ADXSJE sje, Sint32 ofst);
void ADXSJE_SetAinfOutputVol(ADXSJE sje, Sint32 vol);
void ADXSJE_SetAinfOutputPan(ADXSJE sje, Sint32 ch, Sint32 pan);
void ADXSJE_SetAinfDataId(ADXSJE sje, Char8 *dataid);
void ADXSJE_ClearAinf(ADXSJE sje);
void ADXSJE_SetConfigSfa(ADXSJE sje, Sint32 nch, Sint32 sfreq, Sint32 nsmpl);
void ADXSJE_SetExtString(ADXSJE sje, Char8 *str);
Sint32 ADXSJE_GetEncDtLen(ADXSJE sje);
Sint32 ADXSJE_GetEncNumSmpl(ADXSJE sje);
void ADXSJE_SetEncPos(ADXSJE sje, Sint32 pos);
Sint32 ADXSJE_GetEncPos(ADXSJE sje);
void ADXSJE_SetInSj(ADXSJE sje, Sint32 ch, SJ sji);
void ADXSJE_SetOutSj(ADXSJE sje, SJ sjo);
void adxsje_encode_prep(ADXSJE sje);
void adxsje_encode_exec(ADXSJE sje);
void ADXSJE_ExecHndl(ADXSJE sje);
void ADXSJE_ExecServer(void);

/* The amplitude meter: it takes each channel's samples from an SJ a frame at a time and puts the frame's peak out
   on another, in a record of its own. */
enum {
    ADXAMP_STAT_STOP = 0,
    ADXAMP_STAT_EXEC = 2,
};

typedef struct _adxamp_obj {
    Sint8 used;
    Sint8 stat;
    Sint8 maxnch; /* the channels it was made for */
    Sint8 rsv;
    SJ sji[ADXT_MAX_NCH];
    SJ sjo[ADXT_MAX_NCH];
    Sint32 nextr[ADXT_MAX_NCH]; /* samples measured, a channel */
    Sint32 nch;                 /* the channels measured */
    Sint32 sfreq;
    Float32 frmlen; /* a frame's length, in seconds */
    Float32 frmprd;
    Sint32 nfrm; /* frames measured */
} ADXAMP_OBJ;

/* a frame's record */
typedef struct {
    Sint32 peak;
    Sint32 pos; /* the frame's first sample */
    Sint32 sfreq;
    Sint32 nsmpl;
} ADXAMP_FRM;

void ADXAMP_Init(void);
void ADXAMP_Finish(void);
ADXAMP ADXAMP_Create(Sint32 nch, SJ *sji, SJ *sjo);
void ADXAMP_Destroy(ADXAMP amp);
Sint32 ADXAMP_GetStat(ADXAMP amp);
void ADXAMP_Start(ADXAMP amp);
void ADXAMP_Stop(ADXAMP amp);
void adxamp_extract(ADXAMP amp);
void ADXAMP_ExecHndl(ADXAMP amp);
void ADXAMP_ExecServer(void);
Sint32 ADXAMP_GetExtractNumSmpl(ADXAMP amp);
void ADXAMP_SetSfreq(ADXAMP amp, Sint32 sfreq);
Sint32 ADXAMP_GetSfreq(ADXAMP amp);
void ADXAMP_SetFrmLen(ADXAMP amp, Float32 frmlen);
Float32 ADXAMP_GetFrmLen(ADXAMP amp);
void ADXAMP_SetFrmPrd(ADXAMP amp, Float32 frmprd);
Float32 ADXAMP_GetFrmPrd(ADXAMP amp);

/* ADX's numbers are big-endian */
#define ADX_SWAP16(v) (((v) & 0xFF00) >> 8 | ((v) << 8 & 0xFF00))
#define ADX_GET_BE16(p) ((Uint16)ADX_SWAP16(*(Uint16 *)(p)))

#define ADX_HEADER_ID 0x8000 /* the first two bytes of a header */
#define ADX_FOOTER_ID 0x8001 /* the first two bytes of a footer */

/* a block: a channel's 32 samples in 18 bytes, the scale and then the codes */
#define ADX_BLKSMPL 32
#define ADX_BLKLEN 18
/* an AHX frame: a channel's 96 samples in 192 bytes */
#define AHX_BLKSMPL 96
#define AHX_BLKLEN 192

#define ADXT_ERRNUM_LEN 16 /* the partition and file numbers in an error message, as text */

Sint32 ADX_DecodeInfo(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                      Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl);
Sint32 ADX_DecodeInfoExVer(Uint8 *buf, Sint32 bsize, Uint8 *ver, Uint8 *flag);
Sint32 ADX_DecodeInfoExADPCM2(Uint8 *buf, Sint32 bsize, Sint16 *cof);
Sint32 ADX_DecodeInfoExIdly(Uint8 *buf, Sint32 bsize, Sint16 *dly1, Sint16 *dly2);
Sint32 ADX_DecodeInfoExLoop(Uint8 *buf, Sint32 bsize, Sint32 *insnsmpl, Sint16 *nloop, Sint16 *lptype, Sint32 *lpspos,
                            Sint32 *lpsofst, Sint32 *lpepos, Sint32 *lpeofst);
Sint32 ADX_DecodeInfoAinf(Uint8 *buf, Sint32 bsize, Sint32 *ainflen, Uint8 *dataid, Sint16 *defoutvol, Sint16 *defpan);
void ADX_SetDecodeSteAsMonoSw(Sint32 sw);
Sint32 ADX_ScanInfoCode(Uint8 *buf, Sint32 bsize, Sint16 *len);
Sint32 ADX_DecodeFooter(Uint8 *buf, Sint32 bsize, Sint16 *len);
Sint32 ADX_IsAdxFmt(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen);
Sint32 ADX_CalcHdrInfoLen(Sint32 lpsw, Sint32 ainflen, Sint32 ofst, Uint32 align);
/* SPSD's and WAV's headers, read as ADX_DecodeInfo reads ADX's; the sample type goes in pcmtype */
Sint32 ADX_DecodeInfoSpsd(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                          Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl, Sint16 *pcmtype);
Sint32 ADX_DecodeInfoWav(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                         Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl, Sint16 *pcmtype);
/* AIFF's and AU's: their readers give where the samples start, or NULL */
Uint8 *AIFF_GetInfo(Uint8 *buf, Sint32 *sfreq, Sint32 *nch, Sint32 *nbits, Sint32 *nsmpl);
Sint32 ADX_DecodeInfoAiff(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                          Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl);
Uint8 *AU_GetInfo(Uint8 *buf, Sint32 bsize, Sint32 *sfreq, Sint32 *nch, Sint32 *nbits, Sint32 *nsmpl, Sint32 *pcmtype);
Sint32 ADX_DecodeInfoAu(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                        Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl, Sint32 *pcmtype);

void ADXERR_Init(void);
void ADXERR_Finish(void);
void ADXERR_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);
void ADXERR_CallErrFunc1(Char8 *msg);
void ADXERR_CallErrFunc2(Char8 *msg1, Char8 *msg2);
void ADXERR_ItoA(Sint32 num, Char8 *str, Sint32 len);
void ADXERR_ItoA2(Sint32 num1, Sint32 num2, Char8 *str, Sint32 len);

void ADXCRS_Init(void);
void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);

#endif
