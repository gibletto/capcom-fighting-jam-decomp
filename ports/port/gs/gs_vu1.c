/* VU1, interpreted: the PC's oracle for the clays' programs (the platforms run the same programs as C, decision 4).
   It runs the microcode the game uploads (MPG) from VU1's code memory, a pair of instructions a cycle, with the
   VU's timings where programs can see them: Q and P come late from DIV and the EFU, the MAC, status and clip flags
   four cycles after the instruction that sets them, a branch reads a register its previous instructions wrote as it
   was before them (branch_vi). Floats are the host's, results past the VU's range clamped to it. */
#include <math.h>
#include <string.h>

#include "gs.h"
#include "host.h"
#include "vu1.h"

#define FLAG_DELAY 4
#define FMAC_LATENCY 4

static struct {
    VF vf[32], acc;
    uint16_t vi[16];
    float i, q, p, r;
    uint32_t pc;       /* in instructions */
    uint64_t cycle;
    uint64_t vf_ready[32];
    /* Q and P on their way */
    float q_next, p_next;
    uint64_t q_ready, p_ready;
    /* the flags: their values now, and the updates still in the pipeline */
    uint32_t mac, status, clip;
    struct {
        uint64_t at;
        uint32_t mac, status, clip;
        int has_clip, has_mac;
    } pending[16];
    int npending;
    uint32_t top, itop;
} vu;

static VU1Env *env;

static float clampf(float x)
{
    uint32_t b;

    memcpy(&b, &x, 4);
    if ((b & 0x7F800000) == 0x7F800000) { /* inf and NaN: the VU's largest */
        b = (b & 0x80000000) | 0x7F7FFFFF;
    } else if ((b & 0x7F800000) == 0) { /* denormals: zero */
        b &= 0x80000000;
    }
    memcpy(&x, &b, 4);
    return x;
}

static void flags_now(void)
{
    int i, j = 0;

    for (i = 0; i < vu.npending; i++) {
        if (vu.pending[i].at <= vu.cycle) {
            if (vu.pending[i].has_mac) {
                vu.mac = vu.pending[i].mac;
                vu.status = (vu.status & 0xFC0) | vu.pending[i].status | ((vu.pending[i].status & 0x3F) << 6);
            }
            if (vu.pending[i].has_clip) {
                vu.clip = vu.pending[i].clip;
            }
        } else {
            vu.pending[j++] = vu.pending[i];
        }
    }
    vu.npending = j;
}

static uint32_t clip_latest(void)
{
    int i;
    uint32_t c = vu.clip;

    for (i = 0; i < vu.npending; i++) {
        if (vu.pending[i].has_clip) {
            c = vu.pending[i].clip;
        }
    }
    return c;
}

static void flags_push(int has_mac, uint32_t mac, uint32_t status, int has_clip, uint32_t clip)
{
    if (vu.npending == 16) {
        uint64_t keep = vu.cycle;

        vu.cycle = vu.pending[0].at;
        flags_now();
        vu.cycle = keep;
    }
    vu.pending[vu.npending].at = vu.cycle + FLAG_DELAY;
    vu.pending[vu.npending].has_mac = has_mac;
    vu.pending[vu.npending].mac = mac;
    vu.pending[vu.npending].status = status;
    vu.pending[vu.npending].has_clip = has_clip;
    vu.pending[vu.npending].clip = clip;
    vu.npending++;
}

/* waits for a VF register an instruction reads */
static void need_vf(int r)
{
    if (r != 0 && vu.vf_ready[r] > vu.cycle) {
        vu.cycle = vu.vf_ready[r];
    }
}

static float q_now(void)
{
    return vu.cycle >= vu.q_ready ? vu.q_next : vu.q;
}

static void q_settle(void)
{
    if (vu.cycle >= vu.q_ready) {
        vu.q = vu.q_next;
    }
}

static void p_settle(void)
{
    if (vu.cycle >= vu.p_ready) {
        vu.p = vu.p_next;
    }
}

/* ---- the upper instructions ---- */

/* a result for the fields of dest, its MAC flags */
static uint32_t fmac_write(VF *d, const float *res, int dest)
{
    uint32_t mac = 0;
    int f;

    for (f = 0; f < 4; f++) {
        int bit = 3 - f; /* x is the flags' bit 3 */

        if (dest & (8 >> f)) {
            float x = clampf(res[f]);

            d->f[f] = x;
            if (x == 0.0f) {
                mac |= 1u << bit;
            }
            if (signbit(x)) {
                mac |= 1u << (bit + 4);
            }
        }
    }
    return mac;
}

