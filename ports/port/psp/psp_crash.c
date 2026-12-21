/*
 * psp_crash.c  A crash's report in the log. Through the custom firmware's kubridge the kernel's default exception
 * handler becomes ours, and so do the bus errors' (a null pointer's), on which the kernel would end the thread
 * itself. The vector keeps the registers and sends the thread on to crash_report, which writes the log held in
 * memory (host_log_hold), then the cause, the registers, the code at EPC and the return addresses on the stack, and
 * ends the program. At the start a test fault (an unaligned load: a PSP faults on it, PPSSPP doesn't) says in the
 * log whether the handler is in place. The handlers are given back before the program ends.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <kubridge.h>
#include <pspkernel.h>
#include <pspthreadman.h>
#include <systemctrl.h>

#include "host.h"
#include "psp_crash.h"

/* the layout the vector stores */
typedef struct {
    uint32_t r[32];
    uint32_t hi, lo, status, cause, epc, badvaddr;
} CRASH_REGS;

/* (used: the vector below names them, which link-time optimization doesn't see) */
#define ASM_NAMED __attribute__((used, externally_visible))
ASM_NAMED CRASH_REGS crash_regs;
ASM_NAMED uint32_t crash_probe_pc = 1; /* the test fault's address while it runs, else 1 */
ASM_NAMED uint32_t crash_sp;           /* the report's own stack, for a crash on none of the program's */
static uint32_t crash_stack[4096] __attribute__((aligned(16)));

extern char _ftext[], _etext[];

void crash_report(CRASH_REGS *r);
void crash_vector(void);
void crash_vector_ibe(void);
void crash_vector_dbe(void);

/* kernel mode, interrupts off, the thread's v0 and v1 in COP0's control registers 4 and 5. The test fault goes on
   past its load, its Status kept in crash_probe_pc (odd: never an address). Any other exception's registers are
   kept and the eret goes to crash_report, in the thread's own mode: 1 KB down the thread's own stack when that is
   the program's memory (the kernel ends a thread whose sp leaves its stack), else on crash_stack */
__asm__(".text\n"
        ".align 2\n"
        ".globl crash_vector\n"
        ".type crash_vector, @function\n"
        ".ent crash_vector\n"
        "crash_vector:\n"
        ".set push\n"
        ".set noreorder\n"
        ".set noat\n"
        "nop\n"
        "nop\n"
        "lui $2, %hi(crash_probe_pc)\n"
        "lw $2, %lo(crash_probe_pc)($2)\n"
        "mfc0 $3, $14\n"
        "bne $2, $3, 1f\n"
        "nop\n"
        "addiu $3, $3, 4\n"
        "mtc0 $3, $14\n"
        "lui $2, %hi(crash_probe_pc)\n"
        "mfc0 $3, $12\n"
        "ori $3, $3, 1\n"
        "sw $3, %lo(crash_probe_pc)($2)\n"
        "cfc0 $2, $4\n"
        "cfc0 $3, $5\n"
        "sync\n"
        "nop\n"
        "nop\n"
        "eret\n"
        "nop\n"
        "1:\n"
        "lui $2, %hi(crash_regs)\n"
        "addiu $2, $2, %lo(crash_regs)\n"
        "sw $0, 0($2)\n"
        "sw $1, 4($2)\n"
        "cfc0 $1, $4\n"
        "sw $1, 8($2)\n"
        "cfc0 $1, $5\n"
        "sw $1, 12($2)\n"
        "sw $4, 16($2)\n"
        "sw $5, 20($2)\n"
        "sw $6, 24($2)\n"
        "sw $7, 28($2)\n"
        "sw $8, 32($2)\n"
        "sw $9, 36($2)\n"
        "sw $10, 40($2)\n"
        "sw $11, 44($2)\n"
        "sw $12, 48($2)\n"
        "sw $13, 52($2)\n"
        "sw $14, 56($2)\n"
        "sw $15, 60($2)\n"
        "sw $16, 64($2)\n"
        "sw $17, 68($2)\n"
        "sw $18, 72($2)\n"
        "sw $19, 76($2)\n"
        "sw $20, 80($2)\n"
        "sw $21, 84($2)\n"
        "sw $22, 88($2)\n"
        "sw $23, 92($2)\n"
        "sw $24, 96($2)\n"
        "sw $25, 100($2)\n"
        "sw $26, 104($2)\n"
        "sw $27, 108($2)\n"
        "sw $28, 112($2)\n"
        "sw $29, 116($2)\n"
        "sw $30, 120($2)\n"
        "sw $31, 124($2)\n"
        "mfhi $1\n"
        "sw $1, 128($2)\n"
        "mflo $1\n"
        "sw $1, 132($2)\n"
        "mfc0 $1, $12\n"
        "sw $1, 136($2)\n"
        "mfc0 $3, $13\n"
        "sw $3, 140($2)\n"
        "mfc0 $3, $14\n"
        "sw $3, 144($2)\n"
        "mfc0 $3, $8\n"
        "sw $3, 148($2)\n"
        "lui $3, %hi(crash_report)\n"
        "addiu $3, $3, %lo(crash_report)\n"
        "mtc0 $3, $14\n"
        "lui $3, 0x0880\n"                      /* sp in 0x08800000-0x0BFFFFFF: the thread's own, kept */
        "sltu $1, $29, $3\n"
        "bnez $1, 2f\n"
        "lui $3, 0x0C00\n"
        "sltu $1, $29, $3\n"
        "beqz $1, 2f\n"
        "li $1, -16\n"
        "addiu $29, $29, -1024\n"
        "b 3f\n"
        "and $29, $29, $1\n"
        "2:\n"
        "lui $3, %hi(crash_sp)\n"
        "lw $29, %lo(crash_sp)($3)\n"
        "3:\n"
        "move $4, $2\n"
        "sync\n"
        "nop\n"
        "nop\n"
        "eret\n"
        "nop\n"
        ".set pop\n"
        ".end crash_vector\n"
        ".size crash_vector, .-crash_vector\n");

