/* The arcade's system data: the coin and credit counts, the switches, and saving it all to the board's flash. */
#ifndef SYSDATA_H
#define SYSDATA_H

#include "boot.h"

/* a side's coin slot, as its I/O board counts it */
typedef struct {
    int count;      /* 0x00: the board's coin count */
    int coin;       /* 0x04: coins toward the next credit */
    int credit;     /* 0x08: credits the board gave */
    int coin_dec;   /* 0x0C: coins still to take off the board's count */
    int credit_dec; /* 0x10: credits still to take off */
} COIN_WORK;

/* the system data, as saved to the board's backup memory */
typedef struct {
    char maker[64];    /* 0x0000 */
    char title[64];    /* 0x0040 */
    char version[896]; /* 0x0080 */
    union {
        SYS_SET set;
        char area[0x1000];
    } sys; /* 0x0400 */
    union {
        BOOKKEEP bk;
        char area[0x100];
    } book; /* 0x1400 */
    union {
        BOOKKEEP bk;
        char area[0x100];
    } book_total; /* 0x1500 */
    union {
        GAME_SET set;
        char area[0x1000];
    } game;                /* 0x1600 */
    char backup[0x5A00];   /* 0x2600: the game's own, arcade.c's rankings */
} SYS_DATA;

/* sys_sw's bits: the board's DIP switches 1 to 4 */
#define SYS_SW_DIP1 0x80 /* the test menu */
#define SYS_SW_DIP2 0x40 /* the monitor defaults: monitor_default_set(1), and monitor_sw */
#define SYS_SW_DIP3 0x20 /* the boot screen waits (boot_wait_ck) */
#define SYS_SW_DIP4 0x10

extern SYS_DATA sys_data;
extern int io_board_num;            /* the I/O boards found */
extern unsigned char coin_board[2]; /* each side's I/O board */
extern unsigned char coin_slot[2];  /* each side's coin slot on its board */
extern unsigned short pl_sw[2];     /* each side's switches */
extern unsigned char test_sw;       /* the test switch */
extern unsigned char sys_sw;        /* the system switches: the board's DIP switches, SYS_SW_ */
extern unsigned char sys_sw_old;    /* the system switches the frame before */
extern unsigned char sys_sw_trg;    /* the system switches just pressed */
extern COIN_WORK coin_work[2];
extern int sys_save_flag;           /* 1 to save the system data at the next chance */
extern void (*sys_save_func)(void); /* called to fill in the backup before each save */

int test_sw_ck(void);                     /* 1 when the test switch has just been pressed */
int boot_wait_ck(void);                   /* 1 while the system switches' bit 0x20 is on */
void coin_clear(void);                    /* the coin counters stepped for the credits and coins kept, then cleared */
void coin_mech_set(void);                 /* the coin slots' mechanical values passed to the I/O boards */
int free_play_ck(void);                   /* 1 in free play */
int coin_chute_each(void);                /* 1 when each side has its own coin chute and credits */
int sys_coin_num(int pl);                 /* the coins side pl has put in toward its next credit */
int sys_coin_price(void);                 /* the coins one credit costs */
int credit_stock(int pl);                 /* side pl's credits already bought */
int sys_credit_num(int pl);               /* side pl's credits, counting its coins */
int cont_credit_num(int pl);              /* how many continues side pl's credits and coins buy */
void credit_use(int pl);                  /* side pl pays for one credit */
void cont_credit_use(int pl);             /* side pl pays the continue cost */
void sys_save_func_set(void (*func)(void)); /* func called to fill in the backup before each save */
void sys_save_req(void);                  /* the system data saved at the next chance */
int sys_data_load(void);                  /* the system data read back: 0 when it had to be made afresh */
void sys_set_apply(void);                 /* the settings passed on to the I/O boards */
void sys_set_update(void);                /* the monitor settings passed on */
void sys_set_default(void);               /* the settings put back to their defaults */
void bookkeep_clear(void);
void bookkeep_total_clear(void);
void sys_set_copy(int save);              /* sys_set to the system data with save, else from it */
void bookkeep_copy(int save);
void bookkeep_total_copy(int save);
void game_set_copy(int save);

#endif
