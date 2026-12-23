/* mister_audio.c  The MiSTer's sound out: each vertical blank's samples (snd.c's, 48 kHz stereo) put in a ring that
   SDL's output (the core's: the GPU driver's "mraudio", /dev/MrAudio, at the same rate) takes them from, about three
   frames ahead. The taking is SDL's callback, on its own thread (the start script puts it on the second core), so the
   game's thread only copies, or not even that: a thread beside it makes the samples and queues them. The frames' timer
   and the core's clock drift apart, so the callback stretches the samples by up to 0.5% to hold the ring there; where
   it runs dry (a pause, a slow frame), what's left fades out, silence fills in until it holds three frames again, and
   they fade in. A frame rate away from the game's own (cfj.cfg's rate, or a screen the swap waits for at another) is
   measured by the game's thread, over 64 frames' lengths at a time, and the taking goes at that pace, so the sound
   keeps up, its pitch with the speed. The game's slow frames (a fight's set-up, a load) mostly come in silence, so once
   the sound has been silent for a few frames the game's thread pads the ring with more silence, sixteen frames deep,
   and the next sound's start the callback finds with only silence before it: that silence is skipped down to six
   frames, and the stretch brings the ring back to three from there. */
#define _GNU_SOURCE /* pthread_setname_np */

#include <SDL.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "host.h"
#include "mister_audio.h"
#include "mister_sched.h"
#include "snd.h"

#define TARGET 3.0 /* frames kept in the ring */
#define FADE 128   /* samples brought up from silence after the ring ran dry, and taken down to it as it does */
#define RING 16384 /* stereo samples, a power of two: twenty frames */
#define QUIET 4    /* silent frames before the ring is padded */
#define PAD 16.0   /* frames of silence the ring is padded to */
#define KEEP 6.0   /* frames the silence before the next sound is skipped down to */
#define HUSH 2     /* the most a silent sample is off zero */

static SDL_AudioDeviceID out;
static int16_t ring[RING * 2];
static uint32_t head, tail; /* samples put in (by the game's thread) and taken (by the callback), ever */
static int volume = 100;
static unsigned waited; /* the game's thread's waits for the maker */
static unsigned played, dry, dropped, dry_seen, dry_logs; /* (dry: the callback's count) */
/* the callback's own */
static double level = -1; /* the ring, smoothed, in frames */
static double phase;      /* the stretch's place past the sample at tail */
static int filling = 1, fade;
static int placed; /* (the callback's thread made real-time at its first call) */
static uint32_t pace_ppm = 1000000; /* the samples made a second against SND_RATE, in millionths (the game's thread's) */
/* the padding: the game's thread's quiet frames, and a sound's start after them for the callback to skip up to */
static unsigned quiet, starts, start_logs;
static uint32_t padded;
static int skip;                     /* (set by the game's thread, cleared by the callback) */
static uint32_t skipped, kept, kept_most; /* the callback's last skip and the ring it left, and the most it left */
static unsigned skips, skips_seen;

static double frame_samples(void)
{
    return SND_RATE * snd_base_us() / 1e6;
}

static void feed(void);

static int silent(const int16_t *s, uint32_t n)
{
    uint32_t i;

    for (i = 0; i < n * 2; i++) {
        if (s[i] > HUSH || s[i] < -HUSH) {
            return 0;
        }
    }
    return 1;
}

/* n samples out, from the ring at t (and phase past it), step apart: brought up from silence over the first FADE
   (fade > 0) or down to it over the last (fade < 0); the place past t after them */
static double take(int16_t *o, int n, uint32_t t, double step, int vol, int fade)
{
    double p;
    int k;

    for (k = 0, p = phase; k < n; k++, p += step) {
        uint32_t j = (uint32_t)p;
        double f = p - j;
        const int16_t *a = &ring[((t + j) & (RING - 1)) * 2], *b = &ring[((t + j + 1) & (RING - 1)) * 2];
        int c;

        for (c = 0; c < 2; c++) {
            int v = (int)(a[c] + (b[c] - a[c]) * f) * vol / 100;

            if (fade > 0 && k < FADE) {
                v = v * k / FADE;
            } else if (fade < 0 && n - k <= FADE) {
                v = v * (n - k) / FADE;
            }
            o[k * 2 + c] = (int16_t)v;
        }
    }
    return p;
}

