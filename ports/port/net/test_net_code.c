/*
 * test_net_code.c  net_code.c's room codes and STUN messages: tests of each rule, then a fuzzer. Every input sits in
 * a buffer of its own exact size, so a build with -fsanitize=address stops at any read past one.
 *
 *     test_net_code [ROUNDS] [SEED]      ROUNDS fuzz inputs of each kind (2000000), from SEED (1)
 *
 * CMake builds it with -DCFJ_NET_SAN=ON (ninja test_net_code); by hand:
 *     gcc -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all \
 *         port/net/test_net_code.c port/net/net_code.c -o test_net_code
 * Exit status 0 when everything holds.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "net_code.h"

static int failures;
static uint64_t rng_state;

#define EXPECT(x) \
    do { \
        if (!(x)) { \
            if (failures++ < 20) { \
                printf("%s:%d: %s\n", __FILE__, __LINE__, #x); \
            } \
        } \
    } while (0)

static uint64_t rnd64(void) {
    /* splitmix64 */
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ z >> 27) * 0x94D049BB133111EBULL;
    return z ^ z >> 31;
}

static unsigned rnd(unsigned n) {
    return n ? (unsigned)(rnd64() % n) : 0;
}

/* a copy of n bytes in a buffer of exactly n (one byte for none, never read) */
static unsigned char* exact(const unsigned char* p, int n) {
    unsigned char* b = malloc(n > 0 ? (size_t)n : 1);
    if (b == NULL) {
        exit(2);
    }
    if (n > 0) {
        memcpy(b, p, (size_t)n);
    }
    return b;
}

/* ---- room codes ---- */

