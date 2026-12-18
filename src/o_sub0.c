/* o_sub0: the random numbers, the switches the fighters read, the screen checks and the replay. */
#include "o_sub0.h"
#include "adxsub.h"
#include "arcade.h"
#include "cs_menu.h"
#include "cs_mode3.h"
#include "key.h"
#include "nando.h"
#include "op_mode3.h"
#include "player.h"
#include "scroll.h"
#include "sound.h"
#include "string.h"
#include "sub0.h"
#include "system.h"
#include "sysdemo.h"

/* a replay key word: the lever and buttons held, and how many more frames they were held for */
#define RKEY_UP     0x8000
#define RKEY_DOWN   0x4000
#define RKEY_LEFT   0x1000
#define RKEY_RIGHT  0x2000
#define RKEY_START  0x0800
#define RKEY_LK     0x0400
#define RKEY_LP     0x0200
#define RKEY_MP     0x0100
#define RKEY_HP     0x0080
#define RKEY_MK     0x0040
#define RKEY_HK     0x0020
#define RKEY_LONG   0x0010 /* the frames are in the next word */
#define RKEY_FRAMES 0x000F

/* side i's next key word to play, and the frames that follow a long one */
#define PLAY_KEY(i)    ReplayWork.body.key_data[i][replay_ply_ptr[i]]
#define PLAY_FRAMES(i) ReplayWork.body.key_data[i][replay_ply_ptr[i] + 1]

/* the room left for a key word and its frames */
#define REPLAY_REC_MAX (REPLAY_KEY_MAX - 1)

/* the switches that skip the key config */
#define KEY_UNCONFIGURED (KEY_START | KEY_SELECT | KEY_LEVER)

/* the switches a replay plays back */
typedef struct {
    unsigned short new; /* 0x0 */
    unsigned short old; /* 0x2 */
    unsigned short on;  /* 0x4 */
    unsigned short on1; /* 0x6 */
    unsigned short off; /* 0x8 */
    unsigned short trg; /* 0xA */
} REPLAY_SW;

/* each pad button, by its place in a key config */
static unsigned short init_key_tbl[8] = {KEY_LP, KEY_MP, KEY_HP, KEY_LK, KEY_MK, KEY_HK, KEY_L1, KEY_L2};
/* the switches each key config setting gives */
static unsigned short key_data_tbl[13] = {
    KEY_LP, KEY_MP, KEY_HP, KEY_LK, KEY_MK, KEY_HK, KEY_PUNCH, KEY_KICK,
#ifdef TARGET_PS2
    KEY_LP | KEY_LK, KEY_MP | KEY_MK, KEY_HP | KEY_HK, KEY_SELECT, 0, /* the taunt */
#else
    KEY_LP | KEY_LK, KEY_MP | KEY_MK, KEY_HP | KEY_HK, 0, 0,
#endif
};

static unsigned char Krnd0;
static unsigned char Krnd1;
static unsigned short replay_key_timer[2];
static unsigned short replay_prev_key[2];
static unsigned int replay_rec_ptr[2];
static unsigned int replay_ply_ptr[2];
static REPLAY_SW replay_Psw[2];
static unsigned char replay_start_flag;
unsigned short key_data_buf[2][8];

static void sw_data_conv_sub(int id);
static void Replay_record_sub(int i, int flag);
static void Replay_play_sub(int i);

void RndInit(void)
{
    Krnd0 = 1;
    Krnd1 = 0xC3;
}

unsigned int Rnd(void)
{
    unsigned short tmp;

    tmp = Krnd1 + (Krnd0 << 8);
    tmp = tmp * 3 / 256;
    Krnd0 = tmp;
    Krnd1 += tmp;
    return Krnd1;
}

void sw_set(void)
{
    int i;

    player_work[0].sys_sw_buff = &Psw[0];
    player_work[1].sys_sw_buff = &Psw[1];
    sw_data_conv_sub(0);
    sw_data_conv_sub(1);
    player_work[0].sw_buff = &Csw[0];
    player_work[1].sw_buff = &Csw[1];
    if (Sys->cs_mode_flag == HOME_TRAINING) {
#ifdef TARGET_PS2
        TrainingControll();
#endif
        return;
    }
    if (Sys->replay_status == REPLAY_REC) {
        if (replay_start_flag) {
            replay_start_flag = 0;
            return;
        }
        for (i = 0; i < 2; i++) {
            if (replay_rec_ptr[i] >= REPLAY_REC_MAX) {
                continue;
            }
            if (Csw[i].old != Csw[i].new || replay_key_timer[i] >= 0xFFFF) {
                Replay_record_sub(i, 0);
            } else {
                replay_key_timer[i]++;
            }
        }
    } else if (Sys->replay_status == REPLAY_PLAY && !(ReplayWork.info.battle_type & 0x10)) {
        for (i = 0; i < 2; i++) {
            Replay_play_sub(i);
        }
    }
}

