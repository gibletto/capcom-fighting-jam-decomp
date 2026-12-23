/*
 * test_net_hostile.c  A hostile network for netplay's gate (port/tools/net_hostile.sh), on Linux:
 *
 *   spray SECONDS ADDR...           junk at games' ports from 127.0.0.2-9: noise of every size, each handshake packet
 *                                   at every length, hellos the host must answer no larger than they are or refuse,
 *                                   readys with made-up cookies, LAN searches, packets that look sealed, floods. It
 *                                   counts the answers: never more bytes back than it sent
 *   middle SECONDS PORT HOST LEVEL  a peer in the middle: the joining side joins 127.0.0.1:PORT, and this side joins
 *                                   HOST (ip:port) itself, opens each sealed packet and seals it again for the other.
 *                                   LEVEL 0 passes them as they are. 1 also drops a few, holds some back, sends
 *                                   copies and stale ones again (sealed anew), repeats sealed ones as they were, and
 *                                   on the wire sends them cut short, forged and oversized, with floods: the pair must
 *                                   still finish the same. 2 also changes bytes inside the seal now and then, and
 *                                   sends changed copies: the pair may stop, but each side on its own, without a
 *                                   crash or a hang
 *   relay SECONDS PORT              a relay (net_relay.h) at 127.0.0.1:PORT whose place is PORT + 1: it passes the
 *                                   packets on, and at its host it sends places it wasn't asked for, cut and unknown
 *                                   relay packets, senders that aren't there, noise as a sender's packets, and those
 *                                   on after the host locked the place to its second player
 *
 * HOSTILE_GAME_ID: the programs' gen/game_id.h number (hex), and HOSTILE_RENDER their renderer (native), for the
 * build id net_host.c makes of them: hellos with it a host reads all of. HOSTILE_SEED: the random numbers again.
 * Each mode stops at SECONDS, or at SIGINT or SIGTERM, and prints what it sent. Built with
 * -fsanitize=address,undefined beside monocypher.c (net_hostile.sh).
 *
 * The packets are net_play.c's: the offsets below follow its hello_make, welcome, got_ready and the go.
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include "monocypher.h"

#define PROTO 13
enum { T_HELLO = 1, T_WELCOME, T_REFUSE, T_READY = 6, T_GO, T_DATA, T_FIND, T_HERE, T_PUNCH };
#define HELLO_SIZE 103
#define HELLO_BODY 75
#define WELCOME_SIZE 103
#define WELCOME_MAC 87
#define READY_SIZE 108
#define READY_MAC 92
#define GO_SIZE 38
#define GO_MAC 22
#define FIND_SIZE 14
#define SEAL 32             /* token 8, number 8, MAC 16 */
#define WIRE_MOST 1400      /* the largest packet a side reads */
#define UDP_MOST 65507

typedef unsigned char u8;

static volatile sig_atomic_t stopping;
static uint64_t seed;
static uint64_t build;

static void on_signal(int s) {
    (void)s;
    stopping = 1;
}

static uint64_t rnd64(void) {
    uint64_t z = (seed += 0x9E3779B97F4A7C15ULL);
    z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ z >> 27) * 0x94D049BB133111EBULL;
    return z ^ z >> 31;
}

static unsigned rnd(unsigned n) {
    return n ? (unsigned)(rnd64() % n) : 0;
}

/* in a thousand */
static int odds(unsigned per_1000) {
    return rnd(1000) < per_1000;
}

static void noise(u8* p, int n) {
    int i;
    for (i = 0; i < n; i++) {
        p[i] = (u8)rnd64();
    }
}

static double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

static void le32(u8* p, uint32_t v) {
    p[0] = (u8)v, p[1] = (u8)(v >> 8), p[2] = (u8)(v >> 16), p[3] = (u8)(v >> 24);
}

static void le64(u8* p, uint64_t v) {
    le32(p, (uint32_t)v);
    le32(p + 4, (uint32_t)(v >> 32));
}

static uint64_t get64(const u8* p) {
    uint64_t v = 0;
    int i;
    for (i = 7; i >= 0; i--) {
        v = v << 8 | p[i];
    }
    return v;
}

