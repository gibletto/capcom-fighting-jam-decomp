/* The fighters' work (PLW), the hit work of their attacks and shots, and player.c's routines. */
#ifndef PLAYER_H
#define PLAYER_H

#include "work.h"

/* The characters' numbers (pl_type), each the number of its module (plNN.c). Capcom's numbering is shared with
   CVS2, whose names the characters both games have take. */
#define PL_RYU        0x00
#define PL_CHUN_LI    0x02
#define PL_GUILE      0x03
#define PL_ZANGIEF    0x04
#define PL_BISON      0x0A /* M. Bison */
#define PL_SAKURA     0x0B
#define PL_HAUZER     0x10
#define PL_HYDRON     0x11
#define PL_GUY        0x12
#define PL_ROSE       0x13
#define PL_KARIN      0x14
#define PL_PYRON      0x15 /* a boss */
#define PL_DEMITRI    0x16
#define PL_ANAKARIS   0x18
#define PL_JEDAH      0x19
#define PL_ALEX       0x1A
#define PL_URIEN      0x1B
#define PL_LEO        0x1C
#define PL_KENJI      0x1D /* Mukuro in Japan */
#define PL_FELICIA    0x1F
#define PL_INGRID     0x22
#define PL_YUN        0x2C
#define PL_SHIN_GOUKI 0x2D /* Shin Akuma, a boss */
#define PL_MAX        48   /* the size of the tables by pl_type */

typedef struct {
    short atari_dx; /* 0x0 */
    short atari_dy; /* 0x2 */
    short atari_lx; /* 0x4 */
    short atari_ly; /* 0x6 */
} HIT_RANGE;

typedef struct {
    short atari_dx;         /* 0x00 */
    short atari_dy;         /* 0x02 */
    short atari_lx;         /* 0x04 */
    short atari_ly;         /* 0x06 */
    unsigned char atck_pow; /* 0x08 */
    char hit_back;          /* 0x09 */
    char atck_vec;          /* 0x0A */
    char atck_dir;          /* 0x0B */
    char piyo_pnt;          /* 0x0C */
    char dmg_kind;          /* 0x0D */
    unsigned char atck_typ; /* 0x0E */
    char sound_No;          /* 0x0F */
    char hs_kind;           /* 0x10 */
    char sp_point;          /* 0x11 */
    char kzri_flg;          /* 0x12 */
    char waz_kind;          /* 0x13 */
    char hmk_kind;          /* 0x14 */
    char grd_kind;          /* 0x15 */
    char blk_kind;          /* 0x16 */
    char down_esc;          /* 0x17 */
    char air_grd_dis;       /* 0x18 */
    char aerial_time;       /* 0x19 */
    char grd_pnt;           /* 0x1A */
    char quake_kind;        /* 0x1B */
    char sleep_pnt;         /* 0x1C */
    char slow_type;         /* 0x1D */
    char snk_cancel;        /* 0x1E */
    char max_combo;         /* 0x1F */
} ATCK_TBL;

/* ATCK_TBL waz_kind */
#define WAZA_NORMAL  0 /* a normal attack */
#define WAZA_SPECIAL 1 /* a special move */
#define WAZA_SUPER   2 /* a super combo */
#define WAZA_NODEATH 3 /* a special move that can't KO */
#define WAZA_SUPER2  5 /* a super combo of the other kind, taken as WAZA_SUPER */

/* PLW gauge_type moved up by one, the way the switches over it count: -1, no gauge, is case 0 */
#define GAUGE(type) ((type) + 1)

typedef struct {
    unsigned char head;   /* 0x0 */
    unsigned char body;   /* 0x1 */
    unsigned char foot;   /* 0x2 */
    unsigned char oshi;   /* 0x3 */
    unsigned char catch;  /* 0x4 */
    unsigned char dummy1; /* 0x5 */
    unsigned char dummy2; /* 0x6 */
    unsigned char dummy3; /* 0x7 */
} PAT_TBL;

