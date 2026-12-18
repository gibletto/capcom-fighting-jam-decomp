/* CRI SFD: Sofdec's decoder of interleaved movie streams. Each handle moves the stream through its transfers
   (input, system decoder, video and audio decoders and outputs), linked by its buffers. */
#ifndef CRI_SFD_H
#define CRI_SFD_H

#include "cri_xpt.h"
#include "cri_sj.h"
#include "cri_mps.h"
#include "cri_mpv.h"
#include "cri_adxt.h"
#include "libmpeg.h"
#include "vibuf.h"

typedef struct _sfd_obj *SFD;

/* what SFLIB_LockCs saves, for SFLIB_UnlockCs */
typedef Sint32 SFLIB_CS;

/* a transfer's routines, called through its table by number */
typedef Sint32 (*SFTRN_FN)();
#define SFTRN_FN_NUM 14

/* the transfers' tables a library is set up with, input first; unused ones are NULL */
#define SFTRN_ENTRY_NUM 15
typedef struct {
    const SFTRN_FN *trif[SFTRN_ENTRY_NUM];
} SFTRN_ENTRY;

/* what SFD_Init is given */
typedef struct {
    const SFTRN_ENTRY *trentry;
    Sint32 vhz; /* the vsync rate, in thousandths of a hertz */
} SFD_INIPRM;

/* what SFD_AnalyCreInf reads from a stream's start, to create a handle for it by */
typedef struct {
    Sint8 sfd;      /* SFD can read it */
    Sint8 playable; /* it has a video or audio SFD can decode */
    const SFTRN_FN *trsd; /* the decoders' transfers, NULL where there is none */
    const SFTRN_FN *trvd;
    const SFTRN_FN *trad;
    Sint32 packsiz; /* -1 if the packs' sizes differ */
    Sint32 width;
    Sint32 height;
    Sint32 brate;   /* bytes a second */
    Sint32 picrate; /* pictures in 1000 seconds */
    Sint32 vbvsiz;  /* the video's VBV buffer, in bytes */
    Sint8 nch;
    Sint32 sfreq;
    Sint32 unused[4];
} SFD_CREINF;

typedef void (*SFD_ERRFN)(void *obj, Sint32 ecode);

/* the first error, and who to tell of each */
typedef struct {
    SFD_ERRFN func;
    void *obj;
    Sint32 code;
    Sint32 nerr;  /* the video decoder's decoding errors, */
    Sint32 nrcvr; /* and the ones it went on after */
} SFD_ERRINF;

/* the library's timing */
typedef struct {
    volatile Sint32 vbcnt; /* the vsyncs so far */
    volatile Sint32 unused;
    Sint32 vhz;
} SFTIM_LIBWORK;

/* a time code: the picture rate's index in SFTIM_prate, whether it drops frames, and hours to fields */
typedef struct {
    Sint32 prate;
    Sint32 drop;
    Sint32 hour;
    Sint32 min;
    Sint32 sec;
    Sint32 frm;
    Sint32 pic; /* pictures past the frame */
    Sint32 fld;
} SFTIM_TCODE;

/* a time and its unit: time / tunit seconds, and the time code it was found from */
typedef struct {
    Sint32 set;
    SFTIM_TCODE tcode;
    Sint32 time;
    Sint32 tunit;
} SFTIM_TTU;

/* a time mode's function, which gives the time now */
typedef Sint32 (*SFTIM_TIMEFN)(SFD sfd, Sint32 *time, Sint32 *tunit);
/* whether the picture of type ptype, due at time, is skipped */
typedef Sint32 (*SFTIM_ISSKIPFN)(SFD sfd, Sint32 ptype, Sint32 time, Sint32 tunit);

/* the time modes, SFD_COND_TMODE */
#define SFTIM_TMODE_NONE 0
#define SFTIM_TMODE_VSYNC 1
#define SFTIM_TMODE_AUDIO 2
#define SFTIM_TMODE_UFRM 3 /* the user's frames */
#define SFTIM_TMODE_USR 4 /* SFD_SetUsrTimeFn's */
#define SFTIM_TMODE_EXTCLOCK 5 /* SFD_SetExtClockFn's */
#define SFTIM_TMODE_NUM 6

#define SFTIM_TIME_NONE -5 /* no time yet */

#define SFTIM_CON_NUM 32

/* a handle's timer */
typedef struct {
    SFTIM_TIMEFN timefn[SFTIM_TMODE_NUM]; /* NULL for none */
    SFTIM_ISSKIPFN isskipfn; /* SFD_SetUsrIsSkipFn's, in place of the late pictures' check */
    SFTIM_TCODE tcode;
    SFTIM_TTU ttu[6];
    Sint32 stime; /* SFTIM_SetStartTime's: added to the times given out in its unit */
    Sint32 stunit;
    Sint32 vpts; /* reset with apts, and kept in the seek's header */
    Sint32 apts; /* the audio's start, in 22500ths of a second; negative while unknown */
    Sint32 frmcnt; /* SFMPVP_GetFrameCount's for the file's first picture, in concatenated play */
    Sint32 con_tot; /* the total time of the files played so far, in concatenated play */
    Sint32 con_cnt; /* how many there were */
    Sint32 con_time[SFTIM_CON_NUM]; /* the total at the end of each, in a ring */
    Sint32 que_tunit; /* the unit of the totals queued below */
    Sint32 unused3;
    Sint32 que_widx;
    Sint32 que_ridx;
    Sint32 que[SFTIM_CON_NUM]; /* audio sample totals, in a ring */
    Sint32 vterm_time; /* the video's end */
    Sint32 vterm_tunit;
    Sint32 dec_time; /* the latest decoded frame's time */
    Sint32 dec_tunit;
    Sint32 last_time; /* the time at the last update */
    Sint32 last_tunit;
    Sint32 itime; /* the last picture's time, and the intervals between pictures */
    Sint32 itime_ave;
    Sint32 itime_max;
    Sint32 itime_min;
    Sint32 nusrfrm; /* SFD_OutUsrFrmSync's count */
    volatile Sint32 vbtime; /* the vsync time: speed a vsync while the time moves */
    Sint32 speed; /* in thousandths */
    Sint32 ndisp; /* SFD_OutDispSync's count, and its last time */
    Sint32 disp_time;
    Sint32 disp_tunit;
    Sint32 grcnt; /* the frames due early since the last that waited */
    Float32 grnow;
    Sint32 grexec;
    Float32 grtime;
    volatile Sint32 vbinst; /* the vsync time since the play started; -1 before */
    Sint32 vtime_base; /* the vsync or external time at the last change of the time */
    SFTIM_TIMEFN extclkfn; /* SFD_SetExtClockFn's */
    volatile Sint32 ext_last; /* its last time */
    volatile Sint32 ext_time; /* the time it has moved while the time moves */
    volatile Sint32 ext_tunit;
} SFTIM_OBJ;

/* a sum of times, with the shortest and the longest */
typedef struct {
    Sint64 sum;
    Sint64 min;
    Sint64 max;
    Sint32 count;
} SFTMR_TSUM;

/* the processing time sums: SFD_GetTmrInf adds the second to fourth into the first */
#define SFD_TMR_NUM 6
#define SFD_TMR_EXEC 5 /* a handle's server routine */

typedef struct {
    SFTMR_TSUM tsum[SFD_TMR_NUM];
} SFD_TMRINF;

/* a 64-bit time and its unit: time / tunit seconds */
typedef struct {
    Sint64 time;
    Sint64 tunit;
} SFTST_TIME;

#define SFTST_HIST_NUM 60

/* the audio-synced timer: it follows the master time (the audio's), kept against the help time (the CPU timer's) by
   a moving average of their difference */
typedef struct {
    Sint32 tstflg; /* 0: the master time goes out as it is */
    Sint32 pastat; /* 1 while paused */
    Sint32 adjmode; /* 1 once the times are adjusted */
    Sint32 adjflg;
    Sint32 movave_range; /* the differences averaged */
    Sint32 hist_idx; /* the next of hist */
    Sint32 hist[SFTST_HIST_NUM]; /* the latest differences, in a ring */
    SFTST_TIME mt; /* the master, help and out times of the last SFTST_Calc */
    SFTST_TIME ht;
    SFTST_TIME ot;
    SFTST_TIME tolerance; /* the average difference allowed */
    SFTST_TIME excess; /* the difference that resets the history */
    SFTST_TIME adjstart; /* the out time's lead at the first adjustment */
    SFTST_TIME adjpoff; /* the lead at later ones */
    Sint64 base_ht; /* the help time the out time is measured from; -1 before the first */
    Sint64 base_ot;
    Sint64 mt_max; /* the latest master time */
    Sint32 adj_limit; /* the debug counts: adjustments by the out time catching up, */
    Sint32 adj_front; /* steps forward and back, */
    Sint32 adj_rear;
    Sint32 resethist; /* resets of the history, */
    Sint32 excesserr; /* differences over excess */
    Sint32 movave_1st; /* the average at the last update and after the last step */
    Sint32 movave_2nd;
    Sint32 diff_l_max; /* the master time's lead on the out time, before and after the adjustment */
    Sint32 diff_l_min;
    Sint32 diff_a_max;
    Sint32 diff_a_min;
} SFTST_OBJ;