static int address(const char* text, struct sockaddr_in* a) {
    char ip[64];
    unsigned port;
    memset(a, 0, sizeof *a);
    a->sin_family = AF_INET;
    if (sscanf(text, "%63[0-9.]:%u", ip, &port) != 2 || port == 0 || port > 65535 ||
        inet_pton(AF_INET, ip, &a->sin_addr) != 1) {
        return 0;
    }
    a->sin_port = htons((uint16_t)port);
    return 1;
}

static int udp_socket(const char* ip, unsigned port) {
    struct sockaddr_in a;
    int s = socket(AF_INET, SOCK_DGRAM, 0), big = 1 << 20;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    if (s < 0 || inet_pton(AF_INET, ip, &a.sin_addr) != 1 || bind(s, (struct sockaddr*)&a, sizeof a) != 0) {
        fprintf(stderr, "test_net_hostile: %s:%u can't be bound: %s\n", ip, port, strerror(errno));
        exit(1);
    }
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, &big, sizeof big);
    setsockopt(s, SOL_SOCKET, SO_SNDBUF, &big, sizeof big);
    return s;
}

static long sent_packets, sent_bytes;

static void send_to(int s, const struct sockaddr_in* to, const u8* p, int n) {
    if (sendto(s, p, (size_t)n, 0, (const struct sockaddr*)to, sizeof *to) == n) {
        sent_packets++;
        sent_bytes += n;
    }
}

/* ---- net_play.c's handshake and seals ---- */

typedef struct {
    u8 hj[32], jh[32], mac_hj[32], mac_jh[32];
} KEYS;

/* a hello's (or a ready's) tag under a room code's key */
static void hello_tag(u8* p, uint64_t k) {
    u8 b[30 + 32], kb[8];
    le64(kb, k);
    memcpy(b, p + 5, 30);
    memcpy(b + 30, p + 43, 32);
    crypto_blake2b_keyed(p + 35, 8, kb, 8, b, sizeof b);
}

/* the session's keys, as either side makes them: own secret, the other's public key, the code's key 0 */
static int keys_make(KEYS* k, const u8 secret[32], const u8 other[32], const u8 host_pub[32], const u8 join_pub[32]) {
    u8 shared[32], b[100], kb[8] = { 0 }, out[64], zero[32] = { 0 };
    crypto_x25519(shared, secret, other);
    if (crypto_verify32(shared, zero) == 0) {
        return 0;
    }
    memcpy(b + 4, shared, 32);
    memcpy(b + 36, join_pub, 32);
    memcpy(b + 68, host_pub, 32);
    memcpy(b, "keys", 4);
    crypto_blake2b_keyed(out, 64, kb, 8, b, sizeof b);
    memcpy(k->hj, out, 32), memcpy(k->jh, out + 32, 32);
    memcpy(b, "macs", 4);
    crypto_blake2b_keyed(out, 64, kb, 8, b, sizeof b);
    memcpy(k->mac_hj, out, 32), memcpy(k->mac_jh, out + 32, 32);
    return 1;
}

static void mac_put(u8* p, int n, const u8 k[32]) {
    crypto_blake2b_keyed(p + n, 16, k, 32, p, (size_t)n);
}

static int mac_ok(const u8* p, int n, const u8 k[32]) {
    u8 m[16];
    crypto_blake2b_keyed(m, 16, k, 32, p, (size_t)n);
    return crypto_verify16(m, p + n) == 0;
}

/* the numbers taken from one side: the newest, and the 64 before it */
typedef struct {
    uint64_t top, seen;
    int any;
} WINDOW;

static int seal(u8* out, const u8 token[8], uint64_t seq, const u8 key[32], const u8* data, int n) {
    u8 nonce[24] = { 0 };
    memcpy(out, token, 8);
    le64(out + 8, seq);
    le64(nonce, seq);
    crypto_aead_lock(out + 16, out + 16 + n, key, nonce, out, 16, data, (size_t)n);
    return n + SEAL;
}

static int unseal(u8* out, const u8* p, int n, const u8 key[32], WINDOW* w) {
    u8 nonce[24] = { 0 };
    int size = n - SEAL;
    uint64_t s;
    if (size <= 0) {
        return -1;
    }
    s = get64(p + 8);
    if (w->any && s <= w->top && (w->top - s >= 64 || (w->seen >> (w->top - s) & 1))) {
        return -1;
    }
    le64(nonce, s);
    if (crypto_aead_unlock(out, p + 16 + size, key, nonce, p, 16, p + 16, (size_t)size) != 0) {
        return -1;
    }
    if (!w->any || s > w->top) {
        w->seen = !w->any || s - w->top >= 64 ? 1 : w->seen << (s - w->top) | 1;
        w->top = s;
        w->any = 1;
    } else {
        w->seen |= 1ULL << (w->top - s);
    }
    return size;
}