/* the same for the bus errors' chains: each handler's first two words are the kernel's, to link it by */
__asm__(".text\n"
        ".align 2\n"
        ".set push\n"
        ".set noreorder\n"
        ".globl crash_vector_ibe\n"
        "crash_vector_ibe:\n"
        "nop\n"
        "nop\n"
        "j crash_vector + 8\n"
        "nop\n"
        ".globl crash_vector_dbe\n"
        "crash_vector_dbe:\n"
        "nop\n"
        "nop\n"
        "j crash_vector + 8\n"
        "nop\n"
        ".set pop\n");

/* ---- the report ---- */

static const char *cause_name(unsigned code)
{
    static const char *const names[16] = {
        "interrupt", "TLB modified", "TLB load", "TLB store", "address error on a load or fetch (unaligned, or a kernel "
        "address)", "address error on a store (unaligned, or a kernel address)", "bus error on a fetch",
        "bus error on a load or store (a null pointer's, say)", "syscall", "break", "reserved instruction",
        "coprocessor unusable", "overflow", "trap", NULL, "floating point",
    };

    return code < 16 && names[code] != NULL ? names[code] : "?";
}

static int in_text(uint32_t a)
{
    return (a & 3) == 0 && a >= (uint32_t)(uintptr_t)_ftext && a < (uint32_t)(uintptr_t)_etext;
}

/* the program's memory, or the kernel's (a crash inside a call to it) */
static int in_stack(uint32_t a)
{
    return (a & 3) == 0 && ((a >= 0x08800000u && a < 0x0C000000u) || (a >= 0x88000000u && a < 0x8C000000u));
}

/* a call's return address: a jal or jalr two words before it */
static int after_call(uint32_t ra)
{
    uint32_t insn;

    if (!in_text(ra) || ra < (uint32_t)(uintptr_t)_ftext + 8) {
        return 0;
    }
    insn = *(const uint32_t *)(uintptr_t)(ra - 8);
    return insn >> 26 == 3 || (insn >> 26 == 0 && (insn & 0x3F) == 9);
}

static volatile int crashed;

