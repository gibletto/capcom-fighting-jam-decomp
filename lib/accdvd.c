/* Namco's accdvd: SCE's libcdvd interface over Namco's own IOP server. A command holds the drive until it is done;
 * the asynchronous ones (reads, seeks and the like) end in the callback thread, which waits on the server, then
 * calls the callback and wakes the threads waiting in sceCdSync. */
#include "eekernel.h"
#include "libcdvd.h"
#include "sceerrno.h"
#include "sifrpc.h"

#define CDVD_SERVER 0x76500002

/* the server's functions: one for each command */
#define CMD_BREAK 1
#define CMD_DISKREADY 2
#define CMD_GETDISKTYPE 3
#define CMD_GETREADPOS 5
#define CMD_GETTOC 6
#define CMD_INIT 7
#define CMD_PAUSE 8
#define CMD_READ 9
#define CMD_READIOPM 10
#define CMD_SYNC 11
#define CMD_SEARCHFILE 12
#define CMD_SEEK 13
#define CMD_STANDBY 14
#define CMD_STATUS 15
#define CMD_STOP 16
#define CMD_TRAYREQ 17
#define CMD_STINIT 18
#define CMD_STREAD 19
#define CMD_STSEEK 20
#define CMD_STSTART 21
#define CMD_STSTAT 22
#define CMD_STSTOP 23
#define CMD_STPAUSE 24
#define CMD_STRESUME 25
#define CMD_READCLOCK 26

/* how rpc_call hands a command over */
#define RPC_WAIT 0  /* waits for it to end */
#define RPC_ASYNC 1 /* the callback thread waits for it to end */
#define RPC_INIT 2  /* waits, and works before the server is started */

/* bit 1 of mode: sceCdRead leaves its buffer in the data cache */
#define MODE_NOFLUSH 2

typedef struct CdLink {
    struct CdLink *next;
    struct CdLink *prev;
} CdLink;

/* a thread waiting in sceCdSync, on its stack */
typedef struct {
    CdLink link;
    int tid; /* 0 once woken */
    int result;
} CdWait;

/* a command's arguments for the server */
typedef union {
    unsigned int arg[4];
    struct {
        unsigned int lsn;
        unsigned int sectors;
        void *buf;
        sceCdRMode mode;
    } read;
} CdArgs;

/* the server's reply */
typedef struct {
    int error;
    int result;
    union {
        sceCdCLOCK clock;
        unsigned int word[2];
    } data;
    sceCdlFILE file;
} CdReply;

/* the callback thread's reply: what the asynchronous command ended with */
typedef struct {
    int error;
    int result;
    int pad;
    int readpos;
} CdEnd;

typedef struct {
    int reserved;                                             /* 0x00 */
    int init;                                                 /* 0x04: 1 once set up, 2 once the server is started */
    int error;                                                /* 0x08 */
    int cmd;                                                  /* 0x0C: the command holding the drive, or 0 */
    CdLink waiters;                                           /* 0x10: the threads in sceCdSync */
    int pending;                                              /* 0x18: the asynchronous command not yet ended */
    int tid;                                                  /* 0x1C: the callback thread, or -1 */
    void (*callback)(int reason);                 /* 0x20 */
    int reason;                                               /* 0x24: the callback's SCECdFunc */
    int readpos;                                              /* 0x28: the server's last read position */
    int mode;                                                 /* 0x2C */
    CdArgs args;                                              /* 0x30 */
    CdReply reply __attribute__((aligned(64)));               /* 0x40 */
    CdEnd end __attribute__((aligned(64)));                   /* 0x80 */
    sceSifClientData client __attribute__((aligned(64)));     /* 0xC0 */
} CdState;

static CdState cd;

