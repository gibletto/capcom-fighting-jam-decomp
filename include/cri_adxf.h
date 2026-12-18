/* CRI ADX's file system: AFS partitions, and files read from them or by name. */
#ifndef CRI_ADXF_H
#define CRI_ADXF_H

#include "cri_adxt.h"
#include "cri_sj.h"
#include "cri_xpt.h"

enum {
    ADXF_STAT_STOP = 1,
    ADXF_STAT_READING = 2,
    ADXF_STAT_READEND = 3,
    ADXF_STAT_ERROR = 4,
};

#define ADXF_ERR_FATAL -1
#define ADXF_ERR_INTERNAL -2
#define ADXF_ERR_PRM -3
#define ADXF_ERR_FSIZE -5 /* the file's size can't be had */

#define ADXF_SEEK_SET 0
#define ADXF_SEEK_CUR 1
#define ADXF_SEEK_END 2

#define ADXF_DEF_SCT_SIZE 2048 /* bytes in a sector */
#define ADXF_OBJ_MAX 16
#define ADXF_PART_MAX 256
#define ADXF_FNAME_MAX 256
#define ADXF_DEF_REQ_RD_SCT 512 /* sectors a stream asks for at once */

/* a partition: an AFS file's directory, loaded by ADXF_LoadPartition */
typedef struct _adxf_ptinfo {
    struct _adxf_ptinfo *next;
    Sint32 size;    /* bytes it takes, with its table */
    Sint32 nfile;
    Uint16 nentry;
    Sint8 type;
    Sint8 rev;      /* 1: the table's sizes are Sint32s (the FmgLong loads), else Uint16s */
    Char8 fname[ADXF_FNAME_MAX];
    void *curdir;
    Sint32 ofst;    /* the AFS file's sector within its own partition */
    Sint32 top;     /* the first file's sector, then the files' sizes in sectors */
} ADXF_PTINFO;

/* an open file */
typedef struct _adx_fs {
    Sint8 used;
    Sint8 stat;
    Sint8 sjflag;     /* the SJ is the caller's (ADXF_ReadSj), not ours to destroy */
    Sint8 stopnw_flg; /* ADXF_StopNw asked the stream to stop */
    ADXSTM stm;
    SJ sj;
    Sint32 fnsct;     /* the file's size in sectors */
    Sint32 fsize;     /* and in bytes */
    Sint32 skpos;     /* the next sector to read */
    Sint32 rdstpos;   /* where the last read started, in the partition */
    Sint32 rqrdsct;   /* sectors the last read asked for */
    Sint32 rdsct;     /* and got */
    void *buf;        /* ADXF_ReadNw's buffer */
    Sint32 bsize;
    Sint32 rqsct;     /* sectors the stream asks for at once */
    Sint32 ofst;      /* the file's sector in its AFS file */
    void *dir;
    Char8 *fname;
    Sint32 fofst;     /* the stream's file: its first sector */
    Sint32 fnsct2;    /* and its length */
} ADXF_OBJ;

typedef ADXF_OBJ *ADXF;

void ADXF_Init(void);
void ADXF_Finish(void);
void ADXF_Ocbi(void *adr, Sint32 size);
void ADXF_SetOcbiSw(Sint32 sw);
Sint32 ADXF_CALC_BYTE2SCT(Sint32 nbyte);
Sint32 ADXF_LoadPartition(Sint32 ptid, Char8 *fname, void *ptinfo);
Sint32 ADXF_LoadPartitionEx(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo);
Sint32 ADXF_LoadPartitionNw(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo);
Sint32 ADXF_LoadPartitionFromAfsNw(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo);
Sint32 ADXF_LoadPartitionFmgLongNw(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo);
Sint32 ADXF_LoadPartitionFromAfsFmgLongNw(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo);
Sint32 ADXF_LoadPtNwEx(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo, void *tmpbuf, Sint32 tbsize);
Sint32 ADXF_LoadPtFromAfsNwEx(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo, void *tmpbuf,
                              Sint32 tbsize);
Sint32 ADXF_LoadPtFmgLongNwEx(Sint32 ptid, Char8 *fname, void *dir, void *ptinfo, void *tmpbuf, Sint32 tbsize);
Sint32 ADXF_LoadPtFromAfsFmgLongNwEx(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, void *ptinfo, void *tmpbuf,
                                     Sint32 tbsize);