/* the movie's and the play's information, for SFD_GetMvInf and SFD_GetPlyInf */
typedef struct {
    Sint32 width; /* the first picture's attributes */
    Sint32 height;
    Sint32 mb_width;
    Sint32 mb_height;
    Sint32 brate; /* the sequence header's bit rate, in 400 bits a second; 0 until the first picture */
    Sint32 prate; /* the picture rate's index in SFTIM_prate; 0 while unknown */
    Sint32 mux_rate; /* the pack headers', in 50 bytes a second */
    Sint32 fixed_flag; /* the video's system header's */
    Sint32 vbvbsize; /* the sequence header's VBV buffer size */
    Sint32 naud; /* the elementary streams of each kind, from the header */
    Sint32 nvid;
    Sint32 nprv;
    Sint32 unused3[4];
} SFD_MVINF;

typedef struct {
    Sint32 nvfrm; /* the video frames decoded */
    Sint32 nskip; /* and skipped */
    Sint32 dct_cnt1; /* MPV_GetDctCnt's after the last one decoded */
    Sint32 dct_cnt2;
    Sint32 nemptyb; /* the empty B pictures among them */
    Sint32 getfrm; /* a frame is out through SFD_GetFrm */
    Sint32 bpa; /* paused for the buffers */
    Sint32 nbpa; /* how many times */
    Sint32 vempty; /* the video decoder has run out of input */
    Sint32 nofrm; /* and of free frames */
    Sint32 nlock; /* the frames locked through SFD_LockFrm */
    Sint32 unused3[5];
} SFD_PLYINF;

#define SFD_HDR_SIZE 0x800

/* the figures of the whole stream in its header, and of its first audio and video streams; -1 for each it lacks */
typedef struct {
    Sint32 nelem; /* the elementary streams */
    Sint32 naud;
    Sint32 nvid;
    Sint32 nprv;
    Sint32 maxlen_aud; /* the longest play of each */
    Sint32 maxlen_vid;
    Sint32 maxfrm;
} SFHDS_SYS;

typedef struct {
    Sint32 codec;
    Sint32 layer;
    Sint32 nch;
    Sint32 sfreq;
} SFHDS_AUD;

typedef struct {
    Sint32 codec;
    Sint32 brate;
    Sint32 width;
    Sint32 height;
    Sint32 picrate;
    Sint32 ftr_flg; /* the header has the figures below */
    Sint32 coltype;
    Sint32 pictype;
    Sint32 fixflg;
    Sint32 shcfixflg;
    Sint32 expand;
    Sint32 gopn;
    Sint32 gopm;
} SFHDS_VID;

/* a stream's Sofdec header, and what SFHDS read from it */
typedef struct {
    Sint32 flg; /* it has been read */
    Sint32 ver; /* the muxer's version */
    Sint32 rev;
    Sint32 brate; /* negative from muxers before 1.10 */
    Sint32 hdrsiz;
    Sint32 packtype;
    Sint32 pketsizlen;
    Sint32 packsiz;
    SFHDS_SYS sys;
    Sint32 stmid_prv1; /* the stream ids used, or 0 */
    Sint32 stmid_prv2;
    Sint32 stmid_aud;
    Sint32 stmid_vid;
    SFHDS_AUD aud;
    SFHDS_VID vid;
    Sint32 size;
    Uint8 hdr[SFD_HDR_SIZE];
} SFHDS_FHD;

/* the last system headers before the analysis ran, read again on a seek */
#define SFSEE_SYS_SIZE 176
typedef struct {
    Uint8 vsys[SFSEE_SYS_SIZE]; /* with video */
    Uint8 asys[SFSEE_SYS_SIZE]; /* with audio only */
    Sint32 vsys_len;
    Sint32 asys_len;
} SFSEE_RAW;

/* what the system stream's header analysis found */
typedef struct {
    Sint32 flg; /* it has run */
    Sint32 brate; /* the byte rate in the pack headers */
    Sint32 unit; /* the system header's fixed_flag */
    Sint32 nvid; /* the system decoder's figures at the end of the preparation, which a seek puts back */
    Sint32 naud;
    Sint32 vpts;
    Sint32 pts;
    Sint32 vch;
    Sint32 ach;
    SFSEE_RAW raw;
    Sint32 unused[38];
} SFSEE_MPS;

/* the sequence header, put back in front of the video after a seek */
#define SFSEE_SHC_MAX 512
typedef struct {
    Sint8 data[SFSEE_SHC_MAX];
    Sint32 len;
} SFSEE_SHC;

/* what the video decoder's header analysis found */
typedef struct {
    Sint32 flg;
    Sint32 brate;
    Sint32 unit;
    SFTIM_TTU ttu;
    SFSEE_SHC shc;
} SFSEE_VID;

/* what the audio decoder's header analysis found */
typedef struct {
    Sint32 flg;
    Sint32 brate;
    Sint32 unit;
    Sint32 nch; /* the ADX header's, which a seek puts back in */
    Sint32 sfreq;
    Sint32 nsmpl;
    Sint32 unused2[32];
} SFSEE_AUD;

/* a seek information, from SFD_InitSeek and given to a handle by SFD_EntrySeek: the stream's byte rate, from its
   header or from the user's figures, converts between times and positions */
typedef struct {
    Sint32 stat; /* 1 once the header analysis has the byte rate */
    Sint32 brate;
    Sint32 unit;
    SFHDS_FHD fhd; /* a copy of the header */
    SFSEE_MPS mps;
    SFSEE_VID vid;
    SFSEE_AUD aud;
    Sint32 ebrate; /* the byte rate the conversions use; 0 while there is none */
    Sint32 fsize; /* the file's size, found at its end */
    Sint32 time; /* its length in tunit units, found at its end */
    Sint32 tunit;
    Sint32 vid_play; /* whether to play the video after a seek; negative until known */
    Sint32 aud_play;
    void *tbl; /* SFD_SetSeekPosTbl's table of positions */
    Sint32 fsize_usr; /* SFD_SetFileSize's */
    Sint32 time_usr; /* SFD_SetTotTime's */
    Sint32 tunit_usr;
    Sint32 brate_usr; /* SFD_SetByteRate's */
    Sint32 seekpos; /* SFD_SetSeekPos's: where the stream was started from */
} SFSEE_SEEKINF;

/* where to seek to */
typedef struct {
    Sint32 unused;
    Sint32 time; /* SFSEE_POS_NONE when not seeking */
    Sint32 tunit;
} SFSEE_POS;

#define SFSEE_POS_NONE -3

/* a handle's seeking */
typedef struct {
    SFSEE_SEEKINF *seekinf; /* SFD_EntrySeek's */
    SFSEE_POS pos; /* SFD_Seek's */
} SFSEE_OBJ;

/* a handle's buffers, between its transfers */
typedef enum {
    SFBUF_SYS,   /* the system stream */
    SFBUF_VSTM,  /* the video stream */
    SFBUF_ASTM,  /* the audio stream */
    SFBUF_VFRM,  /* decoded video */
    SFBUF_APCM,  /* decoded audio */
    SFBUF_VFRM2, /* video after the second video transfer */
    SFBUF_APCM2, /* audio after the second audio transfer */
    SFBUF_USR,   /* user data */
    SFBUF_NUM    /* also "no buffer" */
} SFBUF_ID;

/* a picture's user data buffer */
typedef struct {
    Sint8 *adr;
    Sint32 len;
} SFMPV_PUD;

/* the frames' formats */
typedef enum {
    SFD_BUFFMT_YCC420 = 1, /* plain 4:2:0 planes */
    SFD_BUFFMT_ARGB8888 = 2,
    SFD_BUFFMT_FRMREF = 3 /* 4:2:0 planes, the I and P pictures' frames the decoder's references */
} SFD_BUFFMT;

/* a video frame's information for the user */
typedef struct {
    Sint32 width; /* its picture's attributes */
    Sint32 height;
    Sint32 mb_width;
    Sint32 mb_height;
    M2V_PCT ptype;
    Sint32 time; /* when to show it */
    Sint32 tunit;
    SFD_BUFFMT buffmt; /* SFD_CREPRM's */
    Sint8 *buf;
    Sint32 nerr; /* its decoding errors, and the ones decoding went on after */
    Sint32 nrcvr;
    Sint32 ncon; /* the files concatenated before its own */
    Sint32 tctime; /* its time from the first picture's, */
    Sint32 tctime_tot; /* and with the concatenated files' before it */
    SFMPV_PUD *pud; /* its user data */
    M2V_PS picture_structure; /* more of its picture's attributes */
    M2V_CF chroma_format;
    Sint32 progressive_frame;
    Sint32 top_field_first;
    Sint32 repeat_first_field;
    M2V_UNUSED unused2[2];
} SFD_FRMINF;

/* the video frames, one for each of the video decoder's */
typedef struct {
    Sint32 set; /* its information is filled in */
    SFD_FRMINF frminf;
} SFD_VFRM;

#define SFD_VFRM_NUM 16

/* the user data output's channels */
typedef void (*SFD_UOFN)(SFD sfd, Sint32 ch);
typedef void (*SFD_SYSUOFN)(void *obj, Sint32 ch);

typedef struct {
    SJ sj;              /* where a channel's user data goes */
    SFD_UOFN fn;        /* told after each copy, by SFD_SetUsrSj */
    SFD_SYSUOFN sysfn;  /* the same, by SFD_SetSystemUsrSj */
    void *sysobj;
} SFUO_CH;

#define SFUO_CH_NUM 3