static void sw_data_conv_sub(int id)
{
    int ctr;
    unsigned short wk;
    unsigned short *ptr;
    unsigned short cid;

    if (Sys->cs_mode_flag == HOME_TRAINING && CS_Train_Work.rep_flag) {
        cid = (Sys->cs_player_flag & 1) != 0;
        if (player_work[cid].gc_grv_flag) {
            Csw[id] = Psw[id];
            return;
        }
    } else {
        cid = id;
        if (player_work[id].gc_grv_flag) {
            Csw[id] = Psw[id];
            return;
        }
    }
    for (wk = 0; wk < 8; wk++) {
        key_data_buf[id][wk] = Psw[id].new & init_key_tbl[wk];
    }
    wk = 0;
    ptr = &CS_Option_Work.key_conf[cid].shot1;
    for (ctr = 0; ctr < 8; ctr++) {
        if (key_data_buf[id][ctr]) {
            wk |= key_data_tbl[ptr[ctr]];
        }
    }
    Csw[id].old = Csw[id].new;
    Csw[id].new = wk | (Psw[id].new & KEY_UNCONFIGURED);
    Csw[id].on = ~Csw[id].old & Csw[id].new;
    Csw[id].off = Csw[id].old & ~Csw[id].new;
}

/* 1 when start or a button is pressed: on a side that plays, or before the game on a side that is in */
int Clear_demo_cut(void)
{
    int flag = 0;

    if (Sys->entry_flag) {
        if (Sys->entry_flag & 1) {
            if (player_work[0].sw_buff->on & (KEY_START | KEY_BUTTON)) {
                flag = 1;
            }
        }
        if (Sys->entry_flag & 2) {
            if (player_work[1].sw_buff->on & (KEY_START | KEY_BUTTON)) {
                flag = 1;
            }
        }
        return flag;
    }
    if (Sys->player_flag & 1) {
        if (player_work[0].sys_sw_buff->on & (KEY_START | KEY_BUTTON)) {
            flag = 1;
        }
    }
    if (Sys->player_flag & 2) {
        if (player_work[1].sys_sw_buff->on & (KEY_START | KEY_BUTTON)) {
            flag = 1;
        }
    }
    return flag;
}

void pl_screen_ck(void)
{
}

int screen_in_ck(WORK *wp)
{
    if (scroll_work.pos.xx.w.h + scroll_work.limit_l > wp->disp_pos.xx.w.h + wp->range_l) {
        return 0;
    }
    if (scroll_work.pos.xx.w.h + scroll_work.limit_r < wp->disp_pos.xx.w.h - wp->range_r) {
        return 0;
    }
    if (scroll_work.pos.yy.w.h + 224 + scroll_work.limit_u < wp->disp_pos.yy.w.h - wp->range_u) {
        return 0;
    }
    if (scroll_work.pos.yy.w.h + scroll_work.limit_d > wp->disp_pos.yy.w.h + wp->range_d) {
        return 0;
    }
    if (scroll_work.shake_type == 6) {
        return 0;
    }
    return 1;
}

int screen_lr_ck(WORK *wp)
{
    if (scroll_work.pos.xx.w.h + scroll_work.limit_l > wp->disp_pos.xx.w.h + (short)wp->range_l) {
        return 0;
    }
    if (scroll_work.pos.xx.w.h + scroll_work.limit_r < wp->disp_pos.xx.w.h - (short)wp->range_r) {
        return 0;
    }
    if (scroll_work.shake_type == 6) {
        return 0;
    }
    return 1;
}

int screen_ud_ck(WORK *wp)
{
    if (scroll_work.pos.yy.w.h + 224 + scroll_work.limit_u < wp->disp_pos.yy.w.h - (short)wp->range_u) {
        return 0;
    }
    if (scroll_work.pos.yy.w.h + scroll_work.limit_d > wp->disp_pos.yy.w.h + (short)wp->range_d) {
        return 0;
    }
    if (scroll_work.shake_type == 6) {
        return 0;
    }
    return 1;
}