static uint32_t status_of(uint32_t mac)
{
    uint32_t s = 0;

    if (mac & 0x000F) {
        s |= 1;
    }
    if (mac & 0x00F0) {
        s |= 2;
    }
    if (mac & 0x0F00) {
        s |= 4;
    }
    if (mac & 0xF000) {
        s |= 8;
    }
    return s;
}

typedef struct {
    int write;      /* 1: a VF register, 2: ACC */
    int reg, dest;
    float res[4];
    int flags;      /* sets the MAC and status flags */
    int clip;       /* sets the clip flag */
    uint32_t clip_value;
    VF raw;         /* FTOI's and ITOF's and ABS's bits, written as they are */
    int raw_write;
} UpperResult;

static void upper(uint32_t op, UpperResult *u)
{
    int dest = (op >> 21) & 15, ft = (op >> 16) & 31, fs = (op >> 11) & 31, fd = (op >> 6) & 31;
    int bc = op & 3;
    uint32_t code = op & 0x3F;
    const VF *s = &vu.vf[fs], *t = &vu.vf[ft];
    float b[4];
    int f, kind;
    enum { ADD, SUB, MADD, MSUB, MUL, MAX, MINI };
    int to_acc = 0;

    memset(u, 0, sizeof *u);
    if (code >= 0x3C) {
        uint32_t x = ((op >> 6) & 0x1F) * 4 + bc;

        need_vf(fs);
        need_vf(ft);
        switch (x) {
        case 0x10: case 0x11: case 0x12: case 0x13: { /* ITOF0, 4, 12, 15 */
            static const float scale[4] = { 1.0f, 1.0f / 16.0f, 1.0f / 4096.0f, 1.0f / 32768.0f };

            for (f = 0; f < 4; f++) {
                u->raw.f[f] = (float)s->i[f] * scale[x - 0x10];
            }
            u->raw_write = 1;
            u->reg = ft;
            u->dest = dest;
            return;
        }
        case 0x14: case 0x15: case 0x16: case 0x17: { /* FTOI0, 4, 12, 15 */
            static const float scale[4] = { 1.0f, 16.0f, 4096.0f, 32768.0f };

            for (f = 0; f < 4; f++) {
                float v = s->f[f] * scale[x - 0x14]; /* (exact: as ftoi in vu1_c.c) */

                u->raw.i[f] = v >= 2147483648.0f ? 0x7FFFFFFF : v <= -2147483648.0f ? (int32_t)0x80000000 : (int32_t)v;
            }
            u->raw_write = 1;
            u->reg = ft;
            u->dest = dest;
            return;
        }
        case 0x1D: /* ABS */
            for (f = 0; f < 4; f++) {
                u->raw.f[f] = fabsf(s->f[f]);
            }
            u->raw_write = 1;
            u->reg = ft;
            u->dest = dest;
            return;
        case 0x1F: { /* CLIP */
            float w = fabsf(t->f[3]);
            uint32_t j = 0;

            j |= s->f[0] > w ? 1 : 0;
            j |= s->f[0] < -w ? 2 : 0;
            j |= s->f[1] > w ? 4 : 0;
            j |= s->f[1] < -w ? 8 : 0;
            j |= s->f[2] > w ? 16 : 0;
            j |= s->f[2] < -w ? 32 : 0;
            u->clip = 1;
            u->clip_value = ((clip_latest() << 6) | j) & 0xFFFFFF;
            return;
        }
        case 0x2F: /* NOP */
            return;
        case 0x2E: /* OPMULA */
            u->res[0] = s->f[1] * t->f[2];
            u->res[1] = s->f[2] * t->f[0];
            u->res[2] = s->f[0] * t->f[1];
            u->write = 2;
            u->dest = dest;
            u->flags = 1;
            return;
        }
        to_acc = 1;
        /* the A forms: the same table, into ACC */
        if (x < 0x10) {
            kind = x < 4 ? ADD : x < 8 ? SUB : x < 12 ? MADD : MSUB;
            for (f = 0; f < 4; f++) {
                b[f] = t->f[bc];
            }
        } else if (x >= 0x18 && x < 0x1C) {
            kind = MUL;
            for (f = 0; f < 4; f++) {
                b[f] = t->f[bc];
            }
        } else {
            float qi = 0.0f;

            switch (x) {
            case 0x1C: case 0x20: case 0x21: case 0x24: case 0x25:
                qi = q_now();
                break;
            case 0x1E: case 0x22: case 0x23: case 0x26: case 0x27:
                qi = vu.i;
                break;
            }
            switch (x) {
            case 0x1C: case 0x1E:
                kind = MUL;
                break;
            case 0x20: case 0x22:
                kind = ADD;
                break;
            case 0x21: case 0x23:
                kind = MADD;
                break;
            case 0x24: case 0x26:
                kind = SUB;
                break;
            case 0x25: case 0x27:
                kind = MSUB;
                break;
            case 0x28: kind = ADD; break;
            case 0x29: kind = MADD; break;
            case 0x2A: kind = MUL; break;
            case 0x2C: kind = SUB; break;
            case 0x2D: kind = MSUB; break;
            default:
                host_log("vu1: upper 0x%08X unknown at %u", op, vu.pc);
                return;
            }
            for (f = 0; f < 4; f++) {
                b[f] = x >= 0x28 ? t->f[f] : qi;
            }
        }
    } else {
        need_vf(fs);
        need_vf(ft);
        if (code < 0x1C) {
            static const int kinds[7] = { ADD, SUB, MADD, MSUB, MAX, MINI, MUL };

            kind = kinds[code >> 2];
            for (f = 0; f < 4; f++) {
                b[f] = t->f[bc];
            }
        } else {
            float qi = 0.0f;

            switch (code) {
            case 0x1C: case 0x20: case 0x21: case 0x24: case 0x25:
                qi = q_now();
                break;
            case 0x1D: case 0x1E: case 0x1F: case 0x22: case 0x23: case 0x26: case 0x27:
                qi = vu.i;
                break;
            }
            switch (code) {
            case 0x1C: case 0x1E: kind = MUL; break;
            case 0x1D: kind = MAX; break;
            case 0x1F: kind = MINI; break;
            case 0x20: case 0x22: kind = ADD; break;
            case 0x21: case 0x23: kind = MADD; break;
            case 0x24: case 0x26: kind = SUB; break;
            case 0x25: case 0x27: kind = MSUB; break;
            case 0x28: kind = ADD; break;
            case 0x29: kind = MADD; break;
            case 0x2A: kind = MUL; break;
            case 0x2B: kind = MAX; break;
            case 0x2C: kind = SUB; break;
            case 0x2D: kind = MSUB; break;
            case 0x2F: kind = MINI; break;
            case 0x2E: /* OPMSUB */
                u->res[0] = vu.acc.f[0] - s->f[1] * t->f[2];
                u->res[1] = vu.acc.f[1] - s->f[2] * t->f[0];
                u->res[2] = vu.acc.f[2] - s->f[0] * t->f[1];
                u->write = 1;
                u->reg = fd;
                u->dest = dest;
                u->flags = 1;
                return;
            default:
                host_log("vu1: upper 0x%08X unknown at %u", op, vu.pc);
                return;
            }
            for (f = 0; f < 4; f++) {
                b[f] = code >= 0x28 ? t->f[f] : qi;
            }
        }
    }
    for (f = 0; f < 4; f++) {
        float a = s->f[f];

        switch (kind) {
        case ADD: u->res[f] = a + b[f]; break;
        case SUB: u->res[f] = a - b[f]; break;
        case MADD: u->res[f] = vu.acc.f[f] + a * b[f]; break;
        case MSUB: u->res[f] = vu.acc.f[f] - a * b[f]; break;
        case MUL: u->res[f] = a * b[f]; break;
        case MAX: u->res[f] = a > b[f] ? a : b[f]; break;
        default: u->res[f] = a < b[f] ? a : b[f]; break;
        }
    }
    u->write = to_acc ? 2 : 1;
    u->reg = fd;
    u->dest = dest;
    u->flags = kind != MAX && kind != MINI;
}

