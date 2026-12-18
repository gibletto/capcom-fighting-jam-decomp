/* The console's memory card loads and saves. */
#ifndef SAVESUB_H
#define SAVESUB_H

#include "cri_adxf.h"
#include "mcsub.h"
#include "player.h"
#include "system.h"

/* the memory card screens' state */
typedef struct _save_work {
    signed char r_no_0;         /* 0x00: the screen (SaveMove's steps) */
    signed char r_no_1;         /* 0x01: its step */
    signed char r_no_2;         /* 0x02 */
    signed char r_no_3;         /* 0x03: push_any_key's and yes_no_check's step */
    signed char r_no_4;         /* 0x04 */
    signed char r_no_5;         /* 0x05 */
    signed char r_no_6;         /* 0x06 */
    signed char r_no_n;         /* 0x07: the step a yes goes on to */
    short cnt_0;                /* 0x08 */
    short cnt_1;                /* 0x0A */
    short cnt_2;                /* 0x0C */
    short cnt_3;                /* 0x0E */
    unsigned short sw;          /* 0x10: both pads' buttons */
    unsigned short tr;          /* 0x12: their new presses */
    unsigned short rp;          /* 0x14: their repeats */
    unsigned short pad;         /* 0x16 */
    unsigned char lv1st[2];     /* 0x18 */
    unsigned char lvctr[2];     /* 0x1A */
    signed char return_code;    /* 0x1C: SaveMove's result: 1 while it runs, 0 saved or loaded, -1 not */
    unsigned char success_flag; /* 0x1D */
    unsigned char file_type;    /* 0x1E */
    unsigned char file_no;      /* 0x1F */
    unsigned char save_mode;    /* 0x20: 0 load, 1 save, 2 load at boot, 3 autosave, 4 save asked for */
    unsigned char yes_no_flag;  /* 0x21: 1 yes, 2 no */
    unsigned char cursor_sign;  /* 0x22: the slot screen was cancelled */
    unsigned char ask_save_flag; /* 0x23: ask whether to save on another card */
    unsigned char auto_save_old; /* 0x24 */
    unsigned char *fnt_adrs;    /* 0x28 */
    unsigned char *buf_adrs;    /* 0x2C: the save's data */
    unsigned char *buf_adrs0;   /* 0x30: both slots' data at boot, 32K each */
    unsigned char *ico_adrs;    /* 0x34: the icons */
    unsigned char *dat_adrs;    /* 0x38 */
    unsigned char *exp_adrs;    /* 0x3C */
    ADXF adxf;                  /* 0x40 */
    int avail_size;             /* 0x44: the clusters a save needs */
    signed char sel_slot_no;    /* 0x48 */
    signed char sel_slot_max;   /* 0x49 */
    signed char sel_slot_st;    /* 0x4A */
    signed char sel_slot_old;   /* 0x4B: LastMcSlot before this save or load */
    signed char sel_slot_cnt;   /* 0x4C */
    signed char sel_slot_free[3]; /* 0x4D */
    signed char sel_file_top;   /* 0x50 */
    signed char sel_file_idx;   /* 0x51 */
    signed char sel_file_max;   /* 0x52 */
    signed char sel_file_max0;  /* 0x53 */
    signed char sel_file_no;    /* 0x54 */
    signed char sel_file_st;    /* 0x55 */
    signed char sel_file_cnt;   /* 0x56 */
    signed char sel_file_cnt2;  /* 0x57 */
    signed char sel_file_sort;  /* 0x58 */
    signed char sel_file_free[3]; /* 0x59 */
    MEMCARD_DATE auto_date[2];  /* 0x5C: each slot's save date, at boot */
    int mc_result;              /* 0x6C: McActResult's */
    unsigned char mc_msg_st;    /* 0x70 */
    unsigned char mc_msg_no;    /* 0x71: the message shown (mcard_msg_tbl's), 0 none */
    signed char mc_sum_err;     /* 0x72: the save's checksum is wrong */
    signed char mc_ver_err;     /* 0x73: the save's version is wrong */
    unsigned char al_no_err;    /* 0x74: at boot, the slots (bits) whose save loaded */
    unsigned char al_no_card;   /* 0x75: ... with no card */
    unsigned char al_no_file;   /* 0x76: ... with no save or an unformatted card */
    unsigned char al_no_space;  /* 0x77: ... with no save and no room for one */
    unsigned char al_error;     /* 0x78: ... whose card failed */
    signed char mc_ra_cnt;      /* 0x79: the arrow's blink */
    signed char mc_yn_cnt;      /* 0x7A: the yes or no's pulse */
    signed char mc_yn_ok;       /* 0x7B */
} SAVE_WORK;

/* a save's header */
typedef struct _head_save {
    unsigned short version;  /* 0x0 */
    unsigned short magic;    /* 0x2: the key its words are scrambled with */
    unsigned short sum;      /* 0x4 */
    unsigned short reserved; /* 0x6 */
} HEAD_SAVE;

/* the system save: the options, rankings and characters opened */
typedef struct _save_data {
    HEAD_SAVE head;          /* 0x000 */
    OPTION_WORK option;      /* 0x008 */
    RANK_WORK ranking[33];   /* 0x088 */
    unsigned int player[2];  /* 0x4A8 */
} SAVE_DATA;

extern SAVE_WORK SaveWork;
extern void *MessageTableENG[1]; /* mcard_msg_tbl in English and Japanese (srcps2/msgtble.c, msgtblj.c) */
extern void *MessageTableJPN[1];

void SaveInit(int file_type, int save_mode);
int SaveMove(void);

#endif
