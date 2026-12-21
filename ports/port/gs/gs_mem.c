/* The GS's local memory: 4 MB of 8 KB pages of 32 blocks, each format laying its pixels out in its own order. */
#include <string.h>

#include "gs.h"

uint8_t gs_mem[GS_MEM_SIZE] __attribute__((aligned(16)));

/* the blocks' order in a page: 32-bit formats 8 across and 4 down, 16-bit and 4-bit 4 across and 8 down */
static const uint8_t block32[4][8] = {
    { 0, 1, 4, 5, 16, 17, 20, 21 },
    { 2, 3, 6, 7, 18, 19, 22, 23 },
    { 8, 9, 12, 13, 24, 25, 28, 29 },
    { 10, 11, 14, 15, 26, 27, 30, 31 },
};
static const uint8_t block32z[4][8] = {
    { 24, 25, 28, 29, 8, 9, 12, 13 },
    { 26, 27, 30, 31, 10, 11, 14, 15 },
    { 16, 17, 20, 21, 0, 1, 4, 5 },
    { 18, 19, 22, 23, 2, 3, 6, 7 },
};
static const uint8_t block16[8][4] = {
    { 0, 2, 8, 10 }, { 1, 3, 9, 11 }, { 4, 6, 12, 14 }, { 5, 7, 13, 15 },
    { 16, 18, 24, 26 }, { 17, 19, 25, 27 }, { 20, 22, 28, 30 }, { 21, 23, 29, 31 },
};
static const uint8_t block16s[8][4] = {
    { 0, 2, 16, 18 }, { 1, 3, 17, 19 }, { 8, 10, 24, 26 }, { 9, 11, 25, 27 },
    { 4, 6, 20, 22 }, { 5, 7, 21, 23 }, { 12, 14, 28, 30 }, { 13, 15, 29, 31 },
};
static const uint8_t block16z[8][4] = {
    { 24, 26, 16, 18 }, { 25, 27, 17, 19 }, { 28, 30, 20, 22 }, { 29, 31, 21, 23 },
    { 8, 10, 0, 2 }, { 9, 11, 1, 3 }, { 12, 14, 4, 6 }, { 13, 15, 5, 7 },
};
static const uint8_t block16sz[8][4] = {
    { 24, 26, 8, 10 }, { 25, 27, 9, 11 }, { 16, 18, 0, 2 }, { 17, 19, 1, 3 },
    { 28, 30, 12, 14 }, { 29, 31, 13, 15 }, { 20, 22, 4, 6 }, { 21, 23, 5, 7 },
};

/* the pixels' order in a block, in the format's units */
static const uint8_t column32[8][8] = {
    { 0, 1, 4, 5, 8, 9, 12, 13 },         { 2, 3, 6, 7, 10, 11, 14, 15 },
    { 16, 17, 20, 21, 24, 25, 28, 29 },   { 18, 19, 22, 23, 26, 27, 30, 31 },
    { 32, 33, 36, 37, 40, 41, 44, 45 },   { 34, 35, 38, 39, 42, 43, 46, 47 },
    { 48, 49, 52, 53, 56, 57, 60, 61 },   { 50, 51, 54, 55, 58, 59, 62, 63 },
};
static const uint8_t column16[8][16] = {
    { 0, 2, 8, 10, 16, 18, 24, 26, 1, 3, 9, 11, 17, 19, 25, 27 },
    { 4, 6, 12, 14, 20, 22, 28, 30, 5, 7, 13, 15, 21, 23, 29, 31 },
    { 32, 34, 40, 42, 48, 50, 56, 58, 33, 35, 41, 43, 49, 51, 57, 59 },
    { 36, 38, 44, 46, 52, 54, 60, 62, 37, 39, 45, 47, 53, 55, 61, 63 },
    { 64, 66, 72, 74, 80, 82, 88, 90, 65, 67, 73, 75, 81, 83, 89, 91 },
    { 68, 70, 76, 78, 84, 86, 92, 94, 69, 71, 77, 79, 85, 87, 93, 95 },
    { 96, 98, 104, 106, 112, 114, 120, 122, 97, 99, 105, 107, 113, 115, 121, 123 },
    { 100, 102, 108, 110, 116, 118, 124, 126, 101, 103, 109, 111, 117, 119, 125, 127 },
};
/* 8-bit: the first of four columns of 16 by 4 */
static const uint8_t column8[4][16] = {
    { 0, 4, 16, 20, 32, 36, 48, 52, 2, 6, 18, 22, 34, 38, 50, 54 },
    { 8, 12, 24, 28, 40, 44, 56, 60, 10, 14, 26, 30, 42, 46, 58, 62 },
    { 33, 37, 49, 53, 1, 5, 17, 21, 35, 39, 51, 55, 3, 7, 19, 23 },
    { 41, 45, 57, 61, 9, 13, 25, 29, 43, 47, 59, 63, 11, 15, 27, 31 },
};
/* 4-bit: the first of four columns of 32 by 4, in nibbles */
static const uint8_t column4[4][32] = {
    { 0, 8, 32, 40, 64, 72, 96, 104, 2, 10, 34, 42, 66, 74, 98, 106,
      4, 12, 36, 44, 68, 76, 100, 108, 6, 14, 38, 46, 70, 78, 102, 110 },
    { 16, 24, 48, 56, 80, 88, 112, 120, 18, 26, 50, 58, 82, 90, 114, 122,
      20, 28, 52, 60, 84, 92, 116, 124, 22, 30, 54, 62, 86, 94, 118, 126 },
    { 65, 73, 97, 105, 1, 9, 33, 41, 67, 75, 99, 107, 3, 11, 35, 43,
      69, 77, 101, 109, 5, 13, 37, 45, 71, 79, 103, 111, 7, 15, 39, 47 },
    { 81, 89, 113, 121, 17, 25, 49, 57, 83, 91, 115, 123, 19, 27, 51, 59,
      85, 93, 117, 125, 21, 29, 53, 61, 87, 95, 119, 127, 23, 31, 55, 63 },
};