typedef struct _hit_work_struct_ {
    char be_flag;                                 /* 0x000 */
    char pl_type;                                 /* 0x001 */
    char in_screen;                               /* 0x002 */
    unsigned char chain_no;                       /* 0x003 */
    char routine_0;                               /* 0x004 */
    char routine_1;                               /* 0x005 */
    char routine_2;                               /* 0x006 */
    char routine_3;                               /* 0x007 */
    struct _hit_work_struct_ *work_prev;          /* 0x008 */
    struct _hit_work_struct_ *work_next;          /* 0x00C */
    void (*jmp_addr)(struct _hit_work_struct_ *); /* 0x010 */
    struct _hit_work_struct_ *work_address;       /* 0x014 */
    struct _hit_work_struct_ *master_add;         /* 0x018 */
    short timer0;                                 /* 0x01C */
    short timer1;                                 /* 0x01E */
    char type;                                    /* 0x020 */
    unsigned char type0;                          /* 0x021 */
    char dir;                                     /* 0x022 */
    char id;                                      /* 0x023 */
    char obj_prio;                                /* 0x024 */
    char pl_color;                                /* 0x025 */
    char src_mode;                                /* 0x026 */
    char dst_mode;                                /* 0x027 */
    unsigned int draw_type;                       /* 0x028 */
    void *obj;                                    /* 0x02C */
    Vec3 pos;                                     /* 0x030 */
    POSITION disp_pos;                            /* 0x03C */
    Vec3 scale;                                   /* 0x048 */
    Vec3 speed;                                   /* 0x054 */
    ARGB argb;                                    /* 0x060 */
    Vec3 alpha;                                   /* 0x070 */
    Vec3 ang;                                     /* 0x07C */
    short model_id;                               /* 0x088 */
    char cam_no;                                  /* 0x08A */
    char prio_level;                              /* 0x08B */
    char pl_no;                                   /* 0x08C */
    char trans_type;                              /* 0x08D */
    unsigned char square_flag;                    /* 0x08E */
    unsigned char utimer;                         /* 0x08F */
    int rate_x;                                   /* 0x090 */
    int rate_y;                                   /* 0x094 */
    int rate_gx;                                  /* 0x098 */
    int rate_gy;                                  /* 0x09C */
    TBL_BIN *table_bin;                           /* 0x0A0 */
    char chr_dir;                                 /* 0x0A4 */
    char color_flag;                              /* 0x0A5 */
    short obj_color;                              /* 0x0A6 */
    unsigned char range_u;                        /* 0x0A8 */
    unsigned char range_d;                        /* 0x0A9 */
    unsigned char range_l;                        /* 0x0AA */
    unsigned char range_r;                        /* 0x0AB */
    unsigned short turnang;                       /* 0x0AC */
    char vtnum;                                   /* 0x0AE */
    char atari_flag;                              /* 0x0AF */
    TRANS trans;                                  /* 0x0B0 */
    CODE_TBL *code_ptr;                           /* 0x0B8 */
    MTX *target_matrix;                           /* 0x0BC */
    MTX mat;                                      /* 0x0C0 */
    float u;                                      /* 0x100 */
    float v;                                      /* 0x104 */
    float w;                                      /* 0x108 */
    float h;                                      /* 0x10C */
    char comn_free[48];                           /* 0x110 */
    unsigned char muteki_flag;                    /* 0x140 */
    char muteki_timer;                            /* 0x141 */
    unsigned char atck_level;                     /* 0x142 */
    unsigned char atari_ok_bit;                   /* 0x143 */
    short damage_new;                             /* 0x144 */
    short damage_old;                             /* 0x146 */
    short damage_max;                             /* 0x148 */
    char shell_no_death;                          /* 0x14A */
    char poison_dm_flag;                          /* 0x14B */
    unsigned char no_hit_flag;                    /* 0x14C */
    char hs_timer;                                /* 0x14D */
    char hs_timer2;                               /* 0x14E */
    char hit_muteki_timer;                        /* 0x14F */
    char fire_hadou_flag;                         /* 0x150 */
    char reflect_flag;                            /* 0x151 */
    char pl_catch_prio;                           /* 0x152 */
    char hit_flag;                                /* 0x153 */
    char ros_ref_ok;                              /* 0x154 */
    char uri_ref_ok;                              /* 0x155 */
    char ana_ref_ok;                              /* 0x156 */
    char jump_flag;                               /* 0x157 */
    char old_jump_flag;                           /* 0x158 */
    char sjump_flag;                              /* 0x159 */
    short oricom_flag;                            /* 0x15A */
    char shl_hit_flag;                            /* 0x15C */
    char oiuchi_flag;                             /* 0x15D */
    char catch_flag;                              /* 0x15E */
    char counter_flag;                            /* 0x15F */
    HIT_RANGE *head_tbl_ptr;                      /* 0x160 */
    HIT_RANGE *body_tbl_ptr;                      /* 0x164 */
    HIT_RANGE *foot_tbl_ptr;                      /* 0x168 */
    HIT_RANGE *oshi_tbl_ptr;                      /* 0x16C */
    ATCK_TBL *atck_tbl_ptr;                       /* 0x170 */
    PAT_TBL *pat_tbl_top;                         /* 0x174 */
    PAT_TBL *pat_tbl_ptr;                         /* 0x178 */
    char caesar_flag;                             /* 0x17C */
    char ex_chain_flag;                           /* 0x17D */
    char free3e;                                  /* 0x17E */
    unsigned char free3f;                         /* 0x17F */
} HITW;

typedef struct {
    char pl_check_no;          /* 0x0 */
    char pl_check_ptr;         /* 0x1 */
    char pl_check_dir;         /* 0x2 */
    char pl_check_timer;       /* 0x3 */
    char pl_sw_flag;           /* 0x4 */
    unsigned char pl_check_ok; /* 0x5 */
    short pl_check_cnt;        /* 0x6 */
} COM_WORK;

typedef struct {
    int v_rate_x;  /* 0x00 */
    int v_rate_y;  /* 0x04 */
    int v_rate_gx; /* 0x08 */
    int v_rate_gy; /* 0x0C */
    int f_rate_x;  /* 0x10 */
    int f_rate_y;  /* 0x14 */
    int f_rate_gx; /* 0x18 */
    int f_rate_gy; /* 0x1C */
    int b_rate_x;  /* 0x20 */
    int b_rate_y;  /* 0x24 */
    int b_rate_gx; /* 0x28 */
    int b_rate_gy; /* 0x2C */
} JUMP_RATE;

typedef struct {
    int front; /* 0x0 */
    int back;  /* 0x4 */
} WALK_RATE;

typedef struct {
    int f_rate_x;  /* 0x00 */
    int f_rate_y;  /* 0x04 */
    int f_rate_gx; /* 0x08 */
    int f_rate_gy; /* 0x0C */
    int b_rate_x;  /* 0x10 */
    int b_rate_y;  /* 0x14 */
    int b_rate_gx; /* 0x18 */
    int b_rate_gy; /* 0x1C */
} DASH_RATE;

typedef struct {
    int rate_x; /* 0x0 */
} RUN_RATE;

typedef struct {
    unsigned int *pl_char_tbl;  /* 0x00 */
    unsigned int *pl_char_dam;  /* 0x04 */
    unsigned int *pl_char_atck; /* 0x08 */
    unsigned int *pl_char_nml;  /* 0x0C */
} CHAR_TBL;

typedef struct {
    char zip0; /* 0x0 */
    char zip1; /* 0x1 */
    char zip2; /* 0x2 */
    char zip3; /* 0x3 */
} ZIP_ADRS;

typedef struct {
    unsigned short hit_0; /* 0x00 */
    unsigned short hit_1; /* 0x02 */
    unsigned short hit_2; /* 0x04 */
    unsigned short hit_3; /* 0x06 */
    unsigned short hit_4; /* 0x08 */
    unsigned short hit_5; /* 0x0A */
    unsigned short hit_6; /* 0x0C */
    unsigned short hit_7; /* 0x0E */
} HIT_TBL_ADD;

