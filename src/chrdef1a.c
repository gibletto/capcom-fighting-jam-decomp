/* Alex's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl1a_jump_rate[12] = {
    0x00000, 0x6E000, 0x00000, -0x6000,
    -0x38000, 0x6D000, 0x00000, -0x6000,
    0x34000, 0x6C000, 0x00000, -0x6000,
};

/* WALK_RATE: forward, back */
const int pl1a_walk_rate[2] = { -0x28000, 0x22000 };

/* DASH_RATE: forward, back */
const int pl1a_dash_rate[8] = {
    0x60000, 0x1B000, -0x2000, -0x3000,
    -0x58000, 0x1D000, 0x2000, -0x3000,
};

const int pl1a_escape_rate[2] = { -0x48000, 0x60000 };

const int pl1a_run_rate[1] = { 0x52000 };
