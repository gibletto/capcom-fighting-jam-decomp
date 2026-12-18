/* The memory card actions: each runs a step a frame from McActMain until its result is set. */
/* Portions adapted from third-party AGPL-3.0 code; see NOTICE.md. */
#include "cri_adxm.h"
#include "mcsub.h"
#include "stdio.h"
#include "string.h"

static int mc_check_card(MEMCARD_WORK *mw);
static int mc_check_file(MEMCARD_WORK *mw);
static int mc_read_file(MEMCARD_WORK *mw);
static int mc_create_file(MEMCARD_WORK *mw);
static int mc_write_file(MEMCARD_WORK *mw);
static int mc_delete_dir(MEMCARD_WORK *mw);
static int mc_get_dir(MEMCARD_WORK *mw);
static void mc_act_stop(void);
static void mc_act_check(MEMCARD_WORK *mw);
static void mc_act_exist(MEMCARD_WORK *mw);
static void mc_act_load(MEMCARD_WORK *mw);
static void mc_act_save0(MEMCARD_WORK *mw);
static void mc_act_save(MEMCARD_WORK *mw);
static void mc_act_format(MEMCARD_WORK *mw);
static void mc_act_unformat(MEMCARD_WORK *mw);
static void mc_act_delete(MEMCARD_WORK *mw);
static void mc_act_remove(MEMCARD_WORK *mw);
static void mc_act_list(MEMCARD_WORK *mw);
static void day_of_week(MEMCARD_DATE *md);
static void mc_icon_sys_set(MEMCARD_WORK *mw);

/* the system save: its titles (full-width Shift-JIS), its icon.sys, three icons and the save itself */
static MEMCARD_FILE mc_file_system = {
#ifdef TARGET_JP
    "\203J\203v\203R\203\223\201@\203t\203@\203C\203e\203B\203\223\203O\201@\203W\203\203\203\200", /* CAPCOM FIGHTING JAM, in katakana */
    "\203V\203X\203e\203\200\203f\201[\203^", /* SYSTEM DATA */
#else
    "\202\142\202\140\202\157\202\142\202\156\202\154\201\100\202\145\202\150\202\146\202\147\202\163\202\150\202\155\202\146", /* CAPCOM FIGHTING */
#ifdef TARGET_EU
    "\202\151\202\201\202\215\201\100\202\162\202\170\202\162\202\163\202\144\202\154\201\100\202\143\202\140\202\163\202\140", /* Jam SYSTEM DATA */
#else
    "\202\144\202\165\202\156\202\153\202\164\202\163\202\150\202\156\202\155", /* EVOLUTION */
#endif
#endif
    0,
    0,
    0x7FFFFFFF,
    {
        { 1, "icon.sys", 0, 0x3C4 },
        { 2, "icon00.ico", 0, 0 },
        { 0, "icon00.ico", 0, 0 },
        { 0, "icon00.ico", 0, 0 },
#ifdef TARGET_JP
        { 2, "BISLPM-65794CFJSYS", 0, 0x4B0 },
#elif defined(TARGET_EU)
        { 2, "BESLES-52854CFJSYS", 0, 0x4B0 },
#else
        { 2, "BASLUS-20950CFJSYS", 0, 0x4B0 },
#endif
        { 0, 0, 0, 0 },
    },
};

static MEMCARD_FILE *mc_file_tbl[1] = { &mc_file_system };

static void (*mc_act_jmp[11])() = {
    mc_act_stop,   mc_act_check,  mc_act_exist,  mc_act_load,   mc_act_save0, mc_act_save,
    mc_act_format, mc_act_unformat, mc_act_delete, mc_act_remove, mc_act_list,
};

MEMCARD_WORK MemcardWork;
sceMcTblGetDir mc_dir;
char mc_path[64];

void MemcardInit(void)
{
    int ret;

    memset(&MemcardWork, 0, sizeof(MemcardWork));
    MemcardWork.max_port = 2;
    do {
        ret = sceMcInit();
    } while (ret < 0);
}