/* bind to the server, retrying until it is up */
static inline int bind_server(sceSifClientData *client)
{
    int r;
    int i = 0;

    for (;;) {
        while (--i >= 0) {
        }
        if ((r = sceSifBindRpc(client, CDVD_SERVER, 0)) < 0) {
            scePrintf("sceCdInit:rpc:bind failed %d\n", r);
            break;
        }
        if (client->serve != 0) {
            break;
        }
        i = 0x10000;
    }
    return r;
}

/* wake the threads waiting in sceCdSync with the command's result */
static void wake_waiters(CdState *s, int result)
{
    CdLink *head = &s->waiters;
    CdLink *l;
    CdLink *next;
    CdLink *prev;
    int tid;
    int intr = DIntr();

    while (head != head->prev) {
        l = head->prev;
        next = l->next;
        prev = l->prev;
        tid = ((CdWait *)l)->tid;
        next->prev = prev;
        ((CdWait *)l)->result = result;
        prev->next = next;
        ((CdWait *)l)->tid = 0;
        if (intr) {
            EIntr();
        }
        if (tid) {
            WakeupThread(tid);
        }
        intr = DIntr();
    }
    if (intr) {
        EIntr();
    }
}

/* waits for each asynchronous command to end, polling the server while its answer is above 0, then calls the
   callback and wakes the waiters */
static void callback_thread(void *arg)
{
    CdState *s = &cd;
    int tid = GetThreadId();
    int r;
    int reason;
    int i;

    do {
        SleepThread();
        s = &cd;
        if (s->pending) {
            CdArgs *args = &s->args;
            CdEnd *end = &s->end;

            do {
                args->arg[0] = -1;
                s->cmd = CMD_SYNC;
                switch (s->pending) {
                case CMD_READ:
                case CMD_READIOPM:
                    reason = SCECdFuncRead;
                    break;
                case CMD_SEEK:
                    reason = SCECdFuncSeek;
                    break;
                case CMD_STANDBY:
                    reason = SCECdFuncStandby;
                    break;
                case CMD_STOP:
                    reason = SCECdFuncStop;
                    break;
                case CMD_PAUSE:
                    reason = SCECdFuncPause;
                    break;
                default:
                    reason = 0;
                    break;
                }
                s->reason = reason;
                if ((r = sceSifCallRpc(&s->client, CMD_SYNC, 0, args, sizeof(*args), end, sizeof(*end), 0,
                                       s)) >= 0) {
                    s->error = end->error;
                    s->readpos = s->end.readpos;
                    r = s->end.result;
                } else {
                    scePrintf("accdvd:callback_thread: RPC failed\n");
                    i = 0x10000;
                    do {
                    } while (--i >= 0);
                }
            } while (r > 0);
            if (s->callback) {
                s->callback(s->reason);
            }
            wake_waiters(s, r);
            s->cmd = 0;
            s->pending = 0;
        }
    } while (tid == s->tid);
    ExitDeleteThread();
}

/* take the drive for a command: below 0 if another holds it */
static int cmd_lock(CdState *s, int cmd)
{
    int r = -SCE_EBUSY;
    int intr = DIntr();

    if (s->cmd == 0) {
        s->cmd = cmd;
        r = 0;
    }
    if (intr) {
        EIntr();
    }
    if (r < 0) {
        s->error = SCECdErNORDY;
    }
    return r;
}

/* give the drive back, from cmd, or from any command if cmd is 0 */
static void cmd_unlock(CdState *s, int cmd)
{
    int intr = DIntr();

    if (cmd == 0 || s->cmd == cmd) {
        s->cmd = 0;
    }
    if (intr) {
        EIntr();
    }
}

/* send the server a command and its arguments: its result, or 0 if the call failed */
static int rpc_call(CdState *s, int cmd, int size, int mode)
{
    CdReply *reply;
    int r;

    if (mode != RPC_INIT && s->init < 2) {
        r = -1;
    } else {
        r = sceSifCallRpc(&s->client, cmd, 0, &s->args, sizeof(s->args), &s->reply, size, 0, s);
    }
    if (r < 0) {
        scePrintf("cvd:rpc_call: failed %d\n", r);
        r = 0;
        s->error = SCECdErCMD;
    } else {
        reply = &s->reply;
        r = reply->result;
        s->error = reply->error;
        if (mode == RPC_ASYNC) {
            if (s->tid >= 0) {
                s->pending = cmd;
                WakeupThread(s->tid);
            }
        } else if (s->cmd == CMD_SYNC) {
            s->pending = 0;
            wake_waiters(s, reply->result);
        }
    }
    return r;
}

