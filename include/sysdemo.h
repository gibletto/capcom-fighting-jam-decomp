/* The attract: the title, the logos, the opening movie, the ranking and the computer-played fights. */
#ifndef SYSDEMO_H
#define SYSDEMO_H

#include "model.h"
#include "player.h"
#include "screen.h"
#include "sub0.h"

/* the guard cancel gauge setting chosen for each fighter */
typedef struct {
    unsigned char ctr;    /* 0x0 */
    unsigned char mode;   /* 0x1 */
    unsigned char pl[2];  /* 0x2 */
    unsigned char grv[2]; /* 0x4 */
} GCGRV_WORK;

/* the character select's state */
typedef struct _SELECT_WORK_ {
    unsigned char r_no[4];          /* 0x00 */
    unsigned char pl_r_no[2];       /* 0x04 */
    unsigned char now_sel_no[2];    /* 0x06 */
    unsigned char end_sel_pl;       /* 0x08 */
    unsigned char sel_status;       /* 0x09 */
    unsigned short sel_timer;       /* 0x0A */
    unsigned short free_timer0;     /* 0x0C */
    char cursor_pos[2][2];          /* 0x0E */
    unsigned char sel_end_ck[2];    /* 0x12 */
    unsigned char sel_wait_flag[2]; /* 0x14 */
    char ratio_ratio[2];            /* 0x16 */
    char end_ratio;                 /* 0x18 */
    unsigned char free_timer1[2];   /* 0x19 */
    unsigned char sel_end_status;   /* 0x1B */
    unsigned char keep_sanka_flag;  /* 0x1C */
    char rnd_pl_type[2];            /* 0x1D */
    unsigned char freeDT;           /* 0x1F */
    unsigned char pause_flag;       /* 0x20 */
    unsigned char pause_yesno;      /* 0x21 */
    unsigned char p_r_no[2];        /* 0x22 */
} SELECT_WORK;

/* the pause menu's state */
typedef struct {
    char pause_flag;            /* 0x00 */
    char player;                /* 0x01 */
    unsigned char screen_flag;  /* 0x02 */
    char erase_flag;            /* 0x03 */
    char pad[2];                /* 0x04 */
    char info[2];               /* 0x06 */
    short timer0;               /* 0x08 */
    short timer1;               /* 0x0A */
    char routine_0;             /* 0x0C */
    char routine_1;             /* 0x0D */
    char cursor;                /* 0x0E */
    char cur_y;                 /* 0x0F */
    float win_x;                /* 0x10 */
    float win_y;                /* 0x14 */
    char no_exit_flag;          /* 0x18 */
    char key_config;            /* 0x19 */
    char key_r_no;              /* 0x1A */
    char cmd_list;              /* 0x1B */
    int cmd_r_no;               /* 0x1C */
    short ctr[4];               /* 0x20 */
    char auto_save_flag;        /* 0x28 */
    unsigned char free[23];     /* 0x29 */
} PAUSE_WORK;

/* a controller's switches as the menus read them */
typedef SW_BUFF PSW;

/* the most key words a replay keeps for each side */
#define REPLAY_KEY_MAX 3417

/* a replay's summary, as the replay list shows it */
typedef struct {
    MISC_DATE date;              /* 0x00 */
    unsigned char battle_type;   /* 0x08 */
    unsigned char be_flag;       /* 0x09 */
    unsigned char pl_num[2];     /* 0x0A */
    unsigned char pl_type[2][3]; /* 0x0C */
    char winner;                 /* 0x12 */
    unsigned char groove;        /* 0x13 */
} REPLAY_INFO;

/* the match's settings, for the replay to play back with */
typedef struct {
    unsigned char stage_type;        /* 0x000 */
    char entry_flag;                 /* 0x001 */
    char nando;                      /* 0x002 */
    unsigned char turbo_mode;        /* 0x003 */
    unsigned char pl_mode[2];        /* 0x004 */
    unsigned char pl_col[2][3];      /* 0x006 */
    unsigned char pl_seq[2][3];      /* 0x00C */
    unsigned char dummy12[2][3];     /* 0x012 */
    unsigned short key_max_idx[2];   /* 0x018 */
    unsigned short krnd;             /* 0x01C */
    unsigned short color_data[96];   /* 0x01E */
    char edit_name[6][8];            /* 0x0DE */
    unsigned char damage_level;      /* 0x10E */
    unsigned char exop_gauge;        /* 0x10F */
    unsigned char exop_guard;        /* 0x110 */
    unsigned char exop_gr_guard;     /* 0x111 */
    unsigned char exop_gc;           /* 0x112 */
    char up_data[176];               /* 0x113 */
    char pIID[8];                    /* 0x1C3 */
    char timer_level;                /* 0x1CB */
    char rounds;                     /* 0x1CC */
    unsigned char gauge;             /* 0x1CD */
    unsigned char blocking;          /* 0x1CE */
    unsigned char just_diffence;     /* 0x1CF */
    unsigned char chain_combo;       /* 0x1D0 */
    unsigned char air_chain_combo;   /* 0x1D1 */
    unsigned char sp_combo_cancel;   /* 0x1D2 */
    unsigned char cancel_nml_moves;  /* 0x1D3 */
    unsigned char dash;              /* 0x1D4 */
    unsigned char run;               /* 0x1D5 */
    unsigned char rolling;           /* 0x1D6 */
    unsigned char dodge;             /* 0x1D7 */
    unsigned char counter_attack;    /* 0x1D8 */
    unsigned char counter_movement;  /* 0x1D9 */
    unsigned char air_guard;         /* 0x1DA */
    unsigned char small_jump;        /* 0x1DB */
    unsigned char tactical_recovery; /* 0x1DC */
    unsigned char safe_fall;         /* 0x1DD */
    char handicap[2];                /* 0x1DE */
    unsigned char patch_buff[512];   /* 0x1E0 */
    unsigned char gcgrv_mode[2];     /* 0x3E0 */
    unsigned char free[30];          /* 0x3E2 */
} REPLAY_HEADER;