/* -1 while the last call runs, else 0 */
static inline int mc_sync(MEMCARD_WORK *mw)
{
    mw->cmds = 0;
    mw->rslt = 0;
    return sceMcSync(1, &mw->cmds, &mw->rslt) == 0 ? -1 : 0;
}

/* the port's card into stat and free: -1 while it runs, else the stat */
static int mc_check_card(MEMCARD_WORK *mw)
{
    int s_stat;

    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1++;
        mw->retry = 3;
    case 1:
        if (sceMcGetInfo(mw->port, 0, &mw->info_type, &mw->info_free, &mw->info_format) < 0) {
            if (--mw->retry > 0) {
                break;
            }
        no_card:
            mw->r_no_1 = 0;
            mw->stat[mw->port] = 0;
            mw->free[mw->port] = 0;
            return 0;
        }
        mw->r_no_1++;
        break;
    case 2:
        if (mc_sync(mw) < 0) {
            break;
        }
        switch (mw->rslt) {
        case 0:
            s_stat = 1;
        ps2_card:
            if (mw->info_type != 2) {
                goto no_card;
            }
            if (mw->info_format == 0) {
                goto unformatted;
            }
            mw->stat[mw->port] = s_stat;
            mw->free[mw->port] = mw->info_free;
            break;
        case -1:
            mw->new |= 1 << mw->port;
            s_stat = 2;
            goto ps2_card;
        case -2:
            if (mw->info_type != 2) {
                goto no_card;
            }
            mw->new |= 1 << mw->port;
        unformatted:
            if (--mw->retry > 0) {
            retry:
                mw->r_no_1 = 1;
                return -1;
            }
            mw->stat[mw->port] = 3;
            mw->free[mw->port] = 0x1F40;
            break;
        default:
            if (--mw->retry > 0) {
                goto retry;
            }
            goto no_card;
        }
        mw->r_no_1 = 0;
        return mw->stat[mw->port];
    }
    return -1;
}

/* path's entry into mc_dir: -1 while it runs, 0 found, 1 not, 2 no card, 3 a bad card */
static int mc_check_file(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcGetDir(mw->port, 0, mw->path, 0, 1, &mc_dir) < 0) {
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        if (mw->rslt == 1) {
            return 0;
        }
        if (mw->rslt == -5 || mw->rslt < -10) {
            return 2;
        }
        if (mw->rslt == -6) {
            return 3;
        }
        return 1;
    }
    return -1;
}

/* path into bufs: -1 while it runs, 0 done, 1 failed */
static int mc_read_file(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcOpen(mw->port, 0, mw->path, 1) < 0) {
        failed:
            mw->r_no_1 = 0;
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt < 0) {
            goto failed;
        }
        mw->fd = mw->rslt;
        if (sceMcRead(mw->fd, mw->bufs, mw->size) < 0) {
            goto failed;
        }
        mw->r_no_1++;
        break;
    case 2:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt < 0) {
            goto failed;
        }
        if (sceMcClose(mw->fd) < 0) {
            goto failed;
        }
        mw->r_no_1++;
        break;
    case 3:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        return mw->rslt < 0 ? 1 : 0;
    }
    return -1;
}

/* path as a directory: -1 while it runs, 0 made or already there, 1 failed */
static inline int mc_mkdir(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcMkdir(mw->port, 0, mw->path) < 0) {
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt == -4) {
            mw->rslt = 0;
        }
        mw->r_no_1 = 0;
        return mw->rslt < 0 ? 1 : 0;
    }
    return -1;
}

/* path as an empty file: -1 while it runs, 0 done, 1 failed */
static int mc_create_file(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcOpen(mw->port, 0, mw->path, 0x200) < 0) {
        failed:
            mw->r_no_1 = 0;
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt < 0) {
            goto failed;
        }
        if (sceMcClose(mw->fd) < 0) {
            goto failed;
        }
        mw->r_no_1++;
        break;
    case 2:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        return mw->rslt < 0 ? 1 : 0;
    }
    return -1;
}