static void upper_commit(const UpperResult *u)
{
    int f;

    if (u->raw_write) {
        if (u->reg != 0) {
            for (f = 0; f < 4; f++) {
                if (u->dest & (8 >> f)) {
                    vu.vf[u->reg].u[f] = u->raw.u[f];
                }
            }
            vu.vf_ready[u->reg] = vu.cycle + FMAC_LATENCY;
        }
        return;
    }
    if (u->clip) {
        flags_push(0, 0, 0, 1, u->clip_value);
        return;
    }
    if (u->write) {
        VF scratch;
        VF *d = u->write == 2 ? &vu.acc : u->reg != 0 ? &vu.vf[u->reg] : &scratch;
        uint32_t mac = fmac_write(d, u->res, u->dest);

        if (u->write == 1 && u->reg != 0) {
            vu.vf_ready[u->reg] = vu.cycle + FMAC_LATENCY;
        }
        if (u->flags) {
            flags_push(1, mac, status_of(mac), 0, 0);
        }
    }
}

/* ---- the lower instructions ---- */

static int32_t sext(uint32_t v, int bits)
{
    uint32_t m = 1u << (bits - 1);

    return (int32_t)((v ^ m) - m);
}

static VF *mem(uint32_t qaddr)
{
    return &env->mem[qaddr & 0x3FF];
}

