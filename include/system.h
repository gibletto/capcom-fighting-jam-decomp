/* The game's state, shared by every scene (Sys). */
#ifndef SYSTEM_H
#define SYSTEM_H

typedef struct SysAllWork {
    char r_no_0;               /* 0x000 */
    char r_no_1;               /* 0x001 */
    char r_no_2;               /* 0x002 */
    char r_no_3;               /* 0x003 */
    char r_no_4;               /* 0x004 */
    char r_no_5;               /* 0x005 */
    char r_no_6;               /* 0x006 */
    char r_no_7;               /* 0x007 */
    short cnt_0;               /* 0x008 */
    short cnt_1;               /* 0x00A */
    short cnt_2;               /* 0x00C */
    short cnt_3;               /* 0x00E */
    short cnt_4;               /* 0x010 */
    short cnt_5;               /* 0x012 */
    short cnt_6;               /* 0x014 */
    short cnt_7;               /* 0x016 */
    int system_timer;          /* 0x018 */
    int game_timer;            /* 0x01C */
    char test_test_flag;       /* 0x020 */
    char pub_flag;             /* 0x021 */
    char no_bgm_flag;          /* 0x022 */
    char loca_flag;            /* 0x023 */
    char stop_flag;            /* 0x024 */
    char sys_dummy25;          /* 0x025 */
    char demo_loop_cnt;        /* 0x026 */
    char next_demo_no;         /* 0x027 */
    int sys_transnum;          /* 0x028 */
    char player_flag;          /* 0x02C */
    char cs_player_flag;       /* 0x02D */
    char no_attend_flag;       /* 0x02E */
    char country_flag;         /* 0x02F */
    char game_status;          /* 0x030 */
    char monitor_type;         /* 0x031 */
    char here_busy_flag;       /* 0x032 */
    char here_r_no;            /* 0x033 */
    char round_vs;             /* 0x034 */
    char round_1p;             /* 0x035 */
    char event_flag;           /* 0x036 */
    char nando0;               /* 0x037 */
    char timer_level;          /* 0x038 */
    char timer_type;           /* 0x039 */
    char damage_level;         /* 0x03A */
    char sound_type;           /* 0x03B */
    char demo_sound;           /* 0x03C */
    char turbo_mode;           /* 0x03D */
    char continue_on;          /* 0x03E */
    char here_disable;         /* 0x03F */
    char bgm_level;            /* 0x040 */
    char se_level;             /* 0x041 */
    char vm_busy_flag;         /* 0x042 */
    char sd_pause_flag;        /* 0x043 */
    char sys_dummy44;          /* 0x044 */
    char continue_timer;       /* 0x045 */
    char cs_mode_flag;         /* 0x046 */
    char adjust_flag;          /* 0x047 */
    short here_timer;          /* 0x048 */
    char auto_drive;           /* 0x04A */
    char auto_check_out;       /* 0x04B */
    char auto_load_ok;         /* 0x04C */
    char replay_status;        /* 0x04D */
    char battle_type;          /* 0x04E */
    char stg_load_flag;        /* 0x04F */
    char bgm_type_1p[2];       /* 0x050 */
    char bgm_type_vs[2];       /* 0x052 */
    char nando1;               /* 0x054 */
    char demo_init_load;       /* 0x055 */
    char sys_dummy56;          /* 0x056 */
    char demo_rank_type;       /* 0x057 */
    char back_load_flag;       /* 0x058 */
    char demo_rank_cnt;        /* 0x059 */
    unsigned char bgm_volume;  /* 0x05A */
    unsigned char se_volume;   /* 0x05B */
    unsigned char reload_flag; /* 0x05C */
    char sys_dummy5e;          /* 0x05D */
    char sys_dummy5f;          /* 0x05E */
    int bonus_timer;           /* 0x060 */
    int bonus_vital;           /* 0x064 */
    int bonus_total;           /* 0x068 */
    char analog_disable;       /* 0x06C */
    char sys_fr6c[147];        /* 0x06D */
    char stage;                /* 0x100 */
    char round;                /* 0x101 */
    char nando;                /* 0x102 */
    char entry_flag;           /* 0x103 */
    char sanka_flag;           /* 0x104 */
    char entry_buff;           /* 0x105 */
    char stage_clr_flag;       /* 0x106 */
    char round_clr_flag;       /* 0x107 */
    char next_ending;          /* 0x108 */
    char ending_type;          /* 0x109 */
    char one_coin_flag;        /* 0x10A */
    char cont_condition;       /* 0x10B */
    short round_timer0;        /* 0x10C */
    short round_timer1;        /* 0x10E */
    char vs_flag;              /* 0x110 */
    char win_player;           /* 0x111 */
    char name_entry_off;       /* 0x112 */
    char pit_y;                /* 0x113 */
    char final_round_flag;     /* 0x114 */
    char first_attack;         /* 0x115 */
    char first_flag;           /* 0x116 */
    char turbo_speed;          /* 0x117 */
    char turbo_flag;           /* 0x118 */
    char turbo_count;          /* 0x119 */
    char turbo_cnt2;           /* 0x11A */
    char akebono_type;         /* 0x11B */
    short akebono_timer;       /* 0x11C */
    char cpu_here_flag;        /* 0x11E */
    char boss_talk_no;         /* 0x11F */
    unsigned int stage_timer;  /* 0x120 */
    char slow_busy_flag;       /* 0x124 */
    char slow_timer0;          /* 0x125 */
    char slow_timer1;          /* 0x126 */
    char slow_timer2;          /* 0x127 */
    char easy_sel_flag;        /* 0x128 */
    char easy_continue;        /* 0x129 */
    char round_mode;           /* 0x12A */
    char fix_mode;             /* 0x12B */
    char act_type[2];          /* 0x12C */
    char guard_type[2];        /* 0x12E */
    char super_type[2];        /* 0x130 */
    char life_type[2];         /* 0x132 */
    char vs_enemy_flag;        /* 0x134 */
    char pause_disable;        /* 0x135 */
    char training;             /* 0x136 */
    char now_bgm;              /* 0x137 */
    char game_dummy38;         /* 0x138 */
    char game_dummy39;         /* 0x139 */
    char pit_off_flag;         /* 0x13A */
    char time_over_flag;       /* 0x13B */
    char draw_game_flag;       /* 0x13C */
    char appear_skip;          /* 0x13D */
    char game_demo_flag;       /* 0x13E */
    char end_pl_id;            /* 0x13F */
    char score_wait;           /* 0x140 */
    char sys_grd_break;        /* 0x141 */
    char wait_appear_flag;     /* 0x142 */
    char ko_status;            /* 0x143 */
    char ko_na_request;        /* 0x144 */
    char complete_cnt;         /* 0x145 */
    char complete_flag;        /* 0x146 */
    char last_enemy;           /* 0x147 */
    char boss_demo_flag;       /* 0x148 */
    char boss_set_flag;        /* 0x149 */
    char sp_com_cnt[2];        /* 0x14A */
    char charisma_cnt[2];      /* 0x14C */
    char counter_ok[2];        /* 0x14E */
    short pl_na_timer;         /* 0x150 */
    char special_req;          /* 0x152 */
    char rebattle_flag;        /* 0x153 */
    char blocking[2];          /* 0x154 */
    char just_def[2];          /* 0x156 */
    char gc_min[2];            /* 0x158 */
    char demo_set_flag;        /* 0x15A */
    int game_play_time;        /* 0x15C */
    char handicap[2];          /* 0x160 */
    char demo_player;          /* 0x162 */
    char battle_cnt;           /* 0x163 */
    int use_player[2];         /* 0x164 */
    int col_player[2];         /* 0x16C */
#ifdef TARGET_PS2
    int secret_open;           /* 0x174; what follows sits 3 bytes later */
#else
    char secret_open;          /* 0x174 */
#endif
    char demo_cut_flag;        /* 0x175 */
    char name_ent_flag;        /* 0x176 */
    char secret_stage;         /* 0x177 */
    char sp_em_cnt[2];         /* 0x178 */
    char sp_kcom_cnt[2];       /* 0x17A */
    char boss_tbl_no;          /* 0x17C */
    char boss_mode_flag;       /* 0x17D */
    char boss_stage;           /* 0x17E */
    char bgm_noreq_flag;       /* 0x17F */
    char sit_up_type[2];       /* 0x180 */
    char finish_status;        /* 0x182 */
#ifdef TARGET_PS2
    char game_free[126];
#else
    char game_free[129];       /* 0x183 */
#endif
} SYS_WORK;

