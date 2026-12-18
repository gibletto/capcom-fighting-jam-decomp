/* The sound driver's requests: the sound banks loaded, the music started and stopped, and sounds played. */
#include "adxsub.h"
#include "cri_adxm.h"
#include "cri_adxt.h"
#include "cse.h"
#include "eml.h"
#include "libgraph.h"
#include "loader.h"
#include "player.h"
#include "sel.h"
#include "snd_data.h"
#include "sound.h"
#include "sysdemo.h"
#include "system.h"

#define BANK_COMMON 0 /* the bank the shared sounds use */
#define BANK_PL1 2    /* the banks of the two fighters' voices */
#define BANK_PL2 3
#define BANK_COIN 4   /* the coin's sounds */
#define SND_COIN 49   /* the coin's place in the bank tables */
#ifdef TARGET_EU
#define SND_FILE_COMMON 0x3F /* the shared bank's file, pl_snd_tbl[0] (the European disc's own) */
#define SND_FILE_COIN 0x59   /* the coin bank's file, pl_snd_tbl[SND_COIN] */
#elif defined(TARGET_OVERSEAS)
#define SND_FILE_COMMON 0x40
#define SND_FILE_COIN 0x59
#else
#define SND_FILE_COMMON 0x3D
#define SND_FILE_COIN 0x56
#endif

char *cseTSBDataTable[50] = {
    tsb_com_e, tsb_pl00, tsb_pl00, tsb_pl02, tsb_pl03, tsb_pl04, tsb_pl00, tsb_pl00,
    tsb_pl07, tsb_pl00, tsb_pl00, tsb_pl0a, tsb_pl0b, tsb_pl00, tsb_pl00, tsb_pl00,
    tsb_pl00, tsb_pl10, tsb_pl11, tsb_pl12, tsb_pl13, tsb_pl14, tsb_pl15, tsb_pl16,
    tsb_pl00, tsb_pl18, tsb_pl19, tsb_pl1a, tsb_pl1b, tsb_pl1c, tsb_pl1d, tsb_pl00,
    tsb_pl1f, tsb_pl00, tsb_pl00, tsb_pl22, tsb_pl00, tsb_pl00, tsb_pl00, tsb_pl00,
    tsb_pl00, tsb_pl00, tsb_pl00, tsb_pl00, tsb_pl00, tsb_pl2c, tsb_pl2d, tsb_pl00,
    tsb_pl00, tsb_coin,
};

char *csePHDDataTable[50] = {
    phd_com_e, phd_pl00, phd_pl00, phd_pl02, phd_pl03, phd_pl04, phd_pl00, phd_pl00,
    phd_pl07, phd_pl00, phd_pl00, phd_pl0a, phd_pl0b, phd_pl00, phd_pl00, phd_pl00,
    phd_pl00, phd_pl10, phd_pl11, phd_pl12, phd_pl13, phd_pl14, phd_pl15, phd_pl16,
    phd_pl00, phd_pl18, phd_pl19, phd_pl1a, phd_pl1b, phd_pl1c, phd_pl1d, phd_pl00,
    phd_pl1f, phd_pl00, phd_pl00, phd_pl22, phd_pl00, phd_pl00, phd_pl00, phd_pl00,
    phd_pl00, phd_pl00, phd_pl00, phd_pl00, phd_pl00, phd_pl2c, phd_pl2d, phd_pl00,
    phd_pl00, phd_coin,
};

/* each bank's file on disc (the overseas discs' archive has its own numbering) */
#ifdef TARGET_OVERSEAS
const unsigned short pl_snd_tbl[50] = {
    SND_FILE_COMMON, 0x41, 0x41, 0x42, 0x43, 0x44, 0x41, 0x41, 0x45, 0x41,
    0x41, 0x46, 0x47, 0x41, 0x41, 0x41, 0x41, 0x48, 0x49, 0x4A,
    0x4B, 0x4C, 0x4D, 0x4E, 0x41, 0x4F, 0x50, 0x51, 0x52, 0x53,
    0x54, 0x41, 0x55, 0x41, 0x41, 0x56, 0x41, 0x41, 0x41, 0x41,
    0x41, 0x41, 0x41, 0x41, 0x41, 0x57, 0x58, 0x41, 0x41, 0x59,
};
#else
const unsigned short pl_snd_tbl[50] = {
    0x3D, 0x3E, 0x3E, 0x3F, 0x40, 0x41, 0x3E, 0x3E, 0x42, 0x3E,
    0x3E, 0x43, 0x44, 0x3E, 0x3E, 0x3E, 0x3E, 0x45, 0x46, 0x47,
    0x48, 0x49, 0x4A, 0x4B, 0x3E, 0x4C, 0x4D, 0x4E, 0x4F, 0x50,
    0x51, 0x3E, 0x52, 0x3E, 0x3E, 0x53, 0x3E, 0x3E, 0x3E, 0x3E,
    0x3E, 0x3E, 0x3E, 0x3E, 0x3E, 0x54, 0x55, 0x3E, 0x3E, 0x56,
};
#endif

/* each piece of music's stream */
static unsigned int adx_tbl[54] = {
    0x00, 0x00, 0x01, 0x02, 0x0C, 0x0D, 0x0F, 0x0E, 0x0B, 0x04, 0x06, 0x07, 0x08, 0x09,
    0x05, 0x03, 0x0A, 0x18, 0x13, 0x16, 0x10, 0x11, 0x00, 0x14, 0x15, 0x12, 0x17, 0x18,
    0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x30, 0x31, 0x22, 0x23, 0x24,
    0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x2F, 0x2C, 0x2D, 0x12,
};

