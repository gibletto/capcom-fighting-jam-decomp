/* The PS2 library's controller state. */
#ifndef FLPAD_H
#define FLPAD_H

/* how a controller is connected, by platform */
typedef union {
    unsigned int etc;
    struct {
        unsigned char vib;
        unsigned char etc0;
        unsigned char etc1;
        unsigned char etc2;
    } gc;
    struct {
        unsigned char port;
        unsigned char slot;
        unsigned char vib;
        unsigned char etc;
    } ps;
    struct {
        unsigned char socket1;
        unsigned char socket2;
        unsigned short etc;
    } dc;
    struct {
        void *handle;
    } xbox;
} FLPAD_CONN;

/* the pressure of each analog button */
typedef struct {
    unsigned char pow[16];
} FLPAD_ANSHOT;

/* an analog stick */
typedef struct {
    short x;    /* 0x0 */
    short y;    /* 0x2 */
    short pow;  /* 0x4 */
    short ang;  /* 0x6: degrees */
    float rad;  /* 0x8: the same angle in radians */
} FLPAD_STICK;

/* how long a switch has been held */
typedef union {
    unsigned short work;
    struct {
        unsigned char press; /* frames held, up to 255 */
        unsigned char sw_up;
    } ctr;
} FLPAD_RPSW;

/* one controller */
typedef struct {
    unsigned char state;            /* 0x00 */
    unsigned char anstate;          /* 0x01 */
    unsigned short kind;            /* 0x02 */
    FLPAD_CONN conn;                /* 0x04 */
    unsigned int sw;                /* 0x08 */
    unsigned int sw_old;            /* 0x0C */
    unsigned int sw_new;            /* 0x10: pressed this frame */
    unsigned int sw_off;            /* 0x14: released this frame */
    unsigned int sw_chg;            /* 0x18 */
    FLPAD_ANSHOT anshot;            /* 0x1C */
    FLPAD_STICK stick[2];           /* 0x2C */
    unsigned int sw_repeat;         /* 0x44 */
    FLPAD_RPSW rpsw[32];            /* 0x48 */
} FLPAD;

/* a controller's switch assignment */
typedef struct {
    unsigned char conf_sw[32];  /* 0x00: the switch each one acts as; 24 none, past that several */
    unsigned char flip_lever;   /* 0x20: FLPAD_FLIP_*, for the lever */
    unsigned char flip_ast1;    /* 0x21: and the first stick */
    unsigned char flip_ast2;    /* 0x22: and the second */
    unsigned char free;         /* 0x23 */
    short abut_on;              /* 0x24 */
    short ast1_on;              /* 0x26 */
    short ast2_on;              /* 0x28 */
    unsigned short free2;       /* 0x2A */
} FLPAD_CONFIG;

/* FLPAD_CONFIG's flips: which axes are reversed */
#define FLPAD_FLIP_X 1
#define FLPAD_FLIP_Y 2
#define FLPAD_FLIP_XY 3

#define FLPAD_SW_MAX 24 /* the switches flpad_io_map has bits for */

extern FLPAD *flpad_adr[2]; /* flpad_root, then flpad_conf */
extern const unsigned int flpad_io_map[FLPAD_SW_MAX + 1];

void flPADFixedAnalogSelectSwitch(unsigned char flag);
void flPADACRConf(void);
void flPADGetALL(void);
int flPADInitialize(void);
void flpad_ram_clear(unsigned int *adrs_int, int xx);

#endif
