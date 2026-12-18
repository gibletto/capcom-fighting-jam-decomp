/* CRI HTCI: host file names ("host:" and the root directory before a name without a device) and the file list
   cache, whose listed files htCiLoadFcache opens in advance. */
#include "cri_htci.h"
#include "cri_srd.h"
#include "eekernel.h"
#include "sifdev.h"
#include "stddef.h"
#include "string.h"

#define HTCI_RBUF_SIZE 0x1000 /* the most of a file list file read */
#define HTCI_FPATH_MAX 256
#define HTCI_COLON_SEARCH 16 /* how far into a name htci_is_inc_colon looks */
#define HTCI_FCACHE_MAX 13   /* the most files the cache opens */

/* the cached file list: nmax entries, then as many names of flen + 1 bytes */
typedef struct {
    void *buf;
    Sint32 nfile; /* entries in use */
    Sint32 nmax;
    Sint32 flen;
} HTCI_FLIST;

static HTCI_FLIST htg_flist_tbl = {0};
Sint32 htg_ci_open_mode = SCE_RDONLY | SCE_NOWAIT;
Sint32 htg_ci_dbg_out_lv = HTCI_DBG_OUT_ALL;

static Char8 htg_rbuf[HTCI_RBUF_SIZE];

/* whether a device name ends the name's start */
Sint32 htci_is_inc_colon(Char8 *fname)
{
    Uint32 i;
    Uint32 len;

    len = strlen(fname);
    if (len > HTCI_COLON_SEARCH) {
        len = HTCI_COLON_SEARCH;
    }
    for (i = 0; i < len; i++) {
        if (fname[i] == ':') {
            return 1;
        }
    }
    return 0;
}

Sint32 htci_is_bgn_host(Char8 *fname)
{
    Char8 head[6];

    memset(head, 0, sizeof(head));
    memcpy(head, fname, 4);
    head[5] = '\0';
    return strcmp(head, "host") == 0;
}

/* the full name: the access name if fname has no device, the root directory before a "host" name's file,
   and '/' for '\' */
void htci_conv_fname(Char8 *fname, Char8 *out)
{
    Sint32 i;
    Sint32 len;
    Char8 last;

    out[0] = '\0';
    if (htci_is_inc_colon(fname) == 0) {
        strcpy(out, htg_ci_head_name);
    }
    if (htci_is_bgn_host(out) == 1) {
        strcat(out, htg_ci_root_dir);
        last = htg_ci_root_dir[strlen(htg_ci_root_dir) - 1];
        if (last != '\\' && last != '/' && last != '\0' && fname[0] != '\\' && fname[0] != '/') {
            strcat(out, "/");
        }
    }
    strcat(out, fname);
    len = strlen(out);
    for (i = 0; i < len; i++) {
        if (out[i] == '\\') {
            out[i] = '/';
        }
    }
}

/* a character as names compare: '\' as '/' */
static Sint8 conv_cmp(Sint8 c)
{
    Sint8 u;

    u = c;
    if (c == '\\') {
        u = '/';
    }
    return u;
}

static Sint32 htci_charicmp(Sint8 c1, Sint8 c2)
{
    Sint32 ret = 0;

    if (conv_cmp(c1) != conv_cmp(c2)) {
        ret = -1;
    }
    return ret;
}

