/* mister_movie.c  The movie read and decoded ahead of the game by a thread on the second CPU: the file is read once,
   its sound and video taken apart together, and the frames decoded into rows the GPU takes as they are. On the game's
   thread a frame took up to 30 ms. The game waits for a frame that isn't there yet, so it sees the same frames at the
   same blanks however fast they're made. It wants the first a blank after it opens the movie: so the attract's, the
   one movie a disc has, is begun before it's asked for, at the start and each time it has played. */
#define _GNU_SOURCE /* pthread_setname_np */

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "mister_movie.h"
#include "mister_sched.h"
#include "movie_ahead.h"
#include "sfd_dec.h"

#define FRAMES 8              /* decoded ahead, the two the game may still be drawing from among them */
#define FRAMES_KEPT 2
#define SOUND_KEEP 0x10000u   /* bytes kept below the sound's last read */
#define SOUND_SOME 0x4000u    /* had ready above it before more frames: the next read or two, never waited for */
#define SOUND_AHEAD 0x10000u  /* and once the frames are */
#ifdef CFJ_US
#define ATTRACT "movie\\all_d1_e.sfd"
#elif defined(CFJ_EU)
#define ATTRACT "movie\\all_d1_p.sfd"
#else
#define ATTRACT "movie\\all_d1.sfd"
#endif
#define ATTRACT_W 320         /* (src/movie.c's frames of it) */
#define ATTRACT_H 448

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t to_thread = PTHREAD_COND_INITIALIZER, to_game = PTHREAD_COND_INITIALIZER;

/* the movie asked for (under lock) */
static struct {
    int playing;              /* asked for, and the thread not yet done with it */
    int stop;
    int ready;                /* 1: its header read, -1: not a movie */
    int handle;
    uint32_t ofst, size;
    int w, h;                 /* the frames the game takes */
    int movie_w, movie_h;
    uint32_t rate_num, rate_den;
    uint32_t made, freed;     /* frames decoded, and those the game is done with */
    int video_end, file_end;
    uint32_t waits;
    uint64_t wait_ns, wait_most;
} mv;

static uint32_t *frames[FRAMES];
static size_t frame_bytes;

/* the sound's bytes from base, len of them (under lock) */
static struct {
    uint8_t *bytes;
    uint32_t base, len, room;
    uint32_t want;            /* the end of the last read */
} sound;

static DISC_READER *reader;
static int attract = -1; /* the attract's movie, its own handle; -1: none */
static int begun;        /* it plays before the game has asked for it (under lock) */
static uint32_t first;   /* where frame 0 is in frames: after the last movie's last two, which may still be drawn */

static int read_file(void *user, uint32_t ofst, void *buf, uint32_t size)
{
    (void)user;
    return disc_reader_read(reader, mv.handle, mv.ofst + ofst, buf, size);
}

static void sound_put(void *user, const uint8_t *p, uint32_t n)
{
    (void)user;
    pthread_mutex_lock(&lock);
    if (sound.len + n > sound.room) {
        uint32_t room = sound.room != 0 ? sound.room : 0x40000;
        uint8_t *b;

        while (room < sound.len + n) {
            room *= 2;
        }
        b = realloc(sound.bytes, room);
        if (b == NULL) {
            host_fatal("movie: no room for its sound");
        }
        sound.bytes = b;
        sound.room = room;
    }
    memcpy(sound.bytes + sound.len, p, n);
    sound.len += n;
    pthread_cond_signal(&to_game);
    pthread_mutex_unlock(&lock);
}

static void play(void)
{
    SFD_DEC *d = sfd_dec_open_host(read_file, NULL, mv.size, sound_put, NULL);

    pthread_mutex_lock(&lock);
    if (d != NULL) {
        sfd_dec_info(d, &mv.movie_w, &mv.movie_h, &mv.rate_num, &mv.rate_den);
    }
    mv.ready = d != NULL ? 1 : -1;
    pthread_cond_signal(&to_game);
    while (d != NULL && !mv.stop) {
        int room = !mv.video_end && mv.made - mv.freed < (begun ? FRAMES - FRAMES_KEPT : FRAMES);

        /* (what the game's thread waits for first: the sound, then the frames) */
        if (!mv.file_end && sound.base + sound.len < sound.want + (room ? SOUND_SOME : SOUND_AHEAD)) {
            int end;

            pthread_mutex_unlock(&lock);
            end = sfd_dec_demux(d) < 0;
            pthread_mutex_lock(&lock);
            mv.file_end = end;
            pthread_cond_signal(&to_game);
        } else if (room) {
            uint32_t *to = frames[(first + mv.made) % FRAMES];
            int got;

            pthread_mutex_unlock(&lock);
            got = sfd_dec_next(d);
            if (got) {
                sfd_dec_rows(d, to, mv.w, mv.h, MOVIE_PAD);
            }
            pthread_mutex_lock(&lock);
            mv.made += got != 0;
            mv.video_end = !got;
            pthread_cond_signal(&to_game);
        } else {
            pthread_cond_wait(&to_thread, &lock);
        }
    }
    mv.playing = 0;
    pthread_cond_signal(&to_game);
    pthread_mutex_unlock(&lock);
    sfd_dec_close(d);
}

static void *player(void *arg)
{
    (void)arg;
    mister_on_cpu(1);
    reader = disc_reader_open();
    for (;;) {
        pthread_mutex_lock(&lock);
        while (!mv.playing) {
            pthread_cond_wait(&to_thread, &lock);
        }
        pthread_mutex_unlock(&lock);
        play();
    }
    return NULL;
}

