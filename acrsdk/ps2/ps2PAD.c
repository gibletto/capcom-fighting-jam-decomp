/* The PS2 library's controller driver. On the arcade board the two sides' switches come from the JVS I/O
   (pl_sw_get) in place of the PS2's pads, read into the same pad state the PS2 driver fills. */
#include "boot.h"
#include "eetypes.h"
#include "flpad.h"
#include "math.h"
#include "ps2pad.h"
#ifdef TARGET_PS2
#include "flps2etc.h"
#include "libdbc.h"
#include "libpad2.h"
#include "libvib.h"
#endif

/* PADRead_for_PS2's loops count up (a file-wide setting) */
#pragma opt_reverseloops off

#define PI 3.14159265f

/* the switch table PADRead_for_PS2 reads; the console's PADReadSub picks one for each pad's kind */
#ifdef TARGET_PS2
#define HARD_TO_SOFT(i) ps2pad_hard_to_soft[i]
#else
#define HARD_TO_SOFT(i) ps2pad_hard_to_soft_ds2
#endif

/* a pad's state as the PS2 pad library reads it */
typedef union {
    unsigned char pad_buffer[32];
    struct {
        unsigned char ng;           /* 0x00 */
        unsigned char kind;         /* 0x01 */
        unsigned short sw;          /* 0x02: 0 for pressed */
        union {
            struct {
                short x;
                short y;
            } gun;
            struct {
                unsigned char r_ax;
                unsigned char r_ay;
                unsigned char l_ax;
                unsigned char l_ay;
            } stick;
        } pos;                      /* 0x04 */
        unsigned char depth[12];    /* 0x08: the analog buttons' pressures */
        unsigned char free[12];     /* 0x14 */
    } ix;
} PS2PAD_STATE;

/* the pressures below which an analog button or stick reads as off */
typedef struct {
    short abut_on;          /* 0x0 */
    short ast1_on;          /* 0x2 */
    short ast2_on;          /* 0x4 */
    unsigned short free;    /* 0x6 */
} PS2PAD_CONFIG;

/* a pad socket */
typedef struct {
    unsigned char state;        /* 0x00: 1 once open */
    unsigned char phase;        /* 0x01 */
    unsigned char port;         /* 0x02 */
    unsigned char slot;         /* 0x03 */
    unsigned char kind;         /* 0x04 */
    unsigned char vib;          /* 0x05 */
    unsigned char socket_id;    /* 0x06 */
    unsigned char pad_id;       /* 0x07 */
    long128 *buff;              /* 0x08: the pad library's DMA buffer */
    unsigned int bprofile;      /* 0x0C */
    unsigned int vprofile;      /* 0x10 */
    unsigned int vib_timer;     /* 0x14 */
} PS2SLOT;

static int MtapPort = -1;

#ifdef TARGET_PS2
/* a DUALSHOCK 2's switches: each one's bit in PS2PAD_STATE.ix.sw, and which anstate bit gives it a pressure (0:
   none) */
static unsigned int ps2pad_hard_to_soft_ds2[16][2] = {
    { 0x1000, 1 }, { 0x4000, 1 }, { 0x8000, 1 }, { 0x2000, 1 }, { 0x0040, 2 }, { 0x0020, 2 }, { 0x0002, 3 },
    { 0x0001, 3 }, { 0x0080, 2 }, { 0x0010, 2 }, { 0x0008, 3 }, { 0x0004, 3 }, { 0x0200, 0 }, { 0x0400, 0 },
    { 0x0100, 0 }, { 0x0800, 0 },
};

/* the same for a digital pad */
static unsigned int ps2pad_hard_to_soft_dg[16][2] = {
    { 0x0400, 0 }, { 0x1000, 0 }, { 0x2000, 0 }, { 0x0800, 0 }, { 0x0010, 0 }, { 0x0008, 0 }, { 0x8000, 0 },
    { 0x4000, 0 }, { 0x0020, 0 }, { 0x0004, 0 }, { 0x0002, 0 }, { 0x0001, 0 }, { 0, 0 },      { 0, 0 },
    { 0x0100, 0 }, { 0x0200, 0 },
};
#else
/* each switch's bit in PS2PAD_STATE.ix.sw, and which anstate bit gives it a pressure (0: none); switches 12 to 14
   (the DUALSHOCK 2's 0x0200, 0x0400 and 0x0100) have no bit on the arcade */
