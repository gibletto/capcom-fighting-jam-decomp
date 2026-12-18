/* CRI ADX's PS2 sound output (RNA): each talk's voices are joints whose data DTR moves to the IOP, where the voices
   play. Settings that changed go to the IOP as commands each time DTX sends. */
#include "cri_adxps2.h"
#include "cri_dtr.h"
#include "cri_dtx.h"
#include "cri_sj.h"
#include "eekernel.h"
#include "sifdev.h"
#include "stddef.h"
#include "string.h"

#define PS2RNA_MAX_OBJ 16
#define PS2RNA_MAX_VOICE 32
#define PS2RNA_DEF_VOICE 16
#define PS2RNA_SFREQ 48000
#define PS2RNA_MAX_CMD 128

/* the IOP's functions DTX_CallUrpc runs */
#define PS2RNA_URPC_CREATE 8
#define PS2RNA_URPC_DESTROY 9
#define PS2RNA_URPC_SETUP_PSM 10
#define PS2RNA_URPC_RESTORE_SND 11
#define PS2RNA_URPC_INIT_SND 12
#define PS2RNA_URPC_FINISH_SND 13
#define PS2RNA_URPC_SETUP_DOLBY 14
#define PS2RNA_URPC_SHUTDOWN_DOLBY 15

/* the commands ps2rna_sndcbf sends */
#define PS2RNA_CMD_PLAYSW 2
#define PS2RNA_CMD_NCH 3
#define PS2RNA_CMD_SFREQ 4
#define PS2RNA_CMD_OUTVOL 5
#define PS2RNA_CMD_DISCARD 8
#define PS2RNA_CMD_OUTPAN 9
#define PS2RNA_CMD_STMTYPE 10
#define PS2RNA_CMD_PAUSEALL 11

typedef struct {
    Sint16 cmd;
    void *id; /* the talk on the IOP */
    Sint32 arg1;
    Sint32 arg2;
} PS2RNA_CMD;

/* what ps2rna_sndcbf fills */
typedef struct {
    Sint32 ncmd;
    Sint32 rsv[3];
    PS2RNA_CMD cmd[PS2RNA_MAX_CMD];
} PS2RNA_SNDBUF;

Char8 *volatile ps2rna_build = "\nPS2RNA Ver 1.22 Build:Sep 18 2003 10:00:13\n";

