/* The memory card screens: the slot choice, the load at boot and the autosave, and the messages over them. */
/* Portions adapted from third-party AGPL-3.0 code; see NOTICE.md. */
#include "adxsub.h"
#include "cs_menu.h"
#include "flps2necfont.h"
#include "key.h"
#include "math.h"
#include "mcsub.h"
#include "o_sub0.h"
#include "op_mode5.h"
#include "q_sound.h"
#include "savesub.h"
#include "sel.h"
#include "stddef.h"
#include "stdio.h"
#include "string.h"
#include "sysdemo.h"
#include "trans.h"
#include "work.h"

#pragma mpwc_relax on /* signed char strings to the C library, the save buffer as words and structs */

/* the messages: mcard_msg_tbl's lists (srcps2/msgtble.c), MSG_AS_* the autosave's and MSG_AL_* the boot load's */
enum {
    MSG_NONE, MSG_SLOT, MSG_SEL_SLOT, MSG_CHECKING, MSG_CHECK_NG,
#ifdef TARGET_EU
    MSG_LOADING,
#endif
    MSG_LOAD_OK, MSG_LOAD_NG, MSG_NO_CARD, MSG_NO_DATA, MSG_NO_SPACE, MSG_FORMAT_ASK, MSG_FORMATING, MSG_FORMAT_NG,
    MSG_OVERWRITE_ASK, MSG_SAVING, MSG_SAVE_OK, MSG_SAVE_NG, MSG_ASAVE_ON, MSG_AS_SAVING, MSG_AS_SAVE_OK,
    MSG_AS_SAVE_NG, MSG_AS_NO_CARD, MSG_AS_CHG_CARD, MSG_AS_END_ASK, MSG_AL_CHECKING, MSG_AL_LOAD_OK, MSG_AL_LOAD_NG,
    MSG_AL_NO_CARD, MSG_AL_NO_SPACE, MSG_AL_NO_SPACE2
};

static void save_move_init(SAVE_WORK *save);
static void save_move_sels(SAVE_WORK *save);
static void save_move_aload(SAVE_WORK *save);
static void save_move_asave(SAVE_WORK *save);
static void save_move_exit(SAVE_WORK *save);
static void sel_slot_init(SAVE_WORK *save);
static void sel_slot_main(SAVE_WORK *save);
static void sel_slot_check(SAVE_WORK *save);
static void sel_slot_yesno(SAVE_WORK *save);
static void sel_slot_format(SAVE_WORK *save);
static void sel_slot_save(SAVE_WORK *save);
static void sel_slot_result(SAVE_WORK *save);
static void sel_slot_exit(SAVE_WORK *save);
static void auto_load_init(SAVE_WORK *save);
static void auto_load_load(SAVE_WORK *save);
static void auto_load_set(SAVE_WORK *save);
static void auto_load_yesno(SAVE_WORK *save);
static void auto_load_result(SAVE_WORK *save);
static void auto_load_exit(SAVE_WORK *save);
static void auto_save_init(SAVE_WORK *save);
static void auto_save_load(SAVE_WORK *save);
static void auto_save_save(SAVE_WORK *save);
static void auto_save_result(SAVE_WORK *save);
static void auto_save_exit(SAVE_WORK *save);
static int yes_no_check(SAVE_WORK *save);
static void save_data_create_system(SAVE_WORK *save);
static void save_data_store_system(SAVE_WORK *save);
static int save_data_decode_system(SAVE_WORK *save, int mode);
static void load_data_set_system(SAVE_WORK *save);
static void encode_data(unsigned short *src, int size);
static void decode_data(SAVE_WORK *save, unsigned short *src, int size);
static void save_msg_trans(void);
static inline void save_data_create(SAVE_WORK *save);
static inline void save_data_store(SAVE_WORK *save);
static inline int save_data_decode(SAVE_WORK *save, int mode);
static inline void load_data_set(SAVE_WORK *save);
static inline int push_any_key(SAVE_WORK *save);
static inline void last_slot_set(SAVE_WORK *save);

SAVE_WORK SaveWork;
static int MsgLanguage;         /* 0 Japanese, 1 English */
static unsigned int AutoMcSlot; /* the slot the autosave uses, 0 none */
static unsigned int LastMcSlot; /* the slot (1 or 2) last loaded or saved, 0 none */

/* Starts a memory card screen: save_mode 0 to load, 1 to save, 2 to load at boot, 3 to autosave, 4 to save from
   the options. */
