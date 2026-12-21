/* prof.c  The frame profiler (prof.h): parts of each frame timed on the platform's clock, a second's frames rolled
   up into a record (each part's mean, max and 95th percentile a frame, on each thread, and the counts), the records
   kept in RAM and written out once by prof_dump. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "prof.h"

#define STACK_MAX 8
#define THREADS 2       /* the game's, the GS side's */
#define SAMPLES_MAX 256 /* a second's frames looked at for the 95th percentiles (the first 256) */
#define NOTES_MAX 16
#define SLOW_MAX 32     /* the run's busiest frames kept whole */
#define COLUMNS (THREADS * PROF_PARTS + 1) /* a frame's sample: each thread's parts, then the frame */

static const char *const part_names[PROF_PARTS] = { "game", "vu1",   "build", "submit", "wait", "sound", "read",
                                                    "sync", "again", "state", "fault",  "net",  "mark", "copy",
                                                    "texcopy", "gsmem", "protect", "unlog", "images", "pass",
                                                    "other" };
static const char *const count_names[PROF_COUNTS] = { "draws",       "uploads",   "up_kb",    "passes", "agains",
                                                      "faults",      "texcopy_flt", "gsmem_flt", "frame_flt",
                                                      "protects",    "unlogged",  "game_flt", "build_flt",
                                                      "submit_flt",  "images_flt", "pass_flt" };
static const char *const thread_names[THREADS] = { "the game's thread", "the GS side's" };

/* the parts whose page faults are counted: the count's number + 1 */
static const unsigned char faults_of[PROF_PARTS] = { [PROF_TEXCOPY] = PROF_TEXCOPY_FLT + 1,
                                                     [PROF_GSMEM] = PROF_GSMEM_FLT + 1,
                                                     [PROF_GAME] = PROF_GAME_FLT + 1,
                                                     [PROF_BUILD] = PROF_BUILD_FLT + 1,
                                                     [PROF_SUBMIT] = PROF_SUBMIT_FLT + 1,
                                                     [PROF_IMAGES] = PROF_IMAGES_FLT + 1,
                                                     [PROF_PASS] = PROF_PASS_FLT + 1 };
static uint64_t (*fault_count)(int whole);
static uint64_t frame_faults;

/* timed one time in this many, that time counted this many times */
static const unsigned char every[PROF_PARTS] = { [PROF_VU1] = 8 };

/* a second's frames, in microseconds a frame: min, mean, max and the 95th percentile; each part's mean, max, p95 */
typedef struct {
    uint32_t second; /* since the first frame */
    uint32_t frames;
    uint32_t frame[4];
    uint32_t part[THREADS][PROF_PARTS][3];
    uint32_t count[PROF_COUNTS];
} Record;

int prof_on;

static uint64_t (*clock_now)(void);
static int (*thread_of)(void);
static double us_per_tick;
static uint64_t ticks_second;

/* a thread's parts in, innermost last: each timed since its start or its last inner part's end, or not timed this
   time (skip: its time is its outer part's) */
static struct {
    signed char part[STACK_MAX], skip[STACK_MAX];
    uint64_t since[STACK_MAX], faults[STACK_MAX];
    int n;
    int64_t ticks[PROF_PARTS]; /* the frame's, so far */
    unsigned runs[PROF_PARTS];
} threads[THREADS];

static uint64_t frame_start, second_start, run_start;
static uint32_t samples[SAMPLES_MAX][COLUMNS];
static uint32_t sample_n, frame_n;
static uint64_t frame_sum, part_sum[THREADS][PROF_PARTS], counts[PROF_COUNTS];
static uint32_t frame_min, frame_max, part_max[THREADS][PROF_PARTS];

static Record *records;
static unsigned records_max, records_n, records_first, records_lost;
static uint64_t run_frames, run_ticks, run_part[THREADS][PROF_PARTS];
static uint64_t run_reads;     /* clock reads made for the parts */
static unsigned frames_inside; /* frames ended with a part still in on the game's thread (none should) */

/* the run's busiest frames (the game's thread's time less its wait), each whole: its tag's value at its end, its
   parts on each thread and its counts */
typedef struct {
    uint32_t tag, busy;
    uint32_t us[COLUMNS];
    uint32_t count[PROF_COUNTS];
} Slow;

static Slow slow[SLOW_MAX];
static unsigned slow_n;
static const unsigned *slow_tag;
static uint64_t count_mark[PROF_COUNTS]; /* counts[] at the frame's start */

