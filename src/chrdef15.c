/* Pyron's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl15_jump_rate[12] = {
    0x00000, 0x86000, 0x00000, -0x07000,
    -0x5C000, 0x88000, 0x00B00, -0x07000,
    0x5C000, 0x8A000, -0x00500, -0x07000,
};

/* WALK_RATE: forward, back */
const int pl15_walk_rate[2] = { -0x40000, 0x38000 };

/* DASH_RATE: forward, back */
const int pl15_dash_rate[8] = {
    0x60000, -0x00500, 0x00000, 0x00000,
    -0x50000, 0x00000, 0x00000, 0x00000,
};

const int pl15_escape_rate[2] = { -0x48000, 0x60000 };

const int pl15_run_rate[1] = { 0x55000 };
