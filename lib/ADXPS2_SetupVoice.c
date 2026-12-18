/* CRI ADX's voices on the PS2: ADXRNA, the renderer ADXT plays through, passed on to PS2RNA. */
#include "cri_adxps2.h"
#include "eekernel.h"

void ADXPS2_SetupVoice(Sint32 mode, Sint32 nvoice)
{
    PS2RNA_SetupVoice(mode, nvoice);
}

/* samples waiting in a voice's joints, on the EE and on the IOP */
Uint32 ADXPS2_GetNumDataSjtmp(ADXT adxt, Sint32 ch)
{
    SJ sj = adxt->rna->psj[ch]->sjtmp;

    return sj->vtbl->GetNumData(sj, SJ_LIN_DATA) / sizeof(Sint16);
}

Uint32 ADXPS2_GetNumRoomSjtmp(ADXT adxt, Sint32 ch)
{
    SJ sj = adxt->rna->psj[ch]->sjtmp;

    return sj->vtbl->GetNumData(sj, SJ_LIN_FREE) / sizeof(Sint16);
}

Uint32 ADXPS2_GetNumDataSjiop(ADXT adxt, Sint32 ch)
{
    return SJRMT_GetNumData(adxt->rna->psj[ch]->sjiop, SJ_LIN_DATA) / sizeof(Sint16);
}

Uint32 ADXPS2_GetNumRoomSjiop(ADXT adxt, Sint32 ch)
{
    return SJRMT_GetNumData(adxt->rna->psj[ch]->sjiop, SJ_LIN_FREE) / sizeof(Sint16);
}

void ADXPS2_RestoreIopSnd(Sint32 mode)
{
    PS2RNA_RestoreIopSnd(mode);
}

void ADXPS2_BeginDolbyDigital(void)
{
    PS2RNA_SetupDolby();
}

void ADXPS2_EndDolbyDigital(void)
{
    PS2RNA_ShutdownDolby();
}

void ADXPS2_SetStmType(ADXT adxt, Sint32 type)
{
    PS2RNA_SetStmType(adxt->rna, type);
}

void ADXRNA_Init(void)
{
    PS2RNA_Init();
}

void ADXRNA_Finish(void)
{
    PS2RNA_Finish();
}

void ADXRNA_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj)
{
}

ADXRNA ADXRNA_Create(SJ *sjo, Sint32 nch)
{
    return PS2RNA_Create(sjo, nch);
}

void ADXRNA_Destroy(ADXRNA rna)
{
    PS2RNA_SetPlaySw(rna, 0);
    PS2RNA_SetTransSw(rna, 0);
    PS2RNA_Destroy(rna);
}

void ADXRNA_Start(ADXRNA rna)
{
    PS2RNA_Start(rna);
}

void ADXRNA_Stop(ADXRNA rna)
{
    PS2RNA_Stop(rna);
}

void ADXRNA_SetTransSw(ADXRNA rna, Sint32 sw)
{
    PS2RNA_SetTransSw(rna, sw);
}

void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 sw)
{
    PS2RNA_SetPlaySw(rna, sw);
}

void ADXRNA_GetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale)
{
    PS2RNA_GetTime(rna, ncount, tscale);
}

Sint32 ADXRNA_GetNumData(ADXRNA rna)
{
    return PS2RNA_GetNumData(rna);
}

Sint32 ADXRNA_GetNumRoom(ADXRNA rna)
{
    return PS2RNA_GetNumRoom(rna);
}

Sint32 ADXRNA_GetStat(ADXRNA rna)
{
    scePrintf("ADXRNA_GetStat: not implemented\n");
    while (1) {
    }
}

void ADXRNA_ExecServer(void)
{
    PS2RNA_ExecServer();
}

void ADXRNA_SetStartSmpl(ADXRNA rna, Sint32 smpl)
{
    PS2RNA_SetStartSmpl(rna, smpl);
}

void ADXRNA_SetNumChan(ADXRNA rna, Sint32 nch)
{
    PS2RNA_SetNumChan(rna, nch);
}

void ADXRNA_SetSfreq(ADXRNA rna, Sint32 sfreq)
{
    PS2RNA_SetSfreq(rna, sfreq);
}

void ADXRNA_SetOutVol(ADXRNA rna, Sint32 vol)
{
    PS2RNA_SetOutVol(rna, vol);
}

void ADXRNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan)
{
    PS2RNA_SetOutPan(rna, ch, pan);
}

void ADXRNA_SetOutBalance(ADXRNA rna, Sint32 bal)
{
    PS2RNA_SetOutBalance(rna, bal);
}

void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 bps)
{
    PS2RNA_SetBitPerSmpl(rna, bps);
}

Sint32 ADXRNA_GetSfreq(ADXRNA rna)
{
    return PS2RNA_GetSfreq(rna);
}

Sint32 ADXRNA_GetOutVol(ADXRNA rna)
{
    return PS2RNA_GetOutVol(rna);
}

Sint32 ADXRNA_GetOutPan(ADXRNA rna, Sint32 ch)
{
    return PS2RNA_GetOutPan(rna, ch);
}

Sint32 ADXRNA_GetOutBalance(ADXRNA rna)
{
    return PS2RNA_GetOutBalance(rna);
}

Sint32 ADXRNA_GetBitPerSmpl(ADXRNA rna)
{
    return PS2RNA_GetBitPerSmpl(rna);
}

Sint32 ADXRNA_DiscardData(ADXRNA rna, Sint32 nsmpl)
{
    return PS2RNA_DiscardData(rna, nsmpl);
}

/* PS2RNA has none of these */
void ADXRNA_ClearBuf(ADXRNA rna)
{
}

void ADXRNA_SetPcmType(ADXRNA rna, Sint32 type)
{
}

void ADXRNA_SetTotalNumSmpl(ADXRNA rna, Sint32 nsmpl)
{
}

void ADXRNA_SetWavFname(ADXRNA rna, Char8 *fname)
{
}

void ADXRNA_PauseAll(Sint32 sw)
{
    PS2RNA_PauseAll(sw);
}

Sint32 ADXRNA_GetStatPauseAll(void)
{
    return PS2RNA_GetStatPauseAll();
}

Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, void *info)
{
    PS2RNA_SetStmHdInfo(rna, info);
    return 0;
}
