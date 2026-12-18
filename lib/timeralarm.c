/* SCE's libkernl: the timer alarms, one-shot handlers on the timer's counters. */
#include "eekernel.h"
#include "sceerrno.h"
#include "stddef.h"
#define ALARMS 64

/* an alarm: its handler, run from its counter's */
typedef struct alarm {
    struct alarm *next; /* the next free alarm */
    volatile int cid;   /* its counter; 0 when free */
    unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc);
    void *arg;
} ALARM;

/* an alarm's id: its address and its counter's low bits */
#define ALARM_ID(alarm, cid) (((unsigned int)(alarm) << 4) | ((cid) & 0xFE) | 1)
#define ALARM_OF(id) ((ALARM *)(((unsigned int)(id) >> 8) << 4))

static ALARM g_AlarmBuf[ALARMS];
static ALARM *g_pFreeAlarm;

static inline ALARM *AllocAlarm(void)
{
    ALARM *alarm = g_pFreeAlarm;

    if (alarm != NULL) {
        g_pFreeAlarm = alarm->next;
    }
    return alarm;
}

static inline void FreeAlarm(ALARM *alarm)
{
    alarm->next = g_pFreeAlarm;
    g_pFreeAlarm = alarm;
    alarm->cid = 0;
}

int _InitAlarm(void)
{
    int i;

    g_pFreeAlarm = g_AlarmBuf;
    for (i = 0; i < ALARMS; i++) {
        g_AlarmBuf[i].next = &g_AlarmBuf[i + 1];
    }
    g_AlarmBuf[ALARMS - 1].next = NULL;
    return 0;
}

static unsigned long AlarmHandler(int cid, unsigned long scheduled, unsigned long actual, void *arg, void *pc)
{
    ALARM *alarm = arg;
    unsigned long ret;

    ret = alarm->handler(ALARM_ID(alarm, cid), scheduled, actual, alarm->arg, pc);
    if (ret == 0) {
        FreeAlarm(alarm);
        return -1;
    }
    return ret;
}

int SetTimerAlarm(unsigned long clock,
                  unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                  void *arg)
{
    ALARM *alarm;
    int intr;
    int cid;

    if (handler == NULL) {
        return SCE_ERROR(SCE_EINVAL);
    }
    intr = DIntr();
    alarm = AllocAlarm();
    if (alarm == NULL) {
        if (intr) {
            EIntr();
        }
        return SCE_ERROR(SCE_KE_NO_FREE);
    }
    cid = AllocTimerCounter();
    if (cid < 0) {
        FreeAlarm(alarm);
        if (intr) {
            EIntr();
        }
        return cid;
    }
    alarm->handler = handler;
    alarm->arg = arg;
    alarm->cid = cid;
    SetTimerHandler(cid, clock, AlarmHandler, alarm);
    StartTimerCounter(cid);
    if (intr) {
        EIntr();
    }
    return ALARM_ID(alarm, cid);
}

int iSetTimerAlarm(unsigned long clock,
                   unsigned long (*handler)(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc),
                   void *arg)
{
    ALARM *alarm;
    int cid;

    if (handler == NULL) {
        return SCE_ERROR(SCE_EINVAL);
    }
    alarm = AllocAlarm();
    if (alarm == NULL) {
        return SCE_ERROR(SCE_KE_NO_FREE);
    }
    cid = iAllocTimerCounter();
    if (cid < 0) {
        FreeAlarm(alarm);
        return cid;
    }
    alarm->handler = handler;
    alarm->arg = arg;
    alarm->cid = cid;
    iSetTimerHandler(cid, clock, AlarmHandler, alarm);
    iStartTimerCounter(cid);
    return ALARM_ID(alarm, cid);
}

int ReleaseTimerAlarm(int id)
{
    ALARM *alarm = ALARM_OF(id);
    int intr;

    intr = DIntr();
    if (id < 0 || ((id ^ alarm->cid) & 0xFF) != 0) {
        if (intr) {
            EIntr();
        }
        return SCE_ERROR(SCE_KE_ILLEGAL_ID);
    }
    FreeTimerCounter(alarm->cid);
    FreeAlarm(alarm);
    if (intr) {
        EIntr();
    }
    return 0;
}

int iReleaseTimerAlarm(int id)
{
    ALARM *alarm = ALARM_OF(id);
    int ret;

    if (id < 0 || ((id ^ alarm->cid) & 0xFF) != 0) {
        return SCE_ERROR(SCE_KE_ILLEGAL_ID);
    }
    ret = iFreeTimerCounter(alarm->cid);
    if (ret == 0) {
        FreeAlarm(alarm);
    }
    return ret;
}
