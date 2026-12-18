/* CRI SUD: the user data Sofdec puts in a picture, which tells how its frame is laid out */
#include "cri_sud.h"
#include "stdio.h"
#include "string.h"
#include "stddef.h"

const Char8 sud_ver_str[] = "\nCRI SUD/PS2EE Ver.0.03 Build:Sep 18 2003 14:05:04\n";
Sint32 sud_init_cnt = 0;
static const Char8 *volatile sud_dummy;

const Char8 *sud_GetVersionStr(void);

void SUD_Init(void)
{
    if (sud_init_cnt <= 0) {
        sud_dummy = sud_GetVersionStr();
        sud_init_cnt++;
    }
}

const Char8 *sud_GetVersionStr(void)
{
    return sud_ver_str;
}

void SUD_Finish(void)
{
    if (sud_init_cnt > 0) {
        sud_init_cnt--;
    }
}

/* the user data: its tag, its version and the frame's types, one letter each */
void SUD_MakePicUsrDat(Sint8 *buf, Sint32 len, Sint32 *type)
{
    Char8 str[16];

    strncpy((Char8 *)buf, "<SUDPS_>", 8);
    sprintf(str, "<%06X>", 5);
    strcat((Char8 *)buf, str);
    buf += 16;
    strncpy((Char8 *)buf, "01", 2);
    SUD_SetFmtTypeToBuf(buf, type);
    strcat((Char8 *)buf, "\n");
}

/* the letters of the frame's types: divided field, CCS and interlace */
void SUD_SetFmtTypeToBuf(Sint8 *buf, Sint32 *type)
{
    Char8 *divfield[2] = {"A", "D"};
    Char8 *ccs[2] = {"N", "C"};
    Char8 *interlace[2] = {"P", "I"};

    strncpy((Char8 *)buf + 2, divfield[type[0]], 1);
    strncpy((Char8 *)buf + 3, ccs[type[1]], 1);
    strncpy((Char8 *)buf + 4, interlace[type[2]], 1);
}

Sint32 SUD_AnalyTypeDivField(Sint8 *buf, Sint32 len)
{
    if (buf == NULL || len < 0) {
        return 0;
    }
    return strncmp((Char8 *)buf + 18, "D", 1) == 0;
}

Sint32 SUD_AnalyTypeCcs(Sint8 *buf, Sint32 len)
{
    if (buf == NULL || len < 0) {
        return 0;
    }
    return strncmp((Char8 *)buf + 19, "C", 1) == 0;
}

/* version 00 has no interlace */
Sint32 SUD_AnalyTypeInterlace(Sint8 *buf, Sint32 len)
{
    Char8 ver[2];

    if (buf == NULL || len < 0) {
        return 0;
    }
    memcpy(ver, buf + 16, 2);
    if (strncmp(ver, "00", 2) == 0) {
        return 0;
    }
    return strncmp((Char8 *)buf + 20, "I", 1) == 0;
}

/* the user data in a picture's: the last found */
void SUD_SearchSudDat(Sint8 *buf, Sint32 len, Sint8 **dat, Sint32 *size)
{
    Sint32 i;

    *size = 0;
    *dat = NULL;
    if (buf == NULL || len <= 0) {
        return;
    }
    for (i = 0; i < len; i++) {
        if (memcmp(buf, "<", 1) == 0 && memcmp(buf, "<SUDPS_>", 8) == 0) {
            *dat = buf;
            *size = SUD_GetSudDatSize(buf);
        }
        buf++;
    }
}

Sint32 SUD_GetSudDatSize(Sint8 *buf)
{
    if (buf == NULL) {
        return 0;
    }
    return 21;
}
