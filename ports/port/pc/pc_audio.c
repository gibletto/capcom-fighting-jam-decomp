/* pc_audio.c  The PC's sound out: each frame's samples (port/snd) queued to SDL's default output, about three frames
   ahead, played up to 0.5% faster or slower to hold the queue there against the drift between the frames' timer and
   the output's clock. Where the queue runs dry (a pause, a slow frame), silence fills it and the next frame fades in.
   The queue and its stretch follow another port's front end (NOTICE.md). */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#include "host.h"
#include "pc_audio.h"
#include "snd.h"

#define TARGET 3.0 /* frames kept queued */
#define FADE 128   /* samples brought up from silence after the queue ran dry */

static SDL_AudioStream *out;
static double level = -1; /* the queue, smoothed, in frames */
static int played, dry, dropped;
static int volume = 100;
#define OUTPUTS 32
static char outputs[OUTPUTS][128]; /* the outputs as last listed */
static int outputs_n;

/* the output named (a part of its name, any case), or the default */
static SDL_AudioDeviceID find_output(const char *name)
{
    SDL_AudioDeviceID *ids, id = SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK;
    int n = 0, i;

    if (name == NULL || name[0] == 0 || strcmp(name, "default") == 0) {
        return id;
    }
    ids = SDL_GetAudioPlaybackDevices(&n);
    for (i = 0; ids != NULL && i < n; i++) {
        const char *d = SDL_GetAudioDeviceName(ids[i]);

        if (d != NULL && SDL_strcasestr(d, name) != NULL) {
            id = ids[i];
            break;
        }
    }
    if (id == SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK) {
        host_log("audio: no output named %s: the default", name);
    }
    SDL_free(ids);
    return id;
}

static int open_on(const char *name)
{
    SDL_AudioSpec spec;

    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = SND_RATE;
    out = SDL_OpenAudioDeviceStream(find_output(name), &spec, NULL, NULL);
    if (out == NULL) {
        host_log("audio: no output (%s)", SDL_GetError());
        return 0;
    }
    level = -1;
    SDL_ResumeAudioStreamDevice(out);
    return 1;
}

void pc_audio_open(int percent, const char *output)
{
    volume = percent < 0 ? 0 : percent > 100 ? 100 : percent;
    if (!snd_enabled() || !SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        return;
    }
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    if (open_on(output)) {
        host_log("audio: %s, volume %d%%", output != NULL ? output : "the default output", volume);
    }
}

void pc_audio_volume(int percent)
{
    volume = percent < 0 ? 0 : percent > 100 ? 100 : percent;
}

int pc_audio_outputs(void)
{
    SDL_AudioDeviceID *ids = SDL_WasInit(SDL_INIT_AUDIO) ? SDL_GetAudioPlaybackDevices(&outputs_n) : NULL;
    int i;

    outputs_n = ids != NULL ? (outputs_n < OUTPUTS ? outputs_n : OUTPUTS) : 0;
    for (i = 0; i < outputs_n; i++) {
        const char *d = SDL_GetAudioDeviceName(ids[i]);

        snprintf(outputs[i], sizeof outputs[i], "%s", d != NULL ? d : "?");
    }
    SDL_free(ids);
    return outputs_n;
}

const char *pc_audio_output(int i)
{
    return i >= 0 && i < outputs_n ? outputs[i] : "default";
}

void pc_audio_use(const char *name)
{
    if (out == NULL && !SDL_WasInit(SDL_INIT_AUDIO)) {
        return;
    }
    if (out != NULL) {
        SDL_DestroyAudioStream(out);
        out = NULL;
    }
    if (open_on(name)) {
        host_log("audio: now %s", name != NULL ? name : "the default output");
    }
}

static double queued_frames(void)
{
    return SDL_GetAudioStreamQueued(out) / 4.0 / (SND_RATE * snd_base_us() / 1e6);
}

static void play(const int16_t *s, int n, double slow)
{
    static int16_t buf[2 * 1024];
    static const int16_t quiet[2 * 4096];
    int i, fade = 0;
    double frames, stretch;

    if (out == NULL || n <= 0 || n > 1024) {
        return;
    }
    frames = queued_frames();
    if (frames < 0.25) {
        /* ran dry: silence ahead to fill the queue again, then this frame brought up from it */
        int q = (int)((TARGET - 1) * SND_RATE * snd_base_us() / 1e6);

        SDL_PutAudioStreamData(out, quiet, (q < 4096 ? q : 4096) * 4);
        level = frames = queued_frames();
        fade = 1;
        if (played > 0 && dry++ < 10) {
            host_log("audio: ran dry at vsync %u", host_vsyncs);
        }
    } else if (frames > 4 * TARGET) {
        level = TARGET;
        if (dropped++ < 10) {
            host_log("audio: a frame dropped at vsync %u, %.1f frames queued", host_vsyncs, frames);
        }
        return; /* far too far ahead: this one is dropped */
    }
    level = level < 0 ? frames : level + (frames - level) * 0.05;
    stretch = (TARGET - level) * 0.0025;
    stretch = stretch > 0.005 ? 0.005 : stretch < -0.005 ? -0.005 : stretch;
    stretch += slow;
    SDL_SetAudioStreamFrequencyRatio(out, (float)(1.0 / (1.0 + stretch)));
    for (i = 0; i < n * 2; i++) {
        int v = s[i] * volume / 100;

        if (fade && i / 2 < FADE) {
            v = v * (i / 2) / FADE;
        }
        buf[i] = (int16_t)v;
    }
    SDL_PutAudioStreamData(out, buf, n * 4);
    played++;
}

/* the blanks run since the last call, each once (netplay's run again are left out). slow: how much longer than its
   own time each lasts, as a part (netplay keeping the two sides together); the sound is as much longer, or the queue
   would fill or run dry */
void pc_audio_frame(double slow)
{
    const int16_t *s;
    int n;

    while ((n = snd_heard(&s)) > 0) {
        play(s, n, slow);
    }
}

void pc_audio_close(void)
{
    if (out != NULL) {
        host_log("audio: %d frames played, %d ran dry, %d dropped", played, dry, dropped);
        SDL_DestroyAudioStream(out);
        out = NULL;
    }
}
