/* SCE's libkernl: the TTY over DECI2, to and from the host's console. */
#include "eekernel.h"
#include "deci2.h"

#define PROTO_TTY 0x210 /* the TTY's DECI2 protocol */
#define TTY_MAX 256     /* the characters in a packet */

/* the TTY's buffers, seen uncached */
#define UNCACHED(p) ((char *)((unsigned int)(p) | 0x20000000))

/* a DECI2 packet's header, and the TTY's word after it */
typedef struct {
    unsigned short len;
    unsigned short rsvd;
    unsigned short proto;
    unsigned char src;
    unsigned char dest;
    unsigned int ttyno;
} TTY_HDR;

/* a ring of the characters the host sent */
typedef struct {
    int size;
    volatile int count; /* the DECI2 handler adds to it */
    char *rp;
    char *wp;
    char buf[256];
} QUEUE;

/* the TTY's socket and the packets in flight; the DECI2 handler changes them as well */
typedef struct {
    volatile int socket;
    volatile int wlen; /* the bytes still to send */
    volatile int rlen; /* the bytes received of a packet */
    volatile int wait; /* a packet being sent */
    char *wptr;        /* the next byte to send */
    char *rbuf;
    QUEUE *q;
} TTYINFO;

static TTYINFO tinfo;
/* the packets, on cache lines: they are read and written uncached */
static char wbuf[TTY_MAX + 0x40] __attribute__((aligned(64)));
static char rbuf[TTY_MAX + 0x40] __attribute__((aligned(64)));

static QUEUE *QueueInit(int size)
{
    static QUEUE q;

    q.size = size;
    q.count = 0;
    q.rp = q.wp = q.buf;
    return &q;
}

static void QueuePeekWriteDone(QUEUE *q)
{
    q->count++;
    if (++q->wp == &q->buf[q->size]) {
        q->wp = q->buf;
    }
}

static void QueuePeekReadDone(QUEUE *q)
{
    q->count--;
    if (++q->rp == &q->buf[q->size]) {
        q->rp = q->buf;
    }
}

static void sceTtyHandler(int event, int param, void *opt)
{
    TTYINFO *ti = opt;
    TTY_HDR *hdr;
    int i;
    int ret;

    switch (event) {
    case DECI2_READ:
    case DECI2_READDONE:
        if (param != 0) {
            if ((unsigned int)(ti->rlen + param) > sizeof(rbuf)) {
                kprintf("TTY: packet size larger than expect\n");
            }
            i = sceDeci2ExRecv(ti->socket, ti->rbuf + ti->rlen, param);
            if (i < 0) {
                kprintf("TTY: receive error");
            }
            ti->rlen += i;

        } else {
            hdr = (TTY_HDR *)ti->rbuf;
            for (i = sizeof(TTY_HDR); i < hdr->len; i++) {
                *ti->q->wp = ti->rbuf[i];
                QueuePeekWriteDone(ti->q);
            }
            ti->rlen = 0;
        }
        break;
    case DECI2_WRITE:
        ret = sceDeci2ExSend(ti->socket, ti->wptr, ti->wlen);
        if (ret < 0) {
            kprintf("TTY: send err %d\n", ret);
            ti->wait = 0;
        } else {
            ti->wptr += ret;
            ti->wlen -= ret;
        }
        break;
    case DECI2_WRITEDONE:
        if (ti->wlen != 0) {
            kprintf("TTY: err ti->wlen=%08x\n", ti->wlen);
        }
        ti->wait = 0;
        break;
    }
}

int sceTtyWrite(const char *buf, int len)
{
    TTY_HDR *hdr;
    char *p;
    int intr;
    int n = 0;
    int done = 0;

    if (tinfo.wait) {
        return -1;
    }
    intr = DIntr();
    tinfo.wait = 1;
    tinfo.wptr = UNCACHED(wbuf);
    hdr = (TTY_HDR *)tinfo.wptr;
    p = tinfo.wptr + sizeof(TTY_HDR);
    while (len-- != 0) {
        if (*buf == '\n') {
            *p++ = '\r';
            if (++n >= TTY_MAX) {
                break;
            }
        }
        *p++ = *buf++;
        n++;
        done++;
        if (n >= TTY_MAX) {
            break;
        }
    }
    tinfo.wlen = n + sizeof(TTY_HDR);
    hdr->len = tinfo.wlen;
    if (sceDeci2ReqSend(tinfo.socket, hdr->dest) < 0) {
        tinfo.wait = 0;
        if (intr) {
            EIntr();
        }
        return -1;
    }
    while (tinfo.wait) {
        sceDeci2Poll(tinfo.socket);
    }
    if (intr) {
        EIntr();
    }
    return done;
}

int sceTtyRead(char *buf, int len)
{
    int i;

    for (i = 0; i < len; i++) {
        while (tinfo.q->count == 0) {
        }
        buf[i] = *tinfo.q->rp;
        QueuePeekReadDone(tinfo.q);
        if (buf[i] == '\n' || buf[i] == '\r') {
            return i + 1;
        }
    }
    return i;
}

int sceTtyInit(void)
{
    TTY_HDR *hdr;

    FlushCache(WRITEBACK_DCACHE);
    tinfo.socket = sceDeci2Open(PROTO_TTY, &tinfo, sceTtyHandler);
    if (tinfo.socket < 0) {
        return 0;
    }
    tinfo.wait = 0;
    tinfo.wlen = 0;
    tinfo.rlen = 0;
    tinfo.rbuf = UNCACHED(rbuf);
    tinfo.wptr = UNCACHED(wbuf);

    hdr = (TTY_HDR *)tinfo.wptr;
    hdr->rsvd = 0;
    hdr->proto = PROTO_TTY;
    hdr->src = 'E';
    hdr->dest = 'H';
    hdr->ttyno = 0;
    tinfo.q = QueueInit(256);
    return 1;
}
