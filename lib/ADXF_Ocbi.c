/* CRI ADXF: writing back and invalidating the data cache over a buffer read into */
#include "cri_adxf.h"
#include "eekernel.h"

void ADXF_Ocbi(void *adr, Sint32 size)
{
    InvalidDCache(adr, (Uint8 *)adr + size - 1);
}
