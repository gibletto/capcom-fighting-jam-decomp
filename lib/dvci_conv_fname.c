/* CRI DVCI: file names (the root directory, the ";1" version suffix) and the file list cache, which
   dvCiLoadFcache reads from the disc (or the host) and dvCiSetFcache takes from memory, so opening a listed file
   needs no search of the disc. */
#include "cri_dvci.h"
#include "cri_htci.h"
#include "cri_srd.h"
#include "eekernel.h"
#include "libcdvd.h"
#include "stddef.h"
#include "string.h"

#define DVCI_RBUF_SIZE 0x1000 /* the file list file's first two sectors */
#define DVCI_FLIST_NSCT 2

/* the cached file list: nmax entries, then as many names of flen + 1 bytes */
typedef struct {
    void *buf;
    Sint32 nfile; /* entries in use */
    Sint32 nmax;
    Sint32 flen;
} DVCI_FLIST;

static DVCI_FLIST dvg_flist_tbl = {0};
sceCdRMode dvg_ci_cdrmode = {0};
Sint32 dvg_ci_rdmode = DVCI_RDMODE_ASYNC;
Sint32 dvg_ci_dbg_out_lv = DVCI_DBG_OUT_ALL;

static Char8 dvg_rbuf[DVCI_RBUF_SIZE];

/* the full name on the disc: the root directory, a separator, the name and ";1", in capitals with '\' */
void dvci_conv_fname(Char8 *fname, Char8 *out)
{
    strcpy(out, dvg_ci_root_dir);
    if (fname[0] != '/' && fname[0] != '\\') {
        strcat(out, "\\");
    }
    strcat(out, fname);
    if (strcmp(out + strlen(out) - 2, ";1") != 0) {
        strcat(out, ";1");
    }
    dvci_to_large_to_yen(out);
}

/* a character as names compare: capitals, '\' as '/' */
static Sint8 conv_cmp(Sint8 c)
{
    Sint8 u;

    u = c;
    if (c >= 'a' && c <= 'z') {
        u = c - ('a' - 'A');
    }
    if (c == '\\') {
        u = '/';
    }
    return u;
}

static Sint32 dvci_charicmp(Sint8 c1, Sint8 c2)
{
    Sint32 ret = 0;

    if (conv_cmp(c1) != conv_cmp(c2)) {
        ret = -1;
    }
    return ret;
}