/* each frame kept (prof_frames), for a test's split by frame: its tag, the game's thread's parts, the frame, the counts */
typedef struct {
    uint32_t tag;
    uint32_t us[PROF_PARTS + 1];
    uint32_t count[PROF_COUNTS];
} Frame;

static Frame *frames;
static unsigned frames_max, frames_n;

static char notes[NOTES_MAX][2][64];
static int notes_n;
static double clock_ns, pair_ns;
static unsigned dump_us;

static int thread_now(void)
{
    int t = thread_of != NULL ? thread_of() : 0;

    return t > 0 && t < THREADS ? t : 0;
}

/* the innermost part timed below place k: its place, or -1 */
static int timed_below(int t, int k)
{
    int i;

    for (i = (k < STACK_MAX ? k : STACK_MAX) - 1; i >= 0 && threads[t].skip[i]; i--) {
    }
    return i;
}

void prof_part_in(int part)
{
    int t = thread_now(), n = threads[t].n, up;
    uint64_t now;

    threads[t].n++;
    if (n >= STACK_MAX) {
        return;
    }
    threads[t].part[n] = (signed char)part;
    if (fault_count != NULL && faults_of[part] != 0) {
        threads[t].faults[n] = fault_count(0);
    }
    threads[t].skip[n] = every[part] > 1 && threads[t].runs[part]++ % every[part] != 0;
    if (threads[t].skip[n]) {
        return;
    }
    now = clock_now();
    run_reads++;
    up = timed_below(t, n);
    if (up >= 0) {
        threads[t].ticks[threads[t].part[up]] += (int64_t)(now - threads[t].since[up]);
    }
    threads[t].since[n] = now;
}

void prof_part_out(int part)
{
    int t = thread_now(), top, up;
    uint64_t now;
    int64_t took;

    if (threads[t].n == 0) {
        return;
    }
    top = --threads[t].n;
    if (top < STACK_MAX && fault_count != NULL && faults_of[threads[t].part[top]] != 0) {
        counts[faults_of[threads[t].part[top]] - 1] += fault_count(0) - threads[t].faults[top];
    }
    if (top >= STACK_MAX || threads[t].skip[top]) {
        return;
    }
    now = clock_now();
    run_reads++;
    took = (int64_t)(now - threads[t].since[top]);
    part = threads[t].part[top];
    up = timed_below(t, top);
    if (every[part] > 1) { /* (its runs not timed were in the outer part's time: taken off it here) */
        threads[t].ticks[part] += took * every[part];
        if (up >= 0) {
            threads[t].ticks[threads[t].part[up]] -= took * (every[part] - 1);
        }
    } else {
        threads[t].ticks[part] += took;
    }
    if (up >= 0) {
        threads[t].since[up] = now;
    }
}

void prof_add_count(int counter, uint64_t n)
{
    if (counter >= 0 && counter < PROF_COUNTS) {
        counts[counter] += n;
    }
}

static int by_value(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;

    return x < y ? -1 : x > y;
}

/* the 95th percentile of column c of the second's samples */
static uint32_t p95(int c)
{
    static uint32_t v[SAMPLES_MAX];
    uint32_t i;

    if (sample_n == 0) {
        return 0;
    }
    for (i = 0; i < sample_n; i++) {
        v[i] = samples[i][c];
    }
    qsort(v, sample_n, sizeof v[0], by_value);
    return v[(sample_n * 95 + 99) / 100 - 1];
}

/* the second's frames made a record */
static void roll(uint64_t now)
{
    Record *r;
    int p, t;

    if (frame_n == 0) {
        return;
    }
    if (records_n == records_max) { /* (the earliest given up) */
        records_first = (records_first + 1) % records_max;
        records_n--;
        records_lost++;
    }
    r = &records[(records_first + records_n++) % records_max];
    r->second = (uint32_t)((double)(second_start - run_start) * us_per_tick / 1e6 + 0.5);
    r->frames = frame_n;
    r->frame[0] = frame_min;
    r->frame[1] = (uint32_t)(frame_sum / frame_n);
    r->frame[2] = frame_max;
    r->frame[3] = p95(COLUMNS - 1);
    for (t = 0; t < THREADS; t++) {
        for (p = 0; p < PROF_PARTS; p++) {
            r->part[t][p][0] = (uint32_t)(part_sum[t][p] / frame_n);
            r->part[t][p][1] = part_max[t][p];
            r->part[t][p][2] = p95(t * PROF_PARTS + p);
        }
    }
    for (p = 0; p < PROF_COUNTS; p++) {
        r->count[p] = (uint32_t)(p == PROF_UP_BYTES ? counts[p] >> 10 : counts[p]);
        counts[p] = 0;
    }
    frame_n = sample_n = 0;
    frame_sum = 0;
    frame_min = ~0u;
    frame_max = 0;
    memset(part_sum, 0, sizeof part_sum);
    memset(part_max, 0, sizeof part_max);
    second_start = now;
}

