/* CRI ADX's PS2 setup: the file systems, the file cache, the threads and the voices. */
#ifndef CRI_ADXPS2_H
#define CRI_ADXPS2_H

#include "cri_adxt.h"
#include "cri_dtr.h"
#include "cri_sj.h"
#include "cri_xpt.h"

/* the CD/DVD file system's parameters */
typedef struct {
    Char8 *rtdir; /* the root directory */
    Sint32 rdmode;
    Sint32 nrtry;
    Sint32 speed;
    Sint32 dtype;
} ADXPS2_SPRM_DVD;

/* the host file system's parameters */
typedef struct {
    Char8 *rtdir; /* the root directory */
    Sint32 opmode;
    Sint32 fs64;     /* the 64-bit file system */
    Sint32 lockhost; /* lock the host while reading */
} ADXPS2_SPRM_HOST;

/* the file cache's parameters */
typedef struct {
    Char8 *flist;  /* the file listing the files to cache */
    Sint32 maxflen; /* the longest file name */
    void *fcbuf;
    Sint32 fcsize;
} ADXPS2_FCPRM;

void adxps2_err_dvd(void *obj, Char8 *msg, void *arg);
void ADXPS2_SetupDvdFs(ADXPS2_SPRM_DVD *sprm);
Sint32 ADXPS2_LoadFcacheDvd(ADXPS2_FCPRM *fcprm);
Sint32 ADXPS2_SetFcacheDvd(ADXPS2_FCPRM *fcprm, Char8 *text, Sint32 tsize);
void ADXPS2_SetRdModeDvd(ADXPS2_SPRM_DVD *sprm);
Sint32 ADXPS2_IsExistFcacheDvd(Char8 *fname);
void ADXPS2_SetDvdLayer(Sint32 layer);
Sint32 ADXPS2_GetDvdLayer(void);
void ADXPS2_SetDvdSeekPos(Sint32 pos);

void adxps2_err_host(void *obj, Char8 *msg, void *arg);
void ADXPS2_SetupHostFs(ADXPS2_SPRM_HOST *sprm);
Sint32 ADXPS2_LoadFcacheHost(ADXPS2_FCPRM *fcprm);
Sint32 ADXPS2_IsExistFcacheHost(Char8 *fname);
void ADXPS2_SetRdModeHost(ADXPS2_SPRM_HOST *sprm);

/* the threads' priorities, for ADXPS2_SetupThrd */
typedef struct {
    Sint32 prio_lock; /* while a server holds the lock */
    Sint32 prio_safe;
    Sint32 prio_vsync; /* the file system server's is one below */
    Sint32 prio_main;
} ADXPS2_TPRM;

void ADXPS2_SetupThrd(ADXPS2_TPRM *tprm);
void ADXPS2_ShutdownThrd(void);
Sint32 ADXPS2_ExecVint(Sint32 mode);
void ADXPS2_ResumeIdleThrd(void);
void ADXPS2_WakeupMainThrd(void);
void ADXPS2_SleepMainThrd(void);
void ADXPS2_WaitVsync(void);
Sint32 ADXPS2_ExecServerEx(void *obj);
void ADXPS2_ExecServer(void);
void ADXPS2_Lock(void);
void ADXPS2_Unlock(void);

/* the version of the whole runtime, in pieces: the text, then each digit */
extern volatile Char8 adxps2_rt_ver0[12];
extern volatile Uint8 adxps2_rt_ver1;
extern volatile Uint8 adxps2_rt_ver2;
extern volatile Uint8 adxps2_rt_ver3;
extern volatile Uint8 adxps2_rt_ver4;
extern volatile Char8 adxps2_rt_ver5[];

/* the voices: PS2RNA plays a talk's samples through the IOP's sound library */
#define PS2RNA_MAX_CH 2

/* a voice's joints */
#define PS2PSJ_SJIOP_WKSIZE 0x100 /* the IOP's joint's work */
#define PS2PSJ_SJUNI_WKSIZE 0x100 /* the EE's joint's work */
#define PS2PSJ_BSIZE 0x4000       /* the voice's buffer on the IOP */

