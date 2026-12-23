/* cse_drv.c  The sound engine's driver, as the IOP runs it: each request takes a free voice (dropping the lowest
   priority's when its kind is at its limit), and the driver's tick, 250 times a second, moves the voices' LFOs,
   keys them off at their time and sets their volumes, pans and pitches. The volumes, pans and pitches are the IRXs'
   own (UpdateVolPanPitch, SeKeyOn: the arcade DVD's or the PS2 discs'); the voice matching follows the IOP driver's
   as it was worked out for another port of the same engine (NOTICE.md). */
#include <math.h>
#include <string.h>

#include "cse_drv.h"
#include "snd.h"
#include "spu.h"

#define CLAMP(v, lo, hi) ((v) > (hi) ? (hi) : (v) < (lo) ? (lo) : (v))

typedef struct {
    uint32_t state;
    uint16_t speed, depth;
} Lfo;

typedef struct {
    int active;
    uint32_t started; /* cse_drv_start's number for it */
    /* who it is */
    uint32_t guid;
    uint8_t attr, prio, bank, note, id1, id2; /* bank's 0x80: started with CSE_F_GLOBAL */
    uint32_t tick, kofftime;
    uint8_t ph_pan, req_pan;
    uint16_t ph_vol, req_vol;
    int16_t ph_pitch, req_pitch, bend_pitch;
    uint32_t freq;
    uint16_t adsr1, adsr2;
    Lfo lfo_pitch, lfo_vol;
} Work;

static Work works[SPU_VOICES];
static uint32_t starts;
static int16_t master = 0x3FFF, assigned[16], bank_vol[16];
static int mono, stereo;

#ifdef TARGET_PS2
/* the PS2's driver pans by a quarter of a sine wave, 256 steps of trunc(32767 sin). A pan hard left reads the
   cosine one past its end: the bytes there, "Un" of a message, give 28245 */
static int16_t sine[257];
#endif

/* sceSdNote2Pitch's table: the semitones of an octave, then the 128ths of a semitone */
static const uint16_t note_pitch[] = {
    0x8000, 0x879C, 0x8FAC, 0x9837, 0xA145, 0xAADC, 0xB504, 0xBFC8, 0xCB2F, 0xD744, 0xE411, 0xF1A1, 0x8000, 0x800E,
    0x801D, 0x802C, 0x803B, 0x804A, 0x8058, 0x8067, 0x8076, 0x8085, 0x8094, 0x80A3, 0x80B1, 0x80C0, 0x80CF, 0x80DE,
    0x80ED, 0x80FC, 0x810B, 0x811A, 0x8129, 0x8138, 0x8146, 0x8155, 0x8164, 0x8173, 0x8182, 0x8191, 0x81A0, 0x81AF,
    0x81BE, 0x81CD, 0x81DC, 0x81EB, 0x81FA, 0x8209, 0x8218, 0x8227, 0x8236, 0x8245, 0x8254, 0x8263, 0x8272, 0x8282,
    0x8291, 0x82A0, 0x82AF, 0x82BE, 0x82CD, 0x82DC, 0x82EB, 0x82FA, 0x830A, 0x8319, 0x8328, 0x8337, 0x8346, 0x8355,
    0x8364, 0x8374, 0x8383, 0x8392, 0x83A1, 0x83B0, 0x83C0, 0x83CF, 0x83DE, 0x83ED, 0x83FD, 0x840C, 0x841B, 0x842A,
    0x843A, 0x8449, 0x8458, 0x8468, 0x8477, 0x8486, 0x8495, 0x84A5, 0x84B4, 0x84C3, 0x84D3, 0x84E2, 0x84F1, 0x8501,
    0x8510, 0x8520, 0x852F, 0x853E, 0x854E, 0x855D, 0x856D, 0x857C, 0x858B, 0x859B, 0x85AA, 0x85BA, 0x85C9, 0x85D9,
    0x85E8, 0x85F8, 0x8607, 0x8617, 0x8626, 0x8636, 0x8645, 0x8655, 0x8664, 0x8674, 0x8683, 0x8693, 0x86A2, 0x86B2,
    0x86C1, 0x86D1, 0x86E0, 0x86F0, 0x8700, 0x870F, 0x871F, 0x872E, 0x873E, 0x874E, 0x875D, 0x876D, 0x877D, 0x878C,
};

