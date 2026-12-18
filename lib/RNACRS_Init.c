/* CRI ADX's PS2 sound output (RNA): its critical section, a nesting count. */
#include "cri_adxps2.h"

Sint32 rna_crs_lvl = 0;
Sint32 rna_crs_msk = 0;

void RNACRS_Init(void)
{
    rna_crs_lvl = 0;
}

void RNACRS_Finish(void)
{
    rna_crs_lvl = 0;
}

void RNACRS_Lock(void)
{
    rna_crs_lvl++;
}

void RNACRS_Unlock(void)
{
    rna_crs_lvl--;
}