/* the 32-bit word of a 32-bit format's pixel */
static uint32_t addr32(const uint8_t (*block)[8], uint32_t bp, uint32_t bw, int x, int y)
{
    uint32_t page = (uint32_t)(y >> 5) * bw + (uint32_t)(x >> 6);
    uint32_t blk = bp + page * 32 + block[(y >> 3) & 3][(x >> 3) & 7];

    return ((blk * 64) + column32[y & 7][x & 7]) & (GS_MEM_SIZE / 4 - 1);
}

/* the 16-bit halfword of a 16-bit format's pixel */
static uint32_t addr16(const uint8_t (*block)[4], uint32_t bp, uint32_t bw, int x, int y)
{
    uint32_t page = (uint32_t)(y >> 6) * bw + (uint32_t)(x >> 6);
    uint32_t blk = bp + page * 32 + block[(y >> 3) & 7][(x >> 4) & 3];

    return ((blk * 128) + column16[y & 7][x & 15]) & (GS_MEM_SIZE / 2 - 1);
}

/* the byte of an 8-bit pixel: pages 128 by 64 */
static uint32_t addr8(uint32_t bp, uint32_t bw, int x, int y)
{
    uint32_t page = (uint32_t)(y >> 6) * (bw >> 1) + (uint32_t)(x >> 7);
    uint32_t blk = bp + page * 32 + block32[(y >> 4) & 3][(x >> 4) & 7];
    /* the odd columns swap each row's runs of four */
    uint32_t col = column8[y & 3][(x ^ (((y >> 2) & 1) << 2)) & 15];

    return ((blk * 256) + ((y >> 2) & 3) * 64 + col) & (GS_MEM_SIZE - 1);
}

/* the nibble of a 4-bit pixel: pages 128 by 128 */
static uint32_t addr4(uint32_t bp, uint32_t bw, int x, int y)
{
    uint32_t page = (uint32_t)(y >> 7) * (bw >> 1) + (uint32_t)(x >> 7);
    uint32_t blk = bp + page * 32 + block16[(y >> 4) & 7][(x >> 5) & 3];
    uint32_t col = column4[y & 3][(x ^ (((y >> 2) & 1) << 2)) & 31];

    return ((blk * 512) + ((y >> 2) & 3) * 128 + col) & (GS_MEM_SIZE * 2 - 1);
}