/* PS2RNA_SetOutVol's attenuation (0 to -999, in tenths of a dB) to the IOP's volume */
Sint32 ps2rna_dbtbl[1000] = {
    256, 253, 250, 247, 244, 241, 238, 236, 233, 230, 228, 225, 222, 220, 217, 215,
    212, 210, 208, 205, 203, 201, 198, 196, 194, 191, 189, 187, 185, 183, 181, 179,
    177, 175, 173, 171, 169, 167, 165, 163, 161, 159, 157, 156, 154, 152, 150, 149,
    147, 145, 143, 142, 140, 139, 137, 135, 134, 132, 131, 129, 128, 126, 125, 123,
    122, 121, 119, 118, 117, 115, 114, 113, 111, 110, 109, 107, 106, 105, 104, 103,
    101, 100, 99, 98, 97, 96, 95, 94, 92, 91, 90, 89, 88, 87, 86, 85,
    84, 83, 82, 81, 80, 80, 79, 78, 77, 76, 75, 74, 73, 72, 72, 71,
    70, 69, 68, 68, 67, 66, 65, 65, 64, 63, 62, 62, 61, 60, 60, 59,
    58, 57, 57, 56, 56, 55, 54, 54, 53, 52, 52, 51, 51, 50, 49, 49,
    48, 48, 47, 47, 46, 46, 45, 45, 44, 43, 43, 42, 42, 41, 41, 41,
    40, 40, 39, 39, 38, 38, 37, 37, 37, 36, 36, 35, 35, 34, 34, 34,
    33, 33, 32, 32, 32, 31, 31, 31, 30, 30, 30, 29, 29, 29, 28, 28,
    28, 27, 27, 27, 26, 26, 26, 25, 25, 25, 25, 24, 24, 24, 23, 23,
    23, 23, 22, 22, 22, 22, 21, 21, 21, 21, 20, 20, 20, 20, 19, 19,
    19, 19, 18, 18, 18, 18, 18, 17, 17, 17, 17, 17, 16, 16, 16, 16,
    16, 15, 15, 15, 15, 15, 15, 14, 14, 14, 14, 14, 14, 13, 13, 13,
    13, 13, 13, 12, 12, 12, 12, 12, 12, 12, 11, 11, 11, 11, 11, 11,
    11, 11, 10, 10, 10, 10, 10, 10, 10, 10, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
};
Sint32 ps2rna_max_voice = 0;
Sint32 ps2psj_iop_wksize = 0;
Sint32 ps2rna_setupvoice_flag = 0;
Sint32 ps2psj_iop_work0 = 0;
Sint32 ps2psj_iop_work = 0;
Sint8 ps2psj_alloc_flag = 0;
Sint32 ps2rna_psm_wksize = 0;
Sint32 ps2rna_psm_wk0 = 0;
Sint32 ps2rna_psm_wk = 0;
Sint32 ps2rna_psm_max_voice = 0;
Sint32 ps2rna_max_nste = 0;
Sint32 ps2rna_max_nmono = 0;
Sint32 ps2rna_dolby_flg = 0;
Sint32 ps2rna_ee_allpause = 0;
Sint32 ps2rna_iop_allpause = 0;
Sint32 ps2rna_init_cnt = 0;
Sint32 ps2rna_eewk = 0;
Sint32 ps2rna_iopwk0 = 0;
Sint32 ps2rna_iopwk = 0;
PS2PSJ_OBJ ps2psj_obj[PS2RNA_MAX_VOICE] = {0};
Sint8 ps2psj_sjuni_eewk[PS2RNA_MAX_VOICE][PS2PSJ_SJUNI_WKSIZE] = {0};
Sint8 ps2psj_sjiop_wk[0x80] = {0};
Sint8 ps2psj_sjiop_buf[0x80] = {0};
PS2RNA_OBJ ps2rna_obj[PS2RNA_MAX_OBJ] = {0};
DTX ps2rna_dtx = NULL;
Sint32 ps2rna_wklen = 0;
Sint8 ps2rna_ee_work[0x8D0] = {0};

void ps2rna_init_psj(void);
void ps2rna_finish_psj(void);
PS2PSJ ps2rna_get_psj(void);
void ps2rna_release_psj(PS2PSJ psj);
void ps2rna_rcvcbf(void *obj, void *buf, Sint32 bsize);
void ps2rna_sndcbf(void *obj, void *buf, Sint32 bsize);
void PS2RNA_InitIopSnd(void);
void PS2RNA_FinishIopSnd(void);
void PS2RNA_ExecHndl(ADXRNA rna);

/* sets how many stereo and mono voices there are room for (PS2RNA_Init's default is 16) */
void PS2RNA_SetupVoice(Sint32 nste, Sint32 nmono)
{
    Sint32 nvoice;

    if (nste < 0) {
        scePrintf("PS2RNA_SetupVoice:Illigal parameter(nste=%d).", nste);
        return;
    }
    if (nmono < 0) {
        scePrintf("PS2RNA_SetupVoice:Illigal parameter(nmono=%d).", nmono);
        return;
    }
    nvoice = nste * 2 + nmono;
    if (nvoice > PS2RNA_MAX_VOICE) {
        scePrintf("PS2RNA_SetupVoice:The set-up value exceeded maximum(MAX=%d).", PS2RNA_MAX_VOICE);
        return;
    }
    ps2rna_max_voice = nvoice;
    ps2rna_max_nste = nste;
    ps2rna_max_nmono = nmono;
    ps2psj_iop_wksize = nvoice * (PS2PSJ_SJIOP_WKSIZE + PS2PSJ_BSIZE);
    ps2rna_setupvoice_flag = 1;
}

/* each voice's joints: its remote joint on the IOP and its buffer there, the EE's joint that DTR fills and the
   SJX link between them */
