/* SCE's libcdvd: the library's start, its IOP servers, the callback thread, the power-off handler and file search. */
#include "eekernel.h"
#include "libcdvd.h"
#include "libcdvd_rpc.h"
#include "sifcmd.h"
#include "sifrpc.h"
#include "stddef.h"
#include "string.h"

#define CD_POWEROFF_CMD 0x80000012 /* the SIF command the IOP sends before the power goes */

/* sceCdLayerSearchFile's packet: the IOP writes the file it found over its head */
typedef struct {
    sceCdlFILE file;
    char name[256];
    void *addr;
    int layer;
} CD_SEARCH_PKT;

/* what the IOP sends with a read's end: the bytes of the sectors' unaligned head and tail */
typedef struct {
    int size1;
    int size2;
    unsigned char *dst1;
    unsigned char *dst2;
    unsigned char buf1[0x40];
    unsigned char buf2[0x40];
} CD_RD_INTR;

static char __ps2_libinfo__[16] = "PsIIlibcdvd 2800";
int SCE_CD_debug = 0;
static int cb_thid = 0;
static int scmd_sema_keep_cmd = 0;
static int ncmd_sema_keep_cmd = 0;
static volatile int cb_semid = -1;
static volatile int Init_seq = 0;
volatile int _sceCd_ncmd_semid = -1;
volatile int _sceCd_scmd_semid = -1;
volatile int _sceCd_rcmd_semid = -1;
volatile int _sceCd_c_cb_sem = 0;
volatile int _sceCd_ee_read_mode = 0;
static int _ncmd_bind = -1;
static int _icmd_bind = -1;
static int _sf_bind = -1;
static int _scmd_dr_bind = -1;
static int _scmd_bind = -1;
static int _it_bind = -1;

volatile int sceCdCbfunc_num;
volatile int sceCdCbfunc_number;
unsigned int _sceCd_ncmdrdata[0x60 / 4] __attribute__((aligned(64)));
unsigned int _sceCd_ncmdsdata[0x1000 / 4] __attribute__((aligned(64)));
unsigned int _sceCd_rd_intr_data[0x90 / 4] __attribute__((aligned(64)));
unsigned int _sceCd_Read_cur_pos[0x10 / 4] __attribute__((aligned(64)));
sceSifClientData _sceCd_cd_ncmd;
unsigned int _sceCd_scmdrdata[0x420 / 4] __attribute__((aligned(64)));
unsigned int _sceCd_scmdsdata[0x408 / 4] __attribute__((aligned(64)));
unsigned int _sceCd_rcmdrdata[0x100 / 4] __attribute__((aligned(64)));
sceSifClientData _sceCd_cd_scmd;

static void (*cb_func)(int reason);
static void *cb_gp;
static void (*poff_func)(void *addr);
static void *poff_gp;
static void *poff_addr;
static volatile int cb_flag; /* written only */
static int ee_thid;
static struct ThreadParam ee_thparam;
static struct ThreadParam cb_thparam;
static CD_SEARCH_PKT sf_sbuf __attribute__((aligned(64)));
static unsigned int sf_rbuf[0x40 / 4] __attribute__((aligned(64)));
static sceSifClientData cd_sf;
static sceSifClientData cd_it;
static sceSifClientData cd_dr;
static unsigned int it_sbuf[4] __attribute__((aligned(16)));
static unsigned int dr_sbuf[4] __attribute__((aligned(16)));

static int PowerOffCB(void);

void *sceCdCallback(void (*func)(int reason))
{
    void *old;
    int oldei;

    if (sceCdSync(1) != 0) {
        return NULL;
    }
    oldei = DIntr();
    old = cb_func;
    cb_func = func;
    __asm__ volatile("sw $gp, %0" : "=m"(cb_gp));
    if (oldei) {
        EIntr();
    }
    return old;
}

void _sceCd_cd_callback(void *data)
{
    sceCdCbfunc_num = *(int *)data;
    sceCdCbfunc_number = sceCdCbfunc_num;
    if (sceCdCbfunc_num == 11) {
        sceCdCbfunc_num = 0;
        _sceCd_c_cb_sem = 0;
        return;
    }
    iSignalSema(_sceCd_ncmd_semid);
    if (cb_thid != 0 && cb_func != NULL) {
        iSignalSema(cb_semid);
    } else {
        _sceCd_c_cb_sem = 0;
    }
    sceCdCbfunc_num = 0;
}

