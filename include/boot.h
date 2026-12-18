/* The arcade's boot: the board's checks and its settings. */
#ifndef BOOT_H
#define BOOT_H

/* the operator's game settings; the continue and event switches are 0 for on */
typedef struct {
    int demo_sound;   /* 0x00: 0 on, 1 half, 2 off */
    int continue_off; /* 0x04 */
    int nando;        /* 0x08: the difficulty, 0 to 7 */
    int damage_level; /* 0x0C: 0 to 3 */
    int timer_level;  /* 0x10: the timer's speed, 0 to 3 */
    int turbo_mode;   /* 0x14: the game's speed, 0 to 3 */
    int round_1p;     /* 0x18: 0 to 2 for 1, 3 or 5 rounds */
    int round_vs;     /* 0x1C: 0 to 2 for 1, 3 or 5 rounds */
    int event_off;    /* 0x20 */
    int here_disable; /* 0x24: 0 when a second player may join in */
} GAME_SET;

/* the operator's system settings */
typedef struct {
    unsigned char monitor[8]; /* 0x00 */
    unsigned char sound_type; /* 0x08: 0 stereo, 1 mono */
    unsigned char monitor_sw; /* 0x09: 1 when SYS_SW_DIP2 was on at boot */
    int free_play;            /* 0x0C */
    int coin_chute_each;      /* 0x10: 1 for a credit count per chute, 0 for one shared */
    int coin_price;           /* 0x14: coins to start */
    int cont_price;           /* 0x18: coins to continue */
    int coin_counter;         /* 0x1C: 0 for one counter, 1 for two */
    int coin_mech[2];         /* 0x20: each chute's mechanical value */
} SYS_SET;

/* the bookkeeping counts */
typedef struct {
    int coin;   /* 0x0: coins put in */
    int credit; /* 0x4: credits the I/O board gave */
    int free;   /* 0x8: games played free */
} BOOKKEEP;

/* the switches, in sw_bit's order */
enum { SW_START, SW_SERVICE, SW_UP, SW_DOWN, SW_LEFT, SW_RIGHT, SW_B1, SW_B2, SW_B3, SW_B4, SW_B5, SW_B6 };

extern unsigned short sw_bit[14]; /* each switch's bit in pl_sw_get's result */
extern GAME_SET game_set_def;
extern GAME_SET game_set;
extern BOOKKEEP bookkeep_total; /* since the system data was made */
extern BOOKKEEP bookkeep;       /* since the operator last cleared them */
extern SYS_SET sys_set_def;
extern SYS_SET sys_set;

int backup_ofs(void);    /* where the rankings' backup starts in the system data */
char *sys_data_adrs(void); /* the system data as it is saved */
int sys_data_write(int req); /* the system data to the backup memory: now, or with req at the next chance */
int sys_data_read(int req);  /* the system data from the backup memory: now, or with req at the next chance */
void monitor_set(unsigned char m0, unsigned char m1, unsigned char m2, unsigned char m3, unsigned char m4,
                 unsigned char m5, unsigned char m6, unsigned char m7); /* sys_set.monitor, passed on to the I/O */
unsigned int pl_sw_get(int pl);           /* side pl's switches, as sw_bit's bits */
void jvs_mem_write(unsigned char *work);   /* the JVS packets at work + 0x300 sent to the I/O's memory */
void jvs_mem_read(unsigned char *work);    /* the I/O's replies read back to work */
int boot_ck(void);       /* 0 on a board's first boot */
int boot_main(void);     /* a frame of the boot screen: 1 once the checks have passed */
int jvs_update(void);    /* a frame's switches and coins from the I/O */
int iop_boot(void);      /* the IOP rebooted and the board's modules loaded from the memory card */

#endif
