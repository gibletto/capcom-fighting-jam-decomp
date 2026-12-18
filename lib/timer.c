/* SCE's libkernl: the timer, T2 counting the bus clock, with counters and handlers on it. */
#include "eekernel.h"
#include "eeregs.h"
#include "sceerrno.h"
#include "stddef.h"
#include "string.h"

/* a register as the kernel sees it, in its uncached segment */
#define KSEG1(reg) ((volatile unsigned int *)((unsigned int)(reg) | 0xA0000000))

#define COUNTERS 128
#define BUSCLK 147456000 /* the bus clock, in Hz */

#define COUNTER_STARTED 0x1
#define COUNTER_HANDLER 0x2 /* a handler set: on the alarm list while started */

/* T2's compare interrupt: no sooner than this many bus clocks from now */
#define COMP_MARGIN 0x7333
/* a handler's next run: no sooner than this many bus clocks after its last */
#define HANDLER_MIN 0x3999

/* a counter: its id gives its address (on 64 bytes) and a sequence number */
typedef struct counter {
    struct counter *next;
    struct counter *prev;
    volatile int id;      /* the sequence number << 1 | 1; 0 when free */
    unsigned int mode;    /* COUNTER_ flags */
    unsigned long base;   /* the system time when last started */
    unsigned long count;  /* the count when last stopped */
    unsigned long target; /* the count at which the handler runs */
    unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc);
    void *gp; /* the handler's */
    void *arg;
} __attribute__((aligned(64))) COUNTER;

#define COUNTER_ID(c) (((int)(c) << 4) | (c)->id)
#define COUNTER_OF(id) ((COUNTER *)(((unsigned int)(id) >> 10) << 6))
#define ID_SEQ(id) ((id) & 0x3FF)

typedef struct {
    volatile unsigned long overflows; /* T2's: the system time's high bits */
    int hid;                          /* cbTimerHandler's id; -1 when the timer is not set up */
    volatile int seq;                 /* the last counter's sequence number */
    volatile int used;                /* the counters in use */
    COUNTER *free;                    /* the free counters */
    COUNTER *alarms;                  /* the started counters with handlers, soonest first */
    volatile int current;             /* the id of the counter whose handler runs; -1 */
} TIMER;

static void SetNextComp(unsigned long now);
static void InsertAlarm(COUNTER *c);
static COUNTER *UnlinkAlarm(COUNTER *c);
static int cbTimerHandler(int cause, void *arg, void *pc);

static COUNTER g_CounterBuf[COUNTERS];
static TIMER g_Timer = { 0, -1, 1, 0, NULL, NULL, -1 };

/* sets a timer register: T2's are the kernel's, so it is written with the CPU in kernel mode */
void SetT2(volatile unsigned int *reg, unsigned int value)
{
    unsigned int ie;
    unsigned int status;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(ie));
    ie &= STATUS_EIE;
    if (ie) {
        do {
            __asm__ __volatile__("di; sync.p; mfc0 %0, $12" : "=r"(status));
        } while (status & STATUS_EIE);
    }
    __asm__ __volatile__("mfc0 %0, $12\n\tsync.p" : "=r"(status));
    status = ((status | 6) ^ 2) | ie;
    __asm__ __volatile__("mtc0 %0, $12\n\tsync.p" : : "r"(status));
    *reg = value;
    __asm__ __volatile__(".set noreorder\n\tmtc0 $31, $30\n\tsync.p\n\teret\n\t.set reorder");
}

void SetT2_COUNT(unsigned int count)
{
    SetT2(KSEG1(T2_COUNT), count);
}

void SetT2_MODE(unsigned int mode)
{
    SetT2(KSEG1(T2_MODE), mode);
}

void SetT2_COMP(unsigned int comp)
{
    SetT2(KSEG1(T2_COMP), comp);
}

