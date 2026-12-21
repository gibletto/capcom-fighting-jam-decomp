/* The EE kernel library: the debug console, threads and semaphores, the cache and the interrupt handlers. */
#ifndef EEKERNEL_H
#define EEKERNEL_H

#define INTC_GS 0       /* the GS's interrupt */
#define INTC_VBLANK_S 2 /* the start of the vertical blank */
#define INTC_TIM2 11    /* timer 2: the system time's */

/* the DMA channels' interrupt causes (AddDmacHandler, EnableDmac) */
#define DMAC_VIF0 0
#define DMAC_VIF1 1
#define DMAC_GIF 2
#define DMAC_FROM_IPU 3
#define DMAC_TO_IPU 4
#define DMAC_SIF0 5 /* the channel from the IOP */
#define DMAC_SIF1 6 /* the channel to the IOP */
#define DMAC_SIF2 7
#define DMAC_FROM_SPR 8
#define DMAC_TO_SPR 9

/* the end of an interrupt handler: interrupts back on once its writes are done */
#ifdef HOST_PORT
#define ExitHandler() ((void)0) /* a host's vsync is no interrupt */
#else
#define ExitHandler() __asm__ __volatile__("sync.l\n" "ei\n")
#endif

#define STATUS_EIE 0x10000 /* the COP0 Status register's interrupt enable */

/* the gp register: a handler kept for another module runs with that module's */
static inline void *GetGP(void)
{
    void *gp;

    __asm__ __volatile__("move %0, $gp" : "=r"(gp) : : "memory");
    return gp;
}

/* sets gp; returns the one it had */
static inline void *SetGP(void *gp)
{
    void *old;

    __asm__ __volatile__("move %0, $gp\n\tmove $gp, %1" : "=&r"(old) : "r"(gp) : "memory");
    return old;
}

void scePrintf(const char *fmt, ...);
int kprintf(const char *fmt, ...); /* to the kernel's debug console */
void sceResetttyinit(void);
int sceTtyInit(void);
int sceTtyWrite(const char *buf, int len);
int sceTtyRead(char *buf, int len);
/* a thread's parameters, and its state as ReferThreadStatus gives it */
struct ThreadParam {
    int status;
    void *entry;
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
    int waitType;
    int waitId;
    int wakeupCount;
};

#define THS_RUN 0x01
#define THS_READY 0x02
#define THS_WAIT 0x04
#define THS_SUSPEND 0x08
#define THS_WAITSUSPEND 0x0C
#define THS_DORMANT 0x10

extern char _gp;  /* the linker's: where gp points, for a new thread's */
extern char _end; /* the linker's: where the heap starts */

int CreateThread(struct ThreadParam *param);
int StartThread(int tid, void *arg);
void ExitDeleteThread(void);
int GetThreadId(void);
int ReferThreadStatus(int tid, struct ThreadParam *param);
int iReferThreadStatus(int tid, struct ThreadParam *param);
int ChangeThreadPriority(int tid, int prio);
int SleepThread(void);
int WakeupThread(int tid);
int iWakeupThread(int tid);
int SuspendThread(int tid);
int iSuspendThread(int tid);
int _iWakeupThread(int tid);  /* the kernel's own, which can't wake the interrupted thread */
int _iSuspendThread(int tid); /* the kernel's own, which can't suspend the interrupted thread */
int RotateThreadReadyQueue(int prio);
int iRotateThreadReadyQueue(int prio);
int InitThread(void);
int ResumeThread(int tid);
int DelayThread(int usec);
/* a semaphore's parameters, and its state as ReferSemaStatus gives it */
struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
};

int CreateSema(struct SemaParam *param);
int DeleteSema(int sid);
int SignalSema(int sid);
int iSignalSema(int sid);
int WaitSema(int sid);
int PollSema(int sid);

/* FlushCache's operations */
#define WRITEBACK_DCACHE 0
#define INVALIDATE_DCACHE 1
#define INVALIDATE_ICACHE 2

void FlushCache(int operation);
void iFlushCache(int operation);
void SyncDCache(void *start, void *end);
void InvalidDCache(void *start, void *end);
void iSyncDCache(void *start, void *end);
void iInvalidDCache(void *start, void *end);
void _sceSDC(unsigned int start, unsigned int end); /* SyncDCache's: the lines in start to end, 64-aligned */
void _sceIDC(unsigned int start, unsigned int end); /* InvalidDCache's */
int AddIntcHandler(int cause, int (*handler)(int), int next);
int AddDmacHandler(int channel, int (*handler)(int), int next);
int AddDmacHandler2(int channel, int (*handler)(int channel, void *arg, void *addr), int next, void *arg);
int EnableIntc(int cause);
int EnableDmac(int channel);
int iEnableIntc(int cause);
int iDisableIntc(int cause);
int DisableIntc(int cause);
int DisableDmac(int channel);
int iEnableDmac(int channel);
int iDisableDmac(int channel);
int QueryIntrContext(void); /* 1 in an interrupt handler */
/* the kernel's own mask calls, which the ones above wrap with interrupts off and a sync */
int _EnableIntc(int cause);
int _DisableIntc(int cause);
int _EnableDmac(int channel);
int _DisableDmac(int channel);
int _iEnableIntc(int cause);
int _iDisableIntc(int cause);
int _iEnableDmac(int channel);
int _iDisableDmac(int channel);
int RemoveDmacHandler(int channel, int hid);
/* handler runs clock ticks from now; what it returns, if not 0, is when it runs again */
int SetTimerAlarm(unsigned long clock,
                  unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                  void *arg);
