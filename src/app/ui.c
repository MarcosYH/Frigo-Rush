#include "app/ui.h"

#include <stdio.h>
#include <string.h>

#include "app/theme.h"

#define FONT_BASE_SIZE  96
#define FONT_LARGE_SIZE 192   /* version "affiche" pour les grands titres et chiffres */
#define LARGE_THRESHOLD 40.0f
#define FONT_COUNT      4

static Font g_fonts[FONT_COUNT];
static Font g_large[FONT_COUNT];
static bool g_custom_fonts = false;

static const char *FONT_FILES[FONT_COUNT] = {
    [TXT_SANS]      = "IBMPlexSans-Medium.ttf",
    [TXT_BOLD]      = "IBMPlexSans-Bold.ttf",
    [TXT_MONO]      = "IBMPlexMono-Medium.ttf",
    [TXT_MONO_BOLD] = "IBMPlexMono-SemiBold.ttf",
};

/* Caractères chargés : ASCII + lettres accentuées du français + quelques symboles. */
static const char *FONT_CHARSET =
    " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`"
    "abcdefghijklmnopqrstuvwxyz{|}~"
    "àâäçéèêëîïôöùûüÿœæÀÂÄÇÉÈÊËÎÏÔÖÙÛÜŒÆ×•…’«»°·—–→←";

/* Au-delà de LARGE_THRESHOLD px, on prend la police générée en grand :
 * agrandir une police de 64 px la rendrait floue. */
static Font font_of(TextStyle style, float size) {
    int k = (int)style >= 0 && style < FONT_COUNT ? (int)style : (int)TXT_SANS;
    return size > LARGE_THRESHOLD ? g_large[k] : g_fonts[k];
}

static Font load_font(const char *path, int size, int *codepoints, int count) {
    Font f = LoadFontEx(path, size, codepoints, count);
    if (f.texture.id == 0) {
        return GetFontDefault();
    }
    GenTextureMipmaps(&f.texture);
    SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
    return f;
}

/* Les polices mono gagnent à être un peu espacées (étiquettes en capitales). */
static float spacing_of(TextStyle style, float size) {
    return (style == TXT_MONO || style == TXT_MONO_BOLD) ? size * 0.04f : 0.0f;
}

bool ui_load_fonts(const char *assets_dir) {
    int count = 0;
    int *codepoints = LoadCodepoints(FONT_CHARSET, &count);
    int i;

    g_custom_fonts = true;
    for (i = 0; i < FONT_COUNT; i++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/fonts/%s", assets_dir, FONT_FILES[i]);
        if (!FileExists(path)) {
            g_fonts[i] = g_large[i] = GetFontDefault();
            g_custom_fonts = false;
            continue;
        }
        g_fonts[i] = load_font(path, FONT_BASE_SIZE, codepoints, count);
        /* Seuls les styles utilisés en grand ont besoin d'une version "affiche". */
        g_large[i] = (i == TXT_BOLD || i == TXT_MONO_BOLD)
                   ? load_font(path, FONT_LARGE_SIZE, codepoints, count) : g_fonts[i];
    }
    UnloadCodepoints(codepoints);
    return g_custom_fonts;
}

void ui_unload_fonts(void) {
    int i;
    Font def = GetFontDefault();
    for (i = 0; i < FONT_COUNT; i++) {
        if (g_large[i].texture.id != g_fonts[i].texture.id && g_large[i].texture.id != def.texture.id) {
            UnloadFont(g_large[i]);
        }
        if (g_fonts[i].texture.id != def.texture.id) {
            UnloadFont(g_fonts[i]);
        }
    }
    g_custom_fonts = false;
}

void ui_text(const char *text, float x, float y, float size, Color color, TextStyle style) {
    DrawTextEx(font_of(style, size), text, (Vector2){ x, y }, size, spacing_of(style, size), color);
}

Vector2 ui_measure(const char *text, float size, TextStyle style) {
    return MeasureTextEx(font_of(style, size), text, size, spacing_of(style, size));
}

void ui_text_centered(const char *text, float cx, float y, float size, Color color, TextStyle style) {
    Vector2 m = ui_measure(text, size, style);
    ui_text(text, cx - m.x * 0.5f, y, size, color, style);
}

void ui_text_right(const char *text, float right, float y, float size, Color color, TextStyle style) {
    Vector2 m = ui_measure(text, size, style);
    ui_text(text, right - m.x, y, size, color, style);
}