/* where in a stream buffer each time stamp falls */
typedef struct {
    Sint32 pts; /* negative for none */
    Sint8 *adr;
    Sint32 len;
} SFPTS_ENT;

/* a queue of them, in a ring */
typedef struct {
    SFPTS_ENT *ent;
    Sint32 num;
    Sint32 cnt;
    Sint32 widx;
    Sint32 ridx;
} SFPTS_QUE;

/* the joint a ring buffer goes through, as SFD_SetSupplySj is given it */
typedef enum {
    SFBUF_SUPSJ_RBF, /* an SJRBF: bsize bytes at buf, and xsize more past them */
    SFBUF_SUPSJ_MEM  /* an SJMEM: bsize bytes at buf */
} SFBUF_SUPSJ_TYPE;
typedef struct {
    SFBUF_SUPSJ_TYPE type; /* SFBUF_SUPSJ_RBF, or another joint, whose memory SFBUF doesn't see */
    SJ sj;
    Sint8 *buf;
    Sint32 bsize;
    Sint32 xsize;
    Sint32 unused; /* 0 or less for an SJRBF */
} SFBUF_SUPSJ;

/* the last delimiter the reader found in a ring (SFBUF_RingSetDlm), dropped once its data is read */
typedef struct {
    Sint8 *adr;
    Sint8 *end; /* the end of the data it was searched for in */
} SFBUF_CONTI;

/* a stream's buffer: a ring over its joint */
typedef struct {
    SFBUF_SUPSJ sup;
    SFBUF_CONTI conti;
    Sint32 wtot; /* bytes written, negative once past the count */
    Sint32 rtot; /* bytes read */
    SFPTS_QUE ptsque;
} SFBUF_RING;

/* a ring's free space or data, as SFBUF_RingGetWrite and SFBUF_RingGetRead give it: up to two pieces, the second
   from the ring's top */
typedef struct {
    SJCK ck[2];
    Sint8 *unused1; /* only cleared */
    Sint32 unused2[2];
} SFBUF_RINGCK;

/* decoded audio: a ring of samples for each channel */
typedef struct {
    Sint8 *buf;
    Sint32 bsize;
    Sint32 info;  /* SFBUF_FixAringBuf's, passed on to the reader */
    Sint32 nbit;  /* bits a sample */
    Sint32 nch;
    Sint8 *ch[2]; /* each channel's ring */
    Sint32 len;   /* samples in each */
    Sint32 widx;
    Sint32 ridx;
    Sint32 wtot;  /* samples written */
    Sint32 rtot;  /* and read */
} SFBUF_ARING;

/* its free space or data: up to two pieces, as for a ring */
typedef struct {
    Sint32 info;
    Sint32 nbit;
    Sint32 nch;
    Sint32 len[2];
    Sint8 *adr[2][2]; /* each piece's for each channel */
    Sint32 wtot;
    Sint32 rtot;
} SFBUF_ARINGCK;

/* decoded video: the frames */
typedef struct {
    Sint8 *buf;
    Sint32 bsize;
    Sint32 unused[2]; /* only cleared */
    SFD_VFRM *vfrm;
} SFBUF_VFRMBUF;

/* how a buffer is kept */
#define SFBUF_TYPE_VFRM 1
#define SFBUF_TYPE_ARING 2
#define SFBUF_TYPE_UOCH 3  /* the user data output's channels */
#define SFBUF_TYPE_SUPSJ 4 /* a ring without memory, over the joint SFD_SetSupplySj gives it */
#define SFBUF_TYPE_RING 5  /* a ring over its own SJRBF */

typedef struct {
    Sint32 type;  /* SFBUF_TYPE_ */
    Sint32 setup; /* it has memory or a joint; without, the transfer writing it serves the reader */
    Sint32 prep_flg;
    Sint32 term_flg;
    union {
        SFBUF_RING ring;
        SFBUF_ARING aring;
        SFBUF_VFRMBUF vfrm;
        SFUO_CH uoch[SFUO_CH_NUM];
    } u;
    Sint32 wtrn; /* the transfer that writes it */
    Sint32 rtrn; /* and the one that reads it */
    Sint32 unused[8];
} SFBUF_OBJ;

/* a handle's transfers, which SFD_Create is given a table of routines for each (NULL where there is none) */
#define SFTRN_IN 0  /* the input */
#define SFTRN_SD 1  /* the system decoder, which splits the stream */
#define SFTRN_VD 2  /* the video decoder */
#define SFTRN_AD 3  /* the audio decoder */
#define SFTRN_VD2 4 /* a second video transfer, before the output */
#define SFTRN_AD2 5 /* a second audio transfer, before the output */
#define SFTRN_VO 6  /* the video output */
#define SFTRN_AO 7  /* the audio output */
#define SFTRN_UO 8  /* the user data output */
#define SFTRN_NUM 9

/* a transfer's routines, by number */
#define SFTRN_FN_INIT 0
#define SFTRN_FN_FINISH 1
#define SFTRN_FN_EXECSVR 2
#define SFTRN_FN_CREATE 3
#define SFTRN_FN_DESTROY 4
#define SFTRN_FN_STANDBY 5
#define SFTRN_FN_START 6
#define SFTRN_FN_STOP 7
#define SFTRN_FN_PAUSE 8
#define SFTRN_FN_GETWRITE 9 /* the input's free space, */
#define SFTRN_FN_ADDWRITE 10 /* and what was written to it */
#define SFTRN_FN_GETFRM 11 /* a frame of the buffer it writes, for the reader */
#define SFTRN_FN_RELFRM 12 /* and its release */
#define SFTRN_FN_SEEK 13

/* the buffers a transfer writes: its only one or its video, its audio, its user data */
#define SFTRN_OBUF_V 0
#define SFTRN_OBUF_A 1
#define SFTRN_OBUF_U 2
#define SFTRN_OBUF_NUM 3

/* the address of a transfer's own work, which its create routine sets */
typedef union {
    void *adr;
} SFTRN_WORK;

typedef struct {
    Sint32 prep_flg;
    Sint32 term_flg;
    SFTRN_WORK work;
    const SFTRN_FN *trif;
    SFBUF_ID ibuf;
    SFBUF_ID obuf[SFTRN_OBUF_NUM];
    Sint32 rtot; /* the bytes it has read from its input buffer */
    Sint32 unused3[8];
} SFTRN_OBJ;

/* the video decoder's frame states */
#define SFMPVF_STAT_FREE 0
#define SFMPVF_STAT_DEC 1     /* being decoded into */
#define SFMPVF_STAT_STBY 2    /* waiting to be shown */
#define SFMPVF_STAT_REF 3     /* shown, but a later frame refers to it */
#define SFMPVF_STAT_REFSTBY 4 /* waiting to be shown, and referred to */

#define SFMPVF_FRM_NUM 16

/* SFD_SetPicUsrBuf's: nbuf buffers of size bytes, one for the picture being decoded, one for the next, and one for
   each frame */
typedef struct {
    Sint8 *buf;
    Sint32 nbuf;
    Sint32 size;
    SFMPV_PUD pud[SFMPVF_FRM_NUM + 2];
} SFMPV_PICUSR;

/* a frame of the video decoder */
typedef struct {
    Sint32 stat; /* SFMPVF_STAT_ */
    Sint32 lock; /* SFD_LockFrm's count */
    Sint8 *buf;
    Sint32 time; /* when to show it, in tunit units */
    Sint32 tunit;
    Sint32 nerr; /* its decoding errors, and the ones decoding went on after */
    Sint32 nrcvr;
    Sint32 ncon; /* the files concatenated before its own */
    Sint32 tctime; /* its time from the first picture's, */
    Sint32 tctime_tot; /* and with the concatenated files' before it */
    SFMPV_PUD *pud;
    MPV_PICATR picatr;
} SFMPVF_FRM;

/* SFD_SetMpvPara's: the video decoder's frame memory */
typedef struct {
    Sint32 width; /* the frames' size */
    Sint32 height;
    Sint32 max_width; /* the largest pictures the streams have */
    Sint32 max_height;
    Sint8 *rfb; /* the reference frames' memory, 64-byte aligned, or NULL for SFD_SetMpvParaTbl's */
    Sint32 rfb_width;
    Sint32 rfb_height;
    Sint32 nfrm;
    Sint8 *frm; /* the frames' memory, 64-byte aligned, or NULL for SFD_SetMpvParaTbl's */
} SFD_MPVPARA;

/* the planes of a 4:2:0 frame, each row 64-byte aligned */
typedef struct {
    Sint8 *cb;
    Sint8 *cr;
    Sint8 *y;
    Sint16 cwidth;
    Sint16 ywidth;
} SFD_YCCPLANE;

/* SFMPVP_DecodeFrmSj's: the frame a picture is decoded into, and its references */
typedef struct {
    SFD_YCCPLANE fwd; /* the forward reference */
    SFD_YCCPLANE bwd; /* and the backward one */
    Sint8 *buf;
    MPV_PICATR *picatr; /* the picture's attributes */
    Sint32 nerr; /* the decoding errors met, and the ones decoding went on after */
    Sint32 nrcvr;
} SFMPV_DECFRM;

/* the times of the pictures without a time stamp, from the last picture with one */
typedef struct {
    Sint32 tref;   /* its temporal reference */
    Sint32 nfrm;   /* the pictures of the groups of pictures since it, before the current one */
    Sint32 maxref; /* the current group's largest temporal reference past it */
    SFPTS_ENT ent; /* its time stamp */
} SFMPV_CPTS;

