/* The console's button configuration page: each side's buttons for its actions, and its vibration. */
#include "adxsub.h"
#include "cardinit.h"
#include "cs_menu.h"
#include "key.h"
#include "loader.h"
#include "main.h"
#include "op_mode.h"
#include "op_mode2.h"
#include "screen.h"
#include "sel.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

unsigned short button_config_buff[2][11];

static void button_conf_input_check(char id, short *index);
static void restore_button_config(void);

/* A side's pad plugged in or out moves its cursor: to the first action, or to the exit. 1 while it is out. */
static inline int button_conf_pad_check(char id, short *index)
{
    short *connect;

    if (id) {
        connect = &Sys->cnt_4;
    } else {
        connect = &Sys->cnt_3;
    }
    if (*connect != CS_PadInfo[id].connect) {
        *connect = CS_PadInfo[id].connect;
        if (CS_PadInfo[id].connect) {
            *index = 0;
        } else {
            *index = 10;
            return 1;
        }
    } else if (CS_PadInfo[id].connect == 0) {
        return 1;
    }
    return 0;
}

/* Sys->cnt_0 and cnt_1 are each side's cursor: actions 0 to 7, 8 the vibration, 9 the defaults, 10 the exit. */
void button_config_move(void)
{
    switch (Sys->r_no_6) {
    case 0:
        Sys->r_no_6++;
        button_config_buff[0][0] = CS_Option_Work.key_conf[0].shot1;
        button_config_buff[0][1] = CS_Option_Work.key_conf[0].shot2;
        button_config_buff[0][2] = CS_Option_Work.key_conf[0].shot3;
        button_config_buff[0][3] = CS_Option_Work.key_conf[0].shot4;
        button_config_buff[0][4] = CS_Option_Work.key_conf[0].shot5;
        button_config_buff[0][5] = CS_Option_Work.key_conf[0].shot6;
        button_config_buff[0][8] = CS_Option_Work.purupuru & 1;
        button_config_buff[0][6] = CS_Option_Work.key_conf[0].shot7;
        button_config_buff[0][7] = CS_Option_Work.key_conf[0].shot8;

        button_config_buff[1][0] = CS_Option_Work.key_conf[1].shot1;
        button_config_buff[1][1] = CS_Option_Work.key_conf[1].shot2;
        button_config_buff[1][2] = CS_Option_Work.key_conf[1].shot3;
        button_config_buff[1][3] = CS_Option_Work.key_conf[1].shot4;
        button_config_buff[1][4] = CS_Option_Work.key_conf[1].shot5;
        button_config_buff[1][5] = CS_Option_Work.key_conf[1].shot6;
        button_config_buff[1][8] = CS_Option_Work.purupuru >> 1;
        button_config_buff[1][6] = CS_Option_Work.key_conf[1].shot7;
        button_config_buff[1][7] = CS_Option_Work.key_conf[1].shot8;
        load_req_kill();
        Texture_Init();
        Work_init_all();
        bak_load_model();
        back_mdl_init(0);
        opt_load_model(3);
        cs_mdl_init(3);
        break;
    case 1:
        if (!load_busy_ck()) {
            Sys->r_no_6++;
            Sys->cnt_2 = 20;
            Sys->cnt_6 = 0;
            Sys->r_no_7 = 0;
            Sys->cnt_0 = Sys->cnt_1 = 0;
            Sys->cnt_3 = Sys->cnt_4 = 1;
            Sys->cnt_5 = 0;
            button_conf_pad_check(0, &Sys->cnt_0);
            button_conf_pad_check(1, &Sys->cnt_1);
            screen_fade_set(0xFF000000, Sys->cnt_2, SCREEN_FADE_IN);
        }
        break;
    case 2:
        Sys->cnt_2--;
        if (Sys->cnt_2 <= 0) {
            Sys->r_no_6++;
        }
        break;
    case 3:
        button_conf_input_check(0, &Sys->cnt_0);
        button_conf_input_check(1, &Sys->cnt_1);
        break;
    case 4:
        Sys->r_no_6++;
        Sys->cnt_2 = 21;
        restore_button_config();
        screen_fade_set(0xFF000000, 20, SCREEN_FADE_OUT);
        break;
    case 5:
        Sys->cnt_2--;
        if (Sys->cnt_2 <= 0) {
            option_menu_return();
        }
        break;
    }
}

/* A side's buttons: OK on the defaults or the exit, cancel for the exit, the lever to move and to change.
   Sys->cnt_5 has each side's lit arrows, four bits a side; Sys->r_no_7 waits out a vibration's test. */
