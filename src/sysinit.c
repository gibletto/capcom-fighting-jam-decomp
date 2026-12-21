/* The system's start-up steps: the backup and settings loaded, then the boot messages. The console checks
   the pads and asks for the video mode instead. */
#include "arcade.h"
#include "bootsub.h"
#include "flps2necfont.h"
#include "key.h"
#include "mcsub.h"
#include "o_sub0.h"
#include "sysdata.h"
#include "sysdemo.h"
#include "sysinit.h"
#include "system.h"

#define MSG_TIME 120 /* the frames each boot message stays up */

static void init_system(void);
#ifdef TARGET_PS2
static void init_padcheck(void);
static void init_videomode(void);
#endif
static void init_exit(void);
#ifndef TARGET_PS2
static void init_backup(void);
static void init_message(void);
static void init_msg_start(void);
static void init_msg_first(void);
static void init_msg_title(void);
static void init_msg_warning(void);
#endif

void MainInit(void)
{
#ifdef TARGET_PS2
    static void (*MainInitJmpTbl[4])(void) = { init_system, init_padcheck, init_videomode, init_exit };

    MainInitJmpTbl[Sys->r_no_1]();
#else
    static void (*MainInitJmpTbl[4])(void) = { init_system, init_backup, init_message, init_exit };

    MainInitJmpTbl[Sys->r_no_1]();
    coin_ck();
#endif
}

#ifdef TARGET_PS2
static void init_system(void)
{
    Sys->r_no_1++;
    RndInit();
    MemcardInit();
}

/* waits for a pad; one held with LP MP LK and MK turns the analog sticks off */
static void init_padcheck(void)
{
    short i;

    if (!PadDisconCheck()) {
        Sys->r_no_1++;
        Sys->r_no_2 = 0;
        for (i = 0; i < 2; i++) {
            if ((Psw[i].new & (KEY_LP | KEY_MP | KEY_LK | KEY_MK)) == (KEY_LP | KEY_MP | KEY_LK | KEY_MK)) {
                Sys->analog_disable = 1;
                CS_Option_Work.analog_stick = 1;
            }
        }
    }
}

static void init_videomode(void)
{
#ifdef HOST_PORT /* a host's display runs at 60 Hz: the game as NTSC sets it, without the PAL menu */
    Sys->r_no_1++;
    Sys->r_no_2 = 0;
#else
    if (!VideoModeSelect()) {
        Sys->r_no_1++;
        Sys->r_no_2 = 0;
    }
#endif
}
#else
static void init_system(void)
{
    switch (Sys->r_no_2) {
    case 0:
        Sys->r_no_2++;
        patch_load();
        break;
    case 1:
        Sys->r_no_1++;
        Sys->r_no_2 = 0;
        RndInit();
        break;
    }
}
#endif

static void init_exit(void)
{
    Sys->game_status = PLAY_DEMO;
    Sys->r_no_0 = 1;
    Sys->r_no_1 = 0;
    Sys->r_no_2 = 0;
}

#ifndef TARGET_PS2
static void init_backup(void)
{
    Sys->r_no_1++;
    backup_load();
    arcade_config_set();
    ranking_load();
}

static char *first_boot_msg[1] = { "First Boot" };
static char *title_msg[3] = { "  CAPCOM FIGHTING JAM", "     2004/ 9/13", "        JAPAN" };
static char *warning_msg[9] = {
    "                WARNING",
    "This game is for use in Japan only.",
    "Sales, export or operation outside this",
    "country may be construed as",
    "copyright and trademark infringement",
    " and is strictly prohibited.",
    "Violators are subject to severe penalties",
    "and will be prosecuted the full extent",
    "of the law.",
};

static void init_message(void)
{
    static void (*init_msg_jmp[4])(void) = { init_msg_start, init_msg_first, init_msg_title, init_msg_warning };

    init_msg_jmp[Sys->r_no_2]();
}

static void init_msg_start(void)
{
    Sys->r_no_2++;
    Sys->cnt_2 = MSG_TIME;
    sys_set_update();
}

/* "First Boot", on a board that hasn't been set up before */
static void init_msg_first(void)
{
    if (!booted_before) {
        flfntLocate(270, 210);
        flfntPrintf("%s", first_boot_msg[0]);
        if (--Sys->cnt_2 <= 0) {
            Sys->r_no_2++;
            Sys->cnt_2 = MSG_TIME;
        }
    } else {
        Sys->r_no_2++;
        Sys->cnt_2 = MSG_TIME;
    }
}

static void init_msg_title(void)
{
    int i;

    flfntSetZ(13.0f);
    flfntSetPalette(0);
    flfntSetSize(24, 24);
    for (i = 0; i < 3; i++) {
        flfntLocate(176, 160 + i * 32);
        flfntPrintf("%s", title_msg[i]);
    }
    if (--Sys->cnt_2 <= 0) {
        Sys->r_no_2++;
        Sys->cnt_2 = MSG_TIME;
    }
}

static void init_msg_warning(void)
{
    int i;

    flfntSetZ(13.0f);
    flfntSetPalette(0);
    flfntSetSize(26, 26);
    for (i = 0; i < 9; i++) {
        flfntLocate(56, 88 + i * 32);
        flfntPrintf("%s", warning_msg[i]);
    }
    if (--Sys->cnt_2 <= 0) {
        Sys->r_no_1++;
        Sys->r_no_2 = 0;
    }
}
#endif