static int header(u8* p, int type) {
    memcpy(p, "CFJM", 4);
    p[4] = (u8)type;
    return 5;
}

/* ---- spray ---- */

#define SOURCES 8

static void spray(double seconds, int ntargets, struct sockaddr_in* targets) {
    int src[SOURCES], i, k;
    long answers = 0, answer_bytes = 0, kinds[10] = { 0 }, floods = 0, welcomes = 0, refusals = 0, heres = 0;
    double start = now_ms(), next_flood = start + 2000;
    static u8 p[UDP_MOST], in[UDP_MOST];
    for (i = 0; i < SOURCES; i++) {
        char ip[16];
        snprintf(ip, sizeof ip, "127.0.0.%d", i + 2);
        src[i] = udp_socket(ip, 0);
    }
    while (!stopping && now_ms() - start < seconds * 1000) {
        struct pollfd fds[SOURCES];
        int flood = now_ms() >= next_flood ? 300 : 1;
        if (flood > 1) {
            floods++;
            next_flood += 2000 + rnd(2000);
        }
        for (k = 0; k < flood * SOURCES; k++) {
            int s = src[k % SOURCES], n, kind = (int)rnd(10);
            const struct sockaddr_in* to = &targets[rnd((unsigned)ntargets)];
            switch (kind) {
            case 0:     /* noise, any size: none, a few bytes, the largest a side reads and past it */
                n = odds(5) ? UDP_MOST : odds(50) ? WIRE_MOST + 1 + (int)rnd(200) : (int)rnd(WIRE_MOST + 1);
                noise(p, n);
                break;
            case 1:     /* a handshake packet of each type, at any length up to past its own */
                n = 5 + (int)rnd(120);
                noise(p, n);
                header(p, (int)rnd(16));
                if (rnd(2)) {
                    p[5] = PROTO, le64(p + 6, build);
                }
                break;
            case 2:     /* a well-formed hello under no key (from this network a host reads all of it) */
            case 3:     /* and one with a wrong tag */
                n = HELLO_SIZE;
                memset(p, 0, (size_t)n);
                header(p, T_HELLO);
                p[5] = PROTO, le64(p + 6, build);
                p[14] = (u8)rnd(2), p[15] = (u8)rnd(2), p[16] = (u8)rnd(20), p[17] = (u8)(rnd(4) ? rnd(11) : 255);
                le32(p + 18, odds(900) ? 59940 : (uint32_t)rnd64());
                p[22] = (u8)rnd(2);
                noise(p + 23, 12);
                noise(p + 43, 32);
                hello_tag(p, kind == 2 ? 0 : rnd64());
                if (odds(100)) {
                    n = 35 + (int)rnd(HELLO_SIZE - 35);     /* cut short */
                }
                break;
            case 4:     /* a ready whose cookie and MAC are made up */
                n = READY_SIZE;
                noise(p, n);
                header(p, T_READY);
                p[5] = PROTO, le64(p + 6, build);
                hello_tag(p, 0);
                break;
            case 5:     /* a LAN search */
                n = FIND_SIZE;
                header(p, T_FIND);
                p[5] = PROTO, le64(p + 6, odds(500) ? build : rnd64());
                break;
            case 6:     /* the joining side's packets, from a stranger: welcome, go, refusal */
                n = rnd(3) == 0 ? GO_SIZE : rnd(2) ? WELCOME_SIZE : 14;
                noise(p, n);
                header(p, n == GO_SIZE ? T_GO : n == WELCOME_SIZE ? T_WELCOME : T_REFUSE);
                p[5] = PROTO, le64(p + 6, build);
                break;
            default:    /* a packet that looks sealed: a token, a number, bytes and a MAC */
                n = SEAL + 1 + (int)rnd(WIRE_MOST - SEAL);
                noise(p, n);
                if (p[0] == 'C') {
                    p[0] = 'D';
                }
                break;
            }
            kinds[kind]++;
            send_to(s, to, p, n);
        }
        for (i = 0; i < SOURCES; i++) {
            fds[i].fd = src[i], fds[i].events = POLLIN;
        }
        if (poll(fds, SOURCES, 10) > 0) {
            for (i = 0; i < SOURCES; i++) {
                ssize_t got;
                while ((got = recv(src[i], in, sizeof in, MSG_DONTWAIT)) >= 0) {
                    answers++;
                    answer_bytes += got;
                    if (got >= 5 && memcmp(in, "CFJM", 4) == 0) {
                        welcomes += in[4] == T_WELCOME;
                        refusals += in[4] == T_REFUSE;
                        heres += in[4] == T_HERE;
                    }
                }
            }
        }
    }
    printf("spray: %.0f s, %ld packets (%ld bytes) in %ld floods and the rest, %ld answers (%ld bytes: %ld welcomes, "
           "%ld refusals, %ld LAN answers)%s\n", (now_ms() - start) / 1000, sent_packets, sent_bytes, floods, answers,
           answer_bytes, welcomes, refusals, heres, answer_bytes > sent_bytes ? ": MORE BACK THAN SENT" : "");
    printf("spray: kinds %ld noise, %ld cut, %ld hellos, %ld wrong tags, %ld readys, %ld searches, %ld strangers' "
           "answers, %ld sealed-looking\n", kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], kinds[5], kinds[6],
           kinds[7] + kinds[8] + kinds[9]);
}

