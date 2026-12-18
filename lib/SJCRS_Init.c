/* CRI SJ's critical section: the stream joints lock out the servers through SVM. */
#include "cri_sj.h"
#include "cri_svm.h"

volatile Sint32 sjcrs_lvl = 0;
Sint32 sjcrs_msk = 0;

void SJCRS_Init(void)
{
    sjcrs_lvl = 0;
}

void SJCRS_Lock(void)
{
    SVM_Lock();
}

void SJCRS_Unlock(void)
{
    SVM_Unlock();
}