void SaveInit(int file_type, int save_mode)
{
    SAVE_WORK *save = &SaveWork;

    memset(save, 0, sizeof(SAVE_WORK));
    save->return_code = 1;
    save->file_type = file_type;
    save->save_mode = save_mode;
    McActInit(save->file_type, 0);
    if (LastMcSlot != 0) {
        save->sel_slot_no = LastMcSlot - 1;
    }
    save->sel_slot_max = 3;
    Sys->cnt_2 = save->sel_slot_no;
    save->ico_adrs = FIX_FREE_WORK_START + 0x587000;
    save->buf_adrs = data_load_ptr;
    save->buf_adrs0 = save->buf_adrs;
#ifdef TARGET_OVERSEAS
    MsgLanguage = 1;
#else
    MsgLanguage = 0;
#endif
}

/* both pads' buttons, new presses and repeats */
static inline void save_sw_get(SAVE_WORK *save)
{
    int i;

    save->sw = save->tr = save->rp = 0;
    for (i = 0; i < 2; i++) {
        save->sw |= Psw[i].new;
        save->tr |= Psw[i].on;
        save->rp |= Psw[i].repeat;
    }
}

/* Runs a frame of the screen: 1 while it runs, then 0 if it saved or loaded, else -1. */
int SaveMove(void)
{
    static void (*save_move_jmp[5])(SAVE_WORK *) = {
        save_move_init, save_move_sels, save_move_aload, save_move_asave, save_move_exit,
    };
    SAVE_WORK *save = &SaveWork;

    save_sw_get(save);
    save_move_jmp[save->r_no_0](save);
    McActMain();
    GameTransSet(save_msg_trans);
    return save->return_code;
}

static void save_move_init(SAVE_WORK *save)
{
    switch (save->r_no_1) {
    case 0:
        if (load_busy_ck()) {
            break;
        }
        save->r_no_1++;
    case 1:
        save->r_no_1++;
        save->avail_size = McActAvailSet(save->ico_adrs);
    case 2:
    case 3:
        switch (save->save_mode) {
        default:
            save->r_no_0 = 1;
            break;
        case 2:
            save->r_no_0 = 2;
            break;
        case 3:
            save->r_no_0 = 3;
            break;
        }
        save->r_no_1 = 0;
        save->r_no_2 = 0;
        break;
    }
}

static inline void mc_msg_set(SAVE_WORK *save, int msg_no)
{
    save->mc_msg_st = 0;
    save->mc_msg_no = msg_no;
}

/* on to the slot screen's result, with a message */
static inline void sels_result_set(SAVE_WORK *save, int msg_no)
{
    save->r_no_1 = 6;
    save->r_no_2 = 0;
    mc_msg_set(save, msg_no);
}

static inline void yes_no_set(SAVE_WORK *save, int def)
{
    save->yes_no_flag = def;
}

static void sel_slot_init(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        save->cnt_0 = 10;
        mc_msg_set(save, MSG_SEL_SLOT);
    case 1:
        if (--save->cnt_0 <= 0) {
            save->r_no_1 = 1;
            save->r_no_2 = 0;
            save->sel_slot_st = 0;
            save->yes_no_flag = 0;
        }
        break;
    }
}

static void sel_slot_main(SAVE_WORK *save)
{
    int val;
    int max;

    switch (save->r_no_2) {
    case 0:
        if (SaveWork.tr & KEY_OK) {
            CpSnd_cm_sd_Req(0xA9, 8);
            if (save->sel_slot_no < 2) {
                save->r_no_2++;
                save->sel_slot_st = 1;
                save->cursor_sign = 0;
                break;
            }
            goto cancel;
        }
        if (SaveWork.tr & KEY_CANCEL) {
            CpSnd_cm_sd_Req(0xBB, 8);
        cancel:
            save->r_no_2++;
            save->cursor_sign = 1;
            save->sel_slot_no = 2;
            break;
        }
        val = save->sel_slot_no;
        max = save->sel_slot_max;
        if ((save->tr & 2) && ++val > max - 1) {
            val = 0;
        } else if ((save->tr & 1) && --val < 0) {
            val = max - 1;
        }
        if (save->sel_slot_no != val) {
            save->sel_slot_no = val;
            CpSnd_cm_sd_Req(0xA8, 8);
        }
        break;
    case 1:
        if (save->cursor_sign == 0) {
            save->r_no_1 = 2;
        } else {
            save->r_no_1 = 7;
        }
        save->r_no_2 = 0;
        mc_msg_set(save, MSG_NONE);
        break;
    }
}