static float field(const VF *v, int f)
{
    return v->f[f & 3];
}

/* the EFU's result and its latency */
static void efu(float value, int latency)
{
    if (vu.cycle < vu.p_ready) {
        vu.cycle = vu.p_ready;
        p_settle();
    }
    vu.p_next = clampf(value);
    vu.p_ready = vu.cycle + (uint64_t)latency;
}

static void div_unit(float value, int latency)
{
    if (vu.cycle < vu.q_ready) {
        vu.cycle = vu.q_ready;
        q_settle();
    }
    vu.q_next = clampf(value);
    vu.q_ready = vu.cycle + (uint64_t)latency;
}

typedef struct {
    int vf_reg, vf_dest; /* a VF write */
    VF vf;
    int vi_reg;          /* a VI write */
    uint16_t vi;
    int branch;          /* 1: taken, to target */
    uint32_t target;
    int kick;
    uint32_t kick_adrs;
    int reads_flags; /* FCAND, FSAND, FMAND and the others: their VI is there for a branch at once */
} LowerResult;

/* the value a branch reads. When the instruction before it wrote the register, the branch reads it as it was
   before the earliest write of the four instructions before (PCSX2's rule, from tests on the console), a write
   by a flag instruction stopping the search; a flag instruction's own result is read as it is. A branch in a
   branch's delay slot reads the register as it is. */
#define VI_HISTORY 4
static struct {
    int reg; /* -1: no VI written */
    uint16_t old;
    int reads_flags;
} vi_history[VI_HISTORY];
static int vi_history_n, in_delay_slot;

static uint16_t branch_vi(int r)
{
    int i, j = -1;

    if (in_delay_slot || r == 0 || vi_history_n == 0 || vi_history[0].reg != r) {
        return vu.vi[r];
    }
    for (i = 0; i < vi_history_n; i++) {
        if (vi_history[i].reg == r) {
            if (vi_history[i].reads_flags) {
                break;
            }
            j = i;
        }
    }
    return j < 0 ? vu.vi[r] : vi_history[j].old;
}