/* Unpack s into d. Each bit of a flag word, from the top, says whether the next word is a word to copy as it is
   or a run: a distance back into d in its low 11 bits and a length in its top 5, or in the word after when they are
   0. A distance of 0 is a run of zeros, and a run of no length ends the data. */
void Meltw(unsigned short *s, unsigned short *d)
{
    int flag;
    int fbit;
    unsigned int s_add;
    unsigned int s_len;
    unsigned short *t;

    fbit = 0;
    flag = 0;
    while (1) {
        if (!fbit) {
            fbit = 0x8000;
            flag = (short)*s++;
        }
        if (flag & fbit) {
            s_add = *s++;
            s_len = s_add >> 11;
            if (s_len) {
                s_add &= 0x7FF;
            } else {
                s_len = *s++;
            }
            if (!s_add) {
                if (!s_len) {
                    return;
                }
                do {
                    *d++ = 0;
                } while (--s_len);
            } else {
                t = d - s_add;
                do {
                    *d++ = *t++;
                } while (--s_len);
            }
        } else {
            *d++ = *s++;
        }
        fbit >>= 1;
    }
}

#ifdef TARGET_PS2
/* -1 once the recording is full or the playback has run out of keys, else 0. */
int Replay_status(void)
{
    if (Sys->replay_status == REPLAY_REC) {
        if (replay_rec_ptr[0] >= REPLAY_REC_MAX || replay_rec_ptr[1] >= REPLAY_REC_MAX) {
            return -1;
        }
        return 0;
    }
    if (Sys->replay_status == REPLAY_PLAY) {
        if (replay_ply_ptr[0] > ReplayWork.hdr.key_max_idx[0] || replay_ply_ptr[1] > ReplayWork.hdr.key_max_idx[1]) {
            return -1;
        }
        return 0;
    }
    return 0;
}

#endif
void Replay_stop(void)
{
    Sys->replay_status = REPLAY_STOP;
}

void Replay_record(void)
{
    int i;

    flMISCGetDate(&ReplayWork.info.date);
    replay_rec_ptr[0] = 0;
    replay_rec_ptr[1] = 0;
    replay_key_timer[0] = 0;
    replay_key_timer[1] = 0;
    ReplayWork.info.battle_type = Sys->battle_type;
    ReplayWork.hdr.entry_flag = 0;
    if (!CS_Option_Work.vs_1p) {
        ReplayWork.hdr.entry_flag |= 1;
    }
    if (!CS_Option_Work.vs_2p) {
        ReplayWork.hdr.entry_flag |= 2;
    }
    ReplayWork.hdr.krnd = (Krnd1 << 8) | Krnd0;
    ReplayWork.hdr.nando = Sys->nando1;
    ReplayWork.hdr.handicap[0] = Sys->handicap[0];
    ReplayWork.hdr.handicap[1] = Sys->handicap[1];
    if (ReplayWork.hdr.entry_flag != 3) {
        ReplayWork.info.battle_type |= 0x20;
        ReplayWork.hdr.rounds = CS_Option_Work.round_2p + 1;
    } else {
        ReplayWork.hdr.rounds = CS_Option_Work.round_2p + 1;
    }
    ReplayWork.hdr.stage_type = stage_type;
    ReplayWork.hdr.key_max_idx[0] = 0;
    ReplayWork.hdr.key_max_idx[1] = 0;
    for (i = 0; i < 2; i++) {
        {
            unsigned int j;

            for (j = 0; j < 3; j++) {
                ReplayWork.info.pl_type[i][j] = player_work[i].keep_pl_type[j];
                ReplayWork.hdr.pl_col[i][j] = player_work[i].keep_pl_col[j];
            }
        }
        ReplayWork.info.pl_num[i] = player_work[i].keep_pl_num;
        ReplayWork.hdr.pl_mode[i] = player_work[i].keep_pl_mode;
    }
    ReplayWork.info.groove = ReplayWork.hdr.pl_mode[0] > 5 ? 6 : ReplayWork.hdr.pl_mode[0];
    ReplayWork.info.groove |= ReplayWork.hdr.pl_mode[1] > 5 ? 6 << 4 : ReplayWork.hdr.pl_mode[1] << 4;
    ReplayWork.hdr.damage_level = Sys->damage_level;
    ReplayWork.hdr.turbo_mode = Sys->turbo_mode;
    ReplayWork.hdr.timer_level = Sys->timer_type;
    ReplayWork.hdr.exop_gauge = (Sys->life_type[1] << 4) | Sys->life_type[0];
    ReplayWork.hdr.exop_guard = (Sys->guard_type[1] << 4) | Sys->guard_type[0];
    ReplayWork.hdr.exop_gr_guard = (Sys->super_type[1] << 4) | Sys->super_type[0];
    ReplayWork.hdr.exop_gc = 0;
    if (Sys->pit_off_flag) {
        ReplayWork.hdr.stage_type |= 0x80;
    }
    memset(&ReplayWork.body, 0, sizeof(REPLAY_BODY));
    ReplayWork.info.be_flag = 1;
    ReplayWork.crc_align = 0;
    Csw[0].new = 0;
    Csw[1].new = 0;
    replay_start_flag = 1;
    Sys->replay_status = REPLAY_REC;
}

