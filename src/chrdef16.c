/* Demitri's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl16_jump_rate[12] = {
    0x00000, 0x7C000, 0x00000, -0x06000,
    -0x40000, 0x7E000, 0x00500, -0x06000,
    0x4C000, 0x80000, -0x00500, -0x06000,
};

/* WALK_RATE: forward, back */
const int pl16_walk_rate[2] = { -0x30000, 0x2A000 };

/* DASH_RATE: forward, back */
const int pl16_dash_rate[8] = {
    0x60000, 0x00000, 0x00000, 0x00000,
    -0x60000, 0x00000, 0x00000, 0x00000,
};

const int pl16_escape_rate[2] = { -0x48000, 0x60000 };

const int pl16_run_rate[1] = { 0x55000 };