static const char digits36[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char digits32[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

/* ISO 7064 MOD 37,36 worked out again here: a string with its check character is good when the last sum is 1 */
static int mod37_36_good(const char* s, int n) {
    int p = 36, sum = 0, i;
    for (i = 0; i < n; i++) {
        const char* d = strchr(digits36, s[i]);
        if (d == NULL || s[i] == 0) {
            return 0;
        }
        sum = (p + (int)(d - digits36)) % 36;
        sum = sum == 0 ? 36 : sum;
        p = sum * 2 % 37;
    }
    return sum == 1;
}

/* the 18 characters of a code without its dashes */
static void bare(const char* code, char out[19]) {
    int n = 0;
    for (; *code != 0 && n < 18; code++) {
        if (*code != '-') {
            out[n++] = *code;
        }
    }
    out[n] = 0;
}

/* the check character for 17 characters, from the reference above */
static char check_for(const char s17[17]) {
    char s[18];
    int c;
    memcpy(s, s17, 17);
    for (c = 0; c < 36; c++) {
        s[17] = digits36[c];
        if (mod37_36_good(s, 18)) {
            return digits36[c];
        }
    }
    return '?';
}

static int read_code(const char* text, uint32_t* ip, uint16_t* port, uint64_t* key) {
    size_t n = strlen(text) + 1;
    unsigned char* b = exact((const unsigned char*)text, (int)n);
    int ok = code_read((const char*)b, ip, port, key);
    free(b);
    return ok;
}

static uint32_t any_ip(void) {
    uint32_t ip;
    do {
        ip = (uint32_t)rnd64();
    } while (ip == 0 || ip == 0xFFFFFFFFu);
    return ip;
}

static void test_codes(void) {
    char code[CODE_SIZE], s[19], t[64];
    uint32_t ip = 0;
    uint16_t port = 0;
    uint64_t key = 0, mask = (1ULL << CODE_KEY_BITS) - 1;
    int i, at, c, missed = 0, swaps = 0;

    /* the layout, and the same values back for many codes */
    for (i = 0; i < 20000; i++) {
        uint32_t ip0 = any_ip();
        uint16_t port0 = (uint16_t)(1 + rnd(65535));
        uint64_t key0 = rnd64() & mask;
        code_make(ip0, port0, key0, code);
        EXPECT(strlen(code) == 20 && code[6] == '-' && code[13] == '-');
        bare(code, s);
        EXPECT(strlen(s) == 18 && strspn(s, digits32) >= 17 && mod37_36_good(s, 18));
        EXPECT(read_code(code, &ip, &port, &key) && ip == ip0 && port == port0 && key == key0);
    }

    /* a fixed code, so the format never changes unnoticed: 192.0.2.1:7000, key 0x123456789 */
    code_make(0xC0000201u, 7000, 0x123456789ULL, code);
    EXPECT(strcmp(code, "600010-26TR4H-MASW9F") == 0 || (printf("  the fixed code is %s\n", code), 0));
    /* typed loosely: lower case, spaces, tabs, line ends, no dashes, O for 0 and I or L for 1 in the first 17 */
    EXPECT(read_code("  6ooo1o 26tr4h\tmasw9f\r\n", &ip, &port, &key) && ip == 0xC0000201u && port == 7000 &&
           key == 0x123456789ULL);
    EXPECT(read_code("6OOOIO-26TR4H-MASW9F", &ip, &port, &key) && ip == 0xC0000201u);
    EXPECT(read_code("6000L0-26TR4H-MASW9F", &ip, &port, NULL) && port == 7000);
    EXPECT(read_code("6---00010-26TR4H-MASW9F---", &ip, &port, &key));

    /* wrong lengths and characters */
    EXPECT(!read_code("", &ip, &port, &key));
    EXPECT(!read_code("600010-26TR4H-MASW9", &ip, &port, &key));
    EXPECT(!read_code("600010-26TR4H-MASW9FF", &ip, &port, &key));
    EXPECT(!read_code("600010-26TR4H-MASW9\x80", &ip, &port, &key));
    EXPECT(!read_code("60001U-26TR4H-MASW9F", &ip, &port, &key));
    EXPECT(!read_code("600010.26TR4H.MASW9F", &ip, &port, &key));

    /* each character replaced by every other: never read as another code */
    code_make(0xCB007105u, 54321, 0x5A5A5A5A5ULL, code);
    bare(code, s);
    for (at = 0; at < 18; at++) {
        for (c = 0; c < 36 + 26; c++) {
            char ch = c < 36 ? digits36[c] : (char)('a' + c - 36);
            char up = ch >= 'a' ? (char)(ch - 'a' + 'A') : ch;
            char was = s[at];
            int same;
            uint32_t ip2;
            uint16_t port2;
            uint64_t key2;
            /* the same character, or one read as it (the case; I, L and O in the first 17) */
            same = up == was || (at < 17 && ((was == '1' && (up == 'I' || up == 'L')) || (was == '0' && up == 'O')));
            memcpy(t, s, 19);
            t[at] = ch;
            if (same) {
                EXPECT(read_code(t, &ip2, &port2, &key2) && ip2 == 0xCB007105u && port2 == 54321 &&
                       key2 == 0x5A5A5A5A5ULL);
            } else {
                EXPECT(!read_code(t, &ip2, &port2, &key2));
            }
        }
    }

    /* two neighbours swapped: found but for about one swap in 600 */
    for (i = 0; i < 20000; i++) {
        code_make(any_ip(), (uint16_t)(1 + rnd(65535)), rnd64() & mask, code);
        bare(code, s);
        at = (int)rnd(17);
        if (s[at] == s[at + 1]) {
            continue;
        }
        memcpy(t, s, 19);
        t[at] = s[at + 1], t[at + 1] = s[at];
        swaps++;
        missed += read_code(t, &ip, &port, &key);
    }
    EXPECT(swaps > 15000 && missed * 300 < swaps);
    printf("codes: 20000 there and back, every one-character slip found, %d of %d swaps missed\n", missed, swaps);

    /* the addresses and port refused: 0.0.0.0, 255.255.255.255, port 0; and the ten characters' top two bits */
    code_make(0, 7000, 1, code);
    EXPECT(!read_code(code, &ip, &port, &key));
    code_make(0xFFFFFFFFu, 7000, 1, code);
    EXPECT(!read_code(code, &ip, &port, &key));
    code_make(0xC0000201u, 0, 1, code);
    EXPECT(!read_code(code, &ip, &port, &key));
    code_make(0xC0000201u, 7000, 1, code);
    bare(code, s);
    s[0] = 'Z';
    s[17] = check_for(s);
    EXPECT(!read_code(s, &ip, &port, &key));
    /* a code refused leaves the values as they were */
    ip = 1, port = 2, key = 3;
    EXPECT(!read_code("600010-26TR4H-MASW9G", &ip, &port, &key) && ip == 1 && port == 2 && key == 3);

    /* private networks, at their edges */
    EXPECT(code_private(0x0A000000u) && code_private(0x0AFFFFFFu) && !code_private(0x0B000000u));
    EXPECT(code_private(0xAC100000u) && code_private(0xAC1FFFFFu) && !code_private(0xAC200000u));
    EXPECT(!code_private(0xAC0FFFFFu));
    EXPECT(code_private(0xC0A80000u) && code_private(0xC0A8FFFFu) && !code_private(0xC0A90000u));
    EXPECT(code_private(0x7F000001u) && code_private(0xA9FE0101u) && !code_private(0xA9FF0000u));
    EXPECT(code_private(0x64400000u) && code_private(0x647FFFFFu) && !code_private(0x64800000u));
    EXPECT(!code_private(0xC0000201u) && !code_private(0x08080808u));
}

/* ---- STUN ---- */

static const unsigned char tid[12] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };

static void put16(unsigned char* p, unsigned v) {
    p[0] = (unsigned char)(v >> 8), p[1] = (unsigned char)v;
}

static void put32(unsigned char* p, uint32_t v) {
    put16(p, v >> 16), put16(p + 2, v & 0xFFFF);
}

/* a Binding Success Response's header into p: 20 bytes, the attributes' length set by finish */
static int reply_head(unsigned char* p) {
    put16(p, 0x0101);
    put16(p + 2, 0);
    put32(p + 4, 0x2112A442u);
    memcpy(p + 8, tid, 12);
    return 20;
}

/* an attribute at p + n: its type, size and value, padded to 4 */
static int attr(unsigned char* p, int n, unsigned type, const unsigned char* v, int size) {
    put16(p + n, type);
    put16(p + n + 2, (unsigned)size);
    memcpy(p + n + 4, v, (size_t)size);
    n += 4 + size;
    while (n % 4) {
        p[n++] = 0;
    }
    return n;
}

static int address(unsigned char* p, int n, unsigned type, uint32_t ip, unsigned port) {
    unsigned char v[8];
    uint32_t x = type == 0x0020 ? 0x2112A442u : 0;
    v[0] = 0, v[1] = 1;
    put16(v + 2, port ^ (x >> 16));
    put32(v + 4, ip ^ x);
    return attr(p, n, type, v, 8);
}

static int finish(unsigned char* p, int n) {
    put16(p + 2, (unsigned)(n - 20));
    return n;
}

static int reply(const unsigned char* p, int n, uint32_t* ip, uint16_t* port) {
    unsigned char* b = exact(p, n);
    int ok = stun_reply(b, n, tid, ip, port);
    free(b);
    return ok;
}

static void test_stun(void) {
    unsigned char q[STUN_REQUEST_SIZE + 4], p[256], v[20];
    uint32_t ip;
    uint16_t port;
    int n, i;

    EXPECT(stun_request(q, STUN_REQUEST_SIZE - 1, tid) == 0);
    EXPECT(stun_request(q, sizeof q, tid) == 20 && q[0] == 0 && q[1] == 1 && q[2] == 0 && q[3] == 0 &&
           q[4] == 0x21 && q[5] == 0x12 && q[6] == 0xA4 && q[7] == 0x42 && memcmp(q + 8, tid, 12) == 0);

    /* XOR-MAPPED-ADDRESS; MAPPED-ADDRESS alone; both, either way round (XOR-MAPPED wins) */
    n = finish(p, address(p, reply_head(p), 0x0020, 0xC6336407u, 54321));
    EXPECT(reply(p, n, &ip, &port) && ip == 0xC6336407u && port == 54321);
    n = finish(p, address(p, reply_head(p), 0x0001, 0xCB00710Au, 7000));
    EXPECT(reply(p, n, &ip, &port) && ip == 0xCB00710Au && port == 7000);
    n = finish(p, address(p, address(p, reply_head(p), 0x0001, 1, 1), 0x0020, 0xC6336407u, 9));
    EXPECT(reply(p, n, &ip, &port) && ip == 0xC6336407u && port == 9);
    n = finish(p, address(p, address(p, reply_head(p), 0x0020, 0xC6336407u, 9), 0x0001, 1, 1));
    EXPECT(reply(p, n, &ip, &port) && ip == 0xC6336407u && port == 9);
    /* other attributes (an odd size, padded) skipped */
    memset(v, 0x55, sizeof v);
    n = finish(p, address(p, attr(p, attr(p, reply_head(p), 0x8022, v, 5), 0x8028, v, 4), 0x0020, 0x08080808u, 3478));
    EXPECT(reply(p, n, &ip, &port) && ip == 0x08080808u && port == 3478);

    /* each refused, ip and port left as they were */
    ip = 77, port = 78;
    v[0] = 0, v[1] = 2;     /* IPv6 */
    n = finish(p, attr(p, reply_head(p), 0x0020, v, 20));
    EXPECT(!reply(p, n, &ip, &port));
    v[1] = 1;               /* IPv4 of the wrong size */
    n = finish(p, attr(p, reply_head(p), 0x0020, v, 12));
    EXPECT(!reply(p, n, &ip, &port));
    n = finish(p, reply_head(p));
    EXPECT(!reply(p, n, &ip, &port));
    n = finish(p, address(p, reply_head(p), 0x0020, 0xC6336407u, 9));
    p[0] = 0x01, p[1] = 0x11;       /* an error response */
    EXPECT(!reply(p, n, &ip, &port));
    p[0] = 0x01, p[1] = 0x01, p[4] ^= 1;    /* the cookie */
    EXPECT(!reply(p, n, &ip, &port));
    p[4] ^= 1, p[19] ^= 1;          /* another transaction's */
    EXPECT(!reply(p, n, &ip, &port));
    p[19] ^= 1;
    put16(p + 2, (unsigned)(n - 20 + 4));   /* longer than the bytes there */
    EXPECT(!reply(p, n, &ip, &port));
    put16(p + 2, (unsigned)(n - 20 - 2));   /* not a multiple of 4 */
    EXPECT(!reply(p, n, &ip, &port));
    put16(p + 2, (unsigned)(n - 20));
    put16(p + 22, 0xFFFF);          /* an attribute past the end */
    EXPECT(!reply(p, n, &ip, &port));
    EXPECT(ip == 77 && port == 78);

    /* every cut of a good reply: nothing read past its end */
    n = finish(p, address(p, address(p, reply_head(p), 0x0001, 1, 1), 0x0020, 0xC6336407u, 9));
    for (i = 0; i < n; i++) {
        reply(p, i, &ip, &port);
    }
    printf("stun: requests, replies of each kind, refusals and every cut\n");
}

/* ---- the fuzzer ---- */

static int fuzz_reply(unsigned char* p) {
    int n = reply_head(p), k, i;
    int attrs = (int)rnd(5);
    for (k = 0; k < attrs; k++) {
        if (rnd(2)) {
            n = address(p, n, rnd(2) ? 0x0020 : 0x0001, (uint32_t)rnd64(), rnd(65536));
        } else {
            unsigned char v[24];
            for (i = 0; i < 24; i++) {
                v[i] = (unsigned char)rnd64();
            }
            n = attr(p, n, (unsigned)rnd(65536), v, (int)rnd(25));
        }
    }
    n = finish(p, n);
    /* then bent: bytes changed, the length field or an attribute's size set to anything, cut or lengthened */
    for (k = (int)rnd(4); k > 0; k--) {
        switch (rnd(5)) {
        case 0:
            p[rnd((unsigned)n)] ^= (unsigned char)(1 + rnd(255));
            break;
        case 1:
            put16(p + 2, rnd(2) ? rnd(65536) : (unsigned)(n - 20 + 4 * ((int)rnd(5) - 2)));
            break;
        case 2:
            if (n > 24) {
                put16(p + 20 + 4 * rnd((unsigned)(n - 20) / 4) + 2, rnd(2) ? rnd(65536) : rnd(32));
            }
            break;
        case 3:
            n = (int)rnd((unsigned)n + 1);
            break;
        default:
            while (n < 200 && rnd(4)) {
                p[n++] = (unsigned char)rnd64();
            }
        }
    }
    return n;
}

static void fuzz(long rounds) {
    unsigned char p[256];
    char t[64];
    long r, found = 0, accepted = 0;
    uint32_t ip;
    uint16_t port;
    uint64_t key;
    static const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz- \t\r\n-----";
    for (r = 0; r < rounds; r++) {
        int n, i;
        /* STUN: shaped replies bent, and plain noise */
        n = fuzz_reply(p);
        found += reply(p, n, &ip, &port);
        n = (int)rnd(sizeof p);
        for (i = 0; i < n; i++) {
            p[i] = (unsigned char)rnd64();
        }
        if (n >= 8 && rnd(2)) {
            put32(p + 4, 0x2112A442u), memcpy(p + 8, tid, n >= 20 ? 12 : (size_t)n - 8);
        }
        found += reply(p, n, &ip, &port);
        /* codes: strings near a code's shape, and any bytes. One read is made again and read back the same */
        if (rnd(2)) {
            code_make(any_ip(), (uint16_t)rnd(65536), rnd64(), t);
            for (i = (int)rnd(4); i > 0; i--) {
                t[rnd(20)] = alphabet[rnd(sizeof alphabet - 1)];
            }
        } else {
            n = (int)rnd(40);
            for (i = 0; i < n; i++) {
                t[i] = rnd(8) ? alphabet[rnd(sizeof alphabet - 1)] : (char)(1 + rnd(255));
            }
            t[n] = 0;
        }
        if (read_code(t, &ip, &port, &key)) {
            char again[CODE_SIZE];
            uint32_t ip2;
            uint16_t port2;
            uint64_t key2;
            accepted++;
            EXPECT(ip != 0 && ip != 0xFFFFFFFFu && port != 0 && key < (1ULL << CODE_KEY_BITS));
            code_make(ip, port, key, again);
            EXPECT(read_code(again, &ip2, &port2, &key2) && ip2 == ip && port2 == port && key2 == key);
        }
    }
    printf("fuzz: %ld STUN replies bent and %ld of noise (%ld gave an address), %ld strings as codes (%ld read)\n",
           rounds, rounds, found, rounds, accepted);
}

int main(int argc, char** argv) {
    long rounds = argc > 1 ? atol(argv[1]) : 2000000;
    rng_state = argc > 2 ? strtoull(argv[2], NULL, 0) : 1;
    test_codes();
    test_stun();
    fuzz(rounds);
    printf("test_net_code: %s\n", failures ? "FAIL" : "all pass");
    return failures != 0;
}
