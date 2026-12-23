/* adx_play.c  The music's streams: an ADX file (CRI's 4-bit ADPCM, 18-byte blocks of 32 samples a channel, with
   a fixed prediction filter from its high-pass frequency) read from the disc a block row at a time and decoded as
   it plays. At its loop end it goes back to its loop start; without a loop it ends. The disc's music is all 48 kHz
   stereo, the mixer's rate, so nothing is resampled; a file at another rate plays at the wrong speed (logged). The
   header's reading is adapted from another port's ADX decoder (NOTICE.md); the block decode, its coefficients and
   the mono mix are CRI's own, as the decompilation has them (lib/ADX_DecodeMono4.c, lib/ADX_GetCoefficient.c). */
#include <math.h>
#include <string.h>

#include "adx_play.h"
#include "host.h"
#include "snd.h"

#define BLOCK 18
#define SAMPLES 32 /* a block's */
#define READ_ROWS 256 /* block rows read at once */

typedef struct {
    int stat;
    uint32_t started; /* adx_play_start's number for it */
    int paused;
    int handle;
    int (*read)(void *user, uint32_t ofst, void *buf, uint32_t size); /* or the disc's file handle */
    void *user;
    uint32_t ofst, size;
    uint32_t data; /* the first block's offset in the file */
    int channels;
    uint32_t total, pos; /* samples, and the next one's */
    int loop;
    uint32_t loop_begin, loop_end;
    int32_t k0, k1; /* the prediction's coefficients, 4.12 */
    int32_t hist[2][2];
    int32_t gain; /* 1.0 = 0x8000 */
    struct {
        uint8_t bytes[READ_ROWS * BLOCK * 2];
        uint32_t row0, n;
    } held[2]; /* the block rows held: a read's, and those before it */
    int last;  /* the one last read into */
} Stream;

static Stream streams[ADX_PLAY_STREAMS];
static int mono, stereo;
static uint32_t starts;

static uint32_t be16(const uint8_t *p)
{
    return (uint32_t)p[0] << 8 | p[1];
}

static uint32_t be32(const uint8_t *p)
{
    return be16(p) << 16 | be16(p + 2);
}

void adx_play_reset(void)
{
    int s;

    snd_settle();
    memset(streams, 0, sizeof streams);
    for (s = 0; s < ADX_PLAY_STREAMS; s++) {
        streams[s].gain = 0x8000;
    }
    mono = 0;
}

static int src_read(Stream *st, uint32_t at, void *buf, uint32_t size)
{
    return st->read != NULL ? st->read(st->user, at, buf, size) : disc_read(st->handle, st->ofst + at, buf, size);
}

/* the file's header into st (its source set): 1 if it's an ADX file played here; say: its faults logged */
static int head(Stream *st, int s, int say)
{
    uint8_t h[0x40];
    uint32_t co, rate;
    float a, b, c;

    if (src_read(st, 0, h, sizeof h) != (int)sizeof h || h[0] != 0x80 || h[1] != 0) {
        if (say) {
            host_log("adx: stream %d: no ADX file at %u", s, st->ofst);
        }
        return 0;
    }
    co = be16(h + 2);
    if (h[4] != 3 || h[5] != BLOCK || h[6] != 4 || h[7] < 1 || h[7] > 2) {
        if (say) {
            host_log("adx: stream %d: an ADX file of a kind not played (encoding %d, %d channels)", s, h[4], h[7]);
        }
        return 0;
    }
    rate = be32(h + 8);
    if (rate != 48000 && say) {
        host_log("adx: stream %d: %u Hz, played at 48000", s, rate);
    }
    st->data = co + 4;
    st->channels = h[7];
    st->total = be32(h + 12);
    if (h[0x12] == 3 && be16(h + 0x16) == 1) {
        st->loop = 1;
        st->loop_begin = be32(h + 0x1C);
        st->loop_end = be32(h + 0x24);
    } else if (h[0x12] == 4 && be32(h + 0x24) == 1) {
        st->loop = 1;
        st->loop_begin = be32(h + 0x28);
        st->loop_end = be32(h + 0x30);
    }
    if (st->read != NULL || (st->loop && (st->loop_end <= st->loop_begin || st->loop_end > st->total))) {
        st->loop = 0;
    }
    /* the filter, from the high-pass frequency, in CRI's single floats */
    a = sqrtf(2.0f) - cosf(6.2831853f * (float)be16(h + 16) / (float)(rate ? rate : 48000));
    b = sqrtf(2.0f) - 1.0f;
    c = (a - sqrtf((a + b) * (a - b))) / b;
    st->k0 = (int16_t)(c * 2 * 4096);
    st->k1 = (int16_t)(-c * c * 4096);
    return 1;
}

