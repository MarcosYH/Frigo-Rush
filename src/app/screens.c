/* Menu, aide, pause et fin de partie. */

#include <math.h>

#include "app/app.h"
#include "app/audio.h"
#include "app/icons.h"
#include "app/music.h"
#include "app/theme.h"
#include "app/ui.h"

/* Fond papier avec une trame de points discrète. */
void draw_background(const App *a) {
    int x, y;
    (void)a;
    ClearBackground(COL_PAPER);
    for (y = 16; y < VIRTUAL_H; y += 32) {
        for (x = 16; x < VIRTUAL_W; x += 32) {
            DrawRectangle(x, y, 2, 2, COL_LIGHT);
        }
    }
}

static void veil(void) {
    DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, Fade(COL_PAPER, 0.88f));
}

/* ---------------------------------------------------------------------------
 * Menu
 * ------------------------------------------------------------------------- */

/* fig. 1 : un petit tas binaire de produits, la racine en négatif. */
static void figure_heap(Vector2 root, float t) {
    static const Ingredient kinds[7] = { ING_FISH, ING_SALAD, ING_MILK, ING_TOMATO, ING_CHICKEN, ING_EGG, ING_CHEESE };
    Vector2 pos[7];
    int i;

    pos[0] = root;
    pos[1] = (Vector2){ root.x - 110, root.y + 72 };
    pos[2] = (Vector2){ root.x + 110, root.y + 72 };
    pos[3] = (Vector2){ root.x - 165, root.y + 144 };
    pos[4] = (Vector2){ root.x - 55, root.y + 144 };
    pos[5] = (Vector2){ root.x + 55, root.y + 144 };
    pos[6] = (Vector2){ root.x + 165, root.y + 144 };

    for (i = 1; i < 7; i++) {
        DrawLineEx(pos[(i - 1) / 2], pos[i], 1.2f, COL_INK);
    }
    for (i = 0; i < 7; i++) {
        bool r = i == 0;
        float ring = r ? 0.5f + 0.5f * sinf(t * 2.0f) : 0.0f;
        if (r) DrawRing(pos[i], 25, 26.5f + 3.0f * ring, 0, 360, 32, Fade(COL_INK, 0.35f));
        DrawCircleV(pos[i], 21, r ? COL_INK : COL_WHITE);
        DrawRing(pos[i], 20, 21.5f, 0, 360, 32, COL_INK);
        draw_ingredient(kinds[i], pos[i], 12);
        ui_text_centered(TextFormat("%d", i), pos[i].x, pos[i].y + 24, 10, COL_GRAY, TXT_MONO);
    }
    ui_text("racine = DLC la plus proche", root.x + 30, root.y - 7, 11, COL_INK, TXT_MONO);
}

/* fig. 2 : une file circulaire dont la tête tourne. */
static void figure_ring(Vector2 c, float t) {
    static const Ingredient kinds[6] = { ING_CARROT, ING_MILK, ING_FISH, ING_EGG, ING_TOMATO, ING_SALAD };
    int head = (int)(t / 1.4f) % 6;
    int count = 4;
    int s;

    DrawRing(c, 55, 56.5f, 0, 360, 48, COL_LIGHT);
    for (s = 0; s < 6; s++) {
        float ang = (-90.0f + 60.0f * (float)s) * DEG2RAD;
        Vector2 p = { c.x + cosf(ang) * 56, c.y + sinf(ang) * 56 };
        Vector2 out = { c.x + cosf(ang) * 84, c.y + sinf(ang) * 84 };
        int offset = (s - head + 6) % 6;
        bool used = offset < count;
        DrawCircleV(p, 17, COL_WHITE);
        DrawRing(p, 16, 17.5f, 0, 360, 24, used ? COL_INK : COL_LIGHT);
        if (used) draw_ingredient(kinds[(s + 6) % 6], p, 9);
        if (s == head) {
            DrawRectangleRec((Rectangle){ out.x - 5, out.y - 5, 10, 10 }, COL_INK);
        } else if (s == (head + count) % 6) {
            DrawRectangleLinesEx((Rectangle){ out.x - 5, out.y - 5, 10, 10 }, 1.5f, COL_INK);
        }
    }
    ui_text_centered("TAPIS", c.x, c.y - 14, 11, COL_INK, TXT_MONO_BOLD);
    ui_text_centered("4/6", c.x, c.y + 2, 11, COL_GRAY, TXT_MONO);
}