static void sel_slot_check(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
#ifdef TARGET_EU
        if (save->save_mode == 0) {
            mc_msg_set(save, MSG_LOADING);
        } else {
            mc_msg_set(save, MSG_CHECKING);
        }
#else
        mc_msg_set(save, MSG_CHECKING);
#endif
    case 1:
        save->r_no_2++;
        McActSave0Set(save->sel_slot_no, save->buf_adrs, 1);
    case 2:
        switch (save->mc_result = McActResult()) {
        case 0:
        case -0xFB:
            if (save_data_decode(save, !save->save_mode)) {
                save->mc_result = -0x100;
                sels_result_set(save, MSG_LOAD_NG);
                break;
            }
            if (save->save_mode == 0) {
                load_data_set(save);
                last_slot_set(save);
                sels_result_set(save, MSG_LOAD_OK);
            } else {
                save->r_no_1 = 3;
                save->r_no_2 = 0;
                save->r_no_n = 5;
                mc_msg_set(save, MSG_OVERWRITE_ASK);
                yes_no_set(save, 2);
            }
            break;
        case -1:
            break;
        case -0xFF:
            sels_result_set(save, MSG_NO_CARD);
            break;
        case -0xFE:
            if (save->save_mode == 0) {
                sels_result_set(save, MSG_NO_DATA);
            } else {
                save->r_no_1 = 3;
                save->r_no_2 = 0;
                save->r_no_n = 4;
                mc_msg_set(save, MSG_FORMAT_ASK);
                yes_no_set(save, 2);
            }
            break;
        case -0xFD:
            if (save->save_mode == 0) {
                sels_result_set(save, MSG_NO_DATA);
            } else {
                save->r_no_1 = 5;
                save->r_no_2 = 0;
                save_data_create(save);
            }
            break;
        case -0xFC:
            if (save->save_mode == 0) {
                sels_result_set(save, MSG_NO_DATA);
            } else {
                sels_result_set(save, MSG_NO_SPACE);
            }
            break;
        case -0x100:
            sels_result_set(save, MSG_CHECK_NG);
            break;
        }
        break;
    }
}

static void sel_slot_yesno(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        save->r_no_3 = 0;
        McActCheckSet();
    case 1:
        if (McActConChk(save->sel_slot_no) == 0) {
            save->r_no_1 = 0;
            save->r_no_2 = 0;
            break;
        }
        switch (yes_no_check(save)) {
        case 1:
            save->r_no_1 = save->r_no_n;
            save->r_no_2 = 0;
            break;
        case 2:
            save->r_no_1 = 0;
            save->r_no_2 = 0;
            break;
        }
        break;
    }
}

static void sel_slot_format(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        mc_msg_set(save, MSG_FORMATING);
    case 1:
        save->r_no_2++;
        McActFormatSet(save->sel_slot_no);
    case 2:
        switch (save->mc_result = McActResult()) {
        case 0:
            save->r_no_1 = 5;
            save->r_no_2 = 0;
            save_data_create(save);
            break;
        case -1:
            break;
        default:
            sels_result_set(save, MSG_FORMAT_NG);
            break;
        }
        break;
    }
}

static void sel_slot_save(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        mc_msg_set(save, MSG_SAVING);
    case 1:
        save->r_no_2++;
        save_data_store(save);
        McActSaveSet(save->sel_slot_no, save->buf_adrs);
    case 2:
        switch (save->mc_result = McActResult()) {
        case 0:
            save_data_decode(save, 0);
            load_data_set(save);
            last_slot_set(save);
            sels_result_set(save, MSG_SAVE_OK);
            save->ask_save_flag = 0;
            break;
        case -1:
            break;
        default:
            sels_result_set(save, MSG_SAVE_NG);
            break;
        }
        break;
    }
}

static void sel_slot_result(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        if (save->mc_result == 0) {
            save->success_flag = 1;
            McActNewClr();
        }
        save->r_no_2++;
        save->r_no_3 = 0;
    case 1:
        if (push_any_key(save)) {
            break;
        }
        if (save->mc_result != 0) {
            save->r_no_1 = 0;
            save->r_no_2 = 0;
            break;
        }
        if (CS_Option_Work.auto_save_flag == 0 || LastMcSlot == AutoMcSlot) {
            goto exit;
        }
        save->r_no_2++;
        save->r_no_3 = 0;
        AutoMcSlot = LastMcSlot;
        mc_msg_set(save, MSG_ASAVE_ON);
    case 2:
        if (push_any_key(save) == 0) {
        exit:
            save->r_no_1 = 7;
            mc_msg_set(save, MSG_NONE);
        }
        break;
    }
}

