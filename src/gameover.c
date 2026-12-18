/* The game over, and the coming-soon screen a location test ends on. */
#include "adxsub.h"
#include "camera.h"
#include "cs_menu.h"
#include "continue.h"
#include "draw.h"
#include "flps2necfont.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "gameover.h"
#include "key.h"
#include "light.h"
#include "loader.h"
#include "main.h"
#include "op_mode5.h"
#include "q_sound.h"
#include "screen.h"
#include "sel.h"
#include "sound.h"
#include "stddef.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

static void gameover_load(void);
static void gameover_init(void);
static void gameover_move(void);
static void gameover_open(void);
static void gameover_save(void);
static void gameover_exit(void);
static void coming_soon(void);
static void draw_comingsoon(void);
#ifdef TARGET_PS2
static void secret_open_draw(void);
#endif

/* the coming-soon screen's fade-ins, 0 to 1 */
float argb_mv00;
float argb_mv01;

void GameoverMainMove(void)
{
    static void (*gameover_main_jmp[7])(void) = {
        gameover_load, gameover_init, gameover_move, gameover_open, gameover_save, gameover_exit, coming_soon,
    };

    gameover_main_jmp[Sys->r_no_3]();
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

static void gameover_load(void)
{
    if (load_busy_ck()) {
        return;
    }
    Sys->r_no_3 = 2;
    Sys->r_no_4 = 0;
    Sys->no_attend_flag = 1;
    Sys->name_entry_off = 1;
    Texture_Init();
    Work_init_all();
    load_req_kill();
    camera_init(0);
    bg_set(0);
    light_set(0);
    screen_init();
    con_load_model();
    sdContVoiceLoadN();
    gameover_set();
}

static void gameover_init(void)
{
    Sys->r_no_3 = 2;
    Sys->r_no_4 = 0;
    Sys->no_attend_flag = 1;
    Sys->name_entry_off = 1;
}

static void gameover_move(void)
{
    switch (Sys->r_no_4) {
    case 0:
        Sys->r_no_4++;
        Sys->cnt_0 = 30;
        if (Sys->event_flag) {
            over_flag = 1;
        }
        break;
    case 1:
        if (--Sys->cnt_0 > 0) {
            break;
        }
        Sys->r_no_4++;
        Sys->cnt_0 = 120;
        if ((Sys->player_flag || Sys->name_ent_flag) && !Sys->event_flag) {
            if (Sys->name_ent_flag) {
                Sys->r_no_4++;
                Sys->cnt_0 = 120;
            } else {
                Sys->name_entry_off = 0;
            }
        }
        break;
    case 2:
        Sys->r_no_4 = 6;
        Sys->cnt_0 = 300;
        break;
    case 3:
        if (--Sys->cnt_0 > 0) {
            break;
        }
        Sys->r_no_4++;
        Sys->name_entry_off = 0;
        break;
    case 4:
        if (Sys->name_ent_flag) {
            break;
        }
        Sys->cnt_0 = 120;
        Sys->r_no_4++;
        break;
    case 5:
        if (--Sys->cnt_0 > 0) {
            break;
        }
        Sys->r_no_4++;
        Sys->cnt_0 = 300;
        break;
    case 6:
        if (--Sys->cnt_0 > 0) {
            break;
        }
        Sys->r_no_4 = 0;
        Sys->r_no_6 = 0;
        Sys->r_no_7 = 0;
        if (Sys->loca_flag && Sys->win_player > -1) {
            if (Sys->stage == 2 && Sys->stage_clr_flag && (Sys->entry_buff & (1 << Sys->win_player))) {
                Sys->r_no_3 = 6;
                screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
            } else {
                Sys->r_no_3 = 3;
                screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
            }
        } else {
            Sys->r_no_3 = 3;
            screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
        }
        break;
    }
}

#ifdef TARGET_PS2
/* the secret_open bit each of secret_open_msg's messages is for */
static int ck_tbl[27] = {
    3, 5, 6, 7, 15, 16, 17, 18, 19, 23, 20, 4, 21, 22, 9, 10, 8, 11, 12, 13, 25, 14, 24, 0, 1, 2, 26,
};

#ifdef TARGET_OVERSEAS
/* what each secret opens; `...` is shown in a second colour, and `` is the button's mark */
static char *open_msg_sf2_1[4] = { "`theme of RYU`", "`from STREET FIGHTER 2`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_sf2_2[4] = { "`theme of GUILE`", "`from STREET FIGHTER 2`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_sf2_3[4] = { "`theme of ZANGIEF`", "`from STREET FIGHTER 2`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_sf2_4[4] = { "`theme of M.BISON`", "`from STREET FIGHTER 2`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_vam_1[4] = { "`theme of DEMITRI`", "`from NIGHT WARRIORS`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_vam_2[4] = { "`theme of FELICIA`", "`from NIGHT WARRIORS`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_vam_3[4] = { "`theme of ANAKARIS`", "`from NIGHT WARRIORS`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_vam_4[4] = { "`theme of JEDAH`", "`from DARKSTALKERS 3`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_sf3_1[4] = {
    "`theme of ALEX`", "`from STREET FIGHTER 3 3rd STRIKE`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_sf3_2[4] = {
    "`theme of YUN`", "`from STREET FIGHTER 3 3rd STRIKE`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_sf3_3[4] = {
    "`theme of URIEN`", "`from STREET FIGHTER 3 3rd STRIKE`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_sf3_4[4] = {
    "`theme of CHUN-LI`", "`from STREET FIGHTER 3 3rd STRIKE`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_war_1[4] = { "`theme of LEO`", "`from RED EARTH`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_war_2[4] = { "`theme of KENJI`", "`from RED EARTH`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_war_3[4] = { "`theme of HAUZER`", "`from RED EARTH`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_war_4[4] = { "`theme of HYDRON`", "`from RED EARTH`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_sfz_1[4] = {
    "`theme of SAKURA`", "`from STREET FIGHTER ALPHA 2`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_sfz_2[4] = {
    "`theme of GUY`", "`from STREET FIGHTER ALPHA 2`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_sfz_3[4] = {
    "`theme of ROSE`", "`from STREET FIGHTER ALPHA 2`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_sfz_4[4] = {
    "`theme of KARIN`", "`from STREET FIGHTER ALPHA 3`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_ing_1[3] = { "`theme of INGRID`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_bos_1[4] = { "`theme of PYRON`", "`from NIGHT WARRIORS`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_bos_2[4] = {
    "`theme of SHIN AKUMA`", "`from SUPER STREET FIGHTER 2 TURBO`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_all[4] = {
    "Hold the `` button while  ", "selecting Arcade Mode to set", " the BGM to characters' theme songs.", 0,
};
static char *open_msg_ingrid[3] = { " `HERE COMES INGRID!!`", "is now selectable from the sound test menu!", 0 };
static char *open_msg_pyron[9] = {
    "`PYRON` is now selectable", "from the player select screen!", "",
    "The stage `Infinity Chamber` is now", "selectable from the stage select menu!", "",
    "`theme of Infinity Chamber`", "is now selectable from the sound test menu!", 0,
};
static char *open_msg_gouki[9] = {
    "`SHIN AKUMA` is now selectable", "from the player select screen!", "",
    "The stage `Infinity Chamber Remains` is now", "selectable from the stage select menu!", "",
    "`theme of Infinity Chamber Remains`", "is now selectable from the sound test menu!", 0,
};

#else
/* what each secret opens, in Japanese: "added to the sound test", and so on; `...` is shown in a second colour,
   and `` is the button's mark */
#define OPEN_SOUND_TEST "\x83T\x83" "E\x83\x93\x83h\x83" "e\x83X\x83g\x82\xC9" /* "to the sound test" */
#define OPEN_ADDED_TAIL "\x82\xAA\x92\xC7\x89\xC1\x82\xB3\x82\xEA\x82\xDC\x82\xB5\x82\xBD\x81I" /* "has been added!" */
#define OPEN_ADDED "\x81@" OPEN_ADDED_TAIL
#define OPEN_PLAYER "\x83v\x83\x8C\x83" "C\x83\x84\x81[\x83L\x83\x83\x83\x89\x83N\x83^\x81[\x82\xC9" /* "to the players" */
#define OPEN_STAGE "\x83X\x83" "e\x81[\x83W\x83Z\x83\x8C\x83N\x83g\x82\xC9" /* "to the stage select" */
static char *open_msg_sf2_1[8] = { OPEN_SOUND_TEST, "`theme of RYU`", "`from STREET FIGHTER 2`", OPEN_ADDED, 0 };
static char *open_msg_sf2_2[8] = { OPEN_SOUND_TEST, "`theme of GUILE`", "`from STREET FIGHTER 2`", OPEN_ADDED, 0 };
static char *open_msg_sf2_3[8] = { OPEN_SOUND_TEST, "`theme of ZANGIEF`", "`from STREET FIGHTER 2`", OPEN_ADDED, 0 };
static char *open_msg_sf2_4[8] = { OPEN_SOUND_TEST, "`theme of VEGA`", "`from STREET FIGHTER 2`", OPEN_ADDED, 0 };
static char *open_msg_vam_1[8] = { OPEN_SOUND_TEST, "`theme of DEMITRI`", "`from VAMPIRE HUNTER`", OPEN_ADDED, 0 };
static char *open_msg_vam_2[8] = { OPEN_SOUND_TEST, "`theme of FELICIA`", "`from VAMPIRE HUNTER`", OPEN_ADDED, 0 };
static char *open_msg_vam_3[8] = { OPEN_SOUND_TEST, "`theme of ANAKARIS`", "`from VAMPIRE HUNTER`", OPEN_ADDED, 0 };
static char *open_msg_vam_4[8] = { OPEN_SOUND_TEST, "`theme of JEDAH`", "`from VAMPIRE SAVIOR`", OPEN_ADDED, 0 };
static char *open_msg_sf3_1[8] = {
    OPEN_SOUND_TEST, "`theme of ALEX`", "`from STREET FIGHTER 3 3rd STRIKE`", OPEN_ADDED, 0,
};
static char *open_msg_sf3_2[8] = {
    OPEN_SOUND_TEST, "`theme of YUN`", "`from STREET FIGHTER 3 3rd STRIKE`", OPEN_ADDED, 0,
};
static char *open_msg_sf3_3[8] = {
    OPEN_SOUND_TEST, "`theme of URIEN`", "`from STREET FIGHTER 3 3rd STRIKE`", OPEN_ADDED, 0,
};
static char *open_msg_sf3_4[8] = {
    OPEN_SOUND_TEST, "`theme of CHUN-LI`", "`from STREET FIGHTER 3 3rd STRIKE`", OPEN_ADDED, 0,
};
static char *open_msg_war_1[8] = { OPEN_SOUND_TEST, "`theme of LEO`", "`from WAR ZARD`", OPEN_ADDED, 0 };
static char *open_msg_war_2[8] = { OPEN_SOUND_TEST, "`theme of MUKURO`", "`from WAR ZARD`", OPEN_ADDED, 0 };
static char *open_msg_war_3[8] = { OPEN_SOUND_TEST, "`theme of HAUZER`", "`from WAR ZARD`", OPEN_ADDED, 0 };
static char *open_msg_war_4[8] = { OPEN_SOUND_TEST, "`theme of NOOL`", "`from WAR ZARD`", OPEN_ADDED, 0 };
static char *open_msg_sfz_1[8] = {
    OPEN_SOUND_TEST, "`theme of SAKURA`", "`from STREET FIGHTER ZERO 2`", OPEN_ADDED, 0,
};
static char *open_msg_sfz_2[8] = { OPEN_SOUND_TEST, "`theme of GUY`", "`from STREET FIGHTER ZERO 2`", OPEN_ADDED, 0 };
static char *open_msg_sfz_3[8] = { OPEN_SOUND_TEST, "`theme of ROSE`", "`from STREET FIGHTER ZERO 2`", OPEN_ADDED, 0 };
static char *open_msg_sfz_4[8] = { OPEN_SOUND_TEST, "`theme of KARIN`", "`from STREET FIGHTER ZERO 3`", OPEN_ADDED, 0 };
static char *open_msg_ing_1[4] = { OPEN_SOUND_TEST, "`theme of INGRID`", OPEN_ADDED, 0 };
static char *open_msg_bos_1[8] = { OPEN_SOUND_TEST, "`theme of PYRON`", "`from VAMPIRE HUNTER`", OPEN_ADDED, 0 };
static char *open_msg_bos_2[8] = {
    OPEN_SOUND_TEST, "`theme of SHIN GOUKI`", "`from SUPER STREET FIGHTER 2 X`", OPEN_ADDED, 0,
};
/* "Hold the `` button while choosing Arcade Mode and the BGM becomes the characters' themes." */
static char *open_msg_all[4] = {
    "``\x83{\x83^\x83\x93\x82\xF0\x89\x9F\x82\xB5\x82\xC8\x82\xAA\x82\xE7  ",
    "\x83" "A\x81[\x83P\x81[\x83h\x83\x82\x81[\x83h\x82\xF0\x8C\x88\x92\xE8\x82\xB7\x82\xE9\x82\xC6",
    "  \x82" "a\x82" "f\x82l\x82\xAA\x83L\x83\x83\x83\x89\x83N\x83^\x81[\x83" "e\x81[\x83}\x8B\xC8\x82\xC9\x82\xC8\x82\xE8\x82"
    "\xDC\x82\xB7\x81" "B",
    0,
};
static char *open_msg_ingrid[4] = { OPEN_SOUND_TEST, " `HERE COMES INGRID!!`", OPEN_ADDED, 0 };
static char *open_msg_pyron[12] = {
    OPEN_PLAYER, "\x81@`PYRON` " OPEN_ADDED_TAIL, "",
    OPEN_STAGE, "\x81@`Infinity Chamber` " OPEN_ADDED_TAIL, "",
    OPEN_SOUND_TEST, "`theme of Infinity Chamber`", OPEN_ADDED, 0,
};
static char *open_msg_gouki[12] = {
    OPEN_PLAYER, "\x81@`SHIN GOUKI` " OPEN_ADDED_TAIL, "",
    OPEN_STAGE, "\x81@`Infinity Chamber Remains` " OPEN_ADDED_TAIL, "",
    OPEN_SOUND_TEST, "`theme of Infinity Chamber Remains`", OPEN_ADDED, 0,
};
#endif

static char **secret_open_msg[27] = {
    open_msg_sf2_1, open_msg_sf2_2, open_msg_sf2_3, open_msg_sf2_4, open_msg_vam_1, open_msg_vam_2, open_msg_vam_3,
    open_msg_vam_4, open_msg_sf3_1, open_msg_sf3_2, open_msg_sf3_3, open_msg_sf3_4, open_msg_war_1, open_msg_war_2,
    open_msg_war_3, open_msg_war_4, open_msg_sfz_1, open_msg_sfz_2, open_msg_sfz_3, open_msg_sfz_4, open_msg_ing_1,
    open_msg_bos_1, open_msg_bos_2, open_msg_ingrid, open_msg_pyron, open_msg_gouki, open_msg_all,
};

/* Adds what the run opened to the saved unlocks, then shows each newly opened secret until a button. */
static void gameover_open(void)
{
    int i;
    int n;

    switch (Sys->r_no_4) {
    case 0:
        if (!screen_fade_ck()) {
            Sys->r_no_4++;
        }
        break;
    case 1:
        if (!Sys->secret_open) {
            Sys->r_no_3 = 4;
            Sys->r_no_4 = 0;
            break;
        }
        Sys->r_no_4++;
        if (Sys->secret_open & 2) {
            Sys->use_player[0] |= 1 << pl_new_id_tbl[21];
        }
        if (Sys->secret_open & 4) {
            Sys->use_player[0] |= 1 << pl_new_id_tbl[45];
        }
        if (Sys->secret_open & 1) {
            Sys->use_player[0] |= 1 << pl_new_id_tbl[34];
        }
        for (i = n = 0; i < 23; i++) {
            if (Sys->secret_open & (8 << i)) {
                Sys->use_player[1] |= 1 << i;
            }
            if (Sys->use_player[1] & (1 << i)) {
                n++;
            }
        }
        /* every theme open also opens the hold-a-button theme select */
        if (n == 23 && !(UsePlayer[1] & 0x80000000)) {
            Sys->secret_open |= 0x4000000;
            Sys->use_player[1] |= 0x80000000;
        }
        UsePlayer[0] = Sys->use_player[0];
        UsePlayer[1] = Sys->use_player[1];
        screen_init();
        Texture_Init();
        Work_init_all();
        bak_load_model();
        opt_load_model(6);
        break;
    case 2:
        if (!load_busy_ck()) {
            Sys->r_no_4++;
            screen_fade_set(0xFF000000, 30, SCREEN_FADE_IN);
            back_mdl_init(0);
            cs_mdl_init(10);
        }
        break;
    case 3:
        if (!screen_fade_ck()) {
            Sys->r_no_4++;
            Sys->cnt_0 = 0;
        }
        break;
    case 4:
    check:
        Sys->r_no_4++;
        if (!(Sys->secret_open & (1 << ck_tbl[Sys->cnt_0]))) {
            goto next;
        }
        Sys->cnt_1 = 60;
        /* fall through */
    case 5:
        if (Sys->cnt_1 > 0) {
            Sys->cnt_1--;
        } else if ((Psw[0].on | Psw[1].on) & (KEY_LP | KEY_MP | KEY_LK | KEY_MK)) {
            CpSnd_cm_sd_Req(0xBA, 8);
        next:
            if (++Sys->cnt_0 < 27) {
                Sys->r_no_4 = 4;
                goto check;
            }
            Sys->r_no_4++;
            screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
            break;
        }
        GameTransSet(secret_open_draw);
        break;
    case 6:
        if (!screen_fade_ck()) {
            Sys->r_no_3 = 4;
            Sys->r_no_4 = 0;
        }
        break;
    }
}

/* Prints str centred on line y with a shadow, its `...` parts in the second colour. */
static void open_font_disp(int y, char *str)
{
    int len;
    int x;
    char *p;
    char tmp[256];
    char *strchr(const char *s, int c); /* the C library's; string.h leaves it out (NOTES) */

    len = strlen(str);
    if (strchr(str, '`') == NULL) {
        x = (640 - len * 10) / 2;
    } else {
        x = (640 - (len - 2) * 10) / 2;
    }
    while (*str != '\0') {
        if ((p = strchr(str, '`')) != NULL) {
            len = p - str;
            if (len > 0) {
                strncpy(tmp, str, len);
                tmp[len] = '\0';
                flfntLocate(x + 2, y + 2);
                flfntSetPalette(1);
                flfntPrintf(tmp);
                flfntLocate(x, y);
                flfntSetPalette(0);
                flfntPrintf(tmp);
                str += len;
                x += len * 10;
            }
            strcpy(tmp, p + 1);
            p = strchr(tmp, '`');
            if (p == NULL) {
                while (1) {
                }
            }
            len = p - tmp;
            if (len > 0) {
                tmp[len] = '\0';
                flfntLocate(x + 2, y + 2);
                flfntSetPalette(1);
                flfntPrintf(tmp);
                flfntLocate(x, y);
                flfntSetPalette(3);
                flfntPrintf(tmp);
                str += len + 2;
                x += len * 10;
            } else {
                GTrPrint(x + 2, y + 3, 8, "\xF3");
                str += 2;
                x += 20;
            }
        } else {
            flfntLocate(x + 2, y + 2);
            flfntSetPalette(1);
            flfntPrintf(str);
            flfntLocate(x, y);
            flfntSetPalette(0);
            flfntPrintf(str);
            break;
        }
    }
}

/* Shows the message of the secret Sys->cnt_0 counts, centred down the screen. */
static void secret_open_draw(void)
{
    char **tbl;
    int i;
    int n;
    int y;

    flfntSetSize(20, 20);
    tbl = secret_open_msg[Sys->cnt_0];
    for (n = 0; tbl[n] != NULL; n++) {
    }
    y = (9 - n) * 22 / 2 + 144;
    for (i = 0; i < n; i++) {
        open_font_disp(y, tbl[i]);
        y += 22;
    }
}

/* Saves the unlocks to the memory card, if there is one. */
static void gameover_save(void)
{
    switch (Sys->r_no_4) {
    case 0:
        if (AutoSaveCheck()) {
            Sys->r_no_4++;
            AutoSaveInit(2);
        } else {
            Sys->r_no_3++;
        }
        break;
    case 1:
        if (!AutoSave()) {
            Sys->r_no_3 = 5;
        }
        break;
    }
}
#else
static void gameover_open(void)
{
    switch (Sys->r_no_4) {
    case 0:
        if (!screen_fade_ck()) {
            Sys->r_no_4++;
        }
        break;
    case 1:
        Sys->r_no_3 = 5;
        break;
    }
}

static void gameover_save(void)
{
    Sys->r_no_3 = 5;
}
#endif

static void gameover_exit(void)
{
    sdStreamStopN();
    Work_init_all();
    Sys->r_no_2 = 6;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->cnt_0 = 0;
    Sys->cnt_1 = 0;
    Sys->cnt_2 = 0;
    Sys->cnt_3 = 0;
    if (!Sys->demo_loop_cnt) {
        Sys->next_demo_no = 1;
    } else {
        Sys->next_demo_no = 3;
    }
}

static void coming_soon(void)
{
    switch (Sys->r_no_4) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        sdStreamStopN();
        Work_init_all();
        load_texlist2(0, 10, 0);
        Sys->r_no_4++;
        argb_mv00 = 0.0f;
        argb_mv01 = 0.0f;
        screen_fade_set(0xFF000000, 30, SCREEN_FADE_IN);
        break;
    case 1:
        if (screen_fade_ck()) {
            break;
        }
        Sys->r_no_4++;
        CpSnd_stream_play(30);
        break;
    case 2:
        if ((argb_mv00 += 0.02f) > 1.0f) {
            argb_mv00 = 1.0f;
            Sys->r_no_4++;
        }
        break;
    case 3:
        if ((argb_mv01 += 0.02f) > 1.0f) {
            argb_mv01 = 1.0f;
            Sys->r_no_4++;
            Sys->cnt_0 = 180;
        }
        break;
    case 4:
        if (--Sys->cnt_0 > 0) {
            break;
        }
        Sys->r_no_4++;
        screen_fade_set(0xFFFFFFFF, 30, SCREEN_FADE_OUT);
        break;
    case 5:
        if (screen_fade_ck()) {
            break;
        }
        Sys->r_no_3 = 5;
        Sys->r_no_4 = 0;
        break;
    }
    GameTransSet(draw_comingsoon);
}

static void draw_comingsoon(void)
{
    FLStrip strip;

    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    flReloadTexture(1, &mem_tex[10]);
    flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[10]);
    strip.x = 0;
    strip.w = 640;
    strip.y = 0;
    strip.h = 448;
    strip.c = 0xFFFFFFFF;
    strip.t1.v = 0;
    strip.t1.u = 0;
    strip.t2.u = 512;
    strip.t2.v = 512;
    flps0008(&strip);
    flReloadTexture(1, &mem_tex[11]);
    flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[11]);
    strip.x = 0;
    strip.w = 640;
    strip.y = 0;
    strip.h = 448;
    strip.c = (unsigned char)(255.0f * argb_mv00) << 24 | 0xFFFFFF;
    strip.t1.v = 0;
    strip.t1.u = 0;
    strip.t2.u = 512;
    strip.t2.v = 512;
    flps0008(&strip);
    flReloadTexture(1, &mem_tex[12]);
    flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[12]);
    strip.x = 160;
    strip.w = 320;
    strip.y = 196;
    strip.h = 56;
    strip.c = (unsigned char)(255.0f * argb_mv01) << 24 | 0xFFFFFF;
    strip.t1.v = 0;
    strip.t1.u = 0;
    strip.t2.u = 256;
    strip.t2.v = 64;
    flps0008(&strip);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0);
}