/* Sound code of port played, panned to pan (0 to 15) for fighter pl_id. */
void sdRequestCom(unsigned int port, unsigned int code, int pan, int pl_id)
{
    char pan_tbl[16] = { -32, -28, -24, -20, -16, -12, -8, -4, 0, 4, 8, 12, 16, 24, 28, 32 };

    cseTsbRequest(port, code, 2, 6, pan_tbl[pan & 15], 2, pl_id * 10);
}

/* 1 once the sound engine has sent its banks to SPU memory */
static inline int vtrans_end(void)
{
    int end = 0;

    if (cseCheckVTransStatus(0) >= 0) {
        end = 1;
    }
    return end;
}

/* The game kept running until then. */
static inline void vtrans_wait(void)
{
    while (!vtrans_end()) {
        ADXM_ExecMain();
        cseExecServer();
        sceGsSyncV(0);
    }
}

/* Both fighters' voice banks loaded. */
void sdPlVoiceLoadN(void)
{
    PLW *pw;
    int bd_size;
    void *adrs;

    pw = &player_work[0];
    mlMemMapSetPhdAddr(BANK_PL1, csePHDDataTable[pw->pl_type + 1]);
    mlTsbSetBankAddr(BANK_PL1, cseTSBDataTable[pw->pl_type + 1]);
    adrs = pw->ram_adrs + PL_SND_OFFSET;
    bd_size = cseGetBdSize(csePHDDataTable[pw->pl_type + 1]);
    if (bd_size > 0) {
        cseSendBd2SpuWithId(adrs, bd_size, BANK_PL1, pw->pl_type + 1);
    }
    vtrans_wait();
    pw = &player_work[1];
    mlMemMapSetPhdAddr(BANK_PL2, csePHDDataTable[pw->pl_type + 1]);
    mlTsbSetBankAddr(BANK_PL2, cseTSBDataTable[pw->pl_type + 1]);
    adrs = pw->ram_adrs + PL_SND_OFFSET;
    bd_size = cseGetBdSize(csePHDDataTable[pw->pl_type + 1]);
    if (bd_size > 0) {
        cseSendBd2SpuWithId(adrs, bd_size, BANK_PL2, pw->pl_type + 1);
    }
    vtrans_wait();
    disable_request = 0;
}

/* The sound engine's memory set up, and the shared and coin banks loaded. */
void sdInitN(void)
{
    int bd_size;

    mlMemMapInit(SpuMap);
    mlMemMapSetPhdAddr(BANK_COMMON, csePHDDataTable[0]);
    mlTsbSetBankAddr(BANK_COMMON, cseTSBDataTable[0]);
    load_file_mdl(data_load_ptr, SND_FILE_COMMON);
    bd_size = cseGetBdSize(csePHDDataTable[0]);
    if (bd_size > 0) {
        cseSendBd2SpuWithId(data_load_ptr, bd_size, BANK_COMMON, 0);
    }
    vtrans_wait();
    mlMemMapSetPhdAddr(BANK_COIN, csePHDDataTable[SND_COIN]);
    mlTsbSetBankAddr(BANK_COIN, cseTSBDataTable[SND_COIN]);
    load_file_mdl(data_load_ptr, SND_FILE_COIN);
    bd_size = cseGetBdSize(csePHDDataTable[SND_COIN]);
    if (bd_size > 0) {
        cseSendBd2SpuWithId(data_load_ptr, bd_size, BANK_COIN, 0);
    }
    vtrans_wait();
}

void sdRequestEnableN(void)
{
    disable_request = 0;
}

void sdSoundServerN(void)
{
}

/* Music req_no started, unless it is already playing or music is off. */
void sdStreamStartN(unsigned char req_no)
{
    if (req_no == 0) {
        return;
    }
    if (Sys->no_bgm_flag) {
        return;
    }
    if (disable_request) {
        return;
    }
    if (Sys->now_bgm != req_no) {
        Sys->now_bgm = req_no;
        str_play(0, adx_tbl[req_no]);
    }
}

#ifdef TARGET_PS2
void sdStreamPauseN(unsigned char sw)
{
    str_pause(0, sw);
}

#endif
void sdStreamStopN(void)
{
    str_pause(0, 0);
    str_stop(0);
    Sys->now_bgm = 0;
}

void sdAllSeOffN(void)
{
    mlSeStopGlobalAll();
}

void sdAllSoundOffN(void)
{
    mlSeStopGlobalAll();
}

#ifdef TARGET_PS2
/* Every sound effect stopped, the coin's bank too. */
void sdAllSoundOffN2(void)
{
    mlSeStopGlobalAll();
    mlSeStopBankAll(BANK_COIN);
}

/* The sound effects', voices' and coin's banks set to volume vol. */
void sdVolumeSet(unsigned char vol)
{
    mlSysSetBankVolume(BANK_COMMON, vol);
    mlSysSetBankVolume(BANK_PL1, vol);
    mlSysSetBankVolume(BANK_PL2, vol);
    mlSysSetBankVolume(BANK_COIN, vol);
}
#endif

/* The sound effects' and voices' banks set to volume vol. */
void sdVolumePause(unsigned char vol)
{
    mlSysSetBankVolume(BANK_COMMON, vol);
    mlSysSetBankVolume(BANK_PL1, vol);
    mlSysSetBankVolume(BANK_PL2, vol);
}

void sdStrVolumeSetN(void)
{
}

/* Stereo when mode is 1, mono when 0. */
void sdSoundModeSetN(unsigned int mode)
{
    ADXT_SetOutputMono(mode ^ 1);
    mlSysSetMono(mode ^ 1);
}

void sdStreamFadeOutN(unsigned short timer)
{
    str_fadeout(0, timer);
}

void sdStreamFadeInN(unsigned short timer)
{
    str_fadein(0, timer);
}

void sdStVoiceLoadN(void)
{
}

void sdContVoiceLoadN(void)
{
}
