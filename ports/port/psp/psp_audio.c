/* psp_audio.c  The PSP's sound out: each frame's samples (port/snd) queued for a thread of its own, which plays them
   through the sample rate converter's channel at 48 kHz, BLOCK samples at a time, up to 0.5% faster or slower to
   hold the queue near three frames against the drift between the screen's clock and the sound's. Where the queue
   runs dry (a load, a slow frame), silence fills it and the next frame fades in. */
#include <stdint.h>
#include <string.h>

#include <pspaudio.h>
#include <pspkernel.h>
#include <pspthreadman.h>

#include "host.h"
#include "psp_audio.h"
#include "snd.h"

#define BLOCK 512                /* stereo samples a block played */
#define RING 8192                /* stereo samples queued at most (a power of 2) */
#define TARGET (3 * 801)         /* samples kept queued */
#define FADE 128                 /* samples brought up from silence after the queue ran dry */

static int16_t ring[RING][2];
static volatile uint32_t put, got; /* written and read, counting from the start (the ring's index & (RING - 1)) */
static uint32_t pos;               /* the next sample's place after got, in 16.16 fixed point */
static int16_t block[2][BLOCK][2] __attribute__((aligned(64)));
static volatile int running;
static SceUID thread = -1;
static int volume = PSP_AUDIO_VOLUME_MAX;
static unsigned dry, dropped;

/* a block's samples from the ring, its step (1 sample a sample) nudged by how far the queue is from TARGET */
static void fill(int16_t (*out)[2])
{
    static int fade = FADE;
    int have = (int)(put - got), i;
    /* (in 16.16 fixed point, as the CPU has no double precision: 1 + (have - TARGET) / TARGET * 0.005) */
    int step = 65536 + (int)((int64_t)(have - TARGET) * 328 / TARGET);

    step = step < 65208 ? 65208 : step > 65864 ? 65864 : step;
    for (i = 0; i < BLOCK; i++) {
        uint32_t at = got + (pos >> 16);

        if (at + 1 >= put) {
            out[i][0] = out[i][1] = 0;
            if (fade == FADE) {
                dry++;
            }
            fade = 0;
            continue;
        }
        {
            const int16_t *a = ring[at & (RING - 1)], *b = ring[(at + 1) & (RING - 1)];
            int f = (int)(pos & 0xFFFF) >> 1, k; /* (15 bits, so the product fits) */

            for (k = 0; k < 2; k++) {
                int v = a[k] + (((b[k] - a[k]) * f) >> 15);

                out[i][k] = (int16_t)(fade < FADE ? v * fade / FADE : v);
            }
        }
        if (fade < FADE) {
            fade++;
        }
        pos += (uint32_t)step;
    }
    got += pos >> 16;
    pos &= 0xFFFF;
}

static int out_thread(SceSize args, void *argp)
{
    int b = 0;

    (void)args;
    (void)argp;
    while (running) {
        fill(block[b]);
        sceAudioSRCOutputBlocking(volume, block[b]);
        b ^= 1;
    }
    return 0;
}

void psp_audio_start(int percent)
{
    if (!snd_enabled()) {
        return;
    }
    psp_audio_volume(percent);
    if (sceAudioSRCChReserve(BLOCK, SND_RATE, 2) < 0) {
        host_log("audio: no channel");
        return;
    }
    running = 1;
    thread = sceKernelCreateThread("audio", out_thread, 0x12, 0x4000, PSP_THREAD_ATTR_USER, NULL);
    if (thread < 0) {
        host_log("audio: no thread");
        running = 0;
        sceAudioSRCChRelease();
        return;
    }
    sceKernelStartThread(thread, 0, NULL);
}

void psp_audio_volume(int percent)
{
    percent = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    volume = PSP_AUDIO_VOLUME_MAX * percent / 100;
}

void psp_audio_frame(void)
{
    const int16_t *s;
    int n = snd_frame(&s), i;

    if (!running) {
        return;
    }
    if (put - got + (uint32_t)n > RING) {
        dropped++;
        return;
    }
    for (i = 0; i < n; i++) {
        ring[(put + (uint32_t)i) & (RING - 1)][0] = s[2 * i];
        ring[(put + (uint32_t)i) & (RING - 1)][1] = s[2 * i + 1];
    }
    put += (uint32_t)n;
}

void psp_audio_end(void)
{
    if (!running) {
        return;
    }
    running = 0;
    sceKernelWaitThreadEnd(thread, NULL);
    sceKernelDeleteThread(thread);
    sceAudioSRCChRelease();
    host_log("audio: ran dry %u times, %u frames dropped", dry, dropped);
}
