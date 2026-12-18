/* SCE's libkernl: loading modules and ELF files on the IOP, each a SIF RPC to the IOP's loader (LOADFILE). */
#include "eekernel.h"
#include "sceerrno.h"
#include "sifdev.h"
#include "sifrpc.h"
#include "stddef.h"
#include "string.h"

#define LF_RPC_SERVER 0x80000006
#define LF_PATH_MAX 252
#define LF_ARG_MAX 252

/* the loader's functions */
enum {
    LF_F_MOD_LOAD = 0,
    LF_F_ELF_LOAD = 1,
    LF_F_SET_ADDR = 2,
    LF_F_GET_ADDR = 3,
    LF_F_MOD_BUF_LOAD = 6,
    LF_F_MOD_STOP = 7,
    LF_F_MOD_UNLOAD = 8,
    LF_F_SEARCH_MOD_BY_NAME = 9,
    LF_F_SEARCH_MOD_BY_ADDRESS = 10,
    LF_F_VERSION = 0xFF
};

/* the packet, sent and answered in place */
typedef union {
    struct {
        int arg_len; /* back: the module's id */
        int modres;  /* back: what its start returned */
        char path[LF_PATH_MAX];
        char args[LF_ARG_MAX];
    } load; /* by path: _sceSifLoadModule, sceSifSearchModuleByName */
    struct {
        union {
            const void *addr;
            int id;
        } p; /* back: the module's id, or the call's result */
        union {
            int arg_len;
            int modres;
        } q;
        char unused[LF_PATH_MAX];
        char args[LF_ARG_MAX];
    } mod; /* by address or id: _sceSifLoadModuleBuffer, sceSifStopModule, sceSifUnloadModule, sceSifSearchModuleByAddress */
    struct {
        int epc; /* back */
        int gp;  /* back */
        char path[LF_PATH_MAX];
        char secname[LF_ARG_MAX];
    } elf; /* _sceSifLoadElfPart */
    struct {
        union {
            unsigned int iop_addr;
            unsigned char b; /* back */
            unsigned short s;
            unsigned int l;
        } p;
        int type;
        union {
            unsigned char b;
            unsigned short s;
            unsigned int l;
        } val;
    } iop; /* sceSifGetIopAddr, sceSifSetIopAddr */
    char version[4]; /* back: the loader's */
} LF_PKT;

static LF_PKT _senddata __attribute__((aligned(64)));
static sceSifClientData cd;
static char _lfversion[4]; /* the loader's version */

int _bind_check = -1; /* 0 once the loader is bound */
static char *_lfwildcard = "...."; /* a version that goes with any */

static int _lf_bind(void)
{
    int i;

    if (_bind_check < 0) {
        while (1) {
            if (sceSifBindRpc(&cd, LF_RPC_SERVER, 0) < 0) {
                return -1;
            }
            if (cd.serve != NULL) {
                _bind_check = 0;
                if (sceSifCallRpc(&cd, LF_F_VERSION, 0, NULL, 0, &_senddata, sizeof(_senddata.version), NULL,
                                  NULL) < 0) {
                    return -SCE_ECALLMISS;
                }
                memcpy(_lfversion, _senddata.version, sizeof(_lfversion));
                return 0;
            }
            i = 0x100000; /* a while before the next try */
            while (i--) {
            }
        }
    }
    return 0;
}

/* 0 if the loader's version goes with the library's */
static int _lf_version(void)
{
    char *version = __ps2_klibinfo__ + 12;
    int ret = 0;

    if (memcmp(_lfversion, version, 4) != 0 && memcmp(_lfversion, _lfwildcard, 4) != 0) {
        ret = memcmp(version, _lfwildcard, 4) != 0;
    }
    return ret;
}

int sceSifLoadFileReset(void)
{
    _bind_check = -1;
    memset(_lfversion, 0, sizeof(_lfversion));
    return 0;
}

