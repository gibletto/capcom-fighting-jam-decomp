/* Sakura's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl0b_jump_rate[12] = {
    0x00000, 0x72000, 0x00000, -0x05000,
    -0x38000, 0x6E000, 0x00500, -0x05000,
    0x40000, 0x74000, -0x00500, -0x05000,
};

/* WALK_RATE: forward, back */
const int pl0b_walk_rate[2] = { -0x30000, 0x28000 };

/* DASH_RATE: forward, back */
const int pl0b_dash_rate[8] = {
    0x58000, 0x24000, -0x01000, -0x04000,
    -0x58000, 0x24000, 0x01000, -0x04000,
};

const int pl0b_escape_rate[2] = { -0x48000, 0x60000 };

const int pl0b_run_rate[1] = { 0x50000 };