int InitTimer(int clks)
{
    int intr;
    int hid;
    int i;
    unsigned int mode;

    if (g_Timer.hid >= 0) {
        return SCE_ERROR(SCE_KE_CALLMISS);
    }
    g_Timer.overflows = 0;
    g_Timer.used = 0;
    memset(g_CounterBuf, 0, sizeof(g_CounterBuf));
    g_Timer.free = g_CounterBuf;
    for (i = 0; i < COUNTERS; i++) {
        g_CounterBuf[i].next = &g_CounterBuf[i + 1];
    }
    g_CounterBuf[COUNTERS - 1].next = NULL;
    _InitAlarm();
    hid = AddIntcHandler2(INTC_TIM2, cbTimerHandler, 0, NULL);
    if (hid < 0) {
        return SCE_ERROR(SCE_KE_NO_INTRHANDLER);
    }
    g_Timer.hid = hid;
    intr = DIntr();
    mode = *T2_MODE;
    mode = (mode & ~T_MODE_CLKS_M) | clks;
    mode |= T_MODE_CMPE_M | T_MODE_OVFE_M;
    if (!(mode & T_MODE_CUE_M)) {
        mode |= T_MODE_EQUF_M | T_MODE_OVFF_M | T_MODE_CUE_M;
        SetT2_COUNT(0);
        SetT2_COMP(0xFFFF);
    }
    SetT2_MODE(mode);
    EnableIntc(INTC_TIM2);
    if (intr) {
        EIntr();
    }
    return 0;
}

int EndTimer(void)
{
    int intr;

    if (g_Timer.hid < 0) {
        return SCE_ERROR(SCE_KE_CALLMISS);
    }
    if (g_Timer.used != 0) {
        return SCE_ERROR(SCE_EBUSY);
    }
    intr = DIntr();
    if (RemoveIntcHandler(INTC_TIM2, g_Timer.hid) == 0) {
        DisableIntc(INTC_TIM2);
        SetT2_MODE(T_MODE_EQUF_M | T_MODE_OVFF_M);
        SetT2_COUNT(0);
    }
    g_Timer.overflows = 0;
    g_Timer.hid = -1;
    if (intr) {
        EIntr();
    }
    return 0;
}

int GetTimerPreScaleFactor(void)
{
    if (g_Timer.hid < 0) {
        return SCE_ERROR(SCE_KE_CALLMISS);
    }
    return *T2_MODE & T_MODE_CLKS_M;
}

int StartTimerSystemTime(void)
{
    int intr;
    unsigned int mode;

    intr = DIntr();
    mode = *T2_MODE;
    if (mode & T_MODE_CUE_M) {
        if (intr) {
            EIntr();
        }
        return 1;
    }
    SetT2_MODE((mode & ~(T_MODE_EQUF_M | T_MODE_OVFF_M)) | T_MODE_CUE_M);
    SetNextComp(iGetTimerSystemTime());
    if (intr) {
        EIntr();
    }
    return 0;
}

int StopTimerSystemTime(void)
{
    int intr;
    unsigned int mode;

    intr = DIntr();
    mode = *T2_MODE;
    if (!(mode & T_MODE_CUE_M)) {
        if (intr) {
            EIntr();
        }
        return 0;
    }
    SetT2_MODE(mode & ~(T_MODE_EQUF_M | T_MODE_OVFF_M | T_MODE_CUE_M));
    if (intr) {
        EIntr();
    }
    return 1;
}

/* the count a started counter with a handler waits for, as a system time */
#define ALARM_TIME(c) ((c)->target + (c)->base - (c)->count)

/* sets T2's compare to the soonest handler's time; handlers due close together run together */
static void SetNextComp(unsigned long now)
{
    COUNTER *c = g_Timer.alarms;
    unsigned long time;
    unsigned long next;
    unsigned int mode;
    int clks;

    if (g_Timer.current < 0) {
        mode = *T2_MODE;
        if (c == NULL) {
            SetT2_COMP(0);
            SetT2_MODE(mode & ~T_MODE_OVFF_M);
        } else {
            time = ALARM_TIME(c);
            for (c = c->next; c != NULL; c = c->next) {
                next = ALARM_TIME(c);
                if (next < time + COMP_MARGIN) {
                    time = next;
                    continue;
                }
                break;
            }
            clks = mode & T_MODE_CLKS_M;
            if ((long)(time - now) < COMP_MARGIN) {
                SetT2_COMP(*T2_COUNT + (int)((unsigned long)COMP_MARGIN >> (clks << 2)));
                SetT2_MODE(mode & ~T_MODE_OVFF_M);
            } else {
                SetT2_MODE(mode & ~T_MODE_OVFF_M);
                SetT2_COMP(time >> (clks << 2));
            }
        }
    }
}