/* a command without arguments */
static int cmd_call(int cmd, int mode)
{
    int locked = cmd_lock(&cd, cmd);
    int r = 0;

    if (locked >= 0) {
        r = rpc_call(&cd, cmd, 16, mode);
        cmd_unlock(&cd, cmd);
    }
    return r;
}

int sceCdInitEeCB(int priority, void *stack, int stack_size)
{
    struct ThreadParam tp;
    int tid;
    int r;

    if (cd.tid < 0) {
        tp.entry = callback_thread;
        tp.stack = stack;
        tp.stackSize = stack_size;
        tp.initPriority = priority;
        tp.gpReg = &_gp;
        tp.option = 0;
        if ((tid = CreateThread(&tp)) < 0) {
            scePrintf("sceCdInitEeCB: create: failed %d\n", tid);
            return 0;
        }
        cd.tid = tid;
        if ((r = StartThread(tid, &cd)) < 0) {
            scePrintf("sceCdInitEeCB: start: failed %d\n", r);
            cd.tid = 0;
        } else {
            r = 1;
            goto done;
        }
    } else {
        ChangeThreadPriority(cd.tid, priority);
    }
    r = 0;
done:
    return r;
}

void *sceCdCallback(void (*func)(int reason))
{
    void (*old)(int reason) = cd.callback;

    cd.callback = func;
    return old;
}

/* a call's answer as the command's result: the server's reply, or none from a call that failed (r below 0) */
static inline int rpc_reply(CdState *s, int r)
{
    if (r < 0) {
        r = 0;
        s->error = SCECdErCMD;
    } else {
        r = s->reply.result;
        s->error = s->reply.error;
    }
    return r;
}

/* the server has no call to break a command with: it ends as a call that failed */
int sceCdBreak(void)
{
    CdState *s = &cd;
    int r;

    if (cmd_lock(s, CMD_BREAK) < 0) {
        r = 0;
    } else {
        cmd_unlock(s, CMD_BREAK);
        r = rpc_reply(s, -1);
    }
    return r;
}

/* set the state up, the first time: what init was */
static inline int init_state(CdState *s)
{
    int init = s->init;
    CdLink *head;

    if (!init) {
        head = &s->waiters;
        head->next = head;
        head->prev = head;
        s->tid = -1;
        s->init = 1;
        s->reserved = 0;
        s->error = 0;
        s->pending = 0;
        s->cmd = 0;
        s->callback = 0;
        s->reason = 0;
        s->mode = 0;
    }
    return init;
}

int sceCdInit(int init_mode)
{
    CdState *s = &cd;
    int r = init_state(s);
    CdArgs *args;
    int intr;
    int tid;

    if (cmd_lock(s, CMD_INIT) < 0) {
        r = 0;
    } else {
        switch (init_mode) {
        case SCECdINIT:
        case SCECdINoD:
            if (!r && (r = bind_server(&s->client)) < 0) {
                r = 0;
                s->error = SCECdErPRM;
                break;
            }
            /* fall through */
        case SCECdEXIT:
            args = &s->args;
            args->arg[0] = init_mode;
            args->arg[1] = 0;
            r = rpc_call(s, CMD_INIT, 16, RPC_INIT);
            break;
        default:
            r = 0;
            s->error = SCECdErPRM;
            break;
        }
        if (r == 1) {
            switch (init_mode) {
            case SCECdINIT:
            case SCECdINoD:
                s->init = 2;
                break;
            case SCECdEXIT:
                if (s->init >= 2) {
                    tid = s->tid;
                    s->tid = -1;
                    if (tid >= 0) {
                        WakeupThread(tid);
                    }
                    wake_waiters(s, 0);
                    intr = DIntr();
                    s->init = 1;
                    if (intr) {
                        EIntr();
                    }
                }
                break;
            }
        }
        cmd_unlock(s, CMD_INIT);
    }
    return r;
}

