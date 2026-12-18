/* Ingrid's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl22_jump_rate[12] = {
    0x00000, 0x78000, 0x00000, -0x05000,
    -0x38000, 0x75000, 0x00500, -0x05000,
    0x40000, 0x79000, -0x00500, -0x05000,
};

/* WALK_RATE: forward, back */
const int pl22_walk_rate[2] = { -0x3E000, 0x2E000 };

/* DASH_RATE: forward, back; each x, y and their changes per frame (its dashes are hops) */
const int pl22_dash_rate[8] = {
    0x68000, 0x48000, -0x01000, -0x08000,
    -0x50000, 0x48000, 0x01000, -0x08000,
};

const int pl22_escape_rate[2] = { -0x48000, 0x60000 };

const int pl22_run_rate[1] = { 0x62000 };
