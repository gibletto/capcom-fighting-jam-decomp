/* sfd_dec.c  A Sofdec movie taken apart with pl_mpeg's demuxer (port/ext/pl_mpeg) and its video decoded with
   pl_mpeg's MPEG-1 decoder. The file is read a chunk at a time as the demuxer wants it. Video packets go to the
   decoder's buffer. The sound (stream 0xC0, an ADX file) is taken apart by a demuxer of its own over the same file,
   outside the state as the streams are (sfd_audio_open), and read by adx_play.c through sfd_audio_read: what the
   sound has read never changes the decoder's state. Every step is integer and follows the frames the game asks for,
   never the host's clock. */
#define PL_MPEG_IMPLEMENTATION
#define PLM_NO_STDIO
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

#include "sfd_dec.h"
#include "state.h"

/* The decoder's memory, from an arena of its own in the state, so that a load puts back a movie as it played: its
   blocks, first fit, each after a header of its size and whether it's free (blocks run from the arena's start to
   top). The movies are 320 by 512 at the most: 3 frames, the two buffers and the sound's take under 1.5 MB */
#define ARENA_SIZE (3u << 20)
#define ARENA_ALIGN 16

typedef struct {
    uint32_t size; /* the block's bytes after the header */
    uint32_t free;
    uint32_t pad[2];
} BLOCK;

static unsigned char arena[ARENA_SIZE] __attribute__((aligned(ARENA_ALIGN)));
static uint32_t arena_top;

static void *arena_alloc(size_t n)
{
    uint32_t at = 0, want = (uint32_t)((n + ARENA_ALIGN - 1) & ~(size_t)(ARENA_ALIGN - 1));
    BLOCK *b;

    if (n > ARENA_SIZE) {
        return NULL;
    }
    for (; at < arena_top; at += sizeof(BLOCK) + b->size) {
        b = (BLOCK *)(arena + at);
        if (b->free && b->size >= want) {
            if (b->size >= want + sizeof(BLOCK) + ARENA_ALIGN) {
                BLOCK *rest = (BLOCK *)(arena + at + sizeof(BLOCK) + want);

                rest->size = b->size - want - (uint32_t)sizeof(BLOCK);
                rest->free = 1;
                b->size = want;
            }
            b->free = 0;
            return b + 1;
        }
    }
    if (ARENA_SIZE - arena_top < sizeof(BLOCK) + want) {
        return NULL;
    }
    b = (BLOCK *)(arena + arena_top);
    b->size = want;
    b->free = 0;
    arena_top += (uint32_t)sizeof(BLOCK) + want;
    return b + 1;
}

/* the free blocks after one joined to it; the last given back to the top */
static void arena_join(BLOCK *b)
{
    for (;;) {
        unsigned char *next = (unsigned char *)(b + 1) + b->size;

        if (next == arena + arena_top) {
            if (b->free) {
                arena_top = (uint32_t)((unsigned char *)b - arena);
            }
            return;
        }
        if (!((BLOCK *)next)->free) {
            return;
        }
        b->size += (uint32_t)sizeof(BLOCK) + ((BLOCK *)next)->size;
    }
}

static void arena_free(void *p)
{
    BLOCK *b;
    uint32_t at = 0;

    if (p == NULL) {
        return;
    }
    ((BLOCK *)p - 1)->free = 1;
    /* each free block joined to the free ones after it, from the start, so that the top comes down */
    while (at < arena_top) {
        b = (BLOCK *)(arena + at);
        if (b->free) {
            arena_join(b);
            if (at >= arena_top) {
                return;
            }
        }
        at += (uint32_t)sizeof(BLOCK) + b->size;
    }
}

static void *arena_realloc(void *p, size_t n)
{
    BLOCK *b;
    void *q;

    if (p == NULL) {
        return arena_alloc(n);
    }
    b = (BLOCK *)p - 1;
    if (n <= b->size) {
        return p;
    }
    q = arena_alloc(n);
    if (q != NULL) {
        memcpy(q, p, b->size);
        arena_free(p);
    }
    return q;
}

/* the sound's demuxer is the host's, outside the arena (and the state): made while outside is set, and told apart
   by its address when freed */
static int outside;

static int in_arena(const void *p)
{
    return (const unsigned char *)p >= arena && (const unsigned char *)p < arena + ARENA_SIZE;
}

