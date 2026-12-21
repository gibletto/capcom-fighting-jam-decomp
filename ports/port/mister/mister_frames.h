/* mister_frames.h  A test's frame record (CFJ_FRAMES=FILE), kept in memory and written at the end */
#ifndef MISTER_FRAMES_H
#define MISTER_FRAMES_H

#include <stdint.h>

#define MISTER_FRAMES_NO_PADS 0xFFFFFFFFu /* the pads' count when the wrapper gives none */

/* from now (host_clock_ns) on, when CFJ_FRAMES names a file; pads: the wrapper's pad turns so far */
void mister_frames_open(uint64_t now, uint32_t pads);
/* a row: the frame's start, the end of its game and sound, the end of its present; swaps: the program's so far */
void mister_frames_row(uint64_t start, uint64_t game_end, uint64_t end, uint32_t pads, uint32_t swaps);
/* the rows written to the file */
void mister_frames_close(void);

#endif