static void _Cdvd_cbLoop(void)
{
    void *gp;

    while (1) {
        WaitSema(cb_semid);
        if (sceCdCbfunc_num == -1) {
            _sceCd_c_cb_sem = 0;
            sceCdCbfunc_num = 0;
            cb_thid = 0;
            cb_flag = 0;
            ExitDeleteThread();
        }
        if (SCE_CD_debug > 0) {
            scePrintf("sceCdCbfunc= %d sceCdCbfunc_num= %d\n", cb_func, sceCdCbfunc_number);
        }
        if (cb_func != NULL && sceCdCbfunc_number != 0) {
            __asm__ volatile("move %0, $gp\n\tlw $gp, %1" : "=r"(gp) : "m"(cb_gp));
            cb_func(sceCdCbfunc_number);
            __asm__ volatile("move $gp, %0" : : "r"(gp));
        }
        _sceCd_c_cb_sem = 0;
    }
}

int sceCdInitEeCB(int priority, void *stack, int stack_size)
{
    int ret = 1;

    if (cb_thid == 0) {
        ee_thid = GetThreadId();
        ReferThreadStatus(ee_thid, &ee_thparam);
        cb_thparam.stackSize = stack_size;
        cb_thparam.entry = _Cdvd_cbLoop;
        cb_thparam.stack = stack;
        cb_thparam.initPriority = priority;
        cb_thparam.gpReg = NULL;
        cb_thid = CreateThread(&cb_thparam);
        StartThread(cb_thid, NULL);
    } else {
        ChangeThreadPriority(cb_thid, priority);
        ret = 0;
    }
    return ret;
}

void _sceCd_cd_read_intr(void *data)
{
    CD_RD_INTR *p = (CD_RD_INTR *)UNCACHED(data);
    unsigned char *dst;
    unsigned char *udst;
    int i;

    if (p->size1 > 0) {
        udst = (unsigned char *)UNCACHED(p->dst1);
        dst = p->dst1;
        for (i = 0; i < p->size1; i++) {
            dst[i] = udst[i] = p->buf1[i];
        }
    }
    if (p->size2 > 0) {
        udst = (unsigned char *)UNCACHED(p->dst2);
        dst = p->dst2;
        for (i = 0; i < p->size2; i++) {
            dst[i] = udst[i] = p->buf2[i];
        }
    }
    _sceCd_cd_callback((void *)&sceCdCbfunc_num);
}

static void cmd_sem_init(void)
{
    struct SemaParam param;

    if (_sceCd_ncmd_semid == -1 || _sceCd_scmd_semid == -1 || _sceCd_rcmd_semid == -1) {
        param.initCount = 1;
        param.maxCount = 1;
        param.option = 0;
        _sceCd_ncmd_semid = CreateSema(&param);
        _sceCd_scmd_semid = CreateSema(&param);
        _sceCd_rcmd_semid = CreateSema(&param);
        param.initCount = 0;
        cb_semid = CreateSema(&param);
        _sceCd_c_cb_sem = 0;
    }
}

static void cdvd_exit(void)
{
    int oldei;

    if (cb_thid != 0) {
        sceCdCbfunc_num = -1;
        SignalSema(cb_semid);
    }
    DeleteSema(_sceCd_ncmd_semid);
    DeleteSema(_sceCd_scmd_semid);
    DeleteSema(_sceCd_rcmd_semid);
    DeleteSema(cb_semid);
    oldei = DIntr();
    sceSifRemoveCmdHandler(CD_POWEROFF_CMD);
    if (oldei) {
        EIntr();
    }
}

void *sceCdPOffCallback(void (*func)(void *addr), void *addr)
{
    void *old;
    int oldei;

    if (_icmd_bind < 0) {
        PowerOffCB();
    }
    oldei = DIntr();
    old = poff_func;
    poff_addr = addr;
    poff_func = func;
    __asm__ volatile("sw $gp, %0" : "=m"(poff_gp));
    if (oldei) {
        EIntr();
    }
    return old;
}

