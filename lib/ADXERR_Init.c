/* CRI ADX's errors: the message, passed to the game's function and to SVM's. */
#include "cri_adxt.h"
#include "cri_svm.h"
#include "stddef.h"
#include "string.h"

#define ADXERR_MSG_MAX 256

void (*adxerr_func)(void *obj, Char8 *msg) = NULL;
void *adxerr_obj = NULL;
Char8 adxerr_msg[ADXERR_MSG_MAX] = "";

static Char8 adxerr_digits[32];

void ADXERR_Init(void)
{
    memset(adxerr_msg, 0, sizeof(adxerr_msg));
    adxerr_func = NULL;
    adxerr_obj = NULL;
}

void ADXERR_Finish(void)
{
    memset(adxerr_msg, 0, sizeof(adxerr_msg));
    adxerr_func = NULL;
    adxerr_obj = NULL;
}

void ADXERR_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj)
{
    adxerr_func = func;
    adxerr_obj = obj;
    SVM_SetCbErr(func, obj);
}

void ADXERR_CallErrFunc1(Char8 *msg)
{
    strncpy(adxerr_msg, msg, ADXERR_MSG_MAX - 1);
    if (adxerr_func != NULL) {
        adxerr_func(adxerr_obj, adxerr_msg);
    }
    SVM_CallErr(adxerr_msg);
}

void ADXERR_CallErrFunc2(Char8 *msg1, Char8 *msg2)
{
    strncpy(adxerr_msg, msg1, ADXERR_MSG_MAX - 1);
    strncat(adxerr_msg, msg2, ADXERR_MSG_MAX - 1);
    if (adxerr_func != NULL) {
        adxerr_func(adxerr_obj, adxerr_msg);
    }
    SVM_CallErr(adxerr_msg);
}

/* writes num's decimal digits into str, at most len - 1 of them. The digits go into str itself, not
   adxerr_digits, so what's copied back is whatever adxerr_digits holds. */
void ADXERR_ItoA(Sint32 num, Char8 *str, Sint32 len)
{
    Sint32 i;
    Sint32 n;

    for (i = 0; i < 32; i++) {
        str[i] = num % 10;
        num /= 10;
        if (num == 0) {
            str[i] = '\0';
            break;
        }
    }
    n = strlen(adxerr_digits);
    if (n >= len - 1) {
        n = len - 1;
    }
    for (i = 0; i < n; i++) {
        str[i] = adxerr_digits[n - 1 - i];
    }
    str[i] = '\0';
}

/* num1 and num2 with a space between */
void ADXERR_ItoA2(Sint32 num1, Sint32 num2, Char8 *str, Sint32 len)
{
    ADXERR_ItoA(num1, str, len);
    strncat(str, " ", len - strlen(str) - 1);
    ADXERR_ItoA(num2, str + strlen(str), 4 - strlen(str));
}