/* puts a counter on the alarm list, in order of its time */
static void InsertAlarm(COUNTER *c)
{
    COUNTER *prev = NULL;
    COUNTER *p;
    unsigned long time = ALARM_TIME(c);

    for (p = g_Timer.alarms; p != NULL; p = p->next) {
        if (time < ALARM_TIME(p)) {
            break;
        }
        prev = p;
    }
    c->prev = prev;
    c->next = p;
    if (p != NULL) {
        p->prev = c;
    }
    if (prev != NULL) {
        prev->next = c;
    } else {
        g_Timer.alarms = c;
    }
}

/* takes a counter off the alarm list: the one after it */
static COUNTER *UnlinkAlarm(COUNTER *c)
{
    COUNTER *next = c->next;

    if (c->prev != NULL) {
        c->prev->next = next;
    } else {
        g_Timer.alarms = next;
    }
    if (next != NULL) {
        next->prev = c->prev;
    }
    c->prev = NULL;
    return next;
}

/* the system time: T2's count with its overflows, in bus clocks */
static inline unsigned long SystemTime(void)
{
    unsigned int count = *T2_COUNT;
    unsigned int mode = *T2_MODE;

    if (mode & T_MODE_OVFF_M) {
        g_Timer.overflows++;
        SetT2_MODE(mode & ~T_MODE_EQUF_M);
        count = *T2_COUNT;
    }
    return ((g_Timer.overflows << 16) | count) << ((mode & T_MODE_CLKS_M) << 2);
}

/* T2's interrupt: runs the handlers due, then sets the compare for the next */
static int cbTimerHandler(int cause, void *arg, void *pc)
{
    COUNTER *c;
    COUNTER *next;
    unsigned long now;
    unsigned long ret;
    unsigned long actual;

    if (*T2_MODE & T_MODE_EQUF_M) {
        for (c = g_Timer.alarms; c != NULL; c = next) {
            unsigned long time = ALARM_TIME(c);

            now = SystemTime();
            if (now < time) {
                break;
            }
            next = UnlinkAlarm(c);
            g_Timer.current = COUNTER_ID(c);
            actual = now + c->count - c->base;
            __asm__ __volatile__("lw $gp, %0" : : "m"(c->gp));
            ret = c->handler(COUNTER_ID(c), c->target, actual, c->arg, pc);
            if (ret == 0) {
                c->mode &= ~COUNTER_HANDLER;
            } else if (ret == (unsigned long)-1) {
                c->next = g_Timer.free;
                g_Timer.free = c;
                c->mode = 0;
                c->id = 0;
            } else {
                if (ret < HANDLER_MIN) {
                    ret = HANDLER_MIN;
                }
                c->target += ret;
                InsertAlarm(c);
            }
        }
    }
    g_Timer.current = -1;
    SetNextComp(SystemTime());
    SystemTime(); /* counts an overflow that came meanwhile */
    ExitHandler();
    return 0;
}

/* the system time, read in one go: T2's count, with an overflow T2 has flagged but cbTimerHandler not yet counted */
#define GET_SYSTEM_TIME(time)                                    \
    __asm__ __volatile__(".set noreorder\n"                      \
                         "\tlwu %0, 0(%1)\n"                     \
                         "\tlw $8, 0x10(%1)\n"                   \
                         "\tld $10, %2\n"                        \
                         "\tandi $9, $8, 0x800\n"                \
                         "\tbeqz $9, 1f\n"                       \
                         "\taddiu $9, $0, 2\n"                   \
                         "\tlwu %0, 0(%1)\n"                     \
                         "\tdaddiu $10, $10, 1\n"                \
                         "1:\tandi $8, $8, 3\n"                  \
                         "\tdsll $10, $10, 16\n"                 \
                         "\tmovz $9, $0, $8\n"                   \
                         "\tor %0, %0, $10\n"                    \
                         "\tdsllv $9, $9, $8\n"                  \
                         "\tdsllv %0, %0, $9\n"                  \
                         "\t.set reorder"                        \
                         : "=&r"(time)                           \
                         : "r"(T2_COUNT), "m"(g_Timer.overflows) \
                         : "$8", "$9", "$10")

