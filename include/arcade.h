/* The arcade's own game routines: coins and credits, the test menu, the rankings' backup and the patch. */
#ifndef ARCADE_H
#define ARCADE_H

void insert_disp(void);      /* "FREE PLAY", "INSERT COIN" or "INSERT %d COINS" */
void coin_ck(void);          /* the coin sound for each new coin or credit, and the coin message's blink */
int free_start_ck(int pl);   /* in free play, 1 when player pl presses start */
int credit_ck(void);         /* 1 when either player has a credit or a coin in, outside free play */
void arcade_config_set(void); /* Sys's settings from the operator's (game_set) */
void ranking_save(void);      /* the rankings copied to the backup and saved */
void ranking_init(void);      /* the rankings from their defaults, and saved */
void credit_disp(int pl);     /* side pl's "press start" or "insert coin" message */
int start_credit_ck(int pl);  /* 1, and a credit used, when side pl can start */
int cont_credit_ck(int pl);   /* 1, and a credit used, when side pl can continue */
void credit_keep(int pl);     /* side pl's credit and coin counts kept */
int credit_change_ck(int pl); /* 1 when side pl's credit or coin count differs from the kept one */
void test_mode_ck(void);      /* the test menu opened when the test switch is pressed */
void test_mode_main(void);    /* a frame of the test menu, and the system started again when it closes */
void credit_num_disp(void);   /* "CREDIT(S) %d", and the coins toward the next credit */
void patch_load(void);        /* \VERSION.DAT loaded, and \PATCH00.PCH loaded and applied unless it says none is needed */
void backup_load(void);       /* the backup read and checked, and made again from the defaults when it is bad */
void ranking_load(void);      /* RankingWork from the backup's copy */
void arcade_init(void);       /* the board's start-up: its boot screen until the checks pass, then the settings */
void coin_ck_init(void);      /* coin_ck's starting coin and credit counts */
void sys_set_update(void);    /* sys_set's monitor settings passed on (sysdata.h) */

extern int booted_before; /* 0 on a board's first boot */

#endif
