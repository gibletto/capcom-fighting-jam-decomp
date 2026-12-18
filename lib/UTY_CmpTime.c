/* CRI UTY: comparing two times that have different units */
#include "cri_uty.h"

/* whether time1 / tunit1 <= time2 / tunit2 */
Sint32 UTY_CmpTime(Sint32 time1, Sint32 tunit1, Sint32 time2, Sint32 tunit2)
{
    if ((Sint64)time1 * tunit2 > (Sint64)time2 * tunit1) {
        return 0;
    }
    return 1;
}