static void lower(uint32_t op, LowerResult *l)
{
    uint32_t opc = op >> 25;
    int dest = (op >> 21) & 15, it = (op >> 16) & 31, is = (op >> 11) & 31, id = (op >> 6) & 31;
    int32_t imm11 = sext(op & 0x7FF, 11);
    int f;

    memset(l, 0, sizeof l[0]);
    l->vf_reg = -1;
    l->vi_reg = -1;
    it &= 31;
    switch (opc) {
    case 0x00: /* LQ */
        l->vf_reg = it;
        l->vf_dest = dest;
        l->vf = *mem((uint32_t)(vu.vi[is & 15] + imm11));
        return;
    case 0x01: { /* SQ */
        VF *m = mem((uint32_t)(vu.vi[it & 15] + imm11));

        need_vf(is);
        for (f = 0; f < 4; f++) {
            if (dest & (8 >> f)) {
                m->u[f] = vu.vf[is].u[f];
            }
        }
        return;
    }
    case 0x04: { /* ILW */
        const VF *m = mem((uint32_t)(vu.vi[is & 15] + imm11));

        for (f = 0; f < 4; f++) {
            if (dest & (8 >> f)) {
                l->vi_reg = it & 15;
                l->vi = (uint16_t)m->u[f];
                break;
            }
        }
        return;
    }
    case 0x05: { /* ISW */
        VF *m = mem((uint32_t)(vu.vi[is & 15] + imm11));

        for (f = 0; f < 4; f++) {
            if (dest & (8 >> f)) {
                m->u[f] = vu.vi[it & 15];
            }
        }
        return;
    }
    case 0x08: /* IADDIU */
    case 0x09: { /* ISUBIU */
        uint32_t imm15 = (op & 0x7FF) | ((op >> 10) & 0x7800);

        l->vi_reg = it & 15;
        l->vi = (uint16_t)(opc == 0x08 ? vu.vi[is & 15] + imm15 : vu.vi[is & 15] - imm15);
        return;
    }
    case 0x10: /* FCEQ */
        flags_now();
        l->reads_flags = 1;
        l->vi_reg = 1;
        l->vi = (vu.clip & 0xFFFFFF) == (op & 0xFFFFFF);
        return;
    case 0x11: /* FCSET */
        flags_push(0, 0, 0, 1, op & 0xFFFFFF);
        return;
    case 0x12: /* FCAND */
        flags_now();
        l->reads_flags = 1;
        l->vi_reg = 1;
        l->vi = (vu.clip & op & 0xFFFFFF) != 0;
        return;
    case 0x13: /* FCOR */
        flags_now();
        l->reads_flags = 1;
        l->vi_reg = 1;
        l->vi = ((vu.clip | op) & 0xFFFFFF) == 0xFFFFFF;
        return;
    case 0x14: /* FSEQ */
    case 0x15: /* FSSET */
    case 0x16: /* FSAND */
    case 0x17: { /* FSOR */
        uint32_t imm12 = (op & 0x7FF) | ((op >> 10) & 0x800);

        flags_now();
        l->reads_flags = 1;
        if (opc == 0x15) {
            vu.status = (vu.status & 0x3F) | (imm12 & 0xFC0);
            return;
        }
        l->vi_reg = it & 15;
        l->vi = (uint16_t)(opc == 0x14 ? vu.status == imm12 : opc == 0x16 ? vu.status & imm12 : vu.status | imm12);
        return;
    }
    case 0x18: /* FMEQ */
    case 0x1A: /* FMAND */
    case 0x1B: /* FMOR */
        flags_now();
        l->reads_flags = 1;
        l->vi_reg = it & 15;
        l->vi = (uint16_t)(opc == 0x18 ? vu.mac == vu.vi[is & 15] : opc == 0x1A ? vu.mac & vu.vi[is & 15]
                                                                                : vu.mac | vu.vi[is & 15]);
        return;
    case 0x1C: /* FCGET */
        flags_now();
        l->reads_flags = 1;
        l->vi_reg = it & 15;
        l->vi = (uint16_t)(vu.clip & 0xFFF);
        return;
    case 0x20: /* B */
    case 0x21: /* BAL */
        l->branch = 1;
        l->target = (uint32_t)((int32_t)vu.pc + 1 + imm11);
        if (opc == 0x21) {
            l->vi_reg = it & 15;
            l->vi = (uint16_t)(vu.pc + 2);
        }
        return;
    case 0x24: /* JR */
    case 0x25: /* JALR */
        l->branch = 1;
        l->target = branch_vi(is & 15);
        if (opc == 0x25) {
            l->vi_reg = it & 15;
            l->vi = (uint16_t)(vu.pc + 2);
        }
        return;
    case 0x28: case 0x29: case 0x2C: case 0x2D: case 0x2E: case 0x2F: {
        int16_t a = (int16_t)branch_vi(is & 15), b = (int16_t)branch_vi(it & 15);
        int take;

        switch (opc) {
        case 0x28: take = a == b; break;
        case 0x29: take = a != b; break;
        case 0x2C: take = a < 0; break;
        case 0x2D: take = a > 0; break;
        case 0x2E: take = a <= 0; break;
        default: take = a >= 0; break;
        }
        if (take) {
            l->branch = 1;
            l->target = (uint32_t)((int32_t)vu.pc + 1 + imm11);
        }
        return;
    }
    case 0x40:
        break;
    default:
        host_log("vu1: lower 0x%08X unknown at %u", op, vu.pc);
        return;
    }
    /* LowerOP */
    switch (op & 0x3F) {
    case 0x30: /* IADD */
        l->vi_reg = id & 15;
        l->vi = (uint16_t)(vu.vi[is & 15] + vu.vi[it & 15]);
        return;
    case 0x31: /* ISUB */
        l->vi_reg = id & 15;
        l->vi = (uint16_t)(vu.vi[is & 15] - vu.vi[it & 15]);
        return;
    case 0x32: /* IADDI */
        l->vi_reg = it & 15;
        l->vi = (uint16_t)(vu.vi[is & 15] + sext((op >> 6) & 31, 5));
        return;
    case 0x34: /* IAND */
        l->vi_reg = id & 15;
        l->vi = vu.vi[is & 15] & vu.vi[it & 15];
        return;
    case 0x35: /* IOR */
        l->vi_reg = id & 15;
        l->vi = vu.vi[is & 15] | vu.vi[it & 15];
        return;
    }
    if ((op & 0x3C) != 0x3C) {
        host_log("vu1: lower 0x%08X unknown at %u", op, vu.pc);
        return;
    }
    {
        uint32_t x = ((op >> 6) & 0x1F) * 4 + (op & 3);
        int fsf = (op >> 21) & 3, ftf = (op >> 23) & 3;

        switch (x) {
        case 0x30: /* MOVE */
            need_vf(is);
            l->vf_reg = it;
            l->vf_dest = dest;
            l->vf = vu.vf[is];
            return;
        case 0x31: /* MR32 */
            need_vf(is);
            l->vf_reg = it;
            l->vf_dest = dest;
            l->vf.u[0] = vu.vf[is].u[1];
            l->vf.u[1] = vu.vf[is].u[2];
            l->vf.u[2] = vu.vf[is].u[3];
            l->vf.u[3] = vu.vf[is].u[0];
            return;
        case 0x34: /* LQI */
        case 0x36: /* LQD */
            if (x == 0x36) {
                vu.vi[is & 15] = (uint16_t)(vu.vi[is & 15] - ((is & 15) != 0));
            }
            l->vf_reg = it;
            l->vf_dest = dest;
            l->vf = *mem(vu.vi[is & 15]);
            if (x == 0x34 && (is & 15) != 0) {
                l->vi_reg = is & 15;
                l->vi = (uint16_t)(vu.vi[is & 15] + 1);
            }
            return;
        case 0x35: /* SQI */
        case 0x37: { /* SQD */
            VF *m;

            need_vf(is);
            if (x == 0x37) {
                vu.vi[it & 15] = (uint16_t)(vu.vi[it & 15] - ((it & 15) != 0));
            }
            m = mem(vu.vi[it & 15]);
            for (f = 0; f < 4; f++) {
                if (dest & (8 >> f)) {
                    m->u[f] = vu.vf[is].u[f];
                }
            }
            if (x == 0x35 && (it & 15) != 0) {
                l->vi_reg = it & 15;
                l->vi = (uint16_t)(vu.vi[it & 15] + 1);
            }
            return;
        }
        case 0x38: /* DIV */
            need_vf(is);
            need_vf(it);
            {
                float d = field(&vu.vf[it], ftf);

                div_unit(d != 0.0f ? field(&vu.vf[is], fsf) / d
                                   : (signbit(field(&vu.vf[is], fsf)) != signbit(d) ? -3.4028235e38f : 3.4028235e38f),
                         7);
            }
            return;
        case 0x39: /* SQRT */
            need_vf(it);
            div_unit(sqrtf(fabsf(field(&vu.vf[it], ftf))), 7);
            return;
        case 0x3A: /* RSQRT */
            need_vf(is);
            need_vf(it);
            {
                float d = sqrtf(fabsf(field(&vu.vf[it], ftf)));

                div_unit(d != 0.0f ? field(&vu.vf[is], fsf) / d : 3.4028235e38f, 13);
            }
            return;
        case 0x3B: /* WAITQ */
            if (vu.cycle < vu.q_ready) {
                vu.cycle = vu.q_ready;
            }
            return;
        case 0x3C: /* MTIR */
            need_vf(is);
            l->vi_reg = it & 15;
            l->vi = (uint16_t)vu.vf[is].u[fsf];
            return;
        case 0x3D: /* MFIR */
            l->vf_reg = it;
            l->vf_dest = dest;
            for (f = 0; f < 4; f++) {
                l->vf.i[f] = (int16_t)vu.vi[is & 15];
            }
            return;
        case 0x3E: /* ILWR */
            for (f = 0; f < 4; f++) {
                if (dest & (8 >> f)) {
                    l->vi_reg = it & 15;
                    l->vi = (uint16_t)mem(vu.vi[is & 15])->u[f];
                    break;
                }
            }
            return;
        case 0x3F: /* ISWR */
            for (f = 0; f < 4; f++) {
                if (dest & (8 >> f)) {
                    mem(vu.vi[is & 15])->u[f] = vu.vi[it & 15];
                }
            }
            return;
        case 0x40: /* RNEXT */
        case 0x41: /* RGET */
            if (x == 0x40) {
                uint32_t r;

                memcpy(&r, &vu.r, 4);
                r = ((r << 1) | (((r >> 4) ^ (r >> 22)) & 1)) & 0x7FFFFF;
                r |= 0x3F800000;
                memcpy(&vu.r, &r, 4);
            }
            l->vf_reg = it;
            l->vf_dest = dest;
            for (f = 0; f < 4; f++) {
                l->vf.f[f] = vu.r;
            }
            return;
        case 0x42: /* RINIT */
        case 0x43: { /* RXOR */
            uint32_t r, s;

            need_vf(is);
            memcpy(&r, &vu.r, 4);
            s = vu.vf[is].u[fsf];
            r = (x == 0x42 ? s : r ^ s) & 0x7FFFFF;
            r |= 0x3F800000;
            memcpy(&vu.r, &r, 4);
            return;
        }
        case 0x64: /* MFP */
            p_settle();
            l->vf_reg = it;
            l->vf_dest = dest;
            for (f = 0; f < 4; f++) {
                l->vf.f[f] = vu.cycle >= vu.p_ready ? vu.p_next : vu.p;
            }
            return;
        case 0x68: /* XTOP */
            l->vi_reg = it & 15;
            l->vi = (uint16_t)vu.top;
            return;
        case 0x69: /* XITOP */
            l->vi_reg = it & 15;
            l->vi = (uint16_t)vu.itop;
            return;
        case 0x6C: /* XGKICK */
            l->kick = 1;
            l->kick_adrs = vu.vi[is & 15];
            return;
        case 0x70: case 0x71: case 0x72: case 0x73: case 0x74: case 0x75: case 0x76: case 0x77:
        case 0x78: case 0x79: case 0x7A: case 0x7B: case 0x7C: case 0x7D: case 0x7E: case 0x7F: {
            const VF *v = &vu.vf[is];
            float x2;

            need_vf(is);
            switch (x) {
            case 0x70: /* ESADD */
                efu(v->f[0] * v->f[0] + v->f[1] * v->f[1] + v->f[2] * v->f[2], 11);
                return;
            case 0x71: /* ERSADD */
                x2 = v->f[0] * v->f[0] + v->f[1] * v->f[1] + v->f[2] * v->f[2];
                efu(x2 != 0.0f ? 1.0f / x2 : 3.4028235e38f, 18);
                return;
            case 0x72: /* ELENG */
                efu(sqrtf(v->f[0] * v->f[0] + v->f[1] * v->f[1] + v->f[2] * v->f[2]), 18);
                return;
            case 0x73: /* ERLENG */
                x2 = sqrtf(v->f[0] * v->f[0] + v->f[1] * v->f[1] + v->f[2] * v->f[2]);
                efu(x2 != 0.0f ? 1.0f / x2 : 3.4028235e38f, 24);
                return;
            case 0x74: /* EATANxy */
                efu(atan2f(v->f[1], v->f[0]), 54);
                return;
            case 0x75: /* EATANxz */
                efu(atan2f(v->f[2], v->f[0]), 54);
                return;
            case 0x76: /* ESUM */
                efu(v->f[0] + v->f[1] + v->f[2] + v->f[3], 12);
                return;
            case 0x78: /* ESQRT */
                efu(sqrtf(fabsf(field(v, fsf))), 12);
                return;
            case 0x79: /* ERSQRT */
                x2 = sqrtf(fabsf(field(v, fsf)));
                efu(x2 != 0.0f ? 1.0f / x2 : 3.4028235e38f, 18);
                return;
            case 0x7A: /* ERCPR */
                x2 = field(v, fsf);
                efu(x2 != 0.0f ? 1.0f / x2 : 3.4028235e38f, 12);
                return;
            case 0x7B: /* WAITP */
                if (vu.cycle < vu.p_ready) {
                    vu.cycle = vu.p_ready;
                }
                return;
            case 0x7C: /* ESIN */
                efu(sinf(field(v, fsf)), 29);
                return;
            case 0x7D: /* EATAN */
                efu(atanf(field(v, fsf)), 54);
                return;
            case 0x7E: /* EEXP */
                efu(expf(-field(v, fsf)), 44);
                return;
            }
            break;
        }
        }
        if (x == 0x30 || x == 0x2F) {
            return;
        }
        host_log("vu1: lower 0x%08X unknown at %u", op, vu.pc);
    }
}