/* ---- middle ---- */

#define LATE_MOST 8192
#define HELLOS 16

static struct {
    double due;
    int to_host;    /* else to the joining side */
    int seal_then;  /* sealed when sent (a stale copy), else bytes as they are */
    int n;
    u8 b[WIRE_MOST + 600];
} late[LATE_MOST];
static int nlate;

static int sj, sh;                      /* the sockets toward the joining side and toward the host */
static struct sockaddr_in joiner, host;
static int joiner_known;
static u8 sec_j[32], pub_j[32], sec_h[32], pub_h[32];
static u8 cookie_j[8], cookie_h[8];
static KEYS kj, kh;
static int have_kj, have_kh, gone;      /* the keys of each half; the go passed on */
static u8 hello_j[HELLO_SIZE];          /* the joining side's newest hello */
static int have_hello;
static struct {
    u8 body[HELLO_BODY];                /* the hello sent to the host for one of the joining side's */
} hellos[HELLOS];
static int nhellos;
static uint64_t seq_host, seq_joiner;   /* the numbers this side seals with, toward each */
static WINDOW from_j, from_h;
static int level;
static long passed, dropped, held, copies, stale, repeated, cut, forged, oversized, mutated, changed_copies, floods;
static long hs_passed, bad_open;

static void wire(int to_host, const u8* p, int n) {
    send_to(to_host ? sh : sj, to_host ? &host : &joiner, p, n);
}

static void later(double due, int to_host, int seal_then, const u8* p, int n) {
    if (nlate == LATE_MOST || n > (int)sizeof late[0].b) {
        return;
    }
    late[nlate].due = due;
    late[nlate].to_host = to_host;
    late[nlate].seal_then = seal_then;
    late[nlate].n = n;
    memcpy(late[nlate].b, p, (size_t)n);
    nlate++;
}

/* bytes sealed for one side with this side's next number toward it */
static int seal_for(int to_host, u8* out, const u8* data, int n) {
    return to_host ? seal(out, cookie_h, seq_host++, kh.jh, data, n) : seal(out, cookie_j, seq_joiner++, kj.hj, data, n);
}

static void change(u8* p, int n) {
    int k;
    for (k = 1 + (int)rnd(3); k > 0; k--) {
        p[rnd((unsigned)n)] ^= (u8)(1 + rnd(255));
    }
}

static void forge(int to_host) {
    u8 b[WIRE_MOST + 600];
    int n = odds(200) ? WIRE_MOST + 1 + (int)rnd(500) : SEAL + 1 + (int)rnd(WIRE_MOST - SEAL);
    noise(b, n);
    memcpy(b, to_host ? cookie_h : cookie_j, 8);
    if (odds(500)) {
        le64(b + 8, (to_host ? seq_host : seq_joiner) + rnd(8));   /* a number the side would take */
    }
    wire(to_host, b, n);
    if (n > WIRE_MOST) {
        oversized++;
    } else {
        forged++;
    }
}