static Sint32 dvci_stricmp(Char8 *s1, Char8 *s2)
{
    Sint32 len;
    Sint32 i;

    len = strlen(s1);
    if (len != strlen(s2)) {
        return -1;
    }
    for (i = 0; i < len; i++) {
        if (dvci_charicmp(s1[i], s2[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

/* copies the text's lines, at most num of them, into the list's names; the first list analysed becomes the
   cached one */
static Sint32 analysis_flist(void *buf, Char8 *text, Sint32 size, Sint32 num, Sint32 flen)
{
    Char8 *name;
    Sint32 len;
    Sint32 i = 0;
    Sint32 top = 0;
    Sint32 n = 0;
    DVCI_FENT *ent = buf;

    while (text[i] != '\0') {
        if (text[i] == '\n' || text[i] == '\0') {
            if (text[i + 1] == '\n' || text[i + 1] == '\0') {
                i++;
            }
            len = i - top;
            if (text[i - 1] == '\n' || text[i - 1] == '\r') {
                text[i - 1] = '\0';
            }
            if (text[i - 2] == '\n' || text[i - 2] == '\r') {
                text[i - 2] = '\0';
            }
            name = (Char8 *)&ent[num] + n * (flen + 1);
            memcpy(name, &text[top], len);
            dvci_to_large_to_yen(name);
            if (name[len - 1] != '\0') {
                name[len] = '\0';
            }
            top = i + 1;
            n++;
            if (n == num) {
                break;
            }
        }
        i++;
        if (i > size) {
            break;
        }
    }
    if (dvg_flist_tbl.buf == NULL) {
        dvg_flist_tbl.buf = buf;
        dvg_flist_tbl.nfile = n;
        dvg_flist_tbl.nmax = num;
        dvg_flist_tbl.flen = flen;
    }
    return n;
}

/* reads the file list file's start into rbuf; "HST:" names one on the host */
static Sint32 load_flist(Char8 *fname, void *rbuf)
{
    sceCdlFILE fp;
    sceCdRMode mode;
    Char8 head[5];

    memcpy(head, fname, sizeof(head));
    head[4] = '\0';
    if (strcasecmp(head, "HST:") == 0) {
        return htci_load_flist(fname + 4, rbuf);
    }
    memset(dvg_fpath, 0, sizeof(dvg_fpath));
    dvci_conv_fname(fname, dvg_fpath);
    SRD_SetHistory(0x9000);
    while (sceCdSync(1) == 1) {
    }
    SRD_SetHistory(0x9001);
    SRD_SetHistory(0x9100);
    if (dvCiCdSearchFile(&fp, dvg_fpath) == 0) {
        SRD_SetHistory(0x9101);
        return 0;
    }
    SRD_SetHistory(0x9102);
    mode.trycount = 0;
    mode.spindlctrl = SCECdSpinNom;
    mode.datapattern = 0;
    mode.pad = 0;
    SRD_SetHistory(0x9200);
    if (sceCdRead(fp.lsn, DVCI_FLIST_NSCT, rbuf, &mode) == 0) {
        SRD_SetHistory(0x9201);
        return 0;
    }
    SRD_SetHistory(0x9202);
    SRD_SetHistory(0x9300);
    while (sceCdSync(1) == 1) {
    }
    SRD_SetHistory(0x9301);
    return 1;
}

/* looks each listed name up on the disc and fills its entry; returns how many were found */
static Sint32 search_fstate(void *buf, Sint32 num)
{
    sceCdlFILE fp;
    Sint32 nerr = 0;
    Sint32 i;
    Sint32 nfound = 0;
    DVCI_FENT *ent = buf;
    Char8 *top = buf;
    Char8 *name;

    for (i = 0; i < num; i++) {
        name = &top[dvg_flist_tbl.nmax * sizeof(DVCI_FENT) + i * (dvg_flist_tbl.flen + 1)];
        if (name[0] == '\0') {
            continue;
        }
        dvci_conv_fname(name, dvg_fpath);
        SRD_SetHistory(0x9400);
        while (sceCdSync(1) == 1) {
        }
        SRD_SetHistory(0x9401);
        SRD_SetHistory(0x9500);
        if (dvCiCdSearchFile(&fp, dvg_fpath) == 1) {
            SRD_SetHistory(0x9501);
            nfound++;
            ent[i].lsn = fp.lsn;
            ent[i].size = fp.size;
            if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
                scePrintf("DVCI: \"%s\" found.\n", name);
            }
        } else {
            SRD_SetHistory(0x9502);
            if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
                scePrintf("DVCI: \"%s\" Not found.\n", name);
            }
            nerr++;
        }
    }
    if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
        scePrintf("DVCI: Total %d files.\n", nfound);
    }
    if (nerr > 0 && dvg_ci_dbg_out_lv != DVCI_DBG_OUT_NONE) {
        scePrintf("DVCI: Warning, Can't load all cache file.%c", '\n');
    }
    return nfound;
}

static void get_fp_from_fname(sceCdlFILE *fp, Char8 *fname, void *buf, Sint32 num)
{
    Sint32 i;
    DVCI_FENT *ent = buf;
    Char8 *top = buf;

    for (i = 0; i < num; i++) {
        if (dvci_stricmp(fname, &top[dvg_flist_tbl.nmax * sizeof(DVCI_FENT) + i * (dvg_flist_tbl.flen + 1)]) == 0) {
            fp->lsn = ent[i].lsn;
            fp->size = ent[i].size;
            return;
        }
    }
    fp->lsn = 0;
    fp->size = 0;
}

void dvci_init_flist(void)
{
    memset(&dvg_flist_tbl, 0, sizeof(dvg_flist_tbl));
}

/* the file's place from the file list (a size of 0 when it isn't listed); "DVD-ROM" opens the whole disc, for
   which it returns 1 */
Sint32 dvci_get_fstate(Char8 *fname, sceCdlFILE *fp)
{
    if (strcmp("DVD-ROM", fname) == 0) {
        fp->lsn = 0;
        fp->size = -1;
        if (dvg_ci_dbg_out_lv != DVCI_DBG_OUT_NONE) {
            scePrintf("DVCI: CD/DVD-ROM Image opened%c\n", '.');
        }
        return 1;
    }
    fp->lsn = 0;
    fp->size = 0;
    if (dvg_flist_tbl.buf != NULL) {
        get_fp_from_fname(fp, fname, dvg_flist_tbl.buf, dvg_flist_tbl.nfile);
    }
    return 0;
}

/* reads the file list file fname into buf as entries of names up to flen long; returns the bytes used */
Sint32 dvCiLoadFcache(Char8 *fname, void *buf, Uint32 size, Sint32 flen)
{
    Sint32 n;

    memset(dvg_rbuf, 0, sizeof(dvg_rbuf));
    if (dvg_flist_tbl.buf != NULL) {
        dvci_init_flist();
    }
    if (fname == NULL || buf == NULL || size == 0) {
        dvci_init_flist();
    }
    if (fname == NULL) {
        return 0;
    }
    if (buf == NULL) {
        if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
            scePrintf("DVCI: Invalidate filelist buffer pointer.\r\n", 0);
        }
        return 0;
    }
    if (size == 0) {
        if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
            scePrintf("DVCI: Invalidate filelist buffer size.\r\n", 0);
        }
        return 0;
    }
    memset(buf, 0, size);
    if (load_flist(fname, dvg_rbuf) == 0) {
        if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
            scePrintf("DVCI: Can't read filelist file.(%s)\n", fname);
        }
        dvci_call_errfn(NULL, "E0111501:can't read filelist.(dvCiLoadDirInfo)");
        return 0;
    }
    n = analysis_flist(buf, dvg_rbuf, sizeof(dvg_rbuf), size / (sizeof(DVCI_FENT) + flen + 1), flen);
    n = search_fstate(buf, n);
    return size / (sizeof(DVCI_FENT) + flen + 1) * sizeof(DVCI_FENT) + n * (flen + 1);
}

