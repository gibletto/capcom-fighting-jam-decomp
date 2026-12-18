/* The PS2 library's controller driver, under the foundation library's pads. */
#ifndef PS2PAD_H
#define PS2PAD_H

#include "flpad.h"

/* a controller as the driver reads it */
typedef struct {
    unsigned char state;    /* 0x00 */
    unsigned char anstate;  /* 0x01 */
    unsigned short kind;    /* 0x02 */
    FLPAD_CONN conn;        /* 0x04 */
    unsigned int sw;        /* 0x08 */
    FLPAD_ANSHOT anshot;    /* 0x0C */
    FLPAD_STICK stick[2];   /* 0x1C */
} TARPAD;

extern TARPAD tarpad_root[2];

void tarPADRead(void);
void flPADConfigSetACRtoXX(int padnum, short a, short b, short c);
void tarPADFixedAnalogSelectSwitch(unsigned char flag);
int tarPADInit(void);
#ifdef TARGET_PS2
int flPS2PADModuleInit(void);
int flPADShockSet(int pad_id, unsigned int level, unsigned int time); /* 0 while the pad is busy */
#endif

#endif
