/* The host's DMA chains, VIF1 and GIF: the packets the foundation library sends, taken apart into the GS's registers,
   its transfers and VU1's data. */
#include <stdatomic.h>
#include <stdlib.h>
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif
#include <string.h>

#include "clay_xform.h"
#include "gs.h"
#include "gs_pipe.h"
#include "host.h"
#include "prof.h"
#include "state.h"

GSState gs;
const GSNative *gs_native;
uint32_t gs_setup_gen;
uint32_t gs_dma_last_tag;
uint8_t gs_vu1_data[0x4000] __attribute__((aligned(16)));
uint8_t gs_vu1_code[0x4000] __attribute__((aligned(16)));

GS_THREAD_OWN GSProfile gs_prof;
uint64_t (*gs_clock)(void);
static GS_THREAD_OWN int prof_part;
static GS_THREAD_OWN uint64_t prof_last;

/* the frame profiler's part (prof.h) for each of the GS's: the GS's own work is the build, and VU1's programs and
   the GPU's calls are parts inside it (or on their own, outside any) */
static const signed char frame_part[GS_PROF_N] = { -1, PROF_BUILD, PROF_BUILD, PROF_VU1, PROF_BUILD, PROF_BUILD,
                                                   PROF_SUBMIT };
static GS_THREAD_OWN signed char frame_in[2]; /* the parts the GS put in, on this thread */
static GS_THREAD_OWN int frame_in_n;

static void frame_part_to(int part)
{
    if (part < 0 || part == PROF_BUILD) {
        while (frame_in_n > 0 && frame_in[frame_in_n - 1] != part) {
            prof_part_out(frame_in[--frame_in_n]);
        }
        /* (the GS side's thread is in the build whenever it runs a job: gs_pipe.c) */
        if (part == PROF_BUILD && frame_in_n == 0 && !gs_pipe_here()) {
            prof_part_in(PROF_BUILD);
            frame_in[frame_in_n++] = PROF_BUILD;
        }
    } else {
        if (frame_in_n > 0 && frame_in[frame_in_n - 1] != PROF_BUILD) {
            prof_part_out(frame_in[--frame_in_n]);
        }
        prof_part_in(part);
        frame_in[frame_in_n++] = (signed char)part;
    }
}

int gs_prof_enter(int part)
{
    int prev = prof_part;

    /* (without --gs-prof, only the frame profiler's parts are told apart) */
    if (part == prev || (gs_clock == NULL && (!prof_on || frame_part[part] == frame_part[prev]))) {
        return prev;
    }
    if (gs_clock != NULL) {
        uint64_t now = gs_clock();

        gs_prof.clock_reads++;
        gs_prof.ns[prev] += now - prof_last;
        prof_last = now;
    }
    if (prof_on && frame_part[prev] != frame_part[part]) {
        frame_part_to(frame_part[part]);
    }
    prof_part = part;
    return prev;
}

void gs_prof_leave(int prev)
{
    gs_prof_enter(prev);
}

void gs_prof_take(GSProfile *into)
{
    int i;

    gs_prof_enter(GS_PROF_NONE);
    for (i = 0; i < GS_PROF_N; i++) {
        into->ns[i] += gs_prof.ns[i];
    }
#define ADD(f) into->f += gs_prof.f
    ADD(chains);
    ADD(tags);
    ADD(qwords);
    ADD(prims);
    ADD(vertices);
    ADD(mscal);
    ADD(kicks);
    ADD(trx_bytes);
    ADD(unpack_words);
    ADD(clock_reads);
    ADD(pixels);
    ADD(texels);
    ADD(blends);
    ADD(batches);
#undef ADD
    memset(&gs_prof, 0, sizeof gs_prof);
}

static float as_float(uint32_t bits)
{
    float f;

    memcpy(&f, &bits, sizeof f);
    return f;
}

/* ---- transfers ---- */

/* host to local: the bytes of a transfer under way, a pixel at a time, and the pages it writes */
static uint32_t trx_acc;
static int trx_acc_bits;
static GSPages trx_pages;

/* the pages of a transfer's rectangle in buffer bp, bw, psm from (x, y) */
static void trx_rect_pages(GSPages *p, uint32_t bp, uint32_t bw, uint32_t psm, int x, int y)
{
    memset(p, 0, sizeof *p);
    gs_pages(p, bp, bw, psm, x, y, x + (int)GS_BITS(gs.trxreg, 0, 12) - 1, y + (int)GS_BITS(gs.trxreg, 32, 12) - 1);
}

static void trx_pixel(uint32_t value)
{
    uint64_t b = gs.bitbltbuf;
    uint32_t dbp = GS_BITS(b, 32, 14), dbw = GS_BITS(b, 48, 6), dpsm = GS_BITS(b, 56, 6);
    uint32_t rrw = GS_BITS(gs.trxreg, 0, 12), rrh = GS_BITS(gs.trxreg, 32, 12);
    int x = (int)GS_BITS(gs.trxpos, 32, 11) + gs.trx_x;
    int y = (int)GS_BITS(gs.trxpos, 48, 11) + gs.trx_y;

    gs_write_pixel(dbp, dbw, dpsm, x & 2047, y & 2047, value);
    if (++gs.trx_x >= (int)rrw) {
        gs.trx_x = 0;
        if (++gs.trx_y >= (int)rrh) {
            gs.trx_active = 0;
        }
    }
}

/* Whole transfers of whole pages, given at once (the game streams the same few textures through its memory each
   frame, mostly from the same places): their pages as they were written, kept with the data they were written from,
   copied in again when the data is the same rather than swizzled. Each kept transfer's data has an id, the texture
   cache's name for it (gs_draw_transferred) */
static size_t trx_room = 16 << 20; /* (gs_trx_room) */
#define TRX_CACHE_MAX 256
typedef struct {
    const uint8_t *from; /* where its data last came from */
    uint32_t hash, bw, psm, w, h;
    uint32_t used;
    uint64_t id;
    uint64_t image;        /* with gs_pipe: the sent image its data last came from (gs_pipe_image), or 0 */
    uint32_t bp, stamp;    /* where its pages were last copied in, and the pages' stamp then (gs_draw_stamp) */
    uint8_t *data, *pages; /* the data, and the pages it made */
    size_t data_bytes, bytes;
} TrxKept;
static TrxKept trx_kept[TRX_CACHE_MAX];
static size_t trx_kept_bytes;
static uint32_t trx_kept_now;
static unsigned trx_unwritten; /* whole transfers whose pages already held them */
static uint64_t trx_kept_ids;
static unsigned trx_whole, trx_copied, trx_unkept;
/* with gs_pipe: the sender's address of the GIF's data less its copy's, and the sent image it is (or 0) */
static uintptr_t gif_from;
static uint64_t gif_image;

/* the pages of a transfer from the corner of buffer bp (bw, psm), w by h: their bytes in gs_mem when they're whole
   and follow each other, else 0 */
static size_t whole_pages(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int w, int h)
{
    int pw, ph;

    switch (psm) {
    case GS_PSMCT16:
    case GS_PSMCT16S:
        pw = 64;
        ph = 64;
        break;
    case GS_PSMT8:
        pw = 128;
        ph = 64;
        break;
    case GS_PSMT4:
        pw = 128;
        ph = 128;
        break;
    case GS_PSMCT32:
        pw = 64;
        ph = 32;
        break;
    default:
        return 0;
    }
    if (x != 0 || y != 0 || bp % 32 != 0 || w != (int)bw * 64 || w % pw != 0 || h % ph != 0) {
        return 0;
    }
    if (bp * 256 + (size_t)(w / pw) * (size_t)(h / ph) * 8192 > GS_MEM_SIZE) {
        return 0;
    }
    return (size_t)(w / pw) * (size_t)(h / ph) * 8192;
}

static uint32_t data_hash(const uint8_t *p, size_t n)
{
    uint32_t h = 2166136261u, w;

    for (; n >= 4; p += 4, n -= 4) {
        memcpy(&w, p, 4);
        h = (h ^ w) * 16777619u;
    }
    for (; n > 0; p++, n--) {
        h = (h ^ *p) * 16777619u;
    }
    return h;
}

/* (memcmp's whole length: some C libraries' go a byte at a time; a kept transfer's 64 KB compared took 330 us on the
   MiSTer's ARM in 64-bit words, 118 us in NEON's) */
static int same(const uint8_t *a, const uint8_t *b, size_t n)
{
#if defined(__ARM_NEON)
    for (; n >= 64; a += 64, b += 64, n -= 64) {
        uint8x16_t d = veorq_u8(vld1q_u8(a), vld1q_u8(b));
        uint64x2_t q;

        d = vorrq_u8(d, veorq_u8(vld1q_u8(a + 16), vld1q_u8(b + 16)));
        d = vorrq_u8(d, veorq_u8(vld1q_u8(a + 32), vld1q_u8(b + 32)));
        d = vorrq_u8(d, veorq_u8(vld1q_u8(a + 48), vld1q_u8(b + 48)));
        q = vreinterpretq_u64_u8(d);
        if ((vgetq_lane_u64(q, 0) | vgetq_lane_u64(q, 1)) != 0) {
            return 0;
        }
    }
#else
    uintptr_t x, y, d = 0;

    for (; n >= 32; a += 32, b += 32, n -= 32) {
        int i;

        for (i = 0; i < 32; i += (int)sizeof x) {
            memcpy(&x, a + i, sizeof x);
            memcpy(&y, b + i, sizeof y);
            d |= x ^ y;
        }
        if (d != 0) {
            return 0;
        }
    }
#endif
    return memcmp(a, b, n) == 0;
}

/* k's data last from p, and no other's (so a transfer compares its data with one kept transfer's first) */
static void from(TrxKept *k, const uint8_t *p)
{
    int i;

    for (i = 0; i < TRX_CACHE_MAX; i++) {
        if (trx_kept[i].from == p) {
            trx_kept[i].from = NULL;
        }
    }
    k->from = p;
}

/* the kept transfer of data p (n bytes, from src in the sender's memory) into a buffer bw, psm, w by h: first the one
   last from src, else by the data's hash (*hash, worked out then); its data the same */
static TrxKept *trx_kept_find(const uint8_t *src, const uint8_t *p, size_t n, uint32_t bw, uint32_t psm, int w, int h, uint32_t *hash,
                              int *hashed)
{
    TrxKept *k;
    int i, pass;

    *hashed = 0;
    for (pass = 0; pass < 2; pass++) {
        if (pass == 1) {
            *hash = data_hash(p, n);
            *hashed = 1;
        }
        for (i = 0; i < TRX_CACHE_MAX; i++) {
            k = &trx_kept[i];
            if (k->pages != NULL && (pass == 0 ? k->from == src : k->hash == *hash) && k->bw == bw && k->psm == psm &&
                k->w == (uint32_t)w && k->h == (uint32_t)h &&
                ((pass == 0 && gif_image != 0 && k->image == gif_image) || same(k->data, p, n))) {
                from(k, src);
                k->image = gif_image;
                k->used = ++trx_kept_now;
                return k;
            }
        }
    }
    return NULL;
}

/* the kept transfer least lately used, or NULL */
static TrxKept *trx_kept_oldest(void)
{
    TrxKept *old = NULL;
    int i;

    for (i = 0; i < TRX_CACHE_MAX; i++) {
        if (trx_kept[i].pages != NULL && (old == NULL || trx_kept[i].used < old->used)) {
            old = &trx_kept[i];
        }
    }
    return old;
}

