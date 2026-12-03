#include "app/music.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"

#include "app/audio.h"

#define MUSIC_RATE   32000
#define CHUNK_FRAMES 4096
#define STEPS        16      /* doubles croches par mesure */
#define BARS         8       /* une boucle = 8 mesures, un accord toutes les 2 */
#define CHORDS       4

typedef enum { OSC_SINE, OSC_TRIANGLE, OSC_SQUARE, OSC_SAW } Osc;

/* Description d'un morceau. Les motifs font 16 pas (une mesure) :
 *   batterie : 'x' frappe, 'o' frappe légère, '.' silence
 *   basse    : 'x' fondamentale, 'o' octave, 'f' quinte, '.' silence
 *   arpège   : '0'..'3' note de l'accord, '.' silence */
typedef struct {
    const char *name;
    const char *info;
    float bpm;
    float swing;                 /* retard des contretemps, en fraction de pas */
    int chords[CHORDS][4];       /* notes MIDI de chaque accord */
    int bass[CHORDS];            /* fondamentale de la basse (MIDI) */
    const char *kick, *snare, *hat, *bass_pat, *arp_pat;
    int arp_shift;               /* transposition de l'arpège, en demi-tons */
    Osc bass_osc, arp_osc;
    float pad, bass_amp, arp_amp, drums;
    float arp_decay;             /* secondes */
    float lowpass;               /* 0 = aucun filtre, sinon coefficient 0..1 */
    bool vinyl;
} TrackDef;

static const TrackDef TRACKS[] = {
    {
        "Service", "pop entraînante · 112 bpm",
        112.0f, 0.0f,
        { { 60, 64, 67, 72 }, { 57, 60, 64, 69 }, { 57, 60, 65, 69 }, { 55, 59, 62, 67 } },
        { 36, 33, 41, 43 },
        "x...x...x...x...", "....x.......x...", "..x...x...x...x.",
        "x..x..x.x..x.o..", "0.1.2.3.2.1.0.1.",
        12, OSC_TRIANGLE, OSC_TRIANGLE,
        0.10f, 0.42f, 0.20f, 0.55f, 0.20f, 0.0f, false,
    },
    {
        "Lo-fi", "posé, un peu jazzy · 84 bpm",
        84.0f, 0.22f,
        { { 62, 65, 69, 72 }, { 59, 62, 65, 67 }, { 60, 64, 67, 71 }, { 60, 64, 67, 69 } },
        { 38, 43, 36, 33 },
        "x......x..x.....", "....x.......x...", "x.x.x.x.x.x.x.xo",
        "x.....x...f.....", "..0...1...2.3...",
        12, OSC_SINE, OSC_SINE,
        0.16f, 0.50f, 0.26f, 0.45f, 0.55f, 0.35f, true,
    },
    {
        "Rush", "rapide et nerveux · 132 bpm",
        132.0f, 0.0f,
        { { 57, 60, 64, 69 }, { 57, 60, 65, 69 }, { 55, 59, 62, 67 }, { 56, 59, 64, 68 } },
        { 33, 41, 43, 40 },
        "x...x...x...x...", "....x.......x..o", "oxoxoxoxoxoxoxox",
        "x.o.x.o.x.o.x.o.", "0.2.1.3.0.2.1.3.",
        12, OSC_SAW, OSC_SQUARE,
        0.06f, 0.34f, 0.10f, 0.60f, 0.12f, 0.55f, false,
    },
    {
        "Nuit", "ambiance calme · 70 bpm",
        70.0f, 0.0f,
        { { 57, 60, 64, 71 }, { 53, 57, 60, 64 }, { 55, 60, 62, 67 }, { 55, 59, 62, 64 } },
        { 33, 29, 36, 28 },
        "", "", "",
        "x...............", "0...2...1...3...",
        12, OSC_SINE, OSC_SINE,
        0.22f, 0.40f, 0.20f, 0.0f, 1.20f, 0.0f, false,
    },
};

#define TRACK_COUNT ((int)(sizeof(TRACKS) / sizeof(TRACKS[0])))

static short *g_pcm[TRACK_COUNT];      /* boucles déjà synthétisées (cache) */
static int g_len[TRACK_COUNT];
static AudioStream g_stream;
static bool g_ready = false;
static int g_track = 0;
static int g_pos = 0;
static float g_volume = 0.6f;
static float g_fade = 0.0f;            /* fondu à l'entrée d'un morceau */
static short g_chunk[CHUNK_FRAMES];
static uint32_t g_noise = 0x9e3779b9u;

/* ---------------------------------------------------------------------------
 * Synthèse
 * ------------------------------------------------------------------------- */

static float noise(void) {
    g_noise ^= g_noise << 13;
    g_noise ^= g_noise >> 17;
    g_noise ^= g_noise << 5;
    return (float)(g_noise & 0xffff) / 32768.0f - 1.0f;
}

