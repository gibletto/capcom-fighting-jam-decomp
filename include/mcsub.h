/* The console's memory card routines. */
#ifndef MCSUB_H
#define MCSUB_H

#include "libmc.h"

/* the memory card actions' state */
typedef struct memcard_work {
    int r_no_0;      /* 0x0: the action's step */
    int r_no_1;      /* 0x4: the card call's step */
    int cnt_0;       /* 0x8 */
    int cnt_1;       /* 0xC */
    int max_port;    /* 0x10 */
    int port;        /* 0x14 */
    int cmds;        /* 0x18 */
    int rslt;        /* 0x1C: the last call's result */
    int retry;       /* 0x20 */
    int result;      /* 0x24: the action's result, -1 while it runs */
    int info_type;   /* 0x28 */
    int info_free;   /* 0x2C */
    int info_format; /* 0x30 */
    int stat[3];     /* 0x34: each port's card: 0 none, 1 a card, 2 a new card, 3 unformatted */
    int free[3];     /* 0x40: each port's free clusters */
    unsigned int new; /* 0x4C: the ports whose card has changed */
    char dir[34];    /* 0x50 */
    char path[66];   /* 0x72 */
    int fd;          /* 0xB4 */
    int flag;        /* 0xB8 */
    int size;        /* 0xBC */
    int attr;        /* 0xC0 */
    int mode;        /* 0xC4 */
    int copy;        /* 0xC8 */
    int act_no;      /* 0xCC */
    void *bufs;      /* 0xD0 */
    int file_type;   /* 0xD4 */
    int file_no;     /* 0xD8 */
    void *icon;      /* 0xDC */
    int exe_flag;    /* 0xE0 */
    unsigned int mask; /* 0xE4 */
} MEMCARD_WORK;

/* a file's date: sceMcStDateTime with the day of the week in its spare byte */
typedef struct memcard_date {
    unsigned char dayofweek; /* 0x0 */
    unsigned char sec;       /* 0x1 */
    unsigned char min;       /* 0x2 */
    unsigned char hour;      /* 0x3 */
    unsigned char day;       /* 0x4 */
    unsigned char month;     /* 0x5 */
    unsigned short year;     /* 0x6 */
} MEMCARD_DATE;

/* one file of a save: flag 0 none, 1 written once, 2 rewritten */
typedef struct _file {
    int flag;   /* 0x0 */
    char *name; /* 0x4 */
    int bufs;   /* 0x8 */
    int size;   /* 0xC */
} MC_FILE;

/* a save's titles and files (file[4] is the save itself, named for its directory) */
typedef struct _memcard_file {
    char *title1;     /* 0x0 */
    char *title2;     /* 0x4 */
    int fnum_flag;    /* 0x8: 1 numbers the directory, 2 the title */
    int copy_flag;    /* 0xC */
    int req_clust;    /* 0x10: the clusters it needs */
    MC_FILE file[6];  /* 0x14 */
} MEMCARD_FILE;

extern MEMCARD_WORK MemcardWork;
extern sceMcTblGetDir mc_dir;
extern char mc_path[64];

void MemcardInit(void);
void McActInit(int file_type, int file_no);
void McActMain(void);
void McActCheckSet(void);
void McActExistSet(int port, void *bufs);
void McActLoadSet(int port, void *bufs);
void McActSave0Set(int port, void *bufs, int mode);
void McActSaveSet(int port, void *bufs);
void McActFormatSet(int port);
void McActUnformatSet(int port);
void McActDeleteSet(int port);
void McActRemoveSet(int port);
void McActListSet(int port, sceMcTblGetDir *bufs);
int McActResult(void);
int McActConChk(int port);
void McActNewClr(void);
int McActNewChk(int port);
int McActAvailSet(int *ico);
void McActLastDate(MEMCARD_DATE *date);
void McActZenNum(int num, char *buf, int mode, int max);

#endif
