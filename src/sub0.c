/* System routines: the clock, the start-up loads, the soft reset, the controllers and the render modes. */
#include "adxsub.h"
#include "cardinit.h"
#include "flpad.h"
#include "flps2etc.h"
#include "flps2necfont.h"
#include "flps2render.h"
#include "font.h"
#include "key.h"
#include "libcdvd.h"
#include "loader.h"
#include "main.h"
#include "movie.h"
#include "o_sub0.h"
#include "player.h"
#include "ps2pad.h"
#include "screen.h"
#include "sound.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

#define BCD(n) (((n) >> 4 & 0xF) * 10 + ((n) & 0xF))

/* the system textures' and the font's files */
#ifdef TARGET_OVERSEAS
#define FILE_SYS_FONT 0xAD
#define FILE_SYS_ADX  0xAE
#define FILE_SYS_CAP  0xAF
#define FILE_FONT     0xB0
#else
#define FILE_SYS_FONT 0xAE
#define FILE_SYS_ADX  0xAF
#define FILE_SYS_CAP  0xB0
#define FILE_FONT     0xB1
#endif

void system_error(char *msg, short num1, short num2, short num3)
{
}

void SetTrnslMode(unsigned char src, unsigned char dst)
{
    static unsigned int src_mode[10] = { 0, 1, 4, 5, 2, 3, 8, 9, 6, 7 };
    static unsigned int dst_mode[10] = { 0x00, 0x10, 0x40, 0x50, 0x20, 0x30, 0x80, 0x90, 0x60, 0x70 };

    flSetRenderState(FLRENDER_ALPHABLENDMODE, src_mode[src] | dst_mode[dst]);
}

void SetFilterMode(unsigned char mode)
{
    static unsigned int filter_mode[2] = { 0x10000, 0 };

    flSetRenderState(FLRENDER_TEXTUREFILTER, filter_mode[mode]);
}

void SetOpeMode(unsigned char mode)
{
    static unsigned int ope_mode[3] = { 0, 0x400, 0x800 };

    flSetRenderState(FLRENDER_BLENDOPE, ope_mode[mode]);
}

/* the colors of the system font's first five palettes, three to each */
static unsigned int nfcol_tbl[15] = {
    0xFFA1A1A1, 0xFFD3D3D3, 0xFFFFFFFF, 0xFF3F3F3F, 0xFF313131, 0xFF222222, 0xFFA13F3F, 0xFFD33131,
    0xFFFF2222, 0xFFA1A13F, 0xFFD3D331, 0xFFFFFF22, 0xFF606060, 0xFF707070, 0xFF808080,
};

void font_set(void)
{
    int i;
    unsigned int *ptr;

    flfntCreate(flAllocMemory(flfntGetSystemMemorySize()));
    load_file_mdl(np->font_adrs, FILE_FONT);
    flfntInit();
    ptr = nfcol_tbl;
    for (i = 0; i < sizeof(nfcol_tbl) / sizeof(nfcol_tbl[0]) / 3; i++, ptr += 3) {
        flfntSetPalData(i, 0, ptr[0], ptr[1], ptr[2]);
    }
    for (; i < 16; i++) {
        flfntSetPalData(i, 0, -1, -1, -1);
    }
}

/* the background colors bg_set chooses from */
static unsigned int bg_col_tbl[8] = {
    0x00000000, 0xFFFFFFFF, 0xFF7F3F3F, 0xFF3F3F7F, 0xFF5BB2FF, 0xFF000000, 0xFF000000, 0xFFB4F0FF,
};

/* CS_SoftReset inlines it */
#pragma auto_inline on
void bg_set(unsigned char type)
{
    bg_type = type;
    flSetRenderState(FLRENDER_BACKCOLOR, type < sizeof(bg_col_tbl) / sizeof(bg_col_tbl[0]) ? bg_col_tbl[type] : 0xFF000000);
}
#pragma auto_inline reset

/* a held key repeats: after 36 frames it is given again every 6 */
static inline void CS_key_repeat(PSW *sw)
{
    sw->repeat = 0;
    if (sw->old == sw->new) {
        sw->repeat_count++;
        if (sw->repeat_count > 30) {
            if (sw->repeat_count > 35) {
                sw->repeat_count = 30;
                sw->repeat = sw->new;
            }
        }
    } else {
        sw->repeat_count = 0;
    }
}