/* Sys->game_status: what the machine is doing, as main_loop_jmp's routines (the first three are CVS2's) */
#define PLAY_INIT 0x20 /* MainInit: the power on */
#define PLAY_DEMO 0x40 /* MainDemo: the attract */
#define PLAY_GAME 0x60 /* MainGame */
#define PLAY_MENU 0x80 /* MainMenu: the main menu and its modes */

/* Sys->cs_mode_flag: the mode chosen on the console's main menu (always HOME_ARCADE in the arcade) */
#define HOME_ARCADE   0
#define HOME_SURVIVAL 1
#define HOME_VERSUS   2
#define HOME_TRAINING 3
#define HOME_REPLAY   4
#define HOME_OPTION   5

extern SYS_WORK SystemWork;
extern SYS_WORK *Sys;
extern char Debug_type;
#define DEBUG_TEST 2 /* Debug_type's bit for the test menu */
extern char Debug_in;
extern char reload_flag;
extern char fog_type;
extern char Pal_turbo;
extern char Pal_flag;
extern char Pal_timer;
extern int bg_type;
extern int OverIntFlag;
extern unsigned int acr_timer;
extern float CS_Adjust_X;
extern float CS_Adjust_Y;

void System_Init(void);
void Main_Loop(void);

typedef struct {
    unsigned short shot1; /* 0x0 */
    unsigned short shot2; /* 0x2 */
    unsigned short shot3; /* 0x4 */
    unsigned short shot4; /* 0x6 */
    unsigned short shot5; /* 0x8 */
    unsigned short shot6; /* 0xA */
    unsigned short shot7; /* 0xC */
    unsigned short shot8; /* 0xE */
} KEY_CONF;