typedef struct {
    Sint8 used;
    SJ sjiop; /* on the IOP, played from */
    SJ sjtmp; /* on the EE, sent to sjiop by DTR */
    SJX sjx;  /* carries sjtmp's chunks to sjiop */
    SJCK ck;  /* the buffer on the IOP */
} PS2PSJ_OBJ;

typedef PS2PSJ_OBJ *PS2PSJ;

/* a talk's voices; each setting is kept with the value last sent to the IOP */
typedef struct _ps2rna_obj {
    Sint8 used;
    Sint32 nch;
    PS2PSJ psj[PS2RNA_MAX_CH];
    DTR dtr[PS2RNA_MAX_CH]; /* sjo to the voice's sjtmp */
    SJ sjo[PS2RNA_MAX_CH];
    void *id; /* the talk on the IOP */
    Sint32 rsv;
    Sint32 bsize; /* sjo's size */
    Sint32 iopbsize;
    Sint8 playsw;
    Sint8 playsw_old;
    Sint8 outnch;
    Sint8 outnch_old;
    Sint32 sfreq;
    Sint32 sfreq_old;
    Sint32 outvol;
    Sint32 outvol_old;
    Sint32 outpan[PS2RNA_MAX_CH];
    Sint32 outpan_old[PS2RNA_MAX_CH];
    Sint32 stmtype;
    Sint32 stmtype_old;
    Sint8 transsw;
    Sint8 dtrstop; /* the transfers have been stopped */
    Sint8 discardsw_old;
    Sint8 discardsw;
    Sint32 outbal;
} PS2RNA_OBJ;

typedef PS2RNA_OBJ *ADXRNA;

void PS2RNA_Init(void);
void PS2RNA_Finish(void);
ADXRNA PS2RNA_Create(SJ *sjo, Sint32 nch);
void PS2RNA_Destroy(ADXRNA rna);
void PS2RNA_Start(ADXRNA rna);
void PS2RNA_Stop(ADXRNA rna);
void PS2RNA_SetTransSw(ADXRNA rna, Sint32 sw);
void PS2RNA_SetPlaySw(ADXRNA rna, Sint32 sw);
void PS2RNA_GetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale);
Sint32 PS2RNA_GetNumData(ADXRNA rna);
Sint32 PS2RNA_GetNumRoom(ADXRNA rna);
void PS2RNA_ExecServer(void);
void PS2RNA_SetStartSmpl(ADXRNA rna, Sint32 smpl);
void PS2RNA_SetNumChan(ADXRNA rna, Sint32 nch);
void PS2RNA_SetSfreq(ADXRNA rna, Sint32 sfreq);
void PS2RNA_SetOutVol(ADXRNA rna, Sint32 vol);
void PS2RNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan);
void PS2RNA_SetOutBalance(ADXRNA rna, Sint32 bal);
void PS2RNA_SetBitPerSmpl(ADXRNA rna, Sint32 bps);
Sint32 PS2RNA_GetSfreq(ADXRNA rna);
Sint32 PS2RNA_GetOutVol(ADXRNA rna);
Sint32 PS2RNA_GetOutPan(ADXRNA rna, Sint32 ch);
Sint32 PS2RNA_GetOutBalance(ADXRNA rna);
Sint32 PS2RNA_GetBitPerSmpl(ADXRNA rna);
Sint32 PS2RNA_DiscardData(ADXRNA rna, Sint32 nsmpl);
void PS2RNA_PauseAll(Sint32 sw);
Sint32 PS2RNA_GetStatPauseAll(void);
Sint32 PS2RNA_SetStmHdInfo(ADXRNA rna, void *info);
void PS2RNA_SetupVoice(Sint32 mode, Sint32 nvoice);
void PS2RNA_RestoreIopSnd(Sint32 mode);
void PS2RNA_SetupDolby(void);
void PS2RNA_ShutdownDolby(void);
void PS2RNA_SetStmType(ADXRNA rna, Sint32 type);
SJ PS2RNA_GetSjiop(ADXRNA rna, Sint32 ch);
SJ PS2RNA_GetSjtmp(ADXRNA rna, Sint32 ch);
void PS2RNA_SetDiscardSw(ADXRNA rna, Sint32 sw);
void PS2RNA_ClearBuf(ADXRNA rna);
void PS2RNA_SetPcmType(ADXRNA rna, Sint32 type);
Sint32 PS2RNA_GetStartSmpl(ADXRNA rna);
Sint32 PS2RNA_IsOverflow(ADXRNA rna);
void PS2RNA_ClearOverflow(ADXRNA rna);
void PS2RNA_Flush(ADXRNA rna);
void PS2RNA_SetTotalNumSmpl(ADXRNA rna, Sint32 nsmpl);