/* bufs into path: -1 while it runs, 0 done, 1 failed */
static int mc_write_file(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcOpen(mw->port, 0, mw->path, 2) < 0) {
        failed:
            mw->r_no_1 = 0;
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt < 0) {
            goto failed;
        }
        mw->fd = mw->rslt;
        if (sceMcWrite(mw->fd, mw->bufs, mw->size) < 0) {
            goto failed;
        }
        mw->r_no_1++;
        break;
    case 2:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt < 0) {
            goto failed;
        }
        if (sceMcClose(mw->fd) < 0) {
            goto failed;
        }
        mw->r_no_1++;
        break;
    case 3:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        return mw->rslt < 0 ? 1 : 0;
    }
    return -1;
}

/* path's file: -1 while it runs, 0 deleted, 1 failed */
static inline int mc_delete_file(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcDelete(mw->port, 0, mw->path) < 0) {
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        return mw->rslt < 0 ? 1 : 0;
    }
    return -1;
}

/* the card: -1 while it runs, 0 formatted, 1 failed */
static inline int mc_format(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcFormat(mw->port, 0) < 0) {
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        return mw->rslt < 0 ? 1 : 0;
    }
    return -1;
}

/* the card: -1 while it runs, 0 unformatted, 1 failed */
static inline int mc_unformat(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcUnformat(mw->port, 0) < 0) {
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        return mw->rslt < 0 ? 1 : 0;
    }
    return -1;
}

/* path's directory, its files first: -1 while it runs, 0 deleted, 1 failed */
static int mc_delete_dir(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->attr == 0) {
            goto dir;
        }
        mw->cnt_1 = 0;
    next:
        sprintf(mc_path, "%s/*", mw->path);
        mw->r_no_1 = 1;
    case 1:
        if (sceMcGetDir(mw->port, 0, mc_path, mw->cnt_1, 1, &mc_dir) < 0) {
        failed:
            mw->r_no_1 = 0;
            return 1;
        }
        mw->r_no_1++;
        break;
    case 2:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt < 0) {
            goto failed;
        }
        if (mw->rslt != 1) {
            goto dir;
        }
        mw->cnt_1++;
        if (mc_dir.EntryName[0] == '.') {
            goto next;
        }
        sprintf(mc_path, "%s/%s", mw->path, mc_dir.EntryName);
        mw->mode = 0;
        goto del;
    dir:
        sprintf(mc_path, "%s", mw->path);
        mw->mode = 1;
    del:
        if (sceMcDelete(mw->port, 0, mc_path) < 0) {
            goto failed;
        }
        mw->r_no_1 = 3;
        break;
    case 3:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (mw->rslt < 0) {
            goto failed;
        }
        mw->r_no_1 = 0;
        if (mw->mode == 0) {
            goto next;
        }
        return 0;
    }
    return -1;
}

/* path's entries into bufs and their count into cnt_1: -1 while it runs, 0 read, 1 failed, 2 none */
static int mc_get_dir(MEMCARD_WORK *mw)
{
    switch (mw->r_no_1) {
    case 0:
        if (mc_sync(mw) < 0) {
            break;
        }
        if (sceMcGetDir(mw->port, 0, mw->path, 0, 0x100, mw->bufs) < 0) {
            return 1;
        }
        mw->r_no_1++;
        break;
    case 1:
        if (mc_sync(mw) < 0) {
            break;
        }
        mw->r_no_1 = 0;
        if (mw->rslt < 0) {
            mw->cnt_1 = 0;
            return 2;
        }
        mw->cnt_1 = mw->rslt;
        return 0;
    }
    return -1;
}

/* Sets the actions up for file_no of a file type. */
void McActInit(int file_type, int file_no)
{
    char tmp[4];
    MEMCARD_WORK *mw = &MemcardWork;
    MEMCARD_FILE *mf = mc_file_tbl[file_type];

    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->act_no = 0;
    mw->file_type = file_type;
    mw->file_no = file_no;
    strcpy(mw->dir, mf->file[4].name);
    if (mf->fnum_flag & 1) {
        sprintf(tmp, "%02d", file_no);
        strcat(mw->dir, tmp);
    }
}