static void *any_alloc(size_t n)
{
    return outside ? malloc(n) : arena_alloc(n);
}

static void any_free(void *p)
{
    if (p != NULL && !in_arena(p)) {
        free(p);
    } else {
        arena_free(p);
    }
}

static void *any_realloc(void *p, size_t n)
{
    return p != NULL && !in_arena(p) ? realloc(p, n) : p == NULL && outside ? malloc(n) : arena_realloc(p, n);
}

#define PLM_MALLOC(sz) any_alloc(sz)
#define PLM_FREE(p) any_free(p)
#define PLM_REALLOC(p, sz) any_realloc(p, sz)
#include "pl_mpeg.h"

void sfd_dec_state(void)
{
    state_add_zone(arena, sizeof arena, "movie decoder", 0);
    state_add(&arena_top, sizeof arena_top, "movie decoder's top");
}

#define CHUNK 0x10000
#define AUDIO_STREAM 0xC0
#define AUDIO_KEEP 0x10000 /* bytes kept below the sound's last read before they're dropped */

/* the file, as a demuxer reads it */
typedef struct {
    SFD_READ read;
    void *user;
    uint32_t size, pos; /* the source's, and the next byte to read */
} SRC;

struct SFD_DEC {
    SRC src;
    plm_buffer_t *in; /* the file's bytes, for the demuxer */
    plm_demux_t *demux;
    plm_buffer_t *vbuf; /* the video's, for the decoder */
    plm_video_t *video;
    plm_frame_t *frame; /* the last decoded */
    int ended;          /* the demuxer's at the file's end */
    void (*sound)(void *user, const uint8_t *p, uint32_t n); /* takes the sound's packets (NULL: they're dropped) */
    void *sound_user;
};

struct SFD_AUDIO {
    SRC src;
    plm_buffer_t *in;
    plm_demux_t *demux;
    int ended;
    uint8_t *audio; /* the ADX file's bytes from audio_base */
    uint32_t audio_base, audio_len, audio_cap;
};

static void load_in(plm_buffer_t *buf, void *user)
{
    SRC *d = user;
    uint8_t chunk[CHUNK];
    uint32_t want = d->size - d->pos < CHUNK ? d->size - d->pos : CHUNK;
    int got = want ? d->read(d->user, d->pos, chunk, want) : 0;

    if (got <= 0) {
        plm_buffer_signal_end(buf);
        return;
    }
    d->pos += (uint32_t)got;
    plm_buffer_write(buf, chunk, (size_t)got);
    if (d->pos >= d->size) {
        plm_buffer_signal_end(buf);
    }
}

static void audio_put(SFD_AUDIO *d, const uint8_t *p, uint32_t n)
{
    if (d->audio_len + n > d->audio_cap) {
        uint32_t cap = d->audio_cap ? d->audio_cap * 2 : 0x20000;
        uint8_t *a;

        while (cap < d->audio_len + n) {
            cap *= 2;
        }
        a = realloc(d->audio, cap);
        if (a == NULL) {
            return;
        }
        d->audio = a;
        d->audio_cap = cap;
    }
    memcpy(d->audio + d->audio_len, p, n);
    d->audio_len += n;
}

/* the next packet into its buffer: its stream, or -1 at the end */
static int demux_one(SFD_DEC *d)
{
    plm_packet_t *p;

    if (d->ended) {
        return -1;
    }
    p = plm_demux_decode(d->demux);
    if (p == NULL) {
        d->ended = 1;
        plm_buffer_signal_end(d->vbuf);
        return -1;
    }
    if (p->type == PLM_DEMUX_PACKET_VIDEO_1) {
        plm_buffer_write(d->vbuf, p->data, p->length);
    } else if (p->type == AUDIO_STREAM && d->sound != NULL) {
        d->sound(d->sound_user, p->data, (uint32_t)p->length);
    }
    return p->type;
}

int sfd_dec_demux(SFD_DEC *d)
{
    return demux_one(d);
}

static void load_video(plm_buffer_t *buf, void *user)
{
    SFD_DEC *d = user;
    int t;

    do {
        t = demux_one(d);
    } while (t != -1 && t != PLM_DEMUX_PACKET_VIDEO_1);
    if (t == -1) {
        /* (again: the buffer takes its end from its length now, and sfd_dec_demux may have come to the file's before) */
        plm_buffer_signal_end(buf);
    }
}

