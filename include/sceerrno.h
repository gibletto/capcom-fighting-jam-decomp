/* SCE's error codes: the top bit set over an errno, or over one of the EE kernel library's own numbers. */
#ifndef SCEERRNO_H
#define SCEERRNO_H

#define SCE_ERROR(e) (0x80000000 | (e))

#define SCE_EIO 5
#define SCE_E2BIG 7
#define SCE_EBADF 9
#define SCE_EAGAIN 11
#define SCE_EFAULT 14
#define SCE_EBUSY 16
#define SCE_ENODEV 19
#define SCE_EINVAL 22
#define SCE_ENOBUFS 105

/* the SIF services' errors */
#define SCE_EBINDMISS 0x10000    /* the server can't be bound */
#define SCE_ECALLMISS 0x10001    /* the call failed */
#define SCE_ETYPEMISS 0x10002    /* no such type */
#define SCE_ELOADMISS 0x10003    /* the file did not load */
#define SCE_EVERSIONMISS 0x10004 /* the server's version doesn't go with the library's */

/* the EE kernel library's numbers */
#define SCE_KE_CALLMISS 0x8001       /* the timer not set up yet, or set up already */
#define SCE_KE_ILLEGAL_ID 0x8002     /* an id that names nothing */
#define SCE_KE_NO_SEMA 0x8003        /* no semaphore to be had */
#define SCE_KE_NO_FREE 0x8005        /* none free: counters, alarms */
#define SCE_KE_CPUDI 0x8008          /* the CPU's interrupts are off */
#define SCE_KE_NO_INTRHANDLER 0x9021 /* no interrupt handler to be had */

#endif