static unsigned int ps2pad_hard_to_soft_ds2[16][2] = {
    { 0x1000, 0 }, { 0x4000, 0 }, { 0x8000, 0 }, { 0x2000, 0 }, { 0x0040, 0 }, { 0x0020, 0 }, { 0x0002, 0 },
    { 0x0001, 0 }, { 0x0080, 0 }, { 0x0010, 0 }, { 0x0008, 0 }, { 0x0004, 0 }, { 0, 0 },      { 0, 0 },
    { 0, 0 },      { 0x0800, 0 },
};

#endif

/* each switch's pressure in PS2PAD_STATE.ix.depth */
static unsigned char ps2pad_an_rm_map[12] = { 2, 3, 1, 0, 6, 5, 11, 10, 7, 4, 9, 8 };

static PS2PAD_CONFIG ps2PadShotConf_Basic = { 1, 1, 1, 0 };

/* the lever's four bits with opposite directions cancelled */
static unsigned char etclever_wrong_data[16] = { 0, 1, 2, 0, 4, 5, 6, 4, 8, 9, 10, 8, 0, 1, 2, 0 };

TARPAD tarpad_root[2];
PS2SLOT ps2slot[2];
PS2PAD_CONFIG ps2pad_config[2];
PS2PAD_STATE ps2pad_state[2];
PS2PAD_STATE ps2pad_backup[2];
PS2PAD_STATE ps2pad_clear;
unsigned char flPadFixedAnalogSelectSwitch[2];
unsigned char flPadFASS[2];
int MtapSlotMax;
#ifdef TARGET_PS2
unsigned int ps2pad_hard_to_soft[2][16][2]; /* each pad's table, as its kind */
#endif
long128 pad_dma_buf[2][16] __attribute__((aligned(64)));

static int PADRead_for_PS2(int i);
static void update_pad_stick_dir(FLPAD_STICK *st, short depth);
#ifdef TARGET_PS2
static void PADReadSub(int i);
#endif

static inline void ps2PADWorkClear(void)
{
    flpad_ram_clear((unsigned int *)tarpad_root, sizeof(tarpad_root));
    flpad_ram_clear((unsigned int *)ps2pad_state, sizeof(ps2pad_state));
    flpad_ram_clear((unsigned int *)ps2pad_backup, sizeof(ps2pad_backup));
    flpad_ram_clear((unsigned int *)&ps2pad_clear, sizeof(ps2pad_clear));
}

#ifdef TARGET_PS2
/* opens a socket on port and slot for adrs */
static inline void PADPortOpen(int port, int slot, PS2SLOT *adrs)
{
    scePad2SocketParam param;

    param.option = 2;
    param.port = port;
    param.slot = slot;
    param.number = 0;
    if ((adrs->socket_id = scePad2CreateSocket(&param, adrs->buff)) >= 0) {
        adrs->state = 1;
        adrs->phase = 0;
        adrs->port = port;
        adrs->slot = slot;
    }
}

/* starts the device bus and pad libraries; 0 if either fails */
static inline int PADLibInit(void)
{
    if (sceDbcInit() != 1) {
        return 0;
    }
    if (scePad2Init(0) != 1) {
        return 0;
    }
    return 1;
}

/* loads the pad library's IOP modules */
int flPS2PADModuleInit(void)
{
    int i;

    flPS2IopModuleLoad("cdrom0:\\MODULES\\DBCMAN.IRX;1", 0, 0, 0);
    flPS2IopModuleLoad("cdrom0:\\MODULES\\SIO2D.IRX;1", 0, 0, 0);
    for (i = 0; i < 2; i++) {
        flPS2IopModuleLoad("cdrom0:\\MODULES\\DS2U.IRX;1", 0, 0, 0);
    }
    return 1;
}
#else
static inline void PADPortOpen(int port, int slot, PS2SLOT *adrs)
{
    adrs->state = 1;
    adrs->phase = 0;
    adrs->port = port;
    adrs->slot = slot;
}