/* the pictures that lack their references, after a picture they need was skipped or a group's link is broken */
#define SFMPV_DEFECT_PB 2 /* P and B pictures, until the next I picture is decoded */
#define SFMPV_DEFECT_B 3 /* B pictures, until the next picture is */
#define SFMPV_DEFECT_NONE 5

/* the video decoder's work for SCE's libmpeg, when that decodes the pictures */
typedef struct {
    Sint32 used;
    Sint32 npsc_last; /* the picture start codes in the data put last but one, */
    Sint32 npsc_new; /* in the data put last, */
    Sint32 npsc; /* and before those, less the pictures decoded */
    Uint8 tail[3]; /* the last three bytes put */
    Sint32 decoding; /* libmpeg is decoding a picture */
    Sint32 abort; /* it ran out of data in one, and was given sfmpvp_abort_data to end it */
    Sint32 flush; /* SFMPVP_Flush's */
    Sint32 endcode;
    sceMpeg mp;
    ViBuf vibuf;
    sceMpegCbDataError err; /* the last error libmpeg called back with */
} SFMPVP_OBJ;

/* the video decoder's work */
typedef struct {
    MPV mpv;
    SFD_MPVPARA para;
    Sint8 *rfb[2];
    Sint8 *frmbuf[SFMPVF_FRM_NUM];
    SFMPVF_FRM *getfrm; /* the frame last given to the reader */
    Uint32 defect; /* the pictures that lack their references, SFMPV_DEFECT_ */
    Sint32 hdmask; /* the start codes whose headers are decoded: the sequence's until the first, then the picture's */
    Sint32 termdec; /* decoding has ended */
    Sint32 gopstat;
    Sint32 nlate; /* the pictures skipped as late since one was decoded */
    Sint32 ncon; /* the files concatenated so far */
    MPV_PICATR picatr;
    Sint32 gop_count; /* the last picture's */
    Sint32 newgop;    /* the picture begins a new group of pictures */
    Sint32 vbvsiz; /* input bytes that end the preparation of a stream with a fixed bit rate */
    SFMPV_CPTS cpts;
    Sint32 fwd; /* the reference planes of rfbplane the next P or B picture predicts from, */
    Sint32 bwd; /* and the next B picture's other one */
    SFD_YCCPLANE rfbplane[2]; /* SFD_SetMpvPara's reference frames */
    SFMPVF_FRM *reffrm[2]; /* with SFD_BUFFMT_FRMREF, the frames of the last two I or P pictures, the references */
    SFMPVF_FRM *fldfrm; /* the frame whose first field is decoded, until its second is */
    Sint32 nfrm;
    SFMPVF_FRM frm[SFMPVF_FRM_NUM];
    SFMPV_PICUSR picusr;
    SFMPVP_OBJ mpvp;
} SFMPV_OBJ;

/* the automatic audio output's controls, which the audio decoder's transfer fills in */
typedef struct {
    struct _ps2rna_obj *rna; /* the audio decoder's sound output */
    void (*setoutpan)(SFD sfd, Sint32 ch, Sint32 pan);
    Sint32 (*getoutpan)(SFD sfd, Sint32 ch);
    void (*setoutvol)(SFD sfd, Sint32 vol);
    Sint32 (*getoutvol)(SFD sfd);
    void (*setspeed)(SFD sfd, Sint32 speed); /* may be NULL */
    Sint32 unused2;
} SFAOAP_OBJ;

typedef struct {
    Sint32 unused;
    SFUO_CH ch[SFUO_CH_NUM];
} SFUO_OBJ;

/* SFD_SetElementOutSj's: where the packets of the stream ids from SFMPS_ELEM_ID on go, and who to tell */
#define SFMPS_ELEM_ID 0xBC
#define SFMPS_ELEM_NUM 68
typedef void (*SFMPS_ELEMFN)(void *obj, Sint32 id);

/* the system decoder's work */
typedef struct {
    MPS mps;
    Sint32 nvid; /* the elementary streams the system headers allow */
    Sint32 naud;
    Sint32 pts; /* the first audio time stamp, which the audio's are made relative to */
    Sint32 apts; /* and the first since the start, for SFTIM's apts */
    Sint32 concat; /* the end codes skipped in concatenated play */
    Sint32 vch_last; /* the channel of the last video packet, */
    Sint32 ach_last; /* and audio packet */
    Sint32 vch_first; /* the channel of the first video packet, */
    Sint32 ach_first; /* and audio packet */
    Sint32 vch; /* the channel played, -1 until the first packet */
    Sint32 ach;
    Sint32 endcode; /* the last delimiter was an end code */
    SJ elemsj[SFMPS_ELEM_NUM];
    SFMPS_ELEMFN elemfn;
    void *elemobj;
} SFMPS_OBJ;

/* SFD_SetAdxtPara's: the memory of the ADX decoder's handle and of its input ring */
typedef struct {
    Sint32 bsize; /* the ring's */
    Sint32 xsize;
    Sint8 *buf;
    Sint32 maxnch; /* the handle's */
    Sint32 unused;
    Sint32 wksize;
    Sint8 *work;
} SFD_ADXTPARA;

/* the ADX decoder's copy routine: it takes nbyte of the len bytes at adr */
typedef void (*SFADXT_COPYFN)(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte);

/* the ADX decoder's work */
typedef struct {
    ADXT adxt;
    SJ sj; /* the ring the audio is copied to, which adxt plays from */
    SFD_ADXTPARA para;
    Sint32 time; /* the latest time given out, which never goes back */
    Sint32 tunit;
    Sint32 stby; /* paused from the create until SFADXT_Start */
    Sint32 discard; /* samples left to drop by the frame steps */
    Sint32 seek; /* the seek's header has been put in */
    Sint32 adjsmpl; /* samples dropped from the audio's start, less the silence put before it */
    SFADXT_COPYFN copyfn; /* sfadxt_ExcludeSilence, sfadxt_ExcludeHdr, sfadxt_AdjustSync, then sfadxt_CopyData */
    Sint32 concat; /* never counted, unlike the system decoder's */
    Sint32 svrfreq; /* the last ADXT_SetSvrFreq's; -1 before */
    Sint32 total; /* the bytes copied to sj */
    Sint32 unused[24];
} SFADXT_OBJ;

/* what SFD_Create is given */
typedef struct {
    Sint32 *trsetup; /* the addresses of SFTRN_NUM routine tables, like SFD_tr_in_mem, or 0 */
    Sint8 *buf;     /* the buffers' memory, one after another */
    Sint32 bsize[SFBUF_NUM];
    Sint32 rdunit;  /* the system stream's ring holds a whole number of these, the rest of its memory past it */
    Sint32 nfrm;    /* the video decoder's frames */
    Sint32 max_width; /* the largest pictures */
    Sint32 max_height;
    SFD_BUFFMT buffmt; /* the frames' format: SFD_BUFFMT_ARGB8888 for 32-bit pixels, else 4:2:0 planes */
    Sint8 *work;    /* the handle's memory, at least sizeof(SFD_OBJ) + 32 bytes */
    Uint32 wksize;
} SFD_CREPRM;

