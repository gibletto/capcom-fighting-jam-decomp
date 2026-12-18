/* The work every object runs in, and the types it holds. */
#ifndef WORK_H
#define WORK_H

typedef struct {
    float x; /* 0x0 */
    float y; /* 0x4 */
    float z; /* 0x8 */
} Vec3;

typedef struct {
    float _11; /* 0x00 */
    float _12; /* 0x04 */
    float _13; /* 0x08 */
    float _14; /* 0x0C */
    float _21; /* 0x10 */
    float _22; /* 0x14 */
    float _23; /* 0x18 */
    float _24; /* 0x1C */
    float _31; /* 0x20 */
    float _32; /* 0x24 */
    float _33; /* 0x28 */
    float _34; /* 0x2C */
    float _41; /* 0x30 */
    float _42; /* 0x34 */
    float _43; /* 0x38 */
    float _44; /* 0x3C */
} Matrix;

typedef union {
    float f[16];
    float a[4][4];
    Matrix m;
} MTX __attribute__((aligned(16)));

typedef struct _hl {
    unsigned short l; /* 0x0 */
    short h;          /* 0x2 */
} HL;

typedef union _cp_pos {
    int l;
    HL w;
} CP_POS;

typedef struct _position {
    CP_POS xx; /* 0x0 */
    CP_POS yy; /* 0x4 */
    CP_POS zz; /* 0x8 */
} POSITION;

typedef struct _argb {
    float a; /* 0x00 */
    float r; /* 0x04 */
    float g; /* 0x08 */
    float b; /* 0x0C */
} ARGB;

typedef struct _tbl_bin {
    char *bin_bin; /* 0x00 */
    char *bin_trs; /* 0x04 */
    char *bin_plt; /* 0x08 */
    char *bin_snd; /* 0x0C */
    char *bin_eff; /* 0x10 */
    char *bin_tbl; /* 0x14 */
    char *bin_hit; /* 0x18 */
    char *bin_tem; /* 0x1C */
    char *bin_emt; /* 0x20 */
    char *bin_ema; /* 0x24 */
    char *bin_emy; /* 0x28 */
    char *bin_eme; /* 0x2C */
    char *bin_emr; /* 0x30 */
    char *bin_eml; /* 0x34 */
    char *bin_em0; /* 0x38 */
    char *bin_em1; /* 0x3C */
} TBL_BIN;

/* Table no of a character's bin_tbl, which starts with each table's offset. */
#define TBL_BIN_TOP(tb, no) ((unsigned int *)((tb)->bin_tbl + ((int *)(tb)->bin_tbl)[no]))
/* Table no of a character's bin_hit, laid out the same way. */
#define HIT_BIN_TOP(tb, no) ((tb)->bin_hit + ((int *)(tb)->bin_hit)[no])
/* What sits at offset ofs of a character's bin_tbl. */
#define TBL_BIN_AT(tb, ofs) ((void *)((tb)->bin_tbl + (ofs)))
/* The step a loop record sends an animation back to: the record's first word is its offset in bin_tbl. */
#define CODE_LOOP(tb, code) TBL_BIN_AT(tb, *(int *)(code))

typedef struct {
    char chr01;            /* 0x0 */
    char chr00;            /* 0x1 */
    char chr_cnt;          /* 0x2 */
    char seq_type;         /* 0x3 */
    short pno;             /* 0x4 */
    unsigned char fm_no;   /* 0x6 */
    unsigned char pl_free; /* 0x7 */
} TRANS;

typedef struct {
    char chr_cnt;           /* 0x00 */
    char seq_type;          /* 0x01 */
    char chr_type0;         /* 0x02 */
    char chr_type1;         /* 0x03 */
    short pno;              /* 0x04 */
    unsigned short snd_req; /* 0x06 */
    unsigned char hit_no;   /* 0x08 */
    unsigned char atck_hit; /* 0x09 */
    unsigned char zip_no;   /* 0x0A */
    char land_high;         /* 0x0B */
    unsigned char pl_free;  /* 0x0C */
    char guard_hit;         /* 0x0D */
    unsigned char fm_no;    /* 0x0E */
    unsigned char free1f;   /* 0x0F */
    unsigned char catch_no; /* 0x10 */
    unsigned char mark_no;  /* 0x11 */
    unsigned char free_no;  /* 0x12 */
    unsigned char efct_no;  /* 0x13 */
} CODE_TBL;

/* seq_type's bits: the animation's last step, and the step before a loop record */
#define SEQ_END 0x40
#define SEQ_LOOP 0x80

/* one step of an effect's animation, as an effect's code_ptr steps through them */
typedef struct {
    char chr_cnt;           /* 0x0 */
    char seq_type;          /* 0x1 */
    char chr_type0;         /* 0x2 */
    char chr_type1;         /* 0x3 */
    short pno;              /* 0x4 */
    unsigned short snd_req; /* 0x6 */
} EF_CODE;