UiAction screen_menu(App *a) {
    UiAction action = ACTION_NONE;
    Rectangle fig = { 716, 96, 460, 528 };

    ui_text("UN JEU EN C99 — RAYLIB — WEBASSEMBLY", 110, 118, 12, COL_GRAY, TXT_MONO);
    ui_text("Frigo", 104, 136, 136, COL_INK, TXT_BOLD);
    ui_text("Rush.", 104, 262, 136, COL_INK, TXT_BOLD);
    ui_text_wrapped("Range les livraisons, sers les clients, et ne laisse rien périmer. "
                    "Un jeu de gestion anti-gaspi, construit sur des structures de données faites main.",
                    110, 420, 500, 17, COL_INK2);

    if (ui_button((Rectangle){ 110, 490, 200, 52 }, "Jouer", "ENTRÉE", a->mouse, true)) action = ACTION_PLAY;
    if (ui_button((Rectangle){ 322, 490, 230, 52 }, "Comment jouer", "H", a->mouse, false)) action = ACTION_HELP;
    if (ui_button((Rectangle){ 110, 554, 200, 40 }, "Paramètres", "S", a->mouse, false)) action = ACTION_SETTINGS;
    if (a->best_score > 0) {
        ui_text("MEILLEUR SCORE", 340, 566, 11, COL_GRAY, TXT_MONO);
        ui_text(TextFormat("%06d", a->best_score), 456, 562, 18, COL_INK, TXT_MONO_BOLD);
    }

    ui_panel(fig);
    ui_text("fig. 1 — le frigo est un tas binaire", fig.x + 20, fig.y + 18, 12, COL_INK2, TXT_SANS);
    figure_heap((Vector2){ fig.x + fig.width * 0.5f, fig.y + 84 }, a->clock);
    DrawLineEx((Vector2){ fig.x + 20, fig.y + 294 }, (Vector2){ fig.x + fig.width - 20, fig.y + 294 }, 1.0f, COL_FAINT);
    ui_text("fig. 2 — le tapis est une file circulaire", fig.x + 20, fig.y + 310, 12, COL_INK2, TXT_SANS);
    figure_ring((Vector2){ fig.x + fig.width * 0.5f, fig.y + 418 }, a->clock);

    ui_text("v1.0 · tas binaire · files circulaires · tests unitaires", 110, 676, 11, COL_GRAY, TXT_MONO);
    ui_text_right("github.com/MarcosYH/Frigo-Rush", 1176, 676, 11, COL_GRAY, TXT_MONO);
    return action;
}

/* ---------------------------------------------------------------------------
 * Aide
 * ------------------------------------------------------------------------- */

static float help_row(const char *number, const char *title, const char *text, float y) {
    ui_text(number, 210, y + 2, 14, COL_GRAY, TXT_MONO_BOLD);
    ui_text(title, 260, y, 17, COL_INK, TXT_BOLD);
    return 26.0f + ui_text_wrapped(text, 260, y + 26, 800, 15, COL_INK2);
}

UiAction screen_help(App *a) {
    UiAction action = ACTION_NONE;
    Rectangle panel = { 160, 40, 960, 640 };
    float y = 128;

    veil();
    ui_panel(panel);
    ui_text("AIDE", 210, 66, 12, COL_GRAY, TXT_MONO);
    ui_text("Comment jouer", 208, 80, 32, COL_INK, TXT_BOLD);

    y += help_row("01", "Ranger", "Les livraisons arrivent sur le tapis. ESPACE (ou un clic sur le tapis) range la "
                  "première caisse dans le frigo.", y) + 14;
    y += help_row("02", "Surveiller les dates", "L'anneau autour d'un produit se vide avec le temps. Presque périmé, "
                  "il passe en négatif ; périmé, il part à la poubelle et coûte de la réputation.", y) + 14;
    y += help_row("03", "Servir", "Le client au comptoir attend sa commande : clique sur les produits demandés "
                  "(encadrés). S'il attend trop longtemps, il s'en va.", y) + 14;
    y += help_row("04", "Anti-gaspi", "Quand tu as plusieurs fois le même produit, sers celui qui périme le plus "
                  "tôt : bonus de points.", y) + 14;
    help_row("05", "Tenir le rythme", "Enchaîne les commandes pour monter le combo. Toutes les 40 secondes, le niveau "
             "monte. La partie s'arrête quand la réputation tombe à zéro.", y);

    ui_box((Rectangle){ 200, 494, 880, 92 }, 4.0f, COL_PAPER, COL_INK, 1.0f);
    ui_text("SOUS LE CAPOT — TAB", 222, 508, 12, COL_INK, TXT_MONO_BOLD);
    ui_text_wrapped("Le frigo est un tas binaire : le produit qui périme le plus tôt est toujours à la racine, "
                    "lu en O(1) à chaque image. Le tapis et la file de clients sont des files circulaires. "
                    "TAB les affiche en direct pendant la partie.", 222, 530, 836, 14, COL_INK2);

    if (ui_button((Rectangle){ 540, 604, 200, 50 }, "Retour", "ÉCHAP", a->mouse, true)) action = ACTION_BACK;
    return action;
}

