/*
 * sce_host.c  Sony's libraries as the kept code and the foundation library call them: the IOP's start-up and
 * modules (all there at once), files on the disc and the arcade's security card, DMA and the GS (the host draws
 * for them), the clock and the memory cards (mcard.c's in port 0).
 */

#include "decomp.h"
#include "host.h"
#include "mcard.h"
#include "state.h"

/* the files sceOpen opens: the disc's ("cdrom0:\\...;1") or the arcade's card ("mc0:...") */
typedef struct {
    int used;
    int disc;      /* the disc_open handle, or -1 */
    uint8_t *data; /* a card file's bytes */
    uint32_t size;
    uint32_t pos;
} SCE_FILE;

static SCE_FILE sce_files[8];

void scePrintf(const char *fmt, ...)
{
    char text[512];
    va_list ap;
    size_t n;

    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    n = strlen(text);
    while (n > 0 && text[n - 1] == '\n') {
        text[--n] = 0;
    }
    host_log("%s", text);
}

void sceSifInitRpc(unsigned int mode)
{
    (void)mode;
}

int sceSifInitIopHeap(void)
{
    return 0;
}

void *sceSifAllocIopHeap(unsigned int size)
{
    static uint8_t iop;

    (void)size;
    return &iop; /* the IOP's: the host never reads it */
}

int sceSifFreeIopHeap(void *addr)
{
    (void)addr;
    return 0;
}

int sceSifRebootIop(const char *img)
{
    (void)img;
    return 1;
}

int sceSifSyncIop(void)
{
    return 1;
}

int sceSifLoadFileReset(void)
{
    return 0;
}

int sceSifLoadModule(const char *filename, int args, const char *argp)
{
    (void)args;
    (void)argp;
    host_log("IOP module %s", filename);
    return 0;
}

int sceSifLoadModuleBuffer(const void *addr, int args, const char *argp)
{
    (void)addr;
    (void)args;
    (void)argp;
    return 0;
}

unsigned int sceSifSetDma(sceSifDmaData *sdd, int len)
{
    (void)sdd;
    (void)len;
    return 1;
}

int sceSifDmaStat(unsigned int id)
{
    (void)id;
    return -1; /* done */
}

int sceFsReset(void)
{
    return 0;
}

int sceOpen(const char *filename, int flag, ...)
{
    int fd;
    SCE_FILE *f;

    (void)flag;
    for (fd = 0; fd < 8 && sce_files[fd].used; fd++) {
    }
    if (fd == 8) {
        return -1;
    }
    f = &sce_files[fd];
    memset(f, 0, sizeof *f);
    f->disc = -1;
    if (!strncmp(filename, "mc0:", 4)) {
        f->data = card_file(filename + 4, &f->size);
        if (f->data == NULL) {
            host_log("sceOpen %s: not on the card", filename);
            return -1;
        }
    } else {
        f->disc = disc_open(filename);
        if (f->disc < 0) {
            host_log("sceOpen %s: not on the disc", filename);
            return -1;
        }
        f->size = disc_size(f->disc);
    }
    f->used = 1;
    return fd;
}

int sceClose(int fd)
{
    SCE_FILE *f = &sce_files[fd];

    if (fd < 0 || fd >= 8 || !f->used) {
        return -1;
    }
    if (f->disc >= 0) {
        disc_close(f->disc);
    }
    free(f->data);
    f->used = 0;
    return 0;
}

int sceRead(int fd, void *buf, int nbyte)
{
    SCE_FILE *f = &sce_files[fd];
    uint32_t n;

    if (fd < 0 || fd >= 8 || !f->used || nbyte < 0) {
        return -1;
    }
    n = f->pos < f->size ? f->size - f->pos : 0;
    if (n > (uint32_t)nbyte) {
        n = (uint32_t)nbyte;
    }
    if (f->disc >= 0) {
        n = (uint32_t)disc_read(f->disc, f->pos, buf, n);
    } else {
        memcpy(buf, f->data + f->pos, n);
    }
    f->pos += n;
    return (int)n;
}