void ps2rna_init_psj(void)
{
    PS2PSJ psj;
    Sint32 wk;
    Sint32 i;

    if (ps2rna_setupvoice_flag == 0) {
        ps2rna_max_voice = PS2RNA_DEF_VOICE;
        ps2psj_iop_wksize = PS2RNA_DEF_VOICE * (PS2PSJ_SJIOP_WKSIZE + PS2PSJ_BSIZE);
    }
    if (ps2psj_iop_work0 == 0) {
        ps2psj_iop_work0 = (Sint32)sceSifAllocIopHeap(ps2psj_iop_wksize + 0x40);
        if (ps2psj_iop_work0 == 0) {
            scePrintf("PS2RNA: E01112903: Failed, sceSifAllocIopHeap(%d) in ps2rna_init_psj\n",
                      ps2psj_iop_wksize + 0x40);
            for (;;) {
            }
        }
        scePrintf("PS2RNA: sceSifAllocIopHeap(%d) ret=0x%08x\n", ps2psj_iop_wksize + 0x40, ps2psj_iop_work0);
        ps2psj_iop_work = (ps2psj_iop_work0 + 0x40) & ~0x3F;
        ps2psj_alloc_flag = 1;
    }
    memset(ps2psj_obj, 0, sizeof(ps2psj_obj));
    wk = ps2psj_iop_work;
    for (i = 0; i < ps2rna_max_voice; i++) {
        psj = &ps2psj_obj[i];
        psj->used = 0;
        if (wk & 0x3F) {
            scePrintf("E0110101: ps2rna_init_psj wk size error\n");
            for (;;) {
            }
        }
        psj->sjiop = SJUNI_CreateRmt(SJUNI_MODE_JOIN, (Sint8 *)wk, PS2PSJ_SJIOP_WKSIZE);
        wk += PS2PSJ_SJIOP_WKSIZE;
        if (psj->sjiop == NULL) {
            scePrintf("E0110102: ps2rna_init_psj: can't creat SJUNI_CreaetRmt\n");
            for (;;) {
            }
        }
        if (wk & 0x3F) {
            scePrintf("E0110103: ps2rna_init_psj: wk size error\n");
            for (;;) {
            }
        }
        psj->sjtmp = SJUNI_Create(SJUNI_MODE_JOIN, ps2psj_sjuni_eewk[i], PS2PSJ_SJUNI_WKSIZE);
        if (psj->sjtmp == NULL) {
            scePrintf("E0110104: ps2rna_init_psj: can't creat SJUNI_Creaet\n");
            for (;;) {
            }
        }
        psj->ck.data = (Sint8 *)wk;
        psj->ck.len = PS2PSJ_BSIZE;
        psj->sjtmp->vtbl->PutChunk(psj->sjtmp, SJ_LIN_FREE, &psj->ck);
        wk += PS2PSJ_BSIZE;
        psj->sjx = SJX_Create(psj->sjtmp, psj->sjiop, 1);
        if (psj->sjx == NULL) {
            scePrintf("E0110105: ps2rna_init_psj: can't creat SJX_Create\n");
            for (;;) {
            }
        }
    }
}

void ps2rna_finish_psj(void)
{
    PS2PSJ psj;
    Sint32 i;

    for (i = 0; i < ps2rna_max_voice; i++) {
        psj = &ps2psj_obj[i];
        if (psj->sjiop != NULL) {
            SJRMT_Destroy(psj->sjiop);
        }
        if (psj->sjtmp != NULL) {
            psj->sjtmp->vtbl->Destroy(psj->sjtmp);
        }
        if (psj->sjx != NULL) {
            SJX_Destroy(psj->sjx);
        }
        memset(psj, 0, sizeof(PS2PSJ_OBJ));
    }
    if (ps2psj_alloc_flag == 1) {
        sceSifFreeIopHeap((void *)ps2psj_iop_work0);
        ps2psj_iop_work0 = 0;
        ps2psj_alloc_flag = 0;
    }
}

PS2PSJ ps2rna_get_psj(void)
{
    PS2PSJ psj = NULL;
    Sint32 i;

    for (i = 0; i < ps2rna_max_voice; i++) {
        psj = &ps2psj_obj[i];
        if (psj->used == 0) {
            break;
        }
    }
    if (i == ps2rna_max_voice) {
        return NULL;
    }
    psj->used = 1;
    return psj;
}

void ps2rna_release_psj(PS2PSJ psj)
{
    psj->used = 0;
}

