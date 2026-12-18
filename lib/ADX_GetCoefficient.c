/* CRI ADX: reading an ADX header. Its fields are big-endian; the version, loop and AINF parts are optional and come
   after the fixed ones. */
#include "cri_adxt.h"
#include "math.h"
#include "stddef.h"
#include "string.h"

#define ADX_AINF_ID 0x41494E46 /* "AINF" */

/* a signed big-endian 16-bit and 32-bit number */
#define ADX_GET_BE16S(p) ((Sint16)ADX_SWAP16(*(Sint16 *)(p)))
#define ADX_GET_BE32(p)                                                                                                \
    ((Sint32)((*(Sint32 *)(p) & 0xFF000000) >> 24 | (*(Sint32 *)(p) << 24 & 0xFF000000) |                             \
              (*(Sint32 *)(p) << 8 & 0xFF0000 | *(Sint32 *)(p) >> 8 & 0xFF00)))

/* The prediction coefficients for a high-pass cut-off at cof Hz, in 4.12 fixed point */
void ADX_GetCoefficient(Sint32 cof, Sint32 sfreq, Sint16 *k0, Sint16 *k1)
{
    Float32 a;
    Float32 b;
    Float32 c;

    a = sqrtf(2.0f) - cosf(6.2831853f * cof / sfreq);
    b = sqrtf(2.0f) - 1.0f;
    c = (a - sqrtf((a + b) * (a - b))) / b;
    *k0 = c * 2 * 4096;
    *k1 = -c * c * 4096;
}

/* Finds the next header's ID in buf; its position goes in len. Returns -1 if there is none. */
Sint32 ADX_ScanInfoCode(Uint8 *buf, Sint32 bsize, Sint16 *len)
{
    Sint32 pos;
    Sint32 i;
    Sint16 id;

    pos = 0x7FFFFFFF;
    id = 0x0080; /* ADX_HEADER_ID, read little-endian */
    for (i = 0; i < bsize - 1; i += 2) {
        if (*(Sint16 *)&buf[i] == id) {
            if (i < pos) {
                pos = i;
            }
            break;
        }
    }
    if (pos != 0x7FFFFFFF) {
        *len = pos;
        return 0;
    }
    *len = 0;
    return -1;
}

/* Returns 1 if buf starts with an ADX header: its ID, and "(c)CRI" just before the data. The header's length goes in
   hdrlen, if there is one. */
Sint32 ADX_IsAdxFmt(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen)
{
    Sint32 ofst;
    Sint32 len;
    Sint32 crofst;

    if (bsize < 16) {
        return 0;
    }
    if ((buf[1] | buf[0] << 8) != ADX_HEADER_ID) {
        return 0;
    }
    ofst = buf[2] << 8 | buf[3];
    len = ofst + 4;
    crofst = ofst - 2; /* where "(c)CRI" starts */
    if (bsize < 0x8000) { /* it only looks at a buffer of 32KB or more */
        return 0;
    }
    if (memcmp(&buf[crofst], "(c)CRI", 6) != 0) {
        return 0;
    }
    if (hdrlen != NULL) {
        *hdrlen = len;
    }
    return 1;
}

/* The header's fixed fields. Returns -1 if bsize is too short, -2 if buf isn't an ADX header. */
Sint32 ADX_DecodeInfo(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                      Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl)
{
    if (bsize < 16) {
        return -1;
    }
    if ((buf[1] | buf[0] << 8) != ADX_HEADER_ID) {
        return -2;
    }
    *hdrlen = (buf[2] << 8 | buf[3]) + 4;
    *fmt = buf[4];
    *blklen = buf[5];
    *nbits = buf[6];
    *nch = buf[7];
    *sfreq = buf[8] << 24 | buf[9] << 16 | buf[10] << 8 | buf[11];
    *nsmpl = buf[12] << 24 | buf[13] << 16 | buf[14] << 8 | buf[15];
    if (*nbits == 0) {
        *blksmpl = 0;
    } else {
        *blksmpl = (*blklen - 2) * 8 / *nbits;
    }
    return 0;
}

/* The high-pass cut-off */
Sint32 ADX_DecodeInfoExADPCM2(Uint8 *buf, Sint32 bsize, Sint16 *cof)
{
    if (bsize < 18) {
        return -1;
    }
    if (ADX_GET_BE16(buf) != ADX_HEADER_ID) {
        return -2;
    }
    if (ADX_GET_BE16S(&buf[2]) < 14) {
        return -1;
    }
    *cof = ADX_GET_BE16(&buf[16]);
    return 0;
}

/* The header's version and flags */
Sint32 ADX_DecodeInfoExVer(Uint8 *buf, Sint32 bsize, Uint8 *ver, Uint8 *flag)
{
    if (bsize < 20) {
        return -1;
    }
    if (ADX_GET_BE16(buf) != ADX_HEADER_ID) {
        return -2;
    }
    if (ADX_GET_BE16S(&buf[2]) < 16) {
        return -1;
    }
    *ver = buf[18];
    *flag = buf[19];
    return 0;
}

