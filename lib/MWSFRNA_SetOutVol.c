/* CRI MWSFRNA: a player's audio volume and pan, kept by SFD */
#include "cri_mwsfd.h"

void MWSFRNA_SetOutVol(MWPLY mwply, Sint32 vol)
{
    SFD_SetOutVol(mwply->sfd, vol);
}

Sint32 MWSFRNA_GetOutVol(MWPLY mwply)
{
    return SFD_GetOutVol(mwply->sfd);
}

void MWSFRNA_SetOutPan(MWPLY mwply, Sint32 ch, Sint32 pan)
{
    SFD_SetOutPan(mwply->sfd, ch, pan);
}

Sint32 MWSFRNA_GetOutPan(MWPLY mwply, Sint32 ch)
{
    return SFD_GetOutPan(mwply->sfd, ch);
}