static void _sceCd_Poff_Intr(void *pkt, void *data)
{
    void *gp;

    if (poff_func != NULL && Init_seq == 0) {
        __asm__ volatile("move %0, $gp\n\tlw $gp, %1" : "=r"(gp) : "m"(poff_gp));
        poff_func(poff_addr);
        __asm__ volatile("move $gp, %0" : : "r"(gp));
    }
}

static int PowerOffCB(void)
{
    int oldei;

    Init_seq = 1;
    oldei = DIntr();
    sceSifAddCmdHandler(CD_POWEROFF_CMD, _sceCd_Poff_Intr, NULL);
    if (oldei) {
        EIntr();
    }
    Init_seq = 0;
    _icmd_bind = 1;
    return 1;
}

int sceCdLayerSearchFile(sceCdlFILE *fp, const char *name, int layer)
{
    int ret;
    int i;
    int n;

    cmd_sem_init();
    if (_sceCd_ncmd_semid != PollSema(_sceCd_ncmd_semid)) {
        return 0;
    }
    ncmd_sema_keep_cmd = 1;
    ReferThreadStatus(ee_thid, &ee_thparam);
    if (sceCdSync(1) != 0) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    sceSifInitRpc(0);
    if (_sf_bind < 0) {
        while (1) {
            if (sceSifBindRpc(&cd_sf, 0x80000597, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err CdSearchFile\n");
                }
                n = 0x100000;
                while (n--) {
                }
                continue;
            }
            if (cd_sf.serve != NULL) {
                _sf_bind = 0;
                break;
            }
            n = 0x100000;
            while (n--) {
            }
        }
    }
    for (i = 0; i < 256; i++) {
        if ((sf_sbuf.name[i] = name[i]) == '\0') {
            break;
        }
    }
    if (i == 256) {
        sf_sbuf.name[255] = '\0';
    }
    if (SCE_CD_debug > 0) {
        scePrintf("ee call cmd search %s\n", sf_sbuf.name);
    }
    sf_sbuf.layer = layer;
    sf_sbuf.addr = &sf_sbuf;
    sceSifWriteBackDCache(&sf_sbuf, sizeof(sf_sbuf));
    if (sceSifCallRpc(&cd_sf, 0, 0, &sf_sbuf, sizeof(sf_sbuf), sf_rbuf, 4, NULL, NULL) < 0) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    memcpy(fp, (void *)UNCACHED(&sf_sbuf), sizeof(sceCdlFILE));
    if (SCE_CD_debug > 0) {
        scePrintf("search name %s\n", fp->name);
    }
    if (SCE_CD_debug > 0) {
        scePrintf("search size %d\n", fp->size);
    }
    if (SCE_CD_debug > 0) {
        scePrintf("search loc lbn %d\n", fp->lsn);
    }
    ret = *(int *)UNCACHED(sf_rbuf);
    SignalSema(_sceCd_ncmd_semid);
    return ret;
}

int sceCdSearchFile(sceCdlFILE *fp, const char *name)
{
    return sceCdLayerSearchFile(fp, name, 0);
}

int _sceCd_ncmd_prechk(int cmd)
{
    int i;

    cmd_sem_init();
    if (_sceCd_ncmd_semid != PollSema(_sceCd_ncmd_semid)) {
        if (SCE_CD_debug > 0) {
            scePrintf("Ncmd fail sema cur_cmd:%d keep_cmd:%d\n", cmd, ncmd_sema_keep_cmd);
        }
        return 0;
    }
    ncmd_sema_keep_cmd = cmd;
    ReferThreadStatus(ee_thid, &ee_thparam);
    if (sceCdSync(1) != 0) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    sceSifInitRpc(0);
    if (_ncmd_bind < 0) {
        while (1) {
            if (sceSifBindRpc(&_sceCd_cd_ncmd, 0x80000595, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err N CMD\n");
                }
                i = 0x100000;
                while (i--) {
                }
                continue;
            }
            if (_sceCd_cd_ncmd.serve != NULL) {
                break;
            }
            i = 0x100000;
            while (i--) {
            }
        }
        _ncmd_bind = 0;
    }
    return 1;
}