/* k given up; its memory kept in *spare instead if that's empty and it's size bytes */
static void trx_kept_drop(TrxKept *k, uint8_t **spare, size_t size)
{
    if (*spare == NULL && k->data_bytes + k->bytes == size) {
        *spare = k->data;
    } else {
        free(k->data);
    }
    trx_kept_bytes -= k->data_bytes + k->bytes;
    memset(k, 0, sizeof *k);
}

static TrxKept *trx_kept_add(const uint8_t *src, const uint8_t *p, size_t n, uint32_t hash, uint32_t bw, uint32_t psm, int w, int h,
                             const uint8_t *pages, size_t bytes)
{
    TrxKept *k = NULL, *old;
    uint8_t *spare = NULL;
    int i;

    if (n + bytes > trx_room / 4) {
        return NULL;
    }
    /* room: the least lately used given up (one of the same size lends its memory: the heap stays in one piece) */
    for (;;) {
        for (i = 0; i < TRX_CACHE_MAX && trx_kept[i].pages != NULL; i++) {
        }
        k = i < TRX_CACHE_MAX ? &trx_kept[i] : NULL;
        if (k != NULL && trx_kept_bytes + n + bytes <= trx_room) {
            break;
        }
        old = trx_kept_oldest();
        if (old == NULL) {
            free(spare);
            return NULL;
        }
        trx_kept_drop(old, &spare, n + bytes);
    }
    /* and while the heap has no room, more */
    for (k->data = spare != NULL ? spare : malloc(n + bytes); k->data == NULL; k->data = malloc(n + bytes)) {
        old = trx_kept_oldest();
        if (old == NULL) {
            return NULL;
        }
        trx_kept_drop(old, &spare, 0);
    }
    k->pages = k->data + n;
    memcpy(k->data, p, n);
    memcpy(k->pages, pages, bytes);
    from(k, src);
    k->hash = hash;
    k->bw = bw;
    k->psm = psm;
    k->w = (uint32_t)w;
    k->h = (uint32_t)h;
    k->data_bytes = n;
    k->bytes = bytes;
    k->id = ++trx_kept_ids;
    k->image = gif_image;
    k->used = ++trx_kept_now;
    trx_kept_bytes += n + bytes;
    return k;
}

void gs_trx_room(size_t bytes)
{
    trx_room = bytes;
}

void gs_trx_report(void)
{
    host_log("gs: %u whole transfers, %u copied in as kept (%u onto themselves), %u not kept; %lu KB kept", trx_whole,
             trx_copied, trx_unwritten, trx_unkept, (unsigned long)(trx_kept_bytes >> 10));
}

/* n bytes of the transfer at p, from src in the sender's memory (p's copy, with gs_pipe) */
static void trx_write(const uint8_t *p, int n, const uint8_t *src)
{
    uint32_t dpsm = GS_BITS(gs.bitbltbuf, 56, 6);
    int bits;

    if (gs_native != NULL) {
        gs_native->trx_data(p, n);
        return;
    }

    switch (dpsm) {
    case GS_PSMCT32:
    case GS_PSMZ32:
        bits = 32;
        break;
    case GS_PSMCT24:
    case GS_PSMZ24:
        bits = 24;
        break;
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        bits = 16;
        break;
    case GS_PSMT8:
    case GS_PSMT8H:
        bits = 8;
        break;
    default: /* T4, T4HL, T4HH */
        bits = 4;
        break;
    }
    uint32_t stamp = 0;

    if (gs.trx_active) {
        stamp = gs_draw_stamp(&trx_pages);
        gs_draw_touch(&trx_pages, 1);
    }
    if (gs.trx_active && !gs_plain && gs.trx_x == 0 && gs.trx_y == 0 && trx_acc_bits == 0) {
        uint64_t b = gs.bitbltbuf;
        uint32_t bp = GS_BITS(b, 32, 14), bw = GS_BITS(b, 48, 6);
        int x = (int)GS_BITS(gs.trxpos, 32, 11), y = (int)GS_BITS(gs.trxpos, 48, 11);
        int w = (int)GS_BITS(gs.trxreg, 0, 12), h = (int)GS_BITS(gs.trxreg, 32, 12);
        size_t bytes = whole_pages(bp, bw, dpsm, x, y, w, h);
        int all = w * h * bits / 8;

        if (bytes != 0 && n >= all) {
            uint32_t hash = 0;
            int hashed;
            TrxKept *k = trx_kept_find(src, p, (size_t)all, bw, dpsm, w, h, &hash, &hashed);

            trx_whole++;
            if (k != NULL) {
                /* (unless nothing has written its pages since it was last copied there) */
                if (k->bp != bp || k->stamp != stamp || stamp == 0) {
                    memcpy(gs_mem + bp * 256, k->pages, bytes);
                } else {
                    trx_unwritten++;
                }
                trx_copied++;
            } else {
                int row;

                for (row = 0; row < h; row++) {
                    gs_write_row(bp, bw, dpsm, x, y + row, p + (size_t)row * (size_t)(w * bits / 8), w);
                }
                k = trx_kept_add(src, p, (size_t)all, hashed ? hash : data_hash(p, (size_t)all), bw, dpsm, w, h,
                                 gs_mem + bp * 256, bytes);
                trx_unkept += k == NULL;
            }
            gs.trx_active = 0;
            if (k != NULL) {
                k->bp = bp;
                k->stamp = gs_draw_stamp(&trx_pages);
                gs_draw_transferred(bp, bw, dpsm, x, y, w, h, k->id);
            }
            return;
        }
    }
    while (n > 0 && gs.trx_active) {
        /* whole pixels to the row's end at once */
        int left = (int)GS_BITS(gs.trxreg, 0, 12) - gs.trx_x;
        int k = bits == 4 ? (n * 2 < left ? n * 2 : left & ~1) : trx_acc_bits == 0 ? n * 8 / bits : 0;

        if (k > left) {
            k = left;
        }
        if (k > 0 && !gs_plain) {
            uint64_t b = gs.bitbltbuf;

            gs_write_row(GS_BITS(b, 32, 14), GS_BITS(b, 48, 6), GS_BITS(b, 56, 6),
                         (int)GS_BITS(gs.trxpos, 32, 11) + gs.trx_x, (int)GS_BITS(gs.trxpos, 48, 11) + gs.trx_y, p, k);
            p += k * bits / 8;
            n -= k * bits / 8;
            gs.trx_x += k;
            if (gs.trx_x >= (int)GS_BITS(gs.trxreg, 0, 12)) {
                gs.trx_x = 0;
                if (++gs.trx_y >= (int)GS_BITS(gs.trxreg, 32, 12)) {
                    gs.trx_active = 0;
                }
            }
            continue;
        }
        if (bits == 4) {
            trx_pixel(*p & 15);
            if (gs.trx_active) {
                trx_pixel(*p >> 4);
            }
        } else {
            trx_acc |= (uint32_t)*p << trx_acc_bits;
            trx_acc_bits += 8;
            if (trx_acc_bits == bits) {
                trx_pixel(trx_acc);
                trx_acc = 0;
                trx_acc_bits = 0;
            }
        }
        p++;
        n--;
    }
}

/* local to local */
static void trx_local(void)
{
    uint64_t b = gs.bitbltbuf;
    uint32_t sbp = GS_BITS(b, 0, 14), sbw = GS_BITS(b, 16, 6), spsm = GS_BITS(b, 24, 6);
    uint32_t dbp = GS_BITS(b, 32, 14), dbw = GS_BITS(b, 48, 6), dpsm = GS_BITS(b, 56, 6);
    int sx = (int)GS_BITS(gs.trxpos, 0, 11), sy = (int)GS_BITS(gs.trxpos, 16, 11);
    int dx = (int)GS_BITS(gs.trxpos, 32, 11), dy = (int)GS_BITS(gs.trxpos, 48, 11);
    int w = (int)GS_BITS(gs.trxreg, 0, 12), h = (int)GS_BITS(gs.trxreg, 32, 12);
    static uint32_t tmp[2048 * 64];
    GSPages src, dst;
    int x, y, y0;

    trx_rect_pages(&src, sbp, sbw, spsm, sx, sy);
    trx_rect_pages(&dst, dbp, dbw, dpsm, dx, dy);
    gs_draw_touch(&src, 0);
    gs_draw_touch(&dst, 1);
    /* a band at a time, so that overlapping copies read before they write */
    for (y0 = 0; y0 < h; y0 += 64) {
        int bh = h - y0 < 64 ? h - y0 : 64;

        if (w > 2048) {
            w = 2048;
        }
        for (y = 0; y < bh; y++) {
            for (x = 0; x < w; x++) {
                tmp[y * 2048 + x] = gs_read_pixel(sbp, sbw, spsm, (sx + x) & 2047, (sy + y0 + y) & 2047);
            }
        }
        for (y = 0; y < bh; y++) {
            for (x = 0; x < w; x++) {
                gs_write_pixel(dbp, dbw, dpsm, (dx + x) & 2047, (dy + y0 + y) & 2047, tmp[y * 2048 + x]);
            }
        }
    }
}

/* local to host: what the read back gets */
static int rb_x, rb_y;

static void read_back(void *dst, int qwc)
{
    uint64_t b = gs.bitbltbuf;
    uint32_t sbp = GS_BITS(b, 0, 14), sbw = GS_BITS(b, 16, 6), spsm = GS_BITS(b, 24, 6);
    int sx = (int)GS_BITS(gs.trxpos, 0, 11), sy = (int)GS_BITS(gs.trxpos, 16, 11);
    int w = (int)GS_BITS(gs.trxreg, 0, 12), h = (int)GS_BITS(gs.trxreg, 32, 12);
    uint8_t *p = dst;
    int bytes = qwc * 16;
    int bits = (int)gs_pixel_bits(spsm);
    uint32_t (*pixel)(uint32_t, uint32_t, uint32_t, int, int) = gs_native != NULL ? gs_native->pixel : gs_read_pixel;
    GSPages src;

    if (gs_native == NULL) {
        trx_rect_pages(&src, sbp, sbw, spsm, sx, sy);
        gs_draw_touch(&src, 0);
    }
    if (spsm == GS_PSMCT24 || spsm == GS_PSMZ24) {
        bits = 24;
    }
    memset(dst, 0, (size_t)bytes);
    while (bytes > 0 && rb_y < h) {
        uint32_t v = pixel(sbp, sbw, spsm, (sx + rb_x) & 2047, (sy + rb_y) & 2047);

        switch (bits) {
        case 4:
            /* two pixels a byte */
            v |= pixel(sbp, sbw, spsm, (sx + rb_x + 1) & 2047, (sy + rb_y) & 2047) << 4;
            *p++ = (uint8_t)v;
            bytes--;
            rb_x++;
            break;
        case 8:
            *p++ = (uint8_t)v;
            bytes--;
            break;
        case 16:
            memcpy(p, &v, 2);
            p += 2;
            bytes -= 2;
            break;
        case 24:
            memcpy(p, &v, 3);
            p += 3;
            bytes -= 3;
            break;
        default:
            memcpy(p, &v, 4);
            p += 4;
            bytes -= 4;
            break;
        }
        if (++rb_x >= w) {
            rb_x = 0;
            rb_y++;
        }
    }
}

typedef struct {
    void *dst;
    int qwc;
} ReadBack;