/* a packet opened from one side, passed on to the other: as it is at level 0, else with the network's troubles */
static void pass_on(int to_host, u8* data, int n) {
    u8 b[WIRE_MOST + 600];
    int m;
    double t = now_ms();
    passed++;
    if (level >= 2 && odds(3)) {
        change(data, n);                /* inside the seal: the other side reads changed bytes */
        mutated++;
    }
    if (level >= 2 && odds(3)) {
        u8 c[WIRE_MOST];
        memcpy(c, data, (size_t)n);
        change(c, n);
        m = seal_for(to_host, b, c, n);
        wire(to_host, b, m);
        changed_copies++;
    }
    if (level >= 1) {
        if (odds(10)) {
            dropped++;
            return;
        }
        if (odds(20)) {
            stale++;                    /* sent again later, sealed anew: an old input or ack, accepted */
            later(t + 150 + rnd(650), to_host, 1, data, n);
        }
        if (odds(20)) {
            copies++;                   /* a copy now, sealed anew */
            m = seal_for(to_host, b, data, n);
            wire(to_host, b, m);
        }
    }
    m = seal_for(to_host, b, data, n);
    if (level >= 1 && odds(30)) {
        held++;                         /* held back: sent after newer ones */
        later(t + 20 + rnd(130), to_host, 0, b, m);
        return;
    }
    wire(to_host, b, m);
    if (level >= 1) {
        if (odds(20)) {
            repeated++;                 /* the same bytes again: the side's window drops them */
            wire(to_host, b, m);
        }
        if (odds(10)) {
            cut++;
            wire(to_host, b, 1 + (int)rnd((unsigned)m - 1));
        }
        if (odds(10)) {
            forge(to_host);
        }
    }
}

static void flush_late(void) {
    double t = now_ms();
    int i = 0;
    while (i < nlate) {
        if (late[i].due <= t) {
            if (late[i].seal_then) {
                u8 b[WIRE_MOST + 600];
                int m = seal_for(late[i].to_host, b, late[i].b, late[i].n);
                wire(late[i].to_host, b, m);
            } else {
                wire(late[i].to_host, late[i].b, late[i].n);
            }
            late[i] = late[--nlate];
        } else {
            i++;
        }
    }
}

/* the joining side's handshake: hellos on to the host as this side's own, its ready once the host's welcome came */
static void from_joiner_handshake(const u8* p, int n) {
    int i;
    if (p[4] == T_HELLO && n == HELLO_SIZE) {
        u8 h[HELLO_SIZE];
        memcpy(hello_j, p, HELLO_SIZE);
        have_hello = 1;
        memcpy(h, p, HELLO_SIZE);
        memcpy(h + 43, pub_h, 32);
        hello_tag(h, 0);
        memcpy(hellos[nhellos % HELLOS].body, h, HELLO_BODY);
        nhellos++;
        wire(1, h, HELLO_SIZE);
        hs_passed++;
    } else if (p[4] == T_READY && n == READY_SIZE && have_kj && have_kh && memcmp(p + 75, cookie_j, 8) == 0 &&
               mac_ok(p, READY_MAC, kj.mac_jh)) {
        /* the hello the host welcomed: the one with this ready's time and nonce */
        for (i = 0; i < HELLOS && i < nhellos; i++) {
            const u8* body = hellos[i].body;
            if (memcmp(body + 23, p + 23, 12) == 0) {
                u8 r[READY_SIZE];
                memcpy(r, body, HELLO_BODY);
                r[4] = T_READY;
                memcpy(r + 75, cookie_h, 8);
                memcpy(r + 83, p + 83, 9);  /* the delay and the layout */
                mac_put(r, READY_MAC, kh.mac_jh);
                wire(1, r, READY_SIZE);
                hs_passed++;
                return;
            }
        }
    }
}