static void sel_slot_exit(SAVE_WORK *save)
{
    save->r_no_0 = 4;
    save->r_no_1 = 0;
    save->sel_slot_st = -1;
}

static void save_move_sels(SAVE_WORK *save)
{
    static void (*sel_slot_jmp[8])(SAVE_WORK *) = {
        sel_slot_init, sel_slot_main, sel_slot_check, sel_slot_yesno,
        sel_slot_format, sel_slot_save, sel_slot_result, sel_slot_exit,
    };

    sel_slot_jmp[save->r_no_1](save);
    Sys->cnt_2 = save->sel_slot_no;
}

/* the slot's half of the boot load's buffer */
static inline unsigned char *aload_buf_adrs(SAVE_WORK *save)
{
    return save->buf_adrs0 + (save->sel_slot_no << 15);
}

static void auto_load_init(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        save->cnt_0 = 1;
        LastMcSlot = 0;
    case 1:
        if (--save->cnt_0 <= 0) {
            save->r_no_1 = 1;
            save->r_no_2 = 0;
        }
        break;
    }
}

static void auto_load_load(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        mc_msg_set(save, MSG_AL_CHECKING);
    case 1:
        save->r_no_2++;
        save->sel_slot_no = 0;
        save->al_no_err = 0;
        save->al_no_card = 0;
        save->al_no_file = 0;
        save->al_no_space = 0;
        save->al_error = 0;
    case 2:
        save->r_no_2++;
        save->buf_adrs = aload_buf_adrs(save);
        McActSave0Set(save->sel_slot_no, save->buf_adrs, 1);
    case 3:
        switch (save->mc_result = McActResult()) {
        case 0:
            if (save_data_decode(save, 1)) {
                save->mc_result = -0x100;
                goto error;
            }
            save->al_no_err |= 1 << save->sel_slot_no;
            McActLastDate(&save->auto_date[save->sel_slot_no]);
            break;
        case -1:
            return;
        case -0xFF:
            save->al_no_card |= 1 << save->sel_slot_no;
            break;
        case -0xFE:
        case -0xFD:
            save->al_no_file |= 1 << save->sel_slot_no;
            break;
        case -0xFC:
            save->al_no_space |= 1 << save->sel_slot_no;
            break;
        case -0x100:
        case -0xFB:
        default:
        error:
            save->al_error |= 1 << save->sel_slot_no;
            break;
        }
        if (save->sel_slot_no == 0) {
            save->sel_slot_no++;
            save->r_no_2 = 2;
            break;
        }
        if (save->al_error != 0) {
        failed:
            mc_msg_set(save, MSG_AL_LOAD_NG);
            save->sel_slot_no = (save->al_error & 1) ? 0 : 1;
            last_slot_set(save);
            goto ask;
        }
        if (save->al_no_err != 0) {
            save->r_no_1 = 2;
            save->r_no_2 = 0;
            break;
        }
        if (save->al_no_card == 3) {
            mc_msg_set(save, MSG_AL_NO_CARD);
            goto ask;
        }
        if (save->al_no_file != 0) {
            save->r_no_1 = 5;
            mc_msg_set(save, MSG_NONE);
            save->sel_slot_no = (save->al_no_file & 1) ? 0 : 1;
            last_slot_set(save);
            break;
        }
        if (save->al_no_space == 0) {
            goto failed;
        }
        if (save->al_no_space != 3) {
            mc_msg_set(save, MSG_AL_NO_SPACE);
            save->sel_slot_no = (save->al_no_space & 1) ? 0 : 1;
            last_slot_set(save);
        } else {
            mc_msg_set(save, MSG_AL_NO_SPACE2);
        }
    ask:
        save->r_no_1 = 3;
        save->r_no_2 = 0;
        save->r_no_n = 1;
        yes_no_set(save, 2);
        break;
    }
}

/* Loads the newer of the two saves, or the only one. */
static void auto_load_set(SAVE_WORK *save)
{
    int i;
    char s[2][32];
    MEMCARD_DATE *md;

    if (save->al_no_err == 1) {
        save->sel_slot_no = 0;
    } else if (save->al_no_err == 2) {
        save->sel_slot_no = 1;
    } else {
        for (i = 0; i < 2; i++) {
            md = &save->auto_date[i];
            sprintf(s[i], "%04d%02d%02d%02d%02d%02d", md->year, md->month, md->day, md->hour, md->min, md->sec);
        }
        save->sel_slot_no = strcmp(s[0], s[1]) < 0;
    }
    save->buf_adrs = aload_buf_adrs(save);
    load_data_set(save);
    last_slot_set(save);
    save->r_no_1 = 4;
    save->r_no_2 = 0;
    save->success_flag = 1;
    mc_msg_set(save, MSG_AL_LOAD_OK);
}