static void read_back_job(void *arg)
{
    ReadBack *r = arg;

    read_back(r->dst, r->qwc);
}

void gs_read_back(void *dst, int qwc)
{
    ReadBack r;

    if (gs_pipe_away()) {
        r.dst = dst;
        r.qwc = qwc;
        gs_pipe_call(read_back_job, &r);
        return;
    }
    read_back(dst, qwc);
}

static void trx_start(void)
{
    if (gs_native != NULL) {
        if (GS_BITS(gs.trxdir, 0, 2) == 0) {
            gs.trx_x = 0;
            gs.trx_y = 0;
            gs.trx_active = GS_BITS(gs.trxreg, 0, 12) != 0 && GS_BITS(gs.trxreg, 32, 12) != 0;
        } else {
            rb_x = 0;
            rb_y = 0;
        }
        gs_native->trx_start();
        return;
    }
    switch (GS_BITS(gs.trxdir, 0, 2)) {
    case 0:
        gs.trx_x = 0;
        gs.trx_y = 0;
        gs.trx_active = GS_BITS(gs.trxreg, 0, 12) != 0 && GS_BITS(gs.trxreg, 32, 12) != 0;
        trx_rect_pages(&trx_pages, GS_BITS(gs.bitbltbuf, 32, 14), GS_BITS(gs.bitbltbuf, 48, 6),
                       GS_BITS(gs.bitbltbuf, 56, 6), (int)GS_BITS(gs.trxpos, 32, 11), (int)GS_BITS(gs.trxpos, 48, 11));
        trx_acc = 0;
        trx_acc_bits = 0;
        break;
    case 1:
        rb_x = 0;
        rb_y = 0;
        break;
    case 2:
        trx_local();
        break;
    }
}

/* ---- the CLUT buffer ---- */

/* the last load's source (n 0: none) */
static struct {
    int n, off;
    uint32_t cbp, cpsm, csm;
    uint64_t texclut, stamp;
} clut_last;

/* loads the CLUT buffer as TEX0 (or TEX2) value tex0's CLD says */
/* a CLUT load straight from the native side's pixels: the same entries as clut_load's loop through pixel, 0 if
   they aren't all there */
static int clut_straight(uint32_t cbp, uint32_t cpsm, uint32_t csm, int n, int off)
{
    int wide = cpsm == GS_PSMCT32 || cpsm == GS_PSMCT24, w, h, i, x0 = 0, y0 = 0;
    const uint8_t *base = gs_native->pixels(cbp, wide ? GS_PSMCT32 : cpsm, &w, &h);

    if (base == NULL) {
        return 0;
    }
    if (csm == 0) {
        if (w < (n == 256 ? 16 : 8) || h < (n == 256 ? 16 : 2)) {
            return 0;
        }
    } else {
        x0 = (int)GS_BITS(gs.texclut, 6, 6) * 16;
        y0 = (int)GS_BITS(gs.texclut, 12, 10);
        if (x0 + n > w || y0 >= h) {
            return 0;
        }
    }
    /* in runs of 8 along a row: CSM1's 16 by 16 block of 256 is 32 of them (its 8 by 2 of 16, two), CSM2's row one */
    for (i = 0; i < n; i += 8) {
        int k = csm == 0 ? 8 : n, b = i >> 3, x = x0, y = y0, j;
        const uint8_t *src;

        if (csm == 0) {
            x = n == 256 ? (b & 2) << 2 : 0;
            y = n == 256 ? (b >> 2) << 1 | (b & 1) : b;
        }
        src = base + ((size_t)y * (size_t)w + (size_t)x) * (wide ? 4 : 2);
        for (j = 0; j < k; j++) {
            if (wide) {
                uint32_t c;

                memcpy(&c, src + j * 4, 4);
                gs.clut[(off + i + j) & 255] = (uint16_t)c;
                gs.clut[((off + i + j) & 255) + 256] = (uint16_t)(c >> 16);
            } else {
                uint16_t c;

                memcpy(&c, src + j * 2, 2);
                gs.clut[(off + i + j) & 511] = c;
            }
        }
        if (csm != 0) {
            break;
        }
    }
    return 1;
}

static void clut_pixels(uint32_t (*pixel)(uint32_t, uint32_t, uint32_t, int, int), uint32_t cbp, uint32_t cpsm,
                        uint32_t csm, int n, int off);

static void clut_load(uint64_t tex0)
{
    uint32_t psm = GS_BITS(tex0, 20, 6);
    uint32_t cbp = GS_BITS(tex0, 37, 14);
    uint32_t cpsm = GS_BITS(tex0, 51, 4);
    uint32_t csm = GS_BITS(tex0, 55, 1);
    uint32_t csa = GS_BITS(tex0, 56, 5);
    uint32_t cld = GS_BITS(tex0, 61, 3);
    uint32_t (*pixel)(uint32_t, uint32_t, uint32_t, int, int) = gs_native != NULL ? gs_native->pixel : gs_read_pixel;
    GSPages pages;
    uint16_t was[512];
    int n, off;

    switch (cld) {
    case 0:
        return;
    case 1:
        break;
    case 2:
        gs.cbp[0] = cbp;
        break;
    case 3:
        gs.cbp[1] = cbp;
        break;
    case 4:
        if (gs.cbp[0] == cbp) {
            return;
        }
        gs.cbp[0] = cbp;
        break;
    case 5:
        if (gs.cbp[1] == cbp) {
            return;
        }
        gs.cbp[1] = cbp;
        break;
    default:
        return;
    }
    switch (psm) {
    case GS_PSMT8:
    case GS_PSMT8H:
        n = 256;
        off = 0;
        break;
    case GS_PSMT4:
    case GS_PSMT4HL:
    case GS_PSMT4HH:
        n = 16;
        off = cpsm == GS_PSMCT32 || cpsm == GS_PSMCT24 ? (int)(csa & 15) * 16 : (int)csa * 16;
        break;
    default:
        return;
    }
    /* what it reads: the CLUT's 16 by 16 (or 8 by 2) pixels, or its row (the native renderer's memory has no
       pages to follow: its surface's version stands for their stamp) */
    if (gs_native == NULL) {
        memset(&pages, 0, sizeof pages);
        if (csm == 0) {
            gs_pages(&pages, cbp, 1, cpsm == GS_PSMCT24 ? GS_PSMCT32 : cpsm, 0, 0, 15, 15);
        } else {
            int cou = (int)GS_BITS(gs.texclut, 6, 6) * 16, cov = (int)GS_BITS(gs.texclut, 12, 10);

            gs_pages(&pages, cbp, GS_BITS(gs.texclut, 0, 6), cpsm, cou, cov, cou + n - 1, cov);
        }
        gs_draw_touch(&pages, 0);
    }
    /* the last load again, from memory not written since: the buffer has it already */
    if (!gs_plain) {
        uint64_t texclut = csm ? gs.texclut : 0;
        uint64_t stamp = gs_native != NULL ? gs_native->version(cbp) : gs_draw_stamp(&pages);

        if (clut_last.n == n && clut_last.cbp == cbp && clut_last.cpsm == cpsm && clut_last.csm == csm &&
            clut_last.off == off && clut_last.texclut == texclut && clut_last.stamp == stamp) {
            return;
        }
        clut_last.n = n;
        clut_last.cbp = cbp;
        clut_last.cpsm = cpsm;
        clut_last.csm = csm;
        clut_last.off = off;
        clut_last.texclut = texclut;
        clut_last.stamp = stamp;
    }
    memcpy(was, gs.clut, sizeof was);
    if (gs_native == NULL || gs_native->pixels == NULL || !clut_straight(cbp, cpsm, csm, n, off)) {
        clut_pixels(pixel, cbp, cpsm, csm, n, off);
    }
    /* (the same colours again: the buffer's readers keep what they made from it) */
    gs.clut_gen += memcmp(was, gs.clut, sizeof was) != 0;
}

/* a CLUT load through pixel, entry by entry */
static void clut_pixels(uint32_t (*pixel)(uint32_t, uint32_t, uint32_t, int, int), uint32_t cbp, uint32_t cpsm,
                        uint32_t csm, int n, int off)
{
    int i;

    for (i = 0; i < n; i++) {
        int x, y;
        uint32_t c;

        if (csm == 0) {
            if (n == 256) {
                x = (i & 7) | ((i & 0x10) >> 1);
                y = ((i & 0xE0) >> 4) | ((i & 8) >> 3);
            } else {
                x = i & 7;
                y = i >> 3;
            }
            c = pixel(cbp, 1, cpsm == GS_PSMCT24 ? GS_PSMCT32 : cpsm, x, y);
        } else {
            uint32_t cbw = GS_BITS(gs.texclut, 0, 6), cou = GS_BITS(gs.texclut, 6, 6), cov = GS_BITS(gs.texclut, 12, 10);

            c = pixel(cbp, cbw, cpsm, (int)(cou * 16) + i, (int)cov);
        }
        if (cpsm == GS_PSMCT32 || cpsm == GS_PSMCT24) {
            gs.clut[(off + i) & 255] = (uint16_t)c;
            gs.clut[((off + i) & 255) + 256] = (uint16_t)(c >> 16);
        } else {
            gs.clut[(off + i) & 511] = (uint16_t)c;
        }
    }
}

void gs_load_clut(uint64_t tex0)
{
    clut_load(tex0);
}

/* after a state load: the CLUT buffer is the state's, not the last load's */
static void clut_loaded(void)
{
    memset(&clut_last, 0, sizeof clut_last);
    gs_draw_loaded();
}

/* ---- the registers and the vertex queue ---- */

static void draw_state(GSDrawState *st);

void gs_draw_state_now(GSDrawState *st)
{
    draw_state(st);
}

static void draw_state(GSDrawState *st)
{
    uint32_t attr = GS_BITS(gs.prmodecont, 0, 1) ? (uint32_t)gs.prim : (uint32_t)gs.prmode;

    st->prim = (GS_BITS(gs.prim, 0, 3)) | (attr & 0x7F8);
    st->ctx = &gs.ctx[GS_BITS(attr, 9, 1)];
    st->texa = gs.texa;
    st->fogcol = gs.fogcol;
    st->dthe = gs.dthe;
    st->dimx = gs.dimx;
    st->colclamp = gs.colclamp;
    st->pabe = gs.pabe;
}

/* a vertex into the queue; kick draws the primitive it completes */
static void vertex(int kick)
{
    int type = (int)GS_BITS(gs.prim, 0, 3);
    int need;
    GSDrawState st;

    gs.queue[gs.queue_n++] = gs.vtx;
    switch (type) {
    case GS_POINT:
        need = 1;
        break;
    case GS_LINE:
    case GS_LINESTRIP:
    case GS_SPRITE:
        need = 2;
        break;
    case GS_TRI:
    case GS_TRISTRIP:
    case GS_TRIFAN:
        need = 3;
        break;
    default:
        gs.queue_n = 0;
        return;
    }
    if (gs.queue_n < need) {
        return;
    }
    gs_prof.vertices++;
    if (kick) {
        int prev = gs_prof_enter(GS_PROF_DRAW);

        draw_state(&st);
        if (gs_native != NULL) {
            gs_native->kick(type, gs.queue, &st);
        } else {
            gs_draw(type, gs.queue, &st);
        }
        gs_prof_leave(prev);
        gs_prof.prims++;
    }
    switch (type) {
    case GS_LINESTRIP:
        gs.queue[0] = gs.queue[1];
        gs.queue_n = 1;
        break;
    case GS_TRISTRIP:
        gs.queue[0] = gs.queue[1];
        gs.queue[1] = gs.queue[2];
        gs.queue_n = 2;
        break;
    case GS_TRIFAN:
        gs.queue[1] = gs.queue[2];
        gs.queue_n = 2;
        break;
    default:
        gs.queue_n = 0;
        break;
    }
}

