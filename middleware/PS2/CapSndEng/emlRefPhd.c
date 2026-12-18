/* Reading a bank's PHD: a program's splits, and the voice settings for a note. */
#include "eml.h"
#include "string.h"

#define PAN_CENTRE 64

/* the chunk or parameter block at a byte offset into a PHD */
#define PHD_AT(base, offset) ((void *)((char *)(base) + (offset)))

static inline int IsSafeHeadChunk(_ps2_head_chunk *pHEAD) {
    if (strncmp((char *)pHEAD, "Head", 4) == 0) {
        return 1;
    }
    return 0;
}

static inline int IsSafeProgChunk(_ps2_prog_chunk *pPROG) {
    if (strncmp((char *)pPROG, "Prog", 4) == 0) {
        return 1;
    }
    return 0;
}

static inline int IsSafeSmplChunk(_ps2_smpl_chunk *pSMPL) {
    if (strncmp((char *)pSMPL, "Smpl", 4) == 0) {
        return 1;
    }
    return 0;
}

static inline int IsSafeVagiChunk(_ps2_vagi_chunk *pVAGI) {
    if (strncmp((char *)pVAGI, "Vagi", 4) == 0) {
        return 1;
    }
    return 0;
}

int GetNumSplit(_ps2_head_chunk *pHEAD, unsigned char prog) {
    _ps2_prog_chunk *pPROG;
    unsigned int offset;

    if (IsSafeHeadChunk(pHEAD) != 1) {
        return -1;
    }
    pPROG = PHD_AT(pHEAD, pHEAD->progChunkOffset);
    if (IsSafeProgChunk(pPROG) != 1) {
        return -2;
    }
    if (pPROG->maxProgNum < prog) {
        return -11;
    }
    offset = pPROG->progParamOffset[prog];
    if (offset == -1) {
        return -11;
    }
    return ((_ps2_prog_param *)PHD_AT(pPROG, offset))->nSplit;
}

int GetPhdParam(CSE_PHDPADDR *pHDPA, _ps2_head_chunk *pHEAD, unsigned char prog, unsigned char note,
                unsigned char index) {
    _ps2_prog_chunk *pPROG;
    _ps2_smpl_chunk *pSMPL;
    _ps2_vagi_chunk *pVAGI;
    _ps2_split_block *pSBLK;
    _ps2_prog_param *pPPRM;
    _ps2_smpl_param *pSPRM;
    _ps2_vagi_param *pVPRM;

    pPROG = PHD_AT(pHEAD, pHEAD->progChunkOffset);
    pSMPL = PHD_AT(pHEAD, pHEAD->smplChunkOffset);
    pVAGI = PHD_AT(pHEAD, pHEAD->vagiChunkOffset);
    if (IsSafeHeadChunk(pHEAD) != 1) {
        return -1;
    }
    if (IsSafeProgChunk(pPROG) != 1) {
        return -2;
    }
    if (IsSafeSmplChunk(pSMPL) != 1) {
        return -3;
    }
    if (IsSafeVagiChunk(pVAGI) != 1) {
        return -4;
    }
    pPPRM = PHD_AT(pPROG, pPROG->progParamOffset[prog]);
    pSBLK = &pPPRM->splitBlock[index];
    pSPRM = &pSMPL->smplParam[pSBLK->sampleIndex];
    pVPRM = &pVAGI->vagiParam[pSPRM->vagiIndex];
    if (!(pSBLK->lowKey > note) && !(note > pSBLK->highKey)) {
        pHDPA->pPprm = pPPRM;
        pHDPA->pSblk = pSBLK;
        pHDPA->pSprm = pSPRM;
        pHDPA->pVprm = pVPRM;
        return 1;
    }
    return -1;
}

/* The program, split and sample each scale the volume and offset the pan and pitch (in cents). */
int CalcPhdParam(CSE_PHDP *pPHDP, CSE_PHDPADDR *pHDPA, unsigned char note, unsigned int SpuTopAddr) {
    short pan;

    pPHDP->vol = pHDPA->pPprm->vol;
    pPHDP->vol = pPHDP->vol * pHDPA->pSblk->vol / 127;
    pPHDP->vol = pPHDP->vol * pHDPA->pSprm->vol / 127;
    pan = pHDPA->pPprm->pan - PAN_CENTRE;
    if (pan < -64) {
        pan = -64;
    } else if (pan > 63) {
        pan = 63;
    }
    pan += pHDPA->pSblk->pan - PAN_CENTRE;
    if (pan < -64) {
        pan = -64;
    } else if (pan > 63) {
        pan = 63;
    }
    pan += pHDPA->pSprm->pan - PAN_CENTRE;
    if (pan < -64) {
        pan = -64;
    } else if (pan > 63) {
        pan = 63;
    }
    pPHDP->pan = pan + PAN_CENTRE;
    pPHDP->pitch = pHDPA->pPprm->fine + pHDPA->pPprm->trans * 100;
    pPHDP->pitch += pHDPA->pSblk->fine + pHDPA->pSblk->trans * 100;
    pPHDP->pitch += pHDPA->pSprm->fine + pHDPA->pSprm->trans * 100;
    pPHDP->pitch += (note - pHDPA->pSprm->base) * 100;
    pPHDP->bendLow = pHDPA->pSblk->bendLow;
    pPHDP->bendHigh = pHDPA->pSblk->bendHigh;
    pPHDP->adsr1 = pHDPA->pSprm->ADSR1;
    pPHDP->adsr2 = pHDPA->pSprm->ADSR2;
    pPHDP->s_addr = SpuTopAddr + pHDPA->pVprm->vagOffset;
    pPHDP->freq = pHDPA->pVprm->sampleRate;
    return 0;
}