/* the frame kept if it's among the run's busiest */
static void keep_slow(const uint32_t *us)
{
    uint32_t busy = us[COLUMNS - 1] > us[PROF_WAIT] ? us[COLUMNS - 1] - us[PROF_WAIT] : 0;
    Slow *s = &slow[slow_n];
    unsigned i;
    int p;

    if (slow_n == SLOW_MAX) {
        for (s = &slow[0], i = 1; i < SLOW_MAX; i++) {
            s = slow[i].busy < s->busy ? &slow[i] : s;
        }
        if (busy <= s->busy) {
            return;
        }
    } else {
        slow_n++;
    }
    s->tag = slow_tag != NULL ? *slow_tag : (uint32_t)run_frames;
    s->busy = busy;
    memcpy(s->us, us, sizeof s->us);
    for (p = 0; p < PROF_COUNTS; p++) {
        s->count[p] = (uint32_t)(p == PROF_UP_BYTES ? (counts[p] - count_mark[p]) >> 10 : counts[p] - count_mark[p]);
    }
}

void prof_end_frame(void)
{
    uint64_t now = clock_now(), frame;
    int64_t mine = 0;
    uint32_t us[COLUMNS];
    int p, t;

    if (frame_start == 0) { /* (the first frame's start) */
        frame_start = second_start = run_start = now;
        memset(counts, 0, sizeof counts);
        for (t = 0; t < THREADS; t++) {
            memset(threads[t].ticks, 0, sizeof threads[t].ticks);
        }
        return;
    }
    frame = now - frame_start;
    frames_inside += threads[0].n != 0;
    if (fault_count != NULL) {
        uint64_t f = fault_count(1);

        counts[PROF_FRAME_FLT] += frame_faults != 0 ? f - frame_faults : 0;
        frame_faults = f;
    }
    for (t = 0; t < THREADS; t++) { /* (a part still in has its time to now) */
        int k = timed_below(t, threads[t].n);

        if (k >= 0) {
            threads[t].ticks[threads[t].part[k]] += (int64_t)(now - threads[t].since[k]);
            threads[t].since[k] = now;
        }
    }
    for (p = 0; p < PROF_OTHER; p++) {
        mine += threads[0].ticks[p];
    }
    threads[0].ticks[PROF_OTHER] += (int64_t)frame > mine ? (int64_t)frame - mine : 0;
    for (t = 0; t < THREADS; t++) {
        for (p = 0; p < PROF_PARTS; p++) {
            int64_t ticks = threads[t].ticks[p] > 0 ? threads[t].ticks[p] : 0;
            uint32_t u = (uint32_t)((double)ticks * us_per_tick);

            us[t * PROF_PARTS + p] = u;
            part_sum[t][p] += u;
            part_max[t][p] = u > part_max[t][p] ? u : part_max[t][p];
            run_part[t][p] += (uint64_t)ticks;
        }
        memset(threads[t].ticks, 0, sizeof threads[t].ticks);
    }
    us[COLUMNS - 1] = (uint32_t)((double)frame * us_per_tick);
    frame_sum += us[COLUMNS - 1];
    frame_min = us[COLUMNS - 1] < frame_min ? us[COLUMNS - 1] : frame_min;
    frame_max = us[COLUMNS - 1] > frame_max ? us[COLUMNS - 1] : frame_max;
    if (sample_n < SAMPLES_MAX) {
        memcpy(samples[sample_n++], us, sizeof us);
    }
    keep_slow(us);
    if (frames_n < frames_max) {
        Frame *f = &frames[frames_n++];

        f->tag = slow_tag != NULL ? *slow_tag : (uint32_t)run_frames;
        memcpy(f->us, us, sizeof f->us[0] * PROF_PARTS);
        f->us[PROF_PARTS] = us[COLUMNS - 1];
        for (p = 0; p < PROF_COUNTS; p++) {
            f->count[p] = (uint32_t)(counts[p] - count_mark[p]);
        }
    }
    frame_n++;
    run_frames++;
    run_ticks += frame;
    frame_start = now;
    if (now - second_start >= ticks_second) {
        roll(now);
    }
    memcpy(count_mark, counts, sizeof count_mark);
}

