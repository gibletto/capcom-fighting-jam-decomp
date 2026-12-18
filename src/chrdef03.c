/* Guile's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl03_jump_rate[12] = {
    0x00000, 0x6E000, 0x00000, -0x04800,
    -0x38000, 0x6C000, 0x00500, -0x04800,
    0x40000, 0x70000, -0x00500, -0x04800,
};

/* WALK_RATE: forward, back */
const int pl03_walk_rate[2] = { -0x36000, 0x28000 };

/* DASH_RATE: forward, back */
const int pl03_dash_rate[8] = {
    0x68000, 0x38000, -0x01000, -0x08000,
    -0x68000, 0x38000, 0x01000, -0x08000,
};

const int pl03_escape_rate[2] = { -0x48000, 0x60000 };

const int pl03_run_rate[1] = { 0x50000 };