#endif

int tarPADInit(void)
{
    int i;
    short j;

#ifdef TARGET_PS2
    if (!PADLibInit()) {
        return 0;
    }
#endif
    ps2PADWorkClear();
    ps2pad_clear.pad_buffer[0] = 0xFF;
    ps2pad_clear.ix.sw = 0xFFFF;
    for (j = 0; j < 2; j++) {
        ps2pad_backup[j] = ps2pad_clear;
        ps2slot[j].state = 0;
        ps2slot[j].phase = 0;
        ps2slot[j].port = 0;
        ps2slot[j].slot = 0;
        ps2slot[j].vib = 0;
        ps2slot[j].buff = pad_dma_buf[j];
    }
    if (MtapPort == -1) {
        PADPortOpen(0, 0, &ps2slot[0]);
        PADPortOpen(1, 0, &ps2slot[1]);
    } else {
        for (i = 0; i < MtapSlotMax; i++) {
            PADPortOpen(MtapPort, i, &ps2slot[i]);
        }
        if (MtapSlotMax < 2) {
            PADPortOpen((MtapPort + 1) & 1, 0, &ps2slot[i]);
        }
    }
    for (j = 0; j < 2; j++) {
        ps2pad_config[j] = ps2PadShotConf_Basic;
        tarpad_root[j].conn.ps.port = ps2slot[j].port;
        tarpad_root[j].conn.ps.slot = ps2slot[j].slot;
        flPadFixedAnalogSelectSwitch[j] = flPadFASS[j] = 0;
    }
    return 1;
}

void tarPADFixedAnalogSelectSwitch(unsigned char flag)
{
    flPadFixedAnalogSelectSwitch[0] = flag;
    flPadFixedAnalogSelectSwitch[1] = flag;
}

void flPADConfigSetACRtoXX(int padnum, short a, short b, short c)
{
    ps2pad_config[padnum].abut_on = a;
    ps2pad_config[padnum].ast1_on = b;
    ps2pad_config[padnum].ast2_on = c;
}

/* a stick's lever bits: none until it is pushed halfway */
static inline unsigned char lever_analog_to_digital(FLPAD_STICK *st)
{
    static unsigned char ps2lever_analog_to_digital[16] = { 8, 9, 9, 1, 1, 5, 5, 4, 4, 6, 6, 2, 2, 10, 10, 8 };

    if (st->pow < 0x40) {
        return 0;
    }
    return ps2lever_analog_to_digital[(unsigned int)(st->ang / 22.5f)];
}

void tarPADRead(void)
{
    int i;
    TARPAD *pad;
    unsigned int ast1;
    unsigned int ast2;

    for (i = 0; i < 2; i++) {
        if (PADRead_for_PS2(i) != 0) {
            pad = &tarpad_root[i];
            pad->conn.ps.vib = ps2slot[i].vib;
            pad->sw = (pad->sw & 0xFFF0) | etclever_wrong_data[pad->sw & 0xF];
            update_pad_stick_dir(&pad->stick[0], ps2pad_config[i].ast1_on);
            update_pad_stick_dir(&pad->stick[1], ps2pad_config[i].ast2_on);
            ast1 = lever_analog_to_digital(&pad->stick[0]);
            ast2 = lever_analog_to_digital(&pad->stick[1]);
            pad->sw |= ast1 << 16;
            pad->sw |= ast2 << 20;
        }
        flPadFASS[i] = flPadFixedAnalogSelectSwitch[i];
    }
}

#ifndef TARGET_PS2
/* reads side i's switches from the JVS I/O into the pad state, as a connected digital pad */
static inline void PADReadSub(int i)
{
    unsigned short sw;

    ps2pad_state[i] = ps2pad_backup[i];
    sw = pl_sw_get(i);
    ps2slot[i].state = 1;
    ps2pad_state[i].ix.ng = 0;
    ps2pad_state[i].ix.kind = 0;
    ps2pad_state[i].ix.sw = ~sw;
    tarpad_root[i].kind = 1;
    tarpad_root[i].anstate = 0;
    tarpad_root[i].state = ps2slot[i].state;
}
#endif

