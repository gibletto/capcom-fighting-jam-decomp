/* The PS2 library's memory card calls (libmc) and its tables. */
#ifndef LIBMC_H
#define LIBMC_H

/* a card's date and time */
typedef struct {
    unsigned char Resv2;  /* 0x0 */
    unsigned char Sec;    /* 0x1 */
    unsigned char Min;    /* 0x2 */
    unsigned char Hour;   /* 0x3 */
    unsigned char Day;    /* 0x4 */
    unsigned char Month;  /* 0x5 */
    unsigned short Year;  /* 0x6 */
} sceMcStDateTime;

/* one directory entry, as sceMcGetDir gives it (64-byte aligned for the IOP's transfer) */
typedef struct {
    sceMcStDateTime _Create;      /* 0x0 */
    sceMcStDateTime _Modify;      /* 0x8 */
    unsigned int FileSizeByte;    /* 0x10 */
    unsigned short AttrFile;      /* 0x14 */
    unsigned short Reserve1;      /* 0x16 */
    unsigned int Reserve2;        /* 0x18 */
    unsigned int PdaAplNo;        /* 0x1C */
    unsigned char EntryName[32];  /* 0x20 */
} __attribute__((aligned(64))) sceMcTblGetDir;

/* a save's icon.sys: its title and icon files */
typedef struct {
    unsigned char Head[4];             /* 0x0 */
    unsigned short Reserv1;            /* 0x4 */
    unsigned short OffsLF;             /* 0x6: where the title's second line starts */
    unsigned int Reserv2;              /* 0x8 */
    unsigned int TransRate;            /* 0xC */
    int BgColor[4][4];                 /* 0x10 */
    float LightDir[3][4];              /* 0x50 */
    float LightColor[3][4];            /* 0x80 */
    float Ambient[4];                  /* 0xB0 */
    unsigned char TitleName[68];       /* 0xC0 */
    unsigned char FnameView[64];       /* 0x104 */
    unsigned char FnameCopy[64];       /* 0x144 */
    unsigned char FnameDel[64];        /* 0x184 */
    unsigned short CodeFlag;           /* 0x1C4 */
    unsigned short ExtraOffsLF;        /* 0x1C6 */
    unsigned char ExtraTitleName[132]; /* 0x1C8 */
    unsigned char Reserve3[376];       /* 0x24C */
} sceMcIconSys;

int sceMcInit(void);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buff, int size);
int sceMcWrite(int fd, const void *buff, int size);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcDelete(int port, int slot, const char *name);
int sceMcFormat(int port, int slot);
int sceMcUnformat(int port, int slot);

#endif