/* side i's keys since its last key word, as a key word with their frames (callers pass 0 for flag, which it
   never reads) */
static void Replay_record_sub(int i, int flag)
{
    PSW *sw;
    unsigned short key;

    if (player_work[i].pl_enemy_flag) {
        return;
    }
    sw = &Csw[i];
    key = 0;
    if (sw->old & KEY_UP) key |= RKEY_UP;
    if (sw->old & KEY_DOWN) key |= RKEY_DOWN;
    if (sw->old & KEY_LEFT) key |= RKEY_LEFT;
    if (sw->old & KEY_RIGHT) key |= RKEY_RIGHT;
    if (sw->old & KEY_LP) key |= RKEY_LP;
    if (sw->old & KEY_MP) key |= RKEY_MP;
    if (sw->old & KEY_HP) key |= RKEY_HP;
    if (sw->old & KEY_LK) key |= RKEY_LK;
    if (sw->old & KEY_MK) key |= RKEY_MK;
    if (sw->old & KEY_HK) key |= RKEY_HK;
    if (sw->old & KEY_START) key |= RKEY_START;
    ReplayWork.body.key_data[i][replay_rec_ptr[i]] = key;
    if (replay_key_timer[i]) {
        if (replay_key_timer[i] > RKEY_FRAMES) {
            ReplayWork.body.key_data[i][replay_rec_ptr[i]] |= RKEY_LONG;
            ReplayWork.body.key_data[i][replay_rec_ptr[i] + 1] = replay_key_timer[i];
            replay_rec_ptr[i] += 2;
        } else {
            ReplayWork.body.key_data[i][replay_rec_ptr[i]] |= replay_key_timer[i] & RKEY_FRAMES;
            replay_rec_ptr[i]++;
        }
        replay_key_timer[i] = 0;
    } else {
        replay_rec_ptr[i]++;
    }
    ReplayWork.hdr.key_max_idx[i] = replay_rec_ptr[i];
}

/* Emitted, and inlined into Replay_record_stop. */
#pragma auto_inline on
void Replay_record_pause(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (replay_rec_ptr[i] < REPLAY_REC_MAX) {
            Replay_record_sub(i, 0);
        }
    }
    Sys->replay_status = REPLAY_PAUSE;
}
#pragma auto_inline reset

void Replay_record_continue(void)
{
    Sys->replay_status = REPLAY_REC;
}

void Replay_record_stop(void)
{
    if (Sys->replay_status) {
        Replay_record_pause();
        Sys->replay_status = REPLAY_STOP;
        ReplayWork.info.winner = Sys->win_player;
        ReplayWork.hdr.up_data[6] = Sys->win_player + '0';
    }
}

void Replay_play_start(void)
{
    Sys->replay_status = REPLAY_PLAY;
    replay_ply_ptr[0] = 0;
    replay_ply_ptr[1] = 0;
    replay_key_timer[0] = 0;
    replay_key_timer[1] = 0;
    replay_prev_key[0] = 0;
    replay_prev_key[1] = 0;
    Csw[0].new = 0;
    Csw[1].new = 0;
    replay_Psw[0].new = 0;
    replay_Psw[1].new = 0;
    Krnd1 = ReplayWork.hdr.krnd >> 8;
    Krnd0 = ReplayWork.hdr.krnd;
    Sys->nando1 = ReplayWork.hdr.nando;
    nando_init();
    Sys->handicap[0] = ReplayWork.hdr.handicap[0];
    Sys->handicap[1] = ReplayWork.hdr.handicap[1];
    replay_start_flag = 1;
}