static int PADRead_for_PS2(int i)
{
    int j;
    unsigned int io;
    unsigned char kan[12];

    if (ps2slot[i].state == 0) {
        return 0;
    }
    PADReadSub(i);
    if (tarpad_root[i].kind != 0 && !(tarpad_root[i].kind & 3)) {
        tarpad_root[i].kind = 0x8000;
    }
    for (j = 0; j < 16; j++) {
        tarpad_root[i].anshot.pow[j] = 0;
    }
    for (j = 0; j < 12; j++) {
        kan[j] = ps2pad_state[i].ix.depth[j] / 2;
    }
    ps2pad_state[i].ix.sw = ~ps2pad_state[i].ix.sw;
    switch (tarpad_root[i].kind) {
    case 1:
    case 2:
    case 4:
    case 8:
    case 16:
    case 32:
        io = 0;
        for (j = 0; j < 16; j++) {
            if (ps2pad_state[i].ix.sw & HARD_TO_SOFT(i)[j][0]) {
                io |= flpad_io_map[j];
                tarpad_root[i].anshot.pow[j] = 0x7F;
            }
            switch (HARD_TO_SOFT(i)[j][1]) {
            case 1:
                if (tarpad_root[i].anstate & 0x10) {
                    if (kan[ps2pad_an_rm_map[j]] < ps2pad_config[i].abut_on) {
                        tarpad_root[i].anshot.pow[j] = 0;
                    } else {
                        tarpad_root[i].anshot.pow[j] = kan[ps2pad_an_rm_map[j]];
                    }
                }
                break;
            case 2:
                if (tarpad_root[i].anstate & 1) {
                    if (kan[ps2pad_an_rm_map[j]] < ps2pad_config[i].abut_on) {
                        tarpad_root[i].anshot.pow[j] = 0;
                    } else {
                        tarpad_root[i].anshot.pow[j] = kan[ps2pad_an_rm_map[j]];
                    }
                }
                break;
            case 3:
                if (tarpad_root[i].anstate & 2) {
                    if (kan[ps2pad_an_rm_map[j]] < ps2pad_config[i].abut_on) {
                        tarpad_root[i].anshot.pow[j] = 0;
                    } else {
                        tarpad_root[i].anshot.pow[j] = kan[ps2pad_an_rm_map[j]];
                    }
                }
                break;
            }
        }
        tarpad_root[i].sw = io;
        if (tarpad_root[i].anstate & 0x20) {
            tarpad_root[i].stick[0].x = ps2pad_state[i].ix.pos.stick.l_ax - 0x80;
            tarpad_root[i].stick[0].y = ps2pad_state[i].ix.pos.stick.l_ay - 0x80;
            if (tarpad_root[i].stick[0].x < -0x7F) {
                tarpad_root[i].stick[0].x = -0x7F;
            }
            if (tarpad_root[i].stick[0].y < -0x7F) {
                tarpad_root[i].stick[0].y = -0x7F;
            }
        }
        if (tarpad_root[i].anstate & 0x40) {
            tarpad_root[i].stick[1].x = ps2pad_state[i].ix.pos.stick.r_ax - 0x80;
            tarpad_root[i].stick[1].y = ps2pad_state[i].ix.pos.stick.r_ay - 0x80;
            if (tarpad_root[i].stick[1].x < -0x7F) {
                tarpad_root[i].stick[1].x = -0x7F;
            }
            if (tarpad_root[i].stick[1].y < -0x7F) {
                tarpad_root[i].stick[1].y = -0x7F;
            }
        }
        ps2pad_backup[i] = ps2pad_state[i];
        ps2pad_backup[i].ix.sw = ~ps2pad_backup[i].ix.sw;
        break;
    default:
        tarpad_root[i].sw = 0;
        tarpad_root[i].stick[0].x = 0;
        tarpad_root[i].stick[0].y = 0;
        tarpad_root[i].stick[1].x = 0;
        tarpad_root[i].stick[1].y = 0;
        break;
    }
    return 1;
}