static void CS_IORead(void)
{
    unsigned int p0;
    unsigned short nm;
    int i;

    flPADGetALL();
    for (i = 0; i < 4; i++) {
        CS_PadInfo[i].connect1 = CS_PadInfo[i].connect;
#ifdef HOST_PORT
        /* a host has only pads 0 and 1; the arcade and the PS2 read past them into bytes that never show a pad */
        if (i < 2 && flpad_adr[0][i].state == 1) {
#else
        if (flpad_adr[0][i].state == 1) {
#endif
            CS_PadInfo[i].connect = (flpad_adr[0][i].kind & 3) != 0;
        } else {
            CS_PadInfo[i].connect = 0;
        }
        CS_PadInfo[i].type = 0;
    }
    for (i = 0; i < 2; i++) {
#ifdef TARGET_PS2
        if (CS_Option_Work.analog_stick) {
            /* the analog option off: the sticks and their direction bits (16 up) read as still */
            memset(&flpad_adr[0][i].anshot, 0, sizeof(FLPAD_ANSHOT));
            memset(&flpad_adr[0][i].stick[0], 0, sizeof(FLPAD_STICK));
            memset(&flpad_adr[0][i].stick[1], 0, sizeof(FLPAD_STICK));
            flpad_adr[0][i].sw &= 0xFFFF;
            flpad_adr[0][i].sw_old &= 0xFFFF;
            flpad_adr[0][i].sw_new &= 0xFFFF;
            flpad_adr[0][i].sw_off &= 0xFFFF;
            flpad_adr[0][i].sw_chg &= 0xFFFF;
        }
#endif
        Psw[i].a_x = 0;
        Psw[i].a_y = 0;
        if (flpad_adr[0][i].state == 1) {
            Psw[i].old = Psw[i].new;
            if (flpad_adr[0][i].anstate & 0x30) {
                Psw[i].a_x = flpad_adr[0][i].stick[0].x;
                Psw[i].a_y = flpad_adr[0][i].stick[0].y;
            }
            player_work[i].s0_x = flpad_adr[0][i].stick[0].x;
            player_work[i].s0_y = flpad_adr[0][i].stick[0].y;
            player_work[i].s0_ang = flpad_adr[0][i].stick[0].ang;
            player_work[i].s0_pow = flpad_adr[0][i].stick[0].pow;
            player_work[i].s1_ang = flpad_adr[0][i].stick[1].ang;
            player_work[i].s1_pow = flpad_adr[0][i].stick[1].pow;
            player_work[i].r_pow = flpad_adr[0][i].anshot.pow[6];
            player_work[i].l_pow = flpad_adr[0][i].anshot.pow[10];
            if (player_work[i].s0_pow < 77) {
                player_work[i].gc_jump_lev = 0;
            } else if (player_work[i].s0_pow > 112) {
                player_work[i].gc_jump_lev = 2;
            } else {
                player_work[i].gc_jump_lev = 1;
            }
            if (player_work[i].s1_pow < 32) {
                player_work[i].s1_lev = 0;
            } else if (player_work[i].s1_pow < 77) {
                player_work[i].s1_lev = 1;
            } else if (player_work[i].s1_pow < 112) {
                player_work[i].s1_lev = 2;
            } else {
                player_work[i].s1_lev = 3;
            }
            player_work[i].s1_dir = (player_work[i].s1_ang + 11) % 360 / 22.5f;
            if (!player_work[i].pl_chr_dir) {
                player_work[i].s1_dir = (32 - (player_work[i].s1_dir + 8)) % 16;
            }
            if (player_work[i].r_pow < 32) {
                player_work[i].r_lev = 0;
            } else if (player_work[i].r_pow < 64) {
                player_work[i].r_lev = 1;
            } else if (player_work[i].r_pow < 115) {
                player_work[i].r_lev = 2;
            } else {
                player_work[i].r_lev = 3;
            }
            if (player_work[i].l_pow < 32) {
                player_work[i].l_lev = 0;
            } else if (player_work[i].l_pow < 64) {
                player_work[i].l_lev = 1;
            } else if (player_work[i].l_pow < 115) {
                player_work[i].l_lev = 2;
            } else {
                player_work[i].l_lev = 3;
            }
            p0 = flpad_adr[0][i].sw;
            nm = 0;
            if (player_work[i].in_screen) {
                if (Sys->cs_mode_flag == HOME_TRAINING && CS_Train_Work.rep_flag) {
                    if (!player_work[(Sys->cs_player_flag & 1) != 0].gc_grv_flag || CS_Pause_Work.pause_flag) {
                        if (p0 & KEY_UP) nm |= KEY_UP;
                        if (p0 & KEY_DOWN) nm |= KEY_DOWN;
                        if (p0 & KEY_LEFT) nm |= KEY_LEFT;
                        if (p0 & KEY_RIGHT) nm |= KEY_RIGHT;
                    }
                } else if (!player_work[i].gc_grv_flag || CS_Pause_Work.pause_flag) {
                    if (p0 & KEY_UP) nm |= KEY_UP;
                    if (p0 & KEY_DOWN) nm |= KEY_DOWN;
                    if (p0 & KEY_LEFT) nm |= KEY_LEFT;
                    if (p0 & KEY_RIGHT) nm |= KEY_RIGHT;
                }
            } else {
                if (p0 & KEY_UP) nm |= KEY_UP;
                if (p0 & KEY_DOWN) nm |= KEY_DOWN;
                if (p0 & KEY_LEFT) nm |= KEY_LEFT;
                if (p0 & KEY_RIGHT) nm |= KEY_RIGHT;
            }
            /* with the analog stick on and the lever still, the stick's directions (bits 16 to 19) */
            if ((flpad_adr[0][i].anstate & 0x30) && !nm) {
                if (p0 & KEY_UP << 16) nm |= KEY_UP;
                if (p0 & KEY_DOWN << 16) nm |= KEY_DOWN;
                if (p0 & KEY_LEFT << 16) nm |= KEY_LEFT;
                if (p0 & KEY_RIGHT << 16) nm |= KEY_RIGHT;
            }
            if (p0 & KEY_LP) nm |= KEY_LP;
            if (p0 & KEY_MP) nm |= KEY_MP;
            if (p0 & KEY_HP) nm |= KEY_HP;
            if (p0 & KEY_LK) nm |= KEY_LK;
            if (p0 & KEY_MK) nm |= KEY_MK;
            if (p0 & KEY_HK) nm |= KEY_HK;
            if (p0 & KEY_L1) nm |= KEY_L1;
            if (p0 & KEY_L2) nm |= KEY_L2;
            if (p0 & KEY_START) nm |= KEY_START;
            if (p0 & KEY_SELECT) nm |= KEY_SELECT;
            Psw[i].new = nm;
        } else {
            Psw[i].new = 0;
        }
        Psw[i].on = ~Psw[i].old & Psw[i].new;
        Psw[i].off = Psw[i].old & ~Psw[i].new;
        CS_key_repeat(&Psw[i]);
    }
}

int VBlankInIrq(void)
{
    Sys->system_timer++;
    OverIntFlag++;
#ifdef TARGET_EU
    if (Pal_flag) { /* a microsecond count: 50 frames a second */
        acr_timer += 20001;
    } else {
        acr_timer += 16667;
    }
#else
    acr_timer += 16667;
#endif
    if (SystemSleep) {
        SystemSleep--;
    }
    CS_IORead();
    return 0;
}

#ifdef TARGET_PS2
/* start and select held two seconds on either pad: no 0 asks the menu for the reset, no 1 resets now */
int CS_SoftResetCheck(int no)
{
    int i;
    int ret = 0;

    if (!Sys->vm_busy_flag) {
        for (i = 0; i < 2; i++) {
            if (Psw[i].new == (KEY_START | KEY_SELECT)) {
#ifdef TARGET_OVERSEAS
                if (++CS_ResetTimer < 120) { /* the overseas discs want them held two seconds */
                    return 0;
                }
#endif
                ret = 1;
                switch (no) {
                case 0:
                    CS_ResetReq = ret;
                    goto end;
                case 1:
                    CS_SoftReset(ret);
                    goto end;
                }
            }
        }
    }
end:
    CS_ResetTimer = 0;
    return ret;
}
#endif

void CS_SoftReset(int flag)
{
    if (Sys->r_no_0 == 1 && Sys->r_no_1 == 2) {
        movie_exit();
    }
    SystemSleep = 30;
    Sys->game_status = PLAY_DEMO;
    Sys->r_no_0 = 1;
    Sys->r_no_1 = 0;
    Sys->r_no_2 = 0;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->next_demo_no = 5;
    Sys->demo_init_load = 0;
    Sys->demo_loop_cnt = 0;
    Sys->demo_rank_type = 0;
    Sys->demo_rank_cnt = 0;
    memset(&SelectWork, 0, sizeof(SelectWork));
    load_req_kill();
    GameTransReset();
    SysTransReset();
    screen_init();
    Work_init_all_all();
    bg_set(0);
    CS_ConfigSet();
    sdStreamStopN();
#ifdef TARGET_PS2
    sdAllSoundOffN2();
    Vib_stop();
#else
    sdAllSoundOffN();
#endif
    Texture_Init();
}

void CS_ConfDefault(void)
{
    CS_Option_Work = option_init_tbl;
    CS_Adjust_X = 0.0f;
    CS_Adjust_Y = 0.0f;
    CS_ConfigSet();
    memcpy(UsePlayer, use_player_init_tbl, sizeof(UsePlayer));
    memcpy(ColPlayer, col_player_init_tbl, sizeof(ColPlayer));
}

void CS_SoundDefault(void)
{
#ifdef TARGET_PS2
    if (CS_Option_Work.sound_type) {
#else
    if (Sys->sound_type) {
#endif
        sdSoundModeSetN(1);
    } else {
        sdSoundModeSetN(0);
    }
}

void AdjustScreen(void)
{
    CS_Adjust_X = CS_Option_Work.adjust_x;
    CS_Adjust_Y = CS_Option_Work.adjust_y;
    flAdjustScreen(CS_Adjust_X, CS_Adjust_Y);
}

void CS_InitLoad(void)
{
    char *adrs = data_load_ptr;

    load_bin(FILE_SYS_FONT | AFS_DATA, adrs);
    SysFont = flCreateTextureFromTim2_mem(adrs, 4);
    font_set();
#ifdef TARGET_JP
    load_file_mdl(FIX_FREE_WORK_START, 2);
    load_file_mdl(FIX_FREE_WORK_START + FIX_OPT_MODEL0, 0x11);
    load_file_mdl(FIX_FREE_WORK_START + FIX_OPT_MODEL1, 0x12);
    load_file_mdl(FIX_FREE_WORK_START + 0x587000, 0xB2);
#elif defined(TARGET_EU)
    load_file_mdl(FIX_FREE_WORK_START, 2);
    load_file_mdl(FIX_FREE_WORK_START + FIX_OPT_MODEL0, 0x15);
    load_file_mdl(FIX_FREE_WORK_START + FIX_OPT_MODEL1, 0x16);
    load_file_mdl(FIX_FREE_WORK_START + 0x587000, 0xB1);
#elif defined(TARGET_PS2)
    load_file_mdl(FIX_FREE_WORK_START, 3);
    load_file_mdl(FIX_FREE_WORK_START + FIX_OPT_MODEL0, 0x15);
    load_file_mdl(FIX_FREE_WORK_START + FIX_OPT_MODEL1, 0x16);
    load_file_mdl(FIX_FREE_WORK_START + 0x587000, 0xB2);
#else
    load_file_mdl(FIX_FREE_WORK_START, 2);
#endif
}

void CS_InitLoad2(void)
{
    char *adrs = data_load_ptr;

    load_bin(FILE_SYS_ADX | AFS_DATA, adrs);
    SysADX = flCreateTextureFromTim2_mem(adrs, 4);
    load_bin(FILE_SYS_CAP | AFS_DATA, adrs);
    SysCAP = flCreateTextureFromTim2_mem(adrs, 4);
#ifdef TARGET_JP
    /* the arcade's file numbers */
    load_bin_req(3 | AFS_DATA, FIX_FREE_WORK_START + FIX_PIT_MODEL0);
    load_bin_req(4 | AFS_DATA, FIX_FREE_WORK_START + FIX_PIT_MODEL1);
    load_bin_req(0x15 | AFS_DATA, FIX_FREE_WORK_START + FIX_SEL_MODEL2);
    load_bin_req(1 | AFS_DATA, FIX_FREE_WORK_START + FIX_EFT_MODEL);
    load_bin_req(0x30 | AFS_DATA, FIX_FREE_WORK_START + FIX_PIT_FACE);
    load_bin_req(7 | AFS_DATA, FIX_FREE_WORK_START + FIX_SEL_MODEL);
    load_bin_req(0x8B | AFS_DATA, FIX_FREE_WORK_START + FIX_SEL_FACE);
    load_bin_req(8 | AFS_DATA, FIX_FREE_WORK_START + FIX_WIP_MODEL);
    load_bin_req(9 | AFS_DATA, FIX_FREE_WORK_START + FIX_WIN_MODEL);
#elif defined(TARGET_PS2)
    load_bin_req(5 | AFS_DATA, FIX_FREE_WORK_START + FIX_PIT_MODEL0);
    load_bin_req(6 | AFS_DATA, FIX_FREE_WORK_START + FIX_PIT_MODEL1);
    load_bin_req(0x19 | AFS_DATA, FIX_FREE_WORK_START + FIX_SEL_MODEL2);
    load_bin_req(1 | AFS_DATA, FIX_FREE_WORK_START + FIX_EFT_MODEL);
    load_bin_req(0x32 | AFS_DATA, FIX_FREE_WORK_START + FIX_PIT_FACE);
    load_bin_req(0xA | AFS_DATA, FIX_FREE_WORK_START + FIX_SEL_MODEL);
    load_bin_req(0x8A | AFS_DATA, FIX_FREE_WORK_START + FIX_SEL_FACE);
#ifdef TARGET_EU
    load_bin_req(0xB | AFS_DATA, FIX_FREE_WORK_START + FIX_WIP_MODEL);
#else
    load_bin_req(0xC | AFS_DATA, FIX_FREE_WORK_START + FIX_WIP_MODEL);
#endif
    load_bin_req(0xD | AFS_DATA, FIX_FREE_WORK_START + FIX_WIN_MODEL);
#else
    load_file_mdl(FIX_FREE_WORK_START + FIX_WIP_MODEL, 8);
    load_file_mdl(FIX_FREE_WORK_START + FIX_EFT_MODEL, 1);
    load_file_mdl(FIX_FREE_WORK_START + FIX_PIT_MODEL0, 3);
    load_file_mdl(FIX_FREE_WORK_START + FIX_PIT_MODEL1, 4);
    load_file_mdl(FIX_FREE_WORK_START + FIX_PIT_FACE, 0x30);
    load_file_mdl(FIX_FREE_WORK_START + FIX_SEL_MODEL, 7);
    load_file_mdl(FIX_FREE_WORK_START + FIX_SEL_FACE, 0x8B);
#endif
}

int flMISCGetDate(MISC_DATE *date)
{
    sceCdCLOCK rtc;

    memset(date, 0, sizeof(MISC_DATE));
    if (!sceCdReadClock(&rtc)) {
        return 0;
    }
    date->year = BCD(rtc.year) + 2000;
    date->month = BCD(rtc.month);
    date->day = BCD(rtc.day);
    date->hour = BCD(rtc.hour);
    date->minute = BCD(rtc.minute);
    date->second = BCD(rtc.second);
    date->dayofweek = (date->year + date->year / 4 - date->year / 100 + date->year / 400 + (date->month * 13 + 8) / 5 + date->day) % 7;
    return 0;
}

#ifdef TARGET_PS2
/* a side's vibration: a kind's frames left, -1 while a request waits for Vib_execute */
typedef struct {
    int vib_timer; /* 0x0 */
    int vib_kind;  /* 0x4 */
} VIB_WORK;

/* a vibration kind: its frames and the two motors' settings */
typedef struct {
    int vib_time; /* 0x0 */
    int param0;   /* 0x4 */
    int param1;   /* 0x8 */
} VIB_REQ;

VIB_WORK Vib_work[2];
unsigned char act_direct[6]; /* the motors' settings */
unsigned char act_align[6];  /* the pad's motors as flPADShockSet sets them up */

/* whether side plid's pad is connected and can vibrate */
static inline int vib_pad(int plid)
{
    int vib;

    if (CS_PadInfo[plid].connect == 0) {
        vib = 0;
    } else {
        vib = flpad_adr[0][plid].conn.ps.vib;
    }
    return vib;
}

void Vib_init(void)
{
    act_align[0] = 0;
    act_direct[0] = 0;
    act_align[1] = 1;
    act_align[2] = 0xFF;
    act_align[3] = 0xFF;
    act_align[4] = 0xFF;
    act_align[5] = 0xFF;
    act_direct[1] = 0;
    act_direct[2] = 0;
    act_direct[3] = 0;
    act_direct[4] = 0;
    act_direct[5] = 0;
    Vib_work[0].vib_timer = 0;
    Vib_work[0].vib_kind = 0;
    Vib_work[1].vib_timer = 0;
    Vib_work[1].vib_kind = 0;
}

/* side plid's pad vibrates as kind, unless a lower kind is running */
void Vib_req(int plid, int kind)
{
    if (Sys->cs_mode_flag == HOME_REPLAY) {
        return;
    }
    if (!CS_Pause_Work.pause_flag && Sys->cs_mode_flag == HOME_TRAINING && !(CS_Pause_Work.player & (1 << plid))
        && CS_Train_Work.dummy[1] != 4) {
        return;
    }
    if (Vib_work[plid].vib_timer && Vib_work[plid].vib_kind < kind) {
        return;
    }
    if (CS_Option_Work.purupuru & (1 << plid)) {
        Vib_work[plid].vib_timer = -1;
        Vib_work[plid].vib_kind = kind;
    }
}

/* CS_SoftReset inlines it */
#pragma auto_inline on
void Vib_stop(void)
{
    Vib_work[0].vib_kind = 0;
    Vib_work[0].vib_timer = 1;
    Vib_work[1].vib_kind = 0;
    Vib_work[1].vib_timer = 1;
}
#pragma auto_inline reset

/* starts each side's requested vibration and stops it when its time runs out */
void Vib_execute(void)
{
    static VIB_REQ vib_req_tbl[10] = {
        { 0, 0, 0 },     { 30, 1, 255 }, { 4, 1, 255 },  { 8, 1, 255 },  { 12, 1, 255 },
        { 16, 1, 255 },  { 8, 1, 255 },  { 30, 1, 255 }, { 80, 1, 255 }, { 80, 1, 255 },
    };
    int plid;
    int kind;

    for (plid = 0; plid < 2; plid++) {
        if (Vib_work[plid].vib_timer < 0) {
            if ((Sys->r_no_0 == 2 && !player_work[plid].pl_enemy_flag) || Sys->r_no_0 == 3
                || CS_Pause_Work.pause_flag) {
                kind = Vib_work[plid].vib_kind;
                Vib_work[plid].vib_timer = vib_req_tbl[kind].vib_time;
                if (vib_pad(plid)) {
                    act_direct[0] = vib_req_tbl[kind].param0;
                    act_direct[1] = vib_req_tbl[kind].param1;
                    if (!flPADShockSet(plid, 7, Vib_work[plid].vib_timer)) {
                        Vib_work[plid].vib_timer = -1;
                    }
                }
            } else {
                Vib_work[plid].vib_timer = 0;
                Vib_work[plid].vib_kind = 0;
            }
        }
        if (Vib_work[plid].vib_timer > 0) {
            Vib_work[plid].vib_timer--;
            if (Vib_work[plid].vib_timer == 0 && vib_pad(plid)) {
                act_direct[0] = 0;
                act_direct[1] = 0;
                if (!flPADShockSet(plid, 0, 0)) {
                    Vib_work[plid].vib_timer = 1;
                }
            }
        }
    }
}
#else
/* the arcade has no vibration */
void Vib_req(int plid, int kind)
{
}
#endif