static void button_conf_input_check(char id, short *index)
{
    unsigned short sw;

    if (button_conf_pad_check(id, index)) {
        return;
    }
    if (joy_ok_ck_each(id)) {
        switch (*index) {
        case 10:
            cs_snd_can(id);
        exit:
            Sys->r_no_6 = 4;
            restore_button_config();
            return;
        case 9:
            cs_snd_ok(id);
            button_config_buff[id][0] = option_init_tbl.key_conf[id].shot1;
            button_config_buff[id][1] = option_init_tbl.key_conf[id].shot2;
            button_config_buff[id][2] = option_init_tbl.key_conf[id].shot3;
            button_config_buff[id][3] = option_init_tbl.key_conf[id].shot4;
            button_config_buff[id][4] = option_init_tbl.key_conf[id].shot5;
            button_config_buff[id][5] = option_init_tbl.key_conf[id].shot6;
            button_config_buff[id][8] = (option_init_tbl.purupuru >> id) & 1;
            button_config_buff[id][6] = option_init_tbl.key_conf[id].shot7;
            button_config_buff[id][7] = option_init_tbl.key_conf[id].shot8;
            restore_button_config();
            return;
        }
    } else if (joy_cancel_ck_each(id)) {
        cs_snd_can(id);
        *index = 10;
        goto exit;
    }
    if (Sys->r_no_7 > 0) {
        Sys->r_no_7--;
    } else {
        Sys->r_no_7 = 0;
    }
    sw = Psw[id].repeat | Psw[id].on;
    if (sw & (KEY_UP | KEY_DOWN)) {
        cs_snd_cur3(id);
        if (sw & KEY_UP) {
            (*index)--;
        }
        if (sw & KEY_DOWN) {
            (*index)++;
        }
        *index = (*index + 11) % 11;
    } else if (sw & (KEY_LEFT | KEY_RIGHT)) {
        if (*index < 9) {
            if (*index == 8) {
                if (Sys->r_no_7 == 0) {
                    if (sw & (KEY_LEFT | KEY_RIGHT)) {
                        button_config_buff[id][8] ^= 1;
                        restore_button_config();
                        if (button_config_buff[id][8]) {
                            Vib_req((int)id, 1);
                        }
                        Sys->r_no_7 = 60;
                        cs_snd_cur4(id);
                    }
                }
            } else if (sw & KEY_LEFT) {
                Sys->cnt_5 |= 1 << (id * 4);
                button_config_buff[id][*index]--;
                if (button_config_buff[id][*index] == 11) {
                    button_config_buff[id][*index] = 10;
                }
                if ((short)button_config_buff[id][*index] < 0) {
                    button_config_buff[id][*index] = 12;
                }
                restore_button_config();
            } else if (sw & KEY_RIGHT) {
                Sys->cnt_5 |= 2 << (id * 4);
                button_config_buff[id][*index]++;
                if (button_config_buff[id][*index] == 11) {
                    button_config_buff[id][*index] = 12;
                }
                if (button_config_buff[id][*index] > 12) {
                    button_config_buff[id][*index] = 0;
                }
                restore_button_config();
            } else {
                Sys->cnt_5 &= ~(15 << (id * 4));
            }
            if (*index < 9) {
                if (*index != 8) {
                    cs_snd_cur4(id);
                }
            }
        }
    } else {
        Sys->cnt_5 &= ~(15 << (id * 4));
    }
}

/* the page's buttons back into the options: each side's actions, and its vibration as a bit */
static void restore_button_config(void)
{
    CS_Option_Work.key_conf[0].shot1 = button_config_buff[0][0];
    CS_Option_Work.key_conf[0].shot2 = button_config_buff[0][1];
    CS_Option_Work.key_conf[0].shot3 = button_config_buff[0][2];
    CS_Option_Work.key_conf[0].shot4 = button_config_buff[0][3];
    CS_Option_Work.key_conf[0].shot5 = button_config_buff[0][4];
    CS_Option_Work.key_conf[0].shot6 = button_config_buff[0][5];
    CS_Option_Work.key_conf[0].shot7 = button_config_buff[0][6];
    CS_Option_Work.key_conf[0].shot8 = button_config_buff[0][7];

    CS_Option_Work.key_conf[1].shot1 = button_config_buff[1][0];
    CS_Option_Work.key_conf[1].shot2 = button_config_buff[1][1];
    CS_Option_Work.key_conf[1].shot3 = button_config_buff[1][2];
    CS_Option_Work.key_conf[1].shot4 = button_config_buff[1][3];
    CS_Option_Work.key_conf[1].shot5 = button_config_buff[1][4];
    CS_Option_Work.key_conf[1].shot6 = button_config_buff[1][5];
    CS_Option_Work.key_conf[1].shot7 = button_config_buff[1][6];
    CS_Option_Work.key_conf[1].shot8 = button_config_buff[1][7];

    CS_Option_Work.purupuru = ((button_config_buff[1][8] & 1) << 1) | (button_config_buff[0][8] & 1);
}