/* ---------------------------------------------------------------------------
 * Pause et fin de partie
 * ------------------------------------------------------------------------- */

UiAction screen_pause(App *a) {
    UiAction action = ACTION_NONE;
    Rectangle card = { 440, 166, 400, 388 };

    veil();
    ui_panel(card);
    ui_text_centered("EN PAUSE", VIRTUAL_W * 0.5f, 194, 12, COL_GRAY, TXT_MONO);
    ui_text_centered("Pause", VIRTUAL_W * 0.5f, 210, 44, COL_INK, TXT_BOLD);
    if (ui_button((Rectangle){ 500, 290, 280, 52 }, "Reprendre", "P", a->mouse, true)) action = ACTION_RESUME;
    if (ui_button((Rectangle){ 500, 354, 280, 48 }, "Paramètres", "S", a->mouse, false)) action = ACTION_SETTINGS;
    if (ui_button((Rectangle){ 500, 414, 280, 48 }, "Comment jouer", "H", a->mouse, false)) action = ACTION_HELP;
    if (ui_button((Rectangle){ 500, 474, 280, 48 }, "Menu principal", "Q", a->mouse, false)) action = ACTION_MENU;
    return action;
}

static void stat_tile(Rectangle r, const char *label, int value) {
    ui_box(r, 4.0f, COL_PAPER, BLANK, 0.0f);
    ui_text(TextFormat("%03d", value), r.x + 16, r.y + 10, 24, COL_INK, TXT_MONO_BOLD);
    ui_text(label, r.x + 16, r.y + 40, 12, COL_GRAY, TXT_SANS);
}

UiAction screen_over(App *a) {
    UiAction action = ACTION_NONE;
    const Game *g = &a->game;
    Rectangle card = { 390, 64, 500, 592 };
    float cx = VIRTUAL_W * 0.5f;

    veil();
    ui_panel(card);
    ui_text_centered("FIN DU SERVICE", cx, 92, 12, COL_GRAY, TXT_MONO);
    ui_text_centered("Réputation épuisée", cx, 108, 30, COL_INK, TXT_BOLD);
    ui_text_centered(TextFormat("%06d", (int)(a->display_score + 0.5f)), cx, 160, 72, COL_INK, TXT_MONO_BOLD);

    if (a->new_best) {
        Vector2 m = ui_measure("NOUVEAU RECORD", 13, TXT_MONO_BOLD);
        Rectangle pill = { cx - m.x * 0.5f - 12, 254, m.x + 24, 26 };
        DrawRectangleRec(pill, COL_INK);
        ui_text_centered("NOUVEAU RECORD", cx, 259, 13, COL_WHITE, TXT_MONO_BOLD);
    } else {
        ui_text_centered(TextFormat("record : %06d", a->best_score), cx, 259, 13, COL_GRAY, TXT_MONO);
    }

    stat_tile((Rectangle){ 420, 306, 214, 66 }, "plats servis", g->served);
    stat_tile((Rectangle){ 646, 306, 214, 66 }, "bonus anti-gaspi", g->anti_gaspi);
    stat_tile((Rectangle){ 420, 382, 214, 66 }, "produits gaspillés", g->wasted);
    stat_tile((Rectangle){ 646, 382, 214, 66 }, "clients partis", g->lost_customers);
    stat_tile((Rectangle){ 420, 458, 214, 66 }, "meilleur combo", g->best_combo);
    stat_tile((Rectangle){ 646, 458, 214, 66 }, "niveau atteint", g->level);

    if (ui_button((Rectangle){ 420, 570, 214, 56 }, "Rejouer", "ENTRÉE", a->mouse, true)) action = ACTION_PLAY;
    if (ui_button((Rectangle){ 646, 570, 214, 56 }, "Menu", "ÉCHAP", a->mouse, false)) action = ACTION_MENU;
    return action;
}

/* ---------------------------------------------------------------------------
 * Paramètres
 * ------------------------------------------------------------------------- */

/* Petit égaliseur animé à côté du morceau en cours de lecture. */
static void equalizer(float x, float y, float t, Color color) {
    int i;
    for (i = 0; i < 3; i++) {
        float h = 4.0f + 10.0f * (0.5f + 0.5f * sinf(t * (5.0f + 2.3f * (float)i) + (float)i * 1.7f));
        DrawRectangleRec((Rectangle){ x + (float)i * 6.0f, y + 14.0f - h, 4.0f, h }, color);
    }
}