float ui_text_wrapped(const char *text, float x, float y, float width, float size, Color color) {
    char source[1024];
    char line[256] = { 0 };
    char word[128];
    float line_h = size * 1.4f;
    float cy = y;
    const char *p = source;

    /* Copie locale : `text` peut venir de TextFormat, dont les tampons sont recyclés. */
    snprintf(source, sizeof(source), "%s", text);

    while (*p != '\0') {
        size_t n = 0;
        char candidate[384];
        while (*p == ' ') p++;
        while (*p != '\0' && *p != ' ' && n < sizeof(word) - 1) {
            word[n++] = *p++;
        }
        word[n] = '\0';
        if (n == 0) break;

        if (line[0] == '\0') {
            snprintf(candidate, sizeof(candidate), "%s", word);
        } else {
            snprintf(candidate, sizeof(candidate), "%s %s", line, word);
        }
        if (line[0] != '\0' && ui_measure(candidate, size, TXT_SANS).x > width) {
            ui_text(line, x, cy, size, color, TXT_SANS);
            cy += line_h;
            snprintf(line, sizeof(line), "%s", word);
        } else {
            snprintf(line, sizeof(line), "%s", candidate);
        }
    }
    if (line[0] != '\0') {
        ui_text(line, x, cy, size, color, TXT_SANS);
        cy += line_h;
    }
    return cy - y;
}

void ui_section(const char *number, const char *title, float x, float y) {
    float w = ui_measure(number, 12, TXT_MONO).x;
    ui_text(number, x, y, 12, COL_GRAY, TXT_MONO);
    ui_text(title, x + w + 10.0f, y, 12, COL_INK, TXT_MONO_BOLD);
}

void ui_box(Rectangle r, float radius, Color fill, Color line, float thickness) {
    float k = roundness_px(r, radius);
    if (fill.a > 0) {
        DrawRectangleRounded(r, k, 8, fill);
    }
    if (thickness > 0.0f && line.a > 0) {
        DrawRectangleRoundedLinesEx(r, k, 8, thickness, line);
    }
}

void ui_panel(Rectangle r) {
    ui_box(r, 6.0f, COL_WHITE, COL_INK, 1.5f);
}

void ui_bar(Rectangle r, float value, Color fill, Color track) {
    if (value < 0.0f) value = 0.0f;
    if (value > 1.0f) value = 1.0f;
    DrawRectangleRec(r, track);
    DrawRectangleRec((Rectangle){ r.x, r.y, r.width * value, r.height }, fill);
}

void ui_check(Vector2 c, float s, Color color) {
    float t = s * 0.16f;
    DrawLineEx((Vector2){ c.x - s * 0.42f, c.y }, (Vector2){ c.x - s * 0.1f, c.y + s * 0.32f }, t, color);
    DrawLineEx((Vector2){ c.x - s * 0.1f, c.y + s * 0.32f }, (Vector2){ c.x + s * 0.46f, c.y - s * 0.32f }, t, color);
}

float ui_key(const char *label, float x, float y) {
    Vector2 m = ui_measure(label, 12, TXT_MONO_BOLD);
    Rectangle r = { x, y, m.x + 14.0f, 22.0f };
    ui_box(r, 3.0f, COL_WHITE, COL_INK, 1.2f);
    DrawRectangleRec((Rectangle){ r.x + 2, r.y + r.height - 1, r.width - 4, 2 }, COL_INK);
    ui_text(label, x + 7.0f, y + 11.0f - m.y * 0.5f, 12, COL_INK, TXT_MONO_BOLD);
    return r.width;
}

bool ui_button(Rectangle r, const char *label, const char *key_hint, Vector2 mouse, bool primary) {
    bool hover = CheckCollisionPointRec(mouse, r);
    bool filled = primary != hover;          /* le survol inverse le bouton */
    Color fg = filled ? COL_WHITE : COL_INK;
    float cy = r.y + r.height * 0.5f;

    ui_box(r, 4.0f, filled ? COL_INK : COL_WHITE, COL_INK, 1.5f);
    if (key_hint != NULL) {
        Vector2 lm = ui_measure(label, 18, TXT_BOLD);
        Vector2 hm = ui_measure(key_hint, 11, TXT_MONO);
        float total = lm.x + 14.0f + hm.x;
        float x = r.x + (r.width - total) * 0.5f;
        ui_text(label, x, cy - lm.y * 0.5f, 18, fg, TXT_BOLD);
        ui_text(key_hint, x + lm.x + 14.0f, cy - hm.y * 0.5f + 1.0f, 11, Fade(fg, 0.6f), TXT_MONO);
    } else {
        Vector2 lm = ui_measure(label, 18, TXT_BOLD);
        ui_text(label, r.x + (r.width - lm.x) * 0.5f, cy - lm.y * 0.5f, 18, fg, TXT_BOLD);
    }
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