static SFD_DEC *dec_open(SFD_READ read, void *user, uint32_t size,
                         void (*sound)(void *user, const uint8_t *p, uint32_t n), void *sound_user)
{
    SFD_DEC *d = any_alloc(sizeof *d);

    if (d == NULL) {
        return NULL;
    }
    memset(d, 0, sizeof *d);
    d->src.read = read;
    d->src.user = user;
    d->src.size = size;
    d->sound = sound;
    d->sound_user = sound_user;
    d->in = plm_buffer_create_with_capacity(CHUNK * 2);
    plm_buffer_set_load_callback(d->in, load_in, &d->src);
    d->demux = plm_demux_create(d->in, 0);
    d->vbuf = plm_buffer_create_with_capacity(CHUNK * 4);
    plm_buffer_set_load_callback(d->vbuf, load_video, d);
    d->video = plm_video_create_with_buffer(d->vbuf, 0);
    if (!plm_demux_has_headers(d->demux) || !plm_video_has_header(d->video)) {
        sfd_dec_close(d);
        return NULL;
    }
    return d;
}

SFD_DEC *sfd_dec_open(SFD_READ read, void *user, uint32_t size)
{
    return dec_open(read, user, size, NULL, NULL);
}

SFD_DEC *sfd_dec_open_host(SFD_READ read, void *user, uint32_t size,
                           void (*sound)(void *user, const uint8_t *p, uint32_t n), void *sound_user)
{
    SFD_DEC *d;

    outside = 1;
    d = dec_open(read, user, size, sound, sound_user);
    outside = 0;
    return d;
}

void sfd_dec_close(SFD_DEC *d)
{
    if (d == NULL) {
        return;
    }
    plm_video_destroy(d->video);
    plm_buffer_destroy(d->vbuf);
    plm_demux_destroy(d->demux);
    plm_buffer_destroy(d->in);
    any_free(d);
}

void sfd_dec_info(const SFD_DEC *d, int *w, int *h, uint32_t *rate_num, uint32_t *rate_den)
{
    /* MPEG-1's frame rates as fractions (pl_mpeg gives them as doubles) */
    static const uint32_t rates[][2] = {
        { 24000, 1001 }, { 24, 1 }, { 25, 1 }, { 30000, 1001 }, { 30, 1 }, { 50, 1 }, { 60000, 1001 }, { 60, 1 },
    };
    double fr = plm_video_get_framerate(d->video);
    size_t i;

    *w = plm_video_get_width(d->video);
    *h = plm_video_get_height(d->video);
    *rate_num = 30000;
    *rate_den = 1001;
    for (i = 0; i < sizeof rates / sizeof rates[0]; i++) {
        double r = (double)rates[i][0] / rates[i][1];

        if (fr > r - 0.001 && fr < r + 0.001) {
            *rate_num = rates[i][0];
            *rate_den = rates[i][1];
        }
    }
}

int sfd_dec_next(SFD_DEC *d)
{
    return sfd_dec_part(d, 1, 1);
}

int sfd_dec_part(SFD_DEC *d, int share, int of)
{
    plm_frame_t *f = plm_video_decode_part(d->video, share, of);

    if (f == NULL) {
        return plm_video_has_part(d->video) ? -1 : 0;
    }
    d->frame = f;
    return 1;
}

static inline uint32_t clamp8(int v)
{
    return v < 0 ? 0u : v > 255 ? 255u : (uint32_t)v;
}

#if defined(__ARM_NEON)
/* (a * c) >> 16 in each lane, a and c 16-bit */
static inline int16x8_t mul_hi(int16x8_t a, int16_t c)
{
    return vcombine_s16(vshrn_n_s32(vmull_n_s16(vget_low_s16(a), c), 16),
                        vshrn_n_s32(vmull_n_s16(vget_high_s16(a), c), 16));
}

/* a byte less k, signed, in each of 8 lanes */
static inline int16x8_t less(uint8x8_t v, uint8_t k)
{
    return vreinterpretq_s16_u16(vsubl_u8(v, vdup_n_u8(k)));
}

