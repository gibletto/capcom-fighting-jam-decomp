/*
 * osc.c  The fight's state sent over UDP as OSC (docs/OSC.md), for scoreboards, lights and visuals: off until
 * cfj.cfg's osc (or CFJ_OSC) names where to send it. One bundle a frame when something changed, once a second else;
 * sent from a thread of its own on Linux, never waited for
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "osc.h"
#include "front.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET osc_sock_t;
#define OSC_BAD INVALID_SOCKET
#define osc_closesock(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int osc_sock_t;
#define OSC_BAD (-1)
#define osc_closesock(s) close(s)
#endif

/* the characters' names by pl_type (include/player.h) */
static const char *const pl_name[48] = {
    [0x00] = "Ryu",     [0x02] = "Chun-Li", [0x03] = "Guile",    [0x04] = "Zangief", [0x0A] = "M. Bison",
    [0x0B] = "Sakura",  [0x10] = "Hauzer",  [0x11] = "Hydron",   [0x12] = "Guy",     [0x13] = "Rose",
    [0x14] = "Karin",   [0x15] = "Pyron",   [0x16] = "Demitri",  [0x18] = "Anakaris", [0x19] = "Jedah",
    [0x1A] = "Alex",    [0x1B] = "Urien",   [0x1C] = "Leo",      [0x1D] = "Kenji",   [0x1F] = "Felicia",
    [0x22] = "Ingrid",  [0x2C] = "Yun",     [0x2D] = "Shin Akuma",
};

static osc_sock_t sock = OSC_BAD;
#ifdef _WIN32
static int wsa_up;
#endif
static struct sockaddr_in dst;

/* the last state sent, and the frames since */
static HOST_FIGHT last;
static int last_active = -1, quiet;
static uint32_t frame;

/* one bundle a frame: 8-byte "#bundle", the time tag, then each message after its size */
static char buf[1472]; /* one Ethernet frame's */
static int pos, msg_at;

#ifndef _WIN32
static pthread_t sender;
static pthread_mutex_t box_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t box_full = PTHREAD_COND_INITIALIZER;
static char box[sizeof buf];
static int box_len, sender_on, stopping;

static void *send_thread(void *arg)
{
    char out[sizeof buf];
    int n;

    (void)arg;
    for (;;) {
        pthread_mutex_lock(&box_lock);
        while (box_len == 0 && !stopping) {
            pthread_cond_wait(&box_full, &box_lock);
        }
        if (stopping) {
            pthread_mutex_unlock(&box_lock);
            return NULL;
        }
        n = box_len;
        memcpy(out, box, (size_t)n);
        box_len = 0;
        pthread_mutex_unlock(&box_lock);
        sendto(sock, out, (size_t)n, 0, (struct sockaddr *)&dst, sizeof dst);
    }
}
#endif

static void send_bundle(void)
{
    if (pos > (int)sizeof buf) {
        return; /* too big for one frame: never, with the messages there are */
    }
#ifndef _WIN32
    if (sender_on) {
        /* a bundle not yet sent is replaced by the newer one */
        pthread_mutex_lock(&box_lock);
        memcpy(box, buf, (size_t)pos);
        box_len = pos;
        pthread_cond_signal(&box_full);
        pthread_mutex_unlock(&box_lock);
        return;
    }
#endif
    sendto(sock, buf, pos, 0, (struct sockaddr *)&dst, sizeof dst);
}

static void o_pad(void)
{
    while (pos & 3) {
        buf[pos++] = 0;
    }
}

static void o_raw(const void *p, int n)
{
    if (pos + n <= (int)sizeof buf) {
        memcpy(buf + pos, p, (size_t)n);
    }
    pos += n;
}

static void o_str(const char *s)
{
    o_raw(s, (int)strlen(s) + 1);
    o_pad();
}

static void o_u32(uint32_t v)
{
    v = htonl(v);
    o_raw(&v, 4);
}

static void o_f32(float v)
{
    uint32_t u;

    memcpy(&u, &v, 4);
    o_u32(u);
}

static void msg_begin(const char *path, const char *tag)
{
    char tags[3] = { ',', tag[0], 0 };

    msg_at = pos;
    pos += 4;
    o_str(path);
    o_str(tags);
}

static void msg_end(void)
{
    uint32_t n = htonl((uint32_t)(pos - msg_at - 4));

    if (msg_at + 4 <= (int)sizeof buf) {
        memcpy(buf + msg_at, &n, 4);
    }
}

static void send_i(const char *path, int32_t v)
{
    msg_begin(path, "i");
    o_u32((uint32_t)v);
    msg_end();
}

static void send_f(const char *path, float v)
{
    msg_begin(path, "f");
    o_f32(v);
    msg_end();
}