int sceCdNcmdDiskReady(void)
{
    int ret;

    if (_sceCd_ncmd_prechk(2) == 0) {
        return 0;
    }
    if (sceSifCallRpc(&_sceCd_cd_ncmd, 0xE, 0, NULL, 0, _sceCd_ncmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    ret = *(int *)UNCACHED(_sceCd_ncmdrdata);
    SignalSema(_sceCd_ncmd_semid);
    return ret;
}

int sceCdSync(int mode)
{
    if (mode == 0) {
        if (SCE_CD_debug > 0) {
            scePrintf("N cmd wait\n");
        }
        while (_sceCd_c_cb_sem != 0 || sceSifCheckStatRpc(&_sceCd_cd_ncmd.rpcd) != 0) {
            DelayThread(4000);
        }
        return 0;
    }
    if (_sceCd_c_cb_sem != 0 || sceSifCheckStatRpc(&_sceCd_cd_ncmd.rpcd) != 0) {
        return 1;
    }
    return 0;
}

int sceCdSyncS(int mode)
{
    if (mode == 0) {
        if (SCE_CD_debug > 0) {
            scePrintf("S cmd wait\n");
        }
        while (sceSifCheckStatRpc(&_sceCd_cd_scmd.rpcd) != 0) {
            DelayThread(4000);
        }
        return 0;
    }
    return sceSifCheckStatRpc(&_sceCd_cd_scmd.rpcd);
}

int _sceCd_scmd_prechk(int cmd)
{
    int i;

    cmd_sem_init();
    if (_sceCd_scmd_semid != PollSema(_sceCd_scmd_semid)) {
        if (SCE_CD_debug > 0) {
            scePrintf("Scmd fail sema cur_cmd:%d keep_cmd:%d\n", cmd, scmd_sema_keep_cmd);
        }
        return 0;
    }
    scmd_sema_keep_cmd = cmd;
    ReferThreadStatus(ee_thid, &ee_thparam);
    if (sceCdSyncS(1) != 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    sceSifInitRpc(0);
    if (_scmd_bind < 0) {
        while (1) {
            if (sceSifBindRpc(&_sceCd_cd_scmd, 0x80000593, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err S cmd\n");
                }
                i = 0x100000;
                while (i--) {
                }
                continue;
            }
            if (_sceCd_cd_scmd.serve != NULL) {
                break;
            }
            i = 0x100000;
            while (i--) {
            }
        }
        _scmd_bind = 0;
    }
    return 1;
}

int _sceCdSC(int code, int *param)
{
    /* the command state code names, for libcdvd's other modules: 0x8001 to 0x8004 the N commands', 0x8011 to 0x8014
       the S commands' */
    *param = code != 0x8001
                 ? code != 0x8003
                       ? code != 0x8002
                             ? code != 0x8004
                                   ? code != 0x8011
                                         ? code != 0x8013
                                               ? code != 0x8012 ? code != 0x8014 ? 0 : (int)&_sceCd_cd_scmd
                                                                : (int)_sceCd_scmdsdata
                                               : (int)_sceCd_scmdrdata
                                         : _sceCd_scmd_semid
                                   : (int)&_sceCd_cd_ncmd
                             : (int)_sceCd_ncmdsdata
                       : (int)_sceCd_ncmdrdata
                 : _sceCd_ncmd_semid;
    return 1;
}

int sceCdInit(int init_mode)
{
    static int c_cnt = 0;
    int ret;
    int bind;
    int i;
    int stat;
    int ver1;
    int ver2;
    unsigned int *rdata;

    if (sceCdSyncS(1) != 0) {
        return 0;
    }
    sceSifInitRpc(0);
    ee_thid = GetThreadId();
    Init_seq = 1;
    _sf_bind = -1;
    _ncmd_bind = -1;
    _scmd_bind = -1;
    _scmd_dr_bind = -1;
    _icmd_bind = _it_bind = -1;
    _sceCd_ee_read_mode = 0;
    c_cnt++;
    while (1) {
        if ((bind = sceSifBindRpc(&cd_it, 0x80000592, 0)) < 0) {
            if (SCE_CD_debug > 0) {
                scePrintf("Libcdvd bind err %d CD_Init %d\n", bind, c_cnt);
            }
            i = 0x100000;
            while (i--) {
            }
            continue;
        }
        if (cd_it.serve != NULL) {
            it_sbuf[0] = init_mode;
            _it_bind = 0;
            sceSifWriteBackDCache(it_sbuf, 4);
            rdata = _sceCd_scmdrdata;
            if (sceSifCallRpc(&cd_it, 0, 0, it_sbuf, 4, rdata, 16, NULL, NULL) < 0) {
                Init_seq = 0;
                return 0;
            }
            break;
        }
        i = 0x100000;
        while (i--) {
        }
    }
    ret = 1;
    ver1 = *(int *)UNCACHED(&rdata[1]);
    ver2 = *(int *)UNCACHED(&rdata[2]);
    stat = *(int *)UNCACHED(&rdata[3]);
    if (stat != 0xFF) {
        if (stat == 0xFE) {
            SCE_CD_debug = ret;
        } else if (ver1 / 256 < 2 || ver2 / 256 < 2) {
            ret = 2;
        }
    }
    Init_seq = 0;
    switch (init_mode) {
    case SCECdEXIT:
        if (SCE_CD_debug > 0) {
            scePrintf("Libcdvd Exit\n");
        }
        cdvd_exit();
        _sceCd_ncmd_semid = -1;
        _sceCd_scmd_semid = -1;
        cb_semid = -1;
        break;
    case SCECdINIT:
    case SCECdINoD:
    default:
        cmd_sem_init();
        PowerOffCB();
        break;
    }
    return ret;
}

int sceCdDiskReady_old(int mode)
{
    int ret;
    int i;

    if (SCE_CD_debug > 0) {
        scePrintf("OLD DiskReady Call\n");
    }
    cmd_sem_init();
    if (_sceCd_scmd_semid != PollSema(_sceCd_scmd_semid)) {
        return 6;
    }
    if (sceCdSyncS(1) != 0) {
        SignalSema(_sceCd_scmd_semid);
        return mode != 8 ? 6 : -1;
    }
    sceSifInitRpc(0);
    if (_scmd_dr_bind < 0) {
        while (1) {
            if (sceSifBindRpc(&cd_dr, 0x8000059A, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err CdDiskReady\n");
                }
                i = 0x100000;
                while (i--) {
                }
                continue;
            }
            if (cd_dr.serve != NULL) {
                _scmd_dr_bind = 0;
                break;
            }
            i = 0x100000;
            while (i--) {
            }
        }
    }
    dr_sbuf[0] = mode;
    sceSifWriteBackDCache(dr_sbuf, 4);
    if (sceSifCallRpc(&cd_dr, 0, 0, dr_sbuf, 4, _sceCd_scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return mode != 8 ? 6 : -1;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("DiskReady ended\n");
    }
    ret = *(int *)UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}

int sceCdDiskReady(int mode)
{
    int cnt;
    int ret;
    int i;

    if (SCE_CD_debug > 0) {
        scePrintf("NEW DiskReady Call\n");
    }
    cmd_sem_init();
    if (_sceCd_rcmd_semid != PollSema(_sceCd_rcmd_semid)) {
        return mode != 8 ? 6 : -1;
    }
    sceSifInitRpc(0);
    cnt = 0;
    if (_scmd_dr_bind < 0) {
        while (1) {
            if (sceSifBindRpc(&cd_dr, 0x8000059C, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err CdDiskReady\n");
                }
                i = 0x100000;
                while (i--) {
                }
                continue;
            }
            if (cd_dr.serve != NULL) {
                _scmd_dr_bind = 0;
                break;
            }
            if (cnt > 16) {
                SignalSema(_sceCd_rcmd_semid);
                return sceCdDiskReady_old(mode);
            }
            i = 0x100000;
            while (i--) {
            }
            cnt++;
        }
    }
    dr_sbuf[0] = mode;
    sceSifWriteBackDCache(dr_sbuf, 4);
    if (sceSifCallRpc(&cd_dr, 0, 0, dr_sbuf, 4, _sceCd_rcmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(_sceCd_rcmd_semid);
        return mode != 8 ? 6 : -1;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("DiskReady ended\n");
    }
    ret = *(int *)UNCACHED(_sceCd_rcmdrdata);
    SignalSema(_sceCd_rcmd_semid);
    return ret;
}