static int _sceSifLoadModuleBuffer(const void *addr, int args, const char *argp, int *result)
{
    int ret;

    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (_lf_version()) {
        return -SCE_EVERSIONMISS;
    }
    _senddata.mod.p.addr = addr;
    if (argp != NULL) {
        if (args > LF_ARG_MAX) {
            memcpy(_senddata.mod.args, argp, LF_ARG_MAX);
            _senddata.mod.q.arg_len = LF_ARG_MAX;
        } else {
            memcpy(_senddata.mod.args, argp, args);
            _senddata.mod.q.arg_len = args;
        }
    } else {
        _senddata.mod.q.arg_len = 0;
    }
    if (sceSifCallRpc(&cd, LF_F_MOD_BUF_LOAD, 0, &_senddata, sizeof(_senddata), &_senddata, 8, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    ret = _senddata.mod.p.id;
    *result = _senddata.mod.q.modres;
    return ret;
}

int sceSifStopModule(int modid, int args, const char *argp, int *result)
{
    int ret;

    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (_lf_version()) {
        return -SCE_EVERSIONMISS;
    }
    _senddata.mod.p.id = modid;
    if (argp != NULL) {
        if (args > LF_ARG_MAX) {
            memcpy(_senddata.mod.args, argp, LF_ARG_MAX);
            _senddata.mod.q.arg_len = LF_ARG_MAX;
        } else {
            memcpy(_senddata.mod.args, argp, args);
            _senddata.mod.q.arg_len = args;
        }
    } else {
        _senddata.mod.q.arg_len = 0;
    }
    if (sceSifCallRpc(&cd, LF_F_MOD_STOP, 0, &_senddata, sizeof(_senddata), &_senddata, 8, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    ret = _senddata.mod.p.id;
    *result = _senddata.mod.q.modres;
    return ret;
}

int sceSifUnloadModule(int modid)
{
    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (_lf_version()) {
        return -SCE_EVERSIONMISS;
    }
    _senddata.mod.p.id = modid;
    if (sceSifCallRpc(&cd, LF_F_MOD_UNLOAD, 0, &_senddata, 4, &_senddata, 4, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    return _senddata.mod.p.id;
}

int sceSifSearchModuleByName(const char *name)
{
    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (_lf_version()) {
        return -SCE_EVERSIONMISS;
    }
    strncpy(_senddata.load.path, name, LF_PATH_MAX);
    _senddata.load.path[LF_PATH_MAX - 1] = '\0';
    if (sceSifCallRpc(&cd, LF_F_SEARCH_MOD_BY_NAME, 0, &_senddata, sizeof(_senddata), &_senddata, 4, NULL, NULL) <
        0) {
        return -SCE_ECALLMISS;
    }
    return _senddata.load.arg_len;
}

int sceSifSearchModuleByAddress(const void *addr)
{
    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (_lf_version()) {
        return -SCE_EVERSIONMISS;
    }
    _senddata.mod.p.addr = addr;
    if (sceSifCallRpc(&cd, LF_F_SEARCH_MOD_BY_ADDRESS, 0, &_senddata, 4, &_senddata, 4, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    return _senddata.mod.p.id;
}

int sceSifLoadModuleBuffer(const void *addr, int args, const char *argp)
{
    int result;

    return _sceSifLoadModuleBuffer(addr, args, argp, &result);
}

int sceSifLoadStartModuleBuffer(const void *addr, int args, const char *argp, int *result)
{
    return _sceSifLoadModuleBuffer(addr, args, argp, result);
}

static int _sceSifLoadModule(const char *filename, int args, const char *argp, int *result, int fno)
{
    int ret;

    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (_lf_version()) {
        return -SCE_EVERSIONMISS;
    }
    strncpy(_senddata.load.path, filename, LF_PATH_MAX);
    _senddata.load.path[LF_PATH_MAX - 1] = '\0';
    if (argp != NULL) {
        if (args > LF_ARG_MAX) {
            memcpy(_senddata.load.args, argp, LF_ARG_MAX);
            _senddata.load.arg_len = LF_ARG_MAX;
        } else {
            memcpy(_senddata.load.args, argp, args);
            _senddata.load.arg_len = args;
        }
    } else {
        _senddata.load.args[0] = '\0';
        _senddata.load.arg_len = 0;
    }
    if (sceSifCallRpc(&cd, fno, 0, &_senddata, sizeof(_senddata), &_senddata, 8, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    ret = _senddata.load.arg_len;
    *result = _senddata.load.modres;
    return ret;
}

int sceSifLoadModule(const char *filename, int args, const char *argp)
{
    int result;

    return _sceSifLoadModule(filename, args, argp, &result, LF_F_MOD_LOAD);
}

int sceSifLoadStartModule(const char *filename, int args, const char *argp, int *result)
{
    return _sceSifLoadModule(filename, args, argp, result, LF_F_MOD_LOAD);
}

static int _sceSifLoadElfPart(const char *path, const char *secname, sceExecData *data, int fno)
{
    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (_lf_version()) {
        return -SCE_EVERSIONMISS;
    }
    strncpy(_senddata.elf.path, path, LF_PATH_MAX);
    _senddata.elf.path[LF_PATH_MAX - 1] = '\0';
    strncpy(_senddata.elf.secname, secname, LF_ARG_MAX);
    _senddata.elf.secname[LF_ARG_MAX - 1] = '\0';
    if (sceSifCallRpc(&cd, fno, 0, &_senddata, sizeof(_senddata), &_senddata, 16, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    if (_senddata.elf.epc == 0) {
        return -SCE_ELOADMISS;
    }
    data->epc = _senddata.elf.epc;
    data->gp = _senddata.elf.gp;
    return 0;
}

int sceSifLoadElfPart(const char *path, const char *secname, sceExecData *data)
{
    return _sceSifLoadElfPart(path, secname, data, LF_F_ELF_LOAD);
}

int sceSifLoadElf(const char *path, sceExecData *data)
{
    return _sceSifLoadElfPart(path, "all", data, LF_F_ELF_LOAD);
}

/* reads a byte (type 0), a halfword (1) or a word (2) of the IOP's memory */
int sceSifGetIopAddr(unsigned int addr, void *val, unsigned int type)
{
    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    if (type > 2) {
        return -SCE_ETYPEMISS;
    }
    _senddata.iop.p.iop_addr = addr;
    _senddata.iop.type = type;
    if (sceSifCallRpc(&cd, LF_F_GET_ADDR, 0, &_senddata, 32, &_senddata, 32, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    if (type == 0) {
        *(unsigned char *)val = _senddata.iop.p.b;
    } else if (type == 1) {
        *(unsigned short *)val = _senddata.iop.p.s;
    } else if (type == 2) {
        *(unsigned int *)val = _senddata.iop.p.l;
    } else {
        return -SCE_ETYPEMISS;
    }
    return 0;
}

/* writes a byte (type 0), a halfword (1) or a word (2) of the IOP's memory */
int sceSifSetIopAddr(unsigned int addr, void *val, unsigned int type)
{
    if (_lf_bind() < 0) {
        return -SCE_EBINDMISS;
    }
    _senddata.iop.p.iop_addr = addr;
    _senddata.iop.type = type;
    if (type == 0) {
        _senddata.iop.val.b = *(unsigned char *)val;
    } else if (type == 1) {
        _senddata.iop.val.s = *(unsigned short *)val;
    } else if (type == 2) {
        _senddata.iop.val.l = *(unsigned int *)val;
    } else {
        return -SCE_ETYPEMISS;
    }
    if (sceSifCallRpc(&cd, LF_F_SET_ADDR, 0, &_senddata, 32, &_senddata, 16, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    return 0;
}