static void auto_load_yesno(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        save->r_no_3 = 0;
    case 1:
        switch (yes_no_check(save)) {
        case 1:
            save->r_no_1 = 5;
            mc_msg_set(save, MSG_NONE);
            break;
        case 2:
            save->r_no_1 = save->r_no_n;
            save->r_no_2 = 0;
            break;
        }
        break;
    }
}

static void auto_load_result(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        save->r_no_3 = 0;
    case 1:
        if (push_any_key(save)) {
            break;
        }
        if (CS_Option_Work.auto_save_flag == 0) {
            goto exit;
        }
        save->r_no_2++;
        save->r_no_3 = 0;
        AutoMcSlot = LastMcSlot;
        mc_msg_set(save, MSG_ASAVE_ON);
        McActNewClr();
    case 2:
        if (push_any_key(save) == 0) {
        exit:
            save->r_no_1 = 5;
            mc_msg_set(save, MSG_NONE);
        }
        break;
    }
}

static void auto_load_exit(SAVE_WORK *save)
{
    save->r_no_0 = 4;
    save->r_no_1 = 0;
}

static void save_move_aload(SAVE_WORK *save)
{
    static void (*auto_load_jmp[6])(SAVE_WORK *) = {
        auto_load_init, auto_load_load, auto_load_set, auto_load_yesno, auto_load_result, auto_load_exit,
    };

    auto_load_jmp[save->r_no_1](save);
}

/* on to the autosave's result, with a message */
static inline void asave_result_set(SAVE_WORK *save, int msg_no)
{
    save->r_no_1 = 3;
    save->r_no_2 = 0;
    mc_msg_set(save, msg_no);
    yes_no_set(save, 2);
}

static void auto_save_init(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        if (load_busy_ck()) {
            break;
        }
        save->r_no_2++;
        save->cnt_0 = 1;
        save->sel_slot_no = AutoMcSlot - 1;
    case 1:
        if (--save->cnt_0 <= 0) {
            save->r_no_1 = 1;
            save->r_no_2 = 0;
        }
        break;
    }
}

static void auto_save_load(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
#ifdef TARGET_EU
        mc_msg_set(save, MSG_CHECKING); /* the European disc's MSG_AL_CHECKING says loading */
#else
        mc_msg_set(save, MSG_AL_CHECKING);
#endif
    case 1:
        save->r_no_2++;
        McActSave0Set(save->sel_slot_no, save->buf_adrs, 0);
    case 2:
        switch (save->mc_result = McActResult()) {
        case 0:
            if (McActNewChk(save->sel_slot_no)) {
                save->mc_result = -0x100;
                goto changed;
            }
            save->r_no_1 = 2;
            save->r_no_2 = 0;
            break;
        case -1:
            break;
        case -0xFF:
            asave_result_set(save, MSG_AS_NO_CARD);
            break;
        case -0xFE:
        case -0xFD:
        case -0xFC:
        changed:
            asave_result_set(save, MSG_AS_CHG_CARD);
            break;
        case -0x100:
        case -0xFB:
        default:
            asave_result_set(save, MSG_AS_SAVE_NG);
            break;
        }
        break;
    }
}

static void auto_save_save(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        save->r_no_2++;
        mc_msg_set(save, MSG_AS_SAVING);
    case 1:
        save->r_no_2++;
        save_data_store(save);
        McActSaveSet(save->sel_slot_no, save->buf_adrs);
    case 2:
        switch (save->mc_result = McActResult()) {
        case 0:
            save_data_decode(save, 0);
            last_slot_set(save);
            save->success_flag = 1;
            save->r_no_1 = 3;
            save->r_no_2 = 0;
            mc_msg_set(save, MSG_AS_SAVE_OK);
            break;
        case -1:
            break;
        default:
            asave_result_set(save, MSG_AS_SAVE_NG);
            break;
        }
        break;
    }
}

