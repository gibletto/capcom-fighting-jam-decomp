/* The console's screen position page: the lever moves the picture, a button keeps or resets it. */
#include "adxsub.h"
#include "cardinit.h"
#include "cs_menu.h"
#include "key.h"
#include "loader.h"
#include "main.h"
#include "op_mode.h"
#include "op_mode3.h"
#include "op_mode4.h"
#include "screen.h"
#include "sel.h"
#include "sub0.h"
#include "system.h"
#include "work.h"

/* moves the picture to the page's offsets */
static inline void display_adjust_set(void)
{
    CS_Option_Work.adjust_x = display_adjust_buff[0];
    CS_Option_Work.adjust_y = display_adjust_buff[1];
    AdjustScreen();
}

/* Sys->r_no_7 is the cursor: 0 move the picture, 1 moving it, 2 reset, 3 back to the menu. */
void display_adjust_move(void)
{
    unsigned short sw;

    switch (Sys->r_no_6) {
    case 0:
        Sys->r_no_6++;
        load_req_kill();
        Texture_Init();
        Work_init_all();
        bak_load_model();
        back_mdl_init(0);
        opt_load_model(5);
        cs_mdl_init(5);
        display_adjust_buff[0] = CS_Option_Work.adjust_x;
        display_adjust_buff[1] = CS_Option_Work.adjust_y;
        display_adjust_old[0] = display_adjust_buff[0];
        display_adjust_old[1] = display_adjust_buff[1];
        break;
    case 1:
        if (!load_busy_ck()) {
            Sys->r_no_6++;
            Sys->cnt_6 = 0;
            Sys->cnt_0 = 20;
            screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_IN);
        }
        break;
    case 2:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            Sys->r_no_6++;
            Sys->r_no_7 = 0;
            Sys->cnt_0 = 0;
        }
        break;
    case 3:
        if (shot_ok_ck_no_snd()) {
            switch (Sys->r_no_7) {
            case 1:
                cs_snd_ok(0);
                Sys->r_no_7 = 0;
                display_adjust_old[0] = display_adjust_buff[0];
                display_adjust_old[1] = display_adjust_buff[1];
                break;
            case 0:
                cs_snd_ok(0);
                Sys->r_no_7 = 1;
                break;
            case 3:
                cs_snd_can(0);
            back:
                Sys->r_no_6 = 4;
                display_adjust_set();
                break;
            case 2:
                cs_snd_ok(0);
                display_adjust_buff[0] = option_init_tbl.adjust_x;
                display_adjust_buff[1] = option_init_tbl.adjust_y;
                display_adjust_old[0] = display_adjust_buff[0];
                display_adjust_old[1] = display_adjust_buff[1];
                display_adjust_set();
                break;
            }
        } else {
            sw = op_swdata();
            if (Sys->r_no_7 == 1) {
                if (shot_ng_ck_no_snd()) {
                    cs_snd_can(0);
                    display_adjust_buff[0] = display_adjust_old[0];
                    display_adjust_buff[1] = display_adjust_old[1];
                    display_adjust_set();
                    Sys->r_no_7 = 0;
                } else if (sw & KEY_LEVER) {
                    if ((sw & KEY_RIGHT) && display_adjust_buff[0] < 16) {
                        display_adjust_buff[0]++;
                    }
                    if ((sw & KEY_LEFT) && display_adjust_buff[0] > -16) {
                        display_adjust_buff[0]--;
                    }
                    if ((sw & KEY_UP) && display_adjust_buff[1] > -16) {
                        display_adjust_buff[1]--;
                    }
                    if ((sw & KEY_DOWN) && display_adjust_buff[1] < 16) {
                        display_adjust_buff[1]++;
                    }
                    display_adjust_set();
                }
            } else if (Sys->cnt_0 == 0) {
                if (shot_ng_ck_no_snd()) {
                    cs_snd_can(0);
                    Sys->r_no_7 = 3;
                    goto back;
                }
                if (sw & (KEY_UP | KEY_DOWN)) {
                    Sys->cnt_0 = 8;
                    cs_snd_cur(0);
                    switch (Sys->r_no_7) {
                    case 0:
                        if (sw & KEY_UP) {
                            Sys->r_no_7 = 3;
                        } else {
                            Sys->r_no_7 = 2;
                        }
                        break;
                    case 2:
                        if (sw & KEY_UP) {
                            Sys->r_no_7 = 0;
                        } else {
                            Sys->r_no_7 = 3;
                        }
                        break;
                    case 3:
                        if (sw & KEY_UP) {
                            Sys->r_no_7 = 2;
                        } else {
                            Sys->r_no_7 = 0;
                        }
                        break;
                    }
                }
            } else {
                Sys->cnt_0--;
            }
        }
        break;
    case 4:
        Sys->r_no_6++;
        Sys->cnt_0 = 21;
        display_adjust_set();
        screen_fade_set(0xFF000000, 20, SCREEN_FADE_OUT);
        break;
    case 5:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            option_menu_return();
        }
        break;
    }
}