static void lower_commit(const LowerResult *l, const UpperResult *u)
{
    int f;

    memmove(&vi_history[1], &vi_history[0], sizeof vi_history[0] * (VI_HISTORY - 1));
    vi_history[0].reg = -1;
    if (vi_history_n < VI_HISTORY) {
        vi_history_n++;
    }
    if (l->vf_reg > 0) {
        /* the upper instruction's write to the same register wins */
        int keep = (u->write == 1 || u->raw_write) && u->reg == l->vf_reg ? u->dest : 0;

        for (f = 0; f < 4; f++) {
            if ((l->vf_dest & (8 >> f)) && !(keep & (8 >> f))) {
                vu.vf[l->vf_reg].u[f] = l->vf.u[f];
            }
        }
        vu.vf_ready[l->vf_reg] = vu.cycle + FMAC_LATENCY;
    }
    if (l->vi_reg > 0) {
        vi_history[0].reg = l->vi_reg;
        vi_history[0].old = vu.vi[l->vi_reg];
        vi_history[0].reads_flags = l->reads_flags;
        vu.vi[l->vi_reg] = l->vi;
    }
}



/* the registers from the C programs': the pipelines empty */
void vu1_interp_load(const VU1Regs *r)
{
    int k;

    memcpy(vu.vf, r->vf, sizeof vu.vf);
    vu.acc = r->acc;
    memcpy(vu.vi, r->vi, sizeof vu.vi);
    vu.i = r->i;
    vu.q = vu.q_next = r->q;
    vu.p = vu.p_next = r->p;
    vu.q_ready = vu.p_ready = vu.cycle;
    vu.clip = r->clip;
    vu.npending = 0;
    vu.pc = r->pc;
    for (k = 0; k < 32; k++) {
        vu.vf_ready[k] = vu.cycle;
    }
    vi_history_n = 0;
}

