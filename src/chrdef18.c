/* Anakaris's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl18_jump_rate[12] = {
    0x00000, 0x2B000, 0x00000, -0x0F00,
    -0x28000, 0x38000, 0x00000, -0x1400,
    0x28000, 0x38000, 0x00000, -0x1400,
};

/* WALK_RATE: forward, back */
const int pl18_walk_rate[2] = { -0x24000, 0x20000 };

/* DASH_RATE: forward, back */
const int pl18_dash_rate[8] = {
    0x60000, -0x00C00, 0x0000, 0x00000,
    -0x50000, 0x00A00, 0x0000, 0x00000,
};

const int pl18_escape_rate[2] = { -0x48000, 0x60000 };

const int pl18_run_rate[1] = { 0x55000 };
