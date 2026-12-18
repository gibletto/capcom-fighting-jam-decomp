/* SCE's libpad2: sockets on the pads through libdbc, each with a double DMA buffer the IOP fills. */
#include "eekernel.h"
#include "libdbc.h"
#include "libpad2.h"
#include "stddef.h"
#include "string.h"

#define PAD2_SOCKET_MAX 16
#define PAD2_BUTTON_MAX 50

/* the command libdbc sends the pad: GetState's */
typedef struct {
    unsigned long func : 14;
    unsigned long dir : 2;
    unsigned long type : 8;
    unsigned long unit : 8;
} PAD2_CMD;

/* where one button's bits are in a read */
typedef struct {
    int exist;
    int size; /* 1 (a digital button) or 8 (a pressure) */
    int byte;
    int bit;
} PAD2_BUTTON;

/* one half of a socket's DMA buffer, the IOP writing one while the other is read */
typedef struct {
    unsigned char state;
    unsigned char pad;
    unsigned char size;  /* the read's bytes */
    unsigned char psize; /* the button profile's, after them */
    int valid;
    int reserved[5];
    unsigned char data[0x60];
    int count; /* how many times the IOP has written it */
} PAD2_DMA;

typedef struct {
    int used;
    int linked;
    int count; /* the DMA count last seen */
    int number;
    PAD2_DMA *buff;
    PAD2_BUTTON button[PAD2_BUTTON_MAX];
} PAD2_SOCKET;

static char __ps2_libinfo__[16] = "PsIIlibpad2 2800";
static int isInit = 0;
static unsigned long count_old = 0; /* unused */

static PAD2_SOCKET sock[PAD2_SOCKET_MAX];

int scePad2LinkDriver(int socket_number);
PAD2_DMA *scePad2GetSide(int socket_number);
PAD2_DMA *scePad2GetSide2(int socket_number);
int scePad2CheckDma(int socket_number);
void scePad2InitDmaDBuff(int socket_number);
int scePad2SetButtonOrder(unsigned char *profile, PAD2_BUTTON *button);

int scePad2Init(int mode)
{
    int i;

    isInit = 1;
    for (i = 0; i < PAD2_SOCKET_MAX; i++) {
        sock[i].used = 0;
        sock[i].linked = 0;
        sock[i].count = 0;
        sock[i].number = 0;
    }
    return 1;
}

int scePad2End(void)
{
    int ret;
    int i;

    isInit = 0;
    for (i = 0; i < PAD2_SOCKET_MAX; i++) {
        if (sock[i].used != 0) {
            ret = scePad2DeleteSocket(i);
            if (ret < 0) {
                return ret;
            }
        }
    }
    return 1;
}

int scePad2CreateSocket(scePad2SocketParam *param, void *addr)
{
    sceDbcSocket socket;
    int ret;

    if ((unsigned int)addr & 0x3F) {
        scePrintf("libpad2: buffer addr is not 64 byte align. %08x\n", addr);
        return -1;
    }
    if (param != NULL) {
        socket.type[0] = param->option;
        socket.type[2] = param->port;
        socket.type[3] = param->slot;
        socket.type[4] = param->number;
        memcpy(socket.name, param->name, sizeof(socket.name));
    } else {
        socket.type[0] = 0;
        socket.type[2] = 0;
        socket.type[3] = 0;
        socket.type[4] = 0;
        socket.name[0] = 0;
    }
    socket.type[1] = 1;
    socket.type[0] |= 1;
    ret = sceDbcCreateSocket(&socket, addr, (char *)addr + sizeof(PAD2_DMA));
    if (ret < 0) {
        return ret;
    }
    sock[ret].used = 1;
    sock[ret].buff = addr;
    scePad2InitDmaDBuff(ret);
    return ret;
}

int scePad2DeleteSocket(int socket_number)
{
    int ret;

    ret = sceDbcDeleteSocket(socket_number);
    if (ret < 0) {
        return ret;
    }
    sock[socket_number].used = 0;
    sock[socket_number].linked = 0;
    sock[socket_number].number = 0;
    return 1;
}

int scePad2Read(int socket_number, unsigned char *data)
{
    PAD2_DMA *p;

    if (sock[socket_number].used == 0) {
        return -1;
    }
    if (sock[socket_number].linked == 0 && scePad2LinkDriver(socket_number) < 0) {
        return -1;
    }
    p = scePad2GetSide(socket_number);
    if (p->size != 0 && p->data != NULL) { /* sic: an array's address, tested all the same */
        memcpy(data, p->data, p->size);
        scePad2SetButtonOrder(&p->data[p->size], sock[socket_number].button);
    }
    if (p->valid == 0) {
        return -1;
    }
    return p->size;
}