/* the register file's value of reg, a primitive's state and nothing more (no transfer, CLUT load or signal when
   written): NULL for any other */
static const uint64_t *state_value(int reg)
{
    switch (reg) {
    case GS_CLAMP_1:
    case GS_CLAMP_2:
        return &gs.ctx[reg - GS_CLAMP_1].clamp;
    case GS_TEX1_1:
    case GS_TEX1_2:
        return &gs.ctx[reg - GS_TEX1_1].tex1;
    case GS_XYOFFSET_1:
    case GS_XYOFFSET_2:
        return &gs.ctx[reg - GS_XYOFFSET_1].xyoffset;
    case GS_MIPTBP1_1:
    case GS_MIPTBP1_2:
        return &gs.ctx[reg - GS_MIPTBP1_1].miptbp1;
    case GS_MIPTBP2_1:
    case GS_MIPTBP2_2:
        return &gs.ctx[reg - GS_MIPTBP2_1].miptbp2;
    case GS_SCISSOR_1:
    case GS_SCISSOR_2:
        return &gs.ctx[reg - GS_SCISSOR_1].scissor;
    case GS_ALPHA_1:
    case GS_ALPHA_2:
        return &gs.ctx[reg - GS_ALPHA_1].alpha;
    case GS_TEST_1:
    case GS_TEST_2:
        return &gs.ctx[reg - GS_TEST_1].test;
    case GS_FBA_1:
    case GS_FBA_2:
        return &gs.ctx[reg - GS_FBA_1].fba;
    case GS_FRAME_1:
    case GS_FRAME_2:
        return &gs.ctx[reg - GS_FRAME_1].frame;
    case GS_ZBUF_1:
    case GS_ZBUF_2:
        return &gs.ctx[reg - GS_ZBUF_1].zbuf;
    case GS_PRMODECONT:
        return &gs.prmodecont;
    case GS_PRMODE:
        return &gs.prmode;
    case GS_TEXA:
        return &gs.texa;
    case GS_FOGCOL:
        return &gs.fogcol;
    case GS_DIMX:
        return &gs.dimx;
    case GS_DTHE:
        return &gs.dthe;
    case GS_COLCLAMP:
        return &gs.colclamp;
    case GS_PABE:
        return &gs.pabe;
    default:
        return NULL;
    }
}

static void reg_write(int reg, uint64_t v)
{
    const uint64_t *was;

    switch (reg) {
    case GS_RGBAQ:
    case GS_ST:
    case GS_UV:
    case GS_XYZF2:
    case GS_XYZ2:
    case GS_FOG:
    case GS_XYZF3:
    case GS_XYZ3:
    case GS_HWREG:
        break;
    case GS_PRIM:
    case GS_TEX0_1:
    case GS_TEX0_2:
        if (gs_native != NULL) {
            break; /* (the native side's setup: only when the write changes it, below) */
        }
        /* fall through */
    default:
        /* (the native side's: only when the write changes the state) */
        was = gs_native != NULL ? state_value(reg) : NULL;
        gs_setup_gen += was == NULL || *was != v;
        break;
    }
    switch (reg) {
    case GS_PRIM:
        gs_setup_gen += gs_native != NULL && v != gs.prim;
        gs.prim = v;
        gs.queue_n = 0;
        break;
    case GS_RGBAQ:
        gs.vtx.r = (uint8_t)v;
        gs.vtx.g = (uint8_t)(v >> 8);
        gs.vtx.b = (uint8_t)(v >> 16);
        gs.vtx.a = (uint8_t)(v >> 24);
        gs.vtx.q = as_float((uint32_t)(v >> 32));
        break;
    case GS_ST:
        gs.vtx.s = as_float((uint32_t)v);
        gs.vtx.t = as_float((uint32_t)(v >> 32));
        break;
    case GS_UV:
        gs.vtx.u = (uint16_t)(v & 0x3FFF);
        gs.vtx.v = (uint16_t)((v >> 16) & 0x3FFF);
        break;
    case GS_XYZF2:
    case GS_XYZF3:
        gs.vtx.x = (uint32_t)(v & 0xFFFF);
        gs.vtx.y = (uint32_t)((v >> 16) & 0xFFFF);
        gs.vtx.z = (uint32_t)((v >> 32) & 0xFFFFFF);
        gs.vtx.f = (uint8_t)(v >> 56);
        vertex(reg == GS_XYZF2);
        break;
    case GS_XYZ2:
    case GS_XYZ3:
        gs.vtx.x = (uint32_t)(v & 0xFFFF);
        gs.vtx.y = (uint32_t)((v >> 16) & 0xFFFF);
        gs.vtx.z = (uint32_t)(v >> 32);
        vertex(reg == GS_XYZ2);
        break;
    case GS_FOG:
        gs.vtx.f = (uint8_t)(v >> 56);
        break;
    case GS_TEX0_1:
    case GS_TEX0_2: {
        uint64_t was = gs.ctx[reg - GS_TEX0_1].tex0;
        uint32_t clut_gen = gs.clut_gen;

        gs.ctx[reg - GS_TEX0_1].tex0 = v;
        clut_load(v);
        gs_setup_gen += gs_native != NULL && (v != was || gs.clut_gen != clut_gen);
        break;
    }
    case GS_TEX2_1:
    case GS_TEX2_2: {
        GSContext *c = &gs.ctx[reg - GS_TEX2_1];
        uint64_t keep = (0x3FULL << 20) | (0x7FFFFFFULL << 37);

        c->tex0 = (c->tex0 & ~keep) | (v & keep);
        clut_load(c->tex0);
        break;
    }
    case GS_CLAMP_1:
    case GS_CLAMP_2:
        gs.ctx[reg - GS_CLAMP_1].clamp = v;
        break;
    case GS_TEX1_1:
    case GS_TEX1_2:
        gs.ctx[reg - GS_TEX1_1].tex1 = v;
        break;
    case GS_XYOFFSET_1:
    case GS_XYOFFSET_2:
        gs.ctx[reg - GS_XYOFFSET_1].xyoffset = v;
        break;
    case GS_MIPTBP1_1:
    case GS_MIPTBP1_2:
        gs.ctx[reg - GS_MIPTBP1_1].miptbp1 = v;
        break;
    case GS_MIPTBP2_1:
    case GS_MIPTBP2_2:
        gs.ctx[reg - GS_MIPTBP2_1].miptbp2 = v;
        break;
    case GS_SCISSOR_1:
    case GS_SCISSOR_2:
        gs.ctx[reg - GS_SCISSOR_1].scissor = v;
        break;
    case GS_ALPHA_1:
    case GS_ALPHA_2:
        gs.ctx[reg - GS_ALPHA_1].alpha = v;
        break;
    case GS_TEST_1:
    case GS_TEST_2:
        gs.ctx[reg - GS_TEST_1].test = v;
        break;
    case GS_FBA_1:
    case GS_FBA_2:
        gs.ctx[reg - GS_FBA_1].fba = v;
        break;
    case GS_FRAME_1:
    case GS_FRAME_2:
        gs.ctx[reg - GS_FRAME_1].frame = v;
        break;
    case GS_ZBUF_1:
    case GS_ZBUF_2:
        gs.ctx[reg - GS_ZBUF_1].zbuf = v;
        break;
    case GS_PRMODECONT:
        gs.prmodecont = v;
        break;
    case GS_PRMODE:
        gs.prmode = v;
        break;
    case GS_TEXCLUT:
        gs.texclut = v;
        break;
    case GS_SCANMSK:
        gs.scanmsk = v;
        break;
    case GS_TEXA:
        gs.texa = v;
        break;
    case GS_FOGCOL:
        gs.fogcol = v;
        break;
    case GS_TEXFLUSH:
        break;
    case GS_DIMX:
        gs.dimx = v;
        break;
    case GS_DTHE:
        gs.dthe = v;
        break;
    case GS_COLCLAMP:
        gs.colclamp = v;
        break;
    case GS_PABE:
        gs.pabe = v;
        break;
    case GS_BITBLTBUF:
        gs.bitbltbuf = v;
        break;
    case GS_TRXPOS:
        gs.trxpos = v;
        break;
    case GS_TRXREG:
        gs.trxreg = v;
        break;
    case GS_TRXDIR:
        gs.trxdir = v;
        trx_start();
        break;
    case GS_HWREG:
        trx_write((const uint8_t *)&v, 8, (const uint8_t *)&v);
        break;
    case GS_SIGNAL:
        gs.signal = v;
        break;
    case GS_FINISH:
        gs.finish = v;
        break;
    case GS_LABEL:
        gs.label = v;
        break;
    default:
        break;
    }
}

/* ---- the GIF ---- */

typedef struct {
    uint64_t tag[2];
    int nloop; /* loops still to go; 0 when the next quadword is a tag */
    int nreg;
    int reg;   /* the register descriptor next */
    int flg;
    int half;  /* REGLIST: the 64-bit half next */
    int eop;   /* the tag ends the packet */
} GifPlace;
static GifPlace gif;

/* the sender's: the GIF's place in paths 2 and 3, as the tags alone give it, and the FINISH writes found */
static GifPlace gif_sent;
static int gif_finish;

/* a tag into place g, as the GIF takes it */
static void gif_tag(GifPlace *g, const uint32_t *q)
{
    g->tag[0] = q[0] | ((uint64_t)q[1] << 32);
    g->tag[1] = q[2] | ((uint64_t)q[3] << 32);
    g->nloop = (int)GS_BITS(g->tag[0], 0, 15);
    g->flg = (int)GS_BITS(g->tag[0], 58, 2);
    g->nreg = (int)GS_BITS(g->tag[0], 60, 4);
    if (g->nreg == 0) {
        g->nreg = 16;
    }
    g->reg = 0;
    g->half = 0;
    g->eop = (int)GS_BITS(g->tag[0], 15, 1);
}

static void gif_packed(const uint32_t *q, int desc)
{
    uint64_t lo = q[0] | ((uint64_t)q[1] << 32);

    switch (desc) {
    case 0x0:
        reg_write(GS_PRIM, lo & 0x7FF);
        break;
    case 0x1:
        gs.vtx.r = (uint8_t)q[0];
        gs.vtx.g = (uint8_t)q[1];
        gs.vtx.b = (uint8_t)q[2];
        gs.vtx.a = (uint8_t)q[3];
        gs.vtx.q = gs.internal_q;
        break;
    case 0x2:
        gs.vtx.s = as_float(q[0]);
        gs.vtx.t = as_float(q[1]);
        gs.internal_q = as_float(q[2]);
        break;
    case 0x3:
        gs.vtx.u = (uint16_t)(q[0] & 0x3FFF);
        gs.vtx.v = (uint16_t)(q[1] & 0x3FFF);
        break;
    case 0x4:
    case 0xC:
        gs.vtx.x = q[0] & 0xFFFF;
        gs.vtx.y = q[1] & 0xFFFF;
        gs.vtx.z = (q[2] >> 4) & 0xFFFFFF;
        gs.vtx.f = (uint8_t)(q[3] >> 4);
        vertex(desc == 0x4 && !(q[3] & 0x8000));
        break;
    case 0x5:
    case 0xD:
        gs.vtx.x = q[0] & 0xFFFF;
        gs.vtx.y = q[1] & 0xFFFF;
        gs.vtx.z = q[2];
        vertex(desc == 0x5 && !(q[3] & 0x8000));
        break;
    case 0xA:
        gs.vtx.f = (uint8_t)(q[3] >> 4);
        break;
    case 0xE:
        reg_write((int)(q[2] & 0xFF), lo);
        break;
    case 0xF:
        break;
    default: /* TEX0, CLAMP, and the rest: the low 64 bits */
        reg_write(desc, lo);
        break;
    }
}