static void send_s(const char *path, const char *s)
{
    msg_begin(path, "s");
    o_str(s);
    msg_end();
}

static float part(int v, int max)
{
    float f = max > 0 ? (float)v / (float)max : 0.f;

    return f < 0.f ? 0.f : f > 1.f ? 1.f : f;
}

static void add_player(int side, const HOST_FIGHTER *w)
{
    char path[24];

#define P(name) (snprintf(path, sizeof path, "/cfj/p%d/%s", side + 1, name), path)
    send_f(P("health"), part(w->vital, w->vital_max));
    send_i(P("vital"), w->vital);
    send_i(P("char"), w->pl_type);
    send_s(P("name"), w->pl_type >= 0 && w->pl_type < 48 && pl_name[w->pl_type] != NULL ? pl_name[w->pl_type] : "?");
    send_i(P("super"), w->super);
    send_f(P("stun"), part(w->stun, w->stun_max));
    send_i(P("rounds"), w->rounds);
    send_i(P("ko"), w->dead);
    send_i(P("active"), w->in);
#undef P
}

/* where to send: CFJ_OSC, else cfj.cfg's osc, as HOST or HOST:PORT (9000) */
static int where(char *host, int size, int *port)
{
    const char *v = getenv("CFJ_OSC");
    const char *colon;

    if (v == NULL) {
        v = config_get("osc");
    }
    if (v == NULL || *v == 0 || strcmp(v, "off") == 0 || strcmp(v, "0") == 0) {
        return 0;
    }
    colon = strrchr(v, ':');
    *port = colon != NULL ? atoi(colon + 1) : 9000;
    snprintf(host, (size_t)size, "%.*s", colon != NULL ? (int)(colon - v) : (int)strlen(v), v);
    return *port > 0 && *port < 65536;
}

void osc_init(void)
{
    char host[256];
    int port;
    struct addrinfo hints, *ai = NULL;

    if (!where(host, sizeof host, &port)) {
        return;
    }
#ifdef _WIN32
    {
        WSADATA wsa;

        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            host_log("osc: no sockets");
            return;
        }
        wsa_up = 1;
    }
#endif
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host, NULL, &hints, &ai) != 0 || ai == NULL) {
        host_log("osc: %s not found", host);
        osc_close();
        return;
    }
    memcpy(&dst, ai->ai_addr, sizeof dst);
    dst.sin_port = htons((unsigned short)port);
    freeaddrinfo(ai);
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == OSC_BAD) {
        host_log("osc: no socket");
        osc_close();
        return;
    }
    /* never wait to send: a frame's state is dropped rather than the frame held */
#ifdef _WIN32
    {
        u_long on = 1;

        ioctlsocket(sock, FIONBIO, &on);
    }
#else
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL) | O_NONBLOCK);
    sender_on = pthread_create(&sender, NULL, send_thread, NULL) == 0;
#endif
    host_log("osc: sending to %s:%d", host, port);
}

int osc_on(void)
{
    return sock != OSC_BAD;
}

void osc_update(void)
{
    HOST_FIGHT f;
    int active;

    if (sock == OSC_BAD) {
        return;
    }
    frame++;
    memset(&f, 0, sizeof f);
    active = host_fight(&f);
    if (!active) {
        memset(&f, 0, sizeof f);
    }
    /* only when something changed, and once a second so a receiver started late catches up */
    if (active == last_active && memcmp(&f, &last, sizeof f) == 0 && ++quiet < 60) {
        return;
    }
    last = f;
    last_active = active;
    quiet = 0;

    pos = 0;
    o_str("#bundle");
    o_u32(0);
    o_u32(1); /* the time tag "immediately" */
    send_i("/cfj/frame", (int32_t)frame);
    send_s("/cfj/mode", front_program >= 0 ? front_programs[front_program].name : "none");
    send_i("/cfj/active", active);
    if (active) {
        add_player(0, &f.pl[0]);
        add_player(1, &f.pl[1]);
        send_i("/cfj/time", f.round_time);
        send_i("/cfj/round/no", f.round_no);
        send_i("/cfj/round/timeover", f.time_over);
        send_i("/cfj/round/winner", f.winner);
        send_i("/cfj/training", f.training);
    }
    send_bundle();
}

void osc_close(void)
{
#ifndef _WIN32
    if (sender_on) {
        pthread_mutex_lock(&box_lock);
        stopping = 1;
        pthread_cond_signal(&box_full);
        pthread_mutex_unlock(&box_lock);
        pthread_join(sender, NULL);
        sender_on = 0;
    }
#endif
    if (sock != OSC_BAD) {
        osc_closesock(sock);
        sock = OSC_BAD;
    }
#ifdef _WIN32
    if (wsa_up) {
        WSACleanup();
        wsa_up = 0;
    }
#endif
}