uint32_t gs_pixel_nibble(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y)
{
    switch (psm) {
    case GS_PSMCT32:
    case GS_PSMCT24:
        return addr32(block32, bp, bw, x, y) * 8;
    case GS_PSMT8H: /* (the word's top byte) */
    case GS_PSMT4HL:
        return addr32(block32, bp, bw, x, y) * 8 + 6;
    case GS_PSMT4HH:
        return addr32(block32, bp, bw, x, y) * 8 + 7;
    case GS_PSMCT16:
        return addr16(block16, bp, bw, x, y) * 4;
    case GS_PSMCT16S:
        return addr16(block16s, bp, bw, x, y) * 4;
    case GS_PSMT8:
        return addr8(bp, bw, x, y) * 2;
    case GS_PSMT4:
        return addr4(bp, bw, x, y);
    case GS_PSMZ32:
    case GS_PSMZ24:
        return addr32(block32z, bp, bw, x, y) * 8;
    case GS_PSMZ16:
        return addr16(block16z, bp, bw, x, y) * 4;
    case GS_PSMZ16S:
        return addr16(block16sz, bp, bw, x, y) * 4;
    }
    return 0;
}

uint32_t gs_pixel_bits(uint32_t psm)
{
    switch (psm) {
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        return 16;
    case GS_PSMT8:
        return 8;
    case GS_PSMT4:
        return 4;
    default:
        return 32;
    }
}

uint32_t gs_read_pixel(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y)
{
    const uint32_t *m32 = (const uint32_t *)gs_mem;
    const uint16_t *m16 = (const uint16_t *)gs_mem;
    uint32_t a;

    switch (psm) {
    case GS_PSMCT32:
        return m32[addr32(block32, bp, bw, x, y)];
    case GS_PSMCT24:
        return m32[addr32(block32, bp, bw, x, y)] & 0xFFFFFF;
    case GS_PSMCT16:
        return m16[addr16(block16, bp, bw, x, y)];
    case GS_PSMCT16S:
        return m16[addr16(block16s, bp, bw, x, y)];
    case GS_PSMT8:
        return gs_mem[addr8(bp, bw, x, y)];
    case GS_PSMT4:
        a = addr4(bp, bw, x, y);
        return (gs_mem[a >> 1] >> ((a & 1) * 4)) & 15;
    case GS_PSMT8H:
        return m32[addr32(block32, bp, bw, x, y)] >> 24;
    case GS_PSMT4HL:
        return (m32[addr32(block32, bp, bw, x, y)] >> 24) & 15;
    case GS_PSMT4HH:
        return m32[addr32(block32, bp, bw, x, y)] >> 28;
    case GS_PSMZ32:
        return m32[addr32(block32z, bp, bw, x, y)];
    case GS_PSMZ24:
        return m32[addr32(block32z, bp, bw, x, y)] & 0xFFFFFF;
    case GS_PSMZ16:
        return m16[addr16(block16z, bp, bw, x, y)];
    case GS_PSMZ16S:
        return m16[addr16(block16sz, bp, bw, x, y)];
    }
    return 0;
}

void gs_write_pixel(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, uint32_t value)
{
    uint32_t *m32 = (uint32_t *)gs_mem;
    uint16_t *m16 = (uint16_t *)gs_mem;
    uint32_t a;

    switch (psm) {
    case GS_PSMCT32:
        m32[addr32(block32, bp, bw, x, y)] = value;
        break;
    case GS_PSMCT24:
        a = addr32(block32, bp, bw, x, y);
        m32[a] = (m32[a] & 0xFF000000) | (value & 0xFFFFFF);
        break;
    case GS_PSMCT16:
        m16[addr16(block16, bp, bw, x, y)] = (uint16_t)value;
        break;
    case GS_PSMCT16S:
        m16[addr16(block16s, bp, bw, x, y)] = (uint16_t)value;
        break;
    case GS_PSMT8:
        gs_mem[addr8(bp, bw, x, y)] = (uint8_t)value;
        break;
    case GS_PSMT4:
        a = addr4(bp, bw, x, y);
        if (a & 1) {
            gs_mem[a >> 1] = (uint8_t)((gs_mem[a >> 1] & 0x0F) | ((value & 15) << 4));
        } else {
            gs_mem[a >> 1] = (uint8_t)((gs_mem[a >> 1] & 0xF0) | (value & 15));
        }
        break;
    case GS_PSMT8H:
        a = addr32(block32, bp, bw, x, y);
        m32[a] = (m32[a] & 0x00FFFFFF) | (value << 24);
        break;
    case GS_PSMT4HL:
        a = addr32(block32, bp, bw, x, y);
        m32[a] = (m32[a] & 0xF0FFFFFF) | ((value & 15) << 24);
        break;
    case GS_PSMT4HH:
        a = addr32(block32, bp, bw, x, y);
        m32[a] = (m32[a] & 0x0FFFFFFF) | ((value & 15) << 28);
        break;
    case GS_PSMZ32:
        m32[addr32(block32z, bp, bw, x, y)] = value;
        break;
    case GS_PSMZ24:
        a = addr32(block32z, bp, bw, x, y);
        m32[a] = (m32[a] & 0xFF000000) | (value & 0xFFFFFF);
        break;
    case GS_PSMZ16:
        m16[addr16(block16z, bp, bw, x, y)] = (uint16_t)value;
        break;
    case GS_PSMZ16S:
        m16[addr16(block16sz, bp, bw, x, y)] = (uint16_t)value;
        break;
    }
}