static int start(int s, int handle, int (*read)(void *, uint32_t, void *, uint32_t), void *user, uint32_t ofst,
                 uint32_t size)
{
    Stream *st = &streams[s];
    int32_t gain;
    int paused;

    snd_settle();
    gain = st->gain;
    paused = st->paused;
    memset(st, 0, sizeof *st);
    st->gain = gain; /* (set before the start, kept) */
    st->paused = paused;
    st->stat = ADX_PLAY_ERROR;
    st->handle = handle;
    st->read = read;
    st->user = user;
    st->ofst = ofst;
    st->size = size;
    if (head(st, s, 1)) {
        st->stat = ADX_PLAY_PLAYING;
        st->started = ++starts != 0 ? starts : ++starts;
    }
    return st->stat;
}

int adx_play_length(int handle, int (*read)(void *user, uint32_t ofst, void *buf, uint32_t size), void *user,
                    uint32_t ofst, uint32_t size, uint32_t *samples)
{
    static Stream st; /* (its header's fields only) */

    memset(&st, 0, sizeof st);
    st.handle = handle;
    st.read = read;
    st.user = user;
    st.ofst = ofst;
    st.size = size;
    if (!head(&st, -1, 0)) {
        return ADX_PLAY_ERROR;
    }
    *samples = st.loop ? 0 : st.total;
    return ADX_PLAY_PLAYING;
}

int adx_play_start(int s, int handle, uint32_t ofst, uint32_t size)
{
    return start(s, handle, NULL, NULL, ofst, size);
}

int adx_play_start_read(int s, int (*read)(void *user, uint32_t ofst, void *buf, uint32_t size), void *user)
{
    return start(s, -1, read, user, 0, UINT32_MAX);
}

void adx_play_stop(int s)
{
    snd_settle();
    streams[s].stat = ADX_PLAY_STOP;
}

uint32_t adx_play_started(int s)
{
    snd_settle();
    return streams[s].stat == ADX_PLAY_PLAYING ? streams[s].started : 0;
}

void adx_play_stop_started(uint32_t started)
{
    int s;

    snd_settle();
    for (s = 0; s < ADX_PLAY_STREAMS; s++) {
        if (streams[s].started == started) {
            streams[s].stat = ADX_PLAY_STOP;
        }
    }
}

void adx_play_pause(int s, int on)
{
    snd_settle();
    streams[s].paused = on;
}

/* vol in tenths of a dB, 0 down to -999, through PS2RNA's table (lib/PS2RNA_SetupVoice.c's ps2rna_dbtbl): 256ths,
   trunc(256 10^(vol / 200)) */
void adx_play_volume(int s, int vol)
{
    snd_settle();
    vol = vol > 0 ? 0 : vol < -999 ? -999 : vol;
    streams[s].gain = (int32_t)(256.0 * pow(10.0, vol / 200.0)) << 7;
}

void adx_play_mono(int on)
{
    snd_settle();
    mono = on;
}

void adx_play_force_stereo(int on)
{
    snd_settle();
    stereo = on;
}

int adx_play_stat(int s)
{
    snd_settle();
    return streams[s].stat;
}

/* the rows wanted after row r - 1 (the loop's start after its end), asked for now: disc_ahead */
static void ask_next(const Stream *st, uint32_t r, uint32_t len)
{
    uint32_t at, want = READ_ROWS * len;

    if (st->read != NULL) {
        return;
    }
    if (st->loop && r * SAMPLES >= st->loop_end) {
        r = st->loop_begin / SAMPLES;
    }
    at = st->data + r * len;
    if (at < st->size) {
        disc_ahead(st->handle, st->ofst + at, want < st->size - at ? want : st->size - at);
    }
}

/* which of held has row r: -1 for neither */
static int held_at(const Stream *st, uint32_t r)
{
    int k;

    for (k = 0; k < 2; k++) {
        if (r >= st->held[k].row0 && r - st->held[k].row0 < st->held[k].n) {
            return k;
        }
    }
    return -1;
}

/* the rows from r on read into held[k]: 0 when there are none */
static int fill(Stream *st, int k, uint32_t r)
{
    uint32_t len = BLOCK * (uint32_t)st->channels, at = st->data + r * len, want = READ_ROWS * len;
    int got;

    if (at >= st->size) {
        return 0;
    }
    if (want > st->size - at) {
        want = st->size - at;
    }
    st->held[k].n = 0;
    got = src_read(st, at, st->held[k].bytes, want);
    if (got < (int)len) {
        return 0;
    }
    st->held[k].row0 = r;
    st->held[k].n = (uint32_t)got / len;
    st->last = k;
    ask_next(st, r + st->held[k].n, len);
    return 1;
}