static Sint32 htci_stricmp(Char8 *s1, Char8 *s2)
{
    Sint32 len;
    Sint32 i;

    len = strlen(s1);
    if (len != strlen(s2)) {
        return -1;
    }
    for (i = 0; i < len; i++) {
        if (htci_charicmp(s1[i], s2[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

/* copies the text's lines, at most num of them, into the list's names; the first list analysed becomes the
   cached one */
static Sint32 analysis_flist(void *buf, Char8 *text, Sint32 num, Sint32 flen)
{
    Char8 *name;
    Sint32 len;
    Sint32 i = 0;
    Sint32 top = 0;
    Sint32 n = 0;
    HTCI_FINF *ent = buf;

    while (text[i] != '\0') {
        if (text[i] == '\\') {
            text[i] = '/';
        }
        if (text[i] == '\n' || text[i] == '\r' || text[i] == '\0') {
            if (text[i + 1] == '\n' || text[i + 1] == '\r' || text[i + 1] == '\0') {
                i++;
            }
            len = i - top;
            if (text[i - 1] == '\n' || text[i - 1] == '\r') {
                text[i - 1] = '\0';
            }
            name = &((Char8 *)buf)[num * sizeof(HTCI_FINF) + n * (flen + 1)];
            memcpy(name, &text[top], len);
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
    }
    if (htg_flist_tbl.buf == NULL) {
        htg_flist_tbl.buf = buf;
        htg_flist_tbl.nfile = n;
        htg_flist_tbl.nmax = num;
        htg_flist_tbl.flen = flen;
    }
    return n;
}

/* reads the file list file's start, up to HTCI_RBUF_SIZE bytes, into rbuf */
Sint32 htci_load_flist(Char8 *fname, void *rbuf)
{
    Char8 path[HTCI_FPATH_MAX];
    Sint32 fd;
    Sint64 size;
    Sint32 ret;

    memset(path, 0, sizeof(path));
    htci_conv_fname(fname, path);
    SRD_SetHistory(0x6000);
    fd = SRD_SceOpen(path, SCE_RDONLY);
    SRD_SetHistory(0x6001);
    if (fd < 0) {
        return 0;
    }
    SRD_SetHistory(0x6100);
    size = SRD_SceLseek(fd, 0, SCE_SEEK_END);
    SRD_SetHistory(0x6101);
    if (size < 0) {
        return 0;
    }
    SRD_SetHistory(0x6200);
    ret = SRD_SceLseek(fd, 0, SCE_SEEK_SET);
    SRD_SetHistory(0x6201);
    if (ret < 0) {
        return 0;
    }
    if (size > HTCI_RBUF_SIZE) {
        size = HTCI_RBUF_SIZE;
    }
    SRD_SetHistory(0x6300);
    ret = SRD_SceRead(fd, rbuf, size);
    SRD_SetHistory(0x6301);
    if (ret < 0) {
        SRD_SetHistory(0x6500);
        SRD_SceClose(fd);
        SRD_SetHistory(0x6501);
        return 0;
    }
    SRD_SetHistory(0x6400);
    SRD_SceClose(fd);
    SRD_SetHistory(0x6401);
    return 1;
}

/* opens the listed files, keeping each one's descriptor and size; returns how many opened */
static Sint32 open_file_all(void *buf, Sint32 num)
{
    Char8 path[HTCI_FPATH_MAX];
    Sint32 i;
    Sint32 nopen = 0;
    Sint32 nerr = 0;
    Sint32 fd;
    Char8 *name;
    HTCI_FINF *ent = buf;

    memset(path, 0, sizeof(path));
    if (num > HTCI_FCACHE_MAX) {
        num = HTCI_FCACHE_MAX;
    }
    for (i = 0; i < num; i++) {
        name = &((Char8 *)buf)[htg_flist_tbl.nmax * sizeof(HTCI_FINF) + i * (htg_flist_tbl.flen + 1)];
        htci_conv_fname(name, path);
        if (name[0] == '\0') {
            continue;
        }
        SRD_SetHistory(0x6600);
        fd = SRD_SceOpen(path, SCE_RDONLY);
        SRD_SetHistory(0x6601);
        if (fd < 0) {
            if (htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
                scePrintf("HTCI: \"%s\" can't Open.(sceOpen)\n", path);
            }
            nerr++;
            continue;
        }
        ent[i].fd = fd;
        nopen++;
        ent[i].fsize = htci_get_fsize_opened(fd);
        if (htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
            scePrintf("HTCI: \"%s\" Opened.(sceOpen)\n", name);
        }
        SRD_SetHistory(0x6800);
        SRD_SceClose(fd);
        SRD_SetHistory(0x6801);
        SRD_SetHistory(0x6700);
        SRD_SceOpen(path, htg_ci_open_mode);
        SRD_SetHistory(0x6701);
    }
    if (htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
        scePrintf("HTCI: Total %d files.\n", nopen);
    }
    if (nerr > 0 && htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
        scePrintf("HTCI: Error, Can't load all cache file.%c", '\n');
    }
    return nopen;
}

/* closes the cached files and forgets the list */
static Sint32 close_file_all(void)
{
    Char8 path[HTCI_FPATH_MAX];
    Uint32 i;
    Sint32 nclose = 0;
    Sint32 ret;
    void *buf;
    Uint32 nfile;
    Char8 *name;
    HTCI_FINF *ent;

    buf = htg_flist_tbl.buf;
    if (buf == NULL) {
        return 0;
    }
    nfile = htg_flist_tbl.nfile;
    ent = buf;
    for (i = 0; i < nfile; i++) {
        name = &((Char8 *)buf)[htg_flist_tbl.nmax * sizeof(HTCI_FINF) + i * (htg_flist_tbl.flen + 1)];
        htci_conv_fname(name, path);
        if (name[0] == '\0') {
            continue;
        }
        SRD_SetHistory(0x6900);
        ret = SRD_SceClose(ent[i].fd);
        SRD_SetHistory(0x6901);
        if (ret < 0) {
            if (htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
                scePrintf("HTCI: \"%s\" can't Close.(sceClose)\n", path);
            }
        } else {
            nclose++;
            if (htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
                scePrintf("HTCI: \"%s\" Closed.(sceClose)\n", path);
            }
        }
    }
    if (htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
        scePrintf("HTCI: Total %d files\n", nclose);
    }
    htci_init_flist();
    return 1;
}

static void get_fstate(HTCI_FINF *finf, Char8 *fname, void *buf, Sint32 num)
{
    Sint32 i;
    HTCI_FINF *ent = buf;

    for (i = 0; i < num; i++) {
        if (htci_stricmp(fname, &((Char8 *)buf)[htg_flist_tbl.nmax * sizeof(HTCI_FINF) + i * (htg_flist_tbl.flen + 1)]) == 0) {
            finf->fd = ent[i].fd;
            finf->fsize = ent[i].fsize;
            return;
        }
    }
    finf->fd = 0;
    finf->fsize = 0;
}

void htci_init_flist(void)
{
    memset(&htg_flist_tbl, 0, sizeof(htg_flist_tbl));
}

/* the file's cache entry; a size of 0 when it isn't listed */
void htci_get_finf(Char8 *fname, HTCI_FINF *finf)
{
    finf->fd = 0;
    finf->fsize = 0;
    if (htg_flist_tbl.buf != NULL) {
        get_fstate(finf, fname, htg_flist_tbl.buf, htg_flist_tbl.nfile);
    }
}

/* reads the file list file fname into buf as entries of names up to flen long and opens the files; returns the
   bytes used */
Sint32 htCiLoadFcache(Char8 *fname, void *buf, Uint32 size, Sint32 flen)
{
    Sint32 n;

    memset(htg_rbuf, 0, sizeof(htg_rbuf));
    if (htg_flist_tbl.buf == NULL) {
        htci_init_flist();
    }
    close_file_all();
    if (fname == NULL) {
        return 0;
    }
    if (buf == NULL) {
        if (htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
            scePrintf("HTCI: Invalidate filelist buffer pointer.\r\n", 0);
        }
        return 0;
    }
    if (size == 0) {
        if (htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
            scePrintf("HTCI: Invalidate filelist buffer size.\r\n", 0);
        }
        return 0;
    }
    memset(buf, 0, size);
    if (htci_load_flist(fname, htg_rbuf) == 0) {
        if (htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
            scePrintf("HTCI: Can't read filelist file.(%s)\n", fname);
        }
        htci_call_errfn(NULL, "E0111501:can't read filelist.(htCiLoadDirInfo)");
        return 0;
    }
    n = analysis_flist(buf, htg_rbuf, size / (flen + 1 + sizeof(HTCI_FINF)), flen);
    n = open_file_all(buf, n);
    return size / (flen + 1 + sizeof(HTCI_FINF)) * sizeof(HTCI_FINF) + n * (flen + 1);
}

Sint32 htCiIsExistFcache(Char8 *fname)
{
    HTCI_FINF finf;

    htci_get_finf(fname, &finf);
    return finf.fsize != 0;
}

/* HTCI_OPEN_SYNC opens files to be read with waiting calls, anything else with SCE_NOWAIT ones */
void htCiSetOpenMode(Sint32 mode)
{
    switch (mode) {
    case HTCI_OPEN_SYNC:
        htg_ci_open_mode = SCE_RDONLY;
        break;
    case HTCI_OPEN_ASYNC:
    default:
        htg_ci_open_mode = SCE_RDONLY | SCE_NOWAIT;
        break;
    }
}

/* the directory "host" names are taken from; NULL is the host's current one. (The "/" set first is then
   overwritten: the directory is kept as given.) */
void htCiSetRootDir(Char8 *dir)
{
    if (dir == NULL) {
        htg_ci_root_dir[0] = '\0';
        return;
    }
    if (dir[0] != '/' && dir[0] != '\\') {
        strcpy(htg_ci_root_dir, "/");
    } else {
        htg_ci_root_dir[0] = '\0';
    }
    strcpy(htg_ci_root_dir, dir);
}

Char8 *htCiGetRootDir(void)
{
    return htg_ci_root_dir;
}

/* the device put before a name without one; NULL is "host:" */
void htCiSetAccessName(Char8 *name)
{
    if (name == NULL) {
        strcpy(htg_ci_head_name, "host:");
        return;
    }
    strcpy(htg_ci_head_name, name);
}

Char8 *htCiGetAccessName(void)
{
    return htg_ci_head_name;
}

Sint32 htci_get_opmode(void)
{
    return htg_ci_open_mode;
}

void htCiSetOutputDebugLevel(Sint32 lv)
{
    htg_ci_dbg_out_lv = lv;
}

Sint32 htCiGetOutputDebugLevel(void)
{
    return htg_ci_dbg_out_lv;
}

Char8 htg_ci_root_dir[HTCI_ROOT_DIR_MAX] = {0};
Char8 htg_ci_head_name[HTCI_HEAD_NAME_MAX] = {0};
