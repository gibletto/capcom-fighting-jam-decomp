/*
 * coro_psp.c  Coroutines on the PSP as threads, one running at a time and each waiting on its own semaphore: the
 * PSP stops dead when a thread makes a system call on a stack the kernel did not give it
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <pspkernel.h>
#include <pspthreadman.h>

#include "coro.h"

struct coro {
    SceUID thread, sema;
    int started;
    unsigned stack_size;
    void (*fn)(void*);
    void* arg;
};

static coro main_coro;
static coro* current;

/* the FPU's modes for the game: denormals flushed (the FPU has none), rounding to nearest, no traps. A new thread
   starts with traps on, and the firmware may leave a thread otherwise, so each coroutine sets them when it runs */
#define FPU_MODES 0x01000F83u   /* FS, the enables and the rounding mode */
#define FPU_GAME 0x01000000u

static void fpu_set(void) {
    uint32_t f;
    __asm__ volatile("cfc1 %0, $31" : "=r"(f));
    if ((f & FPU_MODES) != FPU_GAME) {
        f = (f & ~(FPU_MODES | 0x0003F000u)) | FPU_GAME;
        __asm__ volatile("ctc1 %0, $31" : : "r"(f));
    }
}

static void fail(const char* what, int err) {
    fprintf(stderr, "coro: %s failed (%08X)\n", what, (unsigned)err);
    abort();
}

static int entry(SceSize args, void* argp) {
    coro* c = *(coro**)argp;
    (void)args;
    fpu_set();
    c->fn(c->arg);
    abort();                                            /* a coroutine never returns */
    return 0;
}

static void make_thread(coro* c) {
    c->thread = sceKernelCreateThread("game", entry, sceKernelGetThreadCurrentPriority(), c->stack_size,
                                      THREAD_ATTR_USER | THREAD_ATTR_VFPU, NULL);
    if (c->thread < 0) {
        fail("sceKernelCreateThread", c->thread);
    }
    c->started = 0;
}

coro* coro_self(void) {
    if (current == NULL) {
        main_coro.thread = sceKernelGetThreadId();
        main_coro.sema = sceKernelCreateSema("coro", 0, 0, 1, NULL);
        main_coro.started = 1;
        current = &main_coro;
        fpu_set();
    }
    return current;
}

coro* coro_create(void (*fn)(void*), void* arg, unsigned stack_size) {
    coro* c = calloc(1, sizeof(coro));
    coro_self();
    if (c == NULL) {
        fail("calloc", 0);
    }
    c->sema = sceKernelCreateSema("coro", 0, 0, 1, NULL);
    if (c->sema < 0) {
        fail("sceKernelCreateSema", c->sema);
    }
    c->stack_size = stack_size;
    c->fn = fn;
    c->arg = arg;
    make_thread(c);
    return c;
}

void coro_restart(coro* c, void (*fn)(void*), void* arg) {
    if (c != current && c != &main_coro) {
        sceKernelTerminateDeleteThread(c->thread);
        sceKernelDeleteSema(c->sema);
        c->sema = sceKernelCreateSema("coro", 0, 0, 1, NULL);
        c->fn = fn;
        c->arg = arg;
        make_thread(c);
    }
}

void coro_delete(coro* c) {
    if (c != NULL && c != current && c != &main_coro) {
        sceKernelTerminateDeleteThread(c->thread);
        sceKernelDeleteSema(c->sema);
        free(c);
    }
}

void coro_switch(coro* to) {
    coro* from = coro_self();
    if (to == from) {
        return;
    }
    current = to;
    if (!to->started) {
        to->started = 1;
        sceKernelStartThread(to->thread, sizeof to, &to);
    } else {
        sceKernelSignalSema(to->sema, 1);
    }
    sceKernelWaitSema(from->sema, 1, NULL);
    fpu_set();
}