static void gif_run(const uint32_t *q, int qwc)
{
    gs_prof.qwords += (uint32_t)qwc;
    for (; qwc > 0; qwc--, q += 4) {
        if (gif.nloop == 0) {
            gif_tag(&gif, q);
            if (GS_BITS(gif.tag[0], 46, 1) && gif.flg != 2 && gif.flg != 3) {
                reg_write(GS_PRIM, GS_BITS(gif.tag[0], 47, 11));
            }
            continue;
        }
        switch (gif.flg) {
        case 0: /* PACKED: a register a quadword */
            gif_packed(q, (int)GS_BITS(gif.tag[1], gif.reg * 4, 4));
            if (++gif.reg == gif.nreg) {
                gif.reg = 0;
                gif.nloop--;
            }
            break;
        case 1: { /* REGLIST: a register a 64-bit half */
            int h;

            for (h = 0; h < 2 && gif.nloop > 0; h++) {
                int desc = (int)GS_BITS(gif.tag[1], gif.reg * 4, 4);
                uint64_t v = q[h * 2] | ((uint64_t)q[h * 2 + 1] << 32);

                if (desc != 0xE && desc != 0xF) {
                    reg_write(desc, v);
                }
                if (++gif.reg == gif.nreg) {
                    gif.reg = 0;
                    gif.nloop--;
                }
            }
            break;
        }
        default: { /* IMAGE: as much of it as is here at once */
            int n = qwc < gif.nloop ? qwc : gif.nloop;
            int prev = gs_prof_enter(GS_PROF_TRX);

            trx_write((const uint8_t *)q, 16 * n, (const uint8_t *)((uintptr_t)q + gif_from));
            gs_prof_leave(prev);
            gs_prof.trx_bytes += 16u * (uint32_t)n;
            gif.nloop -= n;
            qwc -= n - 1;
            q += 4 * (n - 1);
            break;
        }
        }
    }
}

/* the sender's walk of qwc quadwords from place g: their tags, and the A+D writes to FINISH (the one way to it) */
static void gif_scan(GifPlace *g, const uint32_t *q, int qwc)
{
    for (; qwc > 0; qwc--, q += 4) {
        if (g->nloop == 0) {
            gif_tag(g, q);
            continue;
        }
        switch (g->flg) {
        case 0:
            if (GS_BITS(g->tag[1], g->reg * 4, 4) == 0xE && (q[2] & 0xFF) == GS_FINISH) {
                gif_finish = 1;
            }
            if (++g->reg == g->nreg) {
                g->reg = 0;
                g->nloop--;
            }
            break;
        case 1: {
            int h;

            for (h = 0; h < 2 && g->nloop > 0; h++) {
                if (++g->reg == g->nreg) {
                    g->reg = 0;
                    g->nloop--;
                }
            }
            break;
        }
        default: {
            int n = qwc < g->nloop ? qwc : g->nloop;

            g->nloop -= n;
            qwc -= n - 1;
            q += 4 * (n - 1);
            break;
        }
        }
    }
}

int gs_nodraw;
int gs_sends_off;

static void nodraw_job(void *data, size_t n)
{
    (void)n;
    gs_nodraw = *(const int *)data;
}

void gs_replay_nodraw(int on)
{
    gs_sends_off = on && gs_native != NULL;
    if (gs_pipe_away()) {
        gs_pipe_post(nodraw_job, &on, sizeof on);
    } else {
        gs_nodraw = on;
    }
}

int gs_finish_taken(void)
{
    int f = gif_finish;

    gif_finish = 0;
    return f;
}

/* a job's data: where it was sent from, and a copy of it */
typedef union {
    const void *from;
    uint32_t qw[4];
} JobFrom;

static void gif_job(void *data, size_t n)
{
    int prev = gs_prof_enter(GS_PROF_PARSE);
    const JobFrom *j = data;
    const uint32_t *q = (const uint32_t *)(j + 1);

    gif_from = (uintptr_t)j->from - (uintptr_t)q;
    gif_run(q, (int)((n - sizeof *j) / 16));
    gif_from = 0;
    gs_prof_leave(prev);
}

/* fn on a copy of the n bytes at data, told where they came from */
static void post_from(void (*fn)(void *data, size_t n), const void *data, size_t n)
{
    JobFrom j;

    memset(&j, 0, sizeof j);
    j.from = data;
    gs_pipe_post_two(fn, &j, sizeof j, data, n);
}

#define GIF_JOB_QW 4096 /* the quadwords a job takes at most */

/* ---- with gs_pipe: the images sent ----

   An image's data that the sender sent before from the same place, unchanged, goes as that image rather than as a
   copy, and the GS side knows it from its kept transfers without comparing it again. An image's bytes are the
   sender's copy, never changed, shared with the GS side's thread until the last job naming it is done. */

#define IMAGE_MIN (4 << 10) /* smaller ones are copied */
#define IMAGES_MAX 64
typedef struct {
    atomic_int refs;
    uint32_t used;
    uint64_t id;
    const uint8_t *from;
    size_t n;
    uint8_t bytes[];
} SentImage;
static SentImage *images[IMAGES_MAX];
static size_t images_bytes, images_room = 4 << 20;
static uint64_t image_ids;
static uint32_t images_now;
static unsigned images_new, images_again;

static void image_drop(SentImage *im)
{
    if (atomic_fetch_sub(&im->refs, 1) == 1) {
        free(im);
    }
}

static void image_forget(int i)
{
    images_bytes -= images[i]->n;
    image_drop(images[i]);
    images[i] = NULL;
}

/* the image of the n bytes at p: the one last sent from p if they're the same, else a new one (NULL: no room) */
static SentImage *image_of(const uint8_t *p, size_t n)
{
    SentImage *im;
    int i, slot = -1;

    for (i = 0; i < IMAGES_MAX; i++) {
        im = images[i];
        if (im != NULL && im->from == p && im->n == n) {
            if (same(im->bytes, p, n)) {
                im->used = ++images_now;
                images_again++;
                return im;
            }
            image_forget(i);
            break;
        }
    }
    for (;;) {
        int old = -1;

        for (i = 0, slot = -1; i < IMAGES_MAX; i++) {
            if (images[i] == NULL) {
                slot = slot < 0 ? i : slot;
            } else if (old < 0 || images[i]->used < images[old]->used) {
                old = i;
            }
        }
        if (slot >= 0 && images_bytes + n <= images_room) {
            break;
        }
        if (old < 0) {
            return NULL;
        }
        image_forget(old);
    }
    im = malloc(sizeof *im + n);
    if (im == NULL) {
        return NULL;
    }
    atomic_init(&im->refs, 1);
    im->used = ++images_now;
    im->id = ++image_ids;
    im->from = p;
    im->n = n;
    memcpy(im->bytes, p, n);
    images[slot] = im;
    images_bytes += n;
    images_new++;
    return im;
}

static void image_job(void *data, size_t n)
{
    int prev = gs_prof_enter(GS_PROF_PARSE);
    SentImage *im;

    (void)n;
    memcpy(&im, data, sizeof im);
    gif_from = (uintptr_t)im->from - (uintptr_t)im->bytes;
    gif_image = im->id;
    gif_run((const uint32_t *)im->bytes, (int)(im->n / 16));
    gif_from = 0;
    gif_image = 0;
    image_drop(im);
    gs_prof_leave(prev);
}

/* qwc quadwords of an image's data at q */
static void image_send(const uint32_t *q, int qwc)
{
    SentImage *im = (size_t)qwc * 16 >= IMAGE_MIN ? image_of((const uint8_t *)q, (size_t)qwc * 16) : NULL;

    if (im == NULL) {
        post_from(gif_job, q, (size_t)qwc * 16);
        return;
    }
    atomic_fetch_add(&im->refs, 1);
    gs_pipe_post(image_job, &im, sizeof im);
}

void gs_gif(const uint32_t *q, int qwc)
{
    if (!gs_pipe_away()) {
        gif_scan(&gif_sent, q, qwc);
        gif_run(q, qwc);
        return;
    }
    while (qwc > 0) {
        int n;

        if (gif_sent.nloop > 0 && gif_sent.flg >= 2) {
            /* an image's data, as much of it as is here */
            n = qwc < gif_sent.nloop ? qwc : gif_sent.nloop;
            gif_sent.nloop -= n;
            image_send(q, n);
        } else {
            /* the rest, to the next image's data */
            for (n = 0; n < qwc && n < GIF_JOB_QW && !(gif_sent.nloop > 0 && gif_sent.flg >= 2); n++) {
                gif_scan(&gif_sent, q + 4 * n, 1);
            }
            post_from(gif_job, q, (size_t)n * 16);
        }
        q += 4 * n;
        qwc -= n;
    }
}

void gs_pipe_images(void)
{
    host_log("gs pipe: %u images sent again as they were, %u new", images_again, images_new);
}

/* PATH1: a packet of qwc quadwords, between path 3's (whose place the GIF keeps) */
static void path1_run(const uint32_t *q, int qwc)
{
    int n;
    int keep_nloop = gif.nloop;
    uint64_t keep_tag0 = gif.tag[0], keep_tag1 = gif.tag[1];
    int keep_nreg = gif.nreg, keep_reg = gif.reg, keep_flg = gif.flg, keep_eop = gif.eop;

    gif.nloop = 0;
    for (n = 0; n < qwc; n++) {
        gif_run(q + 4 * n, 1);
    }
    gif.nloop = keep_nloop;
    gif.tag[0] = keep_tag0;
    gif.tag[1] = keep_tag1;
    gif.nreg = keep_nreg;
    gif.reg = keep_reg;
    gif.flg = keep_flg;
    gif.eop = keep_eop;
}

/* the native kick (NATIVE.md 4): the quadwords of a clay program's strip packet, if q's tag starts one, else 0.
   Its one PACKED tag ends the packet, sets PRIM to a triangle strip, and has the registers ST, RGBAQ and XYZF2
   or RGBAQ and XYZF2, as flPS2ConvClayData's GIF tags have them */
static int strip_qwc(const uint32_t *q)
{
    uint32_t nloop = q[0] & 0x7FFF, nreg = q[1] >> 28, regs = q[2];

    if ((q[0] & 0x8000) == 0 || (q[1] & 0x0C004000) != 0x4000 || ((q[1] >> 15) & 7) != GS_TRISTRIP || nloop == 0 ||
        q[3] != 0 || !((nreg == 3 && regs == 0x412) || (nreg == 2 && regs == 0x41))) {
        return 0;
    }
    return (int)(1 + nloop * nreg);
}

/* a strip packet's vertices as gif_run's register writes and vertex() would leave them, the triangles each one
   that isn't ADC completes drawn by the native renderer, the draw state worked out once (nothing but the vertex
   registers is written in between) */