int sceLseek(int fd, int offset, int where)
{
    SCE_FILE *f = &sce_files[fd];

    if (fd < 0 || fd >= 8 || !f->used) {
        return -1;
    }
    switch (where) {
    case SCE_SEEK_SET:
        f->pos = (uint32_t)offset;
        break;
    case SCE_SEEK_CUR:
        f->pos += (uint32_t)offset;
        break;
    default:
        f->pos = f->size + (uint32_t)offset;
        break;
    }
    return (int)f->pos;
}

void FlushCache(int operation)
{
    (void)operation;
}

void iFlushCache(int operation)
{
    (void)operation;
}

void SyncDCache(void *start, void *end)
{
    (void)start;
    (void)end;
}

int sceCdInit(int init_mode)
{
    (void)init_mode;
    return 1;
}

int sceCdMmode(int media)
{
    (void)media;
    return 1;
}

/* the clock, in BCD: host_date's (a fixed time unless the front end gives the host's) */
static unsigned char bcd(int v)
{
    return (unsigned char)(v / 10 % 10 * 16 + v % 10);
}

int sceCdReadClock(sceCdCLOCK *rtc)
{
    HOST_DATE d;

    host_date(&d);
    memset(rtc, 0, sizeof *rtc);
    rtc->second = bcd(d.second);
    rtc->minute = bcd(d.minute);
    rtc->hour = bcd(d.hour);
    rtc->day = bcd(d.day);
    rtc->month = bcd(d.month);
    rtc->year = bcd(d.year % 100);
    return 1;
}

/* DMA and the GS: gs_host.c */
int sceGsSyncPath(int mode, unsigned short timeout)
{
    (void)mode;
    (void)timeout;
    return 0;
}

/* the field the vertical blank begins: the host's frame always starts the even one */
int sceGsSyncV(int mode)
{
    (void)mode;
    return 0;
}

int (*sceGsSyncVCallback(int (*func)(int)))(int)
{
    (void)func; /* host_main.c calls flPS2VSyncCallback at each vertical blank */
    return NULL;
}

/* the memory cards: mcard.c's in port 0 (host_memcard_path, loaded at sceMcInit), none in port 1. Each call is
   done at once; sceMcSync gives its result. */
static int mc_result;
static int mc_loaded;

void sce_host_restart(void)
{
    mc_loaded = 0;
    mcard_load(NULL);
}

int sceMcInit(void)
{
    if (!mc_loaded) {
        mc_loaded = 1;
        mcard_load(host_memcard_path);
    }
    return 0;
}

int sceMcSync(int mode, int *cmd, int *result)
{
    (void)mode;
    if (cmd != NULL) {
        *cmd = 0;
    }
    if (result != NULL) {
        *result = mc_result;
    }
    return 1;
}

static int mc_port(int port, int slot)
{
    if (port != 0 || slot != 0 || !mcard_present()) {
        mc_result = MCARD_NO_CARD;
        return 0;
    }
    return 1;
}

int sceMcGetInfo(int port, int slot, int *type, int *free, int *format)
{
    *type = 0;
    *free = 0;
    *format = 0;
    if (mc_port(port, slot)) {
        mc_result = mcard_info(type, free, format);
    }
    return 0;
}

int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table)
{
    MCARD_DIRENT ent[16];
    int n, i, got = 0;

    if (!mc_port(port, slot)) {
        return 0;
    }
    /* a few entries at a time into the game's table */
    do {
        n = mcard_getdir(name, got == 0 ? mode : 1, maxent - got < 16 ? maxent - got : 16, ent);
        if (n < 0) {
            mc_result = n;
            return 0;
        }
        for (i = 0; i < n; i++) {
            sceMcTblGetDir *t = &table[got + i];

            memset(t, 0, sizeof *t);
            memcpy(&t->_Create, ent[i].created, 8);
            memcpy(&t->_Modify, ent[i].modified, 8);
            t->_Create.Year = (unsigned short)(ent[i].created[6] | ent[i].created[7] << 8);
            t->_Modify.Year = (unsigned short)(ent[i].modified[6] | ent[i].modified[7] << 8);
            t->FileSizeByte = ent[i].size;
            t->AttrFile = ent[i].attr;
            memcpy(t->EntryName, ent[i].name, sizeof t->EntryName);
        }
        got += n;
    } while (n == 16 && got < maxent);
    mc_result = got;
    return 0;
}