/* block row r's bytes (a block a channel), read with those after it when they aren't held */
static const uint8_t *row(Stream *st, uint32_t r)
{
    int k = held_at(st, r);

    if (k < 0) {
        k = !st->last;
        if (!fill(st, k, r)) {
            return NULL;
        }
    }
    return st->held[k].bytes + (r - st->held[k].row0) * BLOCK * (uint32_t)st->channels;
}

/* the rows stream st's next n samples take, all held: 0 when they can't be */
static int rows_ready(Stream *st, uint32_t n)
{
    uint32_t pos = st->pos, end, r;
    int k, used = 0;

    while (n > 0) {
        if (st->loop && pos >= st->loop_end) {
            pos = st->loop_begin;
        }
        if (pos >= st->total) {
            break;
        }
        end = st->loop ? st->loop_end : st->total;
        end = end - pos > n ? pos + n : end;
        for (r = pos / SAMPLES; r <= (end - 1) / SAMPLES; r = st->held[k].row0 + st->held[k].n) {
            k = held_at(st, r);
            if (k < 0) {
                k = used & 1 ? 1 : used & 2 ? 0 : !st->last;
                if (used == 3 || !fill(st, k, r)) {
                    return 0;
                }
            }
            used |= 1 << k;
        }
        n -= end - pos;
        pos = end;
    }
    return 1;
}

int adx_play_ready(int n)
{
    int s;

    for (s = 0; s < ADX_PLAY_STREAMS; s++) {
        Stream *st = &streams[s];

        if (st->stat == ADX_PLAY_PLAYING && !st->paused && (st->read != NULL || !rows_ready(st, (uint32_t)n))) {
            return 0;
        }
    }
    return 1;
}

/* channel c's sample i of block b, its filter's history moved on */
static int32_t decode(Stream *st, int c, const uint8_t *b, uint32_t i, int32_t scale)
{
    int32_t nib = b[2 + i / 2], s;

    nib = i & 1 ? nib & 0xF : nib >> 4;
    if (nib & 8) {
        nib -= 16;
    }
    s = ((st->k0 * st->hist[c][0] + st->k1 * st->hist[c][1]) >> 12) + nib * scale;
    s = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
    st->hist[c][1] = st->hist[c][0];
    st->hist[c][0] = s;
    return s;
}

/* the stream's next samples, both channels, into mix (up to n): those left in the block it's at, to the loop's end or
   the data's; 0 at its end */
static int run(Stream *st, int32_t *mix, int n)
{
    const uint8_t *p;
    uint32_t r, i;
    int32_t scale[2];
    int c, k, m;

    if (st->loop && st->pos >= st->loop_end) {
        st->pos = st->loop_begin;
    }
    if (st->pos >= st->total) {
        st->stat = ADX_PLAY_END;
        return 0;
    }
    r = st->pos / SAMPLES;
    i = st->pos % SAMPLES;
    p = row(st, r);
    if (p == NULL) {
        st->stat = ADX_PLAY_END;
        return 0;
    }
    for (c = 0; c < st->channels; c++) {
        const uint8_t *b = p + c * BLOCK;

        if (be16(b) & 0x8000) { /* the data's end (the channels before it have their sample made) */
            while (--c >= 0) {
                decode(st, c, p + c * BLOCK, i, scale[c]);
            }
            st->stat = ADX_PLAY_END;
            return 0;
        }
        scale[c] = (be16(b) & 0x1FFF) + 1;
    }
    m = (int)(SAMPLES - i) < n ? (int)(SAMPLES - i) : n;
    if ((uint32_t)m > st->total - st->pos) {
        m = (int)(st->total - st->pos);
    }
    if (st->loop && (uint32_t)m > st->loop_end - st->pos) {
        m = (int)(st->loop_end - st->pos);
    }
    for (k = 0; k < m; k++, i++) {
        int32_t o[2];

        for (c = 0; c < st->channels; c++) {
            o[c] = decode(st, c, p + c * BLOCK, i, scale[c]);
        }
        if (st->channels == 1) {
            o[1] = o[0];
        } else if (mono && !stereo) { /* CRI's stereo as mono: 0.7 of the sum */
            int32_t v = (o[0] + o[1]) * 7 / 10;

            o[0] = o[1] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
        }
        mix[k * 2] += (o[0] * st->gain) >> 15;
        mix[k * 2 + 1] += (o[1] * st->gain) >> 15;
    }
    st->pos += (uint32_t)m;
    return m;
}

void adx_play_mix(int32_t *mix, int n)
{
    int s, k, got;

    for (s = 0; s < ADX_PLAY_STREAMS; s++) {
        Stream *st = &streams[s];

        if (st->stat != ADX_PLAY_PLAYING || st->paused) {
            continue;
        }
        for (k = 0; k < n && (got = run(st, mix + k * 2, n - k)) > 0; k += got) {
        }
    }
}
