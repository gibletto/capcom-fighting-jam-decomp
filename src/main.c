/* The main loop and its setup: the game's memory carved up, the system and the board started, then a frame per
   vertical blank. */
#include "adxsub.h"
#include "arcade.h"
#include "camera.h"
#include "flpad.h"
#include "flps2etc.h"
#include "flps2render.h"
#include "foundaps2.h"
#include "light.h"
#include "main.h"
#include "mtrans.h"
#include "o_sub0.h"
#include "pause.h"
#include "sound.h"
#include "sub0.h"
#include "sub1.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"

#define APP_MEM_SIZE 0x1280000

/* the address offset bytes into the game's memory */
#define APP_MEM(offset) (void *)((unsigned int)app_mem_top + (offset))

void main(void)
{
    while (flInitialize(640, 448) == 0) {}
    flSetRenderState(FLRENDER_BACKCOLOR, 0);
    system_w_init();
    Adx_init();
    str_master_vol(1);
    sdInitN();
    CS_InitLoad();
#ifndef TARGET_PS2
    CS_InitLoad2();
    arcade_init();
    coin_ck_init();
#endif
    while (1) {
        VBlankInIrq();
        SysTransReset();
        FukaFlag = 0;
        RenderEndFlag = 0;
        OverIntFlag = 0;
        Main_Loop();
        sdSoundServerN();
        flBeginRender();
        flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
        flSetRenderState(FLRENDER_TEXTUREFILTER, 0);
        GameTrans();
        FukaFlag = 1;
        SysTrans();
        Sys->stop_flag = 0;
        flSetRenderState(FLRENDER_ALPHABLENDMODE, 1);
        flEndRender();
        Adx_server();
        flFlip(0);
    }
}

void system_w_init(void)
{
    app_mem_top = flAllocMemory(APP_MEM_SIZE);
    flMemset(app_mem_top, 0, APP_MEM_SIZE);
    FIX_FREE_WORK_START = app_mem_top;
#ifdef TARGET_PS2
    RAM_FREE_WORK_START = APP_MEM(0x595000);
    clay_heap_area = APP_MEM(0xCC3000);
    material_heap_area = APP_MEM(0xCDD400);
    hierarchy_heap_area = APP_MEM(0xCF1400);
    mdlw_heap_area = APP_MEM(0xCFDC00);
    mdl_load_ptr = APP_MEM(0xCFFC00);
    data_load_ptr = APP_MEM(0xEFFC00);
    arc_load_ptr = APP_MEM(0x10FFC00);
#else
    RAM_FREE_WORK_START = APP_MEM(0x500000);
    clay_heap_area = APP_MEM(0xC40000);
    material_heap_area = APP_MEM(0xC5A400);
    hierarchy_heap_area = APP_MEM(0xC6E400);
    mdlw_heap_area = APP_MEM(0xC7AC00);
    mdl_load_ptr = APP_MEM(0xC7CC00);
    data_load_ptr = APP_MEM(0xE7CC00);
    arc_load_ptr = APP_MEM(0x107CC00);
#endif
    flSetRenderState(FLRENDER_ZOPE, 3);
    AR_camera_init();
    light_init();
    flPADFixedAnalogSelectSwitch(1);
    System_Init();
    CS_ConfDefault();
    CS_TrainInit();
#ifdef TARGET_US
    Sys->country_flag = 1;
#elif defined(TARGET_EU)
    Sys->country_flag = 2;
#else
    Sys->country_flag = 0;
#endif
#ifdef TARGET_PS2
    Sys->next_demo_no = 6;
#else
    Sys->next_demo_no = 7;
#endif
    Sys->monitor_type = 1;
    CS_ConfigSet();
#ifdef TARGET_PS2
    Vib_init();
#endif
    all_reset();
    flMeltTransTerminate();
}

/* Resetting the texture state: melt transitions stopped, models and textures released. */
void Texture_Init(void)
{
    flMeltTransTerminate();
    all_reset();
}