static void callback(void *user, Uint8 *stream, int len)
{
    int16_t *o = (int16_t *)stream;
    int m = len / 4, vol = __atomic_load_n(&volume, __ATOMIC_RELAXED);
    uint32_t t = tail, avail = __atomic_load_n(&head, __ATOMIC_ACQUIRE) - t;
    double samples = frame_samples(), frames = avail / samples, stretch, step, p,
           pace = __atomic_load_n(&pace_ppm, __ATOMIC_RELAXED) / 1e6;

    (void)user;
    if (!placed) {
        /* real-time below the game's (CFJ_SOUND_FIFO, a test's: 0 for none), so the driver's thread beside it on
           the second CPU doesn't hold back the ring's taking */
        placed = 1;
        if (mister_fifo("CFJ_SOUND_FIFO", 5, "the sound's thread")) {
            host_log("sched: the sound's thread SCHED_FIFO");
        }
    }
    if (__atomic_load_n(&skip, __ATOMIC_ACQUIRE)) {
        /* a sound after the padding: the silence before it skipped, down to KEEP frames */
        uint32_t n = 0;

        if (!filling) {
            while (avail - n > KEEP * samples && silent(&ring[((t + n) & (RING - 1)) * 2], 1)) {
                n++;
            }
            t += n;
            avail -= n;
            frames = avail / samples;
            level = frames < level ? frames : level;
            __atomic_store_n(&tail, t, __ATOMIC_RELEASE);
        }
        skipped = n;
        kept = avail;
        kept_most = avail > kept_most ? avail : kept_most;
        __atomic_store_n(&skip, 0, __ATOMIC_RELAXED);
        __atomic_add_fetch(&skips, 1, __ATOMIC_RELEASE);
    }
    if (filling && frames >= TARGET) {
        filling = 0;
        fade = 1;
        level = frames;
    }
    /* the samples this takes at the most stretch, and one after for the last's interpolation */
    if (!filling && avail < (uint32_t)(m * pace * 1.006 + phase) + 2) {
        /* dry: what's left at the pace, faded out, then silence */
        int n = avail > phase + 2 ? (int)((avail - 2 - phase) / pace) : 0;

        n = n < m ? n : m;
        p = take(o, n, t, pace, vol, -1);
        memset(o + n * 2, 0, (size_t)(m - n) * 4);
        filling = 1;
        fade = 0;
        __atomic_store_n(&tail, t + (uint32_t)p, __ATOMIC_RELEASE);
        phase = p - (uint32_t)p;
        __atomic_add_fetch(&dry, 1, __ATOMIC_RELAXED);
        return;
    }
    if (filling) {
        memset(stream, 0, (size_t)len);
        return;
    }
    level = level + (frames - level) * 0.05;
    stretch = (TARGET - level) * 0.0025;
    stretch = stretch > 0.005 ? 0.005 : stretch < -0.005 ? -0.005 : stretch;
    step = pace / (1.0 + stretch);
    p = take(o, m, t, step, vol, fade);
    fade = 0;
    __atomic_store_n(&tail, t + (uint32_t)p, __ATOMIC_RELEASE);
    phase = p - (uint32_t)p;
}

/* the thread that makes each blank's sound and queues it, on the second CPU, while the game makes its next frame
   (snd.h's SND_WORKER): real-time below the callback, as the game's thread may come to wait for it */
static sem_t to_make, made;

static void *maker(void *arg)
{
    (void)arg;
    mister_on_cpu(1);
    mister_fifo("CFJ_MAKER_FIFO", 4, "the sound's making");
    for (;;) {
        while (sem_wait(&to_make) != 0) {
        }
        snd_make();
        feed();
        sem_post(&made);
    }
    return NULL;
}

static void maker_start(void)
{
    sem_post(&to_make);
}

static void maker_wait(void)
{
    if (sem_trywait(&made) != 0) {
        waited++;
        while (sem_wait(&made) != 0) {
        }
    }
}

static void maker_open(void)
{
    static const SND_WORKER worker = { maker_start, maker_wait };
    const char *s = getenv("CFJ_SOUND_THREAD"); /* (a test's: 0 for the game's thread) */
    pthread_t t;

    if ((s != NULL && atoi(s) == 0) || sem_init(&to_make, 0, 0) != 0 || sem_init(&made, 0, 0) != 0 ||
        pthread_create(&t, NULL, maker, NULL) != 0) {
        return;
    }
    pthread_setname_np(t, "cfj-sound");
    pthread_detach(t);
    snd_worker = &worker;
}

void mister_audio_open(int percent)
{
    SDL_AudioSpec want, have;

    volume = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    maker_open();
    if (!snd_enabled() || SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        return;
    }
    memset(&want, 0, sizeof want);
    want.freq = SND_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 512;
    want.callback = callback;
    out = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (out == 0) {
        host_log("audio: no output (%s)", SDL_GetError());
        return;
    }
    SDL_PauseAudioDevice(out, 0);
    host_log("audio: SDL's %s, %d Hz, volume %d%%", SDL_GetCurrentAudioDriver(), have.freq, volume);
}

void mister_audio_pace(double fps)
{
    double r = fps * frame_samples() / SND_RATE;

    r = r < 0.94 ? 0.94 : r > 1.03 ? 1.03 : r;
    __atomic_store_n(&pace_ppm, (uint32_t)(r * 1e6), __ATOMIC_RELAXED);
}

