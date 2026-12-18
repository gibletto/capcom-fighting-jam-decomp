/* The PS2 library's device bus (libdbc), which libpad2 reads the pads through. */
#ifndef LIBDBC_H
#define LIBDBC_H

#include "sifrpc.h"

/* a socket's device: its type numbers and name */
typedef struct {
    int type[5];
    unsigned char name[16];
} sceDbcSocket;

/* where sceDbcSearchPortSpecific looks */
typedef struct {
    int mode;
    int ret;
    int port;
    int slot;
} sceDbcPortSpecific;

int sceDbcGetModVersion(void);
int sceDbcInit(void);
int sceDbcEnd(void);
int sceDbcSetWorkAddr(void *addr);
int sceDbcCreateSocket(sceDbcSocket *socket, void *buff, void *buff2);
int sceDbcDeleteSocket(int socket_number);
int sceDbcGetDepNumber(int port);
int sceDbcGetConnection(int port);
int sceDbcInitSocket(int socket_number);
int sceDbcResetSocket(int socket_number);
int sceDbcGetDeviceStatus(int socket_number);
int sceDbcSearchPortSpecific(sceDbcPortSpecific *spec);
int sceDbcSRData(int socket_number, unsigned int cmd, int *ssize, unsigned char *sdata, int *rsize,
                 unsigned char *rdata);
int sceDbcSendData(int socket_number, unsigned int cmd, int *size, unsigned char *data);
int sceDbcSendData2(int socket_number, unsigned int cmd, int *size, unsigned char *data);
int sceDbcSendData3(int socket_number, unsigned int cmd, int *size, unsigned char *data, sceSifEndFunc func);
int sceDbcReceiveData(int socket_number, unsigned int cmd, int *size, unsigned char *data);

#endif