int sceCdDiskReady(int mode)
{
    int r = 0;

    if (cmd_lock(&cd, CMD_DISKREADY) >= 0) {
        cd.args.arg[0] = mode;
        r = rpc_call(&cd, CMD_DISKREADY, 16, RPC_WAIT);
        cmd_unlock(&cd, CMD_DISKREADY);
    }
    return r;
}

int sceCdGetDiskType(void)
{
    return cmd_call(CMD_GETDISKTYPE, RPC_WAIT);
}

int sceCdGetError(void)
{
    return cd.error;
}

int sceCdGetReadPos(void)
{
    CdState *s = &cd;
    int pos = 0;
    int known = 0;
    int intr = DIntr();
    int r;

    if (s->cmd != 0 && s->tid >= 0) {
        pos = s->readpos;
        known = 1;
    }
    if (intr) {
        EIntr();
    }
    if (!known) {
        r = cmd_call(CMD_GETREADPOS, RPC_WAIT);
    } else {
        r = pos;
    }
    return r;
}

int sceCdGetToc(unsigned char *toc)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;

    if (cmd_lock(s, CMD_GETTOC) < 0) {
        r = 0;
    } else {
        if (toc == 0) {
            r = 0;
            s->error = SCECdErPRM;
        } else if ((unsigned int)toc & 15) {
            r = 0;
            s->error = SCECdErIPI;
        } else {
            args = &s->args;
            args->arg[1] = 1024;
            args->arg[0] = (unsigned int)toc;
            SyncDCache(toc, toc + 1023);
            r = rpc_call(s, CMD_GETTOC, 16, RPC_WAIT);
        }
        cmd_unlock(s, CMD_GETTOC);
    }
    return r;
}

int sceCdMmode(int media)
{
    return 1;
}

int sceCdPause(void)
{
    return cmd_call(CMD_PAUSE, RPC_ASYNC);
}

int sceCdReadIOPm(unsigned int lsn, unsigned int sectors, void *buf, sceCdRMode *mode)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;

    if (cmd_lock(s, CMD_READIOPM) < 0) {
        r = 0;
    } else {
        if (buf == 0 || mode == 0) {
            r = 0;
            s->error = SCECdErPRM;
        } else if ((unsigned int)buf & 3) {
            r = 0;
            s->error = SCECdErIPI;
        } else {
            r = 1;
            if (sectors != 0) {
                args = &s->args;
                args->read.mode = *mode;
                args->read.lsn = lsn;
                args->read.sectors = sectors;
                args->read.buf = buf;
                r = rpc_call(s, CMD_READIOPM, 16, RPC_ASYNC);
            }
        }
        cmd_unlock(s, CMD_READIOPM);
    }
    return r;
}

int sceCdRead(unsigned int lsn, unsigned int sectors, void *buf, sceCdRMode *mode)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;

    if (cmd_lock(s, CMD_READ) < 0) {
        r = 0;
    } else {
        if (buf == 0 || mode == 0) {
            r = 0;
            s->error = SCECdErPRM;
        } else if ((unsigned int)buf & 15) {
            r = 0;
            s->error = SCECdErIPI;
        } else {
            r = 1;
            if (sectors != 0) {
                int flags = s->mode;

                args = &s->args;
                args->read.mode = *mode;
                args->read.lsn = lsn;
                args->read.sectors = sectors;
                args->read.buf = buf;
                if (!(flags & MODE_NOFLUSH)) {
                    SyncDCache(buf, (char *)buf + sectors * 2048 - 1);
                }
                r = rpc_call(s, CMD_READ, 16, RPC_ASYNC);
            }
        }
        cmd_unlock(s, CMD_READ);
    }
    return r;
}