/* Runs a step of the action set. */
void McActMain(void)
{
    MEMCARD_WORK *mw = &MemcardWork;

    ADXM_Lock();
    mc_act_jmp[mw->act_no](mw);
    ADXM_Unlock();
}

static inline void McActStopSet(void)
{
    MEMCARD_WORK *mw = &MemcardWork;

    mw->act_no = 0;
    mw->exe_flag = 0;
}

static void mc_act_stop(void)
{
}

/* stops the action once it has a result */
static inline void mc_act_return(MEMCARD_WORK *mw)
{
    if (mw->result != -1) {
        McActStopSet();
    }
}

/* Starts checking the ports' cards, for good; their stat is -1 until checked. */
void McActCheckSet(void)
{
    int i;
    MEMCARD_WORK *mw = &MemcardWork;

    mw->act_no = 1;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = 0;
    for (i = 0; i < mw->max_port; i++) {
        mw->stat[i] = -1;
    }
}

static void mc_act_check(MEMCARD_WORK *mw)
{
    if (mc_check_card(mw) < 0) {
        return;
    }
    if (++mw->port >= mw->max_port) {
        mw->port = 0;
    }
}

/* Starts reading the date of the save (or of its extra file) on port into bufs. */
void McActExistSet(int port, void *bufs)
{
    MEMCARD_WORK *mw = &MemcardWork;
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    mw->act_no = 2;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->bufs = bufs;
    if (mf->file[5].flag == 0) {
        sprintf(mw->path, "%s/%s", mw->dir, mw->dir);
        mw->size = mf->file[4].size;
        mw->mode = 0;
    } else {
        sprintf(mw->path, "%s/%s", mw->dir, mf->file[5].name);
        mw->size = mf->file[5].size;
        mw->mode = 1;
    }
}

