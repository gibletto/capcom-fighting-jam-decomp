/* The console's sound page: stereo or mono, the music and effect volumes, and a music test with each tune's name. */
#include "adxsub.h"
#include "cs_menu.h"
#include "key.h"
#include "loader.h"
#include "main.h"
#include "op_mode.h"
#include "op_mode3.h"
#include "q_sound.h"
#include "screen.h"
#include "sel.h"
#include "sound.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

char display_adjust_buff[2];
char display_adjust_old[2];
char op_sound_buff[3];
char op_sound_f;
char op_call_f;

#ifdef TARGET_JP
static char *prs_start_msg = "PRESS \360 BUTTON"; /* \360: the font's circle (OK here) */
#else
static char *prs_start_msg = "PRESS \361 BUTTON"; /* \361: the font's cross (the overseas discs' OK) */
#endif

/* each tune's name and where it is from */
static char *snd_mes00_tbl[2] = { "Opening Demo", " " };
static char *snd_mes01_tbl[2] = { "Mode Select", " " };
static char *snd_mes02_tbl[2] = { "Training Zone", " " };
static char *snd_mes04_tbl[2] = { "Player Select", " " };
static char *snd_mes05_tbl[2] = { "VS Screen", " " };
static char *snd_mes06_tbl[2] = { "theme of Myanmar", " " };
static char *snd_mes07_tbl[2] = { "theme of Japan", " " };
static char *snd_mes08_tbl[2] = { "theme of New York", " " };
static char *snd_mes09_tbl[2] = { "theme of Underworld", " " };
static char *snd_mes10_tbl[2] = { "theme of Ruins", " " };
static char *snd_mes11_tbl[2] = { "theme of Jungle", " " };
static char *snd_mes12_tbl[2] = { "theme of Hong Kong", " " };
static char *snd_mes13_tbl[2] = { "theme of Infinity Chamber", " " };
static char *snd_mes14_tbl[2] = { "HERE COMES A NEW CHALLENGER!!", " " };
static char *snd_mes15_tbl[2] = { "HERE COMES INGRID!!", " " };
static char *snd_mes16_tbl[2] = { "theme of INGRID", " " };
static char *snd_mes17_tbl[2] = { "theme of Infinity Chamber Remains", " " };
static char *snd_mes18_tbl[2] = { "Victory Message", " " };
static char *snd_mes19_tbl[2] = { "Ending", " " };
static char *snd_mes20_tbl[2] = { "Staff Roll", " " };
static char *snd_mes21_tbl[2] = { "Continue", " " };
static char *snd_mes22_tbl[2] = { "Name entry", " " };
static char *snd_mes23_tbl[2] = { "Game over 1", " " };
static char *snd_mes24_tbl[2] = { "Game over 2", " " };
static char *snd_mes25_tbl[2] = { "Ranking", " " };
static char *snd_mes26_tbl[2] = { "theme of RYU", "from STREET FIGHTER 2" };
static char *snd_mes27_tbl[2] = { "theme of GUILE", "from STREET FIGHTER 2" };
static char *snd_mes28_tbl[2] = { "theme of ZANGIEF", "from STREET FIGHTER 2" };
#ifdef TARGET_JP
static char *snd_mes29_tbl[2] = { "theme of VEGA", "from STREET FIGHTER 2" };
static char *snd_mes30_tbl[2] = { "theme of DEMITRI", "from VAMPIRE HUNTER" };
static char *snd_mes31_tbl[2] = { "theme of FELICIA", "from VAMPIRE HUNTER" };
static char *snd_mes32_tbl[2] = { "theme of ANAKARIS", "from VAMPIRE HUNTER" };
static char *snd_mes33_tbl[2] = { "theme of JEDAH", "from VAMPIRE SAVIOR" };
static char *snd_mes34_tbl[2] = { "theme of ALEX", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes35_tbl[2] = { "theme of YUN", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes36_tbl[2] = { "theme of URIEN", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes37_tbl[2] = { "theme of CHUN-LI", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes38_tbl[2] = { "theme of LEO", "from WAR ZARD" };
static char *snd_mes39_tbl[2] = { "theme of MUKURO", "from WAR ZARD" };
static char *snd_mes40_tbl[2] = { "theme of HAUZER", "from WAR ZARD" };
static char *snd_mes41_tbl[2] = { "theme of NOOL", "from WAR ZARD" };
static char *snd_mes42_tbl[2] = { "theme of SAKURA", "from STREET FIGHTER ZERO 2" };
static char *snd_mes43_tbl[2] = { "theme of GUY", "from STREET FIGHTER ZERO 2" };
static char *snd_mes44_tbl[2] = { "theme of ROSE", "from STREET FIGHTER ZERO 2" };
static char *snd_mes45_tbl[2] = { "theme of KARIN", "from STREET FIGHTER ZERO 3" };
static char *snd_mes46_tbl[2] = { "theme of PYRON", "from VAMPIRE HUNTER" };
static char *snd_mes47_tbl[2] = { "theme of SHIN GOUKI", "from SUPER STREET FIGHTER 2 X" };
#else
static char *snd_mes29_tbl[2] = { "theme of M.BISON", "from STREET FIGHTER 2" };
static char *snd_mes30_tbl[2] = { "theme of DEMITRI", "from NIGHT WARRIORS" };
static char *snd_mes31_tbl[2] = { "theme of FELICIA", "from NIGHT WARRIORS" };
static char *snd_mes32_tbl[2] = { "theme of ANAKARIS", "from NIGHT WARRIORS" };
static char *snd_mes33_tbl[2] = { "theme of JEDAH", "from DARKSTALKERS 3" };
static char *snd_mes34_tbl[2] = { "theme of ALEX", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes35_tbl[2] = { "theme of YUN", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes36_tbl[2] = { "theme of URIEN", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes37_tbl[2] = { "theme of CHUN-LI", "from STREET FIGHTER 3 3rd STRIKE" };
static char *snd_mes38_tbl[2] = { "theme of LEO", "from RED EARTH" };
static char *snd_mes39_tbl[2] = { "theme of KENJI", "from RED EARTH" };
static char *snd_mes40_tbl[2] = { "theme of HAUZER", "from RED EARTH" };
static char *snd_mes41_tbl[2] = { "theme of HYDRON", "from RED EARTH" };
static char *snd_mes42_tbl[2] = { "theme of SAKURA", "from STREET FIGHTER ALPHA 2" };
static char *snd_mes43_tbl[2] = { "theme of GUY", "from STREET FIGHTER ALPHA 2" };
static char *snd_mes44_tbl[2] = { "theme of ROSE", "from STREET FIGHTER ALPHA 2" };
static char *snd_mes45_tbl[2] = { "theme of KARIN", "from STREET FIGHTER ALPHA 3" };
static char *snd_mes46_tbl[2] = { "theme of PYRON", "from NIGHT WARRIORS" };
static char *snd_mes47_tbl[2] = { "theme of SHIN AKUMA", "from SUPER STREET FIGHTER 2 TURBO" };
#endif
static char *snd_mes48_tbl[2] = { "???????", " " };

static char **snd_mes_tbl[47] = {
    snd_mes00_tbl, snd_mes01_tbl, snd_mes02_tbl, snd_mes04_tbl, snd_mes05_tbl, snd_mes06_tbl,
    snd_mes07_tbl, snd_mes08_tbl, snd_mes09_tbl, snd_mes10_tbl, snd_mes11_tbl, snd_mes12_tbl,
    snd_mes13_tbl, snd_mes14_tbl, snd_mes15_tbl, snd_mes16_tbl, snd_mes17_tbl, snd_mes18_tbl,
    snd_mes19_tbl, snd_mes20_tbl, snd_mes21_tbl, snd_mes22_tbl, snd_mes23_tbl, snd_mes24_tbl,
    snd_mes25_tbl, snd_mes26_tbl, snd_mes27_tbl, snd_mes28_tbl, snd_mes29_tbl, snd_mes30_tbl,
    snd_mes31_tbl, snd_mes32_tbl, snd_mes33_tbl, snd_mes34_tbl, snd_mes35_tbl, snd_mes36_tbl,
    snd_mes37_tbl, snd_mes38_tbl, snd_mes39_tbl, snd_mes40_tbl, snd_mes41_tbl, snd_mes42_tbl,
    snd_mes43_tbl, snd_mes44_tbl, snd_mes45_tbl, snd_mes46_tbl, snd_mes47_tbl,
};

/* the music test's tunes, in the list's order */
static unsigned char op_sound_no[47] = {
    1, 26, 17, 2, 3, 15, 9, 14, 10, 11, 12, 13, 16, 20, 21, 25, 18, 8, 23, 24, 4, 5, 6, 19,
    7, 31, 33, 34, 35, 43, 44, 45, 46, 47, 51, 48, 32, 49, 50, 37, 38, 36, 39, 40, 41, 42, 52,
};

unsigned char volume_lv_tbl[2][5] = { { 0, 1, 2, 3, 4 }, { 0, 1, 3, 5, 7 } };
static unsigned char se_lvtbl[5] = { 0, 32, 64, 96, 127 };

/* the fighter of each guest tune of the list (from its 25th), in the order of UsePlayer's bits */
static char id_conv_tbl[22] = { 0, 2, 3, 4, 12, 13, 14, 15, 16, 20, 17, 1, 18, 19, 6, 7, 5, 8, 9, 10, 11, 21 };

static void bgm_list_disp(void);

/* Sys->r_no_7 is the cursor: 0 stereo or mono, 1 music volume, 2 effect volume, 3 music test, 4 defaults, 5 back. */
void sound_option_move(void)
{
    unsigned short sw;
    int val;

    switch (Sys->r_no_6) {
    case 0:
        Sys->r_no_6++;
        Sys->cnt_1 = 0;
        load_req_kill();
        Texture_Init();
        Work_init_all();
        bak_load_model();
        back_mdl_init(0);
        opt_load_model(4);
        cs_mdl_init(4);
        break;
    case 1:
        if (load_busy_ck()) {
            return;
        }
        Sys->r_no_6++;
        Sys->cnt_0 = 20;
        Sys->cnt_6 = 0;
        op_sound_buff[0] = CS_Option_Work.sound_type ^ 1;
        op_sound_buff[1] = CS_Option_Work.bgm_level;
        op_sound_buff[2] = CS_Option_Work.se_level;
        screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_IN);
        break;
    case 2:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            Sys->r_no_6++;
        }
        break;
    case 3:
        if (shot_ok_ck_no_snd()) {
            if (Sys->r_no_7 == 5) {
                cs_snd_can(0);
                Sys->r_no_6 = 7;
                break;
            }
            switch (Sys->r_no_7) {
            case 3:
                if (CS_Option_Work.bgm_on) {
                    cs_snd_ok(0);
                    Sys->r_no_6 = 4;
                    Sys->cnt_0 = 30;
                    sdStreamFadeOutN(30);
                } else {
                    cs_snd_can(0);
                }
                break;
            case 4:
                cs_snd_ok(0);
                op_sound_buff[2] = 4;
                op_sound_buff[1] = 4;
                break;
            }
        }
        if (Sys->cnt_0 == 0) {
            if (shot_ng_ck_no_snd()) {
                Sys->cnt_0 = 8;
                if (Sys->r_no_7 != 5) {
                    cs_snd_can(0);
                    Sys->r_no_7 = 5;
                    Sys->r_no_6 = 7;
                    break;
                }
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
                Sys->r_no_7 = (Sys->r_no_7 + 6) % 6;
            } else if (sw & (KEY_LEFT | KEY_RIGHT)) {
                switch (Sys->r_no_7) {
                case 0:
                    cs_snd_cur(0);
                    if (sw & KEY_LEFT) {
                        op_sound_buff[0]--;
                    }
                    if (sw & KEY_RIGHT) {
                        op_sound_buff[0]++;
                    }
                    op_sound_buff[0] &= 1;
                    break;
                case 1:
                    val = op_sound_buff[1];
                    if ((sw & KEY_LEFT) && --val < 0) {
                        val = 0;
                    }
                    if ((sw & KEY_RIGHT) && ++val > 4) {
                        val = 4;
                    }
                    if (op_sound_buff[1] != val) {
                        op_sound_buff[1] = val;
                        cs_snd_cur(0);
                    }
                    break;
                case 2:
                    val = op_sound_buff[2];
                    if ((sw & KEY_LEFT) && --val < 0) {
                        val = 0;
                    }
                    if ((sw & KEY_RIGHT) && ++val > 4) {
                        val = 4;
                    }
                    if (op_sound_buff[2] != val) {
                        op_sound_buff[2] = val;
                        cs_snd_cur(0);
                    }
                    break;
                }
            }
        } else {
            Sys->cnt_0--;
        }
        if (CS_Option_Work.sound_type != (op_sound_buff[0] ^ 1)) {
            CS_Option_Work.sound_type = op_sound_buff[0] ^ 1;
            CS_SoundDefault();
        }
        if (CS_Option_Work.bgm_level != op_sound_buff[1]) {
            CS_Option_Work.bgm_level = op_sound_buff[1];
            Sys->bgm_volume = volume_lv_tbl[0][op_sound_buff[1]];
            str_master_vol(1);
        }
        if (CS_Option_Work.se_level != op_sound_buff[2]) {
            CS_Option_Work.se_level = op_sound_buff[2];
            Sys->se_volume = volume_lv_tbl[1][op_sound_buff[2]];
            sdVolumeSet(se_lvtbl[op_sound_buff[2]]);
        }
        break;
    case 4:
        Sys->cnt_0--;
        if (Sys->cnt_0 > 0) {
            break;
        }
        Sys->r_no_6 = 5;
        op_sound_f = 0;
        sdStreamStopN();
        Sys->cnt_0 = 5;
        /* fall through */
    case 5:
        if (Sys->cnt_0 > 0) {
            Sys->cnt_0--;
            break;
        }
        if (shot_ng_ck_no_snd()) {
            cs_snd_can(0);
            Sys->r_no_6 = 6;
            Sys->cnt_0 = 30;
            CpSnd_stream_play(26);
            sdStreamFadeInN(30);
            break;
        }
        if (shot_ok_ck_no_snd()) {
            op_sound_f = 1;
            if (op_call_f == 0) {
                sdStreamStartN(op_sound_no[Sys->cnt_1]);
            }
            break;
        }
        sw = op_swdata();
        if (sw & (KEY_LEFT | KEY_RIGHT)) {
            if (sw & KEY_LEFT) {
                Sys->cnt_1--;
                Sys->cnt_1 = (Sys->cnt_1 + 47) % 47;
                cs_snd_cur(0);
            }
            if (sw & KEY_RIGHT) {
                Sys->cnt_1++;
                Sys->cnt_1 = (Sys->cnt_1 + 47) % 47;
                cs_snd_cur(0);
            }
        }
        break;
    case 6:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            Sys->r_no_6 = 3;
        }
        break;
    case 7:
        Sys->r_no_6++;
        Sys->cnt_0 = 21;
        screen_fade_set(0xFF000000, 20, SCREEN_FADE_OUT);
        break;
    case 8:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            option_menu_return();
        }
        break;
    }
    bgm_list_disp();
}

/* The music test's line: the tune's number and name, or ??????? for a guest tune whose fighter is still locked. */
static void bgm_list_disp(void)
{
    char buff[80];
    char **mes_adrs;

    if (Sys->r_no_6 != 5) {
        GTrPrint(340, 210, 8, prs_start_msg);
    } else {
        GTrPrint(420, 210, 8, "%2d", Sys->cnt_1 + 1);
    }
    mes_adrs = snd_mes_tbl[Sys->cnt_1];
    op_call_f = 0;
    if (!(UsePlayer[0] & (1 << pl_new_id_tbl[34])) && Sys->cnt_1 == 14) {
        op_call_f = 1;
    }
    if (!(UsePlayer[1] & (1 << pl_new_id_tbl[34])) && Sys->cnt_1 == 15) {
        op_call_f = 1;
    }
    if (!(UsePlayer[0] & (1 << pl_new_id_tbl[21])) && Sys->cnt_1 == 12) {
        op_call_f = 1;
    }
    if (!(UsePlayer[0] & (1 << pl_new_id_tbl[45])) && Sys->cnt_1 == 16) {
        op_call_f = 1;
    }
    if (Sys->cnt_1 >= 25 && Sys->cnt_1 < 47) {
        if (!(UsePlayer[1] & (1 << id_conv_tbl[Sys->cnt_1 - 25]))) {
            op_call_f = 1;
        }
    }
    if (op_call_f) {
        mes_adrs = snd_mes48_tbl;
    }
    strcpy(buff, mes_adrs[0]);
    GTrPrint(64, 256, 8, "%s", buff);
    strcpy(buff, mes_adrs[1]);
    GTrPrint(64, 284, 8, "%s", buff);
}