static void path1_strip(const uint32_t *q)
{
    static GSVertex v[1024];
    static unsigned char kick[1024];
    uint32_t nloop = q[0] & 0x7FFF, i;
    int textured = (q[1] >> 28) == 3, prev = gs_prof_enter(GS_PROF_DRAW);
    GSDrawState st;
    GSVertex x = gs.vtx;
    float iq = gs.internal_q;

    gs_prof.qwords += 1 + nloop * (textured ? 3 : 2);
    reg_write(GS_PRIM, (q[1] >> 15) & 0x7FF);
    draw_state(&st);
    for (i = 0, q += 4; i < nloop; i++) {
        if (textured) {
            x.s = as_float(q[0]);
            x.t = as_float(q[1]);
            iq = as_float(q[2]);
            q += 4;
        }
        x.r = (uint8_t)q[0];
        x.g = (uint8_t)q[1];
        x.b = (uint8_t)q[2];
        x.a = (uint8_t)q[3];
        x.q = iq;
        x.x = q[4] & 0xFFFF;
        x.y = q[5] & 0xFFFF;
        x.z = (q[6] >> 4) & 0xFFFFFF;
        x.f = (uint8_t)(q[7] >> 4);
        v[i] = x;
        kick[i] = i >= 2 && !(q[7] & 0x8000);
        if (kick[i] && gs_native->strip == NULL) {
            gs_native->kick(GS_TRISTRIP, &v[i - 2], &st);
        }
        gs_prof.prims += kick[i];
        q += 8;
    }
    if (gs_native->strip != NULL) {
        gs_native->strip(v, (int)nloop, kick, &st);
    }
    gs_prof.vertices += nloop > 2 ? nloop - 2 : 0;
    gs.vtx = x;
    gs.internal_q = iq;
    gs.queue_n = nloop < 2 ? (int)nloop : 2;
    for (i = 0; i < (uint32_t)gs.queue_n; i++) {
        gs.queue[i] = v[nloop - (uint32_t)gs.queue_n + i];
    }
    gs_prof_leave(prev);
}

static void path1_job(void *data, size_t n)
{
    const JobFrom *j = data;
    const uint32_t *q = (const uint32_t *)(j + 1);
    int prev;

    if (gs_native != NULL && strip_qwc(q) != 0) {
        path1_strip(q);
        return;
    }
    prev = gs_prof_enter(GS_PROF_PARSE);
    gif_from = (uintptr_t)j->from - (uintptr_t)q;
    path1_run(q, (int)((n - sizeof *j) / 16));
    gif_from = 0;
    gs_prof_leave(prev);
}

/* PATH1: XGKICK's packet, from VU1's data memory at quadword qaddr to its EOP */
void gs_gif_path1(const uint8_t *vu_mem, uint32_t qaddr)
{
    static uint32_t packet[1024 * 4];
    GifPlace g;
    int n;

    if (gs_native != NULL) {
        const uint32_t *tag = (const uint32_t *)&vu_mem[(qaddr & 0x3FF) * 16];

        n = strip_qwc(tag);
        if (n != 0 && (qaddr & 0x3FF) + (uint32_t)n <= 1024) {
            /* the native kick: the strip as it lies, no scan (it writes no FINISH) */
            if (gs_pipe_away()) {
                post_from(path1_job, tag, (size_t)n * 16);
            } else {
                path1_strip(tag);
            }
            return;
        }
    }
    memset(&g, 0, sizeof g);
    for (n = 0; n < 1024;) {
        memcpy(&packet[n * 4], &vu_mem[((qaddr + (uint32_t)n) & 0x3FF) * 16], 16);
        gif_scan(&g, &packet[n * 4], 1);
        n++;
        if (g.nloop == 0 && g.eop) {
            break;
        }
    }
    if (gs_pipe_away()) {
        post_from(path1_job, packet, (size_t)n * 16);
    } else {
        path1_run(packet, n);
    }
}

typedef struct {
    int reg;
    uint64_t v;
} RegWrite;

static void reg_job(void *data, size_t n)
{
    const RegWrite *r = data;

    (void)n;
    reg_write(r->reg, r->v);
}

void gs_write_reg(int reg, uint64_t v)
{
    RegWrite r;

    if (reg == GS_FINISH) {
        gif_finish = 1;
    }
    if (gs_sends_off && (reg < GS_BITBLTBUF || reg > GS_TRXDIR)) {
        return; /* (an unseen frame's: only its transfers, as of its sends) */
    }
    if (!gs_pipe_away()) {
        reg_write(reg, v);
        return;
    }
    r.reg = reg;
    r.v = v;
    gs_pipe_post(reg_job, &r, sizeof r);
}

/* ---- the native queue's commands ---- */

void (*gs_mark)(uint32_t at);

/* a GS_CMD_REF's data */
static const uint8_t *ref_data(const uint32_t *w)
{
    return (const uint8_t *)(uintptr_t)(w[1] | (uint64_t)w[2] << 32);
}

static void commands_data(const uint8_t *p, uint32_t words)
{
    int prev = gs_prof_enter(GS_PROF_TRX);

    trx_write(p, (int)words * 4, NULL);
    gs_prof_leave(prev);
    gs_prof.trx_bytes += words * 4;
}

static uint64_t words64(const uint32_t *w)
{
    return w[0] | (uint64_t)w[1] << 32;
}

/* a GS_CMD_QUAD's words: its registers as reg_write takes them, the strip's two triangles to the sink's strip whole
   (their vertices as XYZ2's kicks leave the queue) */
static void quad_run(const uint32_t *q)
{
    static const unsigned char kick[4] = { 0, 0, 1, 1 };
    GSVertex v[4];
    GSDrawState st;
    int i, prev;

    reg_write(GS_PRIM, words64(q));
    reg_write(GS_TEX0_1, words64(q + 2));
    reg_write(GS_RGBAQ, words64(q + 4));
    q += 6;
    if (gs_native == NULL || gs_native->strip == NULL || GS_BITS(gs.prim, 0, 3) != GS_TRISTRIP) {
        for (i = 0; i < 4; i++) {
            reg_write(GS_ST, words64(q + i * 4));
            reg_write(GS_XYZ2, words64(q + i * 4 + 2));
        }
        return;
    }
    for (i = 0; i < 4; i++, q += 4) {
        gs.vtx.s = as_float(q[0]);
        gs.vtx.t = as_float(q[1]);
        gs.vtx.x = q[2] & 0xFFFF;
        gs.vtx.y = q[2] >> 16;
        gs.vtx.z = q[3];
        v[i] = gs.vtx;
    }
    prev = gs_prof_enter(GS_PROF_DRAW);
    draw_state(&st);
    gs_native->strip(v, 4, kick, &st);
    gs_prof_leave(prev);
    gs_prof.vertices += 2;
    gs_prof.prims += 2;
    gs.queue[0] = v[2];
    gs.queue[1] = v[3];
    gs.queue_n = 2;
}

/* a GS_CMD_PRIM's n words: PRIM written, each vertex's registers into the vertex as reg_write sets them, the
   primitive to the sink's kick once it has its vertices (the vertex queue left as the last XYZ2's kick leaves it);
   written one by one when the sink takes no kicks, or the primitive isn't a sprite, line or triangle that ends there */
static void prim_run(const uint32_t *w, uint32_t n)
{
    const uint32_t *end = w + n;
    GSVertex v[3];
    GSDrawState st;
    int k = 0, need, type, prev;

    reg_write(GS_PRIM, w[0]);
    type = (int)GS_BITS(gs.prim, 0, 3);
    need = type == GS_TRI ? 3 : type == GS_SPRITE || type == GS_LINE ? 2 : 0;
    if (gs_native == NULL || gs_native->kick == NULL || need == 0) {
        for (w++; w < end; w += 2) {
            uint32_t flags = *w++;

            if (flags & GS_V_RGBAQ) {
                reg_write(GS_RGBAQ, words64(w));
                w += 2;
            }
            if (flags & GS_V_ST) {
                reg_write(GS_ST, words64(w));
                w += 2;
            }
            if (flags & GS_V_UV) {
                reg_write(GS_UV, *w++);
            }
            reg_write(GS_XYZ2, words64(w));
        }
        return;
    }
    for (w++; w < end; w += 2) {
        uint32_t flags = *w++;

        if (flags & GS_V_RGBAQ) {
            gs.vtx.r = (uint8_t)w[0];
            gs.vtx.g = (uint8_t)(w[0] >> 8);
            gs.vtx.b = (uint8_t)(w[0] >> 16);
            gs.vtx.a = (uint8_t)(w[0] >> 24);
            gs.vtx.q = as_float(w[1]);
            w += 2;
        }
        if (flags & GS_V_ST) {
            gs.vtx.s = as_float(w[0]);
            gs.vtx.t = as_float(w[1]);
            w += 2;
        }
        if (flags & GS_V_UV) {
            gs.vtx.u = (uint16_t)(w[0] & 0x3FFF);
            gs.vtx.v = (uint16_t)((w[0] >> 16) & 0x3FFF);
            w++;
        }
        gs.vtx.x = w[0] & 0xFFFF;
        gs.vtx.y = w[0] >> 16;
        gs.vtx.z = w[1];
        if (k < 3) {
            v[k] = gs.vtx;
        }
        k++;
    }
    if (k != need) {
        host_fatal("gs: a primitive command of %d vertices for type %d", k, type);
    }
    gs_prof.vertices++;
    prev = gs_prof_enter(GS_PROF_DRAW);
    draw_state(&st);
    gs_native->kick(type, v, &st);
    gs_prof_leave(prev);
    gs_prof.prims++;
    memcpy(gs.queue, v, (size_t)need * sizeof v[0]);
    gs.queue_n = 0;
}

static void commands_run(const uint32_t *w, size_t n)
{
    while (n > 0) {
        uint32_t arg = w[0] & GS_CMD_ARG;

        if ((w[0] & GS_CMD_KIND) == GS_CMD_DATA) {
            commands_data((const uint8_t *)(w + 1), arg);
            w += 1 + arg;
            n -= 1 + arg;
        } else if ((w[0] & GS_CMD_KIND) == GS_CMD_REF) {
            commands_data(ref_data(w), arg);
            w += 3;
            n -= 3;
        } else if ((w[0] & GS_CMD_KIND) == GS_CMD_QUAD) {
            quad_run(w + 1);
            w += 1 + GS_QUAD_WORDS;
            n -= 1 + GS_QUAD_WORDS;
        } else if ((w[0] & GS_CMD_KIND) == GS_CMD_KEY) {
            if (gs_native != NULL && gs_native->key != NULL) {
                gs_native->key(w[1] | (uint64_t)w[2] << 32);
            }
            w += 3;
            n -= 3;
        } else if ((w[0] & GS_CMD_KIND) == GS_CMD_TEX) {
            if (gs_native != NULL && gs_native->tex != NULL) {
                gs_native->tex(w + 1, arg != 0 ? (const uint8_t *)(w + 1 + GS_TEX_WORDS) : NULL);
            }
            w += 1 + GS_TEX_WORDS + arg;
            n -= 1 + GS_TEX_WORDS + arg;
        } else if ((w[0] & GS_CMD_KIND) == GS_CMD_BIND) {
            if (gs_native != NULL && gs_native->bind != NULL) {
                gs_native->bind(w[1], w[2]);
            }
            w += 3;
            n -= 3;
        } else if ((w[0] & GS_CMD_KIND) == GS_CMD_PRIM) {
            prim_run(w + 1, arg);
            w += 1 + arg;
            n -= 1 + arg;
        } else {
            const uint32_t *r;

            for (r = w + 1; r < w + 1 + arg; r += 3) {
                reg_write((int)r[0], r[1] | (uint64_t)r[2] << 32);
            }
            w += 1 + arg;
            n -= 1 + arg;
        }
    }
}

