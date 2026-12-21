/*
 * mister_watch.c  Late frames, and what else took the ARM's time then, for a player's report (MISTER.md,
 * "Lurches"). The game's thread only marks a frame that ends more than 25 ms after the one before, and wakes this
 * file's thread (CPU1, SCHED_IDLE: it runs when that CPU has nothing else to do). That thread logs at the start the
 * input devices (their names and ids: no addresses, so no Bluetooth MACs), the USB devices and the programs running.
 * Once a second it keeps a few small counters: CPU0's line of /proc/stat, /proc/interrupts, /proc/softirqs and the
 * schedstat of this program's threads. A quarter second after a late frame (a burst let finish) it logs what changed
 * since the last second: the game thread's run and wait for the CPU, CPU0's interrupt time, the interrupts and
 * softirqs that grew most, this program's other threads, and the other programs that ran most since it last looked
 * (/proc's processes, read only then). A line a minute counts the late frames, and the end sums the run's.
 */

#define _GNU_SOURCE /* pthread_setname_np, SCHED_IDLE */

#include <ctype.h>
#include <dirent.h>
#include <linux/futex.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

#include "host.h"
#include "mister_watch.h"

#define LATE_NS 25000000u /* a frame this long after the one before (one and a half of the game's) */
#define SETTLE_MS 250     /* a burst of late frames let finish before it's looked at */
#define IRQS 128
#define OWN 64            /* this program's threads */
#define PROCS 512
#define TOP 4             /* the most of each kind named in a line */
#define REPORTS 20        /* bursts described a minute at most (a load can make many) */
#define REPORTS_TEXT "20"

/* ---- the game's thread's side ---- */

static uint64_t last_frame;
static uint32_t late_seq;      /* one more for each late frame: the futex the watcher waits on */
static uint32_t burst_worst;   /* the longest gap (us) since the watcher last looked */
static uint32_t burst_vsync;   /* one more than the vsync of the first late frame since then, 0 for none */
static unsigned run_late, run_worst_us, run_worst_vsync;
static int watching;

void mister_watch_frame(uint64_t now, int held)
{
    if (held || last_frame == 0) {
        last_frame = held ? 0 : now; /* (the menu's wait is no late frame, nor the first after it) */
        return;
    }
    if (now - last_frame > LATE_NS) {
        uint32_t us = (uint32_t)((now - last_frame) / 1000), none = 0;

        run_late++;
        if (us > run_worst_us) {
            run_worst_us = us;
            run_worst_vsync = host_vsyncs;
        }
        if (us > __atomic_load_n(&burst_worst, __ATOMIC_RELAXED)) {
            __atomic_store_n(&burst_worst, us, __ATOMIC_RELAXED);
        }
        __atomic_compare_exchange_n(&burst_vsync, &none, host_vsyncs + 1, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED);
        __atomic_add_fetch(&late_seq, 1, __ATOMIC_RELEASE);
        if (watching) {
            syscall(SYS_futex, &late_seq, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0);
        }
    }
    last_frame = now;
}

/* ---- the counters ---- */

typedef struct {
    char name[20];
    unsigned long long n;
} Count;

typedef struct {
    int tid;
    char name[16];
    unsigned long long run, wait; /* ns on a CPU, ns waiting for one (schedstat) */
} Thread;

typedef struct {
    uint64_t at;
    unsigned long long cpu0_irq, cpu0_busy; /* /proc/stat's ticks */
    int irqs, softs, own;
    Count irq[IRQS], soft[16];
    Thread thread[OWN];
} Sample;

typedef struct {
    int pid;
    char name[16];
    unsigned long long ticks; /* utime + stime */
} Proc;

static pthread_t watcher;
static int game_tid, stop;
static long hz;
static uint64_t watch_cpu_ns, watch_began; /* the watcher's own time, for the end's line */

