/* The foundation library's controllers. Each frame flpad_adr[0] takes the driver's state, and flpad_adr[1] the same
   through the arcade's switch assignment and flips (flpad_config). */
#include "flpad.h"
#include "math.h"
#include "ps2pad.h"

#define PI 3.1415927f

/* the lever's four bits for each FLPAD_FLIP_* (up 1, down 2, left 4, right 8) */
const unsigned char fllever_flip_data[4][16] = {
    { 0, 1, 2, 0, 4, 5, 6, 0, 8, 9, 10, 0, 0, 0, 0, 0 },
    { 0, 1, 2, 0, 8, 9, 10, 0, 4, 5, 6, 0, 0, 0, 0, 0 },
    { 0, 2, 1, 0, 4, 6, 5, 0, 8, 10, 9, 0, 0, 0, 0, 0 },
    { 0, 2, 1, 0, 8, 10, 9, 0, 4, 6, 5, 0, 0, 0, 0, 0 },
};

/* the lever's four pressures for each FLPAD_FLIP_* */
const unsigned char fllever_depth_flip_data[4][4] = {
    { 0, 1, 2, 3 },
    { 0, 1, 3, 2 },
    { 1, 0, 2, 3 },
    { 1, 0, 3, 2 },
};

/* each switch as itself, nothing flipped */
const FLPAD_CONFIG fltpad_config_basic = {
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
      24, 24, 24, 24, 24, 24, 24, 24 },
    0, 0, 0, 0, 1, 40, 40, 0,
};

/* each switch's bit in FLPAD.sw; the last is none */
const unsigned int flpad_io_map[FLPAD_SW_MAX + 1] = {
    1 << 0, 1 << 1, 1 << 2, 1 << 3, 1 << 4, 1 << 5, 1 << 6, 1 << 7,
    1 << 8, 1 << 9, 1 << 10, 1 << 11, 1 << 12, 1 << 13, 1 << 14, 1 << 15,
    1 << 16, 1 << 17, 1 << 18, 1 << 19, 1 << 20, 1 << 21, 1 << 22, 1 << 23,
    0,
};

FLPAD *flpad_adr[2];
FLPAD flpad_root[2];
FLPAD_CONFIG flpad_config[2];
FLPAD flpad_conf[2];
unsigned char NumOfValidPads;

/* Zeroes xx bytes from adrs_int: whole words, then the bytes left over. */
#pragma auto_inline on /* Inlined in flPADInitialize. */
void flpad_ram_clear(unsigned int *adrs_int, int xx)
{
    int i;
    int surr;
    char *adrs_char;

    surr = xx & 3;
    xx /= 4;
    for (i = 0; i < xx; i++) {
        *adrs_int++ = 0;
    }
    if (surr) {
        adrs_char = (char *)adrs_int;
        for (i = 0; i < surr; i++) {
            *adrs_char++ = 0;
        }
    }
}
#pragma auto_inline reset

/* Starts the pads (tarPADInit's result is returned), clears the pad work and gives both pads the basic
   configuration. */
int flPADInitialize(void)
{
    int i;
    int flag;

    flag = tarPADInit();
    flpad_ram_clear((unsigned int *)flpad_root, sizeof(flpad_root));
    flpad_ram_clear((unsigned int *)flpad_conf, sizeof(flpad_conf));
    flpad_adr[0] = flpad_root;
    flpad_adr[1] = flpad_conf;
    for (i = 0; i < 2; i++) {
        flpad_config[i] = fltpad_config_basic;
        flPADConfigSetACRtoXX(i, flpad_config[i].abut_on, flpad_config[i].ast1_on, flpad_config[i].ast2_on);
    }
    return flag;
}

/* the switches now sw, and their edges */
static inline void flpad_sw_update(FLPAD *pad, unsigned int sw)
{
    pad->sw_old = pad->sw;
    pad->sw = sw;
    pad->sw_new = pad->sw & (pad->sw_old ^ pad->sw);
    pad->sw_off = pad->sw_old & (pad->sw_old ^ pad->sw);
    pad->sw_chg = pad->sw_new | pad->sw_off;
}

/* how long each switch has been held */
static inline void flpad_press_count(FLPAD *pad)
{
    short i;

    for (i = 0; i < FLPAD_SW_MAX; i++) {
        if (pad->sw & flpad_io_map[i]) {
            if (pad->rpsw[i].ctr.press != 255) {
                pad->rpsw[i].ctr.press++;
            }
        } else {
            pad->rpsw[i].work = 0;
        }
    }
}

void flPADGetALL(void)
{
    short i;

    tarPADRead();
    NumOfValidPads = 0;
    for (i = 0; i < 2; i++) {
        flpad_adr[0][i].state = tarpad_root[i].state;
        flpad_adr[0][i].anstate = tarpad_root[i].anstate;
        flpad_adr[0][i].kind = tarpad_root[i].kind;
        flpad_adr[0][i].conn = tarpad_root[i].conn;
        if (flpad_adr[0][i].kind != 0 && flpad_adr[0][i].kind != 0x8000) {
            NumOfValidPads++;
        }
        flpad_adr[0][i].stick[0] = tarpad_root[i].stick[0];
        flpad_adr[0][i].stick[1] = tarpad_root[i].stick[1];
        flpad_adr[0][i].anshot = tarpad_root[i].anshot;
        flpad_sw_update(&flpad_adr[0][i], tarpad_root[i].sw);
        flpad_press_count(&flpad_adr[0][i]);
        flpad_adr[0][i].sw_repeat = flpad_adr[0][i].sw_new;
    }
    flPADACRConf();
}

