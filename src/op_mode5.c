/* The console's memory card page, and the saves made between modes when the options or rankings change. */
#include "adxsub.h"
#include "cs_menu.h"
#include "key.h"
#include "loader.h"
#include "main.h"
#include "op_mode.h"
#include "op_mode5.h"
#include "q_sound.h"
#include "savesub.h"
#include "screen.h"
#include "sel.h"
#include "string.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

OPTION_WORK keep_option;
RANK_WORK keep_ranking[3][11];

/* The options and rankings as last saved or loaded.
   Inlined in memorycard_option_move. */
#pragma auto_inline on
void AutoSaveKeep(void)
{
    memcpy(&keep_option, &CS_Option_Work, sizeof(OPTION_WORK));
    memcpy(keep_ranking, RankingWork, sizeof(keep_ranking));
}
#pragma auto_inline reset

/* Whether autosave is on and the options or rankings have changed since. */
int AutoSaveCheck(void)
{
    if (CS_Option_Work.auto_save_flag == 0) {
        return 0;
    }
    if (memcmp(&keep_option, &CS_Option_Work, sizeof(OPTION_WORK))) {
        return 1;
    }
    if (memcmp(keep_ranking, RankingWork, sizeof(keep_ranking))) {
        return 1;
    }
    return 0;
}

void AutoSaveInit(int mode)
{
    Sys->r_no_6 = mode;
}

/* Fades out, saves and fades back: 1 while it runs. */
int AutoSave(void)
{
    switch (Sys->r_no_6) {
    case 0:
        Sys->r_no_6++;
        screen_fade_set(0xFF000000, 21, SCREEN_FADE_OUT);
        break;
    case 1:
        if (!screen_fade_ck()) {
            Sys->r_no_6++;
        }
        break;
    case 2:
        Sys->r_no_6++;
        Sys->vm_busy_flag = 1;
        screen_init();
        Texture_Init();
        Work_init_all();
        bak_load_model();
        opt_load_model(6);
        break;
    case 3:
        if (!load_busy_ck()) {
            Sys->r_no_6++;
            back_mdl_init(0);
            cs_mdl_init(10);
            screen_fade_set(0xFF000000, 21, SCREEN_FADE_IN);
            SaveInit(0, 3);
        }
        break;
    case 4:
        if (!screen_fade_ck()) {
            Sys->r_no_6++;
        }
        break;
    case 5:
        if (SaveMove() != 1) {
            Sys->r_no_6++;
            screen_fade_set(0xFF000000, 21, SCREEN_FADE_OUT);
        }
        break;
    case 6:
        if (!screen_fade_ck()) {
            Sys->vm_busy_flag = 0;
            return 0;
        }
        break;
    }
    return 1;
}

/* Sys->r_no_7 is the cursor: 0 save, 1 load, 2 autosave on or off, 3 back to the menu. */
void memorycard_option_move(void)
{
    unsigned short sw;
    unsigned short mode;

    switch (Sys->r_no_6) {
    case 0:
        Sys->r_no_6++;
        Sys->r_no_7 = 0;
        Sys->vm_busy_flag = 1;
        load_req_kill();
        Texture_Init();
        Work_init_all();
        bak_load_model();
        opt_load_model(6);
        break;
    case 1:
        if (!load_busy_ck()) {
            Sys->r_no_6++;
            Work_init_all();
            back_mdl_init(0);
            cs_mdl_init(6);
            screen_fade_set(0xFF000000, 21, SCREEN_FADE_IN);
        }
        break;
    case 2:
        if (!screen_fade_ck()) {
            Sys->r_no_6++;
        }
        break;
    case 3:
        if (shot_ok_ck_no_snd()) {
            switch (Sys->r_no_7) {
            case 0:
            case 1:
                Sys->r_no_6 = 4;
                Sys->cnt_1 = 0;
                CpSnd_cm_sd_Req(169, 8);
                break;
            case 3:
                Sys->r_no_6 = 11;
                CpSnd_cm_sd_Req(187, 8);
                break;
            }
        } else if (shot_ng_ck_no_snd()) {
            Sys->r_no_6 = 11;
            Sys->r_no_7 = 3;
            CpSnd_cm_sd_Req(187, 8);
        } else {
            sw = op_swdata();
            if (sw & (KEY_UP | KEY_DOWN)) {
                if (sw & KEY_UP) {
                    Sys->r_no_7--;
                }
                if (sw & KEY_DOWN) {
                    Sys->r_no_7++;
                }
                Sys->r_no_7 = (Sys->r_no_7 + 4) % 4;
                CpSnd_cm_sd_Req(168, 8);
            } else if (sw & (KEY_LEFT | KEY_RIGHT)) {
                if (Sys->r_no_7 == 2) {
                    CS_Option_Work.auto_save_flag ^= 1;
                    if (CS_Option_Work.auto_save_flag) {
                        Sys->r_no_6 = 4;
                        Sys->cnt_1 = 0;
                    }
                    CpSnd_cm_sd_Req(169, 8);
                }
            }
        }
        break;
    case 4:
        if (--Sys->cnt_1 < 0) {
            Sys->r_no_6++;
            screen_fade_set(0xFF000000, 21, SCREEN_FADE_OUT);
        }
        break;
    case 5:
        if (!screen_fade_ck()) {
            Sys->r_no_6++;
        }
        break;
    case 6:
        Sys->r_no_6++;
        Work_init_all();
        back_mdl_init(0);
        cs_mdl_init(7);
        screen_fade_set(0xFF000000, 21, SCREEN_FADE_IN);
        switch (Sys->r_no_7) {
        case 1:
        default:
            mode = 0;
            break;
        case 0:
            mode = 1;
            break;
        case 2:
            mode = 4;
            break;
        }
        SaveInit(0, mode);
        break;
    case 7:
        if (!screen_fade_ck()) {
            Sys->r_no_6++;
        }
        break;
    case 8:
        if (SaveMove() != 1) {
            if (Sys->r_no_7 == 2 && CS_Option_Work.auto_save_flag) {
                AutoSaveKeep();
            }
            Sys->r_no_6++;
            screen_fade_set(0xFF000000, 21, SCREEN_FADE_OUT);
        }
        break;
    case 9:
        if (!screen_fade_ck()) {
            Sys->r_no_6++;
        }
        break;
    case 10:
        Work_init_all();
        back_mdl_init(0);
        cs_mdl_init(6);
        Sys->r_no_6 = 1;
        break;
    case 11:
        Sys->r_no_6++;
        screen_fade_set(0xFF000000, 21, SCREEN_FADE_OUT);
        break;
    case 12:
        if (!screen_fade_ck()) {
            Sys->r_no_6++;
        }
        break;
    case 13:
        Sys->vm_busy_flag = 0;
        option_menu_return();
        break;
    }
}