/* the registers for the C programs: Q, P and the flags as they come out of the pipelines */
void vu1_interp_save(VU1Regs *r)
{
    memcpy(r->vf, vu.vf, sizeof vu.vf);
    r->acc = vu.acc;
    memcpy(r->vi, vu.vi, sizeof vu.vi);
    r->i = vu.i;
    r->q = vu.q_next;
    r->p = vu.p_next;
    r->clip = clip_latest();
    r->pc = vu.pc;
}

void vu1_interp_run(VU1Env *e, uint32_t addr)
{
    int ending = 0;
    uint32_t branch_to = 0;
    int branch_pending = 0;
    long guard;

    env = e;
    vi_history_n = 0;
    vu.top = e->top;
    vu.itop = e->itop;
    if (addr != 0xFFFFFFFF) {
        vu.pc = addr & 0x7FF;
    }
    vu.vf[0].f[0] = vu.vf[0].f[1] = vu.vf[0].f[2] = 0.0f;
    vu.vf[0].f[3] = 1.0f;
    vu.vi[0] = 0;
    for (guard = 0; guard < 4000000; guard++) {
        uint32_t lo, hi;
        UpperResult u;
        LowerResult l;
        int was_ending = ending;

        in_delay_slot = branch_pending;
        memcpy(&lo, &gs_vu1_code[(vu.pc & 0x7FF) * 8], 4);
        memcpy(&hi, &gs_vu1_code[(vu.pc & 0x7FF) * 8 + 4], 4);
        flags_now();
        q_settle();
        p_settle();
        if (hi & 0x80000000) { /* I: the lower word is I's value */
            memcpy(&vu.i, &lo, 4);
            upper(hi, &u);
            memset(&l, 0, sizeof l);
            l.vf_reg = -1;
            l.vi_reg = -1;
        } else {
            upper(hi, &u);
            lower(lo, &l);
        }
        lower_commit(&l, &u);
        upper_commit(&u);
        vu.vf[0].f[0] = vu.vf[0].f[1] = vu.vf[0].f[2] = 0.0f;
        vu.vf[0].f[3] = 1.0f;
        vu.vi[0] = 0;
        if (l.kick) {
            gs_prof.kicks++;
            env->kick(env, l.kick_adrs);
        }
        if (hi & 0x40000000) { /* E: one more pair, then the program ends */
            ending = 1;
        }
        vu.cycle++;
        if (branch_pending) {
            vu.pc = branch_to & 0x7FF;
            branch_pending = 0;
        } else {
            vu.pc++;
        }
        if (l.branch) {
            branch_to = l.target;
            branch_pending = 1;
        }
        if (was_ending) {
            /* MSCNT carries on from here */
            if (branch_pending) {
                vu.pc = branch_to & 0x7FF;
            }
            return;
        }
    }
    host_log("vu1: the program at %u runs on and on", addr);
}