static void auto_save_result(SAVE_WORK *save)
{
    switch (save->r_no_2) {
    case 0:
        if (save->mc_result == 0) {
            save->r_no_2++;
            save->r_no_3 = 0;
            save->cnt_2 = 600;
        } else {
            save->r_no_2 = 2;
            save->r_no_3 = 0;
        }
        break;
    case 1:
        if (--save->cnt_2 > 0 && push_any_key(save)) {
            break;
        }
    exit:
        save->r_no_1 = 4;
        mc_msg_set(save, MSG_NONE);
        break;
    case 2:
        switch (yes_no_check(save)) {
        case 1:
            CS_Option_Work.auto_save_flag = 0;
            AutoMcSlot = 0;
            goto exit;
        case 2:
            save->r_no_0 = 1;
            save->r_no_1 = 0;
            save->r_no_2 = 0;
            mc_msg_set(save, MSG_NONE);
            save->ask_save_flag = 1;
            save->save_mode = 1;
            Work_init_all();
            back_mdl_init(0);
            cs_mdl_init(7);
            break;
        }
        break;
    }
}

static void auto_save_exit(SAVE_WORK *save)
{
    save->r_no_0 = 4;
    save->r_no_1 = 0;
}

static void save_move_asave(SAVE_WORK *save)
{
    static void (*auto_save_jmp[5])(SAVE_WORK *) = {
        auto_save_init, auto_save_load, auto_save_save, auto_save_result, auto_save_exit,
    };

    auto_save_jmp[save->r_no_1](save);
}

static void save_move_exit(SAVE_WORK *save)
{
    switch (save->r_no_1) {
    case 0:
        if (save->save_mode == 4 && !save->success_flag) {
            CS_Option_Work.auto_save_flag = 0;
            AutoMcSlot = 0;
        }
        if (save->ask_save_flag == 0) {
            goto exit;
        }
        save->r_no_1++;
        save->save_mode = 1;
        mc_msg_set(save, MSG_AS_END_ASK);
        yes_no_set(save, 2);
    case 1:
        save->r_no_1++;
        save->r_no_3 = 0;
    case 2:
        switch (yes_no_check(save)) {
        case 1:
            mc_msg_set(save, MSG_NONE);
            CS_Option_Work.auto_save_flag = 0;
            AutoMcSlot = 0;
            goto exit;
        case 2:
            save->r_no_0 = 1;
            save->r_no_1 = 0;
            save->r_no_2 = 0;
            mc_msg_set(save, MSG_NONE);
            break;
        }
        break;
    case 10:
    exit:
        save->r_no_1 = 11;
        save->cnt_0 = 10;
    case 11:
        if (--save->cnt_0 > 0) {
            break;
        }
        save->return_code = save->success_flag ? 0 : -1;
        break;
    }
}

/* waits ten frames, then for any button (at boot, ten seconds at most): 0 once done */
static inline int push_any_key(SAVE_WORK *save)
{
    switch (save->r_no_3) {
    case 0:
        save->r_no_3++;
        save->cnt_3 = 10;
    case 1:
        if (--save->cnt_3 > 0) {
            break;
        }
        save->r_no_3++;
        save->cnt_3 = 600;
        break;
    case 2:
        if (save->save_mode == 2 && --save->cnt_3 <= 0) {
            return 0;
        }
        if (SaveWork.tr & 0x330) {
            CpSnd_cm_sd_Req(0xBA, 8);
            return 0;
        }
        break;
    }
    return 1;
}

static inline void last_slot_set(SAVE_WORK *save)
{
    save->sel_slot_old = LastMcSlot;
    LastMcSlot = save->sel_slot_no + 1;
}

/* After ten frames, moves between yes and no until one is chosen: 0 until then, then yes_no_flag. */
static int yes_no_check(SAVE_WORK *save)
{
    switch (save->r_no_3) {
    case 0:
        save->r_no_3++;
        save->cnt_3 = 10;
    case 1:
        if (--save->cnt_3 <= 0) {
            save->r_no_3++;
        }
        break;
    case 2:
        if (SaveWork.tr & KEY_OK) {
            CpSnd_cm_sd_Req(0xA9, 8);
            save->r_no_3++;
            break;
        }
        if (SaveWork.tr & KEY_CANCEL) {
            CpSnd_cm_sd_Req(0xBB, 8);
            save->r_no_3++;
            save->yes_no_flag = 2;
            break;
        }
        if (((save->tr & 8) && save->yes_no_flag == 1) || ((save->tr & 4) && save->yes_no_flag == 2)) {
            save->yes_no_flag ^= 3;
            CpSnd_cm_sd_Req(0xA8, 8);
        }
        break;
    case 3:
        return save->yes_no_flag;
    }
    return 0;
}

/* a new save from the current options, rankings and characters */
static void save_data_create_system(SAVE_WORK *save)
{
    SAVE_DATA *data = save->buf_adrs;

    memset(data, 0, sizeof(SAVE_DATA));
    memcpy(&data->option, &CS_Option_Work, sizeof(OPTION_WORK));
    memcpy(data->ranking, RankingWork, sizeof(RankingWork));
    data->player[0] = UsePlayer[0];
    data->player[1] = UsePlayer[1];
}

