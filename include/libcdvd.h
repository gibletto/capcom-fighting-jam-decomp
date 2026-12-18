/* The PS2 library's CD/DVD drive: starting it, finding and reading files, waiting on commands, and the clock. */
#ifndef LIBCDVD_H
#define LIBCDVD_H

/* the clock's date and time, each in BCD */
typedef struct {
    unsigned char stat;   /* 0x0 */
    unsigned char second; /* 0x1 */
    unsigned char minute; /* 0x2 */
    unsigned char hour;   /* 0x3 */
    unsigned char pad;    /* 0x4 */
    unsigned char day;    /* 0x5 */
    unsigned char month;  /* 0x6 */
    unsigned char year;   /* 0x7 */
} sceCdCLOCK;

/* sceCdInit's mode, and sceCdMmode's media */
#define SCECdINIT 0
#define SCECdINoD 1 /* without waiting for a disc */
#define SCECdEXIT 5
#define SCECdDVD 2

/* a file on the disc */
typedef struct {
    unsigned int lsn;  /* its first sector */
    unsigned int size; /* in bytes */
    char name[16];
    unsigned char date[8];
    unsigned int flag;
} sceCdlFILE;

/* how sceCdRead reads */
typedef struct {
    unsigned char trycount;
    unsigned char spindlctrl;
    unsigned char datapattern;
    unsigned char pad;
} sceCdRMode;

#define SCECdSpinNom 1 /* sceCdRMode's spindlctrl: the normal speed */

/* sceCdRMode's datapattern: the bytes read of each sector */
#define SCECdSecS2048 0
#define SCECdSecS2328 1
#define SCECdSecS2340 2

/* sceCdDiskReady's result while the drive is busy */
#define SCECdNotReady 0x06

/* sceCdTrayReq's mode */
#define SCECdTrayCheck 2 /* reports whether the tray has moved */

/* sceCdStRead's mode */
#define STMBLK 1 /* waits for the sectors */

/* sceCdGetError's codes */
#define SCECdErFAIL -1  /* the call itself failed */
#define SCECdErNO 0x00  /* no error */
#define SCECdErCMD 0x10   /* the command failed */
#define SCECdErNORDY 0x13 /* another command holds the drive */
#define SCECdErIPI 0x20   /* a buffer not aligned */
#define SCECdErPRM 0x22   /* a bad argument */

/* the callback's reason: the command that ended */
#define SCECdFuncRead 1
#define SCECdFuncSeek 4
#define SCECdFuncStandby 5
#define SCECdFuncStop 6
#define SCECdFuncPause 7
#define SCECdFuncBreak 8

int sceCdInit(int init_mode);
int sceCdInitEeCB(int priority, void *stack, int stack_size);
void *sceCdCallback(void (*func)(int reason));
int sceCdBreak(void);
int sceCdGetError(void);
int sceCdGetToc(unsigned char *toc);
int sceCdMmode(int media);
int sceCdPause(void);
int sceCdRead(unsigned int lsn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdSync(int mode);
int sceCdSearchFile(sceCdlFILE *fp, const char *name);
int sceCdSeek(unsigned int lsn);
int sceCdStandby(void);
int sceCdStop(void);
int sceCdReadClock(sceCdCLOCK *rtc);
int sceCdLayerSearchFile(sceCdlFILE *fp, const char *name, int layer);
int sceCdDiskReady(int mode);
int sceCdGetDiskType(void);
int sceCdGetReadPos(void);
int sceCdReadIOPm(unsigned int lsn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdStatus(void);
int sceCdTrayReq(unsigned int mode, unsigned int *traycnt);
int sceCdStInit(unsigned int bufmax, unsigned int bankmax, void *buf);
int sceCdStRead(unsigned int sectors, void *buf, unsigned int mode, int *err);
int sceCdStSeek(unsigned int lsn);
int sceCdStStart(unsigned int lsn, sceCdRMode *mode);
int sceCdStStat(void);
int sceCdStStop(void);
int sceCdStPause(void);
int sceCdStResume(void);

#endif