typedef struct {
    unsigned char hit_vital;     /* 0x00 */
    unsigned char hit_hosei_A;   /* 0x01 */
    unsigned char hit_hosei_B;   /* 0x02 */
    unsigned char hit_dm_type;   /* 0x03 */
    unsigned char hit_atck_kind; /* 0x04 */
    unsigned char hit_dm_kind;   /* 0x05 */
    unsigned char hit_piyo;      /* 0x06 */
    unsigned char hit_stop;      /* 0x07 */
    unsigned char hit_sand;      /* 0x08 */
    unsigned char hit_sleep;     /* 0x09 */
    unsigned char hit_vector;    /* 0x0A */
    unsigned char hit_power;     /* 0x0B */
    unsigned char hit_range;     /* 0x0C */
    unsigned char hit_mark;      /* 0x0D */
    unsigned char hit_score;     /* 0x0E */
    unsigned char hit_sound;     /* 0x0F */
    unsigned char hit_shc;       /* 0x10 */
    unsigned char hit_jug_pts;   /* 0x11 */
    unsigned short hit_hit0;     /* 0x12 */
    unsigned short hit_hit1;     /* 0x14 */
    unsigned char hit_etc;       /* 0x16 */
    unsigned char hit_eff;       /* 0x17 */
    unsigned char hit_guard;     /* 0x18 */
    unsigned char hit_gegon;     /* 0x19 */
    unsigned short hit_muteki;   /* 0x1A */
    unsigned short hit_ons_pts;  /* 0x1C */
    unsigned short hit_dummy1e;  /* 0x1E */
} HIT_TBL;

typedef struct {
    unsigned short new;          /* 0x00 */
    unsigned short old;          /* 0x02 */
    unsigned short on;           /* 0x04 */
    unsigned short off;          /* 0x06 */
    unsigned short a_r;          /* 0x08 */
    unsigned short a_l;          /* 0x0A */
    short a_x;                   /* 0x0C */
    short a_y;                   /* 0x0E */
    unsigned short repeat;       /* 0x10 */
    unsigned short repeat_count; /* 0x12 */
} SW_BUFF;

typedef struct {
    unsigned short new; /* 0x0 */
    unsigned short old; /* 0x2 */
    unsigned short on;  /* 0x4 */
    unsigned short on1; /* 0x6 */
    unsigned short off; /* 0x8 */
    unsigned short trg; /* 0xA */
} PL_SW;

typedef struct _RANK_WORK_ {
    char pl_type[4];   /* 0x00 */
    char rankin;       /* 0x04 */
    char groove;       /* 0x05 */
    char wins;         /* 0x06 */
    char ending;       /* 0x07 */
    char name[4];      /* 0x08 */
    int score;         /* 0x0C */
    int play_time;     /* 0x10 */
    int default_flag;  /* 0x14 */
    short sv_wins;     /* 0x18 */
    short gc_grv_flag; /* 0x1A */
    int rank_free1C;   /* 0x1C */
} RANK_WORK;

/* RANK_WORK name: letters by number, A to Z from 0; NAME_SPACE is the blank */
#define NAME_SPACE 60

/* the start of a character's bin_hit: each table's offset from it */
typedef struct {
    unsigned int tbl_zip_tbl;            /* 0x00 */
    unsigned int tbl_pat_tbl;            /* 0x04 */
    unsigned int tbl_hit_tbl;            /* 0x08 */
    unsigned int tbl_atck_tbl;           /* 0x0C */
    unsigned int tbl_nage_tbl;           /* 0x10 */
    unsigned int tbl_mark_tbl;           /* 0x14 */
    unsigned int tbl_fire_tbl;           /* 0x18 */
    unsigned int tbl_pshl_kind_tbl;      /* 0x1C */
    unsigned int tbl_pl_free_tbl;        /* 0x20 */
    unsigned int tbl_test_pshl_kind_tbl; /* 0x24 */
} HIT_TBL_TBL;

/* the hit table's offsets of the hit ranges and attacks, from the start of bin_hit */
typedef struct {
    unsigned int head_tbl; /* 0x00 */
    unsigned int body_tbl; /* 0x04 */
    unsigned int foot_tbl; /* 0x08 */
    unsigned int oshi_tbl; /* 0x0C */
    unsigned int atck_tbl; /* 0x10 */
} HIT_DATA_TBL;