void Replay_play_set(void)
{
    int i;

    replay_ply_ptr[0] = 0;
    replay_ply_ptr[1] = 0;
    replay_key_timer[0] = 0;
    replay_key_timer[1] = 0;
    replay_prev_key[0] = 0;
    replay_prev_key[1] = 0;
    Sys->battle_type = ReplayWork.info.battle_type & 0xF;
    Sys->round_mode = 0;
    if (Sys->battle_type == 1) {
        Sys->round_mode = ReplayWork.hdr.rounds;
        Sys->fix_mode = 1;
    }
    if (Sys->battle_type == 0) {
        Sys->round_mode = 0;
        Sys->fix_mode = 3;
    }
    stage_type = ReplayWork.hdr.stage_type & 0x7F;
    Sys->entry_flag = ReplayWork.hdr.entry_flag;
    Sys->timer_type = ReplayWork.hdr.timer_level;
    Sys->damage_level = ReplayWork.hdr.damage_level;
    Sys->turbo_mode = ReplayWork.hdr.turbo_mode;
    Sys->pit_off_flag = (ReplayWork.hdr.stage_type >> 7) & 1;
    Sys->life_type[0] = ReplayWork.hdr.exop_gauge & 0xF;
    Sys->life_type[1] = ReplayWork.hdr.exop_gauge >> 4;
    Sys->guard_type[0] = ReplayWork.hdr.exop_guard & 0xF;
    Sys->guard_type[1] = ReplayWork.hdr.exop_guard >> 4;
    Sys->super_type[0] = ReplayWork.hdr.exop_gr_guard & 0xF;
    Sys->super_type[1] = ReplayWork.hdr.exop_gr_guard >> 4;
    for (i = 0; i < 2; i++) {
        memset(&player_work[i], 0, sizeof(PLW));
        player_work[i].keep_pl_num = ReplayWork.info.pl_num[i];
        player_work[i].keep_pl_mode = ReplayWork.hdr.pl_mode[i];
        player_work[i].my_stage_num = stage_type;
        {
            unsigned int j;

            for (j = 0; j < 3; j++) {
                player_work[i].keep_pl_type[j] = ReplayWork.info.pl_type[i][j];
                player_work[i].keep_pl_col[j] = ReplayWork.hdr.pl_col[i][j];
            }
        }
    }
    Sys->replay_status = REPLAY_PAUSE;
}

/* side i's switches for the frame from its next key word, or the last one's while its frames last */
static void Replay_play_sub(int i)
{
    unsigned int key;

    if (player_work[i].pl_enemy_flag) {
        return;
    }
    replay_Psw[i].old = replay_Psw[i].new;
    if (ReplayWork.hdr.key_max_idx[i] < replay_ply_ptr[i]) {
        replay_Psw[i].new = 0;
    } else if (!replay_key_timer[i]) {
        key = 0;
        if (PLAY_KEY(i) & RKEY_UP) key |= KEY_UP;
        if (PLAY_KEY(i) & RKEY_DOWN) key |= KEY_DOWN;
        if (PLAY_KEY(i) & RKEY_LEFT) key |= KEY_LEFT;
        if (PLAY_KEY(i) & RKEY_RIGHT) key |= KEY_RIGHT;
        if (PLAY_KEY(i) & RKEY_LP) key |= KEY_LP;
        if (PLAY_KEY(i) & RKEY_MP) key |= KEY_MP;
        if (PLAY_KEY(i) & RKEY_HP) key |= KEY_HP;
        if (PLAY_KEY(i) & RKEY_LK) key |= KEY_LK;
        if (PLAY_KEY(i) & RKEY_MK) key |= KEY_MK;
        if (PLAY_KEY(i) & RKEY_HK) key |= KEY_HK;
        if (PLAY_KEY(i) & RKEY_START) key |= KEY_START;
        replay_prev_key[i] = key;
        replay_Psw[i].new = key;
        if (PLAY_KEY(i) & RKEY_LONG) {
            replay_key_timer[i] = PLAY_FRAMES(i);
            replay_ply_ptr[i] += 2;
        } else {
            replay_key_timer[i] = PLAY_KEY(i) & RKEY_FRAMES;
            replay_ply_ptr[i]++;
        }
    } else {
        replay_key_timer[i]--;
        replay_Psw[i].new = replay_prev_key[i];
    }
    replay_Psw[i].on = ~replay_Psw[i].old & replay_Psw[i].new;
    replay_Psw[i].off = replay_Psw[i].old & ~replay_Psw[i].new;
    Csw[i].new = replay_Psw[i].new;
    Csw[i].old = replay_Psw[i].old;
    Csw[i].on = replay_Psw[i].on;
    Csw[i].off = replay_Psw[i].off;
}