/* each format's pixels' places in a block from its first, in its units, rows of 32 at most */
static uint16_t in_block32[8][32], in_block16[8][32], in_block8[16][32], in_block4[16][32];

static int made;

void gs_mem_tables(void)
{
    int x, y;

    if (made) {
        return;
    }
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 32; x++) {
            if (y < 8 && x < 8) {
                in_block32[y][x] = column32[y][x];
            }
            if (y < 8 && x < 16) {
                in_block16[y][x] = column16[y][x];
            }
            if (x < 16) {
                in_block8[y][x] = (uint16_t)(((y >> 2) & 3) * 64 + column8[y & 3][(x ^ (((y >> 2) & 1) << 2)) & 15]);
            }
            in_block4[y][x] = (uint16_t)(((y >> 2) & 3) * 128 + column4[y & 3][(x ^ (((y >> 2) & 1) << 2)) & 31]);
        }
    }
    made = 1;
}

/* n pixels of row y from x into out, as gs_read_pixel gives each */
void gs_read_row(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int n, uint32_t *out)
{
    const uint32_t *m32 = (const uint32_t *)gs_mem;
    const uint16_t *m16 = (const uint16_t *)gs_mem;
    const uint8_t (*b16)[4] = block16;
    int i, j, k;

    gs_mem_tables();
    switch (psm) {
    case GS_PSMCT32:
    case GS_PSMCT24: {
        const uint16_t *in = in_block32[y & 7];
        uint32_t mask = psm == GS_PSMCT24 ? 0xFFFFFF : 0xFFFFFFFF;

        for (i = 0; i < n; i += k) {
            int xi = x + i, a = xi & 7;
            const uint32_t *b = m32 + addr32(block32, bp, bw, xi - a, y) - in[0];

            k = 8 - a < n - i ? 8 - a : n - i;
            for (j = 0; j < k; j++) {
                out[i + j] = b[in[a + j]] & mask;
            }
        }
        return;
    }
    case GS_PSMCT16S:
        b16 = block16s;
        /* fall through */
    case GS_PSMCT16: {
        const uint16_t *in = in_block16[y & 7];

        for (i = 0; i < n; i += k) {
            int xi = x + i, a = xi & 15;
            const uint16_t *b = m16 + addr16(b16, bp, bw, xi - a, y) - in[0];

            k = 16 - a < n - i ? 16 - a : n - i;
            for (j = 0; j < k; j++) {
                out[i + j] = b[in[a + j]];
            }
        }
        return;
    }
    default:
        for (i = 0; i < n; i++) {
            out[i] = gs_read_pixel(bp, bw, psm, x + i, y);
        }
        return;
    }
}

/* n pixels of row y from x set to value, as gs_write_pixel sets each, x + n at most 2048 */
void gs_fill_row(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int n, uint32_t value)
{
    uint32_t *m32 = (uint32_t *)gs_mem;
    uint16_t *m16 = (uint16_t *)gs_mem;
    const uint8_t (*b32)[8] = block32;
    const uint8_t (*b16)[4] = block16;
    int i, j, k;

    switch (psm) {
    case GS_PSMZ32:
        b32 = block32z;
        /* fall through */
    case GS_PSMCT32: {
        const uint16_t *in = in_block32[y & 7];

        for (i = 0; i < n; i += k) {
            int xi = x + i, a = xi & 7;
            uint32_t *b = m32 + addr32(b32, bp, bw, xi - a, y) - in[0];

            k = 8 - a < n - i ? 8 - a : n - i;
            for (j = 0; j < k; j++) {
                b[in[a + j]] = value;
            }
        }
        return;
    }
    case GS_PSMZ16S:
        b16 = block16sz;
        goto halves;
    case GS_PSMZ16:
        b16 = block16z;
        goto halves;
    case GS_PSMCT16S:
        b16 = block16s;
        /* fall through */
    case GS_PSMCT16:
    halves: {
        const uint16_t *in = in_block16[y & 7];

        for (i = 0; i < n; i += k) {
            int xi = x + i, a = xi & 15;
            uint16_t *b = m16 + addr16(b16, bp, bw, xi - a, y) - in[0];

            k = 16 - a < n - i ? 16 - a : n - i;
            for (j = 0; j < k; j++) {
                b[in[a + j]] = (uint16_t)value;
            }
        }
        return;
    }
    default:
        for (i = 0; i < n; i++) {
            gs_write_pixel(bp, bw, psm, x + i, y, value);
        }
        return;
    }
}

