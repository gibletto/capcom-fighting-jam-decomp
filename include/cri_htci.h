/* CRI HTCI: CVFS's device for files on the host PC ("host:" names), read through SRD with the IOP's file calls.
   A file list cache keeps the listed files' descriptors and sizes so opening them needs no sceOpen. */
#ifndef CRI_HTCI_H
#define CRI_HTCI_H

#include "cri_cvfs.h"
#include "cri_srd.h"
#include "cri_xpt.h"

#define HTCI_MAX_OBJ 13
#define HTCI_SCT_LEN 2048
#define HTCI_FNAME_MAX 297
#define HTCI_ROOT_DIR_MAX 257
#define HTCI_HEAD_NAME_MAX 33
#define HTCI_STOPTR_TIMEOUT 0x63FFF6 /* htCiStopTr's polls */

/* htg_ci_dbg_out_lv: 0 prints everything, 2 nothing */
#define HTCI_DBG_OUT_ALL 0
#define HTCI_DBG_OUT_NONE 2

/* htCiSetOpenMode's modes */
#define HTCI_OPEN_ASYNC 0
#define HTCI_OPEN_SYNC 1

/* a listed file, opened in advance; 8-aligned, so htCiOpen clears one with a doubleword store */
typedef struct {
    Sint32 fd;
    Sint32 fsize;
} __attribute__((aligned(8))) HTCI_FINF;

/* a handle: an open file, read a request at a time through an SRD */
typedef struct _htci_obj {
    Sint8 used;
    Sint8 fcache; /* found in the file list cache */
    Sint8 stat;   /* CVFS_STAT_* */
    Uint64 fsize;
    Sint32 fsctsize; /* in sectors */
    Sint32 exec;     /* sceIoctl's SCE_FS_EXECUTING answer */
    Sint32 fd;
    Sint32 skpos; /* in sectors */
    void *rdadr;
    Sint32 rqsct; /* the request's sectors */
    Sint32 trsct; /* the sectors read */
    SRD srd;
} HTCI_OBJ;

typedef HTCI_OBJ *HTCI;

extern Sint32 htg_ci_open_mode;
extern Sint32 htg_ci_dbg_out_lv;
extern Char8 htg_ci_root_dir[HTCI_ROOT_DIR_MAX];
extern Char8 htg_ci_head_name[HTCI_HEAD_NAME_MAX];

void htCiSetFileSystem64(Sint32 sw);
Sint32 htCiGetFileSystem64(void);
void htCiSetLockHost(Sint32 sw);
Sint32 htCiGetLockHost(void);
CVFS_DEVIF *htCiGetInterface(void);
void htci_wait(void);
void htci_call_errfn(void *obj, Char8 *msg);
Sint32 htci_is_exec_hn(void);
Sint32 htci_is_exec_hn_one(HTCI htci);
void htci_zero_padding(HTCI htci);
void htCiExecHndl(HTCI htci);
void htCiExecServer(void);
void htCiEntryErrFunc(CVFS_ERRFN func, void *obj);
Sint32 htCiIsExistFile(Char8 *fname);
Sint32 htCiGetFileSize(Char8 *fname);
Sint64 htCiGetFileSize64(Char8 *fname);
Sint64 htci_get_fsize_opened(Sint32 fd);
HTCI htci_alloc(void);
void htci_free(HTCI htci);
HTCI htCiOpen(Char8 *fname, void *dir, Sint32 rw);
void htCiClose(HTCI htci);
Sint32 htCiSeek(HTCI htci, Sint32 ofst, Sint32 whence);
Sint32 htCiTell(HTCI htci);
Sint32 htCiReqRd(HTCI htci, Sint32 nsct, void *buf);
void htCiStopTr(HTCI htci);
Sint32 htCiGetStat(HTCI htci);
Sint32 htCiGetSctLen(HTCI htci);
Sint32 htCiGetNumTr(HTCI htci);
Sint64 htci_get_filesize64(Char8 *fname);
Sint32 htci_getnumtr_upper(HTCI htci);
Sint32 htci_getnumtr_lower(HTCI htci);
Sint32 htci_filesize_upper(Char8 *fname);
Sint32 htci_filesize_lower(Char8 *fname);
Sint32 htCiOptFn1(void *obj, Sint32 cmd, void *arg1, void *arg2);

Sint32 htci_is_inc_colon(Char8 *fname);
Sint32 htci_is_bgn_host(Char8 *fname);
void htci_conv_fname(Char8 *fname, Char8 *out);
Sint32 htci_load_flist(Char8 *fname, void *rbuf);
void htci_init_flist(void);
void htci_get_finf(Char8 *fname, HTCI_FINF *finf);
Sint32 htCiLoadFcache(Char8 *fname, void *buf, Uint32 size, Sint32 flen);
Sint32 htCiIsExistFcache(Char8 *fname);
void htCiSetOpenMode(Sint32 mode);
void htCiSetRootDir(Char8 *dir);
Char8 *htCiGetRootDir(void);
void htCiSetAccessName(Char8 *name);
Char8 *htCiGetAccessName(void);
Sint32 htci_get_opmode(void);
void htCiSetOutputDebugLevel(Sint32 lv);
Sint32 htCiGetOutputDebugLevel(void);

#endif