/* the SPU's pitch for note and fine (128ths) against center_note (libsd's sceSdNote2Pitch) */
static uint16_t note2pitch(uint16_t center_note, uint16_t center_fine, uint16_t note, int16_t fine)
{
    int32_t f = fine + (uint16_t)center_fine, f2 = f, n, o1, o2, v, v2, v3, ret;

    if (f < 0) {
        f2 = f + 127;
    }
    f2 /= 128;
    n = note + f2 - center_note;
    v3 = n / 6;
    if (n < 0) {
        v3--;
    }
    o2 = f - f2 * 128;
    v2 = n < 0 ? -1 : 0;
    if (v3 < 0) {
        v3--;
    }
    v2 = v3 / 2 - v2;
    v = v2 - 2;
    o1 = n - v2 * 12;
    if (o1 < 0 || (o1 == 0 && o2 < 0)) {
        o1 += 12;
        v = v2 - 3;
    }
    if (o2 < 0) {
        o1 = o1 - 1 + f2;
        o2 += (f2 + 1) * 128;
    }
    ret = (note_pitch[o1] * note_pitch[o2 + 12]) / 0x10000;
    if (v < 0) {
        ret = (ret + (1 << (-v - 1))) >> -v;
    }
    return (uint16_t)ret;
}

/* an LFO's square wave at its state: +depth, -depth */
static int lfo_value(const Lfo *l)
{
    int s = (int)(l->state >> 8), p = s & 0x3FF, w, r;

    if (s < 0 && p != 0) {
        p -= 1024;
    }
    w = p < 512 ? 0x7FFF : p >= 1024 ? 0 : -32767;
    r = l->depth * w;
    if (r < 0) {
        r += 0x7FFF;
    }
    return r >> 15;
}

/* a voice's volumes and pitch, as the driver's UpdateVolPanPitch sets them */
static void update(int i)
{
    Work *w = &works[i];
    SpuVoiceConf c;
    int volume, pan, note, l, r, pitch;

    volume = bank_vol[w->bank & 0xF] * w->ph_vol / 0x3FFF;
    volume = volume * w->req_vol / 0x3FFF;
    volume = CLAMP(volume + lfo_value(&w->lfo_vol), 0, 0x3FFF);
    pan = CLAMP(w->ph_pan + w->req_pan - 64, 0, 127);
#ifdef TARGET_PS2
    l = volume * sine[256 - pan * 2] / 0x7FFF;
    r = volume * sine[pan * 2] / 0x7FFF;
#else
    l = volume * (127 - pan) / 127;
    r = volume * pan / 127;
#endif
    note = CLAMP(w->ph_pitch + w->req_pitch + w->bend_pitch + lfo_value(&w->lfo_pitch), -6000, 6000);
    /* the IOP's 32-bit product */
    pitch = (int32_t)(w->freq * note2pitch(60, 0, (uint16_t)(note / 100 + 60), (int16_t)(note % 100))) / SPU_RATE;
    c.pitch = (uint32_t)(pitch < 0x4000 ? pitch : 0x3FFF);
    c.voll = (uint32_t)(mono && !stereo ? (l + r) / 2 : l);
    c.volr = (uint32_t)(mono && !stereo ? (l + r) / 2 : r);
#ifdef TARGET_PS2
    if (w->attr & CSE_A_INVERT) {
        c.voll = (0x3FFF - c.voll) | 0x4000;
    }
#endif
    c.adsr1 = w->adsr1;
    c.adsr2 = w->adsr2;
    spu_voice_set(i, &c);
}

/* the voices whose envelopes have ended set free */
static int collect(void)
{
    int i, n = 0;

    for (i = 0; i < SPU_VOICES; i++) {
        if (works[i].active && spu_voice_finished(i)) {
            works[i].active = 0;
            n++;
        }
    }
    return n;
}

