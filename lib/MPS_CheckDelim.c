/* CRI MPS's start codes: which header, if any, begins at a byte. */
#include "cri_mps.h"

Sint32 MPS_CheckDelim(Uint8 *buf)
{
    return MPSDEL_CheckDelim(buf);
}

Sint32 MPSDEL_CheckDelim(Uint8 *buf)
{
    Uint32 code;

    code = buf[0];
    code <<= 8;
    code |= buf[1];
    code <<= 8;
    code |= buf[2];
    code <<= 8;
    code |= buf[3];
    switch (code) {
    case 0x1BA:
        return MPS_DLM_PACK;
    case 0x1BB:
        return MPS_DLM_SYS;
    case 0x1B9:
        return MPS_DLM_END;
    case 0x1BD:
    case 0x1BE:
    case 0x1BF:
        return MPS_DLM_PKET;
    }
    /* the audio and video streams */
    if (code - 0x1C0 < 0x30) {
        return MPS_DLM_PKET;
    }
    return 0;
}
