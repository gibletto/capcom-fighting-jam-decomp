/* state_sum.c  The state's checksum over the game's bytes that state_sum_table.c lists: the same on two hosts in step,
   whatever their layouts, as only the game's own numbers are in it */

#include "state_sum.h"

uint32_t state_sum_listed(const unsigned char *arena)
{
    uint32_t h = 2166136261u;
    unsigned i;

    for (i = 0; i < state_sum_count; i++) {
        const STATE_SUM_PART *s = &state_sum_parts[i];
        const unsigned char *b = (s->p != 0 ? (const unsigned char *)s->p : arena) + s->at, *end = b + s->n;

        while (b < end) {
            h = (h ^ *b++) * 16777619u;
        }
    }
    return h;
}