void Replay_play_pause(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        Replay_play_sub(i);
    }
    Sys->replay_status = REPLAY_PAUSE;
}

void Replay_play_continue(void)
{
    Sys->replay_status = REPLAY_PLAY;
}

void CS_ConfigSet(void)
{
    Sys->sound_type = CS_Option_Work.sound_type;
#ifdef TARGET_PS2
    Sys->demo_sound = 0;
#else
    Sys->demo_sound = 1;
#endif
    Sys->continue_on = 1;
    Sys->nando0 = CS_Option_Work.nando;
    Sys->timer_level = 1;
    Sys->timer_type = CS_Option_Work.timer_level;
    Sys->damage_level = CS_Option_Work.damage_level;
    Sys->turbo_mode = CS_Option_Work.turbo_mode;
    Sys->event_flag = 0;
    Sys->here_disable = 0;
    Sys->battle_type = 0;
    Sys->adjust_flag = CS_Option_Work.adjust_flag1;
    AdjustScreen();
    Sys->bgm_level = CS_Option_Work.bgm_level;
    Sys->se_level = CS_Option_Work.se_level;
#ifdef TARGET_PS2
    Sys->bgm_volume = volume_lv_tbl[0][CS_Option_Work.bgm_level];
    Sys->se_volume = volume_lv_tbl[1][CS_Option_Work.se_level];
    CS_SoundDefault();
    str_master_vol(1);
    sdVolumeSet(se_vol_tbl[Sys->se_volume]);
#else
    Sys->bgm_volume = 4;
    Sys->se_volume = 7;
#endif
    Sys->round_1p = CS_Option_Work.round_1p;
    Sys->round_vs = CS_Option_Work.round_2p;
#ifndef TARGET_PS2
    arcade_config_set();
#endif
}

void CS_GameConfigSet(void)
{
    Sys->round_mode = 0;
    if (Sys->battle_type == 0) {
        Sys->round_mode = 0;
        Sys->fix_mode = 3;
    }
#ifdef TARGET_PS2
    Sys->easy_continue = CS_Option_Work.quick_continue;
#else
    Sys->easy_continue = 0;
#endif
    Sys->pit_off_flag = CS_Option_Work.exop_pit_on;
    Sys->secret_stage = CS_Option_Work.secret_stage;
    Sys->battle_cnt = 0;
    Sys->nando1 = Sys->nando0;
    Sys->turbo_speed = 0;
    if (Sys->turbo_mode == 1) {
        Sys->turbo_speed = 3;
    }
    if (Sys->turbo_mode == 2) {
        Sys->turbo_speed = 5;
    }
    if (Sys->turbo_mode == 3) {
        Sys->turbo_speed = 6;
    }
    if (Sys->turbo_mode == 4) {
        Sys->turbo_speed = 7;
    }
    Sys->training = 0;
    {
        int i;

        for (i = 0; i < 2; i++) {
            Sys->act_type[i] = 0;
            Sys->guard_type[i] = 0;
            Sys->super_type[i] = 0;
            Sys->life_type[i] = 0;
            Sys->sit_up_type[i] = 0;
        }
        for (i = 0; i < 2; i++) {
            Sys->use_player[i] = UsePlayer[i];
            Sys->col_player[i] = ColPlayer[i];
        }
    }
    if (Sys->cs_mode_flag == HOME_SURVIVAL) {
        Sys->timer_type = 2;
    } else if (Sys->cs_mode_flag == HOME_TRAINING) {
        Sys->timer_type = 3;
    } else {
        Sys->timer_type = CS_Option_Work.timer_level;
    }
}
