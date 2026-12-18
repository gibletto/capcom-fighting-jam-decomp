/* The system's start and the frame loop. */
#include "arcade.h"
#include "camera.h"
#include "cs_menu.h"
#include "light.h"
#include "o_sub2.h"
#include "ranking.h"
#include "screen.h"
#include "softdip.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "sysgame.h"
#include "sysinit.h"
#include "system.h"
#include "trans.h"
#include "work.h"

void System_Init(void)
{
    Sys = &SystemWork;
    memset(&SystemWork, 0, 0x100);
    Sys->game_status = PLAY_INIT;
    Sys->monitor_type = 1;
    Sys->next_demo_no = 0;
    Sys->back_load_flag = 0;
    Sys->reload_flag = 0;
    Pal_timer = 5;
    Pal_flag = 0;
    Pal_turbo = 0;
    SystemSleep = 3;
    Debug_type = 0;
    Debug_in = 0;
    stage_type = 0;
    fog_type = 0;
    reload_flag = 0;
    camera_init(0);
    bg_set(0);
    light_set(0);
    softdip_init();
    Sys->test_test_flag = 0;
    Rank_work_init();
    Work_init_all_all();
}

static void (*main_loop_jmp[4])(void) = { MainInit, MainDemo, MainGame, MainMenu };

void Main_Loop(void)
{
#ifdef TARGET_EU
    /* PAL's 50 frames a second: every fifth frame runs the game twice */
    Pal_turbo = 0;
    if (Pal_flag && --Pal_timer <= 0) {
        Pal_turbo = 1;
        Pal_timer = 5;
    }
#endif
#ifdef TARGET_PS2
    if (!Sys->stop_flag) {
#else
    test_mode_ck();
    if (Debug_type & DEBUG_TEST) {
        test_mode_main();
    } else if (!Sys->stop_flag) {
#endif
        GameTransReset();
        if (!SystemSleep) {
            main_loop_jmp[Sys->r_no_0]();
            screen_move();
        }
#ifdef TARGET_PS2
        Vib_execute();
#endif
    }
#ifdef TARGET_EU
    if (reload_flag) {
        Pal_turbo = 0;
        Pal_timer = 1;
    }
    /* the second run sees no new presses */
    Psw[0].on = 0;
    Psw[1].on = 0;
    if (Pal_turbo) {
        Pal_turbo = 0;
        SysTransReset();
        GameTransReset();
        if (!SystemSleep) {
            main_loop_jmp[Sys->r_no_0]();
            screen_move();
        }
        Vib_execute();
    }
#endif
    cpsprsyc();
}