/* the host's: its welcome to the joining side as this side's own, its go the same, a refusal as it is */
static void from_host_handshake(const u8* p, int n) {
    if (p[4] == T_WELCOME && n == WELCOME_SIZE && have_hello && !gone) {
        u8 w[WELCOME_SIZE];
        KEYS k;
        if (!keys_make(&k, sec_h, p + 55, p + 55, pub_h) || !mac_ok(p, WELCOME_MAC, k.mac_hj)) {
            return;
        }
        kh = k, have_kh = 1;
        memcpy(cookie_h, p + 46, 8);
        if (!keys_make(&kj, sec_j, hello_j + 43, pub_j, hello_j + 43)) {
            return;
        }
        have_kj = 1;
        memcpy(w, p, WELCOME_SIZE);
        memcpy(w + 46, cookie_j, 8);
        memcpy(w + 55, pub_j, 32);
        mac_put(w, WELCOME_MAC, kj.mac_hj);
        wire(0, w, WELCOME_SIZE);
        hs_passed++;
    } else if (p[4] == T_GO && n == GO_SIZE && have_kh && have_kj && memcmp(p + 5, cookie_h, 8) == 0 &&
               mac_ok(p, GO_MAC, kh.mac_hj)) {
        u8 g[GO_SIZE];
        memcpy(g, p, GO_SIZE);
        memcpy(g + 5, cookie_j, 8);
        mac_put(g, GO_MAC, kj.mac_hj);
        wire(0, g, GO_SIZE);
        gone = 1;
        hs_passed++;
    } else if (p[4] == T_REFUSE && n == 14) {
        wire(0, p, n);
    }
}

static void middle(double seconds, unsigned port, const char* host_at, int lvl) {
    static u8 p[UDP_MOST];
    u8 out[WIRE_MOST];
    double start = now_ms(), next_flood = start + 3000;
    level = lvl;
    if (!address(host_at, &host)) {
        fprintf(stderr, "test_net_hostile: %s is not ip:port\n", host_at);
        exit(2);
    }
    sj = udp_socket("127.0.0.1", port);
    sh = udp_socket("127.0.0.1", 0);
    noise(sec_j, 32), noise(sec_h, 32), noise(cookie_j, 8);
    cookie_j[0] = cookie_j[0] == 'C' ? 'D' : cookie_j[0];
    crypto_x25519_public_key(pub_j, sec_j);
    crypto_x25519_public_key(pub_h, sec_h);
    while (!stopping && now_ms() - start < seconds * 1000) {
        struct pollfd fds[2] = { { sj, POLLIN, 0 }, { sh, POLLIN, 0 } };
        int i;
        flush_late();
        if (level >= 1 && gone && now_ms() >= next_flood) {
            int k;
            floods++;
            for (k = 0; k < 200; k++) {
                forge(k & 1);
            }
            next_flood += 2000 + rnd(3000);
        }
        if (poll(fds, 2, nlate ? 1 : 5) <= 0) {
            continue;
        }
        for (i = 0; i < 2; i++) {
            struct sockaddr_in from;
            socklen_t fl = sizeof from;
            ssize_t got;
            while ((got = recvfrom(fds[i].fd, p, sizeof p, MSG_DONTWAIT, (struct sockaddr*)&from, &fl)) >= 0) {
                int n = (int)got, size;
                if (i == 0) {
                    if (!joiner_known) {
                        joiner = from, joiner_known = 1;
                        printf("middle: the joining side is at 127.0.0.1:%u\n", ntohs(from.sin_port));
                        fflush(stdout);
                    } else if (from.sin_port != joiner.sin_port || from.sin_addr.s_addr != joiner.sin_addr.s_addr) {
                        continue;
                    }
                    if (n >= 5 && memcmp(p, "CFJM", 4) == 0) {
                        from_joiner_handshake(p, n);
                    } else if (have_kj && have_kh && n > SEAL && n <= WIRE_MOST && memcmp(p, cookie_j, 8) == 0) {
                        if ((size = unseal(out, p, n, kj.jh, &from_j)) > 0) {
                            pass_on(1, out, size);
                        } else {
                            bad_open++;
                        }
                    }
                } else {
                    if (from.sin_port != host.sin_port || from.sin_addr.s_addr != host.sin_addr.s_addr) {
                        continue;
                    }
                    if (n >= 5 && memcmp(p, "CFJM", 4) == 0) {
                        if (joiner_known) {
                            from_host_handshake(p, n);
                        }
                    } else if (have_kj && have_kh && n > SEAL && n <= WIRE_MOST && memcmp(p, cookie_h, 8) == 0) {
                        if ((size = unseal(out, p, n, kh.hj, &from_h)) > 0) {
                            pass_on(0, out, size);
                        } else {
                            bad_open++;
                        }
                    }
                }
                fl = sizeof from;
            }
        }
    }
    printf("middle: %.0f s, level %d, handshake %ld passed%s; %ld packets passed on, %ld dropped, %ld held back, %ld "
           "copies, %ld stale, %ld repeated, %ld cut, %ld forged, %ld oversized, %ld floods, %ld changed inside, "
           "%ld changed copies; %ld that didn't open\n", (now_ms() - start) / 1000, level, hs_passed,
           gone ? "" : " (NO GO)", passed, dropped, held, copies, stale, repeated, cut, forged, oversized, floods,
           mutated, changed_copies, bad_open);
}