static uint64_t now_ns(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

/* a small file's start, NUL-ended; 0 when it can't be read */
static int slurp(const char *path, char *buf, size_t size)
{
    FILE *f = fopen(path, "re");
    size_t n;

    if (f == NULL) {
        return 0;
    }
    n = fread(buf, 1, size - 1, f);
    fclose(f);
    buf[n] = 0;
    return n > 0;
}

/* a /proc/interrupts or /proc/softirqs line's label and CPU0 count; the name is the line's last word, or the label */
static int count_line(char *line, Count *c, int last_word)
{
    char *colon = strchr(line, ':'), *p, *end;

    if (colon == NULL) {
        return 0;
    }
    *colon = 0;
    p = line;
    while (*p == ' ') {
        p++;
    }
    c->n = strtoull(colon + 1, &end, 10);
    if (end == colon + 1) {
        return 0;
    }
    if (last_word && isdigit((unsigned char)*p)) { /* a numbered line: its number and its device's name */
        char *w = end + strlen(end);

        while (w > end && isspace((unsigned char)w[-1])) {
            *--w = 0;
        }
        while (w > end && !isspace((unsigned char)w[-1])) {
            w--;
        }
        snprintf(c->name, sizeof c->name, "%s %s", p, w);
        return 1;
    }
    snprintf(c->name, sizeof c->name, "%s", p);
    return 1;
}

static int counts(const char *path, Count *c, int max, int last_word)
{
    FILE *f = fopen(path, "re");
    char line[512];
    int n = 0;

    if (f == NULL) {
        return 0;
    }
    if (fgets(line, sizeof line, f) != NULL) { /* (the CPUs' heading) */
        while (n < max && fgets(line, sizeof line, f) != NULL) {
            n += count_line(line, &c[n], last_word);
        }
    }
    fclose(f);
    return n;
}

static void sample(Sample *s)
{
    char buf[4096], path[64];
    DIR *d;
    struct dirent *e;

    s->at = now_ns();
    s->cpu0_irq = s->cpu0_busy = 0;
    if (slurp("/proc/stat", buf, sizeof buf)) {
        char *p = strstr(buf, "\ncpu0 ");
        unsigned long long v[8] = { 0 };

        if (p != NULL && sscanf(p + 6, "%llu %llu %llu %llu %llu %llu %llu %llu", &v[0], &v[1], &v[2], &v[3], &v[4],
                                &v[5], &v[6], &v[7]) == 8) {
            s->cpu0_irq = v[5] + v[6];
            s->cpu0_busy = v[0] + v[1] + v[2] + v[5] + v[6] + v[7];
        }
    }
    s->irqs = counts("/proc/interrupts", s->irq, IRQS, 1);
    s->softs = counts("/proc/softirqs", s->soft, 16, 0);
    s->own = 0;
    if ((d = opendir("/proc/self/task")) != NULL) {
        while (s->own < OWN && (e = readdir(d)) != NULL) {
            Thread *t = &s->thread[s->own];

            if ((t->tid = atoi(e->d_name)) <= 0) {
                continue;
            }
            snprintf(path, sizeof path, "/proc/self/task/%d/schedstat", t->tid);
            if (!slurp(path, buf, 128) || sscanf(buf, "%llu %llu", &t->run, &t->wait) != 2) {
                continue;
            }
            snprintf(path, sizeof path, "/proc/self/task/%d/comm", t->tid);
            if (!slurp(path, t->name, sizeof t->name)) {
                strcpy(t->name, "?");
            }
            t->name[strcspn(t->name, "\n")] = 0;
            s->own++;
        }
        closedir(d);
    }
}

/* every process but this one: its name and CPU ticks */
static int processes(Proc *p, int max)
{
    DIR *d = opendir("/proc");
    struct dirent *e;
    char path[64], buf[512];
    int n = 0, self = getpid();

    if (d == NULL) {
        return 0;
    }
    while (n < max && (e = readdir(d)) != NULL) {
        char *open, *close;
        unsigned long long u, s;

        if ((p[n].pid = atoi(e->d_name)) <= 0 || p[n].pid == self) {
            continue;
        }
        snprintf(path, sizeof path, "/proc/%d/stat", p[n].pid);
        if (!slurp(path, buf, sizeof buf) || (open = strchr(buf, '(')) == NULL || (close = strrchr(buf, ')')) == NULL) {
            continue;
        }
        /* after the name: state, then 10 fields before utime and stime */
        if (sscanf(close + 2, "%*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu", &u, &s) != 2) {
            continue;
        }
        *close = 0;
        snprintf(p[n].name, sizeof p[n].name, "%s", open + 1);
        p[n].ticks = u + s;
        n++;
    }
    closedir(d);
    return n;
}

/* ---- the lines ---- */

typedef struct {
    const char *name;
    unsigned long long n;
} Top;

/* v kept in the table's TOP biggest */
static void top_add(Top *top, const char *name, unsigned long long v)
{
    int i, j;

    for (i = 0; i < TOP && top[i].name != NULL && top[i].n >= v; i++) {
    }
    if (i == TOP || v == 0) {
        return;
    }
    for (j = TOP - 1; j > i; j--) {
        top[j] = top[j - 1];
    }
    top[i].name = name;
    top[i].n = v;
}

static const Count *count_find(const Count *c, int n, const char *name)
{
    for (int i = 0; i < n; i++) {
        if (!strcmp(c[i].name, name)) {
            return &c[i];
        }
    }
    return NULL;
}

/* "name +N, ..." for the counts that grew most from a to b */
static void counts_grown(char *out, size_t size, const Count *a, int na, const Count *b, int nb)
{
    Top top[TOP] = { { 0 } };
    size_t used = 0;

    for (int i = 0; i < nb; i++) {
        const Count *was = count_find(a, na, b[i].name);

        top_add(top, b[i].name, b[i].n - (was != NULL ? was->n : 0));
    }
    out[0] = 0;
    for (int i = 0; i < TOP && top[i].name != NULL && used < size; i++) {
        used += snprintf(out + used, size - used, "%s%s +%llu", i ? ", " : "", top[i].name, top[i].n);
    }
}

static Proc procs_a[PROCS], procs_b[PROCS];
static int nprocs_a;
static uint64_t procs_at;

static void report(const Sample *a, const Sample *b, uint32_t worst_us, uint32_t vsync, unsigned frames)
{
    char irqs[160], softs[160], own[200], others[240];
    double secs = (b->at - a->at) / 1e9;
    unsigned long long game_run = 0, game_wait = 0;
    Top top[TOP] = { { 0 } };
    size_t used = 0;
    int n;

    counts_grown(irqs, sizeof irqs, a->irq, a->irqs, b->irq, b->irqs);
    counts_grown(softs, sizeof softs, a->soft, a->softs, b->soft, b->softs);
    for (int i = 0; i < b->own; i++) {
        const Thread *t = &b->thread[i];
        unsigned long long run = t->run, wait = t->wait;

        for (int j = 0; j < a->own; j++) {
            if (a->thread[j].tid == t->tid) {
                run -= a->thread[j].run, wait -= a->thread[j].wait;
            }
        }
        if (t->tid == game_tid) {
            game_run = run, game_wait = wait;
        } else {
            top_add(top, t->name, run);
        }
    }
    own[0] = 0;
    for (int i = 0; i < TOP && top[i].name != NULL && used < sizeof own; i++) {
        used += snprintf(own + used, sizeof own - used, "%s%s %.1f", i ? ", " : "", top[i].name, top[i].n / 1e6);
    }
    /* the other programs, since they were last looked at */
    n = processes(procs_b, PROCS);
    memset(top, 0, sizeof top);
    for (int i = 0; i < n; i++) {
        unsigned long long was = 0;

        for (int j = 0; j < nprocs_a; j++) {
            if (procs_a[j].pid == procs_b[i].pid) {
                was = procs_a[j].ticks;
            }
        }
        top_add(top, procs_b[i].name, procs_b[i].ticks - was);
    }
    used = 0;
    others[0] = 0;
    for (int i = 0; i < TOP && top[i].name != NULL && used < sizeof others; i++) {
        used += snprintf(others + used, sizeof others - used, "%s%s %.0f", i ? ", " : "", top[i].name,
                         top[i].n * 1000.0 / hz);
    }
    host_log("late: %u frame%s from vsync %u, the worst %.1f ms. In the %.2f s before: the game's thread ran %.1f ms "
             "and waited %.1f ms for the CPU; CPU0 busy %.0f ms, interrupts %.0f ms; interrupts %s; softirqs %s; "
             "our threads (ms) %s; programs in the last %.1f s (ms) %s",
             frames, frames == 1 ? "" : "s", vsync, worst_us / 1e3, secs, game_run / 1e6, game_wait / 1e6,
             (b->cpu0_busy - a->cpu0_busy) * 1000.0 / hz, (b->cpu0_irq - a->cpu0_irq) * 1000.0 / hz,
             irqs[0] ? irqs : "none", softs[0] ? softs : "none", own[0] ? own : "none",
             (b->at - procs_at) / 1e9, others[0] ? others : "none");
    memcpy(procs_a, procs_b, sizeof procs_b[0] * (size_t)n);
    nprocs_a = n;
    procs_at = b->at;
}

/* the input devices from /proc/bus/input/devices: name and ids only (Phys and Uniq can hold an address) */
static void log_devices(void)
{
    static const char *const buses[] = { [0x03] = "usb", [0x05] = "bluetooth", [0x06] = "virtual", [0x19] = "host" };
    FILE *f = fopen("/proc/bus/input/devices", "re");
    char line[256], name[128] = "";
    unsigned bus = 0, vendor = 0, product = 0;
    DIR *d;
    struct dirent *e;

    if (f != NULL) {
        while (fgets(line, sizeof line, f) != NULL) {
            if (sscanf(line, "I: Bus=%x Vendor=%x Product=%x", &bus, &vendor, &product) == 3) {
                name[0] = 0;
            } else if (!strncmp(line, "N: Name=\"", 9)) {
                snprintf(name, sizeof name, "%s", line + 9);
                name[strcspn(name, "\"\n")] = 0;
            } else if (line[0] == '\n' && name[0] != 0) {
                host_log("watch: input \"%s\" (%s %04x:%04x)", name,
                         bus < sizeof buses / sizeof buses[0] && buses[bus] != NULL ? buses[bus] : "bus", vendor,
                         product);
                name[0] = 0;
            }
        }
        fclose(f);
    }
    /* the USB devices but hubs, by their ids and product names (no serial numbers) */
    if ((d = opendir("/sys/bus/usb/devices")) != NULL) {
        while ((e = readdir(d)) != NULL) {
            char path[320], id[16] = "", pr[16] = "", what[96] = "", cls[8] = "";

            if (e->d_name[0] == '.' || strchr(e->d_name, ':') != NULL) {
                continue;
            }
            snprintf(path, sizeof path, "/sys/bus/usb/devices/%s/bDeviceClass", e->d_name);
            if (slurp(path, cls, sizeof cls) && !strncmp(cls, "09", 2)) {
                continue;
            }
            snprintf(path, sizeof path, "/sys/bus/usb/devices/%s/idVendor", e->d_name);
            slurp(path, id, sizeof id);
            snprintf(path, sizeof path, "/sys/bus/usb/devices/%s/idProduct", e->d_name);
            slurp(path, pr, sizeof pr);
            snprintf(path, sizeof path, "/sys/bus/usb/devices/%s/product", e->d_name);
            slurp(path, what, sizeof what);
            id[strcspn(id, "\n")] = pr[strcspn(pr, "\n")] = what[strcspn(what, "\n")] = 0;
            if (id[0] != 0) {
                host_log("watch: usb %s:%s %s", id, pr, what);
            }
        }
        closedir(d);
    }
}

/* the programs running (not the kernel's threads, which have no command line), each name once */
static void log_programs(void)
{
    static char line[1024];
    int n = processes(procs_a, PROCS);
    size_t used = 0;

    for (int i = 0; i < n; i++) {
        char path[64], cmd[8];
        int seen = 0;

        snprintf(path, sizeof path, "/proc/%d/cmdline", procs_a[i].pid);
        if (!slurp(path, cmd, sizeof cmd)) {
            continue;
        }
        for (int j = 0; j < i && !seen; j++) {
            seen = !strcmp(procs_a[j].name, procs_a[i].name);
        }
        if (!seen && used + strlen(procs_a[i].name) + 2 < sizeof line) {
            used += snprintf(line + used, sizeof line - used, "%s%s", used ? " " : "", procs_a[i].name);
        }
    }
    host_log("watch: programs %s", line);
    nprocs_a = n;
    procs_at = now_ns();
}

static void log_system(void)
{
    struct utsname u;
    char khz[32] = "", release[64] = "", *r;
    long mhz;

    if (slurp("/media/fat/pinedra/VERSIONS", release, sizeof release) && (r = strstr(release, "release ")) != NULL) {
        memmove(release, r + 8, strlen(r + 8) + 1);
        release[strcspn(release, "\n")] = 0;
    } else {
        strcpy(release, "?");
    }
    slurp("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", khz, sizeof khz);
    mhz = atol(khz) / 1000;
    snprintf(khz, sizeof khz, "%ld MHz", mhz);
    host_log("watch: kernel %s, the ARM at %s, Pinedra %s", uname(&u) == 0 ? u.release : "?",
             mhz > 0 ? khz : "an unknown clock", release);
}

static void *watch_main(void *arg)
{
    static Sample s[2];
    cpu_set_t cpus;
    struct sched_param none = { 0 };
    uint32_t seen = 0;
    unsigned minute_late = 0, minute_worst = 0, minute_reports = 0;
    uint64_t minute_at;
    int cur = 0;

    (void)arg;
    CPU_ZERO(&cpus);
    CPU_SET(1, &cpus);
    pthread_setaffinity_np(pthread_self(), sizeof cpus, &cpus);
    pthread_setschedparam(pthread_self(), SCHED_IDLE, &none);
    pthread_setname_np(pthread_self(), "cfj-watch");
    log_system();
    log_devices();
    log_programs();
    sample(&s[cur]);
    minute_at = s[cur].at;
    while (!__atomic_load_n(&stop, __ATOMIC_ACQUIRE)) {
        struct timespec second = { 1, 0 };
        uint32_t seq = __atomic_load_n(&late_seq, __ATOMIC_ACQUIRE);

        if (seq == seen) {
            syscall(SYS_futex, &late_seq, FUTEX_WAIT_PRIVATE, seq, &second, NULL, 0);
            seq = __atomic_load_n(&late_seq, __ATOMIC_ACQUIRE);
        }
        if (seq != seen && !__atomic_load_n(&stop, __ATOMIC_ACQUIRE)) {
            struct timespec settle = { 0, SETTLE_MS * 1000000L };
            uint32_t worst, vsync;

            nanosleep(&settle, NULL);
            seq = __atomic_load_n(&late_seq, __ATOMIC_ACQUIRE);
            worst = __atomic_exchange_n(&burst_worst, 0, __ATOMIC_RELAXED);
            vsync = __atomic_exchange_n(&burst_vsync, 0, __ATOMIC_RELAXED);
            sample(&s[!cur]);
            if (minute_reports++ < REPORTS) {
                report(&s[cur], &s[!cur], worst, vsync - 1, seq - seen);
            }
            minute_late += seq - seen;
            minute_worst = worst > minute_worst ? worst : minute_worst;
            seen = seq;
        } else {
            sample(&s[!cur]);
        }
        cur = !cur;
        if (s[cur].at - minute_at >= 60000000000ull) {
            if (minute_late != 0) {
                host_log("late: %u frames in the last minute, the worst %.1f ms%s", minute_late, minute_worst / 1e3,
                         minute_reports > REPORTS ? " (the bursts after the first " REPORTS_TEXT " not described)" : "");
            }
            minute_late = minute_worst = minute_reports = 0;
            minute_at = s[cur].at;
        }
    }
    {
        struct timespec t;

        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
        watch_cpu_ns = (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
    }
    return NULL;
}

void mister_watch_start(void)
{
    game_tid = (int)syscall(SYS_gettid);
    hz = sysconf(_SC_CLK_TCK);
    if (hz <= 0) {
        hz = 100;
    }
    watch_began = now_ns();
    watching = pthread_create(&watcher, NULL, watch_main, NULL) == 0;
    if (!watching) {
        host_log("watch: no thread, so late frames are only counted");
    }
}

void mister_watch_end(void)
{
    if (watching) {
        __atomic_store_n(&stop, 1, __ATOMIC_RELEASE); /* (seen within the watcher's second at most) */
        syscall(SYS_futex, &late_seq, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0);
        pthread_join(watcher, NULL);
        watching = 0;
        host_log("watch: its thread took %.1f ms of CPU1 in %.0f s", watch_cpu_ns / 1e6, (now_ns() - watch_began) / 1e9);
    }
    if (run_late != 0) {
        host_log("late: %u frames in the run, the worst %.1f ms at vsync %u", run_late, run_worst_us / 1e3,
                 run_worst_vsync);
    } else {
        host_log("late: no frame in the run");
    }
}
