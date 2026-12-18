/* CRI MPV: finding start codes (00 00 01 and a code byte) in a stream in memory, forwards, backwards, and while
   copying it. */
#include "cri_mpv.h"
#include "stddef.h"

/* the MPV_DLM_* bit for the start code at buf, or 0 */
MPV_DLM MPV_CheckDelim(Sint8 *buf)
{
    Uint32 code;
    MPV_DLM delim;

    code = (Uint8)buf[0];
    code <<= 8;
    code |= (Uint8)buf[1];
    code <<= 8;
    code |= (Uint8)buf[2];
    code <<= 8;
    code |= (Uint8)buf[3];
    if (code == 0x100) {
        delim = MPV_DLM_PSC;
    } else if (code == 0x101) {
        delim = MPV_DLM_SSC | MPV_DLM_SSC1;
    } else if (code >= 0x102 && code <= 0x1AF) {
        delim = MPV_DLM_SSC;
    } else if (code == 0x1B2) {
        delim = MPV_DLM_UDSC;
    } else if (code == 0x1B3) {
        delim = MPV_DLM_SHC;
    } else if (code == 0x1B5) {
        delim = MPV_DLM_ESC;
    } else if (code == 0x1B7) {
        delim = MPV_DLM_SEC;
    } else if (code == 0x1B8) {
        delim = MPV_DLM_GSC;
    } else {
        delim = 0;
    }
    return delim;
}

/* the last start code of a kind in mask in the len bytes before buf, or NULL */
Sint8 *MPV_BsearchDelim(Sint8 *buf, Sint32 len, Sint32 mask)
{
    Uint32 stat;
    Sint8 *top;
    Sint8 c;

    stat = 0;
    top = buf - len;
    while (top < buf) {
        buf--;
        c = *buf;
        switch (stat) {
        case 0:
            stat = 1;
            break;
        case 1:
            if (c == 1) {
                stat = 2;
            }
            break;
        case 2:
            if (c == 0) {
                stat = 3;
            } else if (c != 1) {
                stat = 1;
            }
            break;
        case 3:
            if (c == 0) {
                if (mask & MPV_CheckDelim(buf)) {
                    return buf;
                }
                stat = 0;
            } else if (c != 1) {
                stat = 1;
            } else {
                stat = 2;
            }
            break;
        }
    }
    return NULL;
}

/* the first start code of a kind in mask in the len bytes from buf, or NULL */
Sint8 *MPV_SearchDelim(Sint8 *buf, Sint32 len, Sint32 mask)
{
    Uint32 stat;
    Sint8 *end;
    Sint8 c;

    stat = 0;
    end = buf + len;
    while (buf < end) {
        c = *buf++;
        switch (stat) {
        case 0:
            if (c == 0) {
                stat = 1;
            }
            break;
        case 1:
            if (c == 0) {
                stat = 2;
            } else {
                stat = 0;
            }
            break;
        case 2:
            if (c == 1) {
                stat = 3;
            } else if (c != 0) {
                stat = 0;
            }
            break;
        case 3:
            if (mask & MPV_CheckDelim(buf - 4)) {
                return buf - 4;
            }
            stat = 0;
            break;
        }
    }
    return NULL;
}

/* copies the len bytes from src to dst, up to and with the first start code of a kind in mask; gives where in src
   the copy stopped */
Sint8 *MPV_CopyStm(Sint8 *dst, Sint8 *src, Sint32 len, Sint32 mask)
{
    Uint32 stat;
    Sint8 *end;
    Sint8 c;

    stat = 0;
    end = src + len;
    while (src < end) {
        c = *src++;
        *dst++ = c;
        switch (stat) {
        case 0:
            if (c == 0) {
                stat = 1;
            }
            break;
        case 1:
            if (c == 0) {
                stat = 2;
            } else {
                stat = 0;
            }
            break;
        case 2:
            if (c == 1) {
                stat = 3;
            } else if (c != 0) {
                stat = 0;
            }
            break;
        case 3:
            if (mask & MPV_CheckDelim(src - 4)) {
                return src;
            }
            stat = 0;
            break;
        }
    }
    return src;
}