/* The predictor's starting samples for each channel, which version 4 headers have; 0 otherwise */
Sint32 ADX_DecodeInfoExIdly(Uint8 *buf, Sint32 bsize, Sint16 *dly1, Sint16 *dly2)
{
    Uint8 ver;
    Uint8 flag;

    if (ADX_DecodeInfoExVer(buf, bsize, &ver, &flag) != 0) {
        return -1;
    }
    if (ver >= 4) {
        if (bsize < 32) {
            return -1;
        }
        if (ADX_GET_BE16(buf) != ADX_HEADER_ID) {
            return -2;
        }
        if (ADX_GET_BE16S(&buf[2]) < 28) {
            return -1;
        }
        dly1[0] = ADX_GET_BE16(&buf[24]);
        dly2[0] = ADX_GET_BE16(&buf[26]);
        dly1[1] = ADX_GET_BE16(&buf[28]);
        dly2[1] = ADX_GET_BE16(&buf[30]);
    } else {
        dly2[1] = 0;
        dly1[1] = 0;
        dly2[0] = 0;
        dly1[0] = 0;
    }
    return 0;
}

/* The loop: its samples before the data, its count (nloop is 0 if there is none) and type, and where it starts and ends
   in samples and bytes. Version 4 headers have it after the predictor's samples. */
Sint32 ADX_DecodeInfoExLoop(Uint8 *buf, Sint32 bsize, Sint32 *insnsmpl, Sint16 *nloop, Sint16 *lptype, Sint32 *lpspos,
                            Sint32 *lpsofst, Sint32 *lpepos, Sint32 *lpeofst)
{
    Uint8 ver;
    Uint8 flag;
    Sint32 err;
    Sint32 len;
    Sint32 ofst;

    *nloop = 0;
    err = ADX_DecodeInfoExVer(buf, bsize, &ver, &flag);
    if (err != 0) {
        return err;
    }
    len = 48;
    if (ver == 4) {
        len = 60;
    }
    if (bsize < len) {
        return -1;
    }
    if (ADX_GET_BE16(buf) != ADX_HEADER_ID) {
        return -2;
    }
    if (ADX_GET_BE16S(&buf[2]) < len - 4) {
        return -1;
    }
    ofst = ver != 4 ? 20 : 32;
    *insnsmpl = ADX_GET_BE16S(&buf[ofst]);
    ofst += 2;
    *nloop = ADX_GET_BE16S(&buf[ofst]);
    ofst += 2;
    if (*nloop != 1) {
        return -2;
    }
    ofst += 2;
    *lptype = ADX_GET_BE16S(&buf[ofst]);
    ofst += 2;
    *lpspos = ADX_GET_BE32(&buf[ofst]);
    ofst += 4;
    *lpsofst = ADX_GET_BE32(&buf[ofst]);
    ofst += 4;
    *lpepos = ADX_GET_BE32(&buf[ofst]);
    ofst += 4;
    *lpeofst = ADX_GET_BE32(&buf[ofst]);
    return 0;
}

/* The AINF chunk after the loop: its length, the data's 16-byte ID, its volume and each channel's pan */
Sint32 ADX_DecodeInfoAinf(Uint8 *buf, Sint32 bsize, Sint32 *ainflen, Uint8 *dataid, Sint16 *defoutvol, Sint16 *defpan)
{
    Uint8 ver;
    Uint8 flag;
    Sint32 len;
    Sint32 ofst;
    Sint32 err;
    Uint32 id;

    *ainflen = 0;
    err = ADX_DecodeInfoExVer(buf, bsize, &ver, &flag);
    if (err != 0) {
        return err;
    }
    len = 60;
    if (ver == 4) {
        len = 72;
    }
    if (bsize < len) {
        return -1;
    }
    if (ADX_GET_BE16(buf) != ADX_HEADER_ID) {
        return -2;
    }
    if (ADX_GET_BE16S(&buf[2]) < len - 4) {
        return -1;
    }
    ofst = ver != 4 ? 20 : 32;
    ofst += 4;
    id = buf[ofst] << 24 | buf[ofst + 1] << 16 | buf[ofst + 2] << 8 | buf[ofst + 3];
    ofst += 4;
    if (id != ADX_AINF_ID) {
        return -2;
    }
    *ainflen = ADX_GET_BE32(&buf[ofst]);
    ofst += 4;
    memcpy(dataid, &buf[ofst], 16);
    ofst += 16;
    *defoutvol = ADX_GET_BE16S(&buf[ofst]);
    ofst += 4;
    defpan[0] = ADX_GET_BE16S(&buf[ofst]);
    ofst += 2;
    defpan[1] = ADX_GET_BE16S(&buf[ofst]);
    return 0;
}

/* A footer: its ID, then its length less 4, which goes in len with them */
Sint32 ADX_DecodeFooter(Uint8 *buf, Sint32 bsize, Sint16 *len)
{
    if (bsize < 16) {
        return -1;
    }
    if (ADX_GET_BE16(buf) != ADX_FOOTER_ID) {
        return -2;
    }
    *len = ADX_GET_BE16S(&buf[2]) + 4;
    return 0;
}

/* A header's length with room for ainflen bytes of AINF, and for the loop if lpsw is set, so that the data after it
   (and ofst bytes more) starts on a multiple of align */
Sint32 ADX_CalcHdrInfoLen(Sint32 lpsw, Sint32 ainflen, Sint32 ofst, Uint32 align)
{
    if (lpsw == 0) {
        return (ainflen + (ofst + align) + 0x21) / align * align - ofst;
    }
    return (ainflen + (ofst + align) + 0x39) / align * align - ofst;
}
