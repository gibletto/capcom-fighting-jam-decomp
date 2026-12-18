/* M. Bison's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl0a_jump_rate[12] = {
    0x00000, 0x93000, 0x00000, -0x06000,
    -0x48000, 0x90000, 0x00500, -0x06000,
    0x50000, 0x96000, -0x00500, -0x06000,
};

/* WALK_RATE: forward, back */
const int pl0a_walk_rate[2] = { -0x40000, 0x30000 };

/* DASH_RATE: forward, back; each x, y and their changes per frame (the forward dash is a hop) */
const int pl0a_dash_rate[8] = {
    0x60000, 0x48000, -0x01000, -0x07800,
    -0x58000, 0x00000, 0x01000, 0x00000,
};

const int pl0a_escape_rate[2] = { -0x48000, 0x60000 };

const int pl0a_run_rate[1] = { 0x5C000 };
