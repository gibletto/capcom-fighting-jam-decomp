/*
 * vu1.h  VU1 inside the host's GS: the registers its programs keep between calls, the interpreter (the PC's oracle)
 * and the programs as C (what the platforms run, decision 4), and the check of one against the other.
 */
#ifndef VU1_H
#define VU1_H

#include <stdint.h>

typedef union {
    float f[4];
    uint32_t u[4];
    int32_t i[4];
} VF;

/* what a program sees of VU1 from one call to the next */
typedef struct {
    VF vf[32], acc;
    uint16_t vi[16];
    float i, q, p;
    uint32_t clip; /* the clip flags, the latest judgements */
    uint32_t pc;   /* where MSCNT carries on, in instructions */
} VU1Regs;

/* a call's world: VU1's data memory (1024 quadwords), TOP and ITOP, and where XGKICK's packets go */
typedef struct VU1Env {
    VF *mem;
    uint32_t top, itop;
    void (*kick)(struct VU1Env *env, uint32_t qaddr);
} VU1Env;

/* the interpreter: runs from addr (0xFFFFFFFF: where the last call stopped); load and save take its registers to
   and from the C programs' */
void vu1_interp_run(VU1Env *env, uint32_t addr);
void vu1_interp_load(const VU1Regs *r);
void vu1_interp_save(VU1Regs *r);

/* a program as C: runs from addr (0xFFFFFFFF: from r->pc) as the microcode does, leaving the registers as it does
   (those in the masks at least); 0 if the C has no such entry */
typedef int (*VU1Func)(VU1Regs *r, VU1Env *env, uint32_t addr);

typedef struct {
    const char *name; /* the game's array, less Vu1Code_ */
    VU1Func run;
    uint32_t vf_kept; /* the VF registers the C keeps as the microcode does */
    uint16_t vi_kept;
    uint16_t in_qw; /* a vertex's quadwords in its strip packets, for re-runs' last four (vu1_run.c); 0: run in full,
                       a clipping program's (whose triangles aren't one a vertex) or one no route calls (unchecked) */
} VU1CProgram;

extern const VU1CProgram vu1_c_programs[];
extern const int vu1_c_count;

/* the VU's arithmetic as the interpreter does it: results past its range to its largest, denormals to zero */
static inline float vu_clamp(float x)
{
    union {
        float f;
        uint32_t u;
    } b;

    b.f = x;
    /* one test for the usual case, an exponent neither 0 nor 255 */
    if ((uint32_t)((b.u & 0x7F800000) - 0x00800000) < 0x7F000000) {
        return x;
    }
    if (b.u & 0x7F800000) {
        b.u = (b.u & 0x80000000) | 0x7F7FFFFF;
    } else {
        b.u &= 0x80000000;
    }
    return b.f;
}

#endif