typedef struct _PlayerWork_ {
    char be_flag;                            /* 0x000 */
    char pl_type;                            /* 0x001 */
    char in_screen;                          /* 0x002 */
    unsigned char chain_no;                  /* 0x003 */
    char routine_0;                          /* 0x004 */
    char routine_1;                          /* 0x005 */
    char routine_2;                          /* 0x006 */
    char routine_3;                          /* 0x007 */
    struct _PlayerWork_ *work_prev;          /* 0x008 */
    struct _PlayerWork_ *work_next;          /* 0x00C */
    void (*jmp_addr)(struct _PlayerWork_ *); /* 0x010 */
    struct _PlayerWork_ *work_address;       /* 0x014 */
    struct _PlayerWork_ *master_add;         /* 0x018 */
    short timer0;                            /* 0x01C */
    short timer1;                            /* 0x01E */
    char type;                               /* 0x020 */
    unsigned char type0;                     /* 0x021 */
    char dir;                                /* 0x022 */
    char id;                                 /* 0x023 */
    char obj_prio;                           /* 0x024 */
    char pl_color;                           /* 0x025 */
    char src_mode;                           /* 0x026 */
    char dst_mode;                           /* 0x027 */
    unsigned int draw_type;                  /* 0x028 */
    void *obj;                               /* 0x02C */
    Vec3 pos;                                /* 0x030 */
    POSITION disp_pos;                       /* 0x03C */
    Vec3 scale;                              /* 0x048 */
    Vec3 speed;                              /* 0x054 */
    ARGB argb;                               /* 0x060 */
    Vec3 alpha;                              /* 0x070 */
    Vec3 ang;                                /* 0x07C */
    short model_id;                          /* 0x088 */
    char cam_no;                             /* 0x08A */
    char prio_level;                         /* 0x08B */
    char pl_no;                              /* 0x08C */
    char trans_type;                         /* 0x08D */
    unsigned char square_flag;               /* 0x08E */
    unsigned char utimer;                    /* 0x08F */
    int rate_x;                              /* 0x090 */
    int rate_y;                              /* 0x094 */
    int rate_gx;                             /* 0x098 */
    int rate_gy;                             /* 0x09C */
    TBL_BIN *table_bin;                      /* 0x0A0 */
    char chr_dir;                            /* 0x0A4 */
    char color_flag;                         /* 0x0A5 */
    short obj_color;                         /* 0x0A6 */
    unsigned char range_u;                   /* 0x0A8 */
    unsigned char range_d;                   /* 0x0A9 */
    unsigned char range_l;                   /* 0x0AA */
    unsigned char range_r;                   /* 0x0AB */
    unsigned short turnang;                  /* 0x0AC */
    char vtnum;                              /* 0x0AE */
    char atari_flag;                         /* 0x0AF */
    TRANS trans;                             /* 0x0B0 */
    CODE_TBL *code_ptr;                      /* 0x0B8 */
    MTX *target_matrix;                      /* 0x0BC */
    MTX mat;                                 /* 0x0C0 */
    float u;                                 /* 0x100 */
    float v;                                 /* 0x104 */
    float w;                                 /* 0x108 */
    float h;                                 /* 0x10C */
    char comn_free[48];                      /* 0x110 */
    unsigned char muteki_flag;               /* 0x140 */
    char muteki_timer;                       /* 0x141 */
    unsigned char atck_level;                /* 0x142 */
    unsigned char atari_ok_bit;              /* 0x143 */
    short damage_new;                        /* 0x144 */
    short damage_old;                        /* 0x146 */
    short damage_max;                        /* 0x148 */
    char shell_no_death;                     /* 0x14A */
    char poison_dm_flag;                     /* 0x14B */
    unsigned char no_hit_flag;               /* 0x14C */
    char hs_timer;                           /* 0x14D */
    char hs_timer2;                          /* 0x14E */
    char hit_muteki_timer;                   /* 0x14F */
    char fire_hadou_flag;                    /* 0x150 */
    char reflect_flag;                       /* 0x151 */
    char pl_catch_prio;                      /* 0x152 */
    char hit_flag;                           /* 0x153 */
    char ros_ref_ok;                         /* 0x154 */
    char uri_ref_ok;                         /* 0x155 */
    char ana_ref_ok;                         /* 0x156 */
    char jump_flag;                          /* 0x157 */
    char old_jump_flag;                      /* 0x158 */
    char sjump_flag;                         /* 0x159 */
    short oricom_flag;                       /* 0x15A */
    char shl_hit_flag;                       /* 0x15C */
    char oiuchi_flag;                        /* 0x15D */
    char catch_flag;                         /* 0x15E */
    char counter_flag;                       /* 0x15F */
    HIT_RANGE *head_tbl_ptr;                 /* 0x160 */
    HIT_RANGE *body_tbl_ptr;                 /* 0x164 */
    HIT_RANGE *foot_tbl_ptr;                 /* 0x168 */
    HIT_RANGE *oshi_tbl_ptr;                 /* 0x16C */
    ATCK_TBL *atck_tbl_ptr;                  /* 0x170 */
    PAT_TBL *pat_tbl_top;                    /* 0x174 */
    PAT_TBL *pat_tbl_ptr;                    /* 0x178 */
    char caesar_flag;                        /* 0x17C */
    char ex_chain_flag;                      /* 0x17D */
    char free3e;                             /* 0x17E */
    unsigned char free3f;                    /* 0x17F */
    char win_flag;                           /* 0x180 */
    unsigned char pl_tech_flag;              /* 0x181 */
    char shl_hit_dm;                         /* 0x182 */
    unsigned char tobi_dm_cnt;               /* 0x183 */
    unsigned char dm_dm_cnt;                 /* 0x184 */
    unsigned char shock;                     /* 0x185 */
    unsigned char damage_r_no;               /* 0x186 */
    char damage_type;                        /* 0x187 */
    unsigned char damage_back;               /* 0x188 */
    unsigned char damage_pow;                /* 0x189 */
    unsigned char damage_status;             /* 0x18A */
    unsigned char damage_vec;                /* 0x18B */
    char piyo_dis_flag;                      /* 0x18C */
    unsigned char dm_chr_dir_fix;            /* 0x18D */
    unsigned char guard_buff;                /* 0x18E */
    unsigned char catch_dm_flag;             /* 0x18F */
    unsigned char no_catch_cnt;              /* 0x190 */
    unsigned char combo_max_cnt;             /* 0x191 */
    unsigned char pl_damage_flag;            /* 0x192 */
    unsigned char no_hit_back;               /* 0x193 */
    unsigned char pl_special_req;            /* 0x194 */
    unsigned char pl_dm_status;              /* 0x195 */
    unsigned char blade_use;                 /* 0x196 */
    unsigned char pl_guard_req;              /* 0x197 */
    unsigned char sit_grd_req;               /* 0x198 */
    unsigned char pl_sake_flag;              /* 0x199 */
    unsigned char pl_piyo_flag;              /* 0x19A */
    unsigned char pl_oshi_flag;              /* 0x19B */
    unsigned char pl_oshi_prio;              /* 0x19C */
    unsigned char hit_type;                  /* 0x19D */
    unsigned short pl_piyo_pnt;              /* 0x19E */
    unsigned char hit_back_req;              /* 0x1A0 */
    char grd_disable;                        /* 0x1A1 */
    char j_grd_disable;                      /* 0x1A2 */
    char cancel_cnt;                         /* 0x1A3 */
    unsigned char reversal_flag;             /* 0x1A4 */
    unsigned char reversal_ok;               /* 0x1A5 */
    unsigned char pl_kabe_flag;              /* 0x1A6 */
    unsigned char pl_sex_flag;               /* 0x1A7 */
    char nage_status;                        /* 0x1A8 */
    unsigned char pl_nando;                  /* 0x1A9 */
    char ukemi_disable;                      /* 0x1AA */
    unsigned char pl_touroku_flag;           /* 0x1AB */
    unsigned char fdash_flag;                /* 0x1AC */
    unsigned char bdash_flag;                /* 0x1AD */
    unsigned char chain_flag;                /* 0x1AE */
    unsigned char pl_atck_flag;              /* 0x1AF */
    char sp_ok_flag;                         /* 0x1B0 */
    unsigned char out_range_flag;            /* 0x1B1 */
    unsigned char scr_stop_req;              /* 0x1B2 */
    char hit_back_timer;                     /* 0x1B3 */
    unsigned char pl_appear_end;             /* 0x1B4 */
    unsigned char pl_rensya_flag;            /* 0x1B5 */
    unsigned char pl_chr_dir;                /* 0x1B6 */
    unsigned char pl_stand_flag;             /* 0x1B7 */
    unsigned char pl_dm_cnt;                 /* 0x1B8 */
    unsigned char nage_no_P;                 /* 0x1B9 */
    unsigned char nage_no_K;                 /* 0x1BA */
    unsigned char nage_no_AP;                /* 0x1BB */
    unsigned char nage_no_AK;                /* 0x1BC */
    char block_f_timer;                      /* 0x1BD */
    char block_d_timer;                      /* 0x1BE */
    char block_j_timer;                      /* 0x1BF */
    char block_f_disable;                    /* 0x1C0 */
    char block_d_disable;                    /* 0x1C1 */
    char block_j_disable;                    /* 0x1C2 */
    char block_f_ext;                        /* 0x1C3 */
    char block_d_ext;                        /* 0x1C4 */
    char block_j_ext;                        /* 0x1C5 */
    unsigned char pl_game_type;              /* 0x1C6 */
    char catch_prio_keep;                    /* 0x1C7 */
    unsigned char pl_sleep_flag;             /* 0x1C8 */
    unsigned char grd_cancel_flag;           /* 0x1C9 */
    unsigned char pl_shl_cnt;                /* 0x1CA */
    unsigned char pl_ism_flag;               /* 0x1CB */
    char air_guard_flag;                     /* 0x1CC */
    unsigned char esc_cancel_cnt;            /* 0x1CD */
    char aerial_timer;                       /* 0x1CE */
    char keep_r_no1;                         /* 0x1CF */
    char keep_r_no2;                         /* 0x1D0 */
    char keep_r_no3;                         /* 0x1D1 */
    unsigned char pl_down_flag;              /* 0x1D2 */
    unsigned char hit_back_flag;             /* 0x1D3 */
    char pl_blk_flag;                        /* 0x1D4 */
    unsigned char win_pause_no;              /* 0x1D5 */
    char sp_cancel_cnt;                      /* 0x1D6 */
    char pl_yure_timer;                      /* 0x1D7 */
    char sp_gauge_ptr;                       /* 0x1D8 */
    char run_dash_flag;                      /* 0x1D9 */
    char down_esc_flag;                      /* 0x1DA */
    char down_delay_flag;                    /* 0x1DB */
    char roll_flag;                          /* 0x1DC */
    char gauge_type;                         /* 0x1DD */
    char chain_combo_flag;                   /* 0x1DE */
    char blocking_flag;                      /* 0x1DF */
    int tblno;                               /* 0x1E0 */
    unsigned int pl_work;                    /* 0x1E4 */
    unsigned short head_dist;                /* 0x1E8 */
    unsigned short body_dist;                /* 0x1EA */
    unsigned short foot_dist;                /* 0x1EC */
    short oricom_timer;                      /* 0x1EE */
    char super_cancel_flag;                  /* 0x1F0 */
    char gc_atck_flag;                       /* 0x1F1 */
    char gc_roll_flag;                       /* 0x1F2 */
    char air_chain_flag;                     /* 0x1F3 */
    char sp_chain_flag;                      /* 0x1F4 */
    char yusen_flag;                         /* 0x1F5 */
    char no_piyo_flag;                       /* 0x1F6 */
    unsigned char pl_dead_vc;                /* 0x1F7 */
    unsigned char atck_status;               /* 0x1F8 */
    unsigned char atck_kind;                 /* 0x1F9 */
    char counter_req;                        /* 0x1FA */
    char win_cancel_timer;                   /* 0x1FB */
    short timer;                             /* 0x1FC */
    unsigned short pl_chr_prio;              /* 0x1FE */
    unsigned short pl_sp_kind;               /* 0x200 */
    short em_target_dist;                    /* 0x202 */
    unsigned short chain_sw_buff;            /* 0x204 */
    unsigned short atck_lever;               /* 0x206 */
    short power_up_flag;                     /* 0x208 */
    short pl_piyo_ctr;                       /* 0x20A */
    short pl_yure_x;                         /* 0x20C */
    short land_pos;                          /* 0x20E */
    unsigned short chrno;                    /* 0x210 */
    char pl_dead_vc_time;                    /* 0x212 */
    char down_esc_disable;                   /* 0x213 */
    short hit_mark_x0;                       /* 0x214 */
    short hit_mark_x1;                       /* 0x216 */
    short hit_mark_y0;                       /* 0x218 */
    short hit_mark_y1;                       /* 0x21A */
    unsigned short head_x0;                  /* 0x21C */
    unsigned short head_y0;                  /* 0x21E */
    unsigned short head_x1;                  /* 0x220 */
    unsigned short head_y1;                  /* 0x222 */
    unsigned short body_x0;                  /* 0x224 */
    unsigned short body_y0;                  /* 0x226 */
    unsigned short body_x1;                  /* 0x228 */
    unsigned short body_y1;                  /* 0x22A */
    unsigned short foot_x0;                  /* 0x22C */
    unsigned short foot_y0;                  /* 0x22E */
    unsigned short foot_x1;                  /* 0x230 */
    unsigned short foot_y1;                  /* 0x232 */
    unsigned char o_s1_dir;                  /* 0x234 */
    unsigned char o_s1_lev;                  /* 0x235 */
    char chain_disable;                      /* 0x236 */
    char ori_cancel_disable;                 /* 0x237 */
    unsigned char s1_lev;                    /* 0x238 */
    unsigned char o_r_lev;                   /* 0x239 */
    unsigned char o_l_lev;                   /* 0x23A */
    unsigned char o_gc_jump_lev;             /* 0x23B */
    unsigned char r_lev;                     /* 0x23C */
    unsigned char l_lev;                     /* 0x23D */
    unsigned char gc_jump_lev;               /* 0x23E */
    unsigned char s1_dir;                    /* 0x23F */
    unsigned char gc_LL_flag;                /* 0x240 */
    unsigned char gc_MM_flag;                /* 0x241 */
    unsigned char gc_HH_flag;                /* 0x242 */
    unsigned char gc_PPP_flag;               /* 0x243 */
    char blocking_now;                       /* 0x244 */
    char ori_muteki_timer;                   /* 0x245 */
    unsigned char grd_disable_flag;          /* 0x246 */
    char gc_1st;                             /* 0x247 */
    char sp_gauge_time;                      /* 0x248 */
    char catch_out_flag;                     /* 0x249 */
    char block_extra;                        /* 0x24A */
    char atemi_req;                          /* 0x24B */
    short grd_hit_mark_x;                    /* 0x24C */
    short grd_hit_mark_y;                    /* 0x24E */
    short sp_gauge;                          /* 0x250 */
    char small_jump_flag;                    /* 0x252 */
    unsigned char atemi_disable;             /* 0x253 */
    unsigned short gc_kind_keep;             /* 0x254 */
    unsigned char gc_lev_keep;               /* 0x256 */
    unsigned char gc_Prv_flag;               /* 0x257 */
    short s0_x;                              /* 0x258 */
    short s0_y;                              /* 0x25A */
    unsigned short s0_ang;                   /* 0x25C */
    unsigned short s0_pow;                   /* 0x25E */
    unsigned short s1_ang;                   /* 0x260 */
    unsigned short s1_pow;                   /* 0x262 */
    unsigned short r_pow;                    /* 0x264 */
    unsigned short l_pow;                    /* 0x266 */
    short jatck_shot;                        /* 0x268 */
    short pl_sleep_timer;                    /* 0x26A */
    char j_fdash_flag;                       /* 0x26C */
    char j_bdash_flag;                       /* 0x26D */
    char down_trans_flag;                    /* 0x26E */
    char down_trans_r_no;                    /* 0x26F */
    char leap_atck_flag;                     /* 0x270 */
    char ori_sp_ok_flag;                     /* 0x271 */
    char rapid_same;                         /* 0x272 */
    char pl_sd_flag;                         /* 0x273 */
    short sd_dm_timer;                       /* 0x274 */
    char sd_r_no0;                           /* 0x276 */
    char sd_r_no1;                           /* 0x277 */
    char high_jump_flag;                     /* 0x278 */
    char d_atck_ok;                          /* 0x279 */
    char jump_2nd_flag;                      /* 0x27A */
    char jump_2nd_ok;                        /* 0x27B */
    unsigned short pl_piyo_max;              /* 0x27C */
    unsigned char super_cancel_disable;      /* 0x27E */
    unsigned char level_up_dis_time;         /* 0x27F */
    COM_WORK sys_com_work[13];               /* 0x280 */
    COM_WORK command_work[24];               /* 0x2E8 */
    unsigned short kaiten;                   /* 0x3A8 */
    JUMP_RATE *jp_rate_ptr;                  /* 0x3AC */
    WALK_RATE *walk_rate_ptr;                /* 0x3B0 */
    DASH_RATE *dash_rate_ptr;                /* 0x3B4 */
    WALK_RATE *escape_rate_ptr;              /* 0x3B8 */
    RUN_RATE *run_rate_ptr;                  /* 0x3BC */
    ATCK_TBL *hit_adrs_buff;                 /* 0x3C0 */
    unsigned int *hit_pl_buff;               /* 0x3C4 */
    CHAR_TBL *char_tbl;                      /* 0x3C8 */
    ZIP_ADRS *zip_adrs;                      /* 0x3CC */
    ZIP_ADRS *zip_adrs_top;                  /* 0x3D0 */
    HITW *pl_shl_adrs;                       /* 0x3D4 */
    struct _PlayerWork_ *vs_player;          /* 0x3D8 */
    HIT_TBL_ADD *hit_tbl_add;                /* 0x3DC */
    HIT_TBL *hit_tbl_ptr;                    /* 0x3E0 */
    HIT_RANGE *hit_range;                    /* 0x3E4 */
    unsigned char local_work[128];           /* 0x3E8 */
    unsigned char YOBI_WORK[10];             /* 0x468 */
    unsigned char em_routine_0;              /* 0x472 */
    unsigned char em_routine_1;              /* 0x473 */
    unsigned char em_routine_2;              /* 0x474 */
    unsigned char em_routine_3;              /* 0x475 */
    unsigned char em_status;                 /* 0x476 */
    unsigned char em_level;                  /* 0x477 */
    unsigned short em_tbl_status;            /* 0x478 */
    unsigned short em_read_buff0;            /* 0x47A */
    unsigned short em_read_buff2;            /* 0x47C */
    unsigned short em_read_buff4;            /* 0x47E */
    unsigned short em_read_buff6;            /* 0x480 */
    unsigned char em_atck_req;               /* 0x482 */
    unsigned char em_dir;                    /* 0x483 */
    unsigned char em_comb_req;               /* 0x484 */
    unsigned char em_oni_flag;               /* 0x485 */
    unsigned char em_atemi_flag;             /* 0x486 */
    unsigned char em_if_cnt;                 /* 0x487 */
    unsigned char em_no_guard;               /* 0x488 */
    unsigned char em_eye_flag;               /* 0x489 */
    unsigned short em_tbl_keep;              /* 0x48A */
    short em_timer;                          /* 0x48C */
    char em_eye_no;                          /* 0x48E */
    unsigned char em_table_no;               /* 0x48F */
    unsigned char em_comb_flag;              /* 0x490 */
    char em_chr_dir;                         /* 0x491 */
    unsigned char em_nage_req;               /* 0x492 */
    unsigned char yoke_nai_flag;             /* 0x493 */
    unsigned char em_sw_cnt;                 /* 0x494 */
    unsigned short *em_taiki_ptr;            /* 0x498 */
    unsigned short *em_atck_ptr;             /* 0x49C */
    unsigned short *em_yoke_ptr;             /* 0x4A0 */
    unsigned short *em_eye_ptr;              /* 0x4A4 */
    unsigned short *em_read_ptr;             /* 0x4A8 */
    unsigned short *em_read_top;             /* 0x4AC */
    char pl_r_no_0;                          /* 0x4B0 */
    char pl_r_no_1;                          /* 0x4B1 */
    char pl_r_no_2;                          /* 0x4B2 */
    char pl_r_no_3;                          /* 0x4B3 */
    short pl_cnt0;                           /* 0x4B4 */
    short pl_cnt1;                           /* 0x4B6 */
    short pl_cnt2;                           /* 0x4B8 */
    short pl_cnt3;                           /* 0x4BA */
    char pl_flag;                            /* 0x4BC */
    char pl_continue;                        /* 0x4BD */
    char pl_turbo_speed;                     /* 0x4BE */
    char pl_win_cnt;                         /* 0x4BF */
    unsigned int pl_credit;                  /* 0x4C0 */
    unsigned int pl_remain;                  /* 0x4C4 */
    int score;                               /* 0x4C8 */
    int total_score;                         /* 0x4CC */
    SW_BUFF *sys_sw_buff;                    /* 0x4D0 */
    SW_BUFF *sw_buff;                        /* 0x4D4 */
    PL_SW pl_sw_buff;                        /* 0x4D8 */
    PL_SW pl_sp_buff;                        /* 0x4E4 */
    PL_SW pl_io_buff;                        /* 0x4F0 */
    short vs_damage_max;                     /* 0x4FC */
    char pl_boss_mode;                       /* 0x4FE */
    unsigned char gc_grv_flag;               /* 0x4FF */
    char keep_pl_type[4];                    /* 0x500 */
    char keep_pl_col[4];                     /* 0x504 */
    char keep_war_level[2];                  /* 0x508 */
    char war_level;                          /* 0x50A */
    char kezuri_finish_flag;                 /* 0x50B */
    char ref_finish_kind;                    /* 0x50C */
    char loca_sabaki_chr;                    /* 0x50D */
    char dummy5e[2];                         /* 0x50E */
    char keep_pl_win[4];                     /* 0x510 */
    char keep_pl_mode;                       /* 0x514 */
    char keep_pl_num;                        /* 0x515 */
    char now_pl_seq;                         /* 0x516 */
    char my_stage_num;                       /* 0x517 */
    short perfect_cnt;                       /* 0x518 */
    short pl_lose_cnt;                       /* 0x51A */
    short keep_sp_gauge;                     /* 0x51C */
    short keep_damage_new;                   /* 0x51E */
    unsigned char stage_tbl_type;            /* 0x520 */
    unsigned char mode_tbl_type;             /* 0x521 */
    unsigned char cpu_tbl_type;              /* 0x522 */
    char finish_kind;                        /* 0x523 */
    char round_win_cnt;                      /* 0x524 */
    char appear_wait;                        /* 0x525 */
    short recover_damage;                    /* 0x526 */
    short complete_cnt;                      /* 0x528 */
    char pl_color_chg;                       /* 0x52A */
    char first_atck_cnt;                     /* 0x52B */
    char provoke_cnt;                        /* 0x52C */
    char boss_ng_flag;                       /* 0x52D */
    short sv_win_cnt;                        /* 0x52E */
    char pl_id;                              /* 0x530 */
    char pl_enemy_flag;                      /* 0x531 */
    char pl_type_buff;                       /* 0x532 */
    char pl_demo_bit;                        /* 0x533 */
    char *ram_adrs;                          /* 0x534 */
    char pl_disp_rank;                       /* 0x538 */
    char pl_sc_rank;                         /* 0x539 */
    char pl_vs_rank;                         /* 0x53A */
    char ne_dec_flag;                        /* 0x53B */
    char pl_new_type;                        /* 0x53C */
    short super_rcv_time;                    /* 0x53E */
    unsigned int pl_die_status[2];           /* 0x540 */
    unsigned int pl_total_time;              /* 0x548 */
    char pl_color_buff;                      /* 0x54C */
    char pl_new_buff[2];                     /* 0x54D */
    char pl_oder;                            /* 0x54F */
    RANK_WORK rank;                          /* 0x550 */
    char frPOVR20[72];                       /* 0x570 */
} PLW;