static inline void save_data_create(SAVE_WORK *save)
{
    static void (*save_data_create_jmp[1])(SAVE_WORK *) = { save_data_create_system };

    save_data_create_jmp[save->file_type](save);
}

/* the save to write: save_data_create_system's, scrambled */
static void save_data_store_system(SAVE_WORK *save)
{
    SAVE_DATA *data = save->buf_adrs;

    memset(data, 0, sizeof(SAVE_DATA));
    memcpy(&data->option, &CS_Option_Work, sizeof(OPTION_WORK));
    memcpy(data->ranking, RankingWork, sizeof(RankingWork));
    data->player[0] = UsePlayer[0];
    data->player[1] = UsePlayer[1];
    encode_data(data, sizeof(SAVE_DATA));
}

static inline void save_data_store(SAVE_WORK *save)
{
    static void (*save_data_store_jmp[1])(SAVE_WORK *) = { save_data_store_system };

    save_data_store_jmp[save->file_type](save);
}

/* Unscrambles the save read. A bad one fails (-1) with mode set, else is replaced by a new one. */
static int save_data_decode_system(SAVE_WORK *save, int mode)
{
    SAVE_DATA *data = save->buf_adrs;

    decode_data(save, data, sizeof(SAVE_DATA));
    if (save->mc_ver_err || save->mc_sum_err) {
        if (mode) {
            return -1;
        }
        memset(data, 0, sizeof(SAVE_DATA));
        memcpy(&data->option, &CS_Option_Work, sizeof(OPTION_WORK));
        memcpy(data->ranking, RankingWork, sizeof(RankingWork));
        data->player[0] = UsePlayer[0];
        data->player[1] = UsePlayer[1];
    }
    return 0;
}

static inline int save_data_decode(SAVE_WORK *save, int mode)
{
    static int (*save_data_decode_jmp[1])(SAVE_WORK *, int) = { save_data_decode_system };

    return save_data_decode_jmp[save->file_type](save, mode);
}

/* the options, rankings and characters from the save */
static void load_data_set_system(SAVE_WORK *save)
{
    SAVE_DATA *data = save->buf_adrs;

    memcpy(&CS_Option_Work, &data->option, sizeof(OPTION_WORK));
    memcpy(RankingWork, data->ranking, sizeof(RankingWork));
    UsePlayer[0] = data->player[0];
    UsePlayer[1] = data->player[1];
    CS_ConfigSet();
    CS_GameConfigSet();
    AutoSaveKeep();
    if (CS_Option_Work.auto_save_flag == 0) {
        AutoMcSlot = 0;
    }
}

static inline void load_data_set(SAVE_WORK *save)
{
    static void (*load_data_set_jmp[1])(SAVE_WORK *) = { load_data_set_system };

    load_data_set_jmp[save->file_type](save);
}

/* Scrambles a save after its header: each word XORed with the next key, from a random one (key * 176 mod 65363);
   the header keeps that key, the version and the words' sum. */
static void encode_data(unsigned short *src, int size)
{
    int i;
    unsigned short magic;
    unsigned short *sum;

    magic = Rnd();
    *src++ = 3;
    *src++ = magic;
    sum = src;
    *src++ = 0;
    *src++ = 0x5963;
    for (i = 0; i < (size - 16) / 2; i++) {
        *sum += *src;
        *src++ ^= magic;
        if (magic == 0) {
            magic = 1;
        }
        magic = magic * 176 % 65363;
    }
}

/* Unscrambles a save, setting mc_ver_err and mc_sum_err. */
static void decode_data(SAVE_WORK *save, unsigned short *src, int size)
{
    int i;
    unsigned short magic;
    unsigned short sum;
    unsigned short sum0;

    sum0 = 0;
    save->mc_ver_err = *src++ != 3;
    magic = *src++;
    sum = *src++;
    src++;
    for (i = 0; i < (size - 16) / 2; i++) {
        *src ^= magic;
        sum0 += *src++;
        if (magic == 0) {
            magic = 1;
        }
        magic = magic * 176 % 65363;
    }
    save->mc_sum_err = sum != sum0;
}

/* s with a shadow, at x, y in palette pal */
static inline void msg_put(int x, int y, signed char *s, int pal)
{
    flfntLocate(x + 2, y + 2);
    flfntSetPalette(1);
    flfntPrintf(s);
    flfntLocate(x, y);
    flfntSetPalette(pal);
    flfntPrintf(s);
}

