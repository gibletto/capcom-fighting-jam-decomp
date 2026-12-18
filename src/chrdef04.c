/* Zangief's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl04_jump_rate[12] = {
    0x00000, 0x74000, 0x00000, -0x05800,
    -0x2A000, 0x72000, 0x00500, -0x05800,
    0x2C000, 0x78000, -0x00500, -0x05800,
};

/* WALK_RATE: forward, back */
const int pl04_walk_rate[2] = { -0x28000, 0x18000 };

/* DASH_RATE: forward, back; each x, y and their changes per frame (his dashes are hops) */
const int pl04_dash_rate[8] = {
    0x40000, 0x48000, -0x01000, -0x08000,
    -0x40000, 0x48000, 0x01000, -0x08000,
};

const int pl04_escape_rate[2] = { -0x40000, 0x60000 };

const int pl04_run_rate[1] = { 0x38000 };