static void commands_job(void *data, size_t n)
{
    int prev = gs_prof_enter(GS_PROF_PARSE);

    commands_run(data, n / 4);
    gs_prof_leave(prev);
}

#define COMMANDS_JOB_WORDS 16384 /* the words a job takes at most */
/* a GS_CMD_TEX whose texels are where its pointer says */
#define TEX_WHERE_IT_LIES(c) ((c)[0] == GS_CMD_TEX && ((c)[9] | (c)[10]) != 0)

/* a GS_CMD_TEX whose texels are where its pointer says, or carried in more words than a job takes, posted with them
   carried: in pieces of whole rows, each a GS_CMD_TEX of its own, as many rows as a job takes */
static void commands_tex_carried(const uint32_t *w)
{
    uint32_t psm = w[6] & 0xFF;
    int y = (int)(w[3] >> 16), rw = (int)(w[4] & 0xFFFF), rh = (int)(w[4] >> 16), rows;
    int bits = psm == GS_PSMT4 ? 4 : psm == GS_PSMT8 ? 8 : psm == GS_PSMCT16 || psm == GS_PSMCT16S ? 16 : 32;
    int row = (rw * bits + 7) / 8;
    const uint8_t *src = (w[0] & GS_CMD_ARG) != 0 ? (const uint8_t *)(w + 1 + GS_TEX_WORDS)
                                                  : (const uint8_t *)(uintptr_t)(w[9] | (uint64_t)w[10] << 32);
    uint32_t head[1 + GS_TEX_WORDS], cut;

    rows = row > 0 ? (int)((COMMANDS_JOB_WORDS - 1 - GS_TEX_WORDS) * 4 / (uint32_t)row) : rh;
    rows = rows < 1 ? 1 : rows;
    cut = rh > rows ? GS_TEX_CUT : 0;
    while (rh > 0) {
        int h = rh < rows ? rh : rows;
        uint32_t words = (uint32_t)(((size_t)row * (size_t)h + 3) / 4);

        memcpy(head, w, sizeof head);
        head[0] = GS_CMD_TEX | words;
        head[2] = w[2] | cut | (y == (int)(w[3] >> 16) ? 0 : GS_TEX_ON);
        head[3] = (w[3] & 0xFFFF) | (uint32_t)y << 16;
        head[4] = (uint32_t)rw | (uint32_t)h << 16;
        gs_pipe_post_two(commands_job, head, sizeof head, src, words * 4);
        src += (size_t)row * (size_t)h;
        y += h;
        rh -= h;
    }
}

void gs_commands(const uint32_t *w, size_t n)
{
    if (!gs_pipe_away()) {
        commands_run(w, n);
        return;
    }
    while (n > 0) {
        size_t k = 0;

        /* whole commands, as many as a job takes, to a REF or a GS_CMD_TEX with its texels where they lie (whose data
           the job can't leave where it is: the game may change it before the job runs) */
        while (k < n && (w[k] & GS_CMD_KIND) != GS_CMD_REF && !TEX_WHERE_IT_LIES(w + k)) {
            uint32_t kind = w[k] & GS_CMD_KIND;
            size_t len = kind == GS_CMD_QUAD  ? 1 + GS_QUAD_WORDS
                         : kind == GS_CMD_TEX ? 1 + GS_TEX_WORDS + (w[k] & GS_CMD_ARG)
                         : kind == GS_CMD_DATA || kind == GS_CMD_REG || kind == GS_CMD_PRIM ? 1 + (w[k] & GS_CMD_ARG)
                                                                                           : 3;

            if (k + len > COMMANDS_JOB_WORDS) {
                break;
            }
            k += len;
        }
        if (k > 0) {
            gs_pipe_post(commands_job, w, k * 4);
        } else if ((w[0] & GS_CMD_KIND) == GS_CMD_TEX) {
            commands_tex_carried(w);
            k = 1 + GS_TEX_WORDS + (w[0] & GS_CMD_ARG);
        } else {
            /* a REF's data, or a transfer's too big for one job: copied, in pieces of whole quadwords */
            int ref = (w[0] & GS_CMD_KIND) == GS_CMD_REF;
            uint32_t left = w[0] & GS_CMD_ARG;
            const uint32_t *d = ref ? (const uint32_t *)ref_data(w) : w + 1;

            while (left > 0) {
                uint32_t piece = left < COMMANDS_JOB_WORDS - 4 ? left : COMMANDS_JOB_WORDS - 4;
                uint32_t head = GS_CMD_DATA | piece;

                gs_pipe_post_two(commands_job, &head, 4, d, piece * 4);
                d += piece;
                left -= piece;
            }
            k = ref ? 3 : 1 + (w[0] & GS_CMD_ARG);
        }
        w += k;
        n -= k;
    }
}

/* ---- VIF1 ---- */

static struct {
    uint32_t cl, wl, mode, mask, row[4], col[4];
    uint32_t base, offset, tops, top, itops, itop, dbf;
    /* a command's data still to come */
    int direct_qw;      /* DIRECT/DIRECTHL quadwords */
    int words;          /* words still to take for the command below */
    uint32_t cmd, imm, num;
    uint32_t buf[4];    /* STMASK/STROW/STCOL's words */
    int nbuf;
    /* UNPACK */
    uint32_t unpack_addr, unpack_cycle, unpack_left;
    uint32_t ubits, ucomp;
    uint64_t uacc;
    int uacc_bits;
    uint32_t uvec[4];
    int ucount;
    /* MPG */
    uint32_t mpg_addr;
    /* DIRECT's quadword being gathered */
    uint32_t dq[4];
    int ndq;
} vif;

static uint32_t vif_bind_tex; /* the texture of a material's MARKs, until its palette's */

static void vu1_store(uint32_t qaddr, int field, uint32_t value)
{
    memcpy(&gs_vu1_data[((qaddr & 0x3FF) * 16) + field * 4], &value, 4);
}

/* one unpacked vector to VU1's data memory, under the mask and the mode: fields, the ones the format gives (the
   rest of a V2's or V3's are left as they are) */
static void unpack_write(const uint32_t *in, int fields, int filled)
{
    uint32_t qaddr = vif.unpack_addr;
    int cyc = (int)(vif.unpack_cycle < 4 ? vif.unpack_cycle : 3);
    int f;

    for (f = 0; f < 4; f++) {
        uint32_t m = (vif.cmd & 0x10) ? (vif.mask >> (cyc * 8 + f * 2)) & 3 : 0;
        uint32_t v;

        if (filled && m == 0) {
            m = 1; /* the filling write's vectors past CL take the row */
        }
        if (m == 0 && f >= fields) {
            continue;
        }
        switch (m) {
        case 0:
            v = in[f];
            if (vif.mode == 1) {
                v += vif.row[f];
            } else if (vif.mode == 2) {
                v += vif.row[f];
                vif.row[f] = v;
            }
            break;
        case 1:
            v = vif.row[f];
            break;
        case 2:
            v = vif.col[cyc];
            break;
        default:
            continue;
        }
        vu1_store(qaddr, f, v);
    }
}

/* the address of the next unpacked vector, after the write cycle's skips */
static void unpack_advance(void)
{
    vif.unpack_cycle++;
    if (vif.cl >= vif.wl) {
        if (vif.unpack_cycle == vif.wl) {
            vif.unpack_addr += vif.cl - vif.wl + 1;
            vif.unpack_cycle = 0;
        } else {
            vif.unpack_addr++;
        }
    } else {
        vif.unpack_addr++;
        if (vif.unpack_cycle == vif.wl) {
            vif.unpack_cycle = 0;
        }
    }
}

/* the vectors the filling write makes without data, before the next one that takes some */
static void unpack_fill(void)
{
    static const uint32_t zero[4];

    while (vif.cl < vif.wl && vif.unpack_left > 0 && vif.unpack_cycle >= vif.cl) {
        unpack_write(zero, 4, 1);
        unpack_advance();
        vif.unpack_left--;
    }
}

/* one vector's elements, sign or zero extended, as UNPACK's format says */
static void unpack_vector(const uint32_t *e)
{
    uint32_t v[4];
    int i;
    int fields = (int)vif.ucomp;

    if (vif.ubits == 5) { /* V4-5: RGBA 5551 */
        uint32_t c = e[0];

        v[0] = (c & 0x1F) << 3;
        v[1] = ((c >> 5) & 0x1F) << 3;
        v[2] = ((c >> 10) & 0x1F) << 3;
        v[3] = ((c >> 15) & 1) << 7;
        fields = 4;
    } else {
        for (i = 0; i < 4; i++) {
            uint32_t x = e[i < (int)vif.ucomp ? i : 0];

            if (vif.ubits < 32 && !(vif.imm & 0x4000)) { /* signed */
                uint32_t sign = 1u << (vif.ubits - 1);

                x = (x ^ sign) - sign;
            }
            v[i] = x;
        }
        if (vif.ucomp == 1) { /* V1: x in all four */
            fields = 4;
        }
    }
    unpack_write(v, fields, 0);
    unpack_advance();
    vif.unpack_left--;
    unpack_fill();
}

/* one word of UNPACK's data */
static void unpack_word(uint32_t w)
{
    int elem_bits = vif.ubits == 5 ? 16 : (int)vif.ubits;
    int per_vec = vif.ubits == 5 ? 1 : (int)vif.ucomp;

    vif.uacc |= (uint64_t)w << vif.uacc_bits;
    vif.uacc_bits += 32;
    while (vif.uacc_bits >= elem_bits && vif.unpack_left > 0) {
        uint32_t e = elem_bits == 32 ? (uint32_t)vif.uacc : (uint32_t)(vif.uacc & ((1u << elem_bits) - 1));

        vif.uacc >>= elem_bits;
        vif.uacc_bits -= elem_bits;
        vif.uvec[vif.ucount++] = e;
        if (vif.ucount == per_vec) {
            vif.ucount = 0;
            unpack_vector(vif.uvec);
        }
    }
}

/* UNPACK V4-32 without the mask or the row (the game's only UNPACK, in flps2dma.c and flps2shader.c): its whole
   vectors here copied as they are, a run of WL at a time, the cycle's skip after each run; the words returned */
static int unpack_v4_32(const uint32_t *w, int n)
{
    uint32_t vectors = (uint32_t)n / 4, done = 0;

    if (vectors > vif.unpack_left) {
        vectors = vif.unpack_left;
    }
    while (done < vectors) {
        uint32_t run = vif.wl - vif.unpack_cycle, at = vif.unpack_addr & 0x3FF;

        run = run < vectors - done ? run : vectors - done;
        run = run < 0x400 - at ? run : 0x400 - at; /* (the rest after the wrap, the next time round) */
        memcpy(&gs_vu1_data[at * 16], w + done * 4, run * 16);
        done += run;
        vif.unpack_addr += run;
        vif.unpack_cycle += run;
        if (vif.unpack_cycle == vif.wl) {
            vif.unpack_addr += vif.cl - vif.wl;
            vif.unpack_cycle = 0;
        }
    }
    if (vectors > 0) {
        memcpy(vif.uvec, w + (vectors - 1) * 4, sizeof vif.uvec); /* (as the word at a time leaves it, a saved state's) */
    }
    vif.unpack_left -= vectors;
    return (int)vectors * 4;
}