static void stop(void)
{
    pthread_mutex_lock(&lock);
    if (mv.playing) {
        mv.stop = 1;
        pthread_cond_signal(&to_thread);
        while (mv.playing) {
            pthread_cond_wait(&to_game, &lock);
        }
        if (!begun) {
            host_log("movie: %u frames decoded ahead; the game waited for %u, %.1f ms in all, %.1f at most", mv.made,
                     mv.waits, mv.wait_ns / 1e6, mv.wait_most / 1e6);
        }
    }
    begun = 0;
    pthread_mutex_unlock(&lock);
}

static void start(int handle, uint32_t ofst, uint32_t size, int w, int h, int early)
{
    size_t bytes = (size_t)(w + MOVIE_PAD) * (size_t)(h + MOVIE_PAD) * 4;
    int i;

    stop();
    for (i = 0; i < FRAMES && bytes > frame_bytes; i++) {
        free(frames[i]);
        frames[i] = malloc(bytes);
        if (frames[i] == NULL) {
            host_fatal("movie: no room for its frames");
        }
    }
    frame_bytes = bytes > frame_bytes ? bytes : frame_bytes;
    pthread_mutex_lock(&lock);
    first = (first + mv.freed + FRAMES_KEPT) % FRAMES;
    begun = early;
    memset(&mv, 0, sizeof mv);
    mv.handle = handle;
    mv.ofst = ofst;
    mv.size = size;
    mv.w = w;
    mv.h = h;
    mv.playing = 1;
    sound.base = sound.len = 0;
    sound.want = 0;
    pthread_cond_signal(&to_thread);
    pthread_mutex_unlock(&lock);
}

static void begin_attract(void)
{
    if (attract >= 0) {
        start(attract, 0, disc_size(attract), ATTRACT_W, ATTRACT_H, 1);
    }
}

static void ahead_close(void)
{
    stop();
    begin_attract();
}

static int ahead_open(int handle, uint32_t ofst, uint32_t size, int w, int h)
{
    int ok;

    if (!begun || ofst != 0 || w != ATTRACT_W || h != ATTRACT_H || !disc_same(handle, attract)) {
        start(handle, ofst, size, w, h, 0);
    }
    pthread_mutex_lock(&lock);
    begun = 0;
    pthread_cond_signal(&to_thread);
    while (mv.ready == 0) {
        pthread_cond_wait(&to_game, &lock);
    }
    ok = mv.ready > 0;
    pthread_mutex_unlock(&lock);
    return ok;
}

static void ahead_info(int *w, int *h, uint32_t *rate_num, uint32_t *rate_den)
{
    *w = mv.movie_w;
    *h = mv.movie_h;
    *rate_num = mv.rate_num;
    *rate_den = mv.rate_den;
}

static const uint32_t *ahead_frame(uint32_t no)
{
    const uint32_t *rows;

    pthread_mutex_lock(&lock);
    if (no + 1 > mv.freed + FRAMES_KEPT) {
        mv.freed = no + 1 - FRAMES_KEPT;
        pthread_cond_signal(&to_thread);
    }
    if (mv.made <= no && !mv.video_end) {
        uint64_t t = host_clock_ns();

        while (mv.made <= no && !mv.video_end) {
            pthread_cond_wait(&to_game, &lock);
        }
        t = host_clock_ns() - t;
        mv.waits++;
        mv.wait_ns += t;
        mv.wait_most = t > mv.wait_most ? t : mv.wait_most;
    }
    rows = no < mv.made ? frames[(first + no) % FRAMES] : NULL;
    pthread_mutex_unlock(&lock);
    return rows;
}

static int ahead_sound(void *user, uint32_t ofst, void *buf, uint32_t size)
{
    uint32_t have;

    (void)user;
    pthread_mutex_lock(&lock);
    if (ofst < sound.base) {
        pthread_mutex_unlock(&lock);
        return -1; /* (gone: the sound reads forward only) */
    }
    if (ofst + size > sound.want) {
        sound.want = ofst + size;
        pthread_cond_signal(&to_thread);
    }
    while (sound.base + sound.len < ofst + size && !mv.file_end && mv.playing) {
        pthread_cond_wait(&to_game, &lock);
    }
    if (ofst - sound.base > SOUND_KEEP * 2 && ofst - sound.base - SOUND_KEEP <= sound.len) {
        uint32_t drop = ofst - sound.base - SOUND_KEEP;

        memmove(sound.bytes, sound.bytes + drop, sound.len - drop);
        sound.base += drop;
        sound.len -= drop;
    }
    have = ofst < sound.base + sound.len ? sound.base + sound.len - ofst : 0;
    have = have < size ? have : size;
    if (have != 0) {
        memcpy(buf, sound.bytes + (ofst - sound.base), have);
    }
    pthread_mutex_unlock(&lock);
    return (int)have;
}

static const MOVIE_AHEAD ahead = { ahead_open, ahead_info, ahead_frame, ahead_sound, ahead_close };

void mister_movie_start(void)
{
    pthread_t t;

    if (pthread_create(&t, NULL, player, NULL) == 0) {
        pthread_setname_np(t, "cfj-movie");
        pthread_detach(t);
        movie_ahead = &ahead;
        attract = disc_open(ATTRACT);
        begin_attract();
    }
}

void mister_movie_hold(int on)
{
    static int held;

    if (on && movie_ahead == &ahead) {
        stop();
        movie_ahead = NULL;
        held = 1;
    } else if (!on && held) {
        held = 0;
        movie_ahead = &ahead;
        begin_attract();
    }
}
