/* CRI SFD's ADX audio: only counts its initializations */
#include "cri_sfd.h"

Sint32 sfa_init_cnt = 0;

void SFA_Init(void)
{
    sfa_init_cnt++;
}

void SFA_Finish(void)
{
    sfa_init_cnt--;
}