ASM_NAMED void crash_report(CRASH_REGS *r)
{
    static const char *const reg[32] = { "zr", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2",
                                         "t3", "t4", "t5", "t6", "t7", "s0", "s1", "s2", "s3", "s4", "s5",
                                         "s6", "s7", "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra" };
    unsigned code = r->cause >> 2 & 31, i, n;
    uint32_t sp = r->r[29], a;
    int kernel = (r->status & 0x18u) != 0x10u; /* (KSU: not the user's mode) */
    SceKernelThreadInfo th;

    if (crashed++) {
        sceKernelExitGame();
    }
    host_log_release(); /* (the lines held so far first: the report's then go straight to the file) */
    memset(&th, 0, sizeof th);
    th.size = sizeof th;
    if (sceKernelReferThreadStatus(sceKernelGetThreadId(), &th) < 0) {
        snprintf(th.name, sizeof th.name, "(none: an interrupt's handler)");
    }
    host_log("crash: %s (cause %08lX) in thread %s at vsync %u%s", cause_name(code), (unsigned long)r->cause,
             th.name, host_vsyncs, kernel ? ", inside the kernel" : "");
    host_log("  EPC %08lX  BadVAddr %08lX  ra %08lX  sp %08lX  Status %08lX%s", (unsigned long)r->epc,
             (unsigned long)r->badvaddr, (unsigned long)r->r[31], (unsigned long)sp, (unsigned long)r->status,
             r->cause & 0x80000000u ? "  (in a delay slot)" : "");
    for (i = 0; i < 32; i += 4) {
        host_log("  %s %08lX  %s %08lX  %s %08lX  %s %08lX", reg[i], (unsigned long)r->r[i], reg[i + 1],
                 (unsigned long)r->r[i + 1], reg[i + 2], (unsigned long)r->r[i + 2], reg[i + 3],
                 (unsigned long)r->r[i + 3]);
    }
    host_log("  hi %08lX  lo %08lX", (unsigned long)r->hi, (unsigned long)r->lo);
    if (in_text(r->epc) && r->epc >= (uint32_t)(uintptr_t)_ftext + 16 && r->epc + 16 <= (uint32_t)(uintptr_t)_etext) {
        const uint32_t *p = (const uint32_t *)(uintptr_t)(r->epc - 16);

        host_log("  code from EPC-16: %08lX %08lX %08lX %08lX [%08lX] %08lX %08lX %08lX", (unsigned long)p[0],
                 (unsigned long)p[1], (unsigned long)p[2], (unsigned long)p[3], (unsigned long)p[4],
                 (unsigned long)p[5], (unsigned long)p[6], (unsigned long)p[7]);
    }
    /* the program's return addresses on the stack (inside the kernel: any address in the program's code) */
    host_log("  return addresses on the stack (sp+offset: address), the program's text %08lX-%08lX:",
             (unsigned long)(uintptr_t)_ftext, (unsigned long)(uintptr_t)_etext);
    for (a = sp, n = 0; n < 40 && a < sp + (64u << 10) && in_stack(a); a += 4) {
        uint32_t w = *(const uint32_t *)(uintptr_t)a;

        if (kernel ? in_text(w) : after_call(w)) {
            host_log("  +%05lX: %08lX", (unsigned long)(a - sp), (unsigned long)w);
            n++;
        }
    }
    host_log("crash: the program ends (psp-addr2line -f -e the build's cfj_NAME.elf EPC ra ... names them)");
    psp_crash_release();
    sceKernelExitGame();
}

/* ---- setting it up ---- */

extern char crash_probe_insn[];

/* an unaligned load, which the PSP faults on and an emulator may not */
static __attribute__((noinline)) uint32_t probe_load(const uint32_t *p)
{
    uint32_t v = 0;

    __asm__ volatile(".set push\n"
                     ".set noreorder\n"
                     ".globl crash_probe_insn\n"
                     "crash_probe_insn:\n"
                     "lw %0, 1(%1)\n"
                     "nop\n"
                     ".set pop\n"
                     : "+r"(v)
                     : "r"(p)
                     : "memory");
    return v;
}

#define NID_REGISTER_DEFAULT 0x565C0B0Eu
#define NID_GET_DEFAULT 0xDF83875Eu
#define NID_RELEASE_DEFAULT 0x291FF031u
#define NID_REGISTER_PRIORITY 0x5A837AD4u
#define NID_RELEASE 0x1AA6CFFAu
#define EXC_IBE 6
#define EXC_DBE 7

/* the kernel's call, by its old NID (the custom firmware's search translates it to this firmware's), or 0 */
static uint32_t find_call(uint32_t nid)
{
    uint32_t f = sctrlHENFindFunction("sceExceptionManager", "ExceptionManagerForKernel", nid);

    return f >= 0x88000000u && f < 0x8C000000u ? f : 0;
}

static int kernel_call(uint32_t f, uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t *ret)
{
    KernelCallArg a;
    int r;

    memset(&a, 0, sizeof a);
    a.arg1 = arg1;
    a.arg2 = arg2;
    a.arg3 = arg3;
    r = kuKernelCall((void *)(uintptr_t)f, &a);
    *ret = a.ret1;
    return r;
}

/* the calls that give the handlers back, and what to give back */
static uint32_t release_call, register_call, ours_held, old_released, release_bus_call;