static void update_pad_stick_dir(FLPAD_STICK *st, short depth)
{
    float radian;

    if ((st->y | st->x) == 0) {
        radian = 0.0f;
    } else {
        radian = atan2(-st->y, st->x);
        if (radian < 0.0f) {
            radian += PI * 2;
        }
    }
    st->rad = radian;
    st->ang = 360.0f * (st->rad / (PI * 2));
    st->pow = sqrt((double)(st->x * st->x) + (double)(st->y * st->y));
    if (st->pow > 0x7F) {
        st->pow = 0x7F;
    }
    if (st->pow < depth) {
        st->x = 0;
        st->y = 0;
        st->rad = 0.0f;
        st->ang = 0;
        st->pow = 0;
    }
}

#ifdef TARGET_PS2
/* reads pad i into ps2pad_state: on its first stable read its profiles and kind, then its buttons and
   pressures; counts its vibration down */
static void PADReadSub(int i)
{
    int lp0;
    unsigned char bprofile[4];
    unsigned char vprofile[4];
    unsigned char rdata[32];

    ps2pad_state[i] = ps2pad_backup[i];
    switch (scePad2GetState(ps2slot[i].socket_id)) {
    case scePad2StateStable:
        ps2slot[i].state = 2;
        break;
    case scePad2StateNoLink:
        ps2slot[i].state = 1;
        ps2slot[i].phase = 0;
        ps2slot[i].kind = 0;
        ps2slot[i].vib = 0;
        ps2slot[i].bprofile = 0;
        ps2slot[i].vprofile = 0;
        ps2pad_state[i] = ps2pad_clear;
        tarpad_root[i].kind = 0;
        tarpad_root[i].anstate = 0;
        tarpad_root[i].state = ps2slot[i].state;
        return;
    case scePad2StateExecCmd:
    case scePad2StateError:
    default:
        ps2slot[i].state = 2;
        ps2slot[i].phase = 0;
        ps2slot[i].kind = 0;
        ps2slot[i].vib = 0;
        ps2slot[i].bprofile = 0;
        ps2slot[i].vprofile = 0;
        ps2pad_state[i] = ps2pad_clear;
        tarpad_root[i].kind = 0;
        tarpad_root[i].anstate = 0;
        tarpad_root[i].state = ps2slot[i].state;
        return;
    }
    if (ps2slot[i].phase == 0) {
        if (scePad2GetButtonProfile(ps2slot[i].socket_id, bprofile) < 0) {
            return;
        }
        ps2slot[i].bprofile = bprofile[3] << 24 | bprofile[2] << 16 | bprofile[1] << 8 | bprofile[0];
        if (sceVibGetProfile(ps2slot[i].socket_id, vprofile) >= 0) {
            ps2slot[i].vprofile = vprofile[0];
        }
        if (ps2slot[i].bprofile & 0xFFFF0000) {
            if (ps2slot[i].bprofile & 0xFFF00000) {
                ps2slot[i].pad_id = 2;
            } else {
                ps2slot[i].pad_id = 1;
            }
        } else {
            ps2slot[i].pad_id = 0;
        }
        switch (ps2slot[i].pad_id) {
        case 0:
            tarpad_root[i].kind = 1;
            tarpad_root[i].anstate = 0;
            for (lp0 = 0; lp0 < 16; lp0++) {
                ps2pad_hard_to_soft[i][lp0][0] = ps2pad_hard_to_soft_dg[lp0][0];
                ps2pad_hard_to_soft[i][lp0][1] = ps2pad_hard_to_soft_dg[lp0][1];
            }
            break;
        case 1:
            tarpad_root[i].kind = 1;
            tarpad_root[i].anstate = 0x60;
            for (lp0 = 0; lp0 < 16; lp0++) {
                ps2pad_hard_to_soft[i][lp0][0] = ps2pad_hard_to_soft_ds2[lp0][0];
                ps2pad_hard_to_soft[i][lp0][1] = ps2pad_hard_to_soft_ds2[lp0][1];
            }
            break;
        case 2:
            tarpad_root[i].kind = 1;
            tarpad_root[i].anstate = 0x73;
            for (lp0 = 0; lp0 < 16; lp0++) {
                ps2pad_hard_to_soft[i][lp0][0] = ps2pad_hard_to_soft_ds2[lp0][0];
                ps2pad_hard_to_soft[i][lp0][1] = ps2pad_hard_to_soft_ds2[lp0][1];
            }
            break;
        }
        if ((ps2slot[i].vprofile & 3) == 0) {
            ps2slot[i].vib = 0;
        } else {
            ps2slot[i].vib = 1;
        }
        ps2slot[i].phase++;
    } else {
        if (scePad2Read(ps2slot[i].socket_id, rdata) < 0) {
            return;
        }
        ps2slot[i].state = 1;
        ps2pad_state[i].ix.ng = 0;
        ps2pad_state[i].ix.kind = 0;
        ps2pad_state[i].ix.sw = rdata[0] << 8 | rdata[1];
        switch (ps2slot[i].pad_id) {
        case 0:
            break;
        case 1:
            ps2pad_state[i].ix.pos.stick.r_ax = rdata[2];
            ps2pad_state[i].ix.pos.stick.r_ay = rdata[3];
            ps2pad_state[i].ix.pos.stick.l_ax = rdata[4];
            ps2pad_state[i].ix.pos.stick.l_ay = rdata[5];
            break;
        case 2:
            ps2pad_state[i].ix.pos.stick.r_ax = rdata[2];
            ps2pad_state[i].ix.pos.stick.r_ay = rdata[3];
            ps2pad_state[i].ix.pos.stick.l_ax = rdata[4];
            ps2pad_state[i].ix.pos.stick.l_ay = rdata[5];
            ps2pad_state[i].ix.depth[0] = rdata[6];
            ps2pad_state[i].ix.depth[1] = rdata[7];
            ps2pad_state[i].ix.depth[2] = rdata[8];
            ps2pad_state[i].ix.depth[3] = rdata[9];
            ps2pad_state[i].ix.depth[4] = rdata[10];
            ps2pad_state[i].ix.depth[5] = rdata[11];
            ps2pad_state[i].ix.depth[6] = rdata[12];
            ps2pad_state[i].ix.depth[7] = rdata[13];
            ps2pad_state[i].ix.depth[8] = rdata[14];
            ps2pad_state[i].ix.depth[9] = rdata[15];
            ps2pad_state[i].ix.depth[10] = rdata[16];
            ps2pad_state[i].ix.depth[11] = rdata[17];
            break;
        default:
            ps2pad_state[i] = ps2pad_clear;
            break;
        }
        if (ps2slot[i].vib_timer != 0) {
            if (--ps2slot[i].vib_timer == 0) {
                flPADShockSet(i, 0, 0);
            }
        }
    }
    tarpad_root[i].state = ps2slot[i].state;
}

