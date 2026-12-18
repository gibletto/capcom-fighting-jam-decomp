/* SCE's libkernl: the thread calls an interrupt handler can't make on its own thread, passed to a thread of their
   own, and DelayThread. */
#include "eekernel.h"
#include "sceerrno.h"

#define TOP_WAKEUP 0  /* WakeupThread */
#define TOP_ROTATE 1  /* RotateThreadReadyQueue */
#define TOP_SUSPEND 2 /* SuspendThread */

#define TOP_REQUESTS 512

/* the requests topThread carries out, in a ring */
struct TopArg {
    int requestOut; /* the next to carry out */
    int requestIn;  /* the next free */
    struct {
        unsigned char mode; /* TOP_ */
        unsigned char data; /* the thread, or the priority */
    } request[TOP_REQUESTS];
};

static unsigned long _DelayThreadHandler(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc);

static int topId = 0;
static int topSema;
static struct TopArg topArg;

/* the thread the handler interrupted: iGetThreadId's system call, made in place */
static inline int InterruptedThread(void)
{
    int tid;

    __asm__ __volatile__("addiu $3, $0, -0x2F\n\tsyscall\n\tmove %0, $2" : "=r"(tid) : : "$2", "$3");
    return tid;
}

static void topThread(void *arg)
{
    struct TopArg *a = arg;
    int i;

    for (;;) {
        WaitSema(topSema);
        i = a->requestOut & (TOP_REQUESTS - 1);
        a->requestOut = i + 1;
        switch (a->request[i].mode) {
        case TOP_WAKEUP:
            WakeupThread(a->request[i].data);
            break;
        case TOP_ROTATE:
            RotateThreadReadyQueue(a->request[i].data);
            break;
        case TOP_SUSPEND:
            SuspendThread(a->request[i].data);
            break;
        default:
            kprintf("## internel error in libkernl.a!\n");
            break;
        }
    }
}

int InitThread(void)
{
    static char stack[0x400] __attribute__((aligned(16)));
    struct ThreadParam tp;
    struct SemaParam sp;

    if (topId > 0) {
        return -1;
    }
    sp.initCount = 0;
    sp.maxCount = 255;
    topSema = CreateSema(&sp);
    if (topSema < 0) {
        return -1;
    }
    tp.entry = topThread;
    tp.stack = stack;
    tp.stackSize = sizeof(stack);
    tp.gpReg = &_gp;
    tp.initPriority = 0;
    topId = CreateThread(&tp);
    if (topId < 0) {
        DeleteSema(topSema);
        return -1;
    }
    topArg.requestOut = 0;
    topArg.requestIn = 0;
    StartThread(topId, &topArg);
    ChangeThreadPriority(GetThreadId(), 1);
    return topId;
}

int iWakeupThread(int tid)
{
    int self = InterruptedThread();
    int i;

    if (self != tid) {
        return _iWakeupThread(tid);
    }
    if ((unsigned int)self >= 256 || topId == 0) {
        return -1;
    }
    i = topArg.requestIn & (TOP_REQUESTS - 1);
    topArg.requestIn = i + 1;
    topArg.request[i].mode = TOP_WAKEUP;
    topArg.request[i].data = self;
    iSignalSema(topSema);
    return self;
}

int iRotateThreadReadyQueue(int prio)
{
    int i;

    if ((unsigned int)prio >= 128 || topId == 0) {
        return -1;
    }
    i = topArg.requestIn & (TOP_REQUESTS - 1);
    topArg.requestIn = i + 1;
    topArg.request[i].mode = TOP_ROTATE;
    topArg.request[i].data = prio;
    iSignalSema(topSema);
    return prio;
}

int iSuspendThread(int tid)
{
    int self = InterruptedThread();
    int i;

    if (self != tid) {
        return _iSuspendThread(tid);
    }
    if ((unsigned int)self >= 256 || topId == 0) {
        return -1;
    }
    i = topArg.requestIn & (TOP_REQUESTS - 1);
    topArg.requestIn = i + 1;
    topArg.request[i].mode = TOP_SUSPEND;
    topArg.request[i].data = self;
    iSignalSema(topSema);
    return self;
}

int DelayThread(int usec)
{
    struct SemaParam sp;
    unsigned int status;
    int sid;
    int ret;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(status));
    if (!(status & STATUS_EIE)) {
        return SCE_ERROR(SCE_KE_CPUDI);
    }
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = (unsigned int)"DelayThread";
    sid = CreateSema(&sp);
    if (sid < 0) {
        return SCE_ERROR(SCE_KE_NO_SEMA);
    }
    ret = SetTimerAlarm(TimerUSec2BusClock(0, usec), _DelayThreadHandler, (void *)sid);
    if (ret < 0) {
        DeleteSema(sid);
        return ret;
    }
    WaitSema(sid);
    DeleteSema(sid);
    return 0;
}

static unsigned long _DelayThreadHandler(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc)
{
    iSignalSema((int)arg);
    ExitHandler();
    return 0;
}