void mister_audio_volume(int percent)
{
    __atomic_store_n(&volume, percent < 0 ? 0 : percent > 100 ? 100 : percent, __ATOMIC_RELAXED);
}

static int by_length(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;

    return x < y ? -1 : x > y;
}

/* the frames' pace: the middle half of 64 frames' lengths, so that neither the late ones nor the short ones that catch
   up after them count (counting those kept the ring near empty) */
static void measure(void)
{
    static uint64_t last;
    static uint32_t length[64]; /* us */
    static int n;
    struct timespec t;
    uint64_t now;

    clock_gettime(CLOCK_MONOTONIC, &t);
    now = (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
    if (last != 0 && now - last < 100000) {
        length[n++] = (uint32_t)(now - last);
    }
    last = now;
    if (n == 64) {
        uint32_t sum = 0;
        double r, was = pace_ppm / 1e6;
        int i;

        qsort(length, 64, sizeof length[0], by_length);
        for (i = 16; i < 48; i++) {
            sum += length[i];
        }
        n = 0;
        if (length[47] - length[16] > 600) {
            return; /* (a load's frames: too uneven to tell) */
        }
        r = 32e6 / sum * frame_samples() / SND_RATE;
        r = r < 0.94 ? 0.94 : r > 1.03 ? 1.03 : r;
        r = was + (r - was) * 0.5;
        if ((uint32_t)(r * 1e6) / 2000 != pace_ppm / 2000) {
            host_log("audio: the frames' pace %.4f of the sound's", r);
        }
        __atomic_store_n(&pace_ppm, (uint32_t)(r * 1e6), __ATOMIC_RELAXED);
    }
}

/* n samples into the ring (s NULL: silence), if it has the room */
static int put(const int16_t *s, uint32_t n)
{
    uint32_t h = head, room = RING - (h - __atomic_load_n(&tail, __ATOMIC_ACQUIRE)), first;

    if (n > room) {
        return 0;
    }
    first = RING - (h & (RING - 1));
    first = first < n ? first : n;
    if (s != NULL) {
        memcpy(&ring[(h & (RING - 1)) * 2], s, first * 4);
        memcpy(ring, s + first * 2, (n - first) * 4);
    } else {
        memset(&ring[(h & (RING - 1)) * 2], 0, first * 4);
        memset(ring, 0, (n - first) * 4);
    }
    __atomic_store_n(&head, h + n, __ATOMIC_RELEASE);
    return 1;
}

/* the sound made queued: the maker's after each, or the game's thread's when that made it */
static void feed(void)
{
    const int16_t *s;
    int n;
    unsigned d;

    while ((n = snd_heard(&s)) > 0) {
        int hush;

        if (out == 0) {
            continue;
        }
        hush = silent(s, (uint32_t)n);
        if (!put(s, (uint32_t)n)) {
            if (dropped++ < 10) {
                host_log("audio: a frame dropped at vsync %u, the ring full", host_vsyncs);
            }
            continue;
        }
        played++;
        if (!hush && quiet >= QUIET) {
            starts++;
            __atomic_store_n(&skip, 1, __ATOMIC_RELEASE);
        }
        quiet = hush ? quiet + 1 : 0;
    }
    if (out != 0 && quiet >= QUIET) {
        /* silent a while: padded with more, against a slow frame to come */
        uint32_t depth = head - __atomic_load_n(&tail, __ATOMIC_ACQUIRE), want = (uint32_t)(PAD * frame_samples());

        if (depth < want && put(NULL, want - depth)) {
            padded += want - depth;
        }
    }
    d = __atomic_load_n(&skips, __ATOMIC_ACQUIRE);
    if (d != skips_seen) {
        skips_seen = d;
        if (start_logs++ < 40) {
            host_log("audio: a sound at vsync %u: %.1f frames of silence skipped, %.1f frames queued", host_vsyncs,
                     skipped / frame_samples(), kept / frame_samples());
        }
    }
    d = __atomic_load_n(&dry, __ATOMIC_RELAXED);
    if (d != dry_seen) {
        dry_seen = d;
        if (dry_logs++ < 10) {
            host_log("audio: ran dry by vsync %u", host_vsyncs);
        }
    }
}

void mister_audio_frame(void)
{
    measure();
    if (!snd_making()) {
        feed();
    }
}

void mister_audio_close(void)
{
    snd_settle();
    if (snd_worker != NULL) {
        host_log("audio: made by its own thread, waited for %u times", waited);
    }
    if (out != 0) {
        SDL_CloseAudioDevice(out);
        host_log("audio: %u frames played, %u ran dry, %u dropped; %u sounds after the padding (%.1f frames padded), "
                 "at most %.1f frames queued at one; the pace %.4f at the end, %.1f frames queued", played, dry, dropped,
                 starts, padded / frame_samples(), kept_most / frame_samples(), pace_ppm / 1e6, level);
        out = 0;
    }
}
