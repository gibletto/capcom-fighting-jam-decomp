/* CRI MPS: the MPEG program stream layer under MPV, which reads the pack, system and packet headers and keeps the
   last of each in a handle. */
#ifndef CRI_MPS_H
#define CRI_MPS_H

#include "cri_xpt.h"

typedef void (*MPS_ERRFN)(void *obj, Sint32 ecode);

/* the last error, and who to tell */
typedef struct {
    MPS_ERRFN func;
    void *obj;
    Sint32 code;
} MPS_ERRINF;

/* the start codes MPS_CheckDelim tells apart, one bit each */
typedef enum {
    MPS_DLM_PACK = 0x10000,
    MPS_DLM_SYS = 0x20000,
    MPS_DLM_PKET = 0x40000,
    MPS_DLM_END = 0x80000
} MPS_DLM;

/* a pack header */
typedef struct {
    Sint32 mpeg1; /* 1 for an MPEG-1 pack */
    Uint32 scr;   /* the system clock reference over 4 */
    Sint32 mux_rate;
} MPS_PACKHD;

/* a system header */
typedef struct {
    Sint32 header_length;
    Sint32 rate_bound;
    Sint32 audio_bound;
    Sint32 video_bound;
    Sint32 fixed_flag;
    Sint32 csps_flag;
    Sint32 system_audio_lock_flag;
    Sint32 system_video_lock_flag;
} MPS_SYSHD;

/* the system headers MPS_GetSysHd gives, by what the stream holds */
#define MPS_SYS_AUDIO 0 /* audio, with or without video */
#define MPS_SYS_VIDEO 1 /* video alone */
#define MPS_SYS_OTHER 2 /* neither */
#define MPS_SYS_NUM 3

/* a packet's kind of stream */
#define MPS_PKET_AUDIO 0
#define MPS_PKET_VIDEO 1
#define MPS_PKET_PRIVATE 2
#define MPS_PKET_PADDING 3
#define MPS_PKET_OTHER 4

/* a packet header */
typedef struct {
    Sint32 stream_id;
    Sint32 type; /* MPS_PKET_* */
    Sint32 ch;   /* the stream's number within its type */
    Sint32 packet_length;
    Sint32 std_buffer_size;
    Uint32 pts; /* over 4, -1 if absent */
    Uint32 dts;
    Sint32 data_length; /* the payload's bytes */
} MPS_PKETHD;

#define MPS_STAT_FREE 1
#define MPS_STAT_USED 2

/* a handle */
typedef struct {
    Sint32 stat; /* MPS_STAT_* */
    MPS_ERRINF errinf;
    Sint32 pketlen; /* how MPS_DecHd reads a packet's length field */
    MPS_PACKHD pack;
    MPS_SYSHD sys; /* the system header last read */
    MPS_SYSHD sys_by[MPS_SYS_NUM];
    MPS_PKETHD pket;
} MPS_OBJ;

typedef MPS_OBJ *MPS;

/* the error codes */
#define MPS_ERR_SETERRFN 0xFF020101
#define MPS_ERR_GETERRINF 0xFF020102
#define MPS_ERR_DESTROY 0xFF020103
#define MPS_ERR_GETPACKHD 0xFF020201
#define MPS_ERR_GETSYSHD 0xFF020202
#define MPS_ERR_GETPKETHD 0xFF020203
#define MPS_ERR_DECHD 0xFF020301
#define MPS_ERR_SETPKETLENFIELD 0xFF020302

const Char8 *MPS_GetVersionStr(void);
Sint32 MPS_Init(Sint32 nobj, void *work);
void MPS_Finish(void);
Sint32 MPS_SetErrFn(MPS mps, MPS_ERRFN func, void *obj);
Sint32 MPS_GetErrInf(MPS mps, MPS_ERRINF *errinf);
MPS MPS_Create(void);
Sint32 MPS_Destroy(MPS mps);
Sint32 MPS_CheckDelim(Uint8 *buf);
Sint32 MPS_GetPackHd(MPS mps, MPS_PACKHD *pack);
Sint32 MPS_GetSysHd(MPS mps, MPS_SYSHD *sys, Sint32 by);
Sint32 MPS_GetLastSysHd(MPS mps, MPS_SYSHD *sys);
Sint32 MPS_GetPketHd(MPS mps, MPS_PKETHD *pket);
Sint32 MPS_DecHd(MPS mps, Uint8 *buf, Sint32 len, Sint32 *nbyte, MPS_DLM *delim);
Sint32 MPS_SetPketLenField(MPS mps, Sint32 pketlen);

/* inside the library */
void MPSLIB_InitErrInf(MPS_ERRINF *errinf);
Sint32 MPSLIB_SetErr(MPS mps, Sint32 ecode);
Sint32 MPSLIB_CheckHn(MPS mps);
void MPSDEC_Init(void);
void MPSDEC_Finish(void);
void MPSGET_Init(void);
void MPSGET_Finish(void);
Sint32 MPSDEL_CheckDelim(Uint8 *buf);

#endif