/* 16 pixels of a row, as the loop below makes them: each constant over 16 bits split into a multiple of 65536,
   added whole, and a 16-bit rest, which gives the same values */
static inline void row16(uint32_t *o, const uint8_t *yr, const uint8_t *crr, const uint8_t *cbr)
{
    int16x8_t cr = less(vld1_u8(crr), 128), cb = less(vld1_u8(cbr), 128);
    int16x8_t r = vaddq_s16(vshlq_n_s16(cr, 1), mul_hi(cr, -26475)); /* (cr * 104597) >> 16 */
    int16x8_t b = vaddq_s16(vshlq_n_s16(cb, 1), mul_hi(cb, 1129));   /* (cb * 132201) >> 16 */
    int16x8_t g = vaddq_s16(cr, vcombine_s16(                        /* (cb * 25674 + cr * 53278) >> 16 */
        vshrn_n_s32(vmlsl_n_s16(vmull_n_s16(vget_low_s16(cb), 25674), vget_low_s16(cr), 12258), 16),
        vshrn_n_s32(vmlsl_n_s16(vmull_n_s16(vget_high_s16(cb), 25674), vget_high_s16(cr), 12258), 16)));
    int16x8x2_t r2 = vzipq_s16(r, r), g2 = vzipq_s16(g, g), b2 = vzipq_s16(b, b); /* a pair's chroma each */
    uint8x16_t y = vld1q_u8(yr);
    int16x8_t y0 = less(vget_low_u8(y), 16), y1 = less(vget_high_u8(y), 16);
    uint8x16x4_t px;

    y0 = vaddq_s16(y0, mul_hi(y0, 10773)); /* ((y - 16) * 76309) >> 16 */
    y1 = vaddq_s16(y1, mul_hi(y1, 10773));
    px.val[0] = vcombine_u8(vqmovun_s16(vaddq_s16(y0, r2.val[0])), vqmovun_s16(vaddq_s16(y1, r2.val[1])));
    px.val[1] = vcombine_u8(vqmovun_s16(vsubq_s16(y0, g2.val[0])), vqmovun_s16(vsubq_s16(y1, g2.val[1])));
    px.val[2] = vcombine_u8(vqmovun_s16(vaddq_s16(y0, b2.val[0])), vqmovun_s16(vaddq_s16(y1, b2.val[1])));
    px.val[3] = vdupq_n_u8(0x80);
    vst4q_u8((uint8_t *)o, px);
}
#endif

/* cols (16 at most) of a row's pixels, from its luma and its chroma's rows */
static inline void row_px(uint32_t *o, const uint8_t *yr, const uint8_t *crr, const uint8_t *cbr, int cols)
{
    int x;

#if defined(__ARM_NEON)
    if (cols == 16) {
        row16(o, yr, crr, cbr);
        return;
    }
#endif
    for (x = 0; x < cols; x += 2) {
        /* BT.601, as pl_mpeg's own conversion: a pair of pixels shares its chroma */
        int cr = crr[x >> 1] - 128, cb = cbr[x >> 1] - 128;
        int r = (cr * 104597) >> 16, g = (cb * 25674 + cr * 53278) >> 16, b = (cb * 132201) >> 16;
        int yy = ((yr[x] - 16) * 76309) >> 16;

        o[x] = clamp8(yy + r) | clamp8(yy - g) << 8 | clamp8(yy + b) << 16 | 0x80u << 24;
        if (x + 1 < cols) {
            yy = ((yr[x + 1] - 16) * 76309) >> 16;
            o[x + 1] = clamp8(yy + r) | clamp8(yy - g) << 8 | clamp8(yy + b) << 16 | 0x80u << 24;
        }
    }
}

