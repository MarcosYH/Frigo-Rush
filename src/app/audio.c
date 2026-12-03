#include "app/audio.h"

#include <math.h>
#include <stdlib.h>

#include "raylib.h"

#define SAMPLE_RATE 44100

typedef enum { WAVE_SINE, WAVE_SQUARE, WAVE_TRIANGLE } WaveShape;

/* Une note : glissement de fréquence f0 -> f1 pendant `dur` secondes. */
typedef struct {
    float f0, f1, dur;
    WaveShape shape;
} Note;

static Sound g_sounds[SFX_COUNT];
static bool g_ready = false;
static bool g_muted = false;
static float g_sfx_volume = 0.8f;

static float oscillator(WaveShape shape, float phase) {
    switch (shape) {
        case WAVE_SQUARE:   return phase < 0.5f ? 0.6f : -0.6f;
        case WAVE_TRIANGLE: return 4.0f * fabsf(phase - 0.5f) - 1.0f;
        default:            return sinf(2.0f * PI * phase);
    }
}

static Sound synth(const Note *notes, int count, float volume) {
    int total = 0, i, n, w = 0;
    short *data;
    Wave wave;
    Sound sound;

    for (i = 0; i < count; i++) total += (int)(notes[i].dur * SAMPLE_RATE);
    data = calloc((size_t)total, sizeof(short));
    if (data == NULL) {
        return (Sound){ 0 };
    }
    for (i = 0; i < count; i++) {
        int len = (int)(notes[i].dur * SAMPLE_RATE);
        float phase = 0.0f;
        for (n = 0; n < len; n++) {
            float t = (float)n / (float)len;
            float freq = notes[i].f0 + (notes[i].f1 - notes[i].f0) * t;
            float attack = fminf(1.0f, (float)n / (0.004f * SAMPLE_RATE));
            float release = powf(1.0f - t, 1.6f);
            float s = oscillator(notes[i].shape, phase) * attack * release * volume;
            phase += freq / SAMPLE_RATE;
            phase -= floorf(phase);
            data[w++] = (short)(s * 32000.0f);
        }
    }
    wave.frameCount = (unsigned int)total;
    wave.sampleRate = SAMPLE_RATE;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = data;
    sound = LoadSoundFromWave(wave);
    free(data);
    return sound;
}

void audio_init(void) {
    static const Note click[]   = { { 880, 760, 0.05f, WAVE_TRIANGLE } };
    static const Note stock[]   = { { 420, 640, 0.09f, WAVE_TRIANGLE } };
    static const Note ok[]      = { { 660, 660, 0.07f, WAVE_SINE }, { 990, 990, 0.10f, WAVE_SINE } };
    static const Note served[]  = { { 523, 523, 0.08f, WAVE_TRIANGLE }, { 659, 659, 0.08f, WAVE_TRIANGLE },
                                    { 784, 784, 0.08f, WAVE_TRIANGLE }, { 1046, 1046, 0.22f, WAVE_TRIANGLE } };
    static const Note wrong[]   = { { 180, 150, 0.14f, WAVE_SQUARE } };
    static const Note expired[] = { { 520, 180, 0.32f, WAVE_SQUARE } };
    static const Note level[]   = { { 392, 392, 0.1f, WAVE_TRIANGLE }, { 523, 523, 0.1f, WAVE_TRIANGLE },
                                    { 659, 659, 0.1f, WAVE_TRIANGLE }, { 784, 1046, 0.3f, WAVE_TRIANGLE } };
    static const Note over[]    = { { 392, 392, 0.2f, WAVE_TRIANGLE }, { 330, 330, 0.2f, WAVE_TRIANGLE },
                                    { 262, 196, 0.6f, WAVE_TRIANGLE } };

    InitAudioDevice();
    g_ready = IsAudioDeviceReady();
    if (!g_ready) {
        return;
    }
    g_sounds[SFX_CLICK]     = synth(click, 1, 0.25f);
    g_sounds[SFX_STOCK]     = synth(stock, 1, 0.35f);
    g_sounds[SFX_OK]        = synth(ok, 2, 0.30f);
    g_sounds[SFX_SERVED]    = synth(served, 4, 0.30f);
    g_sounds[SFX_WRONG]     = synth(wrong, 1, 0.22f);
    g_sounds[SFX_EXPIRED]   = synth(expired, 1, 0.20f);
    g_sounds[SFX_LEVEL_UP]  = synth(level, 4, 0.30f);
    g_sounds[SFX_GAME_OVER] = synth(over, 3, 0.32f);
    audio_set_sfx_volume(g_sfx_volume);
}

void audio_close(void) {
    int i;
    if (!g_ready) return;
    for (i = 0; i < SFX_COUNT; i++) {
        UnloadSound(g_sounds[i]);
    }
    CloseAudioDevice();
    g_ready = false;
}

void audio_play(Sfx sfx) {
    if (g_ready && !g_muted && sfx >= 0 && sfx < SFX_COUNT) {
        PlaySound(g_sounds[sfx]);
    }
}

void audio_set_muted(bool muted) { g_muted = muted; }
bool audio_is_muted(void) { return g_muted; }

void audio_set_sfx_volume(float volume) {
    int i;
    g_sfx_volume = fminf(1.0f, fmaxf(0.0f, volume));
    if (!g_ready) return;
    for (i = 0; i < SFX_COUNT; i++) {
        SetSoundVolume(g_sounds[i], g_sfx_volume);
    }
}

float audio_sfx_volume(void) { return g_sfx_volume; }
