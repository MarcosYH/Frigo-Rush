#include "app/fx.h"

#include <math.h>
#include <string.h>

#include "app/theme.h"
#include "app/ui.h"

#define MAX_PARTICLES 384
#define MAX_TEXTS     24

typedef struct {
    Vector2 pos, vel;
    float life, max_life, size, spin;
    Color color;
    bool confetti;
} Particle;

typedef struct {
    Vector2 pos;
    float life, max_life, size;
    bool inverted;
    char text[48];
} FloatingText;

static Particle g_particles[MAX_PARTICLES];
static FloatingText g_texts[MAX_TEXTS];
static int g_next_particle = 0;
static int g_next_text = 0;
static float g_shake = 0.0f;
static float g_alert = 0.0f;

static float frand(float min, float max) {
    return min + (max - min) * (float)GetRandomValue(0, 10000) / 10000.0f;
}

void fx_reset(void) {
    memset(g_particles, 0, sizeof(g_particles));
    memset(g_texts, 0, sizeof(g_texts));
    g_shake = 0.0f;
    g_alert = 0.0f;
}

static void spawn(Vector2 pos, Vector2 vel, Color color, float size, float life, bool confetti) {
    Particle *p = &g_particles[g_next_particle];
    g_next_particle = (g_next_particle + 1) % MAX_PARTICLES;   /* tampon circulaire : on écrase les plus vieilles */
    p->pos = pos;
    p->vel = vel;
    p->color = color;
    p->size = size;
    p->spin = frand(-1.0f, 1.0f);
    p->life = p->max_life = life;
    p->confetti = confetti;
}

void fx_burst(Vector2 pos, int count, float speed) {
    int i;
    for (i = 0; i < count; i++) {
        float ang = frand(0.0f, 2.0f * PI);
        float v = frand(0.3f, 1.0f) * speed;
        spawn(pos, (Vector2){ cosf(ang) * v, sinf(ang) * v }, COL_INK, frand(2.0f, 4.0f), frand(0.3f, 0.7f), false);
    }
}

void fx_confetti(Vector2 pos, int count) {
    int i;
    for (i = 0; i < count; i++) {
        float ang = frand(-PI * 0.95f, -PI * 0.05f);
        float v = frand(160.0f, 420.0f);
        spawn(pos, (Vector2){ cosf(ang) * v, sinf(ang) * v }, i % 3 == 0 ? COL_GRAY : COL_INK,
              frand(4.0f, 7.0f), frand(0.8f, 1.4f), true);
    }
}

void fx_text(Vector2 pos, const char *text, float size, bool inverted) {
    FloatingText *t = &g_texts[g_next_text];
    g_next_text = (g_next_text + 1) % MAX_TEXTS;
    t->pos = pos;
    t->size = size;
    t->inverted = inverted;
    t->life = t->max_life = 1.3f;
    strncpy(t->text, text, sizeof(t->text) - 1);
    t->text[sizeof(t->text) - 1] = '\0';
}

void fx_shake(float amount) {
    if (amount > g_shake) g_shake = amount;
}

void fx_alert(float strength) {
    if (strength > g_alert) g_alert = strength;
}

void fx_update(float dt) {
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g_particles[i];
        if (p->life <= 0.0f) continue;
        p->life -= dt;
        p->vel.y += (p->confetti ? 520.0f : 80.0f) * dt;
        p->vel.x *= 1.0f - 2.0f * dt;
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
    }
    for (i = 0; i < MAX_TEXTS; i++) {
        FloatingText *t = &g_texts[i];
        if (t->life <= 0.0f) continue;
        t->life -= dt;
        t->pos.y -= 36.0f * dt;
    }
    g_shake = fmaxf(0.0f, g_shake - 30.0f * dt);
    g_alert = fmaxf(0.0f, g_alert - 1.8f * dt);
}

void fx_draw(void) {
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        const Particle *p = &g_particles[i];
        float k;
        if (p->life <= 0.0f) continue;
        k = p->life / p->max_life;
        if (p->confetti) {
            DrawRectanglePro((Rectangle){ p->pos.x, p->pos.y, p->size, p->size * 0.5f },
                             (Vector2){ p->size * 0.5f, p->size * 0.25f }, p->life * 500.0f * p->spin,
                             Fade(p->color, fminf(1.0f, k * 2.0f)));
        } else {
            float s = p->size * (0.4f + 0.6f * k);
            DrawRectangleRec((Rectangle){ p->pos.x - s * 0.5f, p->pos.y - s * 0.5f, s, s }, Fade(p->color, k));
        }
    }
    for (i = 0; i < MAX_TEXTS; i++) {
        const FloatingText *t = &g_texts[i];
        float k, alpha;
        Vector2 m;
        Rectangle tag;
        if (t->life <= 0.0f) continue;
        k = t->life / t->max_life;
        alpha = fminf(1.0f, k * 2.5f);
        m = ui_measure(t->text, t->size, TXT_MONO_BOLD);
        tag = (Rectangle){ t->pos.x - m.x * 0.5f - 8.0f, t->pos.y - 4.0f, m.x + 16.0f, m.y + 8.0f };
        DrawRectangleRec(tag, Fade(t->inverted ? COL_INK : COL_WHITE, alpha));
        DrawRectangleLinesEx(tag, 1.5f, Fade(COL_INK, alpha));
        ui_text(t->text, tag.x + 8.0f, t->pos.y, t->size, Fade(t->inverted ? COL_WHITE : COL_INK, alpha), TXT_MONO_BOLD);
    }
}

void fx_draw_alert(void) {
    if (g_alert > 0.0f) {
        DrawRectangleLinesEx((Rectangle){ 4, 4, VIRTUAL_W - 8, VIRTUAL_H - 8 }, 6.0f, Fade(COL_INK, g_alert));
    }
}

Vector2 fx_shake_offset(void) {
    if (g_shake <= 0.0f) return (Vector2){ 0, 0 };
    return (Vector2){ frand(-g_shake, g_shake), frand(-g_shake, g_shake) };
}
