/* CRI ADX's critical section: SVM's. */
#include "cri_adxt.h"
#include "cri_svm.h"

Sint32 adxcrs_lvl = 0;
Sint32 adxcrs_msk = 0;

void ADXCRS_Init(void)
{
    adxcrs_lvl = 0;
}

void ADXCRS_Lock(void)
{
    SVM_Lock();
}

void ADXCRS_Unlock(void)
{
    SVM_Unlock();
}