void sfd_dec_blocks(const SFD_DEC *d, uint32_t *out, int w, int h)
{
    const plm_frame_t *f = d->frame;
    int fw, fh, bx, by, y;

    if (f == NULL || (int)f->width < w || (int)f->height < h) {
        memset(out, 0, (size_t)w * h * 4); /* (what no frame's pixel covers) */
    }
    if (f == NULL) {
        return;
    }
    fw = (int)f->width;
    fh = (int)f->height;
    for (bx = 0; bx < w / 16; bx++) {
        int cols = fw - bx * 16 < 16 ? fw - bx * 16 : 16;

        for (by = 0; by < h / 16; by++) {
            uint32_t *blk = out + ((size_t)bx * (h / 16) + by) * 256;

            for (y = 0; y < 16 && cols > 0; y++) {
                int py = by * 16 + y;
                const uint8_t *yr, *crr, *cbr;
                uint32_t *o = blk + y * 16;

                if (py >= fh) {
                    break;
                }
                yr = f->y.data + (size_t)py * f->y.width + bx * 16;
                crr = f->cr.data + (size_t)(py >> 1) * f->cr.width + bx * 8;
                cbr = f->cb.data + (size_t)(py >> 1) * f->cb.width + bx * 8;
                row_px(o, yr, crr, cbr, cols);
            }
        }
    }
}

void sfd_dec_rows(const SFD_DEC *d, uint32_t *out, int w, int h, int pad)
{
    const plm_frame_t *f = d->frame;
    int fw = f != NULL ? (int)f->width : 0, fh = f != NULL ? (int)f->height : 0, row = w + pad, x, y;

    fw = fw < w ? fw : w;
    for (y = 0; y < h; y++) {
        uint32_t *o = out + (size_t)y * (size_t)row;

        if (y >= fh) {
            memset(o, 0, (size_t)row * 4);
            continue;
        }
        for (x = 0; x < fw; x += 16) {
            row_px(o + x, f->y.data + (size_t)y * f->y.width + x, f->cr.data + (size_t)(y >> 1) * f->cr.width + x / 2,
                   f->cb.data + (size_t)(y >> 1) * f->cb.width + x / 2, fw - x < 16 ? fw - x : 16);
        }
        for (x = fw; x < w; x++) {
            o[x] = 0;
        }
        for (x = w; x < row; x++) {
            o[x] = o[w - 1];
        }
    }
    for (y = h; y < h + pad; y++) {
        memcpy(out + (size_t)y * (size_t)row, out + (size_t)(h - 1) * (size_t)row, (size_t)row * 4);
    }
}

SFD_AUDIO *sfd_audio_open(SFD_READ read, void *user, uint32_t size)
{
    SFD_AUDIO *a = calloc(1, sizeof *a);

    if (a == NULL) {
        return NULL;
    }
    a->src.read = read;
    a->src.user = user;
    a->src.size = size;
    outside = 1;
    a->in = plm_buffer_create_with_capacity(CHUNK * 2);
    plm_buffer_set_load_callback(a->in, load_in, &a->src);
    a->demux = plm_demux_create(a->in, 0);
    outside = 0;
    return a;
}

void sfd_audio_close(SFD_AUDIO *a)
{
    if (a == NULL) {
        return;
    }
    plm_demux_destroy(a->demux);
    plm_buffer_destroy(a->in);
    free(a->audio);
    free(a);
}

/* the next packet, kept if it's the sound's: its stream, or -1 at the end */
static int audio_one(SFD_AUDIO *a)
{
    plm_packet_t *p;

    if (a->ended) {
        return -1;
    }
    outside = 1;
    p = plm_demux_decode(a->demux);
    outside = 0;
    if (p == NULL) {
        a->ended = 1;
        return -1;
    }
    if (p->type == AUDIO_STREAM) {
        audio_put(a, p->data, (uint32_t)p->length);
    }
    return p->type;
}

int sfd_audio_read(void *audio, uint32_t ofst, void *buf, uint32_t size)
{
    SFD_AUDIO *d = audio;
    uint32_t have;

    if (ofst < d->audio_base) {
        return -1; /* dropped: the sound reads forward only */
    }
    while (d->audio_base + d->audio_len < ofst + size && audio_one(d) != -1) {
    }
    /* what's well below this read is done with */
    if (ofst - d->audio_base > AUDIO_KEEP * 2) {
        uint32_t drop = ofst - d->audio_base - AUDIO_KEEP;

        memmove(d->audio, d->audio + drop, d->audio_len - drop);
        d->audio_len -= drop;
        d->audio_base += drop;
    }
    if (ofst >= d->audio_base + d->audio_len) {
        return 0;
    }
    have = d->audio_base + d->audio_len - ofst;
    if (have > size) {
        have = size;
    }
    memcpy(buf, d->audio + (ofst - d->audio_base), have);
    return (int)have;
}