static void mc_act_exist(MEMCARD_WORK *mw)
{
    MEMCARD_DATE *md;

    switch (mw->r_no_0) {
    case 0:
        switch (mc_check_card(mw)) {
        case 0:
            mw->result = -0xFF;
            break;
        case 3:
            mw->result = -0xFE;
            break;
        case 1:
        case 2:
            mw->r_no_0++;
            break;
        }
        break;
    case 1:
        switch (mc_check_file(mw)) {
        case 0:
            md = (MEMCARD_DATE *)&mc_dir._Modify;
            day_of_week(md);
            if (mw->mode == 0) {
                mw->r_no_0 = 0;
                mw->result = 0;
                memcpy(mw->bufs, md, 8);
            } else {
                mw->r_no_0++;
            }
            break;
        case 1:
            mw->r_no_0 += 2;
            strcpy(mw->path, mw->dir);
            mw->size = 0;
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFF;
            break;
        case 3:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        }
        break;
    case 2:
        switch (mc_read_file(mw)) {
        case 0:
            mw->r_no_0 = 0;
            mw->result = 0;
            memcpy(mw->bufs, &mc_dir._Modify, 8);
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    case 3:
        switch (mc_check_file(mw)) {
        case 0:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0xFD;
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFF;
            break;
        case 3:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts reading the save on port into bufs. */
void McActLoadSet(int port, void *bufs)
{
    MEMCARD_WORK *mw = &MemcardWork;
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    mw->act_no = 3;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->bufs = bufs;
    sprintf(mw->path, "%s/%s", mw->dir, mw->dir);
    mw->size = mf->file[4].size;
}

static void mc_act_load(MEMCARD_WORK *mw)
{
    switch (mw->r_no_0) {
    case 0:
        switch (mc_check_card(mw)) {
        case 0:
            mw->result = -0xFF;
            break;
        case 3:
            mw->result = -0xFE;
            break;
        case 1:
        case 2:
            mw->r_no_0++;
            break;
        }
        break;
    case 1:
        switch (mc_check_file(mw)) {
        case 0:
            mw->r_no_0++;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0xFD;
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFF;
            break;
        case 3:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        }
        break;
    case 2:
        switch (mc_read_file(mw)) {
        case 0:
            mw->r_no_0 = 0;
            mw->result = 0;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts reading the save on port into bufs (mode 0 only checks for it). */
void McActSave0Set(int port, void *bufs, int mode)
{
    MEMCARD_WORK *mw = &MemcardWork;
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    mw->act_no = 4;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->bufs = bufs;
    mw->mode = mode;
    sprintf(mw->path, "%s/%s", mw->dir, mw->dir);
    mw->size = mf->file[4].size;
    memset(bufs, 0, mw->size);
}

static void mc_act_save0(MEMCARD_WORK *mw)
{
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    switch (mw->r_no_0) {
    case 0:
        switch (mc_check_card(mw)) {
        case 0:
            mw->result = -0xFF;
            break;
        case 3:
            mw->result = -0xFE;
            break;
        case 1:
        case 2:
            mw->r_no_0++;
            break;
        }
        break;
    case 1:
        switch (mc_check_file(mw)) {
        case 0:
            if (mw->mode == 0) {
                mw->r_no_0 = 0;
                mw->result = 0;
            } else {
                mw->r_no_0++;
            }
            break;
        case 1:
            mw->r_no_0 += 2;
            strcpy(mw->path, mw->dir);
            mw->size = 0;
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFF;
            break;
        case 3:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        }
        break;
    case 2:
        switch (mc_read_file(mw)) {
        case 0:
            mw->r_no_0 = 0;
            mw->result = 0;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    case 3:
        switch (mc_check_file(mw)) {
        case 0:
            mw->r_no_0 = 0;
            mw->result = 0;
            break;
        case 1:
            mw->r_no_0 = 0;
            if (mw->free[mw->port] >= mf->req_clust) {
                mw->result = -0xFD;
            } else {
                mw->result = -0xFC;
            }
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFF;
            break;
        case 3:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts writing the save in bufs (its icons follow it) to port. */
void McActSaveSet(int port, void *bufs)
{
    MEMCARD_WORK *mw = &MemcardWork;
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    mw->act_no = 5;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->cnt_0 = 0;
    mw->port = port;
    sprintf(mw->path, "%s/%s", mw->dir, mw->dir);
    mw->size = mf->file[4].size;
    mf->file[4].bufs = (int)bufs;
    mf->file[5].bufs = (int)bufs + mw->size;
    mw->exe_flag = 1;
    mw->mask = 0xFF;
}

static void mc_act_save(MEMCARD_WORK *mw)
{
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    switch (mw->r_no_0) {
    case 0:
        switch (mc_check_card(mw)) {
        case 0:
            mw->result = -0xFF;
            break;
        case 3:
            mw->result = -0xFE;
            break;
        case 1:
        case 2:
            mw->r_no_0++;
            mc_icon_sys_set(mw);
            sprintf(mw->path, "%s", mw->dir);
            mw->copy = mf->copy_flag;
            break;
        }
        break;
    case 1:
        switch (mc_mkdir(mw)) {
        case 0:
            mw->r_no_0++;
            mw->cnt_0 = 0;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    case 2:
    file:
        if ((mw->flag = mf->file[mw->cnt_0].flag) == 0 || !(mw->mask & (1 << mw->cnt_0))) {
            goto written;
        }
        sprintf(mw->path, "%s/", mw->dir);
        if (mw->cnt_0 == 4) {
            strcat(mw->path, mw->dir);
        } else {
            strcat(mw->path, mf->file[mw->cnt_0].name);
        }
        mw->bufs = (void *)mf->file[mw->cnt_0].bufs;
        mw->size = mf->file[mw->cnt_0].size;
        mw->r_no_0++;
    case 3:
        switch (mc_check_file(mw)) {
        case 0:
            if (mc_dir.FileSizeByte != mw->size) {
                mw->r_no_0++;
                break;
            } else if (mw->flag == 1) {
                goto written;
            }
            mw->r_no_0 += 3;
            break;
        case 1:
            mw->r_no_0 += 2;
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFF;
            break;
        case 3:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        }
        break;
    case 4:
        switch (mc_delete_file(mw)) {
        case 0:
            mw->r_no_0++;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    case 5:
        switch (mc_create_file(mw)) {
        case 0:
            mw->r_no_0++;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    case 6:
        switch (mc_write_file(mw)) {
        case 0:
        written:
            if (++mw->cnt_0 < 6) {
                mw->r_no_0 = 2;
                goto file;
            }
            mw->r_no_0 = 0;
            mw->result = 0;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts formatting port's card. */
void McActFormatSet(int port)
{
    MEMCARD_WORK *mw = &MemcardWork;

    mw->act_no = 6;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->exe_flag = 1;
}

static void mc_act_format(MEMCARD_WORK *mw)
{
    switch (mw->r_no_0) {
    case 0:
        switch (mc_format(mw)) {
        case 0:
            mw->result = 0;
            break;
        case 1:
            mw->result = -0x100;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts unformatting port's card. */
void McActUnformatSet(int port)
{
    MEMCARD_WORK *mw = &MemcardWork;

    mw->act_no = 7;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->exe_flag = 1;
}

static void mc_act_unformat(MEMCARD_WORK *mw)
{
    switch (mw->r_no_0) {
    case 0:
        switch (mc_unformat(mw)) {
        case 0:
            mw->result = 0;
            break;
        case 1:
            mw->result = -0x100;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts deleting the save on port, once it is found. */
void McActDeleteSet(int port)
{
    MEMCARD_WORK *mw = &MemcardWork;

    mw->act_no = 8;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->attr = 1;
    sprintf(mw->path, "%s", mw->dir);
    mw->exe_flag = 1;
}

static void mc_act_delete(MEMCARD_WORK *mw)
{
    switch (mw->r_no_0) {
    case 0:
        switch (mc_check_card(mw)) {
        case 0:
            mw->result = -0xFF;
            break;
        case 3:
            mw->result = -0xFE;
            break;
        case 1:
        case 2:
            mw->r_no_0++;
            break;
        }
        break;
    case 1:
        switch (mc_check_file(mw)) {
        case 0:
            mw->r_no_0++;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0xFD;
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFF;
            break;
        case 3:
            mw->r_no_0 = 0;
            mw->result = -0xFB;
            break;
        }
        break;
    case 2:
        switch (mc_delete_dir(mw)) {
        case 0:
            mw->r_no_0 = 0;
            mw->result = 0;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts deleting the save on port, unchecked. */
void McActRemoveSet(int port)
{
    MEMCARD_WORK *mw = &MemcardWork;

    mw->act_no = 9;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->attr = 1;
    sprintf(mw->path, "%s", mw->dir);
    mw->exe_flag = 1;
}

static void mc_act_remove(MEMCARD_WORK *mw)
{
    switch (mw->r_no_0) {
    case 0:
        switch (mc_delete_dir(mw)) {
        case 0:
            mw->result = 0;
            break;
        case 1:
            mw->result = -0x100;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

/* Starts listing the save's files on port into bufs. */
void McActListSet(int port, sceMcTblGetDir *bufs)
{
    MEMCARD_WORK *mw = &MemcardWork;

    mw->act_no = 10;
    mw->result = -1;
    mw->r_no_0 = 0;
    mw->r_no_1 = 0;
    mw->port = port;
    mw->bufs = bufs;
    sprintf(mw->path, "%s/*", mw->dir);
}

static void mc_act_list(MEMCARD_WORK *mw)
{
    switch (mw->r_no_0) {
    case 0:
        switch (mc_check_card(mw)) {
        case 0:
            mw->result = -0xFF;
            break;
        case 3:
            mw->result = -0xFE;
            break;
        case 1:
        case 2:
            mw->r_no_0++;
            break;
        }
        break;
    case 1:
        switch (mc_get_dir(mw)) {
        case 0:
            mw->r_no_0 = 0;
            mw->result = mw->cnt_1;
            break;
        case 1:
            mw->r_no_0 = 0;
            mw->result = -0x100;
            break;
        case 2:
            mw->r_no_0 = 0;
            mw->result = -0xFD;
            break;
        }
        break;
    }
    mc_act_return(mw);
}

int McActResult(void)
{
    return MemcardWork.result;
}

int McActConChk(int port)
{
    return MemcardWork.stat[port];
}

void McActNewClr(void)
{
    MemcardWork.new = 0;
}

int McActNewChk(int port)
{
    return MemcardWork.new & (1 << port);
}

/* Takes the icons' places and sizes from ico (a count, then an offset and size each) and works out the clusters the
   save needs. */
int McActAvailSet(int *ico)
{
    int top;
    int i;
    int n;
    int cluster;
    MEMCARD_WORK *mw = &MemcardWork;
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    if (ico) {
        top = (int)ico;
        ico++;
        n = *ico++;
        for (i = 0; i < 4; i++) {
            if (n <= 0) {
                break;
            }
            if (mf->file[i].flag) {
                mf->file[i].bufs = *ico++;
                mf->file[i].bufs += top;
                mf->file[i].size = *ico++;
                n--;
            }
        }
    }
    n = 0;
    cluster = 0;
    for (i = 0; i < 6; i++) {
        if (mf->file[i].flag == 0) {
            continue;
        }
        cluster += (mf->file[i].size + 0x400 - 1) / 0x400;
        n++;
    }
    cluster = cluster + (n + 1) / 2;
    cluster += 2;
    mf->req_clust = cluster;
    return cluster;
}

/* The date of the file last found, with its day of the week. */
void McActLastDate(MEMCARD_DATE *date)
{
    MEMCARD_DATE *md;

    md = (MEMCARD_DATE *)&mc_dir._Modify;
    day_of_week(md);
    memcpy(date, md, sizeof(MEMCARD_DATE));
}

/* Writes num in max full-width digits (mode 0 drops the leading zeros but the last). */
void McActZenNum(int num, char *buf, int mode, int max)
{
    int i;
    int d0;
    int d1;
    /* full-width 0 to 9 */
    static char zen_num_tbl[21] = "\202\117\202\120\202\121\202\122\202\123\202\124\202\125\202\126\202\127\202\130";

    if (max <= 0 || max > 10) {
        max = 10;
    }
    d0 = 1;
    for (i = 0; i < max - 1; i++) {
        d0 *= 10;
    }
    for (i = 0; i < max; i++) {
        d1 = num / d0;
        if (d1 > 9) {
            d1 = 9;
        }
        num %= d0;
        if (d1 > 0) {
            mode = 1;
        }
        if (mode || i >= max - 1) {
            strncpy(buf, &zen_num_tbl[d1 * 2], 2);
            buf += 2;
        }
        d0 /= 10;
    }
    *buf = 0;
}

#pragma auto_inline on
/* the day of the week, from the year and month (Zeller's congruence). Inlined in mc_act_exist and McActLastDate. */
static void day_of_week(MEMCARD_DATE *md)
{
    int y;
    int m;

    y = md->year;
    m = md->month;
    if (m < 3) {
        y -= 1;
        m += 12;
    }
    md->dayofweek = (md->day + (y / 400 + (y + y / 4 - y / 100) + (m * 13 + 8) / 5)) % 7;
}

/* fills the save's icon.sys: its title and its icons' names. Inlined in mc_act_save. */
static void mc_icon_sys_set(MEMCARD_WORK *mw)
{
    char tmp[8];
    sceMcIconSys *isys;
    MEMCARD_FILE *mf = mc_file_tbl[mw->file_type];

    if (mf->file[0].flag == 0) {
        return;
    }
    isys = (sceMcIconSys *)mf->file[0].bufs;
    isys->OffsLF = strlen(mf->title1);
    sprintf((char *)isys->TitleName, "%s%s", mf->title1, mf->title2);
    if (mf->fnum_flag & 2) {
        McActZenNum(mw->file_no + 1, tmp, 0, 0);
        strcat((char *)isys->TitleName, tmp);
    }
    strcpy((char *)isys->FnameView, mf->file[1].name);
    strcpy((char *)isys->FnameCopy, mf->file[2].name);
    strcpy((char *)isys->FnameDel, mf->file[3].name);
}
#pragma auto_inline reset