void ADXF_StopPtLd(void);
Sint32 ADXF_GetPtStat(Sint32 ptid);
Sint32 ADXF_GetPtStatEx(Sint32 ptid);
Sint32 ADXF_GetPtinfoSize(Sint32 ptid);
ADXF ADXF_Open(Char8 *fname, void *atr);
ADXF ADXF_OpenAfs(Sint32 ptid, Sint32 flid);
void ADXF_Close(ADXF adxf);
void ADXF_CloseAll(void);
Sint32 ADXF_ReadSj32(ADXF adxf, Sint32 nsct, SJ sj);
Sint32 ADXF_ReadSj(ADXF adxf, Sint32 nsct, SJ sj);
Sint32 ADXF_ReadNw32(ADXF adxf, Sint32 nsct, void *buf);
Sint32 ADXF_ReadNw(ADXF adxf, Sint32 nsct, void *buf);
Sint32 ADXF_Stop(ADXF adxf);
Sint32 ADXF_StopNw(ADXF adxf);
void ADXF_ExecServer(void);
Sint32 ADXF_Seek(ADXF adxf, Sint32 pos, Sint32 type);
Sint32 ADXF_Tell(ADXF adxf);
Sint32 ADXF_GetFsizeSct(ADXF adxf);
Sint32 ADXF_GetFsizeByte(ADXF adxf);
Sint32 ADXF_GetNumReqSct(ADXF adxf, Sint32 *seekpos);
Sint32 ADXF_GetNumReadSct(ADXF adxf);
Sint32 ADXF_GetStat(ADXF adxf);
Sint32 ADXF_GetFnameRange(Sint32 ptid, Sint32 flid, Char8 *fname, Sint32 *ofst, Sint32 *fnsct);
Sint32 ADXF_GetFnameRangeEx(Sint32 ptid, Sint32 flid, Char8 *fname, void **dir, Sint32 *ofst, Sint32 *fnsct);
Char8 *ADXF_GetFnameFromPt(Sint32 ptid);
void ADXF_SetReqRdSct(ADXF adxf, Sint32 nsct);
Sint32 ADXF_GetStatRead(ADXF adxf);
Sint32 ADXF_GetFileSize(Char8 *fname);

/* the library's own */
#define ADXF_CMD_HSTRY_MAX 16
#define ADXF_CMD_MAX 16

enum {
    ADXF_CMD_OPEN = 1,
    ADXF_CMD_OPEN_AFS = 2,
    ADXF_CMD_CLOSE = 3,
    ADXF_CMD_READ_NW32 = 4,
    ADXF_CMD_STOP = 5,
    ADXF_CMD_SEEK = 6,
    ADXF_CMD_STOP_NW = 7,
};

/* a call, as the history keeps it */
typedef struct {
    Uint8 cmdid;
    Uint8 fg; /* 0 on entry, 1 on return */
    Uint16 ncall;
    Sint32 prm[3];
} ADXF_CMD_HSTRY;

extern Char8 *volatile adxf_build;
extern Sint32 adxf_init_cnt;
extern ADXF_OBJ adxf_obj[ADXF_OBJ_MAX];
extern ADXF_PTINFO *adxf_ptinfo[ADXF_PART_MAX];
extern Sint32 adxf_ocbi_fg;
extern ADXF_CMD_HSTRY adxf_cmd_hstry[ADXF_CMD_HSTRY_MAX];
extern Uint16 adxf_cmd_ncall[ADXF_CMD_MAX];
extern Sint32 adxf_hstry_no;
extern Sint32 adxf_flno;
extern ADXF adxf_ldptnw_hn;
extern Sint32 adxf_ldptnw_ptid;

void adxf_SetCmdHstry(Sint32 cmdid, Sint32 fg, Sint32 prm1, Sint32 prm2, Sint32 prm3);
void adxf_wait_1ms(void);
Sint32 adxf_ChkPrmPt(Sint32 ptid, void *ptinfo);
Sint32 adxf_LoadPtBothNw(Sint32 ptid, Sint32 afs_ptid, Sint32 afs_flid, Char8 *fname, void *dir, void *ptinfo,
                         void *tmpbuf, Sint32 tbsize, Sint32 fmglong);
void adxf_CloseLdptnwHn(void);
ADXF adxf_AllocAdxFs(void);
ADXF adxf_CreateAdxFs(void);
Sint32 adxf_SetFileInfoEx(ADXF adxf, Char8 *fname, void *dir);
Sint32 adxf_SetAfsFileInfo(ADXF adxf, Sint32 ptid, Sint32 flid);
void adxf_CloseSjStm(ADXF adxf);
Sint32 adxf_read_sj32(ADXF adxf, Sint32 nsct, SJ sj);
void adxf_ExecOne(ADXF adxf);
Sint32 adxf_ChkPrmGfr(Sint32 ptid, Sint32 flid);

#endif