/* depth for each of the first 16 switches in bits, where it's deeper than what they have */
static inline void flpad_depth_set(FLPAD_ANSHOT *anshot, unsigned char depth, unsigned int bits)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (bits & flpad_io_map[i]) {
            if (anshot->pow[i] < depth) {
                anshot->pow[i] = depth;
            }
            bits ^= flpad_io_map[i];
            if (bits == 0) {
                break;
            }
        }
    }
}

/* the stick's angle in radians, from 0 to 2 pi with y up */
static inline void flpad_stick_rad(FLPAD_STICK *st)
{
    float rad;

    if ((st->y | st->x) == 0) {
        rad = 0.0f;
    } else {
        rad = atan2(-st->y, st->x);
        if (rad < 0.0f) {
            rad += 2 * PI;
        }
    }
    st->rad = rad;
}

void flPADACRConf(void)
{
    unsigned char *csh;
    unsigned int conf_data;
    unsigned int conf_data2;
    short i;
    short j;
    unsigned char depthflip[32];

    for (i = 0; i < 2; i++) {
        flpad_adr[1][i].state = flpad_adr[0][i].state;
        flpad_adr[1][i].anstate = flpad_adr[0][i].anstate;
        flpad_adr[1][i].kind = flpad_adr[0][i].kind;
        flpad_adr[1][i].conn = flpad_adr[0][i].conn;
        csh = flpad_config[i].conf_sw;
        conf_data = flpad_adr[0][i].sw & 0xFFF0;
        conf_data |= fllever_flip_data[flpad_config[i].flip_lever][flpad_adr[0][i].sw & 0xF];
        conf_data |= fllever_flip_data[flpad_config[i].flip_ast1][(flpad_adr[0][i].sw >> 16) & 0xF] << 16;
        conf_data |= fllever_flip_data[flpad_config[i].flip_ast2][(flpad_adr[0][i].sw >> 20) & 0xF] << 20;
        for (j = 0; j < 4; j++) {
            depthflip[j] = flpad_adr[0][i].anshot.pow[fllever_depth_flip_data[flpad_config[i].flip_lever][j]];
        }
        for (j = 4; j < 16; j++) {
            depthflip[j] = flpad_adr[0][i].anshot.pow[j];
        }
        for (j = 0; j < 16; j++) {
            flpad_adr[1][i].anshot.pow[j] = 0;
        }
        conf_data2 = 0;
        for (j = 0; j < FLPAD_SW_MAX; j++) {
            if (conf_data & flpad_io_map[j]) {
                conf_data2 |= flpad_io_map[csh[j]];
            }
            if (csh[j] < 16) {
                if (flpad_adr[1][i].anshot.pow[csh[j]] < depthflip[j]) {
                    flpad_adr[1][i].anshot.pow[csh[j]] = depthflip[j];
                }
            } else if (csh[j] > FLPAD_SW_MAX) {
                flpad_depth_set(&flpad_adr[1][i].anshot, depthflip[j], flpad_io_map[csh[j]]);
            }
        }
        flpad_sw_update(&flpad_adr[1][i], conf_data2);
        flpad_press_count(&flpad_adr[1][i]);
        flpad_adr[1][i].sw_repeat = flpad_adr[1][i].sw_new;

        /* angles in degrees: reversing x takes a to 180 - a, reversing y to -a */
        flpad_adr[1][i].stick[0] = flpad_adr[0][i].stick[0];
        switch (flpad_config[i].flip_ast1) {
        case FLPAD_FLIP_X:
            flpad_adr[1][i].stick[0].x = -flpad_adr[1][i].stick[0].x;
            flpad_adr[1][i].stick[0].ang = 540 - flpad_adr[1][i].stick[0].ang;
            break;
        case FLPAD_FLIP_Y:
            flpad_adr[1][i].stick[0].y = -flpad_adr[1][i].stick[0].y;
            flpad_adr[1][i].stick[0].ang = 360 - flpad_adr[1][i].stick[0].ang;
            break;
        case FLPAD_FLIP_XY:
            flpad_adr[1][i].stick[0].x = -flpad_adr[1][i].stick[0].x;
            flpad_adr[1][i].stick[0].y = -flpad_adr[1][i].stick[0].y;
            flpad_adr[1][i].stick[0].ang += 180;
            break;
        }
        flpad_adr[1][i].stick[1] = flpad_adr[0][i].stick[1];
        switch (flpad_config[i].flip_ast2) {
        case FLPAD_FLIP_X:
            flpad_adr[1][i].stick[1].x = -flpad_adr[1][i].stick[1].x;
            flpad_adr[1][i].stick[1].ang = 540 - flpad_adr[1][i].stick[1].ang;
            break;
        case FLPAD_FLIP_Y:
            flpad_adr[1][i].stick[1].y = -flpad_adr[1][i].stick[1].y;
            flpad_adr[1][i].stick[1].ang = 360 - flpad_adr[1][i].stick[1].ang;
            break;
        case FLPAD_FLIP_XY:
            flpad_adr[1][i].stick[1].x = -flpad_adr[1][i].stick[1].x;
            flpad_adr[1][i].stick[1].y = -flpad_adr[1][i].stick[1].y;
            flpad_adr[1][i].stick[1].ang += 180;
            break;
        }
        flpad_adr[1][i].stick[0].ang %= 360;
        flpad_adr[1][i].stick[1].ang %= 360;
        flpad_stick_rad(&flpad_adr[1][i].stick[0]);
        flpad_stick_rad(&flpad_adr[1][i].stick[1]);
    }
}

void flPADFixedAnalogSelectSwitch(unsigned char flag)
{
    tarPADFixedAnalogSelectSwitch(flag);
}
