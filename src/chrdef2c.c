/* Yun's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl2c_jump_rate[12] = {
    0x00000, 0x78000, 0x00000, -0x05000,
    -0x38000, 0x75000, 0x00500, -0x05000,
    0x40000, 0x79000, -0x00500, -0x05000,
};

/* WALK_RATE: forward, back */
const int pl2c_walk_rate[2] = { -0x3C000, 0x2C000 };

/* DASH_RATE: forward, back; each x, y and their changes per frame (the forward one is a hop) */
const int pl2c_dash_rate[8] = {
    0x90000, 0x24000, -0x04000, -0x06000,
    -0x40000, 0x00000, 0x00000, 0x00000,
};

const int pl2c_escape_rate[2] = { -0x48000, 0x60000 };

/* unused: the run table gives him Ryu's */
const int pl2c_run_rate[1] = { 0 };
