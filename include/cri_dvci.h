/* CRI DVCI: CVFS's device for files on the DVD, found by name with sceCdLayerSearchFile or from a file list
   cached by dvCiLoadFcache, and read through SRD. */
#ifndef CRI_DVCI_H
#define CRI_DVCI_H

#include "cri_cvfs.h"
#include "cri_srd.h"
#include "cri_xpt.h"
#include "libcdvd.h"

#define DVCI_FNAME_MAX 297   /* a converted file name's buffer */
#define DVCI_ROOT_DIR_MAX 257
#define DVCI_FPATH_MAX 128

/* dvg_ci_dbg_out_lv: 0 prints everything, 1 only the warnings, 2 nothing */
#define DVCI_DBG_OUT_ALL 0
#define DVCI_DBG_OUT_NONE 2

/* dvg_ci_rdmode: whether dvCiReqRd waits for its read */
#define DVCI_RDMODE_ASYNC 0
#define DVCI_RDMODE_SYNC 1

#define DVCI_MAX_OBJ 40
#define DVCI_SCT_LEN 2048
#define DVCI_STOPTR_TIMEOUT 0x9FFFF /* dvCiStopTr's polls, about 10 seconds */

/* a handle: an open file, read a request at a time through an SRD */
typedef struct _dvci_obj {
    Sint8 used;
    Sint8 fcache; /* found in the file list cache */
    Sint8 stat;   /* CVFS_STAT_* */
    Sint32 fsize;
    Sint32 fsctsize; /* in sectors */
    Sint32 skpos;    /* in sectors */
    Sint32 rqsct;    /* the request's sectors */
    Sint32 trsct;    /* the sectors read */
    void *rdadr;
    SRD srd;
    sceCdlFILE fdf;
    sceCdRMode rmode;
} DVCI_OBJ;

typedef DVCI_OBJ *DVCI;

/* a file list's entry: where a listed file is */
typedef struct {
    Uint32 lsn;
    Uint32 size;
} DVCI_FENT;

extern sceCdRMode dvg_ci_cdrmode;
extern Sint32 dvg_ci_rdmode;
extern Sint32 dvg_ci_dbg_out_lv;
extern Char8 dvg_ci_root_dir[DVCI_ROOT_DIR_MAX];
extern Char8 dvg_fpath[DVCI_FPATH_MAX];

CVFS_DEVIF *dvCiGetInterface(void);
void dvci_call_errfn(void *obj, Char8 *msg);
Sint32 dvCiCdSearchFile(sceCdlFILE *fp, Char8 *fname);
Sint32 dvci_is_exec_hn(void);
void dvCiExecHndl(DVCI dvci);
void dvCiExecServer(void);
void dvCiEntryErrFunc(CVFS_ERRFN func, void *obj);
void dvci_to_large_to_yen(Char8 *str);
Sint32 dvCiIsExistFile(Char8 *fname);
Sint32 dvCiGetFileSize(Char8 *fname);
DVCI dvCiOpen(Char8 *fname, void *dir, Sint32 rw);
void dvCiClose(DVCI dvci);
Sint32 dvCiSeek(DVCI dvci, Sint32 ofst, Sint32 whence);
Sint32 dvCiTell(DVCI dvci);
Sint32 dvCiReqRd(DVCI dvci, Sint32 nsct, void *buf);
void dvCiStopTr(DVCI dvci);
Sint32 dvCiGetStat(DVCI dvci);
Sint32 dvCiGetSctLen(DVCI dvci);
Sint32 dvCiGetNumTr(DVCI dvci);
void dvCiSetOutputDebugLevel(Sint32 lv);
Sint32 dvCiGetOutputDebugLevel(void);
void dvCiSetDvdLayer(Sint32 layer);
Sint32 dvCiGetDvdLayer(void);
Sint32 dvci_getfilesize32(Char8 *fname);
Sint32 dvci_getnumtr_upper(DVCI dvci);
Sint32 dvci_getnumtr_lower(DVCI dvci);
Sint32 dvci_filesize_upper(Char8 *fname);
Sint32 dvci_filesize_lower(Char8 *fname);
Sint32 dvCiOptFn1(void *obj, Sint32 cmd, void *arg1, void *arg2);
void dvci_free(DVCI dvci);
DVCI dvci_alloc(void);

void dvci_conv_fname(Char8 *fname, Char8 *out);
void dvci_init_flist(void);
Sint32 dvci_get_fstate(Char8 *fname, sceCdlFILE *fp);
Sint32 dvCiLoadFcache(Char8 *fname, void *buf, Uint32 size, Sint32 flen);
Sint32 dvCiSetFcache(Char8 *text, Sint32 tsize, void *buf, Uint32 size, Sint32 flen);
Sint32 dvCiIsExistFcache(Char8 *fname);
void dvCiSetRdMode(Sint32 trycount, Sint32 spindlctrl, Sint32 datapattern, Sint32 rdmode);
void dvCiSetRootDir(Char8 *dir);
Char8 *dvCiGetRootDir(void);
void dvCiSetSeekPos(Sint32 pos);

#endif