/* sets pad pad_id vibrating at level (0 to 7) for time reads, or stops it when time is 0; 0 if the pad can't */
int flPADShockSet(int pad_id, unsigned int level, unsigned int time)
{
    int vib_data_size;
    unsigned char vib_data[2];
    unsigned char profile;
    unsigned char big;

    if (ps2slot[pad_id].vprofile == 0) {
        return 0;
    }
    ps2slot[pad_id].vib_timer = time;
    if (time == 0) {
        if (ps2slot[pad_id].vprofile == 3) {
            profile = 3;
            vib_data_size = 2;
            vib_data[0] = 0;
            vib_data[1] = 0;
        } else {
            profile = 2;
            vib_data_size = 1;
            vib_data[0] = 0;
        }
    } else {
        big = (level & 7) << 5 | 0xF;
        if (ps2slot[pad_id].vprofile == 3) {
            profile = 3;
            vib_data_size = 2;
            vib_data[0] = (big & 0x7F) << 1 | 1;
            vib_data[1] = (big & 0x80) >> 7;
        } else {
            profile = 2;
            vib_data_size = 1;
            vib_data[0] = big;
        }
    }
    return sceVibSetActParam(ps2slot[pad_id].socket_id, 1, &profile, vib_data_size, vib_data) == 1;
}
#endif