/* the conditions */
#define SFD_COND_NUM 100
#define SFD_COND_MPV_RECOVER 0 /* MPV_COND_RECOVER's */
#define SFD_COND_DEC_I 2 /* the I pictures are decoded, */
#define SFD_COND_DEC_P 3 /* the P pictures, */
#define SFD_COND_DEC_B 4 /* and the B pictures */
#define SFD_COND_VIDEO 5 /* the stream has video */
#define SFD_COND_AUDIO 6 /* the stream has audio */
#define SFD_COND_EMPTYB_DEC 7 /* empty B pictures are decoded, else skipped */
#define SFD_COND_RESET_SUPPLY 8 /* a reset hands the input's write position and its end to the new handle */
#define SFD_COND_TIMESYNC 14 /* the frames are taken at once and drawn at their time; at 0, taken at their time */
#define SFD_COND_TMODE 15 /* the time mode, SFTIM_TMODE_ */
#define SFD_COND_ETIME 20 /* the time the play ends at, SFD_ETIME_NONE for none */
#define SFD_COND_ETUNIT 21
#define SFD_COND_PREP_SIZE 22 /* input bytes that end the preparation, when fewer than its buffer's */
#define SFD_COND_PREP_NFRM 23 /* decoded frames that end it, when fewer than the decoder's; -1 for all */
#define SFD_COND_ETRG 25 /* which outputs' ends end the play, SFD_ETRG_ */
#define SFD_COND_ADXT_ERRCHK 26 /* the ADX decoder's errors fail the play */
#define SFD_COND_ADXT_SVRFREQ 27 /* ADXT_SetSvrFreq's */
#define SFD_COND_Y16 28 /* the decoder's MPV_COND_Y16 follows the header's color type */
#define SFD_COND_VIDEOCH 29
#define SFD_COND_AUDIOCH 30
#define SFD_COND_DECPICFN 36 /* an SFPLY_PICFN called on each decoded picture, */
#define SFD_COND_SKIPPICFN 37 /* and each skipped one */
#define SFD_COND_NLATE_MAX 38 /* at normal speed, late pictures skipped one after another, at most */
#define SFD_COND_NOSKIP 39 /* no picture is skipped */
#define SFD_COND_LATE_TIME 42 /* a picture is skipped once the time is this close to its own, */
#define SFD_COND_LATE_TUNIT 43 /* in this unit */
#define SFD_COND_GETFRM_LEAD 44 /* vsyncs ahead of its time a frame is taken from the decoder, */
#define SFD_COND_DRAW_LEAD 45 /* and drawn */
#define SFD_COND_GR_TOLERANCE 46 /* how far from its time a frame counts as due, in 10000ths of a second */
#define SFD_COND_HEADANALY 47 /* standing by only to read the header */
#define SFD_COND_SEEK_GSC 48 /* after a seek that put the sequence header back, decoding starts at a group */
#define SFD_COND_ENDCODE_SKIP 49 /* concatenated play: skip the end codes between files */
#define SFD_COND_STAGNANT_TIME 51 /* seconds the time may stand still with audio, 0 for no limit */
#define SFD_COND_AUTOSTOP_TIME 54 /* milliseconds after which the play ends */
#define SFD_COND_CH_BY_ORDER 55 /* a channel change starts where the channel numbers start over, else at the first's */
#define SFD_COND_SYSTEM_ENDCODE_SKIP 56
#define SFD_COND_VIDEO_ENDCODE_SKIP 57
#define SFD_COND_AUTO_VCH 59 /* at 2, the video starts on channel 2 where there are two video streams or more */
#define SFD_COND_REFORM_TC 52 /* the time codes are rebuilt from the time stamps, once one has gone wrong */
#define SFD_COND_TC_TOLERANCE 53 /* seconds a group's time code may lead the last one's by */
#define SFD_COND_PREP_VBV 60 /* a stream with a fixed bit rate prepares until its VBV buffer's bytes are in */
#define SFD_COND_TMR_CH 61 /* UTY_InitTmr's, for the audio's timer */
#define SFD_COND_TST_MOVAVE 62 /* the audio's timer's SFTST settings: the differences averaged, */
#define SFD_COND_TST_TOLERANCE 63 /* and in microseconds, the tolerance, */
#define SFD_COND_TST_EXCESS 64 /* the excess, */
#define SFD_COND_TST_ADJSTART 65 /* the first adjustment's lead, */
#define SFD_COND_TST_ADJPOFF 66 /* and the later ones' */
#define SFD_COND_BPA 67 /* pause the play while the buffers run short */
#define SFD_COND_BPA_ON_TIME 68 /* microseconds the decoded video may lead the time by before the pause, */
#define SFD_COND_BPA_OFF_TIME 69 /* and before it ends */
#define SFD_COND_BPA_VIDATA 70 /* the video stream bytes that end the pause, short of 80% of its buffer */
#define SFD_COND_UPDATE_VSYNC 71 /* the time is updated on each vsync, else by SFD_UpdateTime */
#define SFD_COND_TST 72 /* SFTST_SetTstFlg's for the audio's timer */
#define SFD_COND_OPENGOP_BROKEN 73 /* until the video's start is fixed, an open group's link counts as broken */
#define SFD_COND_DFLCHK 74 /* SFPLY_cond_dfl's check word, SFD_DFLCHK */

#define SFD_DFLCHK 0x5A5A5A5A
#define SFD_ETIME_NONE -4

/* the outputs whose ends end the play */
#define SFD_ETRG_ALL 0
#define SFD_ETRG_AUDIO 1
#define SFD_ETRG_VIDEO 2
#define SFD_ETRG_ANY 3

typedef void (*SFPLY_PICFN)(SFD sfd, Sint32 arg, SFD_PLYINF *plyinf);

/* a handle's states */
#define SFD_STAT_STOP 1
#define SFD_STAT_PREP 2 /* filling its buffers */
#define SFD_STAT_STANDBY 3 /* ready to start */
#define SFD_STAT_PLAYING 4
#define SFD_STAT_PLAYEND 6

/* the server's states */
#define SFD_SVRSTAT_IDLE 0
#define SFD_SVRSTAT_EXEC 1 /* a handle is working */
#define SFD_SVRSTAT_END 2 /* only ended or failed handles */

/* a handle */
typedef struct _sfd_obj {
    SFD_CREPRM cprm; /* SFD_Create's, kept for a reset */
    volatile Sint32 run_flg; /* while 0, an active handle waits for the server */
    Sint32 stat; /* 0 when free; negative after an error */
    Sint32 rqst_stat; /* the state it is asked to go to */
    Sint32 pause; /* SFD_Pause's switch */
    Sint32 pause_cnt; /* SFPL2_Pause's nesting count */
    Sint32 unused2[8];
    SFHDS_FHD fhd; /* the stream's Sofdec header */
    SFD_MVINF mvinf;
    SFD_PLYINF plyinf;
    SFD_ERRINF err;
    Sint32 cond[SFD_COND_NUM];
    Sint32 cond2[SFD_COND_NUM]; /* the ones set through SFD_SetCond, which SFTRN also clears */
    SFTIM_OBJ tim;
    SFTST_OBJ tst; /* the audio's timer */
    Sint32 unused4[72];
    SFBUF_OBJ buf[SFBUF_NUM];
    SFD_VFRM vfrm[SFD_VFRM_NUM];
    SFTRN_OBJ trn[SFTRN_NUM];
    SFMPS_OBJ mps; /* the system decoder's work */
    Sint32 unused6[44];
    SFMPV_OBJ mpv; /* the video decoder's work */
    SFADXT_OBJ adxt; /* the ADX decoder's work */
    SFAOAP_OBJ ao;
    SFUO_OBJ uo;
    Sint32 unused8;
    SFSEE_OBJ see;
    SFD_TMRINF tmrinf;
} SFD_OBJ;

/* the library's conditions, settings and handles */
#define SFD_NHN 8
typedef struct {
    Sint32 cond[SFD_COND_NUM];
    SFD_INIPRM iprm;
    Sint32 svrstat; /* SFD_GetSvrStat's, SFD_SVRSTAT_ */
    SFD_ERRINF err;
    SFTIM_LIBWORK tim;
    Sint32 buf;
    SFTRN_ENTRY trn;
    Sint32 reset_para[2]; /* SFPLY's reset flag, and the ADX decoder's handle kept for the new handle */
    SFD hn[SFD_NHN];
} SFLIB_WORK;

