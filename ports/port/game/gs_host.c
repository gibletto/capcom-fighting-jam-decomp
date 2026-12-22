/* The DMA controller, the interrupts the foundation library takes from it and the GS, and libgraph's few calls: the
   chains go to the host's GS (port/gs) as they're sent, and the channel's interrupt follows each. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decomp.h"
#include "gs.h"
#include "gs_gpu.h"
#include "gs_pipe.h"
#include "host.h"

static sceDmaChan dma_chans[10];
static int (*dmac_handler[10])(int);
static int dmac_enabled[10];
static int (*intc_gs_handler)(int);
static int intc_gs_enabled;

int AddDmacHandler(int channel, int (*handler)(int), int next)
{
    (void)next;
    dmac_handler[channel % 10] = handler;
    return channel + 1;
}

int EnableDmac(int channel)
{
    dmac_enabled[channel % 10] = 1;
    return 1;
}

int DisableDmac(int channel)
{
    dmac_enabled[channel % 10] = 0;
    return 1;
}

int AddIntcHandler(int cause, int (*handler)(int), int next)
{
    (void)next;
    if (cause == INTC_GS) {
        intc_gs_handler = handler;
    }
    return cause + 1;
}

int EnableIntc(int cause)
{
    if (cause == INTC_GS) {
        intc_gs_enabled = 1;
    }
    return 1;
}

int DisableIntc(int cause)
{
    if (cause == INTC_GS) {
        intc_gs_enabled = 0;
    }
    return 1;
}

int iEnableIntc(int cause)
{
    return EnableIntc(cause);
}

int iDisableIntc(int cause)
{
    return DisableIntc(cause);
}

int sceDmaReset(int mode)
{
    (void)mode;
    return 0;
}

sceDmaChan *sceDmaGetChan(int id)
{
    return &dma_chans[id];
}

/* the sends the handlers make while one is running wait their turn */
static struct {
    int channel, tte, tie;
    const void *tag;
} sends[16];
static int nsends, sending;

static unsigned int chcr_adrs(int channel)
{
    static const unsigned int adrs[10] = {
        0x10008000, 0x10009000, 0x1000A000, 0x1000B000, 0x1000B400,
        0x1000C000, 0x1000C400, 0x1000C800, 0x1000D000, 0x1000D400,
    };

    return adrs[channel];
}

void sceDmaSend(sceDmaChan *d, void *tag)
{
    int channel = (int)(d - dma_chans);

    if (channel != 1 && channel != 2) {
        return;
    }
    if (nsends == 16) {
        host_fatal("sceDmaSend: more than 16 sends waiting");
    }
    sends[nsends].channel = channel;
    sends[nsends].tte = d->chcr.TTE;
    sends[nsends].tie = d->chcr.TIE;
    sends[nsends].tag = tag;
    nsends++;
    if (sending) {
        return;
    }
    sending = 1;
    while (nsends > 0) {
        int ch = sends[0].channel, tte = sends[0].tte, tie = sends[0].tie;
        const void *t = sends[0].tag;
        volatile unsigned int *chcr;

        memmove(&sends[0], &sends[1], sizeof sends[0] * (size_t)(nsends - 1));
        nsends--;
        gs_dma_chain(ch, t, tte, tie);
        /* the channel's stopped, its CHCR holding the last tag's top half */
        chcr = host_ee_reg(chcr_adrs(ch));
        *chcr = (gs_dma_last_tag & 0xFFFF0000) | (tie << 7) | (tte << 6) | (1 << 2) | 1;
        if (gs_finish_taken()) {
            if (intc_gs_handler != NULL && intc_gs_enabled) {
                intc_gs_handler(INTC_GS);
            }
        }
        if (dmac_handler[ch] != NULL && dmac_enabled[ch]) {
            dmac_handler[ch](ch);
        }
    }
    sending = 0;
}

void sceDmaSendN(sceDmaChan *d, void *addr, int size)
{
    int channel = (int)(d - dma_chans);

    if (channel == 1 || channel == 2) {
        gs_dma_normal(channel, addr, size);
    }
}