/* n pixels of row y from x (each wrapped at 2048), from bytes packed as a transfer sends them: 4-bit pixels two a
   byte, the low nibble first, so n is even for them; 24-bit ones in three bytes */
void gs_write_row(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, const uint8_t *p, int n)
{
    uint32_t *m32 = (uint32_t *)gs_mem;
    uint16_t *m16 = (uint16_t *)gs_mem;
    const uint8_t (*b32)[8] = block32;
    const uint8_t (*b16)[4] = block16;
    int i, k;

    gs_mem_tables();
    y &= 2047;
    /* a block's run of the row at a time: its place once, the pixels' from the block's table */
    switch (psm) {
    case GS_PSMZ32:
        b32 = block32z;
        /* fall through */
    case GS_PSMCT32: {
        const uint16_t *in = in_block32[y & 7];

        for (i = 0; i < n; i += k) {
            int xi = (x + i) & 2047, a = xi & 7;
            uint32_t *b = m32 + addr32(b32, bp, bw, xi - a, y) - in[0];

            k = 8 - a < n - i ? 8 - a : n - i;
            {
                int j;

                for (j = 0; j < k; j++) {
                    memcpy(&b[in[a + j]], p + (i + j) * 4, 4);
                }
            }
        }
        return;
    }
    case GS_PSMZ16S:
        b16 = block16sz;
        goto halves;
    case GS_PSMZ16:
        b16 = block16z;
        goto halves;
    case GS_PSMCT16S:
        b16 = block16s;
        /* fall through */
    case GS_PSMCT16:
    halves: {
        const uint16_t *in = in_block16[y & 7];

        for (i = 0; i < n; i += k) {
            int xi = (x + i) & 2047, a = xi & 15, j;
            uint16_t *b = m16 + addr16(b16, bp, bw, xi - a, y) - in[0];

            k = 16 - a < n - i ? 16 - a : n - i;
            for (j = 0; j < k; j++) {
                b[in[a + j]] = (uint16_t)(p[(i + j) * 2] | p[(i + j) * 2 + 1] << 8);
            }
        }
        return;
    }
    case GS_PSMT8: {
        const uint16_t *in = in_block8[y & 15];

        for (i = 0; i < n; i += k) {
            int xi = (x + i) & 2047, a = xi & 15, j;
            uint8_t *b = gs_mem + addr8(bp, bw, xi - a, y) - in[0];

            k = 16 - a < n - i ? 16 - a : n - i;
            for (j = 0; j < k; j++) {
                b[in[a + j]] = p[i + j];
            }
        }
        return;
    }
    case GS_PSMT4: {
        const uint16_t *in = in_block4[y & 15];

        for (i = 0; i < n; i += k) {
            int xi = (x + i) & 2047, a = xi & 31, j;
            uint32_t b = addr4(bp, bw, xi - a, y) - in[0];

            k = 32 - a < n - i ? 32 - a : n - i;
            for (j = 0; j < k; j++) {
                uint32_t at = b + in[a + j], v = (p[(i + j) >> 1] >> (((i + j) & 1) * 4)) & 15;

                if (at & 1) {
                    gs_mem[at >> 1] = (uint8_t)((gs_mem[at >> 1] & 0x0F) | (v << 4));
                } else {
                    gs_mem[at >> 1] = (uint8_t)((gs_mem[at >> 1] & 0xF0) | v);
                }
            }
        }
        return;
    }
    case GS_PSMCT24:
    case GS_PSMZ24:
        for (i = 0; i < n; i++, p += 3) {
            gs_write_pixel(bp, bw, psm, (x + i) & 2047, y, (uint32_t)(p[0] | p[1] << 8 | p[2] << 16));
        }
        return;
    case GS_PSMT8H:
        for (i = 0; i < n; i++) {
            gs_write_pixel(bp, bw, psm, (x + i) & 2047, y, p[i]);
        }
        return;
    default: /* T4HL, T4HH */
        for (i = 0; i < n; i++) {
            gs_write_pixel(bp, bw, psm, (x + i) & 2047, y, (p[i >> 1] >> ((i & 1) * 4)) & 15);
        }
        return;
    }
}