/* error codes */
#define SFD_ERR_SETERRFN 0xFF000101
#define SFD_ERR_GETERRINF 0xFF000102
#define SFD_ERR_GETHNSTAT 0xFF000111
#define SFD_ERR_SETCOND 0xFF000112
#define SFD_ERR_GETCOND 0xFF000113
#define SFD_ERR_GETMVINF 0xFF000114
#define SFD_ERR_GETTRHN 0xFF000117
#define SFD_ERR_GETPLAYFPS 0xFF000118
#define SFD_ERR_GETPLYINF 0xFF000119
#define SFD_ERR_GETTMRINF 0xFF00011A
#define SFD_ERR_GETFPS 0xFF00011B
#define SFD_ERR_GETSOFDECHEADER 0xFF00011C
#define SFD_ERR_GETTIME 0xFF000121
#define SFD_ERR_OUTUSRFRMSYNC 0xFF000122
#define SFD_ERR_SETUSRTIMEFN 0xFF000123
#define SFD_ERR_SETUSRISSKIPFN 0xFF000124
#define SFD_ERR_OUTDISPSYNC 0xFF000125
#define SFD_ERR_ISDRAWTIME 0xFF000126
#define SFD_ERR_GETTIMEAFTERSEEK 0xFF000127
#define SFD_ERR_GETNOWTIME 0xFF000128
#define SFD_ERR_SETEXTCLOCKFN 0xFF000129
#define SFD_ERR_UPDATETIME 0xFF00012A
#define SFD_ERR_DESTROY 0xFF000131
#define SFD_ERR_START 0xFF000132
#define SFD_ERR_STOP 0xFF000133
#define SFD_ERR_GETWRITEPTR 0xFF000134
#define SFD_ERR_ADDWRITEPTR 0xFF000135 /* also SFD_TermSupply's */
#define SFD_ERR_GETFRM 0xFF000136
#define SFD_ERR_RELFRM 0xFF000137
#define SFD_ERR_EXECONE 0xFF000138
#define SFD_ERR_SETSUPPLYSJ 0xFF000139
#define SFD_ERR_GETPASTAT 0xFF000141
#define SFD_ERR_PAUSE 0xFF000142
#define SFD_ERR_STANDBY 0xFF000143
#define SFD_ERR_SETSPEED 0xFF000144
#define SFD_ERR_SETAUDIOCH 0xFF000145
#define SFD_ERR_SETVIDEOCH 0xFF000146
#define SFD_ERR_ENTRYSEEK 0xFF000151
#define SFD_ERR_SETSEEKPOSTBL 0xFF000152
#define SFD_ERR_STARTHEADANALY 0xFF000153
#define SFD_ERR_ISHEADANALYEND 0xFF000154
#define SFD_ERR_ISSEEKABLE 0xFF000155
#define SFD_ERR_CNVTIMETOPOS 0xFF000156
#define SFD_ERR_CNVPOSTOTIME 0xFF000157
#define SFD_ERR_SEEK 0xFF000158
#define SFD_ERR_SETFILESIZE 0xFF000159
#define SFD_ERR_SETTOTTIME 0xFF00015A
#define SFD_ERR_SETBYTERATE 0xFF00015B
#define SFD_ERR_SETSEEKPOS 0xFF00015C
#define SFD_ERR_SETCONCATPLAY 0xFF000161
#define SFD_ERR_GETTIMEPERFILE 0xFF000162
#define SFD_ERR_SETVIDEOPTS 0xFF000165
#define SFD_ERR_SETELEMENTOUTSJ 0xFF000171
#define SFD_ERR_SETMPVCOND 0xFF000181
#define SFD_ERR_GETNUMFRM 0xFF000182
#define SFD_ERR_ISNEXTFRMREADY 0xFF000183
#define SFD_ERR_SETVIDEOUSRSJ 0xFF000184
#define SFD_ERR_SETPICUSRBUF 0xFF000185
#define SFD_ERR_LOCKFRM 0xFF000188
#define SFD_ERR_UNLOCKFRM 0xFF000189
#define SFD_ERR_SETUSRSJ 0xFF000191
#define SFD_ERR_SETSYSTEMUSRSJ 0xFF000192
#define SFD_ERR_SETOUTPAN 0xFF0001A1
#define SFD_ERR_GETOUTPAN 0xFF0001A2
#define SFD_ERR_SETOUTVOL 0xFF0001A3
#define SFD_ERR_GETOUTVOL 0xFF0001A4
#define SFD_ERR_CONDDFL 0xFF000201 /* SFPLY_cond_dfl lacks its check word */
#define SFD_ERR_RESET 0xFF000202 /* the handle can't be made again */
#define SFD_ERR_CREPRM 0xFF000203 /* SFD_Create's parameters */
#define SFD_ERR_TC2TIME 0xFF000221 /* a time code of no known picture rate */
#define SFD_ERR_STAGNANT 0xFF000222 /* the time stood still too long */
#define SFD_ERR_BUILD 0xFF000302 /* no decoder for the stream */
#define SFD_ERR_BUF_NOBUF 0xFF000401     /* the buffer has no memory */
#define SFD_ERR_ARING_WRITE 0xFF000406   /* written past the reader */
#define SFD_ERR_ARING_READ 0xFF000407    /* read past the writer */
#define SFD_ERR_SUPSJ_TYPE 0xFF000408    /* the joint isn't one a ring can use */
#define SFD_ERR_SUPSJ_HASBUF 0xFF000409  /* the buffer has its own memory */
#define SFD_ERR_BUF_CREATE 0xFF00040A    /* a ring's joint can't be made */
#define SFD_ERR_RING_MOVE 0xFF00040B     /* a ring's chunk didn't move whole */
#define SFD_ERR_PTSQUE_FULL 0xFF000421
#define SFD_ERR_NOREAD 0xFF000501 /* reading from the input transfer */
#define SFD_ERR_UO_NORW 0xFF000601    /* reading or writing through the user data output */
#define SFD_ERR_UO_NOBUF 0xFF000602   /* the user data output has no buffer */
#define SFD_ERR_VO_NOWRITE 0xFF000701 /* writing to the video output */
#define SFD_ERR_AO_NORW 0xFF000A01    /* reading or writing through the audio output */
#define SFD_ERR_ADXT_NORW 0xFF000C03  /* reading or writing through the ADX decoder */
#define SFD_ERR_ADXT_CREATE 0xFF000C04
#define SFD_ERR_ADXT_SJ 0xFF000C05    /* its input ring can't be made */
#define SFD_ERR_ADXT_PARA 0xFF000C06  /* SFD_SetAdxtPara gave it no memory */
#define SFD_ERR_ADXT_DEC 0xFF000C07   /* ADXT_GetErrCode's, other than these two: */
#define SFD_ERR_ADXT_SHRTBUF 0xFF000C08 /* -1, */
#define SFD_ERR_ADXT_SNDBLK 0xFF000C09  /* -2 */
#define SFD_ERR_ADXT_ALIGN 0xFF000C0A /* no ADX frames to line up with after the header */
#define SFD_ERR_MPS_INIT 0xFF000D01    /* the system decoder's MPS calls */
#define SFD_ERR_MPS_DECHD 0xFF000D03
#define SFD_ERR_MPS_DELIM 0xFF000D05   /* a start code that isn't a packet's */
#define SFD_ERR_MPS_GETPKETHD 0xFF000D06
#define SFD_ERR_MPS_CREATE 0xFF000D08
#define SFD_ERR_MPS_SETERRFN 0xFF000D09
#define SFD_ERR_MPS_DESTROY 0xFF000D0A
#define SFD_ERR_MPS_NORW 0xFF000D0B    /* reading or writing through the system decoder */
#define SFD_ERR_MPS_REPROCESS 0xFF000D0D /* the kept system headers on a seek */
#define SFD_ERR_MPS_PKETLEN 0xFF000D0E /* a packet's data length */
#define SFD_ERR_MPV_INIT 0xFF000F01
#define SFD_ERR_MPV_DECPICATR 0xFF000F04
#define SFD_ERR_MPV_GETPICATR 0xFF000F05
#define SFD_ERR_MPV_DECFRM 0xFF000F06
#define SFD_ERR_MPV_SKIPFRM 0xFF000F07
#define SFD_ERR_MPV_CREATE 0xFF000F0A
#define SFD_ERR_MPV_SETERRFN 0xFF000F0B
#define SFD_ERR_MPV_DESTROY 0xFF000F0C
#define SFD_ERR_MPV_NORW 0xFF000F0D    /* writing to or reading from the video decoder's input */
#define SFD_ERR_MPV_RELFRM 0xFF000F0E /* a frame released that is not out, */
#define SFD_ERR_MPV_RELFRM_LAST 0xFF000F0F /* or not the last one out */
#define SFD_ERR_MPV_SETCOND 0xFF000F12
#define SFD_ERR_MPV_FATAL 0xFF000F13   /* MPV_Init's MPV_ERR_INIT */
#define SFD_ERR_MPV_PARA 0xFF000F15    /* SFD_SetMpvPara's frame memory is missing */
#define SFD_ERR_MPV_BITRATE 0xFF000F16
#define SFD_ERR_MPV_SIZE 0xFF000F17    /* the pictures are larger than SFD_SetMpvPara's */
#define SFD_ERR_MPV_FRMSIZ 0xFF000F18  /* and than its frames */
#define SFD_ERR_MPV_PICATR 0xFF000F1B  /* the kept sequence header on a seek */
#define SFD_ERR_MPV_VIBUF 0xFF000F1C   /* the input is too small for an access unit */
#define SFD_ERR_MPV_PICUSRBUF 0xFF000F1D /* SFD_SetPicUsrBuf's buffers are too few */
#define SFD_ERR_LOCKFRM_NOFRM 0xFF000F30   /* no such frame */
#define SFD_ERR_UNLOCKFRM_NOFRM 0xFF000F31
#define SFD_ERR_MPV_SCE 0xFF000F40 /* SCE's decoder failed: SFD_GetSceErrMessage says why */

extern const Char8 SFLIB_version_str[];
extern SFLIB_WORK SFLIB_libwork;
extern const Sint32 SFPLY_cond_dfl[];
extern const SFTRN_FN SFD_tr_in_mem[SFTRN_FN_NUM];
extern const SFTRN_FN SFD_tr_ao_auto_p[SFTRN_FN_NUM];
extern const SFTRN_FN SFD_tr_uo[SFTRN_FN_NUM];
extern const SFTRN_FN SFD_tr_vo_manu[SFTRN_FN_NUM];
extern const SFTRN_FN SFD_tr_sd_mps[SFTRN_FN_NUM];
extern const SFTRN_FN SFD_tr_vd_mpv[SFTRN_FN_NUM];
extern const SFTRN_FN SFD_tr_ad_adxt[SFTRN_FN_NUM];
extern Sint32 sfadxt_stat;

