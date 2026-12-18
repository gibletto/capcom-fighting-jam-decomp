/* Chun-Li's movement speeds: her jumps, walk, escape, dashes and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl02_jump_rate[12] = {
    0x00000, 0x8E000, 0x00000, -0x06600,
    -0x3B000, 0x8F000, 0x00400, -0x06600,
    0x3C000, 0x8E000, -0x00400, -0x06600,
};

/* WALK_RATE: forward, back */
const int pl02_walk_rate[2] = { -0x3B000, 0x30000 };

const int pl02_escape_rate[2] = { -0x48000, 0x60000 };

/* DASH_RATE: forward, back */
const int pl02_dash_rate[8] = {
    0x90000, 0x18000, -0x04000, -0x04000,
    -0x90000, 0x00000, 0x04000, 0x00000,
};

const int pl02_run_rate[1] = { 0x5A000 };