int sceCdSync(int mode)
{
    CdState *s = &cd;
    CdWait w;
    CdWait *wp = &w;
    CdLink *head;
    int nowait = mode != 0;
    int cmd = CMD_SYNC;
    int r;
    int intr;

    wp->tid = GetThreadId();
    intr = DIntr();
    if (s->cmd == 0) {
        if (s->tid < 0) {
            s->cmd = cmd;
        } else {
            cmd = 0;
        }
        r = 1;
    } else if (s->cmd != CMD_SYNC) {
        r = -1;
    } else {
        r = 0;
        if (!nowait) {
            head = &s->waiters;
            wp->link.next = head->next;
            wp->link.prev = head;
            head->next->prev = &wp->link;
            head->next = &wp->link;
        }
    }
    if (intr) {
        EIntr();
    }
    if (r > 0) {
        if (cmd != CMD_SYNC) {
            r = 0;
        } else {
            s->args.arg[0] = nowait;
            r = rpc_call(s, CMD_SYNC, 16, RPC_WAIT);
            cmd_unlock(s, CMD_SYNC);
        }
    } else if (r < 0) {
        r = 0;
        s->error = SCECdErNORDY;
    } else if (nowait) {
        r = 1;
    } else {
        while (wp->tid != 0) {
            SleepThread();
        }
        r = wp->result;
    }
    return r;
}

int sceCdSearchFile(sceCdlFILE *fp, const char *name)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;
    int len;

    if (cmd_lock(s, CMD_SEARCHFILE) < 0) {
        r = 0;
    } else {
        if (fp == 0 || name == 0) {
            len = 0;
        } else {
            for (len = 0; len < 1024 && name[len] != 0; len++) {
            }
            if (len >= 1024) {
                len = 0;
            }
        }
        if (len == 0) {
            r = 0;
            s->error = SCECdErPRM;
        } else {
            args = &s->args;
            args->arg[1] = len;
            args->arg[0] = (unsigned int)name;
            SyncDCache((char *)name, (char *)name + len - 1);
            if ((r = rpc_call(s, CMD_SEARCHFILE, 48, RPC_WAIT)) == 1) {
                *fp = s->reply.file;
            }
        }
        cmd_unlock(s, CMD_SEARCHFILE);
    }
    return r;
}

int sceCdSeek(unsigned int lsn)
{
    int r = 0;

    if (cmd_lock(&cd, CMD_SEEK) >= 0) {
        cd.args.arg[0] = lsn;
        r = rpc_call(&cd, CMD_SEEK, 16, RPC_ASYNC);
        cmd_unlock(&cd, CMD_SEEK);
    }
    return r;
}

int sceCdStandby(void)
{
    return cmd_call(CMD_STANDBY, RPC_ASYNC);
}

int sceCdStatus(void)
{
    return cmd_call(CMD_STATUS, RPC_WAIT);
}

int sceCdStop(void)
{
    return cmd_call(CMD_STOP, RPC_ASYNC);
}

int sceCdTrayReq(unsigned int mode, unsigned int *traycnt)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;

    if (cmd_lock(s, CMD_TRAYREQ) < 0) {
        r = 0;
    } else {
        if (mode > SCECdTrayCheck || traycnt == 0) {
            r = 0;
            s->error = SCECdErPRM;
        } else {
            args = &s->args;
            args->arg[0] = mode;
            args->read.buf = traycnt;
            if ((r = rpc_call(s, CMD_TRAYREQ, 16, RPC_WAIT)) >= 0) {
                *traycnt = s->reply.data.word[1];
            }
        }
        cmd_unlock(s, CMD_TRAYREQ);
    }
    return r;
}

