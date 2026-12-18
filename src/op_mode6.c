/* The console's records page: the ranking history, and clearing the rankings. */
#include "adxsub.h"
#include "cs_menu.h"
#include "flps2necfont.h"
#include "key.h"
#include "loader.h"
#include "main.h"
#include "op_mode.h"
#include "op_mode6.h"
#include "ranking.h"
#include "screen.h"
#include "sel.h"
#include "system.h"
#include "work.h"

#ifdef TARGET_JP
/* "Clear the ranking data?", "Yes", "No", "/", "The ranking data is cleared." */
static char *rnk_clr_mes[5] = {
    "\x83\x89\x83\x93\x83L\x83\x93\x83O\x83" "f\x81[\x83^\x82\xF0\x83N\x83\x8A\x83" "A\x82\xB5\x82\xDC\x82\xB7\x82\xA9\x81H",
    " \x82\xCD\x82\xA2",
    "\x82\xA2\x82\xA2\x82\xA6",
    "\x81^",
    "\x83\x89\x83\x93\x83L\x83\x93\x83O\x83" "f\x81[\x83^\x82\xF0\x83N\x83\x8A\x83" "A\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81" "B",
};
#else
static char *rnk_clr_mes[5] = {
    "       Clear Ranking data?",
    "  YES",
    " NO",
    " / ",
    "      Ranking data cleared.",
};
#endif

/* the history pages' backdrop and models, from the first page */
static inline void his_rank_init(void)
{
    Work_init_all();
    back_mdl_init(0);
    cs_mdl_init(9);
    Sys->cnt_4 = 0;
}

/* the message once the rankings are cleared */
static inline void rnk_cleared_disp(void)
{
    flfntSetSize(24, 24);
    flfntSetPalette(0);
    flfntLocate(126, 324);
    flfntPrintf("%s", rnk_clr_mes[4]);
}

static void his_rank_move(void);
static void rnk_clear_disp(void);