/* the options menu's settings */
typedef struct {
    char nando;                   /* 0x00 */
    char timer_level;             /* 0x01 */
    char damage_level;            /* 0x02 */
    char turbo_mode;              /* 0x03 */
    char gauge;                   /* 0x04 */
    char sound_type;              /* 0x05 */
    char auto_save_flag;          /* 0x06 */
    char purupuru;                /* 0x07 */
    char quick_select;            /* 0x08 */
    char quick_continue;          /* 0x09 */
    char analog_stick;            /* 0x0A */
    char bgm_on;                  /* 0x0B */
    char se_on;                   /* 0x0C */
    char secret_flag;             /* 0x0D */
    char bgm_level;               /* 0x0E */
    char se_level;                /* 0x0F */
    float adjust_x;               /* 0x10 */
    float adjust_y;               /* 0x14 */
    int screen_size;              /* 0x18 */
    char key_cfg_flag;            /* 0x1C */
    char adjust_flag1;            /* 0x1D */
    char adjust_flag2;            /* 0x1E */
    char secret_stage;            /* 0x1F */
    KEY_CONF key_conf[2];         /* 0x20 */
    char round_1p;                /* 0x40 */
    char round_2p;                /* 0x41 */
    char vs_1p;                   /* 0x42 */
    char vs_2p;                   /* 0x43 */
    char exop_gauge1;             /* 0x44 */
    char exop_gauge2;             /* 0x45 */
    char exop_guard1;             /* 0x46 */
    char exop_guard2;             /* 0x47 */
    char exop_gr_guard1;          /* 0x48 */
    char exop_gr_guard2;          /* 0x49 */
    char dummy4a;                 /* 0x4A */
    char dummy4b;                 /* 0x4B */
    char dummy4c;                 /* 0x4C */
    char exop_pit_on;             /* 0x4D */
    char boss_clear_flag;         /* 0x4E */
    char all_survival_clear_flag; /* 0x4F */
    char secret_mode;             /* 0x50 */
    char option_free[47];         /* 0x51 */
} OPTION_WORK;

extern OPTION_WORK CS_Option_Work;

/* the training mode's settings and records */
typedef struct {
    char dummy[8];              /* 0x00 */
    char player[8];             /* 0x08 */
    char option[8];             /* 0x10 */
    char rep_r_no;              /* 0x18 */
    char rep_flag;              /* 0x19 */
    char rep_timer;             /* 0x1A */
    char key_cng_flag;          /* 0x1B */
    short rep_ctr0;             /* 0x1C */
    short rep_ctr1;             /* 0x1E */
    short dm_new[2];            /* 0x20 */
    short dm_total[2];          /* 0x24 */
    short dm_max[2];            /* 0x28 */
    short cmb_max[2];           /* 0x2C */
    char record_flag;           /* 0x30 */
    unsigned char piyo_pnt[2];  /* 0x31 */
    unsigned char piyo_max[2];  /* 0x33 */
    char train_free[10];        /* 0x35 */
} TRAIN_WORK;

extern TRAIN_WORK CS_Train_Work;

#endif
