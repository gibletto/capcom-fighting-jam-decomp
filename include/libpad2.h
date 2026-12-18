/* The PS2 library's controller driver (libpad2): sockets on the pads, their states, button profiles and reads. */
#ifndef LIBPAD2_H
#define LIBPAD2_H

/* scePad2GetState's states */
#define scePad2StateNoLink 0
#define scePad2StateStable 1
#define scePad2StateExecCmd 2
#define scePad2StateError 3

/* where a socket reads from */
typedef struct {
    unsigned int option;    /* 0x00 */
    int port;               /* 0x04 */
    int slot;               /* 0x08 */
    int number;             /* 0x0C */
    unsigned char name[16]; /* 0x10 */
} scePad2SocketParam;

int scePad2Init(int mode);
int scePad2End(void);
int scePad2CreateSocket(scePad2SocketParam *param, void *addr);
int scePad2DeleteSocket(int socket_number);
int scePad2Read(int socket_number, unsigned char *data);
int scePad2GetButtonProfile(int socket_number, unsigned char *profile);
int scePad2GetState(int socket_number);
int scePad2GetButtonInfo(int socket_number, unsigned char *data, int button);
void scePad2StateIntToStr(int state, unsigned char *str);

#endif
