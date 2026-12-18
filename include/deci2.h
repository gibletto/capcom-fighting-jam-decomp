/* The EE's DECI2 sockets to the host debugger, each call a Deci2Call into the kernel. */
#ifndef DECI2_H
#define DECI2_H

/* the events a socket's handler is called with */
#define DECI2_READ 1      /* a packet arrived: param bytes of it to read */
#define DECI2_READDONE 2  /* the packet is all read */
#define DECI2_WRITE 3     /* the packet can be sent */
#define DECI2_WRITEDONE 4 /* the packet is sent */

int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)(int event, int param, void *opt));
int sceDeci2Close(int s);
int sceDeci2ReqSend(int s, char dest);
void sceDeci2Poll(int s);
int sceDeci2GrpOpen(unsigned char group, void *opt, void (*handler)(int event, int param, void *opt));
int sceDeci2GrpClose(int s);
int sceDeci2ExRecv(int s, void *buf, unsigned short len);
int sceDeci2ExSend(int s, void *buf, unsigned short len);
int sceDeci2ExReqSend(int s, char dest);
int sceDeci2ExLock(int s);
int sceDeci2ExUnLock(int s);
int kputs(char *s);

#endif
