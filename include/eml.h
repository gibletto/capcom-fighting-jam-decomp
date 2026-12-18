/* The Capcom sound engine's lower layer: SPU memory, the banks' tables, and the mixer. */
#ifndef EML_H
#define EML_H

/* a sound request: what to play and how */
typedef struct {
    unsigned short flags;       /* 0x00 */
    unsigned char attr;         /* 0x02 */
    unsigned char prio;         /* 0x03 */
    unsigned char bank;         /* 0x04 */
    unsigned char note;         /* 0x05 */
    unsigned char id1;          /* 0x06 */
    unsigned char id2;          /* 0x07 */
    short vol;                  /* 0x08 */
    short pan;                  /* 0x0A */
    short pitch;                /* 0x0C */
    short bend;                 /* 0x0E */
    unsigned char limit;        /* 0x10 */
    unsigned char ___dummy___0; /* 0x11 */
    unsigned char ___dummy___1; /* 0x12 */
    unsigned char ___dummy___2; /* 0x13 */
    unsigned int kofftime;      /* 0x14 */
    unsigned int guid;          /* 0x18 */
} CSE_REQP;

/* a voice's settings, worked out from a bank's PHD */
typedef struct {
    unsigned char vol;       /* 0x00 */
    unsigned char pan;       /* 0x01 */
    short pitch;             /* 0x02 */
    unsigned short bendLow;  /* 0x04 */
    unsigned short bendHigh; /* 0x06 */
    unsigned short adsr1;    /* 0x08 */
    unsigned short adsr2;    /* 0x0A */
    unsigned int freq;       /* 0x0C */
    unsigned int s_addr;     /* 0x10 */
} CSE_PHDP;

/* A PHD (a bank's programs, samples and VAG headers): "Head", then "Prog", "Smpl" and "Vagi" chunks. */
typedef struct _ps2_head_chunk {
    unsigned int tag;             /* 0x00 */
    unsigned int chunkSize;       /* 0x04 */
    unsigned int version;         /* 0x08 */
    unsigned int headerSize;      /* 0x0C */
    unsigned int bodySize;        /* 0x10 */
    unsigned int progChunkOffset; /* 0x14 */
    unsigned int smplChunkOffset; /* 0x18 */
    unsigned int vagiChunkOffset; /* 0x1C */
} _ps2_head_chunk;

typedef union _ps2_effect {
    unsigned char core;
} _ps2_effect;

typedef struct _ps2_split_block {
    unsigned char prio;          /* 0x0 */
    _ps2_effect effect;          /* 0x1 */
    unsigned char lowKey;        /* 0x2 */
    unsigned char highKey;       /* 0x3 */
    unsigned short bendLow;      /* 0x4 */
    unsigned short bendHigh;     /* 0x6 */
    char vol;                    /* 0x8 */
    char pan;                    /* 0x9 */
    char trans;                  /* 0xA */
    char fine;                   /* 0xB */
    unsigned short sampleIndex;  /* 0xC */
} _ps2_split_block;

typedef struct _ps2_prog_param {
    unsigned char nSplit;           /* 0x0 */
    _ps2_effect effect;             /* 0x1 */
    char vol;                       /* 0x2 */
    char pan;                       /* 0x3 */
    char trans;                     /* 0x4 */
    char fine;                      /* 0x5 */
    unsigned short reserved;        /* 0x6 */
    _ps2_split_block splitBlock[1]; /* 0x8, nSplit of them */
} _ps2_prog_param;

typedef struct _ps2_prog_chunk {
    unsigned int tag;                /* 0x00 */
    unsigned int chunkSize;          /* 0x04 */
    unsigned int maxProgNum;         /* 0x08 */
    unsigned int reserved;           /* 0x0C */
    unsigned int progParamOffset[1]; /* 0x10, each program's offset from the chunk, or -1 */
} _ps2_prog_chunk;

typedef struct _ps2_smpl_param {
    unsigned short ADSR1;     /* 0x0 */
    unsigned short ADSR2;     /* 0x2 */
    _ps2_effect effect;       /* 0x4 */
    unsigned char base;       /* 0x5 */
    char vol;                 /* 0x6 */
    char pan;                 /* 0x7 */
    char trans;               /* 0x8 */
    char fine;                /* 0x9 */
    unsigned short vagiIndex; /* 0xA */
} _ps2_smpl_param;

typedef struct _ps2_smpl_chunk {
    unsigned int tag;                 /* 0x00 */
    unsigned int chunkSize;           /* 0x04 */
    unsigned int maxSmplNum;          /* 0x08 */
    unsigned int reserved;            /* 0x0C */
    _ps2_smpl_param smplParam[1];     /* 0x10 */
} _ps2_smpl_chunk;

typedef struct _ps2_vagi_param {
    unsigned int vagOffset; /* 0x0 */
    unsigned int vagSize;   /* 0x4 */
    int loopFlag;           /* 0x8 */
    int sampleRate;         /* 0xC */
} _ps2_vagi_param;

typedef struct _ps2_vagi_chunk {
    unsigned int tag;             /* 0x00 */
    unsigned int chunkSize;       /* 0x04 */
    unsigned int maxVagInfoNum;   /* 0x08 */
    unsigned int reserved;        /* 0x0C */
    _ps2_vagi_param vagiParam[1]; /* 0x10 */
} _ps2_vagi_chunk;

/* where one split of a program finds its parameters in a PHD */
typedef struct {
    _ps2_prog_param *pPprm;  /* 0x0 */
    _ps2_split_block *pSblk; /* 0x4 */
    _ps2_smpl_param *pSprm;  /* 0x8 */
    _ps2_vagi_param *pVprm;  /* 0xC */
} CSE_PHDPADDR;

int mlMemMapInit(void *pSpuMemMap);
unsigned int mlMemMapGetBankAddr(unsigned int bank);
int mlMemMapSetPhdAddr(unsigned int bank, void *addr);
void *mlMemMapGetPhdAddr(unsigned int bank);

int GetNumSplit(_ps2_head_chunk *pHEAD, unsigned char prog);
int GetPhdParam(CSE_PHDPADDR *pHDPA, _ps2_head_chunk *pHEAD, unsigned char prog, unsigned char note,
                unsigned char index);
int CalcPhdParam(CSE_PHDP *pPHDP, CSE_PHDPADDR *pHDPA, unsigned char note, unsigned int SpuTopAddr);

int mlRpcQueueInit(void);
int mlRpcQueueSetData(unsigned int type, void *data, unsigned int size);
unsigned int mlRpcQueueSend(void);
unsigned int mlRpcQueueGetNumVtransReq(void);

int mlSysSetMono(unsigned int mono_sw);
int mlSysSetBankVolume(int bank, int vol);
int mlSeSetLfo(CSE_REQP *pReqp, unsigned short pmd_speed, unsigned short pmd_depth, unsigned short amd_speed,
               unsigned short amd_depth);
int mlSeStop(CSE_REQP *pReqp);
int mlSeKeyoff(CSE_REQP *pReqp);
#ifdef TARGET_PS2
int mlSeStopBankAll(int bank);
#endif
int mlSeStopGlobalAll(void);
int mlSeInitSndDrv(void);
int PlaySe(CSE_REQP *pReqp, unsigned short bank, unsigned short prog);

int mlTsbInit(void);
int mlTsbExecServer(void);
int mlTsbSetBankAddr(unsigned int bank, void *addr);
#define RTPC_MAX 10 /* a request's run-time parameters */

int mlTsbRequest(unsigned short bank, unsigned short code, int *aRtpc);

#endif
