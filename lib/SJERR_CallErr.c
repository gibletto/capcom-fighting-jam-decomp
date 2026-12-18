/* CRI SJ's errors: reported through SVM's error callback. */
#include "cri_sj.h"
#include "cri_svm.h"

void SJERR_CallErr(const Char8 *msg)
{
    SVM_CallErr1(msg);
}
