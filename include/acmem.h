/* The System 246 board's memory library (acMem): transfers between the EE and the board's backup and I/O memory,
   run by the IOP's ACMEM module. */
#ifndef ACMEM_H
#define ACMEM_H

typedef void (*AC_MEM_DONE)(void *arg, int result);

/* a transfer channel */
typedef struct {
    AC_MEM_DONE done; /* 0x0: called with arg and the result once a request has finished */
    void *arg;        /* 0x4 */
    int timeout;      /* 0x8 */
    int state;        /* 0xC */
} AC_MEM;

/* one transfer; a request is an array of them, at least 16-byte aligned */
typedef struct {
    int reserved; /* 0x0 */
    void *src;    /* 0x4 */
    void *dst;    /* 0x8 */
    int size;     /* 0xC */
} AC_MEM_REQ;

int acMemInit(int param); /* binds the library to ACMEM: below 0 on an error */
AC_MEM *acMemSetup(AC_MEM *mem, AC_MEM_DONE done, void *arg, int mode); /* mem, set up as a channel */
int acMemRequest(AC_MEM *mem, AC_MEM_REQ *req, int num); /* num transfers from req: below 0 when refused */

#endif