/* ---- relay ---- */

#define RELAY_SENDERS 16

static void relay(double seconds, unsigned port) {
    static u8 p[UDP_MOST];
    u8 b[WIRE_MOST + 600];
    struct sockaddr_in host_at, sender[RELAY_SENDERS];
    int sr = udp_socket("127.0.0.1", port), sp = udp_socket("127.0.0.1", port + 1), have_host = 0, given = 0;
    int nsenders = 0, locked = -1, first_said = 0, i;
    long opens = 0, keeps = 0, locks = 0, closes = 0, sends = 0, froms = 0, junk = 0, bad = 0;
    u8 secret[8];
    double start = now_ms(), next_junk = start + 500;
    noise(secret, 8);
    while (!stopping && now_ms() - start < seconds * 1000) {
        struct pollfd fds[2] = { { sr, POLLIN, 0 }, { sp, POLLIN, 0 } };
        if (have_host && now_ms() >= next_junk) {
            int k, n;
            for (k = 0; k < 20; k++) {
                int kind = (int)rnd(6);
                memcpy(b, "CFJR", 4);
                switch (kind) {
                case 0:     /* a place it didn't ask for, or at any length */
                    n = odds(500) ? 24 : (int)rnd(40);
                    noise(b + 4, n > 4 ? n - 4 : 0);
                    if (n > 4) {
                        b[4] = 2;
                    }
                    break;
                case 1:     /* a sender's packet cut to its head or shorter */
                    n = 4 + (int)rnd(4);
                    b[4] = 4;
                    noise(b + 5, n - 5 > 0 ? n - 5 : 0);
                    break;
                case 2:     /* noise from a sender that isn't there, or from the locked one */
                    n = 7 + (int)rnd(WIRE_MOST - 7);
                    b[4] = 4;
                    noise(b + 5, n - 5);
                    if (locked >= 0 && odds(300)) {
                        b[5] = (u8)(locked >> 8), b[6] = (u8)locked;
                    }
                    break;
                case 3:     /* a hello from a sender that isn't there */
                    n = 7 + HELLO_SIZE;
                    b[4] = 4;
                    b[5] = (u8)rnd(256), b[6] = (u8)rnd(256);
                    memset(b + 7, 0, HELLO_SIZE);
                    header(b + 7, T_HELLO);
                    b[12] = PROTO, le64(b + 13, build);
                    noise(b + 7 + 23, 12), noise(b + 7 + 43, 32);
                    hello_tag(b + 7, rnd(2) ? 0 : rnd64());
                    break;
                case 4:     /* a type it doesn't know, any length; or the largest it reads and past it */
                    n = odds(200) ? WIRE_MOST + (int)rnd(500) : 5 + (int)rnd(64);
                    noise(b + 4, n - 4);
                    break;
                default:    /* not the relay's at all */
                    n = 1 + (int)rnd(64);
                    noise(b, n);
                    break;
                }
                send_to(sr, &host_at, b, n);
                junk++;
            }
            next_junk += 100 + rnd(400);
        }
        if (poll(fds, 2, 5) <= 0) {
            continue;
        }
        for (i = 0; i < 2; i++) {
            struct sockaddr_in from;
            socklen_t fl = sizeof from;
            ssize_t got;
            while ((got = recvfrom(fds[i].fd, p, sizeof p, MSG_DONTWAIT, (struct sockaddr*)&from, &fl)) >= 0) {
                int n = (int)got, k;
                fl = sizeof from;
                if (i == 1) {
                    /* at the place: a sender's packet, to the host as FROM */
                    for (k = 0; k < nsenders && (sender[k].sin_port != from.sin_port ||
                                                 sender[k].sin_addr.s_addr != from.sin_addr.s_addr); k++) {
                    }
                    if (k == nsenders) {
                        if (nsenders == RELAY_SENDERS) {
                            continue;
                        }
                        sender[nsenders++] = from;
                        if (ntohs(from.sin_port) != 0 && from.sin_addr.s_addr == htonl(INADDR_LOOPBACK) && !first_said) {
                            printf("relay: the first sender is at 127.0.0.1:%u\n", ntohs(from.sin_port));
                            first_said = 1;
                        }
                    }
                    if (!given || n > WIRE_MOST) {
                        continue;
                    }
                    memcpy(b, "CFJR", 4);
                    b[4] = 4, b[5] = 0, b[6] = (u8)(k + 1);
                    memcpy(b + 7, p, (size_t)n);
                    send_to(sr, &host_at, b, n + 7);
                    froms++;
                    continue;
                }
                if (n < 5 || memcmp(p, "CFJR", 4) != 0) {
                    bad++;
                    continue;
                }
                if (p[4] == 1 && n == 32 && p[5] == 1) {
                    opens++;
                    if (!given || (from.sin_port == host_at.sin_port && from.sin_addr.s_addr == host_at.sin_addr.s_addr)) {
                        host_at = from, have_host = 1;
                        memcpy(b, "CFJR", 4);
                        b[4] = 2, b[5] = 1;
                        memcpy(b + 6, p + 6, 8);
                        b[14] = (u8)((port + 1) >> 8), b[15] = (u8)(port + 1);
                        memcpy(b + 16, secret, 8);
                        send_to(sr, &host_at, b, 24);
                        given = 1;
                    }
                } else if (n >= 13 && memcmp(p + 5, secret, 8) == 0) {
                    if (p[4] == 3 && n > 15) {
                        int id = p[13] << 8 | p[14];
                        if (id >= 1 && id <= nsenders) {
                            send_to(sp, &sender[id - 1], p + 15, n - 15);
                            sends++;
                        } else {
                            bad++;
                        }
                    } else if (p[4] == 5) {
                        keeps++;
                    } else if (p[4] == 6 && n == 15) {
                        locks++;
                        locked = p[13] << 8 | p[14];
                    } else if (p[4] == 7) {
                        closes++;
                    } else {
                        bad++;
                    }
                } else {
                    bad++;
                }
            }
        }
    }
    printf("relay: %.0f s, %ld opens%s, %ld keeps, %ld locks (sender %d), %ld closes, %ld packets to the host and %ld "
           "from it, %ld junk at it, %ld it sent that the relay couldn't read\n", (now_ms() - start) / 1000, opens,
           given ? "" : " (NO PLACE)", keeps, locks, locked, closes, froms, sends, junk, bad);
}