unsigned long iGetTimerSystemTime(void)
{
    unsigned long time;

    GET_SYSTEM_TIME(time);
    return time;
}

unsigned long GetTimerSystemTime(void)
{
    int intr;
    unsigned long time;

    intr = DIntr();
    GET_SYSTEM_TIME(time);
    if (intr) {
        EIntr();
    }
    return time;
}

int iAllocTimerCounter(void)
{
    COUNTER *c = g_Timer.free;

    if (c == NULL) {
        return SCE_ERROR(SCE_KE_NO_FREE);
    }
    g_Timer.used++;
    g_Timer.free = c->next;
    c->handler = NULL;
    c->mode = 0;
    c->count = 0;
    g_Timer.seq++;
    c->id = ((g_Timer.seq << 1) & 0x3FE) | 1;
    return COUNTER_ID(c);
}

int AllocTimerCounter(void)
{
    int intr;
    int id;

    intr = DIntr();
    id = iAllocTimerCounter();
    if (intr) {
        EIntr();
    }
    return id;
}

int iFreeTimerCounter(int id)
{
    COUNTER *c = COUNTER_OF(id);

    if (id < 0 || ID_SEQ(id) != c->id) {
        return SCE_ERROR(SCE_KE_ILLEGAL_ID);
    }
    if (g_Timer.current == id) {
        return SCE_ERROR(SCE_EBUSY);
    }
    if (c->mode & COUNTER_HANDLER) {
        UnlinkAlarm(c);
    }
    c->id = 0;
    c->mode = 0;
    c->next = g_Timer.free;
    g_Timer.free = c;
    g_Timer.used--;
    return 0;
}

int FreeTimerCounter(int id)
{
    int intr;
    int ret;

    intr = DIntr();
    ret = iFreeTimerCounter(id);
    if (intr) {
        EIntr();
    }
    return ret;
}

int iGetTimerUsedUnusedCounters(unsigned int *used, unsigned int *unused)
{
    if (g_Timer.hid < 0) {
        return SCE_ERROR(SCE_KE_CALLMISS);
    }
    if (used != NULL) {
        *used = g_Timer.used;
    }
    if (unused != NULL) {
        *unused = COUNTERS - g_Timer.used;
    }
    return 0;
}

int GetTimerUsedUnusedCounters(unsigned int *used, unsigned int *unused)
{
    int intr;
    int ret;

    intr = DIntr();
    ret = iGetTimerUsedUnusedCounters(used, unused);
    if (intr) {
        EIntr();
    }
    return ret;
}

int iStartTimerCounter(int id)
{
    COUNTER *c = COUNTER_OF(id);
    unsigned long now;

    if (id < 0 || ID_SEQ(id) != c->id) {
        return SCE_ERROR(SCE_KE_ILLEGAL_ID);
    }
    if (g_Timer.current == id) {
        return SCE_ERROR(SCE_EBUSY);
    }
    if (c->mode & COUNTER_STARTED) {
        return 1;
    }
    now = iGetTimerSystemTime();
    c->base = now;
    c->mode |= COUNTER_STARTED;
    if (c->mode & COUNTER_HANDLER) {
        InsertAlarm(c);
        SetNextComp(now);
    }
    return 0;
}

int StartTimerCounter(int id)
{
    int intr;
    int ret;

    intr = DIntr();
    ret = iStartTimerCounter(id);
    if (intr) {
        EIntr();
    }
    return ret;
}

int iStopTimerCounter(int id)
{
    COUNTER *c = COUNTER_OF(id);
    unsigned long now;

    if (id < 0 || ID_SEQ(id) != c->id) {
        return SCE_ERROR(SCE_KE_ILLEGAL_ID);
    }
    if (g_Timer.current == id) {
        return SCE_ERROR(SCE_EBUSY);
    }
    if (!(c->mode & COUNTER_STARTED)) {
        return 0;
    }
    now = iGetTimerSystemTime();
    c->count += now - c->base;
    c->mode &= ~COUNTER_STARTED;
    if (c->mode & COUNTER_HANDLER) {
        UnlinkAlarm(c);
        SetNextComp(now);
    }
    return 1;
}