typedef struct _work_struct_ {
    char be_flag;                             /* 0x000 */
    char pl_type;                             /* 0x001 */
    char in_screen;                           /* 0x002 */
    unsigned char chain_no;                   /* 0x003 */
    char routine_0;                           /* 0x004 */
    char routine_1;                           /* 0x005 */
    char routine_2;                           /* 0x006 */
    char routine_3;                           /* 0x007 */
    struct _work_struct_ *work_prev;          /* 0x008 */
    struct _work_struct_ *work_next;          /* 0x00C */
    void (*jmp_addr)(struct _work_struct_ *); /* 0x010 */
    struct _work_struct_ *work_address;       /* 0x014 */
    struct _work_struct_ *master_add;         /* 0x018 */
    short timer0;                             /* 0x01C */
    short timer1;                             /* 0x01E */
    char type;                                /* 0x020 */
    unsigned char type0;                      /* 0x021 */
    char dir;                                 /* 0x022 */
    char id;                                  /* 0x023 */
    char obj_prio;                            /* 0x024 */
    char pl_color;                            /* 0x025 */
    char src_mode;                            /* 0x026 */
    char dst_mode;                            /* 0x027 */
    unsigned int draw_type;                   /* 0x028 */
    void *obj;                                /* 0x02C */
    Vec3 pos;                                 /* 0x030 */
    POSITION disp_pos;                        /* 0x03C */
    Vec3 scale;                               /* 0x048 */
    Vec3 speed;                               /* 0x054 */
    ARGB argb;                                /* 0x060 */
    Vec3 alpha;                               /* 0x070 */
    Vec3 ang;                                 /* 0x07C */
    short model_id;                           /* 0x088 */
    char cam_no;                              /* 0x08A */
    char prio_level;                          /* 0x08B */
    char pl_no;                               /* 0x08C */
    char trans_type;                          /* 0x08D */
    unsigned char square_flag;                /* 0x08E */
    unsigned char utimer;                     /* 0x08F */
    int rate_x;                               /* 0x090 */
    int rate_y;                               /* 0x094 */
    int rate_gx;                              /* 0x098 */
    int rate_gy;                              /* 0x09C */
    TBL_BIN *table_bin;                       /* 0x0A0 */
    char chr_dir;                             /* 0x0A4 */
    char color_flag;                          /* 0x0A5 */
    short obj_color;                          /* 0x0A6 */
    unsigned char range_u;                    /* 0x0A8 */
    unsigned char range_d;                    /* 0x0A9 */
    unsigned char range_l;                    /* 0x0AA */
    unsigned char range_r;                    /* 0x0AB */
    unsigned short turnang;                   /* 0x0AC */
    char vtnum;                               /* 0x0AE */
    char atari_flag;                          /* 0x0AF */
    TRANS trans;                              /* 0x0B0 */
    CODE_TBL *code_ptr;                       /* 0x0B8 */
    MTX *target_matrix;                       /* 0x0BC */
    MTX mat;                                  /* 0x0C0 */
    float u;                                  /* 0x100 */
    float v;                                  /* 0x104 */
    float w;                                  /* 0x108 */
    float h;                                  /* 0x10C */
    char comn_free[48];                       /* 0x110 */
} WORK;

#define WORK_MAX 300       /* Global_work's works */
#define WORK_CHAIN_MAX 11  /* chains of works */
#define TRANS_PRIO_MAX 8   /* draw stacks, one per obj_prio */
#define TRANS_STK_MAX 128  /* works a draw stack holds */

extern WORK Global_work[WORK_MAX];
extern WORK *Work_free_top;
extern WORK *Work_free_end;
extern short Work_free_ctr;
extern WORK *Work_chain_top[WORK_CHAIN_MAX];
extern WORK *Work_chain_end[WORK_CHAIN_MAX];
extern short Work_chain_ctr[WORK_CHAIN_MAX];
extern WORK *Trans_stk_ptr[TRANS_PRIO_MAX][TRANS_STK_MAX];
extern char Trans_stk_ctr[TRANS_PRIO_MAX];

struct _hit_work_struct_;

void Hitck_trans(unsigned char chain_no);
void Work_trans(unsigned char chain_no);
void Player_trans(void);
void WorkStackSort(void);
void WorkStackClear(void);
void Push_hitck(struct _hit_work_struct_ *work);
struct _hit_work_struct_ *Pull_hitck(struct _hit_work_struct_ *m_work, unsigned char chain_no, unsigned char flag);
void Hitck_move(unsigned char chain_no);
void Hitck_init(void);
void Push_work(WORK *work);
WORK *Pull_work(WORK *m_work, unsigned char chain_no, unsigned char flag);
void Work_move(unsigned char chain_no);
void Work_chain_init(unsigned char chain_no);
void Work_init(void);
void Player_work_init(int id);
void Player_work_init_sys(int id);
void Work_init_all_all(void);
void Work_init_all(void);

#endif