int sceCdStInit(unsigned int bufmax, unsigned int bankmax, void *buf)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;
    unsigned int banksize;

    if (cmd_lock(s, CMD_STINIT) < 0) {
        r = 0;
    } else {
        if (bufmax == 0 || bankmax == 0 || buf == 0 || ((unsigned int)buf & 3)) {
            r = 0;
            s->error = SCECdErPRM;
        } else {
            banksize = bufmax / bankmax;
            args = &s->args;
            args->read.buf = buf;
            args->arg[0] = bufmax;
            args->arg[1] = banksize ? banksize : 1;
            r = rpc_call(s, CMD_STINIT, 16, RPC_WAIT);
        }
        cmd_unlock(s, CMD_STINIT);
    }
    return r;
}

int sceCdStRead(unsigned int sectors, void *buf, unsigned int mode, int *err)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;

    if (cmd_lock(s, CMD_STREAD) < 0) {
        if (err) {
            *err = SCECdErNORDY;
        }
        r = 0;
    } else {
        if (buf == 0 || mode > STMBLK || err == 0) {
            r = 0;
            s->error = SCECdErPRM;
        } else if ((unsigned int)buf & 15) {
            r = 0;
            s->error = SCECdErIPI;
        } else {
            r = 1;
            if (sectors != 0) {
                int flags = s->mode;

                args = &s->args;
                args->arg[0] = mode;
                args->arg[1] = sectors;
                args->read.buf = buf;
                args->arg[3] = (unsigned int)err;
                if (!(flags & MODE_NOFLUSH)) {
                    SyncDCache(buf, (char *)buf + sectors * 2048 - 1);
                }
                r = rpc_call(s, CMD_STREAD, 16, RPC_WAIT);
                *err = s->reply.error;
            }
        }
        cmd_unlock(s, CMD_STREAD);
    }
    return r;
}

int sceCdStSeek(unsigned int lsn)
{
    int r = 0;

    if (cmd_lock(&cd, CMD_STSEEK) >= 0) {
        cd.args.arg[0] = lsn;
        r = rpc_call(&cd, CMD_STSEEK, 16, RPC_WAIT);
        cmd_unlock(&cd, CMD_STSEEK);
    }
    return r;
}

int sceCdStStart(unsigned int lsn, sceCdRMode *mode)
{
    CdState *s = &cd;
    CdArgs *args;
    int r;

    if (cmd_lock(s, CMD_STSTART) < 0) {
        r = 0;
    } else {
        if (mode == 0) {
            r = 0;
            s->error = SCECdErPRM;
        } else {
            args = &s->args;
            args->read.mode = *mode;
            args->arg[0] = lsn;
            r = rpc_call(s, CMD_STSTART, 16, RPC_WAIT);
        }
        cmd_unlock(s, CMD_STSTART);
    }
    return r;
}

int sceCdStStat(void)
{
    return cmd_call(CMD_STSTAT, RPC_WAIT);
}

int sceCdStStop(void)
{
    return cmd_call(CMD_STSTOP, RPC_WAIT);
}

int sceCdStPause(void)
{
    return cmd_call(CMD_STPAUSE, RPC_WAIT);
}

int sceCdStResume(void)
{
    return cmd_call(CMD_STRESUME, RPC_WAIT);
}

int sceCdReadClock(sceCdCLOCK *rtc)
{
    CdState *s = &cd;
    int r;

    if (rtc == 0 || cmd_lock(s, CMD_READCLOCK) < 0) {
        r = 0;
    } else {
        if ((r = rpc_call(s, CMD_READCLOCK, 16, RPC_WAIT)) == 1) {
            *rtc = s->reply.data.clock;
        }
        cmd_unlock(s, CMD_READCLOCK);
    }
    return r;
}

int accdvd_set_mode(int mode)
{
    int old = cd.mode;

    cd.mode = mode;
    return old;
}

int sceCdLayerSearchFile(sceCdlFILE *fp, const char *name, int layer)
{
    if (layer == 0) {
        return sceCdSearchFile(fp, name);
    }
    return 0;
}
