/*
 * cut_data.c  The data the decomp leaves out (its config cutdata.txt: sound banks, VU1 microcode), filled from the
 * user's program: the ELF's bytes at each array's address, checked against the SHA-1 the decomp's build checks.
 */

#include <stdio.h>
#include <string.h>

#include "cut_table.h"
#include "host.h"

typedef struct {
    uint32_t h[5];
    uint64_t len;
    uint8_t buf[64];
    uint32_t n;
} SHA1;

static uint32_t rol(uint32_t x, int n)
{
    return x << n | x >> (32 - n);
}

static void sha1_block(SHA1 *s, const uint8_t *p)
{
    uint32_t w[80];
    uint32_t a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4];
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
    }
    for (; i < 80; i++) {
        w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
    for (i = 0; i < 80; i++) {
        uint32_t f;
        uint32_t k;
        uint32_t t;

        if (i < 20) {
            f = (b & c) | (~b & d);
            k = 0x5A827999;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDC;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6;
        }
        t = rol(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = t;
    }
    s->h[0] += a;
    s->h[1] += b;
    s->h[2] += c;
    s->h[3] += d;
    s->h[4] += e;
}

static void sha1_hex(const uint8_t *data, uint32_t size, char out[41])
{
    SHA1 s = { { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 }, 0, { 0 }, 0 };
    uint8_t tail[128];
    uint32_t rest;
    uint32_t pad;
    uint64_t bits = (uint64_t)size * 8;
    int i;

    while (size >= 64) {
        sha1_block(&s, data);
        data += 64;
        size -= 64;
    }
    rest = size;
    memcpy(tail, data, rest);
    tail[rest] = 0x80;
    pad = rest < 56 ? 64 : 128;
    memset(tail + rest + 1, 0, pad - rest - 1);
    for (i = 0; i < 8; i++) {
        tail[pad - 1 - i] = (uint8_t)(bits >> (i * 8));
    }
    sha1_block(&s, tail);
    if (pad == 128) {
        sha1_block(&s, tail + 64);
    }
    for (i = 0; i < 5; i++) {
        sprintf(out + i * 8, "%08x", s.h[i]);
    }
}

static uint32_t le32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

/* the ELF's bytes at adrs, or NULL */
static const uint8_t *elf_at(const uint8_t *elf, uint32_t elf_size, uint32_t adrs, uint32_t size)
{
    uint32_t phoff;
    int phnum;
    int phentsize;
    int i;

    if (elf_size < 52 || memcmp(elf, "\177ELF", 4) != 0) {
        return NULL;
    }
    phoff = le32(elf + 28);
    phentsize = elf[42] | elf[43] << 8;
    phnum = elf[44] | elf[45] << 8;
    for (i = 0; i < phnum; i++) {
        const uint8_t *ph = elf + phoff + i * phentsize;
        uint32_t offset = le32(ph + 4);
        uint32_t vaddr = le32(ph + 8);
        uint32_t filesz = le32(ph + 16);

        if (le32(ph) == 1 && adrs >= vaddr && adrs + size <= vaddr + filesz && offset + filesz <= elf_size) {
            return elf + offset + (adrs - vaddr);
        }
    }
    return NULL;
}

int cut_data_load(const uint8_t *elf, uint32_t elf_size)
{
    int i;

    for (i = 0; i < cut_count; i++) {
        const CUT_DATA *c = &cut_table[i];
        const uint8_t *src = elf_at(elf, elf_size, c->adrs, c->size);
        char sha[41];

        if (src == NULL) {
            host_log("cut data %s: 0x%08X isn't in the program", c->name, c->adrs);
            return 0;
        }
        sha1_hex(src, c->size, sha);
        if (strcmp(sha, c->sha1) != 0) {
            host_log("cut data %s: the program's bytes aren't the build's (SHA-1 %s)", c->name, sha);
            return 0;
        }
        memcpy(c->data, src, c->size);
    }
    host_log("cut data: %d arrays from the program", cut_count);
    return 1;
}