int sceMcOpen(int port, int slot, const char *name, int mode)
{
    if (mc_port(port, slot)) {
        mc_result = mcard_open(name, mode);
    }
    return 0;
}

int sceMcClose(int fd)
{
    mc_result = mcard_close(fd);
    return 0;
}

int sceMcRead(int fd, void *buff, int size)
{
    mc_result = mcard_read(fd, buff, size);
    return 0;
}

int sceMcWrite(int fd, const void *buff, int size)
{
    mc_result = mcard_write(fd, buff, size);
    return 0;
}

int sceMcMkdir(int port, int slot, const char *name)
{
    if (mc_port(port, slot)) {
        mc_result = mcard_mkdir(name);
    }
    return 0;
}

int sceMcDelete(int port, int slot, const char *name)
{
    if (mc_port(port, slot)) {
        mc_result = mcard_delete(name);
    }
    return 0;
}

int sceMcFormat(int port, int slot)
{
    if (mc_port(port, slot)) {
        mc_result = mcard_format();
    }
    return 0;
}

int sceMcUnformat(int port, int slot)
{
    if (mc_port(port, slot)) {
        mc_result = mcard_unformat();
    }
    return 0;
}

/* the pads (libdbc, libpad2, libvib): a DUALSHOCK 2 in each port, host_pad's buttons and sticks */
HOST_PAD host_pad[2] = { { 0, { 0x80, 0x80, 0x80, 0x80 } }, { 0, { 0x80, 0x80, 0x80, 0x80 } } };

int sceDbcInit(void)
{
    return 1;
}

int scePad2Init(int mode)
{
    (void)mode;
    return 1;
}

int scePad2CreateSocket(scePad2SocketParam *param, void *addr)
{
    (void)addr;
    return param->port >= 0 && param->port < 2 ? param->port : -1;
}

int scePad2GetState(int socket_number)
{
    return socket_number >= 0 && socket_number < 2 ? scePad2StateStable : scePad2StateNoLink;
}

/* a DUALSHOCK 2's: the digital buttons, the sticks and the pressures */
int scePad2GetButtonProfile(int socket_number, unsigned char *profile)
{
    (void)socket_number;
    profile[0] = 0xFF;
    profile[1] = 0xFF;
    profile[2] = 0xFF;
    profile[3] = 0xFF;
    return 4;
}

/* the buttons active low, the first byte high; a pressed button's pressure full */
int scePad2Read(int socket_number, unsigned char *data)
{
    const HOST_PAD *p = &host_pad[socket_number];
    int i;

    data[0] = (unsigned char)(~p->buttons >> 8);
    data[1] = (unsigned char)~p->buttons;
    for (i = 0; i < 4; i++) {
        data[2 + i] = p->stick[i];
    }
    for (i = 0; i < 12; i++) {
        data[6 + i] = 0;
    }
    return 18;
}

int sceVibGetProfile(int socket_number, unsigned char *profile)
{
    (void)socket_number;
    profile[0] = 3; /* both motors */
    return 1;
}

int sceVibSetActParam(int socket_number, int profile_size, unsigned char *profile, int data_size, unsigned char *data)
{
    (void)socket_number;
    (void)profile_size;
    (void)profile;
    (void)data_size;
    (void)data;
    return 1;
}

void sce_host_state(void)
{
    state_add(sce_files, sizeof sce_files, "SCE files");
    state_add(&mc_result, sizeof mc_result, "memory card result");
    state_add(host_pad, sizeof host_pad, "pads");
}