void gs_read_tile(uint32_t bp, uint32_t bw, uint32_t psm, int x0, int y0, int n, void *out, int stride)
{
    const uint32_t *m32 = (const uint32_t *)gs_mem;
    const uint16_t *m16 = (const uint16_t *)gs_mem;
    const uint8_t (*b32)[8] = block32;
    const uint8_t (*b16)[4] = block16;
    int bx, by, x, y;

    gs_mem_tables();
    switch (psm) {
    case GS_PSMZ32:
    case GS_PSMZ24:
        b32 = block32z;
        /* fall through */
    case GS_PSMCT32:
    case GS_PSMCT24: {
        uint32_t mask = psm == GS_PSMCT24 || psm == GS_PSMZ24 ? 0xFFFFFF : 0xFFFFFFFF;

        for (by = y0; by < y0 + n; by += 8) {
            for (bx = x0; bx < x0 + n; bx += 8) {
                const uint32_t *b = m32 + addr32(b32, bp, bw, bx, by);

                for (y = 0; y < 8; y++) {
                    uint32_t *o = (uint32_t *)out + (by - y0 + y) * stride + (bx - x0);

                    for (x = 0; x < 8; x++) {
                        o[x] = b[in_block32[y][x]] & mask;
                    }
                }
            }
        }
        return;
    }
    case GS_PSMT8H:
    case GS_PSMT4HL:
    case GS_PSMT4HH: {
        int shift = psm == GS_PSMT4HH ? 28 : 24;
        uint32_t mask = psm == GS_PSMT8H ? 255 : 15;

        for (by = y0; by < y0 + n; by += 8) {
            for (bx = x0; bx < x0 + n; bx += 8) {
                const uint32_t *b = m32 + addr32(block32, bp, bw, bx, by);

                for (y = 0; y < 8; y++) {
                    uint8_t *o = (uint8_t *)out + (by - y0 + y) * stride + (bx - x0);

                    for (x = 0; x < 8; x++) {
                        o[x] = (uint8_t)((b[in_block32[y][x]] >> shift) & mask);
                    }
                }
            }
        }
        return;
    }
    case GS_PSMZ16S:
        b16 = block16sz;
        goto halves;
    case GS_PSMZ16:
        b16 = block16z;
        goto halves;
    case GS_PSMCT16S:
        b16 = block16s;
        /* fall through */
    case GS_PSMCT16:
    halves:
        for (by = y0; by < y0 + n; by += 8) {
            for (bx = x0; bx < x0 + n; bx += 16) {
                const uint16_t *b = m16 + addr16(b16, bp, bw, bx, by);

                for (y = 0; y < 8; y++) {
                    uint32_t *o = (uint32_t *)out + (by - y0 + y) * stride + (bx - x0);

                    for (x = 0; x < 16; x++) {
                        o[x] = b[in_block16[y][x]];
                    }
                }
            }
        }
        return;
    case GS_PSMT8:
        for (by = y0; by < y0 + n; by += 16) {
            for (bx = x0; bx < x0 + n; bx += 16) {
                const uint8_t *b = gs_mem + addr8(bp, bw, bx, by);

                for (y = 0; y < 16; y++) {
                    uint8_t *o = (uint8_t *)out + (by - y0 + y) * stride + (bx - x0);

                    for (x = 0; x < 16; x++) {
                        o[x] = b[in_block8[y][x]];
                    }
                }
            }
        }
        return;
    case GS_PSMT4:
        for (by = y0; by < y0 + n; by += 16) {
            for (bx = x0; bx < x0 + n; bx += 32) {
                uint32_t a = addr4(bp, bw, bx, by);

                for (y = 0; y < 16; y++) {
                    uint8_t *o = (uint8_t *)out + (by - y0 + y) * stride + (bx - x0);

                    for (x = 0; x < 32; x++) {
                        uint32_t k = a + in_block4[y][x];

                        o[x] = (uint8_t)((gs_mem[k >> 1] >> ((k & 1) * 4)) & 15);
                    }
                }
            }
        }
        return;
    default:
        for (y = 0; y < n; y++) {
            for (x = 0; x < n; x++) {
                ((uint32_t *)out)[y * stride + x] = gs_read_pixel(bp, bw, psm, x0 + x, y0 + y);
            }
        }
        return;
    }
}
