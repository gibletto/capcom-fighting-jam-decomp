/* CRI UTY: a * b / c rounded to the nearest */
#include "cri_uty.h"
#include "math.h"

/* the largest value of the result's sign when c is 0 */
Sint32 UTY_MulDivRound(Sint32 a, Sint32 b, Sint32 c)
{
    if (c == 0) {
        return (a ^ b) >= 0 ? 0x7FFFFFFF : 0x80000000;
    }
    return floor((double)a * (double)b / (double)c + 0.5);
}
