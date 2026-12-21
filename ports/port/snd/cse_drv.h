/* cse_drv.h  The sound engine's driver on the host (cse_drv.c): what the IOP's driver does with the game's commands,
   over spu.c's voices */
#ifndef CSE_DRV_H
#define CSE_DRV_H

#include <stdint.h>

/* a request's voice: who it is (to find it again), how it plays, and which voices it stops or drops */
typedef struct {
    uint16_t flags; /* CSE_F_*: what a stop, key-off or LFO matches on */
    uint8_t attr;   /* CSE_A_* */
    uint8_t prio;
    uint8_t bank;
    uint8_t note;
    uint8_t id1, id2;
    int16_t vol, pan, pitch;
    int16_t bend; /* -0x2000 to 0x1FFF: the sample's bend range down or up */
    uint8_t limit; /* the most voices of its kind at once */
    uint32_t kofftime; /* driver ticks to its key-off, or 0 */
    uint32_t guid;
} CseReq;

#define CSE_F_PRIO 0x01   /* a lower prio's request leaves a voice alone */
#define CSE_F_GLOBAL 0x02 /* voices started with it, or a match on them */
#define CSE_F_BANK 0x04   /* a match on the bank */
#define CSE_F_LOCAL 0x08  /* a match on the voices started without CSE_F_GLOBAL */
#define CSE_F_NOTE 0x10
#define CSE_F_ID1 0x20
#define CSE_F_ID2 0x40
#define CSE_F_GUID 0x80

/* attribute bits: 0x01 the SPU2's first core, else the second (0x03: the PS2's driver takes the one with fewer
   voices playing); 0x04 and 0x08 the left's and the right's effect send, silent as the effects are off; 0x80 */
#define CSE_A_INVERT 0x80 /* the PS2's driver turns the left's phase over */

/* a split's sound: its program's and sample's settings (the PHD's) */
typedef struct {
    uint8_t vol, pan;
    int16_t pitch; /* in cents from the sample's base */
    uint16_t bend_low, bend_high; /* a full bend's cents down and up */
    uint16_t adsr1, adsr2;
    uint32_t freq; /* the sample's rate */
    uint32_t s_addr; /* its first byte in the SPU's RAM */
} CseSound;

void cse_drv_reset(void);
/* the voice's own number (never 0, none alike), or 0 when no voice was free */
uint32_t cse_drv_start(const CseReq *rq, const CseSound *snd);
/* the voice cse_drv_start numbered so stopped, if it's still that one's (snd_req.c's: a start a frame run again
   doesn't make) */
void cse_drv_stop_started(uint32_t started);
void cse_drv_key_off(const CseReq *rq);
void cse_drv_stop(const CseReq *rq);
void cse_drv_lfo(const CseReq *rq, uint16_t pmd_speed, uint16_t pmd_depth, uint16_t amd_speed, uint16_t amd_depth);
/* bank 0xFF: the master volume; vol 0 to 127 */
void cse_drv_bank_volume(int bank, int vol);
void cse_drv_mono(int on);
/* the game's mono ignored (kept, for when this is turned off) */
void cse_drv_force_stereo(int on);
/* the driver's tick, 250 a second */
void cse_drv_tick(void);

#endif
