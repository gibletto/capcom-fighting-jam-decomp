/* The game from the first start to the game over: select, fights, continue and ending in turn. */
#include "adxsub.h"
#include "arcade.h"
#include "continue.h"
#include "ending.h"
#include "game.h"
#include "gameover.h"
#include "main.h"
#include "nando.h"
#include "o_over.h"
#include "o_sub0.h"
#include "pause.h"
#include "player.h"
#include "sel.h"
#include "sound.h"
#include "stg_tbl.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "sysgame.h"
#include "system.h"
#include "work.h"

#define SEQ_MAX 24   /* opponents in a run of the one-player game */
#define GROUP_SIZE 4 /* fighters in a group of group_seq_tbl */
#define GROUP_LAST 4 /* group_seq_tbl's last group */

int select_flag;

static void game_root_init(void);
static void game_root_main(void);
static void initialize(void);
static void select_main(void);
static void game_main(void);
static void continue_main(void);
static void game_over_main(void);
static void ending_main(void);
static void game_exit(void);
static void make_enemy_tbl_sub(PLW *pw);

void MainGame(void)
{
    static void (*main_game_jmp[2])(void) = { game_root_init, game_root_main };

    PlOverMove();
#ifdef TARGET_PS2
    if (!CS_Pause_Work.pause_flag) {
        sw_set();
    }
    if (!CS_SoftResetCheck(1)) {
        main_game_jmp[Sys->r_no_1]();
    }
#else
    sw_set();
    main_game_jmp[Sys->r_no_1]();
    coin_ck();
#endif
}

static void game_root_init(void)
{
    int i;

    CS_ResetStop = 0;
    Sys->r_no_1++;
    Sys->no_attend_flag = 1;
    Sys->demo_init_load = 0;
    load_req_kill();
    memset(&SystemWork.stage, 0, 0x100);
    Work_init_all();
    Sys->pit_y = 4;
    Sys->sanka_flag = Sys->player_flag;
    Sys->demo_loop_cnt = 0;
    Sys->demo_rank_type = 0;
    Sys->demo_rank_cnt = 0;
    CS_GameConfigSet();
    Texture_Init();
    bg_set(0);
    sdStreamStopN();
    sdAllSoundOffN();
    Player_work_init(0);
    Player_work_init(1);
    if (Sys->cs_mode_flag == HOME_TRAINING) Sys->training = 1;
    for (i = 0; i < 2; i++) {
        player_work[i].stage_tbl_type = Rnd() & 7;
        player_work[i].mode_tbl_type = Rnd() & 7;
        player_work[i].cpu_tbl_type = Rnd() & 7;
        if (Sys->player_flag & (1 << i)) to_game_init(&player_work[i]);
    }
    make_enemy_tbl_sub(&player_work[0]);
    make_enemy_tbl_sub(&player_work[1]);
    nando_init();
}

static void game_root_main(void)
{
    static void (*gm_root_m_jmp[7])(void) = {
        initialize, select_main, game_main, continue_main, ending_main, game_over_main, game_exit,
    };

    gm_root_m_jmp[Sys->r_no_2]();
}

static void initialize(void)
{
    Sys->r_no_2 = 1;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->no_attend_flag = 1;
    Sys->name_entry_off = 0;
    Sys->slow_busy_flag = 0;
    Sys->akebono_timer = 0;
    Sys->here_busy_flag = 0;
    Sys->here_r_no = 0;
    Sys->game_play_time = 0;
    Sys->cpu_here_flag = 0;
    Sys->boss_mode_flag = 0;
#ifdef TARGET_PS2
    Sys->reload_flag = 0;
#endif
    stage_type = 0;
    select_flag = 0;
    Work_init_all();
    Texture_Init();
    Sys->pause_disable = 0;
    CS_PauseInit();
    if (Sys->cs_mode_flag == HOME_TRAINING) stage_type = 8;
    if (Sys->cs_mode_flag == HOME_REPLAY) {
        Sys->r_no_2 = 2;
        Replay_play_set();
        Sys->no_attend_flag = 1;
        player_work[0].pl_id = 0;
        player_work[0].pl_flag = 1;
        player_work[1].pl_id = 1;
        player_work[1].pl_flag = 2;
        Sys->sanka_flag = 0;
    }
    if (Sys->cs_mode_flag == HOME_ARCADE) Sys->nando1 = Sys->nando0;
    nando_init();
    bg_set(0);
}

static void select_main(void)
{
    if (!SelectMainMove()) select_flag = 1;
    else select_flag = 0;
}

static void game_main(void)
{
    GameMainMove();
}

static void continue_main(void)
{
    ContinueMainMove();
}

static void game_over_main(void)
{
    GameoverMainMove();
}

static void ending_main(void)
{
    EndingMainMove();
}

static void game_exit(void)
{
    Sys->game_status = PLAY_DEMO;
    Sys->r_no_0 = 1;
    Sys->r_no_1 = 0;
    Sys->r_no_2 = 0;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->cnt_0 = 0;
    Sys->cnt_1 = 0;
    Sys->cnt_2 = 0;
    Sys->cnt_3 = 0;
    Sys->demo_init_load = 0;
    Work_init_all();
    bg_set(0);
}

/* type, or -1 when player pl_id's run already has it. */
static inline char enemy_new_ck(char pl_id, char type)
{
    int i;

    for (i = 0; i < SEQ_MAX; i++) {
        if (type == Enemy_seq_work[pl_id][i]) return -1;
    }
    return type;
}

/* Deals out a player's run of opponents from their route, a group giving one of its fighters not dealt yet. */
static void make_enemy_tbl_sub(PLW *pw)
{
    short i;
    short j;
    char *tbl;
    char type;

    tbl = &enemy_seq_tbl[pw->stage_tbl_type * SEQ_MAX];
    for (i = 0; i < SEQ_MAX; i++) {
        Enemy_seq_work[pw->pl_id][i] = -1;
    }
    for (i = 0; i < SEQ_MAX; i++, tbl++) {
        if (*tbl < 0 || *tbl > GROUP_LAST) {
            Enemy_seq_work[pw->pl_id][i] = *tbl;
        } else {
            type = group_seq_tbl[*tbl * GROUP_SIZE + (Rnd() & 3)];
            if (enemy_new_ck(pw->pl_id, type) < 0) {
                for (j = 0; j < GROUP_SIZE; j++) {
                    type = group_seq_tbl[*tbl * GROUP_SIZE + j];
                    if (enemy_new_ck(pw->pl_id, type) > -1) break;
                }
            }
            Enemy_seq_work[pw->pl_id][i] = type;
        }
    }
}

/* Emptied in jam. */
void BossModeCk(void)
{
}