static float midi_hz(int note) {
    return 440.0f * powf(2.0f, (float)(note - 69) / 12.0f);
}

static float osc(Osc o, float phase) {
    switch (o) {
        case OSC_TRIANGLE: return 4.0f * fabsf(phase - 0.5f) - 1.0f;
        case OSC_SQUARE:   return phase < 0.5f ? 0.7f : -0.7f;
        case OSC_SAW:      return (2.0f * phase - 1.0f) * 0.8f;
        default:           return sinf(2.0f * PI * phase);
    }
}

/* Ajoute une note au tampon. Ce qui dépasse la fin repart au début :
 * la boucle s'enchaîne donc sans coupure. */
static void add_note(float *buf, int len, int start, float freq, Osc o, float amp,
                     float attack, float hold, float release) {
    int total = (int)((attack + hold + release * 4.0f) * MUSIC_RATE);
    float phase = 0.0f, phase2 = 0.0f;
    int n;
    for (n = 0; n < total; n++) {
        float t = (float)n / MUSIC_RATE;
        float env;
        if (t < attack) env = t / attack;
        else if (t < attack + hold) env = 1.0f;
        else env = expf(-(t - attack - hold) / release);
        /* deux oscillateurs très légèrement désaccordés : son plus rond */
        buf[(start + n) % len] += (osc(o, phase) + osc(o, phase2)) * 0.5f * env * amp;
        phase += freq / MUSIC_RATE;
        phase2 += freq * 1.003f / MUSIC_RATE;
        phase -= floorf(phase);
        phase2 -= floorf(phase2);
    }
}

static void add_kick(float *buf, int len, int start, float amp) {
    int total = (int)(0.35f * MUSIC_RATE), n;
    float phase = 0.0f;
    for (n = 0; n < total; n++) {
        float t = (float)n / MUSIC_RATE;
        float f = 45.0f + 110.0f * expf(-t / 0.035f);
        buf[(start + n) % len] += sinf(2.0f * PI * phase) * expf(-t / 0.16f) * amp;
        phase += f / MUSIC_RATE;
        phase -= floorf(phase);
    }
}

static void add_snare(float *buf, int len, int start, float amp) {
    int total = (int)(0.25f * MUSIC_RATE), n;
    for (n = 0; n < total; n++) {
        float t = (float)n / MUSIC_RATE;
        float body = sinf(2.0f * PI * 185.0f * t) * expf(-t / 0.04f) * 0.5f;
        buf[(start + n) % len] += (noise() * expf(-t / 0.08f) * 0.55f + body) * amp;
    }
}

static void add_hat(float *buf, int len, int start, float amp) {
    int total = (int)(0.08f * MUSIC_RATE), n;
    float prev = 0.0f;
    for (n = 0; n < total; n++) {
        float t = (float)n / MUSIC_RATE;
        float w = noise();
        buf[(start + n) % len] += (w - prev) * 0.5f * expf(-t / 0.018f) * amp;   /* passe-haut */
        prev = w;
    }
}

/* Longueur (en pas) d'une note de motif : jusqu'à la note suivante. */
static int note_steps(const char *pat, int step) {
    int s = step + 1;
    while (s < STEPS && pat[s] == '.') s++;
    return s - step;
}