static int matches(const Work *w, const CseReq *rq)
{
    unsigned f = rq->flags;

    if ((f & CSE_F_GLOBAL) && !(w->bank & 0x80)) {
        return 0;
    }
    if (!(f & CSE_F_GLOBAL) && (f & CSE_F_LOCAL) && (w->bank & 0x80)) {
        return 0;
    }
    if ((f & CSE_F_NOTE) && w->note != rq->note) {
        return 0;
    }
    if ((f & CSE_F_ID1) && w->id1 != rq->id1) {
        return 0;
    }
    if ((f & CSE_F_ID2) && w->id2 != rq->id2) {
        return 0;
    }
    if ((f & CSE_F_GUID) && w->guid != rq->guid) {
        return 0;
    }
    if ((f & CSE_F_BANK) && (w->bank & 0xF) != (rq->bank & 0xF)) {
        return 0;
    }
    return 1;
}

/* the core the driver puts rq's voice on: its attribute's first bit, or on the PS2 for 0x03 the core with fewer
   voices playing (SeKeyOn). A core's 24 voices are all it has: with none free the request is dropped */
static int core_for(const CseReq *rq)
{
#ifdef TARGET_PS2
    if ((rq->attr & 3) == 3) {
        int i, used[2] = { 0, 0 };

        for (i = 0; i < SPU_VOICES; i++) {
            used[i / SPU_CORE_VOICES] += works[i].active;
        }
        return used[1] < used[0];
    }
#endif
    return rq->attr & 1 ? 0 : 1;
}

/* of the voices rq matches, the lowest priority's, the oldest of those */
static int lowest(const CseReq *rq)
{
    int i, low = -1;

    for (i = 0; i < SPU_VOICES; i++) {
        const Work *w = &works[i];

        if (!w->active || !matches(w, rq)) {
            continue;
        }
        if (low < 0 || w->prio < works[low].prio || (w->prio == works[low].prio && works[low].tick < w->tick)) {
            low = i;
        }
    }
    return low;
}

/* room made for rq's voice under its kind's limit; 0 when a voice of a higher priority keeps it out */
static int drop(const CseReq *rq)
{
    int i, count = 0, ok = 1;

    for (i = 0; i < SPU_VOICES; i++) {
        count += works[i].active && matches(&works[i], rq);
    }
    if (rq->limit) {
        if (count >= rq->limit) {
            for (i = 0; i < count + 1 - rq->limit; i++) {
                int v = lowest(rq);

                if (v >= 0) {
                    if ((rq->flags & CSE_F_PRIO) && rq->prio < works[v].prio) {
                        ok = 0;
                        break;
                    }
                    spu_voice_stop(v);
                    works[v].active = 0;
                    ok = 1;
                }
            }
        }
    } else if (rq->flags & CSE_F_PRIO) {
        for (i = 0; i < SPU_VOICES; i++) {
            if (works[i].active && matches(&works[i], rq)) {
                if (rq->prio < works[i].prio) {
                    ok = 0;
                    continue;
                }
                spu_voice_key_off(i);
            }
        }
    }
    collect();
    return ok;
}

void cse_drv_reset(void)
{
    int i;

    snd_settle();
    memset(works, 0, sizeof works);
#ifdef TARGET_PS2
    for (i = 0; i < 256; i++) {
        sine[i] = (int16_t)(32767 * sin(i * 3.14159265358979323846 / 512));
    }
    sine[256] = 28245;
#endif
    master = 0x3FFF;
    for (i = 0; i < 16; i++) {
        assigned[i] = bank_vol[i] = 0x3FFF;
    }
    mono = 0;
}