int scePad2GetButtonProfile(int socket_number, unsigned char *profile)
{
    PAD2_DMA *p;

    scePad2GetState(socket_number);
    if (sock[socket_number].linked == 0 && scePad2LinkDriver(socket_number) < 0) {
        return -1;
    }
    p = scePad2GetSide2(socket_number);
    if (p->psize != 0 && p->data != NULL) {
        memcpy(profile, &p->data[p->size], p->psize);
        scePad2SetButtonOrder(&p->data[p->size], sock[socket_number].button);
    }
    if (p->valid == 0) {
        return -1;
    }
    return p->psize;
}

int scePad2GetState(int socket_number)
{
    union {
        PAD2_CMD bits;
        unsigned long word;
    } cmd;
    PAD2_DMA *p;
    unsigned char state;
    int size;

    if (sock[socket_number].linked == 0 && scePad2LinkDriver(socket_number) < 0) {
        return 0;
    }
    if (scePad2CheckDma(socket_number) != 0) {
        p = scePad2GetSide2(socket_number);
        if (p->valid == 0 && scePad2LinkDriver(socket_number) < 0) {
            goto lost;
        }
        state = p->state;
    } else {
        cmd.bits.func = 12;
        cmd.bits.dir = 2;
        cmd.bits.type = 1;
        cmd.bits.unit = 1;
        if (sceDbcReceiveData(socket_number, cmd.word, &size, &state) < 0) {
lost:
            sock[socket_number].linked = 0;
            scePad2InitDmaDBuff(socket_number);
            return 0;
        }
    }
    return state;
}

int scePad2GetButtonInfo(int socket_number, unsigned char *data, int button)
{
    PAD2_BUTTON info = sock[socket_number].button[button];
    unsigned char val;

    if (info.exist != 0) {
        switch (info.size) {
        case 1:
            if ((data[info.byte] >> info.bit) & 1) {
                return 0;
            }
            return 1;
        case 8:
            val = data[info.byte] >> info.bit;
            if (info.bit != 0) {
                info.byte++;
                val |= data[info.byte] << (info.size - info.bit);
            }
            return val;
        default:
            return -1;
        }
    }
    return -1;
}

void scePad2InitDmaDBuff(int socket_number)
{
    PAD2_DMA *p = sock[socket_number].buff;
    int i;

    for (i = 0; i < 2; i++, p++) {
        p->state = 0;
        p->count = 0;
        p->pad = 0;
        p->psize = 0;
        p->size = 0;
        p->valid = 0;
        memset(p->data, 0xFF, 0x20);
    }
}

int scePad2LinkDriver(int socket_number)
{
    int ret;

    ret = sceDbcGetDepNumber(socket_number);
    if (ret < 0) {
        return ret;
    }
    sock[socket_number].number = ret;
    sock[socket_number].linked = 1;
    return ret;
}

PAD2_DMA *scePad2GetSide(int socket_number)
{
    PAD2_DMA *side[2];

    side[0] = sock[socket_number].buff;
    side[1] = side[0] + 1;
    SyncDCache(side[0], (char *)side[0] + 0xFF);
    return side[side[0]->count < side[1]->count];
}

PAD2_DMA *scePad2GetSide2(int socket_number)
{
    PAD2_DMA *side[2];

    side[0] = sock[socket_number].buff;
    side[1] = side[0] + 1;
    SyncDCache(side[0], side[0] + 2);
    return side[side[0]->count < side[1]->count];
}

int scePad2CheckDma(int socket_number)
{
    PAD2_DMA *p = scePad2GetSide(socket_number);

    if (p->count == 0 || p->count == sock[socket_number].count) {
        return 0;
    }
    sock[socket_number].count = p->count;
    return 1;
}

int scePad2SetButtonOrder(unsigned char *profile, PAD2_BUTTON *button)
{
    int bit = 0;
    int byte = 0;
    int i;
    int pos = 0;

    for (i = 0; i < 40; i++, button++) {
        if ((*profile >> bit) & 1) {
            button->exist = 1;
            button->byte = byte;
            button->bit = pos;
            if ((i >= 16 && i < 32) || (i >= 35 && i < 39)) {
                button->size = 8;
                byte++;
            } else {
                pos++;
                button->size = 1;
                if ((pos & 7) == 0) {
                    byte++;
                    pos = 0;
                }
            }
        } else {
            button->exist = 0;
            button->byte = 0;
            button->bit = 0;
        }
        bit++;
        if ((bit & 7) == 0) {
            profile++;
            bit = 0;
        }
    }
    return 1;
}

/* by scePad2GetState's states */
static char *Pad2StateStr[4] = { "NOLINK", "STABLE", "EXECCMD" /* sic */, "ERROR" };

void scePad2StateIntToStr(int state, unsigned char *str)
{
    if ((unsigned int)state < 4) {
        strcpy((char *)str, Pad2StateStr[state]);
    } else {
        strcpy((char *)str, "");
    }
}