void sceDmaRecvN(sceDmaChan *d, void *addr, int size)
{
    (void)d;
    gs_read_back(addr, size);
}

int sceDmaSync(sceDmaChan *d, int mode, int timeout)
{
    (void)d;
    (void)mode;
    (void)timeout;
    return 0;
}

void sceVpu0Reset(void)
{
}

void sceGsResetPath(void)
{
}

void sceGsResetGraph(short mode, short inter, short omode, short ffmode)
{
    (void)mode;
    (void)inter;
    (void)omode;
    (void)ffmode;
}

/* libgraph's image load: the host keeps the transfer's registers in the packet's place */
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w, short h)
{
    uint64_t *q = (uint64_t *)lp;

    memset(lp, 0, sizeof *lp);
    q[2] = (uint64_t)(dbp & 0x3FFF) << 32 | (uint64_t)(dbw & 0x3F) << 48 | (uint64_t)(dpsm & 0x3F) << 56;
    q[3] = GS_BITBLTBUF;
    q[4] = (uint64_t)(x & 0x7FF) << 32 | (uint64_t)(y & 0x7FF) << 48;
    q[5] = GS_TRXPOS;
    q[6] = (uint64_t)(w & 0xFFF) | (uint64_t)(h & 0xFFF) << 32;
    q[7] = GS_TRXREG;
    q[8] = 0;
    q[9] = GS_TRXDIR;
    return 0;
}

int sceGsExecLoadImage(sceGsLoadImage *lp, long128 *srcaddr)
{
#ifdef CFJ_NO_GS /* (the foundation library's clear of VRAM: there's none) */
    (void)lp;
    (void)srcaddr;
    return 0;
#else
    const uint64_t *q = (const uint64_t *)lp;
    uint32_t psm = (uint32_t)(q[2] >> 56) & 0x3F;
    uint32_t w = (uint32_t)q[6] & 0xFFF, h = (uint32_t)(q[6] >> 32) & 0xFFF;
    uint32_t bits = psm == GS_PSMCT24 || psm == GS_PSMZ24 ? 24 : gs_pixel_bits(psm);
    uint32_t qwc = (w * h * bits / 8 + 15) / 16;
    uint32_t tag[4];

    gs_write_reg(GS_BITBLTBUF, q[2]);
    gs_write_reg(GS_TRXPOS, q[4]);
    gs_write_reg(GS_TRXREG, q[6]);
    gs_write_reg(GS_TRXDIR, q[8]);
    /* an IMAGE tag for the data, as the packet's second tag */
    tag[0] = qwc | 0x8000;
    tag[1] = 2u << 26;
    tag[2] = 0;
    tag[3] = 0;
    gs_gif(tag, 1);
    gs_gif((const uint32_t *)srcaddr, (int)qwc);
    return 0;
#endif
}

#ifndef CFJ_NO_GS
/* with gs_pipe: the registers as they were at the vertical blank the GS side's thread is up to */
static GSCrtc crtc_sent;

static void crtc_job(void *data, size_t n)
{
    memcpy(&crtc_sent, data, n);
}
#endif

static void crtc_read(GSCrtc *crtc)
{
    crtc->pmode = *(volatile uint64_t *)host_ee_reg(0x12000000);
    crtc->dispfb1 = *(volatile uint64_t *)host_ee_reg(0x12000070);
    crtc->display1 = *(volatile uint64_t *)host_ee_reg(0x12000080);
    crtc->dispfb2 = *(volatile uint64_t *)host_ee_reg(0x12000090);
    crtc->display2 = *(volatile uint64_t *)host_ee_reg(0x120000A0);
    crtc->bgcolor = *(volatile uint64_t *)host_ee_reg(0x120000E0);
}

void gs_host_crtc(GSCrtc *crtc)
{
#ifndef CFJ_NO_GS
    if (gs_pipe_here()) {
        *crtc = crtc_sent;
        return;
    }
#endif
    crtc_read(crtc);
}