static void vif_mscal(uint32_t addr)
{
    vif.top = vif.tops;
    vif.itop = vif.itops;
    vif.dbf ^= 1;
    vif.tops = vif.dbf ? vif.base + vif.offset : vif.base;
    {
        int prev = gs_prof_enter(GS_PROF_VU1);

        gs_prof.mscal++;
        gs_vu1_run(addr, vif.top, vif.itop);
        gs_prof_leave(prev);
    }
}

/* the words a command takes after it */
static int vif_command(uint32_t code)
{
    uint32_t cmd = (code >> 24) & 0x7F;
    uint32_t num = (code >> 16) & 0xFF;
    uint32_t imm = code & 0xFFFF;

    vif.cmd = cmd;
    vif.imm = imm;
    vif.num = num;
    if (cmd >= 0x60) { /* UNPACK */
        uint32_t vn = (cmd >> 2) & 3, vl = cmd & 3;
        uint32_t n = num ? num : 256;
        uint32_t reads;
        static const uint32_t bits[4] = { 32, 16, 8, 5 };

        vif.ucomp = vn + 1;
        vif.ubits = bits[vl];
        vif.unpack_addr = (imm & 0x3FF) + ((imm & 0x8000) ? vif.tops : 0);
        vif.unpack_cycle = 0;
        vif.unpack_left = n;
        vif.uacc = 0;
        vif.uacc_bits = 0;
        vif.ucount = 0;
        if (vif.cl >= vif.wl || vif.wl == 0) {
            reads = n;
        } else {
            reads = n / vif.wl * vif.cl + (n % vif.wl < vif.cl ? n % vif.wl : vif.cl);
        }
        if (vif.ubits == 5) {
            return (int)((reads * 16 + 31) / 32);
        }
        return (int)((reads * vif.ucomp * vif.ubits + 31) / 32);
    }
    switch (cmd) {
    case 0x07: /* MARK: a clay material's texture and palette for the native renderer (GS_VIF_BIND_TEX) */
        if (gs_native != NULL && num == GS_VIF_BIND_TEX) {
            vif_bind_tex = imm;
        } else if (gs_native != NULL && num == GS_VIF_BIND_PAL) {
            uint32_t bind[3] = { GS_CMD_BIND, vif_bind_tex, imm };

            gs_commands(bind, 3);
        }
        return 0;
    case 0x00: /* NOP */
    case 0x06: /* MSKPATH3 */
    case 0x10: /* FLUSHE */
    case 0x11: /* FLUSH */
    case 0x13: /* FLUSHA */
        return 0;
    case 0x01: /* STCYCL */
        vif.cl = imm & 0xFF;
        vif.wl = imm >> 8;
        return 0;
    case 0x02: /* OFFSET */
        vif.offset = imm & 0x3FF;
        vif.dbf = 0;
        vif.tops = vif.base;
        return 0;
    case 0x03: /* BASE */
        vif.base = imm & 0x3FF;
        return 0;
    case 0x04: /* ITOP */
        vif.itops = imm & 0x3FF;
        return 0;
    case 0x05: /* STMOD */
        vif.mode = imm & 3;
        return 0;
    case 0x14: /* MSCAL */
    case 0x15: /* MSCALF */
        vif_mscal(imm);
        return 0;
    case 0x17: /* MSCNT: the program goes on where it stopped */
        vif_mscal(0xFFFFFFFF);
        return 0;
    case 0x20: /* STMASK */
        return 1;
    case 0x30: /* STROW */
    case 0x31: /* STCOL */
        return 4;
    case 0x4A: /* MPG */
        vif.mpg_addr = imm * 8;
        return (int)((num ? num : 256) * 2);
    case 0x50: /* DIRECT */
    case 0x51: /* DIRECTHL */
        vif.direct_qw = imm ? (int)imm : 65536;
        vif.ndq = 0;
        return 0;
    }
    host_log("gs: VIF1 command 0x%02X unknown", cmd);
    return -1;
}

/* VIF1's words: commands and their data */
static int vif_words(const uint32_t *w, int n)
{
    while (n > 0) {
        if (vif.direct_qw > 0 && vif.ndq == 0 && n >= 4) {
            /* whole quadwords: to the GIF as they are */
            int k = n / 4 < vif.direct_qw ? n / 4 : vif.direct_qw;

            gs_gif(w, k);
            w += 4 * k;
            n -= 4 * k;
            vif.direct_qw -= k;
            continue;
        }
        if (vif.direct_qw > 0) {
            vif.dq[vif.ndq++] = *w++;
            n--;
            if (vif.ndq == 4) {
                gs_gif(vif.dq, 1);
                vif.ndq = 0;
                vif.direct_qw--;
            }
            continue;
        }
        if (vif.words > 0 && vif.cmd >= 0x60) {
            /* UNPACK's data, as much as is here */
            int k = n < vif.words ? n : vif.words;
            int prev = gs_prof_enter(GS_PROF_UNPACK);

            gs_prof.unpack_words += (uint32_t)k;
            n -= k;
            vif.words -= k;
            if (vif.cmd == 0x6C && vif.mode == 0 && vif.cl >= vif.wl && vif.wl > 0 && vif.uacc_bits == 0 &&
                vif.ucount == 0) {
                int j = unpack_v4_32(w, k);

                w += j;
                k -= j;
            }
            while (k-- > 0) {
                unpack_word(*w++);
            }
            gs_prof_leave(prev);
            continue;
        }
        if (vif.words > 0) {
            uint32_t x = *w++;

            n--;
            vif.words--;
            if (vif.cmd >= 0x60) {
                unpack_word(x);
            } else if (vif.cmd == 0x4A) {
                memcpy(&gs_vu1_code[vif.mpg_addr & 0x3FFC], &x, 4);
                gs_vu1_code_dirty = 1;
                vif.mpg_addr += 4;
            } else {
                vif.buf[vif.nbuf++] = x;
                if (vif.words == 0) {
                    if (vif.cmd == 0x20) {
                        vif.mask = vif.buf[0];
                    } else if (vif.cmd == 0x30) {
                        memcpy(vif.row, vif.buf, sizeof vif.row);
                    } else {
                        memcpy(vif.col, vif.buf, sizeof vif.col);
                    }
                }
            }
            continue;
        }
        vif.nbuf = 0;
        vif.words = vif_command(*w++);
        n--;
        if (vif.words < 0) {
            vif.words = 0;
            return -1;
        }
        if (vif.cmd >= 0x60 && vif.words == 0) {
            unpack_fill();
        }
    }
    return 0;
}

/* ---- DMA ---- */

static const uint32_t *dma_ptr(uint32_t addr)
{
    return (const uint32_t *)(uintptr_t)(addr & 0x0FFFFFF0);
}

int (*gs_vif1_walk)(const uint32_t *w, int n);

/* VIF1's n words at w: to VIF1, or walked on the host */
static int vif1(const uint32_t *w, int n)
{
    return gs_vif1_walk != NULL && gs_native != NULL ? gs_vif1_walk(w, n) : vif_words(w, n);
}

/* the qwc quadwords at p to the channel */
static int dma_out(int channel, const uint32_t *p, int qwc)
{
    if (qwc == 0) {
        return 0;
    }
    if (channel == 2) {
        gs_gif(p, qwc);
        return 0;
    }
    return vif1(p, qwc * 4);
}

static void dma_chain(int channel, const void *tagp, int tte, int tie)
{
    const uint32_t *tag = tagp;
    const uint32_t *stack[2];
    int sp = 0;
    int guard;

    for (guard = 0; guard < 1000000; guard++) {
        uint32_t qwc = tag[0] & 0xFFFF;
        uint32_t id = (tag[0] >> 28) & 7;
        uint32_t irq = tag[0] >> 31;
        const uint32_t *data = tag + 4;
        const uint32_t *next = NULL;
        int end = 0;

        gs_dma_last_tag = tag[0];
        gs_prof.tags++;
        if (tte && channel == 1 && tag[2] == GS_MARK && gs_mark != NULL) {
            gs_mark(tag[3]);
        } else if (tte && channel == 1 && !gs_sends_off && vif1(tag + 2, 2) < 0) {
            return;
        }
        switch (id) {
        case 0: /* refe */
            data = dma_ptr(tag[1]);
            end = 1;
            break;
        case 1: /* cnt */
            next = tag + 4 + qwc * 4;
            break;
        case 2: /* next */
            next = dma_ptr(tag[1]);
            break;
        case 3: /* ref */
        case 4: /* refs */
            data = dma_ptr(tag[1]);
            next = tag + 4;
            break;
        case 5: /* call */
            if (sp == 2) {
                host_log("gs: DMA call stack overflow");
                return;
            }
            stack[sp++] = tag + 4 + qwc * 4;
            next = dma_ptr(tag[1]);
            break;
        case 6: /* ret */
            if (sp > 0) {
                next = stack[--sp];
            } else {
                end = 1;
            }
            break;
        default: /* end */
            end = 1;
            break;
        }
        if (!gs_sends_off && dma_out(channel, data, (int)qwc) < 0) {
            return;
        }
        if (id == 5 && channel == 1 && !gs_sends_off && gs_vif1_walk != NULL && gs_native != NULL &&
            native_clay_chain(next)) { /* (as native_direct.c's, for CFJ_CLAY_WALK) */
            next = stack[--sp];
        }
        if (end || (irq && tie)) {
            /* an IRQ tag stops the chain when the channel interrupts on tags: the queues' packets all do */
            return;
        }
        tag = next;
    }
    host_log("gs: DMA chain runs on and on");
}

void gs_dma_chain(int channel, const void *tagp, int tte, int tie)
{
    int prev = gs_prof_enter(GS_PROF_PARSE);

    gs_prof.chains++;
    dma_chain(channel, tagp, tte, tie);
    gs_prof_leave(prev);
}

static void reset(void *arg)
{
    (void)arg;
    gs_draw_flush();
    memset(&gs, 0, sizeof gs);
    memset(&gif, 0, sizeof gif);
    gs.prmodecont = 1;
}

void gs_reset(void)
{
    if (gs_pipe_away()) {
        gs_pipe_call(reset, NULL);
    } else {
        reset(NULL);
    }
    memset(&vif, 0, sizeof vif);
    memset(&gif_sent, 0, sizeof gif_sent);
    gif_finish = 0;
}

void gs_dma_normal(int channel, const void *p, int qwc)
{
    dma_out(channel, p, qwc);
}

/* The GS side has nothing in the state: not its memory, registers, the GIF's or VIF1's places, VU1's code or the
   read-back's place. At a save the frame's packets have all been sent; a frame sets the registers it draws with
   before it draws, and its first clay sends VU1 its programs (NowVu1Code starts each frame at -1). What a load
   leaves here is what the frames after it left, which the re-runs' sends write over. After a load every cache of
   the memory is out of date. VU1's data memory and registers: what a frame's programs send the GS comes from what
   the frame unpacks, the matrices and vertices, and none of what they leave reaches a triangle drawn or a GS
   register (NATIVE.md 4) */
void gs_state(void)
{
    vu1_run_state();
    state_on_load(clut_loaded);
    state_before(gs_pipe_drain);
    gpu_gs_state();
}