/* the same from a file list already in memory: text, tsize bytes long */
Sint32 dvCiSetFcache(Char8 *text, Sint32 tsize, void *buf, Uint32 size, Sint32 flen)
{
    Sint32 n;

    memset(dvg_rbuf, 0, sizeof(dvg_rbuf));
    if (dvg_flist_tbl.buf != NULL) {
        dvci_init_flist();
    }
    if (text == NULL || buf == NULL || tsize == 0 || size == 0) {
        dvci_init_flist();
    }
    if (text == NULL) {
        return 0;
    }
    if (buf == NULL) {
        if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
            scePrintf("DVCI: Invalidate filelist buffer pointer.\r\n", 0);
        }
        return 0;
    }
    if (tsize == 0 || size == 0) {
        if (dvg_ci_dbg_out_lv == DVCI_DBG_OUT_ALL) {
            scePrintf("DVCI: Invalidate filelist buffer size.\r\n", 0);
        }
        return 0;
    }
    n = analysis_flist(buf, text, tsize, size / (sizeof(DVCI_FENT) + flen + 1), flen);
    n = search_fstate(buf, n);
    return size / (sizeof(DVCI_FENT) + flen + 1) * sizeof(DVCI_FENT) + n * (flen + 1);
}

Sint32 dvCiIsExistFcache(Char8 *fname)
{
    sceCdlFILE fp;

    dvci_get_fstate(fname, &fp);
    return fp.lsn != 0;
}

void dvCiSetRdMode(Sint32 trycount, Sint32 spindlctrl, Sint32 datapattern, Sint32 rdmode)
{
    dvg_ci_cdrmode.trycount = trycount;
    dvg_ci_cdrmode.spindlctrl = spindlctrl;
    dvg_ci_cdrmode.datapattern = datapattern;
    dvg_ci_rdmode = rdmode;
}

/* the directory names are taken from, kept with a leading '\' and no trailing one; NULL is the disc's root */
void dvCiSetRootDir(Char8 *dir)
{
    Sint32 len;

    if (dir == NULL) {
        dvg_ci_root_dir[0] = '\0';
        return;
    }
    if (dir[0] != '/' && dir[0] != '\\') {
        strcpy(dvg_ci_root_dir, "\\");
    } else {
        dvg_ci_root_dir[0] = '\0';
    }
    strcat(dvg_ci_root_dir, dir);
    len = strlen(dir);
    if (dir[len - 1] == '/' || dir[len - 1] == '\\') {
        dvg_ci_root_dir[strlen(dvg_ci_root_dir) - 1] = '\0';
    }
}

Char8 *dvCiGetRootDir(void)
{
    return dvg_ci_root_dir;
}

void dvCiSetSeekPos(Sint32 pos)
{
    SRD_SetDvdSeekPos(pos);
}

Char8 dvg_ci_root_dir[DVCI_ROOT_DIR_MAX] = {0};
Char8 dvg_fpath[DVCI_FPATH_MAX] = {0};
