/* CRI SFX: the pictures' user data, through SUD */
#include "cri_sfx.h"
#include "cri_sud.h"
#include "stddef.h"

void SFXSUD_Init(void)
{
    SUD_Init();
}

void SFXSUD_Finish(void)
{
    SUD_Finish();
}

void SFX_SetPicUsrDat(SFX sfx, Sint8 *buf, Sint32 len)
{
    SFX_PICUSR *usr;

    usr = &sfx->picusr;
    usr->buf = buf;
    usr->len = len;
}

Sint32 SFX_IsEnablePicUsr(SFX sfx)
{
    return sfx->picusr.buf != NULL;
}

Sint32 SFX_GetTypeDivField(SFX sfx)
{
    SFX_PICUSR *usr;

    usr = &sfx->picusr;
    return SUD_AnalyTypeDivField(usr->buf, usr->len);
}

Sint32 SFX_GetTypeCcs(SFX sfx)
{
    SFX_PICUSR *usr;

    usr = &sfx->picusr;
    return SUD_AnalyTypeCcs(usr->buf, usr->len);
}

Sint32 SFX_GetTypeInterlace(SFX sfx)
{
    SFX_PICUSR *usr;

    usr = &sfx->picusr;
    return SUD_AnalyTypeInterlace(usr->buf, usr->len);
}