void prof_faults(uint64_t (*count)(int whole))
{
    fault_count = count;
}

void prof_frames(unsigned max)
{
    free(frames);
    frames = max != 0 ? calloc(max, sizeof *frames) : NULL;
    frames_max = frames != NULL ? max : 0;
    frames_n = 0;
}

void prof_slow_tag(const unsigned *tag)
{
    slow_tag = tag;
}

void prof_start(uint64_t (*now)(void), uint64_t ticks_per_second, unsigned max_seconds, int (*thread)(void))
{
    uint64_t t0, t1;
    int i;

    records_max = max_seconds != 0 ? max_seconds : 1;
    records = calloc(records_max, sizeof *records);
    if (records == NULL || ticks_per_second == 0) {
        return;
    }
    clock_now = now;
    thread_of = thread;
    ticks_second = ticks_per_second;
    us_per_tick = 1e6 / (double)ticks_per_second;
    frame_min = ~0u;
    /* what it costs: a clock read, and a part's in and out (both reads and the bookkeeping) */
    t0 = now();
    for (i = 0; i < 1000; i++) {
        (void)now();
    }
    t1 = now();
    clock_ns = (double)(t1 - t0) * us_per_tick;
    t0 = now();
    for (i = 0; i < 1000; i++) {
        prof_part_in(PROF_OTHER);
        prof_part_out(PROF_OTHER);
    }
    t1 = now();
    pair_ns = (double)(t1 - t0) * us_per_tick;
    memset(threads, 0, sizeof threads);
    run_reads = 0;
    prof_on = 1;
}

void prof_note(const char *key, const char *value)
{
    if (notes_n < NOTES_MAX) {
        snprintf(notes[notes_n][0], sizeof notes[0][0], "%s", key);
        snprintf(notes[notes_n][1], sizeof notes[0][1], "%s", value);
        notes_n++;
    }
}

/* whether thread t timed anything in the run */
static int thread_used(int t)
{
    int p;

    for (p = 0; p < PROF_PARTS; p++) {
        if (run_part[t][p] != 0) {
            return 1;
        }
    }
    return 0;
}

/* the parts a thread's columns have: the GS side's no wait for itself and no rest */
static int part_shown(int t, int p)
{
    return t == 0 || (p != PROF_SYNC && p != PROF_OTHER);
}