int iSetTimerAlarm(unsigned long clock,
                   unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                   void *arg);
int AddIntcHandler2(int cause, int (*handler)(int cause, void *arg, void *addr), int next, void *arg);
/* the timer: T2 counting the bus clock (the system time), with counters on it and handlers on the counters */
int InitTimer(int clks);
int EndTimer(void);
int GetTimerPreScaleFactor(void);
int StartTimerSystemTime(void);
int StopTimerSystemTime(void);
unsigned long iGetTimerSystemTime(void);
unsigned long GetTimerSystemTime(void);
int iAllocTimerCounter(void);
int AllocTimerCounter(void);
int iFreeTimerCounter(int id);
int FreeTimerCounter(int id);
int iGetTimerUsedUnusedCounters(unsigned int *used, unsigned int *unused);
int GetTimerUsedUnusedCounters(unsigned int *used, unsigned int *unused);
int iStartTimerCounter(int id);
int StartTimerCounter(int id);
int iStopTimerCounter(int id);
int StopTimerCounter(int id);
unsigned long SetTimerCount(int id, unsigned long count);
unsigned long iGetTimerBaseTime(int id);
unsigned long GetTimerBaseTime(int id);
unsigned long iGetTimerCount(int id);
unsigned long GetTimerCount(int id);
/* handler runs when the counter reaches schedule; what it returns, if not 0, is how much later it runs again (-1
   frees the counter) */
int iSetTimerHandler(int id, unsigned long schedule,
                     unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                     void *arg);
int SetTimerHandler(int id, unsigned long schedule,
                    unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                    void *arg);
void TimerBusClock2USec(unsigned long clock, unsigned int *sec, unsigned int *usec);
unsigned long TimerUSec2BusClock(unsigned int sec, unsigned int usec);
float TimerBusClock2Freq(unsigned long clock);
unsigned long TimerFreq2BusClock(float freq);
int _InitAlarm(void); /* InitTimer's: the alarms all free */
void InitAlarm(void);
void InitExecPS2(void);
void InitTLBFunctions(void);
int ReleaseTimerAlarm(int id);
int iReleaseTimerAlarm(int id);
int DIntr(void);
int Deci2Call(int func, unsigned int *param);
void SetVSyncFlag(volatile int *flag, volatile unsigned long *csr); /* both set at the next vertical blank */
void *EndOfHeap(void);
void Exit(int status);
/* the OSD's settings, as the kernel keeps them */
typedef struct {
    unsigned int spdifMode : 1;
    unsigned int screenType : 2;
    unsigned int videoOutput : 1;
    unsigned int japLanguage : 1;
    unsigned int ps1drvConfig : 8;
    unsigned int version : 3;
    unsigned int language : 5;
    unsigned int timezoneOffset : 11;
} sceOsdConfigParam;

void SetOsdConfigParam(sceOsdConfigParam *param);
void GetOsdConfigParam(sceOsdConfigParam *param);
int ExecPS2(void *entry, void *gp, int argc, char *argv[]);
void LoadExecPS2(const char *name, int argc, char *argv[]);
void ExecOSD(int argc, char *argv[]);
/* the kernel's own, which take the arguments from its argument area */
int _ExecPS2(void *entry, void *gp, int argc, char **argv);
int _LoadExecPS2(const char *name, int argc, char **argv);
int _ExecOSD(int argc, char **argv);
void _Exit(int status);
int InitTLB(void);
int InitTLB32MB(void);
int _InitTLB(void); /* the kernel's own */
int GetMemorySize(void);
void SetVTLBRefillHandler(int cause, void *handler);
void SetVCommonHandler(int cause, void *handler);
void *SetTLBHandler(void *handler);
void *SetDebugHandler(int cause, void *handler);
int PutTLBEntry(unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0, unsigned int EntryLo1);
int iPutTLBEntry(unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0, unsigned int EntryLo1);
int _SetTLBEntry(unsigned int index, unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0,
                 unsigned int EntryLo1);
int SetTLBEntry(unsigned int index, unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0,
                unsigned int EntryLo1);
int iSetTLBEntry(unsigned int index, unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0,
                 unsigned int EntryLo1);
int GetTLBEntry(unsigned int index, unsigned int *PageMask, unsigned int *EntryHi, unsigned int *EntryLo0,
                unsigned int *EntryLo1);
int iGetTLBEntry(unsigned int index, unsigned int *PageMask, unsigned int *EntryHi, unsigned int *EntryLo0,
                 unsigned int *EntryLo1);
int ProbeTLBEntry(unsigned int EntryHi, unsigned int *PageMask, unsigned int *EntryLo0, unsigned int *EntryLo1);
int iProbeTLBEntry(unsigned int EntryHi, unsigned int *PageMask, unsigned int *EntryLo0, unsigned int *EntryLo1);
int ExpandScratchPad(unsigned int page);
/* libkernl's TLB and debug exception handlers (asm) */
void _kTLBException(void);
void _kExitTLBHandler(void);
void _kDebugException(void);
extern char __ps2_klibinfo__[]; /* "PsIIlibkernl", then the library's version, 4 digits */
extern char **_kExecArg; /* the kernel's argument area: argv, then the strings */
int EIntr(void);
int RemoveIntcHandler(int cause, int hid);
void SetGsCrt(short interlace, short omode, short ffmode);
unsigned long GsPutIMR(unsigned long imr);
void VSync(void);  /* waits for the next vertical blank */
long VSync2(void); /* waits for the next vertical blank: the GS's CSR as it was then */

#endif
