/* The EE's SIF remote procedure calls to the IOP. */
#ifndef SIFRPC_H
#define SIFRPC_H

typedef struct _sif_rpc_data {
    void *paddr;       /* 0x0 */
    unsigned int pid;  /* 0x4 */
    int tid;           /* 0x8 */
    unsigned int mode; /* 0xC */
} sceSifRpcData;

typedef void (*sceSifEndFunc)(void *);

/* data asked of the other side by sceSifGetOtherData */
typedef struct {
    sceSifRpcData rpcd;
    void *src;
    void *dest;
    int size;
} sceSifReceiveData;

#define SIF_RPCM_NOWAIT 0x01 /* returns at once; the end function, if any, is called once done */
#define SIF_RPCM_NOWBDC 0x02 /* the data are not written back from the data cache first */

struct _sif_serve_data;
struct _sif_queue_data;

/* a server's function: fno is the call's number, data its size bytes; returns what goes back */
typedef void *(*sceSifServeFunc)(unsigned int fno, void *data, int size);
typedef struct _sif_client_data {
    sceSifRpcData rpcd;            /* 0x00 */
    unsigned int command;          /* 0x10 */
    void *buff;                    /* 0x14 */
    void *gp;                      /* 0x18 */
    sceSifEndFunc func;            /* 0x1C */
    void *para;                    /* 0x20 */
    struct _sif_serve_data *serve; /* 0x24 */
} sceSifClientData;

/* one registered server */
typedef struct _sif_serve_data {
    unsigned int command;          /* 0x00 */
    sceSifServeFunc func;          /* 0x04 */
    void *buff;                    /* 0x08 */
    int size;                      /* 0x0C */
    sceSifServeFunc cfunc;         /* 0x10 */
    void *cbuff;                   /* 0x14 */
    int csize;                     /* 0x18 */
    sceSifClientData *client;      /* 0x1C */
    void *paddr;                   /* 0x20 */
    unsigned int fno;              /* 0x24 */
    void *receive;                 /* 0x28 */
    int rsize;                     /* 0x2C */
    int rmode;                     /* 0x30 */
    unsigned int rid;              /* 0x34 */
    struct _sif_serve_data *link;  /* 0x38 */
    struct _sif_serve_data *next;  /* 0x3C */
    struct _sif_queue_data *base;  /* 0x40 */
} sceSifServeData;

/* the servers one thread runs */
typedef struct _sif_queue_data {
    int key;                       /* 0x00 */
    int active;                    /* 0x04 */
    struct _sif_serve_data *link;  /* 0x08 */
    struct _sif_serve_data *start; /* 0x0C */
    struct _sif_serve_data *end;   /* 0x10 */
    struct _sif_queue_data *next;  /* 0x14 */
} sceSifQueueData;

void sceSifInitRpc(unsigned int mode);
void sceSifExitRpc(void);
int sceSifGetOtherData(sceSifReceiveData *rd, void *src, void *dest, int size, unsigned int mode);
int sceSifBindRpc(sceSifClientData *client, unsigned int rpc_number, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int rpc_number, unsigned int mode, void *send, int ssize,
                  void *receive, int rsize, sceSifEndFunc end_function, void *end_param);
int sceSifCheckStatRpc(sceSifRpcData *cd);
void sceSifSetRpcQueue(sceSifQueueData *qd, int key);
void sceSifRegisterRpc(sceSifServeData *sd, unsigned int command, sceSifServeFunc func, void *buff,
                       sceSifServeFunc cfunc, void *cbuff, sceSifQueueData *qd);
sceSifServeData *sceSifRemoveRpc(sceSifServeData *sd, sceSifQueueData *qd);
sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *qd);
sceSifServeData *sceSifGetNextRequest(sceSifQueueData *qd);
void sceSifExecRequest(sceSifServeData *sd);
void sceSifRpcLoop(sceSifQueueData *qd);

#endif
