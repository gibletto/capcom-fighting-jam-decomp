/* snd.c  The game's sound, a vertical blank at a time: 800.8 samples at 48 kHz (59.94 Hz's 1001/60000 s), the SPU's
   voices with the driver's tick every 192 (250 a second), and the music's streams, mixed in the SPU2's two cores.
   It's made on the game's
   thread from what the game sent since the last blank, so a run's sound is the same each time, whatever the host's
   speed; the game never reads it back. It's outside the state: a frame run again after a load (netplay's, a test's)
   makes no sound and moves nothing on, its requests matched against its earlier run's (snd_req.c).
   A front end with a second CPU has a thread of its own make it while the game makes its next frame (snd_worker): from
   the same requests, as one the game makes meanwhile waits for it, so its samples are the same. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "adx_play.h"
#include "cse_drv.h"
#include "host.h"
#include "snd.h"
#include "snd_req.h"
#include "spu.h"

#define TICK_SAMPLES (SND_RATE / 250)
#define FRAME_MAX 802

static int disabled = -1;
static int16_t frame[FRAME_MAX * 2];
static int frame_n;
static uint64_t made; /* samples since the start */
static unsigned blanks;
static int tick_left = TICK_SAMPLES;
static FILE *wav;
static uint32_t wav_samples;
const SND_WORKER *snd_worker;
static int making; /* the worker has a blank's to make, not yet waited for */
#define HEARD_MAX 8
static int16_t heard[HEARD_MAX][FRAME_MAX * 2];
static int heard_n[HEARD_MAX], heard_first, heard_count;
static FILE *parts[2]; /* CFJ_SND_PARTS=PREFIX: the voices' and the streams' sound apart, PREFIX_spu.raw, _adx.raw */
/* the output's high-pass, as PCSX2 makes it (a console's output is AC-coupled): one pole, its corner at 37.5 Hz,
   1 - 2 pi 37.5 / 48000 in Q15. The previous input, and the output in Q16 */
#define HIGHPASS_POLE 32607
static int32_t hp_in[2];
static int64_t hp_out[2];
/* the SPU2's mix: core 0's voices and its PCM input (CRI's streams, mixed and clipped on the IOP) through its master
   volume, clipped, go into core 1 as its external input, beside core 1's voices, through core 1's master volume,
   clipped. Its volumes are the ones the drivers set at their start (SpuCoreInit); the game never changes them, and
   leaves the effects off. 0x3FFF in a master volume is doubled, as for a voice's. */
#define MASTER_VOL 0x7FFE /* MVOL */
#define EXT_VOL 0x7FFF    /* core 1's AVOL */
#define PCM_VOL 0x7FFF    /* core 0's BVOL, CRI's: full, as the music's level against PCSX2's shows */

static int32_t clip(int64_t v)
{
    return v > 32767 ? 32767 : v < -32768 ? -32768 : (int32_t)v;
}

static inline int32_t clip32(int32_t v)
{
    return v > 32767 ? 32767 : v < -32768 ? -32768 : v;
}

/* a sum of voices (past 16 bits) through a 15-bit volume: the product in 64 bits, the result back in 32 */
static inline int32_t volume15(int32_t v, int32_t vol)
{
    return (int32_t)((int64_t)v * vol >> 15);
}

int snd_enabled(void)
{
    if (disabled < 0) {
        const char *e = getenv("CFJ_SOUND");

        disabled = e != NULL && strcmp(e, "0") == 0;
    }
    return !disabled;
}

void snd_disable(void)
{
    disabled = 1;
}

void snd_force_stereo(int on)
{
    cse_drv_force_stereo(on);
    adx_play_force_stereo(on);
}