uint32_t cse_drv_start(const CseReq *rq, const CseSound *snd)
{
    Work *w = NULL;
    int i, core;

    snd_settle();
    if (!drop(rq)) {
        return 0;
    }
    core = core_for(rq);
    for (i = core * SPU_CORE_VOICES; i < (core + 1) * SPU_CORE_VOICES; i++) {
        if (!works[i].active) {
            w = &works[i];
            break;
        }
    }
    if (w == NULL) {
        return 0; /* no voice free on its core */
    }
    memset(w, 0, sizeof *w);
    w->active = 1;
    w->started = ++starts != 0 ? starts : ++starts;
    w->kofftime = rq->kofftime;
    w->guid = rq->guid;
    w->attr = rq->attr;
    w->prio = rq->prio;
    w->bank = (uint8_t)(rq->bank | (rq->flags & CSE_F_GLOBAL ? 0x80 : 0));
    w->note = rq->note;
    w->id1 = rq->flags & CSE_F_ID1 ? rq->id1 : 0xFF;
    w->id2 = rq->flags & CSE_F_ID2 ? rq->id2 : 0xFF;
    w->freq = snd->freq;
    w->ph_pan = snd->pan;
    w->req_pan = (uint8_t)rq->pan;
    w->req_vol = rq->vol > 0 ? rq->vol * 0x3FFF / 0x7F : 0;
    w->ph_vol = snd->vol ? snd->vol * 0x3FFF / 0x7F : 0;
    w->ph_pitch = snd->pitch;
    w->req_pitch = rq->pitch;
#ifdef TARGET_PS2
    {
        /* the PS2's driver bends at the start, by the sample's range up or down */
        int bend = CLAMP(rq->bend, -0x2000, 0x1FFF);

        w->bend_pitch = (int16_t)(bend >= 0 ? snd->bend_high * bend / 0x1FFF : snd->bend_low * bend / 0x2000);
    }
#endif
    w->adsr1 = snd->adsr1;
    w->adsr2 = snd->adsr2;
    w->lfo_pitch.speed = 0x6000;
    w->lfo_vol.speed = 0x418;
    update(i);
    spu_voice_start(i, snd->s_addr >> 1);
    return w->started;
}

void cse_drv_stop_started(uint32_t started)
{
    int i;

    snd_settle();
    for (i = 0; i < SPU_VOICES; i++) {
        if (works[i].active && works[i].started == started) {
            spu_voice_stop(i);
        }
    }
}

void cse_drv_key_off(const CseReq *rq)
{
    int i;

    snd_settle();
    for (i = 0; i < SPU_VOICES; i++) {
        if (works[i].active && matches(&works[i], rq) && rq->prio >= works[i].prio) {
            spu_voice_key_off(i);
        }
    }
}

void cse_drv_stop(const CseReq *rq)
{
    int i;

    snd_settle();
    for (i = 0; i < SPU_VOICES; i++) {
        if (works[i].active && matches(&works[i], rq) && rq->prio >= works[i].prio) {
            spu_voice_stop(i);
        }
    }
}

void cse_drv_lfo(const CseReq *rq, uint16_t pmd_speed, uint16_t pmd_depth, uint16_t amd_speed, uint16_t amd_depth)
{
    int i;

    snd_settle();
    for (i = 0; i < SPU_VOICES; i++) {
        if (works[i].active && matches(&works[i], rq)) {
            works[i].lfo_pitch.state = 0;
            works[i].lfo_pitch.speed = pmd_speed;
            works[i].lfo_pitch.depth = pmd_depth;
            works[i].lfo_vol.state = 0;
            works[i].lfo_vol.speed = amd_speed;
            works[i].lfo_vol.depth = amd_depth;
        }
    }
}

void cse_drv_bank_volume(int bank, int vol)
{
    int i, v = vol ? vol * 0x3FFF / 0x7F : 0;

    snd_settle();
    if (bank == 0xFF) {
        master = (int16_t)v;
    } else {
        assigned[bank & 0xF] = (int16_t)v;
    }
    for (i = 0; i < 16; i++) {
        bank_vol[i] = (int16_t)(master * assigned[i] / 0x3FFF);
    }
}

void cse_drv_mono(int on)
{
    snd_settle();
    mono = on;
}

void cse_drv_force_stereo(int on)
{
    snd_settle();
    stereo = on;
}

void cse_drv_tick(void)
{
    int i;

    for (i = 0; i < SPU_VOICES; i++) {
        Work *w = &works[i];

        if (!w->active) {
            continue;
        }
        w->tick++;
        w->lfo_pitch.state += w->lfo_pitch.speed;
        w->lfo_vol.state += w->lfo_vol.speed;
        if (w->kofftime && w->kofftime < w->tick) {
            spu_voice_key_off(i);
        }
        update(i);
    }
    collect();
}
