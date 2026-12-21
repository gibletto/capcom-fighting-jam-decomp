/* state_sum.h  The state's checksum over a list of the game's bytes (state_sum.c, state_sum_table.c) */
#ifndef STATE_SUM_H
#define STATE_SUM_H

#include <stdint.h>

/* n bytes at offset at of a name in the game's data or bss (p), or of the game's memory (p 0) */
typedef struct {
    const char *p;
    uint32_t at, n;
} STATE_SUM_PART;

/* the list (state_sum_table.c, made by port/tools/state_trace.py table): what the game carries from one fight frame
   to the next, less words holding host addresses, so the same on every host whatever its layout */
extern const STATE_SUM_PART state_sum_parts[];
extern const unsigned state_sum_count;

/* the listed bytes' checksum now; arena is the game's memory */
uint32_t state_sum_listed(const unsigned char *arena);

#endif