/* RNA's critical section */
void RNACRS_Init(void);
void RNACRS_Finish(void);
void RNACRS_Lock(void);
void RNACRS_Unlock(void);

/* ADX's side of them */
void ADXPS2_SetupVoice(Sint32 mode, Sint32 nvoice);
Uint32 ADXPS2_GetNumDataSjtmp(ADXT adxt, Sint32 ch);
Uint32 ADXPS2_GetNumRoomSjtmp(ADXT adxt, Sint32 ch);
Uint32 ADXPS2_GetNumDataSjiop(ADXT adxt, Sint32 ch);
Uint32 ADXPS2_GetNumRoomSjiop(ADXT adxt, Sint32 ch);
void ADXPS2_RestoreIopSnd(Sint32 mode);
void ADXPS2_BeginDolbyDigital(void);
void ADXPS2_EndDolbyDigital(void);
void ADXPS2_SetStmType(ADXT adxt, Sint32 type);

void ADXRNA_Init(void);
void ADXRNA_Finish(void);
void ADXRNA_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);
ADXRNA ADXRNA_Create(SJ *sjo, Sint32 nch);
void ADXRNA_Destroy(ADXRNA rna);
void ADXRNA_Start(ADXRNA rna);
void ADXRNA_Stop(ADXRNA rna);
void ADXRNA_SetTransSw(ADXRNA rna, Sint32 sw);
void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 sw);
void ADXRNA_GetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale);
Sint32 ADXRNA_GetNumData(ADXRNA rna);
Sint32 ADXRNA_GetNumRoom(ADXRNA rna);
Sint32 ADXRNA_GetStat(ADXRNA rna);
void ADXRNA_ExecServer(void);
void ADXRNA_SetStartSmpl(ADXRNA rna, Sint32 smpl);
void ADXRNA_SetNumChan(ADXRNA rna, Sint32 nch);
void ADXRNA_SetSfreq(ADXRNA rna, Sint32 sfreq);
void ADXRNA_SetOutVol(ADXRNA rna, Sint32 vol);
void ADXRNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan);
void ADXRNA_SetOutBalance(ADXRNA rna, Sint32 bal);
void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 bps);
Sint32 ADXRNA_GetSfreq(ADXRNA rna);
Sint32 ADXRNA_GetOutVol(ADXRNA rna);
Sint32 ADXRNA_GetOutPan(ADXRNA rna, Sint32 ch);
Sint32 ADXRNA_GetOutBalance(ADXRNA rna);
Sint32 ADXRNA_GetBitPerSmpl(ADXRNA rna);
Sint32 ADXRNA_DiscardData(ADXRNA rna, Sint32 nsmpl);
void ADXRNA_ClearBuf(ADXRNA rna);
void ADXRNA_SetPcmType(ADXRNA rna, Sint32 type);
void ADXRNA_SetTotalNumSmpl(ADXRNA rna, Sint32 nsmpl);
void ADXRNA_SetWavFname(ADXRNA rna, Char8 *fname);
void ADXRNA_PauseAll(Sint32 sw);
Sint32 ADXRNA_GetStatPauseAll(void);
Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, void *info);

#endif