static void track_row(App *a, int track, Rectangle r) {
    bool selected = music_track() == track;
    bool hover = CheckCollisionPointRec(a->mouse, r);
    Color fg = selected ? COL_WHITE : COL_INK;
    Color sub = selected ? Fade(COL_WHITE, 0.65f) : COL_GRAY;
    float cy = r.y + r.height * 0.5f;

    ui_box(r, 4.0f, selected ? COL_INK : COL_WHITE, hover || selected ? COL_INK : COL_LIGHT, hover ? 1.5f : 1.0f);
    if (selected) {
        DrawRectangleRec((Rectangle){ r.x + 18, cy - 5, 10, 10 }, COL_WHITE);
    } else {
        DrawRectangleLinesEx((Rectangle){ r.x + 18, cy - 5, 10, 10 }, 1.5f, COL_INK);
    }
    ui_text(music_track_name(track), r.x + 44, cy - 10, 17, fg, TXT_BOLD);
    ui_text(music_track_info(track), r.x + 180, cy - 8, 14, sub, TXT_SANS);
    if (selected && track != MUSIC_NONE && !audio_is_muted()) {
        equalizer(r.x + r.width - 40, cy - 8, a->clock, COL_WHITE);
    }
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !selected) {
        music_set_track(track);
        audio_play(SFX_CLICK);
        a->settings_dirty = true;
    }
}

/* Curseur de volume : boutons - / +, barre cliquable et glissable. */
static float volume_slider(App *a, const char *label, float value, float y) {
    Rectangle minus = { 470, y, 34, 30 };
    Rectangle plus = { 856, y, 34, 30 };
    Rectangle bar = { 520, y + 12, 320, 6 };
    Rectangle hit = { bar.x - 6, y, bar.width + 12, 30 };
    float before = value;

    ui_text(label, 330, y + 6, 16, COL_INK, TXT_SANS);
    if (ui_button(minus, "-", NULL, a->mouse, false)) value -= 0.1f;
    if (ui_button(plus, "+", NULL, a->mouse, false)) value += 0.1f;
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(a->mouse, hit)) {
        value = (a->mouse.x - bar.x) / bar.width;
    }
    value = fminf(1.0f, fmaxf(0.0f, roundf(value * 20.0f) / 20.0f));

    ui_bar(bar, value, COL_INK, COL_LIGHT);
    DrawRectangleRec((Rectangle){ bar.x + bar.width * value - 3, y + 5, 6, 20 }, COL_INK);
    ui_text_right(TextFormat("%d %%", (int)(value * 100.0f + 0.5f)), 950, y + 7, 14, COL_INK, TXT_MONO_BOLD);
    if (value != before) a->settings_dirty = true;
    return value;
}

UiAction screen_settings(App *a) {
    UiAction action = ACTION_NONE;
    Rectangle card = { 290, 40, 700, 640 };
    float y = 160;
    int t;

    veil();
    ui_panel(card);
    ui_text("PARAMÈTRES", 330, 66, 12, COL_GRAY, TXT_MONO);
    ui_text("Son et musique", 328, 80, 32, COL_INK, TXT_BOLD);

    ui_section("01", "MUSIQUE", 330, 140);
    ui_text_right("← → pour changer", 950, 140, 12, COL_GRAY, TXT_MONO);
    for (t = 0; t < music_track_count(); t++) {
        track_row(a, t, (Rectangle){ 330, y, 620, 50 });
        y += 58;
    }
    track_row(a, MUSIC_NONE, (Rectangle){ 330, y, 620, 50 });

    ui_section("02", "VOLUME", 330, 474);
    music_set_volume(volume_slider(a, "Musique", music_volume(), 498));
    audio_set_sfx_volume(volume_slider(a, "Effets sonores", audio_sfx_volume(), 540));
    if (audio_is_muted()) {
        ui_text("tout le son est coupé · M pour le remettre", 330, 580, 12, COL_INK, TXT_MONO_BOLD);
    }

    if (ui_button((Rectangle){ 330, 608, 260, 50 }, a->tut_done ? "Revoir le tutoriel" : "Tutoriel réactivé",
                  NULL, a->mouse, false) && a->tut_done) {
        a->tut_done = false;                          /* il se relancera à la prochaine partie */
        a->settings_dirty = true;
        audio_play(SFX_CLICK);
    }
    if (ui_button((Rectangle){ 750, 608, 200, 50 }, "Retour", "ÉCHAP", a->mouse, true)) action = ACTION_BACK;
    return action;
}