extern PLW player_work[2];
#define HITCK_MAX 32       /* Hitck_work's hit works */
#define HITCK_CHAIN_MAX 1  /* chains of hit works */
/* hit work chains are numbered from 0x80 */
#define HITCK_CHAIN(chain_no) ((chain_no) & 0x7F)

extern HITW Hitck_work[HITCK_MAX];
extern HITW *Hitck_free_top;
extern HITW *Hitck_free_end;
extern short Hitck_free_ctr;
extern HITW *Hitck_chain_top[HITCK_CHAIN_MAX];
extern HITW *Hitck_chain_end[HITCK_CHAIN_MAX];
extern short Hitck_chain_ctr[HITCK_CHAIN_MAX];

void oricom_jatck_ck(PLW *pw);
void oricom_atck_ck(PLW *pw);
void pl_yusen_set(PLW *pw);
void pl_range_ck(PLW *pw);
void pl_gc_roll_set(PLW *pw);
void pl_gc_set(PLW *pw);
void pl_super_set(PLW *pw);
void pl_special_set(PLW *pw);
void blocking_ck(PLW *pw);
void pl_u_guard_set(PLW *pw);
void pl_special_ck(PLW *pw);
int pl_jump_sub(PLW *pw);
void pl_walk_sub(PLW *pw);
void pl_ism_set(PLW *pw);
void pl_type_set(PLW *pw);
void pl_to_clr(PLW *pw);
void pl_to_ochi(PLW *pw);
void pl_to_sit(PLW *pw);
void pl_to_normal(PLW *pw);
void pl_win_set(PLW *pw);
int pl_win_ck(PLW *pw);
void pl_guard_set(PLW *pw);
int pl_guard_ck2(PLW *pw);
int pl_guard_ck(PLW *pw);
void pl_escape_set(PLW *pw);
void pl_jdash_set(PLW *pw);
void pl_bdash_set(PLW *pw);
void pl_fdash_set(PLW *pw);
void pl_atck_sub(PLW *pw);
void pl_jatck_set(PLW *pw);
void pl_atck_set(PLW *pw);
int pl_atck_ck(PLW *pw);
void pl_nage_set(PLW *pw);
int pl_nage_on(PLW *pw);
int pl_nage_ck(PLW *pw);
void pl_land_set(PLW *pw);
void pl_jump_rate(PLW *pw);
void pl_jump_set(PLW *pw);
void pl_jump_2nd_set(PLW *pw);
void pl_hover_set(PLW *pw);
int pl_hover_ck(PLW *pw);
int pl_sit_ck(PLW *pw);
void pl_turn_set(PLW *pw);
int pl_turn_ck(PLW *pw);
void pl_move7(PLW *pw);
void pl_move6(PLW *pw);
void plxx_lost(PLW *pw);
void pl_move5(PLW *pw);
void pl_move4_gauge_sub(PLW *pw);
void pl_move4(PLW *pw);
void pl_ukemi_set(PLW *pw);
void pl_move3(PLW *pw);
void nage_dir_set(PLW *pw);
void pl_move2(PLW *pw);
void pl_dm_to_clr(PLW *pw);
int hit_back_sub(PLW *pw, unsigned char hit_info);
void pl_move1_exit(PLW *pw);
void damageC(PLW *pw);
void damageB(PLW *pw);
void damageA(PLW *pw);
void damage9(PLW *pw);
void damage8(PLW *pw);
void damage7(PLW *pw);
void damage6(PLW *pw);
void damage5(PLW *pw);
void plxx_oki3(PLW *pw);
void plxx_oki2(PLW *pw);
void plxx_oki1(PLW *pw);
void plxx_oki0(PLW *pw);
void plxx_oki(PLW *pw);
void pl_dm45_sub(PLW *pw);
void pl_dm45(PLW *pw);
void damage4(PLW *pw);
void damage3(PLW *pw);
void damage2(PLW *pw);
void damage1(PLW *pw);
void damage0(PLW *pw);
void pl_move1_move(PLW *pw);
void pl_dm_init2(PLW *pw);
void pl_dm_init1(PLW *pw);
void dm_grd_init(PLW *pw);
void dm_ice_ranbu(PLW *pw);
void dm_elec_ranbu(PLW *pw);
void dm_fire_ranbu(PLW *pw);
void dm_ranbu(PLW *pw);
void dm_sleep(PLW *pw);
void dm_guru(PLW *pw);
void dm_goro(PLW *pw);
void dm_poison(PLW *pw);
void dm_pois(PLW *pw);
void dm_dpois(PLW *pw);
void dm_elec(PLW *pw);
void dm_delec(PLW *pw);
void dm_dpsy(PLW *pw);
void dm_psy(PLW *pw);
void dm_dice(PLW *pw);
void dm_ice(PLW *pw);
void dm_dfire(PLW *pw);
void dm_fire(PLW *pw);
void dm_nage(PLW *pw);
void dm_tobi_sd(PLW *pw);
void dm_sd(PLW *pw);
void dm_land(PLW *pw);
void dm_vec4(PLW *pw);
void dm_vec3(PLW *pw);
void dm_vec2(PLW *pw);
void dm_vec1(PLW *pw);
void dm_vec0(PLW *pw);
void dm_down0(PLW *pw);
void dm_down(PLW *pw);
void dm_ashi(PLW *pw);
void dm_tobi(PLW *pw);
void dm_seiou(PLW *pw);
void dm_turn(PLW *pw);
void dm_normal(PLW *pw);
void pl_dm_init0(PLW *pw);
void pl_move1_init(PLW *pw);
void pl_move1(PLW *pw);
void pl_mv14(PLW *pw);
void pl_mv13(PLW *pw);
void pl_mv11(PLW *pw);
void pl_mv10(PLW *pw);
void pl_mv0F(PLW *pw);
void pl_mv0E(PLW *pw);
void pl_mv0D(PLW *pw);
void pl_mv0C(PLW *pw);
void pl_mv0B(PLW *pw);
void pl_mv0A(PLW *pw);
void pl_mv09(PLW *pw);
void pl_mv08(PLW *pw);
void pl_mv07(PLW *pw);
void pl_mv06(PLW *pw);
void pl_mv05(PLW *pw);
void pl_mv04(PLW *pw);
void pl_mv03(PLW *pw);
void pl_mv02(PLW *pw);
void pl_mv01(PLW *pw);
void pl_mv00(PLW *pw);
void pl_move0(PLW *pw);
void target_dist(PLW *pw);
void timer_dec_sub(PLW *pw);
void pl_move_2(PLW *pw);
void pl_com_clr(COM_WORK *cw);
void pl_command_clr(PLW *pw);
void pl_com_all_clr(PLW *pw);
void pl_init(PLW *pw);
void pl_lever_set(PLW *pw);
void player_move_main(void);
void player_move(void);

#endif