/* each side's keys, a word for each change of the lever and buttons */
typedef struct {
    unsigned short key_data[2][REPLAY_KEY_MAX]; /* 0x0000 */
} REPLAY_BODY;

/* a replay: its summary, its settings and each side's keys */
typedef struct {
    REPLAY_INFO info;                           /* 0x0000 */
    REPLAY_HEADER hdr;                          /* 0x0014 */
    REPLAY_BODY body;                           /* 0x0414 */
    unsigned char sum_data0;                    /* 0x3978 */
    unsigned char neg_data0;                    /* 0x3979 */
    unsigned char sum_data1;                    /* 0x397A */
    unsigned char neg_data1;                    /* 0x397B */
    unsigned int crc_align;                     /* 0x397C */
} REPLAY_WORK;

/* a controller port's state */
typedef struct {
    char connect;   /* 0x0 */
    char connect1;  /* 0x1 */
    char type;      /* 0x2 */
    char dummy;     /* 0x3 */
} CS_PAD_INFO;

/* a fighter's motion data, and whether it is to be loaded */
typedef struct {
    unsigned int *bin_top;      /* 0x00 */
    unsigned char **bin_bin;    /* 0x04 */
    int mtno;                   /* 0x08 */
    int mtid;                   /* 0x0C */
    unsigned int mtpl;          /* 0x10 */
    char *ram_adrs;             /* 0x14 */
    int req_load;               /* 0x18 */
} PL_MT_WORK;

extern MDLW *wip_mdlw_ptr[4];
extern short vital_total[2];
extern short vital_buff0[2];
extern MDLW *eft_mdlw_ptr[8];
extern MDLW *sel_mdlw_ptr[4];
extern MDLW *bak_mdlw_ptr;
extern void *mdl_load_ptr;
extern void *data_load_ptr;
extern void *arc_load_ptr;
extern unsigned int end_mdlw_top[4];
extern MDLW *end_mdlw_ptr[4];
extern unsigned int wip_mdlw_top[4];
extern unsigned int rnk_mdlw_top[4];
extern MDLW *rnk_mdlw_ptr[4];
extern unsigned int win_mdlw_top[4];
extern MDLW *win_mdlw_ptr[4];
extern unsigned int eft_mdlw_top[8];
extern unsigned int sel_mdlw_top[4];
extern unsigned int pit_mdlw_top[4];
extern MDLW *pit_mdlw_ptr[4];
extern unsigned int bak_mdlw_top;
#ifdef TARGET_PS2
extern MDLW *opt_mdlw_ptr[4];
extern unsigned int opt_mdlw_top[4];
#endif
extern unsigned int mem_tex[512];
extern int set_m_suu[10];
extern void *mdlw_heap_area;
extern void *material_heap_area;
extern void *clay_heap_area;
extern TBL_BIN pl_table_bin[2];
extern SELECT_WORK SelectWork;
extern char stage_type;
extern GCGRV_WORK gcgrv_work;
extern ATCK_TBL *hit_keeper[2];
extern SCREEN_WORK ScreenWork;
extern float sys_obj_prio[8]; /* each obj_prio's depth, nearer for each sprite drawn */
extern char Enemy_seq_work[2][24];
extern PL_MT_WORK pl_mt[2];
extern int SystemSleep;
extern PAUSE_WORK CS_Pause_Work;
extern PSW Psw[4];
extern PSW Csw[4]; /* Psw with the buttons as each player configured them, or a replay's keys */
extern int UsePlayer[2];
extern RANK_WORK RankingWork[3][11]; /* the score, win and survival rankings: ten places and one more */
extern int ColPlayer[2];
extern REPLAY_WORK ReplayWork;
extern CS_PAD_INFO CS_PadInfo[4];
extern int CS_ResetStop;
extern unsigned int SysCAP;
extern unsigned int SysADX;

extern char title_cnt;
#ifndef TARGET_PS2
extern char start_pl_bit;
#endif

void MainDemo(void);
#ifndef TARGET_PS2
void copyright_disp(void); /* the console prints its own, in sysdemo only */
#endif
void GameEntrance(int pl_bit);
void play_demo_work_set(void);

#endif
