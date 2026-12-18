/* SCE's libkernl: the DECI2 calls, each its parameters in words for Deci2Call. */
#include "deci2.h"
#include "eekernel.h"

#define UNCACHED 0x20000000 /* an address's uncached view */

/* Deci2Call's functions */
enum {
    D2_OPEN = 1,
    D2_CLOSE = 2,
    D2_REQSEND = 3,
    D2_POLL = 4,
    D2_KPUTS = 0x10,
    D2_GRPOPEN = 0x20,
    D2_GRPCLOSE = 0x21,
    D2_EXRECV = -5,
    D2_EXSEND = -6,
    D2_EXREQSEND = -7,
    D2_EXLOCK = -8,
    D2_EXUNLOCK = -9
};

static unsigned int userarea[12]; /* the kernel's for an opened socket */

int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)(int event, int param, void *opt))
{
    unsigned int param[4];

    param[0] = protocol;
    param[1] = (unsigned int)opt;
    param[2] = (unsigned int)handler;
    param[3] = (unsigned int)userarea | UNCACHED;
    return Deci2Call(D2_OPEN, param);
}

int sceDeci2Close(int s)
{
    unsigned int param[4];

    param[0] = s;
    return Deci2Call(D2_CLOSE, param);
}

int sceDeci2ReqSend(int s, char dest)
{
    unsigned int param[4];

    param[0] = s;
    param[1] = dest;
    return Deci2Call(D2_REQSEND, param);
}

void sceDeci2Poll(int s)
{
    unsigned int param[4];

    param[0] = s;
    Deci2Call(D2_POLL, param);
}

int sceDeci2GrpOpen(unsigned char group, void *opt, void (*handler)(int event, int param, void *opt))
{
    unsigned int param[5];

    param[0] = group;
    param[1] = (unsigned int)opt;
    param[2] = (unsigned int)handler;
    return Deci2Call(D2_GRPOPEN, param);
}

int sceDeci2GrpClose(int s)
{
    unsigned int param[4];

    param[0] = s;
    return Deci2Call(D2_GRPCLOSE, param);
}

int sceDeci2ExRecv(int s, void *buf, unsigned short len)
{
    unsigned int param[4];

    param[0] = s;
    param[1] = (unsigned int)buf;
    param[2] = len;
    return Deci2Call(D2_EXRECV, param);
}

int sceDeci2ExSend(int s, void *buf, unsigned short len)
{
    unsigned int param[4];

    param[0] = s;
    param[1] = (unsigned int)buf;
    param[2] = len;
    return Deci2Call(D2_EXSEND, param);
}

int sceDeci2ExReqSend(int s, char dest)
{
    unsigned int param[4];

    param[0] = s;
    param[1] = dest;
    return Deci2Call(D2_EXREQSEND, param);
}

int sceDeci2ExLock(int s)
{
    unsigned int param[4];

    param[0] = s;
    return Deci2Call(D2_EXLOCK, param);
}

int sceDeci2ExUnLock(int s)
{
    unsigned int param[4];

    param[0] = s;
    return Deci2Call(D2_EXUNLOCK, param);
}

int kputs(char *s)
{
    unsigned int param[4];

    param[0] = (unsigned int)s;
    return Deci2Call(D2_KPUTS, param);
}