void ps2rna_rcvcbf(void *obj, void *buf, Sint32 bsize)
{
    Sint32 n;
    Sint32 i;

    if (buf == NULL) {
        for (;;) {
        }
    }
    n = *(Sint32 *)buf;
    for (i = 0; i < n; i++) {
    }
}

/* puts each talk's changed settings in buf as commands, up to PS2RNA_MAX_CMD */
void ps2rna_sndcbf(void *obj, void *buf, Sint32 bsize)
{
    PS2RNA_SNDBUF *sbuf = buf;
    PS2RNA_CMD *cmd = sbuf->cmd;
    ADXRNA rna;
    Sint32 n = 0;
    Sint32 i;
    Sint32 ch;

    for (i = 0; i < PS2RNA_MAX_OBJ; i++) {
        rna = &ps2rna_obj[i];
        if (rna->used != 1) {
            continue;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (ps2rna_ee_allpause != ps2rna_iop_allpause) {
            cmd[n].cmd = PS2RNA_CMD_PAUSEALL;
            cmd[n].id = NULL;
            cmd[n].arg1 = ps2rna_ee_allpause;
            n++;
            ps2rna_iop_allpause = ps2rna_ee_allpause;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (rna->discardsw != rna->discardsw_old) {
            cmd[n].cmd = PS2RNA_CMD_DISCARD;
            cmd[n].id = rna->id;
            cmd[n].arg1 = rna->discardsw;
            n++;
            rna->discardsw_old = rna->discardsw;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (rna->playsw == 0 && rna->playsw_old == 1) {
            cmd[n].cmd = PS2RNA_CMD_PLAYSW;
            cmd[n].id = rna->id;
            cmd[n].arg1 = rna->playsw;
            n++;
            rna->playsw_old = rna->playsw;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (rna->stmtype != rna->stmtype_old) {
            cmd[n].cmd = PS2RNA_CMD_STMTYPE;
            cmd[n].id = rna->id;
            cmd[n].arg1 = rna->stmtype;
            n++;
            rna->stmtype_old = rna->stmtype;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (rna->outnch != rna->outnch_old) {
            cmd[n].cmd = PS2RNA_CMD_NCH;
            cmd[n].id = rna->id;
            cmd[n].arg1 = rna->outnch;
            n++;
            rna->outnch_old = rna->outnch;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (rna->sfreq != rna->sfreq_old) {
            cmd[n].cmd = PS2RNA_CMD_SFREQ;
            cmd[n].id = rna->id;
            cmd[n].arg1 = rna->sfreq;
            n++;
            rna->sfreq_old = rna->sfreq;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (rna->outvol != rna->outvol_old) {
            cmd[n].cmd = PS2RNA_CMD_OUTVOL;
            cmd[n].id = rna->id;
            cmd[n].arg2 = ps2rna_dbtbl[-rna->outvol];
            cmd[n].arg1 = 0;
            n++;
            rna->outvol_old = rna->outvol;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (n == PS2RNA_MAX_CMD - 1) {
            goto end;
        }
        for (ch = 0; ch < rna->outnch; ch++) {
            if (rna->outpan[ch] != rna->outpan_old[ch]) {
                cmd[n].cmd = PS2RNA_CMD_OUTPAN;
                cmd[n].id = rna->id;
                cmd[n].arg1 = ch;
                cmd[n].arg2 = rna->outpan[ch];
                n++;
                rna->outpan_old[ch] = rna->outpan[ch];
            }
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
        if (rna->playsw == 1 && rna->playsw_old == 0) {
            cmd[n].cmd = PS2RNA_CMD_PLAYSW;
            cmd[n].id = rna->id;
            cmd[n].arg1 = rna->playsw;
            n++;
            rna->playsw_old = rna->playsw;
        }
        if (n == PS2RNA_MAX_CMD) {
            goto end;
        }
    }
end:
    sbuf->ncmd = n;
}

void PS2RNA_Init(void)
{
    Sint32 sbuf[3];

    ps2rna_build; /* keeps the version string in the link */
    if (ps2rna_init_cnt == 0) {
        SJRMT_Init();
        SJX_Init();
        DTX_Init();
        PS2RNA_InitIopSnd();
        ps2rna_init_psj();
        memset(ps2rna_ee_work, 0, sizeof(ps2rna_ee_work));
        ps2rna_wklen = 0x880;
        ps2rna_eewk = ((Sint32)ps2rna_ee_work + 0x40) & ~0x3F;
        if (ps2rna_iopwk0 == 0) {
            ps2rna_iopwk0 = (Sint32)sceSifAllocIopHeap(sizeof(ps2rna_ee_work));
            if (ps2rna_iopwk0 == 0) {
                scePrintf("PS2RNA: E01112902: Failed, sceSifAllocIopHeap(%d) in PS2RNA_Init.", sizeof(ps2rna_ee_work));
                for (;;) {
                }
            }
        }
        scePrintf("PS2RNA: sceSifAllocIopHeap(%d) ret=0x%08x\n", sizeof(ps2rna_ee_work), ps2rna_iopwk0);
        ps2rna_iopwk = (ps2rna_iopwk0 + 0x40) & ~0x3F;
        ps2rna_dtx = DTX_Create(1, (void *)ps2rna_eewk, ps2rna_iopwk, ps2rna_wklen);
        if (ps2rna_dtx == NULL) {
            scePrintf("E0100302: PS2RNA_Init can't create DTX\n");
            for (;;) {
            }
        }
        DTX_SetRcvCbf(ps2rna_dtx, ps2rna_rcvcbf, NULL);
        DTX_SetSndCbf(ps2rna_dtx, ps2rna_sndcbf, NULL);
        if (ps2rna_psm_wk0 == 0) {
            ps2rna_psm_max_voice = ps2rna_max_voice;
            ps2rna_psm_wksize = (ps2rna_max_voice << 10) + 0x40;
            ps2rna_psm_wk0 = (Sint32)sceSifAllocIopHeap(ps2rna_psm_wksize);
            if (ps2rna_psm_wk0 == 0) {
                scePrintf("E02041101: Failed, sceSifAllocIopHeap(%d) in PS2RNA_Init.", ps2rna_psm_wksize);
                for (;;) {
                }
            }
            scePrintf("PS2RNA: sceSifAllocIopHeap(%d) ret=0x%08x\n", ps2rna_psm_wksize, ps2rna_psm_wk0);
        }
        ps2rna_psm_wk = (ps2rna_psm_wk0 + 0x3F) & ~0x3F;
        sbuf[0] = ps2rna_psm_max_voice;
        sbuf[1] = ps2rna_psm_wk;
        sbuf[2] = ps2rna_psm_wksize;
        DTX_CallUrpc(PS2RNA_URPC_SETUP_PSM, sbuf, 3, NULL, 0);
    }
    ps2rna_init_cnt++;
}

void PS2RNA_RestoreIopSnd(Sint32 mode)
{
    Sint32 sbuf[1];

    sbuf[0] = mode;
    DTX_CallUrpc(PS2RNA_URPC_RESTORE_SND, sbuf, 1, NULL, 0);
}

void PS2RNA_InitIopSnd(void)
{
    DTX_CallUrpc(PS2RNA_URPC_INIT_SND, NULL, 0, NULL, 0);
    ps2rna_ee_allpause = 0;
    ps2rna_iop_allpause = 0;
}

void PS2RNA_FinishIopSnd(void)
{
    DTX_CallUrpc(PS2RNA_URPC_FINISH_SND, NULL, 0, NULL, 0);
}

void PS2RNA_SetupDolby(void)
{
    if (ps2rna_dolby_flg != 1) {
        DTX_CallUrpc(PS2RNA_URPC_SETUP_DOLBY, NULL, 0, NULL, 0);
        ps2rna_dolby_flg = 1;
    }
}

void PS2RNA_ShutdownDolby(void)
{
    if (ps2rna_dolby_flg != 0) {
        DTX_CallUrpc(PS2RNA_URPC_SHUTDOWN_DOLBY, NULL, 0, NULL, 0);
        ps2rna_dolby_flg = 0;
    }
}

/* type 1 needs PS2RNA_SetupDolby first */
void PS2RNA_SetStmType(ADXRNA rna, Sint32 type)
{
    if (rna->stmtype != type) {
        if (ps2rna_dolby_flg != 0 || type != 1) {
            rna->stmtype = (Sint8)type;
        }
    }
}

void PS2RNA_Finish(void)
{
    if (--ps2rna_init_cnt == 0) {
        sceSifFreeIopHeap((void *)ps2rna_psm_wk0);
        ps2rna_psm_wk0 = 0;
        DTX_Destroy(ps2rna_dtx);
        ps2rna_dtx = NULL;
        sceSifFreeIopHeap((void *)ps2rna_iopwk0);
        ps2rna_iopwk0 = 0;
        ps2rna_finish_psj();
        PS2RNA_FinishIopSnd();
        DTX_Finish();
        SJX_Finish();
        SJRMT_Finish();
    }
}

ADXRNA PS2RNA_Create(SJ *sjo, Sint32 nch)
{
    ADXRNA rna;
    Sint32 sbuf[4];
    Sint32 rbuf[1];
    Sint32 i;

    for (i = 0; i < PS2RNA_MAX_OBJ; i++) {
        rna = &ps2rna_obj[i];
        if (rna->used == 0) {
            break;
        }
    }
    if (i == PS2RNA_MAX_OBJ) {
        return NULL;
    }
    memset(rna, 0, sizeof(PS2RNA_OBJ));
    rna->nch = nch;
    for (i = 0; i < nch; i++) {
        rna->psj[i] = ps2rna_get_psj();
        if (rna->psj[i] == NULL) {
            Sint32 j;

            scePrintf("E1072601: not enough PSJ handle\n");
            for (j = 0; j < nch; j++) {
                if (rna->psj[j] != NULL) {
                    ps2rna_release_psj(rna->psj[j]);
                }
            }
            return NULL;
        }
    }
    sbuf[0] = nch;
    sbuf[1] = 0;
    for (i = 0; i < nch; i++) {
        sbuf[2 + i] = (Sint32)rna->psj[i]->sjiop;
    }
    rna->id = (void *)DTX_CallUrpc(PS2RNA_URPC_CREATE, sbuf, 4, rbuf, 1);
    if (rna->id == NULL) {
        scePrintf("E0100401: can't create PS2RNA of IOP\n");
        return NULL;
    }
    for (i = 0; i < nch; i++) {
        rna->dtr[i] = DTR_Create(sjo[i], rna->psj[i]->sjtmp);
        if (rna->dtr[i] == NULL) {
            Sint32 j;

            scePrintf("E1072602: can't create DTR handle\n");
            for (j = 0; j < nch; j++) {
                if (rna->dtr[j] != NULL) {
                    DTR_Destroy(rna->dtr[j]);
                }
                if (rna->id != NULL) {
                    sbuf[0] = (Sint32)rna->id;
                    DTX_CallUrpc(PS2RNA_URPC_DESTROY, sbuf, 1, NULL, 0);
                }
                if (rna->psj[j] != NULL) {
                    ps2rna_release_psj(rna->psj[j]);
                }
            }
            return NULL;
        }
    }
    for (i = 0; i < nch; i++) {
        rna->sjo[i] = sjo[i];
    }
    rna->playsw = 0;
    rna->playsw_old = 0;
    rna->outnch = nch;
    rna->outnch_old = nch;
    rna->outvol = 0;
    rna->outvol_old = 0;
    rna->stmtype = 0;
    rna->stmtype_old = 0;
    rna->discardsw = 0;
    rna->discardsw_old = 0;
    for (i = 0; i < nch; i++) {
        rna->outpan[i] = 0;
        rna->outpan_old[i] = 0;
    }
    rna->transsw = 0;
    rna->dtrstop = 1;
    rna->rsv = 0;
    rna->bsize = sjo[0]->vtbl->GetNumData(sjo[0], SJ_LIN_DATA) + sjo[0]->vtbl->GetNumData(sjo[0], SJ_LIN_FREE);
    rna->iopbsize = PS2PSJ_BSIZE;
    rna->used = 1;
    return rna;
}

void PS2RNA_Destroy(ADXRNA rna)
{
    Sint32 sbuf[1];
    Sint32 i;

    for (i = 0; i < rna->nch; i++) {
        if (rna->dtr[i] != NULL) {
            DTR_Destroy(rna->dtr[i]);
        }
    }
    sbuf[0] = (Sint32)rna->id;
    DTX_CallUrpc(PS2RNA_URPC_DESTROY, sbuf, 1, NULL, 0);
    for (i = 0; i < rna->nch; i++) {
        if (rna->psj[i] != NULL) {
            ps2rna_release_psj(rna->psj[i]);
        }
    }
    rna->used = 0;
}

void PS2RNA_Start(ADXRNA rna)
{
    scePrintf("PS2RNA_Start: not implemented\n");
}

void PS2RNA_Stop(ADXRNA rna)
{
    PS2RNA_SetTransSw(rna, 0);
    PS2RNA_SetPlaySw(rna, 0);
}

void PS2RNA_SetTransSw(ADXRNA rna, Sint32 sw)
{
    Sint32 nch = rna->outnch;
    Sint32 i;

    rna->transsw = sw;
    if (sw != 1) {
        for (i = 0; i < nch; i++) {
            DTR_Stop(rna->dtr[i]);
            rna->dtrstop = 1;
            rna->transsw = 0;
        }
    }
}

void PS2RNA_SetPlaySw(ADXRNA rna, Sint32 sw)
{
    rna->playsw = sw;
}

void PS2RNA_PauseAll(Sint32 sw)
{
    ps2rna_ee_allpause = sw;
}

Sint32 PS2RNA_GetStatPauseAll(void)
{
    return ps2rna_ee_allpause;
}

void PS2RNA_SetDiscardSw(ADXRNA rna, Sint32 sw)
{
    rna->discardsw = sw;
}

void PS2RNA_ClearBuf(ADXRNA rna)
{
    scePrintf("PS2RNA_ClearBuf: not implemented\n");
}

void PS2RNA_SetPcmType(ADXRNA rna, Sint32 type)
{
    scePrintf("PS2RNA_SetPcmType: not implemented\n");
}

void PS2RNA_GetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale)
{
    *ncount = 0;
    *tscale = PS2RNA_SFREQ;
}

Sint32 PS2RNA_GetNumData(ADXRNA rna)
{
    SJ sj = rna->psj[0]->sjtmp;

    return (PS2PSJ_BSIZE - sj->vtbl->GetNumData(sj, SJ_LIN_FREE)) / (Sint32)sizeof(Sint16);
}

Sint32 PS2RNA_GetNumRoom(ADXRNA rna)
{
    SJ sj = rna->psj[0]->sjtmp;

    return sj->vtbl->GetNumData(sj, SJ_LIN_FREE) / (Sint32)sizeof(Sint16);
}

/* starts the transfers once every voice's joint on the EE is empty */
void PS2RNA_ExecHndl(ADXRNA rna)
{
    SJCK ck;
    Sint32 n;
    Sint32 i;

    if (rna->transsw != 1) {
        return;
    }
    n = 0;
    for (i = 0; i < rna->outnch; i++) {
        if (DTR_GetStat(rna->dtr[i]) != DTR_STAT_EXEC) {
            if (rna->psj[i]->sjtmp->vtbl->GetNumData(rna->psj[i]->sjtmp, SJ_LIN_FREE) == rna->iopbsize) {
                n++;
            }
        }
    }
    if (n != rna->outnch) {
        return;
    }
    for (i = 0; i < rna->outnch; i++) {
        rna->psj[i]->sjtmp->vtbl->GetChunk(rna->psj[i]->sjtmp, SJ_LIN_FREE, SJCK_LEN_MAX, &ck);
        rna->psj[i]->sjtmp->vtbl->PutChunk(rna->psj[i]->sjtmp, SJ_LIN_FREE, &ck);
        rna->psj[i]->sjtmp->vtbl->GetChunk(rna->psj[i]->sjtmp, SJ_LIN_FREE, SJCK_LEN_MAX, &ck);
        if (ck.len != rna->iopbsize) {
            for (;;) {
            }
        }
        rna->psj[i]->sjtmp->vtbl->PutChunk(rna->psj[i]->sjtmp, SJ_LIN_FREE, &ck);
        rna->discardsw = 0;
        DTR_Start(rna->dtr[i]);
    }
}

void PS2RNA_ExecServer(void)
{
    ADXRNA rna;
    Sint32 i;

    RNACRS_Lock();
    rna = ps2rna_obj;
    for (i = 0; i < PS2RNA_MAX_OBJ; i++, rna++) {
        if (rna->used == 1) {
            PS2RNA_ExecHndl(rna);
        }
    }
    RNACRS_Unlock();
    DTR_ExecServer();
    SJX_ExecServer();
}

void PS2RNA_SetStartSmpl(ADXRNA rna, Sint32 smpl)
{
    scePrintf("PS2RNA_SetStartSmpl: not implemented\n");
}

void PS2RNA_SetNumChan(ADXRNA rna, Sint32 nch)
{
    rna->outnch = nch;
}

/* only 48000 Hz over an even number */
void PS2RNA_SetSfreq(ADXRNA rna, Sint32 sfreq)
{
    if (PS2RNA_SFREQ % sfreq != 0) {
        scePrintf("sampling frequency=%d[Hz]\n", sfreq);
        for (;;) {
        }
    }
    if (sfreq != PS2RNA_SFREQ && (PS2RNA_SFREQ / sfreq) & 1) {
        scePrintf("sampling frequency=%d[Hz]\n", sfreq);
        for (;;) {
        }
    }
    rna->sfreq = sfreq;
}

void PS2RNA_SetOutVol(ADXRNA rna, Sint32 vol)
{
    if (vol > 0) {
        vol = 0;
    }
    if (vol < -999) {
        vol = -999;
    }
    rna->outvol = vol;
}

void PS2RNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan)
{
    Sint32 p;

    if (pan < -15) {
        p = -15;
    } else {
        p = pan;
    }
    if (p > 15) {
        p = 15;
    }
    rna->outpan[ch] = p;
}

void PS2RNA_SetOutBalance(ADXRNA rna, Sint32 bal)
{
    Sint32 ch;

    for (ch = 0; ch < rna->nch; ch++) {
        PS2RNA_SetOutPan(rna, ch, bal);
    }
    rna->outbal = bal;
}

void PS2RNA_SetBitPerSmpl(ADXRNA rna, Sint32 bps)
{
    if (bps != 16) {
        scePrintf("PS2RNA_SetBitPerSmpl: not support %d bps\n", bps);
    }
}

Sint32 PS2RNA_GetStartSmpl(ADXRNA rna)
{
    scePrintf("PS2RNA_GetStartSmpl: not implemented\n");
    return 0;
}

Sint32 PS2RNA_GetSfreq(ADXRNA rna)
{
    return rna->sfreq;
}

Sint32 PS2RNA_GetOutVol(ADXRNA rna)
{
    return rna->outvol;
}

Sint32 PS2RNA_GetOutPan(ADXRNA rna, Sint32 ch)
{
    return rna->outpan[ch];
}

Sint32 PS2RNA_GetOutBalance(ADXRNA rna)
{
    return rna->outbal;
}

Sint32 PS2RNA_GetBitPerSmpl(ADXRNA rna)
{
    return 16;
}

Sint32 PS2RNA_IsOverflow(ADXRNA rna)
{
    scePrintf("PS2RNA_IsOverflow: not implemented\n");
    return 0;
}

void PS2RNA_ClearOverflow(ADXRNA rna)
{
    scePrintf("PS2RNA_ClearOverflow: not implemented\n");
}

void PS2RNA_Flush(ADXRNA rna)
{
}

Sint32 PS2RNA_DiscardData(ADXRNA rna, Sint32 nsmpl)
{
    scePrintf("PS2RNA_DiscardData: not implemented\n");
    return 0;
}

void PS2RNA_SetTotalNumSmpl(ADXRNA rna, Sint32 nsmpl)
{
    scePrintf("PS2RNA_SetTotalNumSmpl: not implemented\n");
}

Sint32 PS2RNA_SetStmHdInfo(ADXRNA rna, void *info)
{
    scePrintf("PS2RNA_SetStmHdInfo: not implemented\n");
    return 0;
}

SJ PS2RNA_GetSjtmp(ADXRNA rna, Sint32 ch)
{
    return rna->psj[ch]->sjtmp;
}

SJ PS2RNA_GetSjiop(ADXRNA rna, Sint32 ch)
{
    return rna->psj[ch]->sjiop;
}