int prof_dump(void (*line)(const char *text))
{
    char text[1024];
    uint64_t t0;
    unsigned i;
    int n = 0, p, t, threads_used, at;

    if (records == NULL || clock_now == NULL) {
        return 0;
    }
    t0 = clock_now();
    roll(t0);
    threads_used = thread_used(1) ? 2 : 1;
    for (i = 0; i < (unsigned)notes_n; i++, n++) {
        snprintf(text, sizeof text, "prof: %s %s", notes[i][0], notes[i][1]);
        line(text);
    }
    snprintf(text, sizeof text, "prof: a clock read %.0f ns, a part's in and out %.0f ns; VU1 timed one run in %u",
             clock_ns, pair_ns, every[PROF_VU1]);
    line(text);
    at = snprintf(text, sizeof text, "prof: a line a second, in microseconds a frame: second, frames, frame (min mean "
                                     "max p95)");
    for (t = 0; t < threads_used; t++) {
        at += snprintf(text + at, sizeof text - (size_t)at, " | %s parts' mean max p95:", thread_names[t]);
        for (p = 0; p < PROF_PARTS; p++) {
            if (part_shown(t, p)) {
                at += snprintf(text + at, sizeof text - (size_t)at, " %s", part_names[p]);
            }
        }
    }
    at += snprintf(text + at, sizeof text - (size_t)at, " | counts a second:");
    for (p = 0; p < PROF_COUNTS; p++) {
        at += snprintf(text + at, sizeof text - (size_t)at, " %s", count_names[p]);
    }
    line(text);
    n += 2;
    if (records_lost != 0) {
        snprintf(text, sizeof text, "prof: the first %u seconds not kept (no room)", records_lost);
        line(text);
        n++;
    }
    for (i = 0; i < records_n; i++, n++) {
        const Record *r = &records[(records_first + i) % records_max];

        at = snprintf(text, sizeof text, "prof %u %u %u %u %u %u", r->second, r->frames, r->frame[0], r->frame[1],
                      r->frame[2], r->frame[3]);
        for (t = 0; t < threads_used; t++) {
            at += snprintf(text + at, sizeof text - (size_t)at, " |");
            for (p = 0; p < PROF_PARTS; p++) {
                if (part_shown(t, p)) {
                    at += snprintf(text + at, sizeof text - (size_t)at, " %u %u %u", r->part[t][p][0],
                                   r->part[t][p][1], r->part[t][p][2]);
                }
            }
        }
        at += snprintf(text + at, sizeof text - (size_t)at, " |");
        for (p = 0; p < PROF_COUNTS; p++) {
            at += snprintf(text + at, sizeof text - (size_t)at, " %u", r->count[p]);
        }
        line(text);
    }
    if (slow_n != 0) {
        snprintf(text, sizeof text, "prof: the run's %u busiest frames (the frame less its wait), in microseconds: "
                 "%s, frame, busy, then the parts and counts as above", slow_n, slow_tag != NULL ? "vsync" : "frame");
        line(text);
        n++;
    }
    for (i = 0; i < slow_n; i++, n++) {
        const Slow *s = &slow[i];

        at = snprintf(text, sizeof text, "prof slow %u %u %u", s->tag, s->us[COLUMNS - 1], s->busy);
        for (t = 0; t < threads_used; t++) {
            at += snprintf(text + at, sizeof text - (size_t)at, " |");
            for (p = 0; p < PROF_PARTS; p++) {
                if (part_shown(t, p)) {
                    at += snprintf(text + at, sizeof text - (size_t)at, " %u", s->us[t * PROF_PARTS + p]);
                }
            }
        }
        at += snprintf(text + at, sizeof text - (size_t)at, " |");
        for (p = 0; p < PROF_COUNTS; p++) {
            at += snprintf(text + at, sizeof text - (size_t)at, " %u", s->count[p]);
        }
        line(text);
    }
    if (run_frames != 0) {
        for (t = 0; t < threads_used; t++, n++) {
            at = snprintf(text, sizeof text, "prof: the run, %s, %llu frames of %.0f us:", thread_names[t],
                          (unsigned long long)run_frames, (double)run_ticks * us_per_tick / (double)run_frames);
            for (p = 0; p < PROF_PARTS; p++) {
                if (part_shown(t, p)) {
                    at += snprintf(text + at, sizeof text - (size_t)at, " %s %.0f", part_names[p],
                                   (double)run_part[t][p] * us_per_tick / (double)run_frames);
                }
            }
            line(text);
        }
        snprintf(text, sizeof text, "prof: %.1f clock reads a frame for the parts: about %.0f us a frame the "
                 "profiler's own", (double)run_reads / (double)run_frames,
                 (double)run_reads * pair_ns / 2e3 / (double)run_frames);
        line(text);
        n++;
    }
    if (frames_n != 0) {
        snprintf(text, sizeof text, "prof: each of the first %u frames, in microseconds: %s, the game's thread's parts "
                 "as above, frame | counts as above", frames_n, slow_tag != NULL ? "vsync" : "frame");
        line(text);
        n++;
    }
    for (i = 0; i < frames_n; i++, n++) {
        const Frame *f = &frames[i];

        at = snprintf(text, sizeof text, "prof frame %u", f->tag);
        for (p = 0; p < PROF_PARTS; p++) {
            if (part_shown(0, p)) {
                at += snprintf(text + at, sizeof text - (size_t)at, " %u", f->us[p]);
            }
        }
        at += snprintf(text + at, sizeof text - (size_t)at, " %u |", f->us[PROF_PARTS]);
        for (p = 0; p < PROF_COUNTS; p++) {
            at += snprintf(text + at, sizeof text - (size_t)at, " %u", f->count[p]);
        }
        line(text);
    }
    if (frames_inside != 0) {
        snprintf(text, sizeof text, "prof: %u frames ended inside a part", frames_inside);
        line(text);
        n++;
    }
    dump_us = (unsigned)((double)(clock_now() - t0) * us_per_tick);
    return n;
}

unsigned prof_dump_us(void)
{
    return dump_us;
}