void snd_start(void)
{
    spu_reset();
    cse_drv_reset();
    adx_play_reset();
    snd_req_reset();
    made = 0;
    blanks = 0;
    tick_left = TICK_SAMPLES;
    memset(hp_in, 0, sizeof hp_in);
    memset(hp_out, 0, sizeof hp_out);
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void wav_header(void)
{
    uint8_t h[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0,
                      0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };

    put32(h + 4, 36 + wav_samples * 4);
    put32(h + 24, SND_RATE);
    put32(h + 28, SND_RATE * 4);
    put32(h + 40, wav_samples * 4);
    fseek(wav, 0, SEEK_SET);
    fwrite(h, 1, sizeof h, wav);
    fseek(wav, 0, SEEK_END);
}

void snd_wav(const char *path)
{
    wav = fopen(path, "wb");
    if (wav == NULL) {
        host_fatal("--wav %s: can't write it", path);
    }
    wav_header();
}

void snd_settle(void)
{
    if (making) {
        snd_worker->wait();
        making = 0;
    }
}

int snd_making(void)
{
    return making;
}

void snd_end(void)
{
    int i;

    snd_settle();
    snd_req_end();
    for (i = 0; i < 2; i++) {
        if (parts[i] != NULL) {
            fclose(parts[i]);
            parts[i] = NULL;
        }
    }
    if (wav != NULL) {
        wav_header();
        fclose(wav);
        wav = NULL;
    }
}

void snd_vsync(void)
{
    uint64_t end;

    snd_settle();
    snd_req_frame(host_vsyncs - 1);
    if (host_replay) {
        return;
    }
    blanks++;
    end = (uint64_t)blanks * SND_RATE * 1001 / 60000;
    frame_n = (int)(end - made);
    made = end;
    if (snd_worker != NULL && adx_play_ready(frame_n)) {
        making = 1;
        snd_worker->start();
    } else {
        snd_make();
    }
}

void snd_make(void)
{
    static int32_t core0[FRAME_MAX * 2], core1[FRAME_MAX * 2], adx[FRAME_MAX * 2];
    int i;

    memset(core0, 0, (size_t)frame_n * 2 * sizeof core0[0]);
    memset(core1, 0, (size_t)frame_n * 2 * sizeof core1[0]);
    for (i = 0; i < frame_n;) {
        /* the voices up to the driver's next tick, which changes them */
        int n = frame_n - i < tick_left ? frame_n - i : tick_left;

        spu_mix(core0 + i * 2, core1 + i * 2, n);
        i += n;
        tick_left -= n;
        if (tick_left == 0) {
            cse_drv_tick();
            tick_left = TICK_SAMPLES;
        }
    }
    if (blanks == 1 && getenv("CFJ_SND_PARTS") != NULL) {
        char name[512];

        snprintf(name, sizeof name, "%s_spu.raw", getenv("CFJ_SND_PARTS"));
        parts[0] = fopen(name, "wb");
        snprintf(name, sizeof name, "%s_adx.raw", getenv("CFJ_SND_PARTS"));
        parts[1] = fopen(name, "wb");
    }
    memset(adx, 0, sizeof adx);
    adx_play_mix(adx, frame_n);
    if (parts[0] != NULL) {
        static int16_t out[FRAME_MAX * 2];

        for (i = 0; i < frame_n * 2; i++) {
            out[i] = (int16_t)clip((int64_t)core0[i] + core1[i]);
        }
        fwrite(out, 4, (size_t)frame_n, parts[0]);
        for (i = 0; i < frame_n * 2; i++) {
            out[i] = (int16_t)clip(adx[i]);
        }
        fwrite(out, 4, (size_t)frame_n, parts[1]);
    }
    for (i = 0; i < frame_n * 2; i++) {
        int c = i & 1;
        int32_t in0, out0, v;

        in0 = clip32(adx[i]) * PCM_VOL >> 15;
        out0 = clip32(volume15(core0[i] + in0, MASTER_VOL));
        v = clip32(volume15(core1[i] + (out0 * EXT_VOL >> 15), MASTER_VOL));
        hp_out[c] = ((int64_t)(v - hp_in[c]) << 16) + hp_out[c] * HIGHPASS_POLE / 32768;
        hp_in[c] = v;
        frame[i] = (int16_t)clip(hp_out[c] >> 16);
    }
    if (!snd_enabled()) { /* made all the same: the streams' ends are the game's to see */
        memset(frame, 0, sizeof frame);
    }
    if (wav != NULL) {
        fwrite(frame, 4, (size_t)frame_n, wav);
        wav_samples += (uint32_t)frame_n;
    }
    if (heard_count == HEARD_MAX) { /* (nobody took them) */
        heard_first = (heard_first + 1) % HEARD_MAX;
        heard_count--;
    }
    i = (heard_first + heard_count++) % HEARD_MAX;
    memcpy(heard[i], frame, (size_t)frame_n * 4);
    heard_n[i] = frame_n;
}

int snd_heard(const int16_t **out)
{
    int n;

    if (heard_count == 0) {
        return 0;
    }
    *out = heard[heard_first];
    n = heard_n[heard_first];
    heard_first = (heard_first + 1) % HEARD_MAX;
    heard_count--;
    return n;
}

int snd_frame(const int16_t **out)
{
    *out = frame;
    return frame_n;
}

uint32_t snd_base_us(void)
{
    return SND_FRAME_US;
}
