/* spu.c  The SPU2's voices: each decodes its PS ADPCM blocks from the SPU's RAM (their flags loop and end it),
   steps through them at its pitch with the SPU2's 4-point interpolation, and is shaped by its ADSR envelope and its
   two volumes. Reverb, noise and pitch modulation aren't made. Adapted from another port's SPU (NOTICE.md). */
#include <string.h>

#include "snd.h"
#include "spu.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(v, lo, hi) ((v) > (hi) ? (hi) : (v) < (lo) ? (lo) : (v))

#include "spu_interp.inc"

enum { ATTACK, DECAY, SUSTAIN, RELEASE, STOPPED };

/* the envelope's phase, read out of ADSR1 and ADSR2 */
typedef struct {
    int decr, exp;
    int shift;
    int step;
    int32_t target;
    int infinite;
} Phase;

typedef struct {
    int run;
    int16_t hist[2]; /* the decoder's last two samples */
    uint32_t counter; /* the pitch counter: 12 bits of fraction */
    uint16_t pitch;
    uint32_t nax, lsa; /* the next halfword, and the loop's start */
    int32_t envx;
    int32_t voll, volr;
    uint16_t adsr1, adsr2;
    int phase;
    uint32_t adsr_counter;
    Phase ph;
    int16_t buf[0x40]; /* decoded samples, a ring of 32 kept twice over so 4 in a row can be read */
    uint32_t rpos, wpos, left;
} Voice;

static Voice voices[SPU_VOICES];
static uint16_t ram[(2 * 1024 * 1024) >> 1] __attribute__((aligned(16)));
static const int16_t coefs[5][2] = { { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 } };

static int32_t scale(int32_t sample, int32_t volume)
{
    return (sample * volume) >> 15;
}

static void phase_set(Voice *v)
{
    Phase *p = &v->ph;

    switch (v->phase) {
    case ATTACK:
        p->decr = 0;
        p->exp = (v->adsr1 & 0x8000) != 0;
        p->shift = (v->adsr1 >> 10) & 0x1F;
        p->step = 7 - ((v->adsr1 >> 8) & 3);
        p->target = 0x7FFF;
        p->infinite = ((v->adsr1 >> 8) & 0x7F) == 0x7F;
        break;
    case DECAY:
        p->decr = 1;
        p->exp = 1;
        p->shift = (v->adsr1 >> 4) & 0xF;
        p->step = -8;
        p->target = ((v->adsr1 & 0xF) + 1) << 11;
        p->infinite = ((v->adsr1 >> 4) & 0xF) == 0xF;
        break;
    case SUSTAIN:
        p->decr = (v->adsr2 & 0x4000) != 0;
        p->exp = (v->adsr2 & 0x8000) != 0;
        p->shift = (v->adsr2 >> 8) & 0x1F;
        p->step = 7 - ((v->adsr2 >> 6) & 3);
        p->target = 0;
        p->infinite = ((v->adsr2 >> 6) & 0x7F) == 0x7F;
        if (p->decr) {
            p->step = ~p->step;
        }
        break;
    case RELEASE:
        p->decr = 1;
        p->exp = (v->adsr2 & 0x20) != 0;
        p->shift = v->adsr2 & 0x1F;
        p->step = -8;
        p->target = 0;
        p->infinite = (v->adsr2 & 0x1F) == 0x1F;
        break;
    }
}

static void envelope(Voice *v)
{
    Phase *p = &v->ph;
    uint32_t counter_inc = 0x8000 >> MAX(0, p->shift - 11);
    int32_t level_inc = p->step << MAX(0, 11 - p->shift);

    if (p->exp && !p->decr && v->envx >= 0x6000) {
        if (p->shift < 10) {
            level_inc >>= 2;
        } else if (p->shift >= 11) {
            counter_inc >>= 2;
        } else {
            counter_inc >>= 1;
            level_inc >>= 1;
        }
    } else if (p->exp && p->decr) {
        level_inc = (level_inc * v->envx) >> 15;
    }
    if (!p->infinite) {
        counter_inc = MAX(counter_inc, 1);
    }
    v->adsr_counter += counter_inc;
    if (v->adsr_counter & 0x8000) {
        v->adsr_counter = 0;
        v->envx = CLAMP(v->envx + level_inc, 0, 0x7FFF);
    }
    if (v->phase == SUSTAIN) {
        return;
    }
    if ((!p->decr && v->envx >= p->target) || (p->decr && v->envx <= p->target)) {
        v->phase++;
        phase_set(v);
    }
    if (v->phase > RELEASE) {
        v->run = 0;
    }
}

