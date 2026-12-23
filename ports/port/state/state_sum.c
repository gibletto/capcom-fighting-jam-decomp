/* state_sum.c  The state's checksum over the game's bytes that state_sum_table.c lists: the same on two hosts in step,
   whatever their layouts, as only the game's own numbers are in it */

#include <string.h>

#include "state_sum.h"

/* (the rotate brings a word's top bits down, or two signs changed would cancel out) */
static inline uint32_t mix(uint32_t h, uint32_t w)
{
    return ((h << 13 | h >> 19) ^ w) * 16777619u;
}

uint32_t state_sum_listed(const unsigned char *arena)
{
    uint32_t h = 2166136261u;
    unsigned i;

    for (i = 0; i < state_sum_count; i++) {
        const STATE_SUM_PART *s = &state_sum_parts[i];
        const unsigned char *b = (s->p != 0 ? (const unsigned char *)s->p : arena) + s->at, *end = b + s->n;

        for (; end - b >= 4; b += 4) {
            uint32_t w;

            memcpy(&w, b, 4);
            h = mix(h, w);
        }
        while (b < end) {
            h = mix(h, *b++);
        }
    }
    return h;
}