/* Sys->r_no_7 is the cursor: 2 the history, 3 back to the menu, else clear the rankings. */
void history_option_move(void)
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
        opt_load_model(8);
        cs_mdl_init(8);
        Sys->cnt_1 = 0;
        Sys->cnt_2 = 0;
        break;
    case 1:
        if (load_busy_ck()) {
            break;
        }
        Sys->r_no_6++;
        /* fall through */
    case 2:
        Sys->r_no_6++;
        Sys->cnt_0 = 20;
        Sys->cnt_6 = 0;
        Sys->cnt_1 %= 3;
        Sys->cnt_2 &= 1;
        screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_IN);
        break;
    case 3:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            Sys->r_no_6++;
        }
        break;
    case 4:
        if (shot_ok_ck_no_snd()) {
            switch (Sys->r_no_7) {
            case 3:
                cs_snd_can(0);
            back:
                Sys->r_no_6 = 11;
                break;
            case 2:
                cs_snd_ok(0);
                Sys->cnt_3 = 1;
                Sys->cnt_0 = 0;
                Sys->r_no_6 = 8;
                break;
            default:
                cs_snd_ok(0);
                Sys->cnt_0 = 20;
                screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_OUT);
                Sys->r_no_6 = 5;
                break;
            }
            return;
        }
        if (Sys->cnt_0 == 0) {
            if (shot_ng_ck_no_snd()) {
                cs_snd_can(0);
                Sys->r_no_7 = 3;
                goto back;
            }
            sw = op_swdata();
            if (sw & (KEY_UP | KEY_DOWN)) {
                Sys->cnt_0 = 8;
                cs_snd_cur(0);
                if (sw & KEY_UP) {
                    Sys->r_no_7--;
                }
                if (sw & KEY_DOWN) {
                    Sys->r_no_7++;
                }
                Sys->r_no_7 = (Sys->r_no_7 + 4) % 4;
            }
        } else {
            Sys->cnt_0--;
        }
        break;
    case 5:
        Sys->cnt_0--;
        if (Sys->cnt_0 < 0) {
            Sys->r_no_6++;
            Sys->cnt_0 = 20;
            screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_IN);
            his_rank_init();
            Sys->cnt_6 = 1;
        }
        break;
    case 6:
        Sys->r_no_6++;
        Sys->cnt_6 = 0;
        /* fall through */
    case 7:
        Sys->cnt_0--;
        if (Sys->cnt_0 > 0) {
            break;
        }
        Sys->r_no_6++;
        /* fall through */
    case 8:
        switch (Sys->r_no_7) {
        case 0:
        case 1:
            his_rank_move();
            if (shot_ng_ck()) {
                cs_snd_can(0);
                Sys->r_no_6 = 10;
                Sys->cnt_0 = 20;
                screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_OUT);
            }
            break;
        case 2:
            if (shot_ng_ck()) {
                Sys->r_no_6 = 4;
                break;
            }
            if (shot_ok_ck_no_snd()) {
                if (Sys->cnt_3) {
                    Sys->r_no_6 = 4;
                    cs_snd_can(0);
                    break;
                }
                Rank_work_init();
                op_his_clear = 1;
                Sys->r_no_6 = 9;
                cs_snd_ok(0);
            } else {
                sw = op_swdata();
                if (sw & (KEY_LEFT | KEY_RIGHT)) {
                    cs_snd_cur2(0);
                    if (sw & KEY_LEFT) {
                        Sys->cnt_3--;
                    }
                    if (sw & KEY_RIGHT) {
                        Sys->cnt_3++;
                    }
                    Sys->cnt_3 &= 1;
                }
            }
            rnk_clear_disp();
            break;
        }
        break;
    case 9:
        if (shot_ok_ck() || shot_ng_ck()) {
            Sys->r_no_6 = 4;
            break;
        }
        rnk_cleared_disp();
        break;
    case 10:
        Sys->cnt_0--;
        if (Sys->cnt_0 < 0) {
            Sys->cnt_6 = 1;
            Sys->r_no_6 = 2;
            Work_init_all();
            back_mdl_init(0);
            cs_mdl_init(8);
        }
        break;
    case 11:
        Sys->r_no_6++;
        Sys->cnt_0 = 21;
        screen_fade_set(0xFF000000, 20, SCREEN_FADE_OUT);
        break;
    case 12:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            option_menu_return();
        }
        break;
    }
}

/* Sys->cnt_4 is the history page shown, Sys->cnt_0 the lever's repeat wait. */
static void his_rank_move(void)
{
    unsigned short sw;
    unsigned short keep;

    if (Sys->cnt_0 == 0) {
        sw = op_swdata();
        if (sw & (KEY_UP | KEY_DOWN)) {
            Sys->cnt_0 = 8;
            keep = Sys->cnt_4;
            if (sw & KEY_UP) {
                if (Sys->cnt_4 > 0) {
                    Sys->cnt_4--;
                }
            } else if (sw & KEY_DOWN) {
                if (Sys->cnt_4 < 5) {
                    Sys->cnt_4++;
                }
            }
            if (keep != Sys->cnt_4) {
                cs_snd_cur(0);
            }
        }
    } else {
        Sys->cnt_0--;
    }
}

/* the question, with Sys->cnt_3's answer lit: 0 yes, 1 no */
static void rnk_clear_disp(void)
{
    flfntSetSize(24, 24);
    flfntSetPalette(0);
    flfntLocate(114, 308);
    flfntPrintf("%s", rnk_clr_mes[0]);
    if (Sys->cnt_3) {
        flfntSetPalette(0);
    } else {
        flfntSetPalette(3);
    }
    flfntLocate(236, 340);
    flfntPrintf("%s", rnk_clr_mes[1]);
    if (Sys->cnt_3) {
        flfntSetPalette(3);
    } else {
        flfntSetPalette(0);
    }
    flfntLocate(332, 340);
    flfntPrintf("%s", rnk_clr_mes[2]);
    flfntSetPalette(0);
    flfntLocate(300, 340);
    flfntPrintf("%s", rnk_clr_mes[3]);
}