void psp_crash_install(void)
{
    static uint32_t words[2] = { 0x11223344u, 0x55667788u };
    uint32_t reg, get, rel, old = 0, ret = 0, ours = (uint32_t)(uintptr_t)crash_vector | 0x80000000u, v;
    uint32_t insn = (uint32_t)(uintptr_t)crash_probe_insn;
    int r, i, held = 0;

    atexit(psp_crash_release);
    crash_sp = (uint32_t)(uintptr_t)&crash_stack[sizeof crash_stack / sizeof *crash_stack - 4];
    reg = find_call(NID_REGISTER_DEFAULT);
    get = find_call(NID_GET_DEFAULT);
    rel = find_call(NID_RELEASE_DEFAULT);
    if (reg == 0) {
        host_log("crash handler: none (the kernel's sceKernelRegisterDefaultExceptionHandler not found)");
        return;
    }
    if (get != 0) {
        kernel_call(get, 0, 0, 0, &old);
    }
    r = kernel_call(reg, ours, 0, 0, &ret);
    if ((r < 0 || (int)ret < 0) && rel != 0 && old != 0) {
        uint32_t ret2;
        int r2 = kernel_call(rel, old, 0, 0, &ret2);

        r = kernel_call(reg, ours, 0, 0, &ret);
        old_released = r2 >= 0 && (int)ret2 >= 0 ? old : 0;
    }
    if (r < 0 || (int)ret < 0) {
        host_log("crash handler: not registered (%d %08lX)", r, (unsigned long)ret);
        return;
    }
    release_call = rel;
    register_call = reg;
    ours_held = ours;
    /* the bus errors': ours ahead of the kernel's */
    reg = find_call(NID_REGISTER_PRIORITY);
    for (i = 0; reg != 0 && i < 2; i++) {
        r = kernel_call(reg, i == 0 ? EXC_IBE : EXC_DBE, 0,
                        (uint32_t)(uintptr_t)(i == 0 ? crash_vector_ibe : crash_vector_dbe) | 0x80000000u, &ret);
        held += r >= 0 && (int)ret >= 0;
    }
    release_bus_call = held == 2 ? find_call(NID_RELEASE) : 0;
    crash_probe_pc = insn;
    v = probe_load(words);
    host_log("crash handler: in place%s; %s", held == 2 ? ", bus errors' too" : ", not for bus errors",
             crash_probe_pc != insn ? "it caught its test fault" : "its test fault didn't fault (an emulator's way)");
    (void)v;
    crash_probe_pc = 1;
}

void psp_crash_release(void)
{
    uint32_t ret;

    if (release_bus_call != 0) {
        kernel_call(release_bus_call, EXC_IBE, (uint32_t)(uintptr_t)crash_vector_ibe | 0x80000000u, 0, &ret);
        kernel_call(release_bus_call, EXC_DBE, (uint32_t)(uintptr_t)crash_vector_dbe | 0x80000000u, 0, &ret);
        release_bus_call = 0;
    }
    if (ours_held != 0 && release_call != 0) {
        kernel_call(release_call, ours_held, 0, 0, &ret);
        if (old_released != 0) {
            kernel_call(register_call, old_released, 0, 0, &ret);
        }
        ours_held = 0;
    }
}

/* ---- a build with -fsanitize=alignment: each unaligned access the PSP would fault on, logged (in PPSSPP, which
   allows them), the first time at each place ---- */

typedef struct {
    struct {
        const char *file;
        uint32_t line, column;
    } loc;
    const void *type;
    unsigned char log_alignment, kind;
} UBSAN_MISMATCH;

void __ubsan_handle_type_mismatch_v1(void *data, void *pointer);

void __ubsan_handle_type_mismatch_v1(void *data, void *pointer)
{
    const UBSAN_MISMATCH *d = data;
    uintptr_t ptr = (uintptr_t)pointer;
    static const UBSAN_MISMATCH *seen[256];
    static unsigned nseen;
    unsigned i;

    if (ptr == 0 || (ptr & ((1u << d->log_alignment) - 1)) == 0) {
        return;
    }
    for (i = 0; i < nseen; i++) {
        if (seen[i] == d) {
            return;
        }
    }
    if (nseen < 256) {
        seen[nseen++] = d;
    }
    host_log("unaligned: %s:%lu: %08lX for %u-byte alignment, at vsync %u", d->loc.file, (unsigned long)d->loc.line,
             (unsigned long)ptr, 1u << d->log_alignment, host_vsyncs);
}
