/* libcdvd's read: sectors from the disc into the EE's memory, the callback told when they're in. */
#include "eekernel.h"
#include "libcdvd.h"
#include "libcdvd_rpc.h"
#include "sifcmd.h"
#include "stddef.h"

/* the read command's packet */
typedef struct {
    unsigned int lsn;
    unsigned int sectors;
    void *buf;
    sceCdRMode mode;
    void *intr_data;
    void *cur_pos;
} CD_READ_PKT;

int sceCdRead(unsigned int lsn, unsigned int sectors, void *buf, sceCdRMode *mode)
{
    CD_READ_PKT *pkt = (CD_READ_PKT *)_sceCd_ncmdsdata;
    int size;

    if ((_sceCd_ee_read_mode & 1) == 0 && sceCdNcmdDiskReady() == SCECdNotReady) {
        return 0;
    }
    if (_sceCd_ncmd_prechk(4) == 0) {
        return 0;
    }
    pkt->lsn = lsn;
    pkt->sectors = sectors;
    pkt->buf = buf;
    pkt->mode.trycount = mode->trycount;
    pkt->mode.spindlctrl = mode->spindlctrl;
    pkt->mode.datapattern = mode->datapattern;
    pkt->intr_data = _sceCd_rd_intr_data;
    pkt->cur_pos = _sceCd_Read_cur_pos;
    switch (mode->datapattern) {
    case SCECdSecS2048:
        size = sectors * 2048;
        break;
    case SCECdSecS2328:
        size = sectors * 2328;
        break;
    case SCECdSecS2340:
        size = sectors * 2340;
        break;
    default:
        size = sectors * 2048;
        break;
    }
    _sceCd_Read_cur_pos[0] = 0;
    if ((_sceCd_ee_read_mode & 2) == 0) {
        sceSifWriteBackDCache(buf, size);
    }
    sceSifWriteBackDCache(_sceCd_rd_intr_data, sizeof(_sceCd_rd_intr_data));
    sceSifWriteBackDCache(pkt, sizeof(CD_READ_PKT));
    sceSifWriteBackDCache(_sceCd_Read_cur_pos, 4);
    if (SCE_CD_debug > 0) {
        scePrintf("call cdread cmd\n");
    }
    sceCdCbfunc_num = SCECdFuncRead;
    _sceCd_c_cb_sem = 1;
    if (sceSifCallRpc(&_sceCd_cd_ncmd, 1, SIF_RPCM_NOWAIT, pkt, sizeof(CD_READ_PKT), NULL, 0, _sceCd_cd_read_intr,
                      _sceCd_rd_intr_data) < 0) {
        sceCdCbfunc_num = 0;
        _sceCd_c_cb_sem = 0;
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("cdread end\n");
    }
    return 1;
}