int StopTimerCounter(int id)
{
    int intr;
    int ret;

    intr = DIntr();
    ret = iStopTimerCounter(id);
    if (intr) {
        EIntr();
    }
    return ret;
}

unsigned long SetTimerCount(int id, unsigned long count)
{
    COUNTER *c = COUNTER_OF(id);
    int intr;
    unsigned long old;
    unsigned long now;

    intr = DIntr();
    if (id < 0 || ID_SEQ(id) != c->id || g_Timer.current == id) {
        if (intr) {
            EIntr();
        }
        return -1;
    }
    old = c->count;
    if (c->mode & COUNTER_STARTED) {
        now = iGetTimerSystemTime();
        old += now - c->base;
        c->base = now;
        c->count = count;
    } else {
        c->count = count;
    }
    if (intr) {
        EIntr();
    }
    return old;
}

unsigned long iGetTimerBaseTime(int id)
{
    COUNTER *c = COUNTER_OF(id);

    if (id < 0 || ID_SEQ(id) != c->id) {
        return -1;
    }
    if (c->mode & COUNTER_STARTED) {
        return c->base - c->count;
    }
    return 0;
}

unsigned long GetTimerBaseTime(int id)
{
    int intr;
    unsigned long ret;

    intr = DIntr();
    ret = iGetTimerBaseTime(id);
    if (intr) {
        EIntr();
    }
    return ret;
}

unsigned long iGetTimerCount(int id)
{
    COUNTER *c = COUNTER_OF(id);
    unsigned long count;

    if (id < 0 || ID_SEQ(id) != c->id) {
        return -1;
    }
    count = c->count;
    if (c->mode & COUNTER_STARTED) {
        count += iGetTimerSystemTime() - c->base;
    }
    return count;
}

unsigned long GetTimerCount(int id)
{
    int intr;
    unsigned long ret;

    intr = DIntr();
    ret = iGetTimerCount(id);
    if (intr) {
        EIntr();
    }
    return ret;
}

int iSetTimerHandler(int id, unsigned long schedule,
                     unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                     void *arg)
{
    COUNTER *c = COUNTER_OF(id);

    if (id < 0 || ID_SEQ(id) != c->id) {
        return SCE_ERROR(SCE_KE_ILLEGAL_ID);
    }
    if (g_Timer.current == id) {
        return SCE_ERROR(SCE_EBUSY);
    }
    if (c->mode & COUNTER_HANDLER) {
        UnlinkAlarm(c);
    }
    c->handler = handler;
    if (handler == NULL) {
        c->mode &= ~COUNTER_HANDLER;
    } else {
        c->target = schedule;
        c->mode |= COUNTER_HANDLER;
        __asm__ __volatile__("sw $gp, %0" : "=m"(c->gp) : : "memory");
        c->arg = arg;
        if (c->mode & COUNTER_STARTED) {
            InsertAlarm(c);
        }
    }
    SetNextComp(iGetTimerSystemTime());
    return 0;
}

int SetTimerHandler(int id, unsigned long schedule,
                    unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                    void *arg)
{
    int intr;
    int ret;

    intr = DIntr();
    ret = iSetTimerHandler(id, schedule, handler, arg);
    if (intr) {
        EIntr();
    }
    return ret;
}

void TimerBusClock2USec(unsigned long clock, unsigned int *sec, unsigned int *usec)
{
    unsigned int s = clock / BUSCLK;

    if (sec != NULL) {
        *sec = s;
    }
    if (usec != NULL) {
        *usec = (clock - (unsigned long)s * BUSCLK) * 1000000 / BUSCLK;
    }
}

unsigned long TimerUSec2BusClock(unsigned int sec, unsigned int usec)
{
    return (unsigned long)sec * BUSCLK + (unsigned long)usec * BUSCLK / 1000000;
}

float TimerBusClock2Freq(unsigned long clock)
{
    return (float)BUSCLK / clock;
}

unsigned long TimerFreq2BusClock(float freq)
{
    return (float)BUSCLK / freq;
}
