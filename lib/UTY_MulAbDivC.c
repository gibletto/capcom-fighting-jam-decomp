/* CRI UTY: a * b / c with a 64-bit product */
#include "cri_uty.h"

Sint32 UTY_MulAbDivC(Sint32 a, Sint32 b, Sint32 c)
{
    return UTY_MulDiv(a, b, c);
}

/* the largest value of the result's sign when c is 0 */
Sint32 UTY_MulDiv(Sint32 a, Sint32 b, Sint32 c)
{
    if (c == 0) {
        return (a ^ b) >= 0 ? 0x7FFFFFFF : 0x80000000;
    }
    return (Sint64)a * b / c;
}