static void render_track(int index) {
    const TrackDef *d = &TRACKS[index];
    float step_sec = 60.0f / d->bpm / 4.0f;
    int step_len = (int)(step_sec * MUSIC_RATE);
    int len = step_len * STEPS * BARS;
    float *buf = calloc((size_t)len, sizeof(float));
    short *pcm;
    float peak = 0.0f, state = 0.0f;
    int bar, step, i, pass;

    if (buf == NULL) return;
    g_noise = 0x9e3779b9u + (uint32_t)index;

    for (bar = 0; bar < BARS; bar++) {
        int chord = bar / 2;
        const int *notes = d->chords[chord];
        bool fill = bar == BARS - 1;                 /* petite relance avant la boucle */

        if (bar % 2 == 0) {                           /* nappe tenue sur 2 mesures */
            for (i = 0; i < 4; i++) {
                add_note(buf, len, bar * STEPS * step_len, midi_hz(notes[i]), OSC_TRIANGLE,
                         d->pad * 0.25f, 0.35f, step_sec * STEPS * 2 - 0.5f, 0.35f);
            }
        }
        for (step = 0; step < STEPS; step++) {
            float swing = (step % 2 == 1) ? d->swing * (float)step_len : 0.0f;
            int at = (bar * STEPS + step) * step_len + (int)swing;
            char k = d->kick[0] ? d->kick[step] : '.';
            char s = d->snare[0] ? d->snare[step] : '.';
            char h = d->hat[0] ? d->hat[step] : '.';
            char b = d->bass_pat[step];
            char a = d->arp_pat[step];

            if (fill && d->snare[0] && step >= 12) s = 'o';
            if (k != '.') add_kick(buf, len, at, d->drums * (k == 'x' ? 1.0f : 0.6f));
            if (s != '.') add_snare(buf, len, at, d->drums * (s == 'x' ? 0.7f : 0.35f));
            if (h != '.') add_hat(buf, len, at, d->drums * (h == 'x' ? 0.5f : 0.28f));
            if (b != '.') {
                int note = d->bass[chord] + (b == 'o' ? 12 : b == 'f' ? 7 : 0);
                float hold = (float)note_steps(d->bass_pat, step) * step_sec * 0.85f;
                add_note(buf, len, at, midi_hz(note), d->bass_osc, d->bass_amp, 0.008f, hold, 0.06f);
            }
            if (a >= '0' && a <= '3') {
                int note = notes[a - '0'] + d->arp_shift;
                add_note(buf, len, at, midi_hz(note), d->arp_osc, d->arp_amp, 0.005f, 0.0f, d->arp_decay);
            }
        }
    }

    /* Filtre passe-bas (son étouffé du lo-fi). Deux passages pour que l'état du
     * filtre soit le même au début et à la fin : pas de clic à la boucle. */
    if (d->lowpass > 0.0f) {
        float *out = malloc((size_t)len * sizeof(float));
        if (out != NULL) {
            for (pass = 0; pass < 2; pass++) {
                for (i = 0; i < len; i++) {
                    state += (buf[i] - state) * d->lowpass;
                    out[i] = state;
                }
            }
            memcpy(buf, out, (size_t)len * sizeof(float));
            free(out);
        }
    }
    if (d->vinyl) {                                   /* souffle et craquements de vinyle */
        for (i = 0; i < len; i++) {
            buf[i] += noise() * 0.006f;
            if ((g_noise & 0x3fff) == 7) buf[i] += noise() * 0.25f;
        }
    }

    for (i = 0; i < len; i++) peak = fmaxf(peak, fabsf(buf[i]));
    pcm = malloc((size_t)len * sizeof(short));
    if (pcm != NULL) {
        float gain = peak > 0.0f ? 0.8f / peak : 0.0f;
        for (i = 0; i < len; i++) pcm[i] = (short)(buf[i] * gain * 32000.0f);
        g_pcm[index] = pcm;
        g_len[index] = len;
    }
    free(buf);
}

/* ---------------------------------------------------------------------------
 * Diffusion
 * ------------------------------------------------------------------------- */

static void apply_volume(void) {
    if (g_ready) {
        SetAudioStreamVolume(g_stream, audio_is_muted() ? 0.0f : g_volume * g_fade);
    }
}

void music_init(void) {
    if (!IsAudioDeviceReady()) return;
    SetAudioStreamBufferSizeDefault(CHUNK_FRAMES);
    g_stream = LoadAudioStream(MUSIC_RATE, 16, 1);
    g_ready = IsAudioStreamValid(g_stream);
    if (!g_ready) return;
    PlayAudioStream(g_stream);
    music_set_track(g_track);
}

void music_close(void) {
    int i;
    if (g_ready) {
        UnloadAudioStream(g_stream);
        g_ready = false;
    }
    for (i = 0; i < TRACK_COUNT; i++) {
        free(g_pcm[i]);
        g_pcm[i] = NULL;
    }
}

void music_update(void) {
    if (!g_ready) return;
    g_fade = fminf(1.0f, g_fade + GetFrameTime() * 1.5f);
    apply_volume();
    while (IsAudioStreamProcessed(g_stream)) {
        int i;
        if (g_track == MUSIC_NONE || g_pcm[g_track] == NULL) {
            memset(g_chunk, 0, sizeof(g_chunk));
        } else {
            const short *src = g_pcm[g_track];
            int len = g_len[g_track];
            for (i = 0; i < CHUNK_FRAMES; i++) {
                g_chunk[i] = src[g_pos];
                g_pos = (g_pos + 1) % len;
            }
        }
        UpdateAudioStream(g_stream, g_chunk, CHUNK_FRAMES);
    }
}

int music_track_count(void) { return TRACK_COUNT; }

const char *music_track_name(int track) {
    return track >= 0 && track < TRACK_COUNT ? TRACKS[track].name : "Aucune";
}

const char *music_track_info(int track) {
    return track >= 0 && track < TRACK_COUNT ? TRACKS[track].info : "silence, juste les effets";
}

void music_set_track(int track) {
    if (track < MUSIC_NONE || track >= TRACK_COUNT) track = 0;
    if (track != MUSIC_NONE && g_ready && g_pcm[track] == NULL) {
        render_track(track);                          /* synthèse à la première écoute */
    }
    if (track != g_track) {
        g_pos = 0;
        g_fade = 0.0f;
    }
    g_track = track;
    apply_volume();
}

int music_track(void) { return g_track; }

void music_set_volume(float volume) {
    g_volume = fminf(1.0f, fmaxf(0.0f, volume));
    apply_volume();
}

float music_volume(void) { return g_volume; }
