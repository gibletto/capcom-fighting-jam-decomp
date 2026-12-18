/* Ryu's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl00_jump_rate[12] = {
    0x00000, 0x72000, 0x00000, -0x5000,
    -0x38000, 0x70000, 0x00500, -0x5000,
    0x40000, 0x74000, -0x00500, -0x5000,
};

/* WALK_RATE: forward, back */
const int pl00_walk_rate[2] = { -0x30000, 0x20000 };

/* DASH_RATE: forward, back */
const int pl00_dash_rate[8] = {
    0x68000, 0x00000, -0x1000, 0x00000,
    -0x48000, 0x00000, 0x1000, 0x00000,
};

const int pl00_escape_rate[2] = { -0x48000, 0x60000 };

const int pl00_run_rate[1] = { 0x52000 };