const Char8 *SFD_GetVersionStr(void);
Char8 *SFD_GetSceErrMessage(SFD sfd);
Sint32 SFD_IsVersionCompatible(const Char8 *verstr, Sint32 hnsize);
Sint32 SFD_Init(SFD_INIPRM *iprm);
Sint32 SFD_Finish(void);
Sint32 SFD_SetErrFn(SFD sfd, SFD_ERRFN func, void *obj);
Sint32 SFD_GetErrInf(SFD sfd, SFD_ERRINF *errinf);
void SFD_VbIn(void);
void SFD_VbOut(void);
Sint32 SFD_IsHnSvrWait(SFD sfd);
Sint32 SFD_IsSvrWait(void);
Sint32 SFD_ExecOne(SFD sfd);
Sint32 SFD_ExecServer(void);
SFD SFD_Create(SFD_CREPRM *cprm, Sint32 unused);
Sint32 SFD_Destroy(SFD sfd);
Sint32 SFD_Start(SFD sfd);
Sint32 SFD_Stop(SFD sfd);
Sint32 SFD_GetWritePtr(SFD sfd, SFBUF_RINGCK *rck);
Sint32 SFD_AddWritePtr(SFD sfd, Sint32 nbyte, Sint32 unused);
Sint32 SFD_TermSupply(SFD sfd);
Sint32 SFD_GetFrm(SFD sfd, SFD_FRMINF **frminf);
Sint32 SFD_RelFrm(SFD sfd, SFD_FRMINF *frminf);
Sint32 SFD_SetSupplySj(SFD sfd, SFBUF_SUPSJ *sup);
Sint32 SFD_SetVideoPts(SFD sfd, Sint8 *buf, Sint32 bsize);
Sint32 SFD_GetPaStat(SFD sfd);
Sint32 SFD_Pause(SFD sfd, Sint32 sw);
Sint32 SFD_Standby(SFD sfd);
Sint32 SFD_SetSpeed(SFD sfd, Sint32 speed);
Sint32 SFD_SetAudioCh(SFD sfd, Sint32 ch);
Sint32 SFD_SetVideoCh(SFD sfd, Sint32 ch);
Sint32 SFD_SetConcatPlay(SFD sfd);
Sint32 SFD_GetTimePerFile(SFD sfd, Sint32 *time, Sint32 *tunit, Sint32 *fno);
Sint32 SFD_SetSystemUsrSj(SFD sfd, Sint32 ch, SJ sj, SFD_SYSUOFN fn, void *obj);
Sint32 SFD_SetElementOutSj(SFD sfd, Sint32 id, SJ sj, SFMPS_ELEMFN fn, void *obj);
Sint32 SFD_SetUsrSj(SFD sfd, Sint32 ch, SJ sj, SFD_UOFN fn);
Sint32 SFD_GetSvrStat(void);
Sint32 SFD_GetHnStat(SFD sfd);
Sint32 SFD_SetCond(SFD sfd, Sint32 id, Sint32 val);
Sint32 SFD_GetCond(SFD sfd, Sint32 id, Sint32 *val);
Sint32 SFD_GetMvInf(SFD sfd, SFD_MVINF *mvinf);
Sint32 SFD_GetPlyInf(SFD sfd, SFD_PLYINF *plyinf);
Sint32 SFD_GetTmrInf(SFD sfd, SFD_TMRINF *tmrinf);
Sint32 SFD_GetTrHn(SFD sfd, Sint32 trno, void **hn);
Sint32 SFD_GetSofdecHeader(SFD sfd, Uint8 **hdr, Sint32 *size);
void SFD_SetOutPan(SFD sfd, Sint32 ch, Sint32 pan);
Sint32 SFD_GetOutPan(SFD sfd, Sint32 ch);
void SFD_SetOutVol(SFD sfd, Sint32 vol);
Sint32 SFD_GetOutVol(SFD sfd);

void SFLIB_InitErrInf(SFD_ERRINF *errinf);
Sint32 SFLIB_SetErr(SFD sfd, Sint32 ecode);
Sint32 SFLIB_CheckHn(SFD sfd);
void SFLIB_LockCs(SFLIB_CS *cs);
void SFLIB_UnlockCs(SFLIB_CS *cs);

void SFBUF_Init(Sint32 *buf);
void SFBUF_Finish(Sint32 *buf);
Sint32 SFBUF_InitHn(SFD sfd, SFBUF_OBJ *bufs, SFD_CREPRM *cprm);
void SFBUF_DestroySj(SFD sfd);
void SFBUF_FixAringBuf(SFD sfd, Sint32 bufno, Sint32 nbit, Sint32 nch, Sint32 info);
Sint32 SFBUF_SetSupplySj(SFD sfd, SFBUF_SUPSJ *sup);
void SFBUF_SetUoch(SFD sfd, Sint32 bufno, Sint32 ch, SFUO_CH *uoch);
void SFBUF_GetUoch(SFD sfd, Sint32 bufno, Sint32 ch, SFUO_CH *uoch);
void SFBUF_GetRingSj(SFD sfd, Sint32 bufno, SJ *sj);
Sint32 SFBUF_RingGetWrite(SFD sfd, Sint32 bufno, SFBUF_RINGCK *rck);
Sint32 SFBUF_RingGetRead(SFD sfd, Sint32 bufno, SFBUF_RINGCK *rck);
Sint32 SFBUF_RingAddWrite(SFD sfd, Sint32 bufno, Sint32 nbyte, Sint32 unused);
Sint32 SFBUF_RingAddRead(SFD sfd, Sint32 bufno, Sint32 nbyte);
void SFBUF_RingGetDlm(SFD sfd, Sint32 bufno, Sint8 **adr, Sint8 **end);
void SFBUF_RingSetDlm(SFD sfd, Sint32 bufno, Sint8 *adr, Sint8 *end);
Sint32 SFBUF_GetRingBufSiz(SFD sfd, Sint32 bufno);
Sint32 SFBUF_GetRTot(SFD sfd, Sint32 bufno);
Sint32 SFBUF_GetWTot(SFD sfd, Sint32 bufno);
Sint32 SFBUF_RingGetSj(SFD sfd, Sint32 bufno, SJ *sj);
void SFBUF_AddRtotSj(SFD sfd, Sint32 bufno, Sint32 nbyte);
Sint32 SFBUF_AringGetWrite(SFD sfd, Sint32 bufno, SFBUF_ARINGCK *ack);
Sint32 SFBUF_AringAddWrite(SFD sfd, Sint32 bufno, Sint32 nsmpl);
Sint32 SFBUF_AringGetRead(SFD sfd, Sint32 bufno, SFBUF_ARINGCK *ack);
Sint32 SFBUF_AringAddRead(SFD sfd, Sint32 bufno, Sint32 nsmpl);
Sint32 SFBUF_VfrmGetWrite(SFD sfd, Sint32 bufno, void **frm);
Sint32 SFBUF_VfrmAddWrite(SFD sfd, Sint32 bufno, void *frm);
Sint32 SFBUF_VfrmGetRead(SFD sfd, Sint32 bufno, void **frm);
Sint32 SFBUF_VfrmAddRead(SFD sfd, Sint32 bufno, void *frm);
void SFBUF_SetPrepFlg(SFD sfd, Sint32 bufno, Sint32 flg);
Sint32 SFBUF_GetPrepFlg(SFD sfd, Sint32 bufno);
void SFBUF_SetTermFlg(SFD sfd, Sint32 bufno, Sint32 flg);
Sint32 SFBUF_GetTermFlg(SFD sfd, Sint32 bufno);
Sint32 SFBUF_RingGetDataSiz(SFD sfd, Sint32 bufno);
Sint32 SFBUF_RingGetFreeSiz(SFD sfd, Sint32 bufno);

extern const Sint32 SFTIM_prate[9];
extern Sint32 sftim_as_pts;
extern Sint32 sftim_a_sample;
extern Sint32 sftim_v_time;
extern Sint32 sftim_v_sample;