int main(int argc, char** argv) {
    const char* e;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    setvbuf(stdout, NULL, _IOLBF, 0);
    seed = (e = getenv("HOSTILE_SEED")) != NULL ? strtoull(e, NULL, 0) : (uint64_t)time(NULL) ^ (uint64_t)getpid() << 32;
    build = (e = getenv("HOSTILE_GAME_ID")) != NULL ? strtoull(e, NULL, 16) : rnd64();
    for (e = getenv("HOSTILE_RENDER") != NULL ? getenv("HOSTILE_RENDER") : "native"; *e != 0; e++) {
        build = (build ^ (u8)*e) * 0x100000001B3ULL;     /* net_build_id's */
    }
    printf("test_net_hostile: %s, seed 0x%llx\n", argc > 1 ? argv[1] : "?", (unsigned long long)seed);
    if (argc >= 4 && strcmp(argv[1], "spray") == 0) {
        struct sockaddr_in to[16];
        int i, n = 0;
        for (i = 3; i < argc && n < 16; i++) {
            if (!address(argv[i], &to[n++])) {
                fprintf(stderr, "test_net_hostile: %s is not ip:port\n", argv[i]);
                return 2;
            }
        }
        spray(atof(argv[2]), n, to);
        return 0;
    }
    if (argc == 6 && strcmp(argv[1], "middle") == 0) {
        middle(atof(argv[2]), (unsigned)atoi(argv[3]), argv[4], atoi(argv[5]));
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "relay") == 0) {
        relay(atof(argv[2]), (unsigned)atoi(argv[3]));
        return 0;
    }
    fprintf(stderr, "usage: test_net_hostile spray SECONDS ADDR... | middle SECONDS PORT HOST LEVEL | relay SECONDS PORT\n");
    return 2;
}