#ifdef CFJ_NO_GS /* (the picture is the renderer's: gs_host_shot_hook) */

void gs_host_vsync(void)
{
}

int gs_host_picture(uint32_t *pic, int max_w, int max_h, int *w, int *h)
{
    (void)pic;
    (void)max_w;
    (void)max_h;
    (void)w;
    (void)h;
    return 0;
}

#else

void gs_host_vsync(void)
{
    GSCrtc crtc;

    if (gs_pipe_away()) {
        crtc_read(&crtc);
        gs_pipe_post(crtc_job, &crtc, sizeof crtc);
    }
}

typedef struct {
    uint32_t *pic;
    int max_w, max_h, *w, *h;
    const char *path;
    int ok;
} Picture;

static void picture_job(void *arg)
{
    Picture *p = arg;

    p->ok = p->path != NULL ? gs_host_shot(p->path) : gs_host_picture(p->pic, p->max_w, p->max_h, p->w, p->h);
}

int gs_host_picture(uint32_t *pic, int max_w, int max_h, int *w, int *h)
{
    GSCrtc crtc;

    if (gs_pipe_away()) {
        Picture p;

        p.pic = pic;
        p.max_w = max_w;
        p.max_h = max_h;
        p.w = w;
        p.h = h;
        p.path = NULL;
        gs_pipe_call(picture_job, &p);
        return p.ok;
    }

    gs_host_crtc(&crtc);
    return gs_display(pic, max_w, max_h, w, h, &crtc) && *w > 0 && *h > 0;
}

#endif

/* pic (w by h, 0xRRGGBB) as a 24-bit BMP */
int host_write_bmp(const char *path, const uint32_t *pic, int w, int h)
{
    int x, y, row = (w * 3 + 3) & ~3;
    uint8_t head[54], *line;
    FILE *f;

    line = calloc((size_t)row, 1);
    f = line != NULL ? fopen(path, "wb") : NULL;
    if (f == NULL) {
        free(line);
        return 0;
    }
    memset(head, 0, sizeof head);
    head[0] = 'B';
    head[1] = 'M';
#define PUT32(o, v) (head[o] = (uint8_t)(v), head[o + 1] = (uint8_t)((v) >> 8), head[o + 2] = (uint8_t)((v) >> 16), \
                     head[o + 3] = (uint8_t)((v) >> 24))
    PUT32(2, 54 + row * h);
    PUT32(10, 54);
    PUT32(14, 40);
    PUT32(18, w);
    PUT32(22, h);
    head[26] = 1;
    head[28] = 24;
    PUT32(34, row * h);
#undef PUT32
    fwrite(head, 1, sizeof head, f);
    for (y = h - 1; y >= 0; y--) {
        for (x = 0; x < w; x++) {
            uint32_t c = pic[(size_t)y * w + x];

            line[x * 3] = (uint8_t)c;
            line[x * 3 + 1] = (uint8_t)(c >> 8);
            line[x * 3 + 2] = (uint8_t)(c >> 16);
        }
        fwrite(line, 1, (size_t)row, f);
    }
    fclose(f);
    free(line);
    return 1;
}

int (*gs_host_shot_hook)(const char *path);

/* the displayed picture, as a 24-bit BMP: the front end's renderer's if it has its own, else the memory's */
int gs_host_shot(const char *path)
{
    static uint32_t *pic; /* (made at the first shot: 4 MB) */
    int w, h;

#ifndef CFJ_NO_GS
    if (gs_pipe_away()) {
        Picture p;

        p.path = path;
        gs_pipe_call(picture_job, &p);
        return p.ok;
    }
#endif
    if (gs_host_shot_hook != NULL) {
        return gs_host_shot_hook(path);
    }
    if (pic == NULL && (pic = malloc(1024 * 1024 * 4)) == NULL) {
        return 0;
    }
    if (!gs_host_picture(pic, 1024, 1024, &w, &h)) {
        return 0;
    }
    return host_write_bmp(path, pic, w, h);
}
