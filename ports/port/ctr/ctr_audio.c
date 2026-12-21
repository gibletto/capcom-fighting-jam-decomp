/* ctr_audio.c  The 3DS's sound out: each vertical blank's samples (snd.c's, 48 kHz stereo) queued to NDSP on one
   channel. The queue is kept about three frames long: the screen's refresh (59.83 Hz) is a little slower than the
   game's (59.94 Hz), so a frame's samples are left out now and then when it grows past six, and the sound fades
   in again after it runs dry. */
#include <string.h>

#include <3ds.h>

#include "ctr_audio.h"
#include "host.h"
#include "snd.h"

#define CHANNEL 0
#define BUFS 12
#define BUF_SAMPLES 1024 /* stereo samples: a frame's 800 or 801 */
#define QUEUE_MAX 6

static int on;
static float gain = 1.0f; /* the volume's */
static ndspWaveBuf wave[BUFS];
static int16_t *pcm;
static int next;
static unsigned dropped, dry;

void ctr_audio_start(void)
{
    float mix[12];

    if (!snd_enabled()) {
        return;
    }
    if (R_FAILED(ndspInit())) {
        host_log("sound: no NDSP (is sdmc:/3ds/dspfirm.cdc there?)");
        return;
    }
    pcm = linearAlloc(BUFS * BUF_SAMPLES * 4);
    if (pcm == NULL) {
        ndspExit();
        host_log("sound: no linear memory");
        return;
    }
    memset(pcm, 0, BUFS * BUF_SAMPLES * 4);
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(CHANNEL);
    ndspChnSetInterp(CHANNEL, NDSP_INTERP_LINEAR);
    ndspChnSetRate(CHANNEL, SND_RATE);
    ndspChnSetFormat(CHANNEL, NDSP_FORMAT_STEREO_PCM16);
    memset(mix, 0, sizeof mix);
    mix[0] = mix[1] = gain;
    ndspChnSetMix(CHANNEL, mix);
    memset(wave, 0, sizeof wave);
    for (int i = 0; i < BUFS; i++) {
        wave[i].data_vaddr = pcm + i * BUF_SAMPLES * 2;
        wave[i].status = NDSP_WBUF_DONE;
    }
    on = 1;
}

static int queued(void)
{
    int n = 0;

    for (int i = 0; i < BUFS; i++) {
        n += wave[i].status == NDSP_WBUF_QUEUED || wave[i].status == NDSP_WBUF_PLAYING;
    }
    return n;
}

void ctr_audio_frame(void)
{
    const int16_t *in;
    int n, q;
    ndspWaveBuf *w;

    if (!on) {
        return;
    }
    n = snd_frame(&in);
    if (n <= 0) {
        return;
    }
    q = queued();
    if (q >= QUEUE_MAX) {
        dropped++;
        return;
    }
    dry += q == 0;
    w = &wave[next];
    if (w->status != NDSP_WBUF_DONE && w->status != NDSP_WBUF_FREE) {
        dropped++;
        return;
    }
    n = n > BUF_SAMPLES ? BUF_SAMPLES : n;
    memcpy(w->data_pcm16, in, (size_t)n * 4);
    if (q == 0) { /* after a gap: faded in */
        int16_t *p = w->data_pcm16;
        int k, fade = n < 64 ? n : 64;

        for (k = 0; k < fade; k++) {
            p[k * 2] = (int16_t)(p[k * 2] * k / fade);
            p[k * 2 + 1] = (int16_t)(p[k * 2 + 1] * k / fade);
        }
    }
    w->nsamples = (u32)n;
    DSP_FlushDataCache(w->data_pcm16, (u32)n * 4);
    ndspChnWaveBufAdd(CHANNEL, w);
    next = (next + 1) % BUFS;
}

void ctr_audio_end(void)
{
    if (!on) {
        return;
    }
    host_log("sound: %u frames left out (the queue full), %u times run dry", dropped, dry);
    ndspChnWaveBufClear(CHANNEL);
    ndspExit();
    linearFree(pcm);
    on = 0;
}

void ctr_audio_volume(int percent)
{
    float mix[12];

    gain = (float)percent / 100.0f;
    if (on) {
        memset(mix, 0, sizeof mix);
        mix[0] = mix[1] = gain;
        ndspChnSetMix(CHANNEL, mix);
    }
}