/* the message lines of number no, in the language set */
static inline signed char **mc_msg_get(int no)
{
    signed char ***tbl = MsgLanguage == 0 ? MessageTableJPN[0] : MessageTableENG[0];

    return tbl[no];
}

/* Draws the message (each line centred as a block), filling in its %1 %2 (digits), %s (the slot), %a (the clusters
   a save needs), %r (the blinking arrow) and %y (yes and no), and on the European disc %m (the registered mark). */
static void save_msg_trans(void)
{
    int len;
    int gyo;
    int i;
    int no;
    int x0;
    int x;
    int y;
    signed char **tbl0;
    signed char **tbl;
    signed char *p;
    signed char *q;
    signed char tmp[80];
    signed char tmp2[32];
    unsigned int yn;
    unsigned int col[2];
    unsigned int alp[2];
    SAVE_WORK *save = &SaveWork;
    char *strchr(const char *s, int c); /* the C library's; string.h leaves it out (NOTES) */

    if ((no = save->mc_msg_no) == 0) {
        return;
    }
    tbl0 = mc_msg_get(MSG_SLOT);
    tbl = mc_msg_get(no);
    for (gyo = 0; tbl[gyo] != NULL; gyo++) {
    }
    flfntSetSize(20, 20);
    flfntSetPalette(0);
    switch (save->save_mode) {
    default:
        x = 80;
        y = (1 - gyo) * 22 / 2 + 288;
        break;
    case 2:
    case 3:
        x = 80;
        y = (9 - gyo) * 22 / 2 + 144;
        break;
    }
    x0 = x;
    while (*tbl != NULL) {
        strcpy(tmp, *tbl++);
        p = tmp;
        x = x0;
        while ((q = strchr(p, '%')) != NULL) {
            *q = 0;
            msg_put(x, y, p, 0);
            x += strlen(p) * 20 / 2;
            p = q + 2;
            switch (q[1]) {
            case '1':
            case '2':
                if (MsgLanguage == 0) {
                    McActZenNum(q[1] - '0', tmp2, 0, 0);
                } else {
                    tmp2[0] = q[1];
                    tmp2[1] = 0;
                }
            put_num:
                msg_put(x, y, tmp2, 3);
                x += strlen(tmp2) * 20 / 2;
                break;
            case 's':
                if (MsgLanguage == 0) {
                    McActZenNum(save->sel_slot_no + 1, tmp2, 0, 0);
                } else {
                    tmp2[0] = save->sel_slot_no + '1';
                    tmp2[1] = 0;
                }
                goto put_num;
            case 'a':
                if (MsgLanguage == 0) {
                    McActZenNum(save->avail_size, tmp2, 0, 0);
                } else {
                    sprintf(tmp2, "%d", save->avail_size);
                }
                goto put_num;
#ifdef TARGET_EU
            case 'm':
                GTrPrint(x + 1, y + 1, 1, "\x80"); /* the registered mark, a glyph of the game's font */
                x += 16;
                break;
#endif
            case 'r':
                if (++save->mc_ra_cnt >= 30) {
                    save->mc_ra_cnt = 0;
                }
                alp[0] = 64.0f - 64.0f * cosf(6.28f * save->mc_ra_cnt / 30.0f);
                if (alp[0] > 64) {
                    strcpy(tmp2, tbl0[0]);
                    msg_put(x, y, tmp2, 0);
                }
                break;
            case 'y':
                y += 8;
                save->mc_yn_cnt += save->mc_yn_ok == 0 ? 1 : 15;
                if (save->mc_yn_cnt >= 60) {
                    save->mc_yn_cnt = 0;
                }
                yn = save->yes_no_flag - 1;
                col[yn] = 3;
                alp[yn] = 128.0f + 48.0f * cosf(6.28f * save->mc_yn_cnt / 60.0f);
                col[yn ^ 1] = 0;
                alp[yn ^ 1] = 0x80;
                len = strlen(tbl0[1]);
                len += 3;
                len += strlen(tbl0[2]);
                x = (640 - len * 20 / 2) / 2;
                len = strlen(tbl0[1]);
                msg_put(x + (len + 1) * 20 / 2, y, "/", 0);
                for (i = 0; i < 2; i++) {
                    msg_put(x + (len + 3) * 20 / 2 * i, y, tbl0[i + 1], col[i]);
                }
                break;
            }
        }
        if (*p != 0) {
            msg_put(x, y, p, 0);
        }
        y += 22;
    }
}