void SFTIM_Init(SFTIM_LIBWORK *tim, Sint32 vhz);
void SFTIM_Finish(SFTIM_LIBWORK *tim);
void SFTIM_InitHn(SFD sfd, SFTIM_OBJ *tim);
void SFTIM_InitTtu(SFTIM_TTU *ttu, Sint32 time);
void SFTIM_InitTcode(SFTIM_TCODE *tc);
void SFTIM_UpdateItime(SFTIM_OBJ *tim, Sint32 itime);
Sint32 SFTIM_GetNextItime(SFTIM_OBJ *tim, Sint32 time);
void SFTIM_VbIn(void);
Sint32 SFTIM_IsStagnant(SFD sfd);
Sint32 SFTIM_GetAudioStartSample(SFTIM_OBJ *tim, Sint32 sfreq);
Sint32 SFTIM_GetVideoStartSample(SFTIM_OBJ *tim, Sint32 sfreq, Sint32 *set);
void SFTIM_SetStartTime(SFTIM_OBJ *tim, Sint32 time, Sint32 tunit);
Sint32 SFD_GetTime(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFTIM_GetTimeSub(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFD_GetTimeAfterSeek(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFTIM_GetTime(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFD_GetNowTime(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFTIM_GetNowTime(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFTIM_ChkRegularTime(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFD_OutUsrFrmSync(SFD sfd);
Sint32 SFD_SetUsrIsSkipFn(SFD sfd, SFTIM_ISSKIPFN fn);
Sint32 SFD_CmpTime(Sint32 time1, Sint32 tunit1, Sint32 time2, Sint32 tunit2);
Sint32 SFD_SetUsrTimeFn(SFD sfd, SFTIM_TIMEFN fn);
Sint32 SFD_SetExtClockFn(SFD sfd, SFTIM_TIMEFN fn);
Sint32 SFD_UpdateTime(SFD sfd);
void SFTIM_SetTimeFn(SFD sfd, SFTIM_TIMEFN fn, Sint32 tmode);
void SFTIM_Tc2Time(SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);
void SFTIM_Pause(SFD sfd, Sint32 sw);
void SFTIM_GetTimeOneFrmVideo(SFD sfd, Sint32 *time, Sint32 *tunit);
Sint32 SFD_GetFps(SFD sfd, Sint32 *fps);
Sint32 SFD_GetPlayFps(SFD sfd, Sint32 *fps);
Sint32 SFTIM_IsGetFrmTime(SFD sfd, SFD_FRMINF *frminf);
Sint32 SFTIM_IsGetFrmTimeTunit(SFD sfd, Sint32 time, Sint32 tunit);
Sint32 SFD_OutDispSync(SFD sfd, Sint32 time, Sint32 tunit);
Sint32 SFD_IsDrawTime(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *draw);
void SFTIM_IsExecTime(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *exec, Sint32 lead);
Sint32 SFTIM_IsVideoTerm(SFD sfd);
void SFTIM_SetSpeed(SFD sfd, Sint32 speed);
Sint32 SFTIM_GetSpeed(SFD sfd);

Sint32 SFCON_IsEndcodeSkip(SFD sfd);
Sint32 SFCON_IsSystemEndcodeSkip(SFD sfd);
Sint32 SFCON_IsVideoEndcodeSkip(SFD sfd);
void SFCON_UpdateConcatTime(SFD sfd, Sint32 time);
Sint32 SFCON_WriteTotSmplQue(SFD sfd, Sint32 smpl, Sint32 tunit);
Sint32 SFCON_ReadTotSmplQue(SFD sfd, Sint32 *smpl, Sint32 *tunit);
void SFTMR_InitTsum(SFTMR_TSUM *tsum);
void SFTMR_AddTsum(SFTMR_TSUM *tsum, Sint64 time);

void SFTST_Create(SFTST_OBJ *tst);
void SFTST_SetTstFlg(SFTST_OBJ *tst, Sint32 flg);
void SFTST_SetTolerance(SFTST_OBJ *tst, SFTST_TIME *t);
void SFTST_SetExcessErr(SFTST_OBJ *tst, SFTST_TIME *t);
void SFTST_SetAdjStart(SFTST_OBJ *tst, SFTST_TIME *t);
void SFTST_SetAdjPoff(SFTST_OBJ *tst, SFTST_TIME *t);
void SFTST_SetMovaveRange(SFTST_OBJ *tst, Sint32 range);
void SFTST_Pause(SFTST_OBJ *tst, Sint32 sw);
void SFTST_SetAdjFlg(SFTST_OBJ *tst, Sint32 flg);
void SFTST_GoNextFrame(SFTST_OBJ *tst, SFTST_TIME *t);
void SFTST_Calc(SFTST_OBJ *tst, SFTST_TIME *mt, SFTST_TIME *ht, SFTST_TIME *ot);
void SFDEB_InitTst(Char8 *buf, Sint32 siz);

Sint32 SFTRN_Init(SFTRN_ENTRY *trn, const SFTRN_ENTRY *trentry);
Sint32 SFTRN_Finish(SFTRN_ENTRY *trn);
Sint32 SFTRN_InitHn(SFD sfd, SFTRN_OBJ *trn, SFD_CREPRM *cprm, Sint32 unused);
Sint32 SFTRN_CallTrSetup(SFD sfd, Sint32 id);
Sint32 SFTRN_CallTrtTrif(SFD sfd, Sint32 trno, Sint32 id, Sint32 arg1, Sint32 arg2);
void SFTRN_SetPrepFlg(SFD sfd, Sint32 trno, Sint32 flg);
Sint32 SFTRN_GetPrepFlg(SFD sfd, Sint32 trno);
void SFTRN_SetTermFlg(SFD sfd, Sint32 trno, Sint32 flg);
Sint32 SFTRN_GetTermFlg(SFD sfd, Sint32 trno);
Sint32 SFTRN_IsSetup(SFD sfd, Sint32 trno);

void SFSET_SetCond(SFD sfd, Sint32 id, Sint32 val);
Sint32 SFSET_GetCond(SFD sfd, Sint32 id);
void SFSET_GetTrHn(SFD sfd, Sint32 trno, void **hn);

void SFPTS_InitPtsQue(SFPTS_QUE *que);
Sint32 SFPTS_WritePtsQue(SFD sfd, Sint32 bufno, SFPTS_ENT *ent);
Sint32 SFPTS_ReadPtsQue(SFD sfd, Sint32 bufno, Sint8 *adr, SFPTS_ENT *ent);

void SFD_LockFrm(SFD sfd, SFD_FRMINF *frminf);
void SFD_UnlockFrm(SFD sfd, SFD_FRMINF *frminf);
SFMPVF_FRM *SFMPVF_SearchFrmObj(SFD sfd, SFD_FRMINF *frminf);
SFD_VFRM *SFMPVF_SearchVfrmData(SFD sfd, SFMPVF_FRM *frmobj);
void SFMPVF_TermDec(SFD sfd);
Sint32 SFMPVF_IsTermDec(SFD sfd);
void SFMPVF_SetGopStat(SFD sfd, Sint32 stat);
Sint32 SFMPVF_GetNumFrm(SFD sfd);
SFMPVF_FRM *SFMPVF_AllocFrm(SFD sfd);
void SFMPVF_FreeFrm(SFMPVF_FRM *frm);
void SFMPVF_StbyFrm(SFMPVF_FRM *frm);
void SFMPVF_RefStbyFrm(SFMPVF_FRM *frm);
void SFMPVF_EndDrawFrm(SFMPVF_FRM *frm);
void SFMPVF_EndRefFrm(SFMPVF_FRM *frm);
SFMPVF_FRM *SFMPVF_HoldFrm(SFD sfd, Sint32 *last);
Sint32 SFMPVF_IsNextFrmReady(SFD sfd);

Sint32 SFPL2_Pause(SFD sfd, Uint32 sw);
Sint32 SFPL2_Standby(SFD sfd);

void SFAOAP_SetSpeed(SFD sfd, Sint32 speed);

void SFPLY_Init(void);
Sint32 SFPLY_DecideSvrStat(void);
void SFPLY_AddDecPic(SFD sfd, Sint32 n, Sint32 arg);
void SFPLY_AddSkipPic(SFD sfd, Sint32 n, Sint32 arg);
Sint32 SFPLY_Stop(SFD sfd);
void SFPLY_SetResetFlg(Sint32 flg);
Sint32 SFPLY_GetResetFlg(void);
Sint32 SFPLY_IsTermSupply(SFD sfd);
void SFHDS_Init(void);
void SFHDS_Finish(void);
void SFHDS_InitFhd(SFHDS_FHD *fhd);
void SFHDS_FinishFhd(SFHDS_FHD *fhd);
Sint32 SFHDS_SetHdr(SFD sfd, Sint32 type, Uint8 *adr, Sint32 size, Sint32 *set);
Sint32 SFHDS_IsSfdHeader(Uint8 *adr, Sint32 size);
void SFHDS_ReprocessHdr(SFD sfd);
void SFHDS_ProcessHdr(SFHDS_FHD *fhd);
Sint32 SFHDS_GetPketLenField(void);
Sint32 SFHDS_GetMuxVerNum(SFD sfd);
Sint32 SFHDS_GetColType(SFD sfd);

Sint32 SFMPS_GetConcatCnt(SFD sfd);

void SFD_SetSceMpeg(Sint32 sw);
void SFMPVP_GetViBufInf(SFD sfd, Sint32 *bufsize, Sint32 *wpos, Sint32 *dmapos, Sint32 *datasize);
Sint32 SFMPVP_GetSizeSceMpegHn(void);
void SFMPVP_Init(void);
void SFMPVP_Create(SFD sfd);
void SFMPVP_Destroy(SFD sfd);
Sint32 SFMPVP_IsSceMpegUsed(SFD sfd);
Sint32 SFMPVP_GetFrameCount(SFD sfd);
Sint32 SFMPVP_IsPscEnough(SFD sfd);
Sint32 SFMPVP_DecodeFrmSj(MPV mpv, SJ sj, SFMPV_DECFRM *dfrm, SFD sfd);
Sint32 SFMPVP_Put(SFD sfd, Sint8 *adr, Sint32 len);
Sint32 SFMPVP_Unput(SFD sfd, Sint32 nbyte);
void SFMPVP_Flush(SFD sfd, Sint32 endcode);
void SFMPVP_SearchPsc(SFD sfd, Sint8 *adr, Sint32 len);

void SFD_AnalyCreInf(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
Sint32 SFCRE_AnalyMpaBitrate(Uint8 *buf, Sint32 len);
Sint32 SFCRE_AnalyAauSiz(Uint8 *buf, Sint32 len);

Sint32 SFADXT_IsHeader(Uint8 *buf, Sint32 len, Sint32 *hdrlen);
Sint32 SFADXT_IsEndcode(Uint8 *buf, Sint32 len, Sint32 *endlen);
void SFD_SetAdxtPara(SFD_ADXTPARA *para);

void SFSEE_InitHn(SFSEE_OBJ *see);
void SFD_InitSeek(SFSEE_SEEKINF *seekinf, Sint32 n);
Sint32 SFD_EntrySeek(SFD sfd, SFSEE_SEEKINF *seekinf);
Sint32 SFD_SetSeekPosTbl(SFD sfd, void *tbl);
Sint32 SFD_StartHeadAnaly(SFD sfd);
Sint32 SFD_IsHeadAnalyEnd(SFD sfd, Sint32 *flg);
void SFSEE_FixAvPlay(SFD sfd, Sint32 vid, Sint32 aud);
void SFSEE_ExecServer(SFD sfd);
Sint32 SFD_IsSeekAble(SFD sfd, Sint32 *flg);
Sint32 SFD_CnvTimeToPos(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *pos);
Sint32 SFD_CnvPosToTime(SFD sfd, Sint32 pos, Sint32 *time, Sint32 *tunit);
Sint32 SFD_Seek(SFD sfd, SFSEE_POS *pos);
Sint32 SFD_SetFileSize(SFD sfd, Sint32 fsize);
Sint32 SFD_SetTotTime(SFD sfd, Sint32 time, Sint32 tunit);
Sint32 SFD_SetByteRate(SFD sfd, Sint32 brate);
Sint32 SFD_SetSeekPos(SFD sfd, Sint32 pos);

void SFA_Init(void);
void SFA_Finish(void);

#endif