/* the next halfword's four samples, while fewer than 16 are waiting */
static void decode(Voice *v)
{
    uint32_t data;
    uint16_t header, filter, shift;
    int i;

    if (v->left >= 16) {
        return;
    }
    data = ram[v->nax];
    header = ram[v->nax & ~7u];
    shift = header & 0xF;
    filter = (header >> 4) & 7;
    if (filter > 4) {
        filter = 0;
    }
    for (i = 0; i < 4; i++) {
        int32_t s = (int16_t)((data & 0xF) << 12);

        s >>= shift;
        s += (coefs[filter][0] * v->hist[0]) >> 6;
        s += (coefs[filter][1] * v->hist[1]) >> 6;
        s = CLAMP(s, -32768, 32767);
        v->hist[1] = v->hist[0];
        v->hist[0] = (int16_t)s;
        v->buf[v->wpos] = (int16_t)s;
        v->buf[v->wpos | 0x20] = (int16_t)s;
        v->wpos = (v->wpos + 1) & 0x1F;
        v->left++;
        data >>= 4;
    }
    v->nax = (v->nax + 1) & 0xFFFFF;
    if ((v->nax & 7) == 0) { /* the block's end: its flags */
        if (header & 0x100) {
            v->nax = v->lsa;
            if ((header & 0x200) == 0) {
                v->envx = 0;
                v->phase = STOPPED;
                v->run = 0;
            }
        }
        header = ram[v->nax & ~7u];
        if (header & 0x400) {
            v->lsa = v->nax;
        }
        v->nax = (v->nax + 1) & 0xFFFFF;
    }
}

static void voice_tick(Voice *v, int32_t out[2])
{
    int32_t s = 0, step, inc;
    uint32_t i = (v->counter & 0x0FF0) >> 4;

    decode(v);
    s += (v->buf[v->rpos + 0] * interp_table[i][0]) >> 15;
    s += (v->buf[v->rpos + 1] * interp_table[i][1]) >> 15;
    s += (v->buf[v->rpos + 2] * interp_table[i][2]) >> 15;
    s += (v->buf[v->rpos + 3] * interp_table[i][3]) >> 15;
    step = MIN(v->pitch, 0x3FFF);
    v->counter += step;
    inc = v->counter >> 12;
    v->counter &= 0xFFF;
    v->rpos = (v->rpos + inc) & 0x1F;
    v->left -= inc;
    s = scale(s, v->envx);
    out[0] = scale(s, v->voll);
    out[1] = scale(s, v->volr);
    envelope(v);
}

void spu_reset(void)
{
    snd_settle();
    memset(voices, 0, sizeof voices);
    memset(ram, 0, sizeof ram);
}

void spu_upload(uint32_t dst, const void *src, uint32_t size)
{
    snd_settle();
    if (dst >= sizeof ram) {
        return;
    }
    memcpy((uint8_t *)ram + dst, src, MIN(size, sizeof ram - dst));
}

/* voice_tick's work on the voice without its sample: the data decoded ahead, its place moved on, its envelope */
void spu_mix(int32_t *core0, int32_t *core1, int n)
{
    int i, k;

    for (i = 0; i < SPU_VOICES; i++) {
        Voice *v = &voices[i];
        int32_t *acc = i < SPU_CORE_VOICES ? core0 : core1;

        for (k = 0; k < n && v->run; k++) {
            int32_t o[2];

            voice_tick(v, o);
            acc[k * 2] += o[0];
            acc[k * 2 + 1] += o[1];
        }
    }
}

int spu_voice_finished(int v)
{
    return voices[v].envx == 0 && voices[v].phase != ATTACK;
}

void spu_voice_key_off(int v)
{
    if (voices[v].phase < RELEASE) {
        voices[v].phase = RELEASE;
        phase_set(&voices[v]);
    }
}

void spu_voice_stop(int v)
{
    voices[v].envx = 0;
    voices[v].phase = STOPPED;
    voices[v].run = 0;
}

void spu_voice_set(int v, const SpuVoiceConf *conf)
{
    Voice *p = &voices[v];

    p->pitch = (uint16_t)conf->pitch;
    p->voll = (int16_t)(uint16_t)(conf->voll << 1);
    p->volr = (int16_t)(uint16_t)(conf->volr << 1);
    p->adsr1 = conf->adsr1;
    p->adsr2 = conf->adsr2;
}

void spu_voice_start(int v, uint32_t start)
{
    Voice *p = &voices[v];

    p->lsa = start;
    p->nax = start;
    p->run = 1;
    p->envx = 0;
    p->counter = 0;
    p->hist[0] = p->hist[1] = 0;
    p->rpos = p->wpos = p->left = 0;
    p->adsr_counter = 0;
    p->phase = ATTACK;
    phase_set(p);
    if (ram[p->nax & ~7u] & 0x400) {
        p->lsa = p->nax;
    }
    p->nax = (p->nax + 1) & 0xFFFFF;
}
