/* Écran de jeu : barre du haut, clients, frigo, tapis et panneau latéral. */

#include <math.h>

#include "app/app.h"
#include "app/icons.h"
#include "app/theme.h"
#include "app/ui.h"

#define BELT_STRIP CLITERAL(Rectangle){ 396, 622, 488, 70 }

/* Disposition de l'arbre du tas dans le mode "sous le capot" */
#define TREE_X  932.0f
#define TREE_W  308.0f
#define TREE_Y  182.0f
#define TREE_DY 52.0f

/* ---------------------------------------------------------------------------
 * Géométrie partagée avec la gestion des entrées (main.c)
 * ------------------------------------------------------------------------- */

int play_slot_at(Vector2 p) {
    int slot;
    for (slot = 0; slot < FRIDGE_SLOTS; slot++) {
        if (CheckCollisionPointRec(p, fridge_cell_rect(slot))) {
            return slot;
        }
    }
    return -1;
}

bool play_belt_hit(Vector2 p) { return CheckCollisionPointRec(p, BELT_STRIP); }
Vector2 play_slot_center(int slot) { return rect_center(fridge_cell_rect(slot)); }
Vector2 play_counter_center(void) { return rect_center(counter_card_rect()); }
Vector2 play_belt_center(void) { return rect_center(BELT_STRIP); }
Vector2 play_fridge_header(void) { return (Vector2){ 640, 124 }; }

static int tree_depth(int i) {
    int d = 0;
    while ((1 << (d + 1)) - 1 <= i) d++;
    return d;
}

static Vector2 tree_pos(int i) {
    int d = tree_depth(i);
    int first = (1 << d) - 1;
    float slots = (float)(1 << d);
    return (Vector2){ TREE_X + ((float)(i - first) + 0.5f) * TREE_W / slots, TREE_Y + (float)d * TREE_DY };
}

static float tree_radius(int i) {
    int d = tree_depth(i);
    return d < 3 ? 16.0f : (d == 3 ? 14.0f : 11.0f);
}

static int tree_node_at(const App *a, Vector2 p) {
    int i;
    for (i = 0; i < ph_count(&a->game.fridge); i++) {
        if (CheckCollisionPointCircle(p, tree_pos(i), tree_radius(i) + 3.0f)) {
            return i;
        }
    }
    return -1;
}

static bool blink(const App *a, float hz) {
    return fmodf(a->clock * hz, 1.0f) < 0.5f;
}

/* Jauge circulaire : piste claire + arc plein proportionnel à `value`. */
static void ring_gauge(Vector2 c, float inner, float outer, float value, Color fill, Color track) {
    DrawRing(c, inner, outer, 0, 360, 48, track);
    if (value > 0.0f) {
        DrawRing(c, inner, outer, -90, -90 + 360.0f * value, 48, fill);
    }
}

static void tag(const char *text, float x, float y, bool inverted) {
    Vector2 m = ui_measure(text, 10, TXT_MONO_BOLD);
    Rectangle r = { x, y, m.x + 10.0f, 15.0f };
    DrawRectangleRec(r, inverted ? COL_WHITE : COL_INK);
    ui_text(text, x + 5.0f, y + 7.5f - m.y * 0.5f, 10, inverted ? COL_INK : COL_WHITE, TXT_MONO_BOLD);
}

/* ---------------------------------------------------------------------------
 * Barre du haut
 * ------------------------------------------------------------------------- */

static void stat_block(const char *label, const char *value, float x, Color color) {
    ui_text(label, x, 26, 11, COL_GRAY, TXT_MONO);
    ui_text(value, x, 40, 26, color, TXT_MONO_BOLD);
}

static void draw_topbar(const App *a) {
    const Game *g = &a->game;
    float rep = g->reputation / REPUTATION_MAX;
    bool low = rep < CRITICAL_RATIO;

    ui_panel(RECT_TOPBAR);
    draw_fridge_logo((Vector2){ 52, 48 }, 30, COL_INK, COL_WHITE);
    ui_text("Frigo Rush", 74, 34, 22, COL_INK, TXT_BOLD);
    DrawLineEx((Vector2){ 250, 30 }, (Vector2){ 250, 66 }, 1.0f, COL_LIGHT);

    stat_block("SCORE", TextFormat("%06d", (int)(a->display_score + 0.5f)), 276, COL_INK);
    stat_block("COMBO", TextFormat("×%.1f", game_combo_multiplier(g)), 440, g->combo > 0 ? COL_INK : COL_LIGHT);
    if (g->combo > 1) {
        ui_text(TextFormat("%d d'affilée", g->combo), 518, 50, 12, COL_GRAY, TXT_SANS);
    }
    stat_block("NIVEAU", TextFormat("%02d", g->level), 640, COL_INK);
    ui_bar((Rectangle){ 690, 56, 150, 4 }, game_level_progress(g), COL_INK, COL_LIGHT);
    ui_text("niveau suivant", 690, 38, 11, COL_GRAY, TXT_SANS);

    ui_text("RÉPUTATION", 900, 26, 11, COL_GRAY, TXT_MONO);
    ui_text_right(TextFormat("%3d%%", (int)ceilf(g->reputation)), 1236, 22, 14, COL_INK, TXT_MONO_BOLD);
    ui_bar((Rectangle){ 900, 50, 336, 10 }, rep, low && blink(a, 3) ? COL_GRAY : COL_INK, COL_LIGHT);
    if (low) {
        tag("DANGER", 1000, 24, false);
    }
}

/* ---------------------------------------------------------------------------
 * Clients
 * ------------------------------------------------------------------------- */

static bool fridge_has(const Game *g, Ingredient kind) {
    int i;
    for (i = 0; i < ph_count(&g->fridge); i++) {
        if (((const Product *)ph_at(&g->fridge, i))->kind == kind) return true;
    }
    return false;
}

static void draw_counter_card(const App *a) {
    const Game *g = &a->game;
    const Customer *c = game_counter_customer(g);
    Rectangle card = counter_card_rect();
    const Recipe *r;
    float ratio, size = 84.0f, gap = 12.0f, total, x0;
    bool low;
    int j;

    if (c == NULL) {
        ui_box(card, 4.0f, COL_PAPER, BLANK, 0.0f);
        ui_text_centered("Personne au comptoir", card.x + card.width * 0.5f, card.y + 96, 17, COL_INK2, TXT_BOLD);
        ui_text_centered("les clients arrivent…", card.x + card.width * 0.5f, card.y + 124, 13, COL_GRAY, TXT_SANS);
        return;
    }
    r = recipe_get(c->recipe);
    ratio = c->patience / c->patience_max;
    low = ratio < CRITICAL_RATIO;

    ui_box(card, 4.0f, COL_PAPER, COL_INK, a->counter_bump > 0.0f ? 1.0f + 3.0f * a->counter_bump : 0.0f);
    if (low && blink(a, 3)) {
        ui_box(card, 4.0f, BLANK, COL_INK, 3.0f);
    }

    draw_avatar(c->avatar, (Vector2){ card.x + 44, card.y + 50 }, 32, ratio, COL_INK, COL_WHITE);
    ui_text("AU COMPTOIR", card.x + 92, card.y + 20, 11, COL_GRAY, TXT_MONO);
    ui_text(r->name, card.x + 92, card.y + 36, 22, COL_INK, TXT_BOLD);

    total = (float)r->count * size + (float)(r->count - 1) * gap;
    x0 = card.x + (card.width - total) * 0.5f;
    for (j = 0; j < r->count; j++) {
        Rectangle b = { x0 + (float)j * (size + gap), card.y + 86, size, size };
        Vector2 ic = { b.x + size * 0.5f, b.y + 36 };
        if (c->filled[j]) {
            ui_box(b, 4.0f, COL_INK, BLANK, 0.0f);
            ui_check(ic, 30, COL_WHITE);
            ui_text_centered("servi", ic.x, b.y + 62, 12, COL_WHITE, TXT_MONO);
        } else {
            ui_box(b, 4.0f, COL_WHITE, COL_LIGHT, 1.0f);
            draw_ingredient(r->ing[j], ic, 21);
            ui_text_centered(ingredient_info(r->ing[j])->name, ic.x, b.y + 62, 12, COL_INK2, TXT_SANS);
            if (fridge_has(g, r->ing[j])) {
                DrawRectangleRec((Rectangle){ b.x + size - 12, b.y + 6, 6, 6 }, COL_INK);
            }
        }
    }

    ui_text("PATIENCE", card.x + 16, card.y + 186, 11, COL_GRAY, TXT_MONO);
    ui_text_right(TextFormat("%2.0f s", ceilf(c->patience)), card.x + card.width - 16, card.y + 184, 12, COL_INK, TXT_MONO_BOLD);
    ui_bar((Rectangle){ card.x + 16, card.y + 206, card.width - 32, 6 }, ratio, COL_INK, COL_LIGHT);
}

static void draw_clients(const App *a) {
    const Game *g = &a->game;
    int count = rq_count(&g->line);
    int i, j;

    ui_panel(RECT_CLIENTS);
    ui_section("01", "CLIENTS", 44, 110);
    ui_text_right(TextFormat("%d/%d", count, LINE_CAPACITY), 344, 110, 12, COL_GRAY, TXT_MONO);
    draw_counter_card(a);

    ui_text("EN ATTENTE", 44, 394, 11, COL_GRAY, TXT_MONO);
    for (i = 0; i < LINE_CAPACITY - 1; i++) {
        Rectangle r = queue_card_rect(i);
        const Customer *c = rq_at(&g->line, i + 1);
        if (c == NULL) {
            ui_box(r, 4.0f, BLANK, COL_FAINT, 1.0f);
            continue;
        }
        {
            const Recipe *rec = recipe_get(c->recipe);
            float ratio = c->patience / c->patience_max;
            ui_box(r, 4.0f, COL_PAPER, BLANK, 0.0f);
            draw_avatar(c->avatar, (Vector2){ r.x + 30, r.y + 30 }, 20, ratio, COL_INK, COL_WHITE);
            ui_text(rec->name, r.x + 60, r.y + 9, 15, COL_INK, TXT_BOLD);
            for (j = 0; j < rec->count; j++) {
                draw_ingredient(rec->ing[j], (Vector2){ r.x + 70 + (float)j * 26, r.y + 42 }, 9);
            }
            ui_bar((Rectangle){ r.x + r.width - 84, r.y + 41, 68, 3 }, ratio, COL_INK2, COL_LIGHT);
        }
    }
}

/* ---------------------------------------------------------------------------
 * Frigo
 * ------------------------------------------------------------------------- */

static void draw_cell(const App *a, int slot, int root_slot) {
    const Game *g = &a->game;
    const Product *p = game_product_in_slot(g, slot);
    Rectangle r = fridge_cell_rect(slot);

    if (a->slot_shake[slot] > 0.0f) {
        r.x += sinf(a->clock * 70.0f) * 7.0f * a->slot_shake[slot];
    }
    if (p == NULL) {
        ui_box(r, 4.0f, COL_FAINT, BLANK, 0.0f);
        return;
    }
    {
        float fresh = game_freshness(g, p);
        bool critical = fresh < CRITICAL_RATIO;      /* produit affiché en négatif */
        bool hover = a->hover_slot == slot;
        bool wanted = game_is_wanted(g, p->kind);
        int heap_index = game_heap_index_of_slot(g, slot);
        Color bg = critical ? COL_INK : COL_WHITE;
        Color fg = critical ? COL_WHITE : COL_INK;
        Color sub = critical ? Fade(COL_WHITE, 0.65f) : COL_GRAY;
        Vector2 ic;

        if (hover) r.y -= 2.0f;
        ic = (Vector2){ r.x + r.width * 0.5f, r.y + 40 };

        ui_box(r, 4.0f, bg, hover ? COL_INK : COL_LIGHT, hover ? 1.5f : 1.0f);
        if (wanted) {
            ui_box((Rectangle){ r.x - 4, r.y - 4, r.width + 8, r.height + 8 }, 6.0f, BLANK, COL_INK, 2.0f);
        }
        if (a->xray && a->hover_node >= 0 && a->hover_node == heap_index) {
            ui_box((Rectangle){ r.x - 4, r.y - 4, r.width + 8, r.height + 8 }, 6.0f, BLANK, COL_INK, 3.0f);
        }

        ring_gauge(ic, 29, 32, fresh, fg, critical ? Fade(COL_WHITE, 0.2f) : COL_FAINT);
        draw_ingredient(p->kind, ic, 19);
        ui_text_centered(ingredient_info(p->kind)->name, ic.x, r.y + 73, 12, sub, TXT_SANS);
        if (!critical || blink(a, 2.5f)) {
            ui_text_right(TextFormat("%.0fs", ceilf(p->expires_at - g->time)), r.x + r.width - 8, r.y + 6, 11, fg, TXT_MONO_BOLD);
        }
        if (slot == root_slot) {
            tag("URGENT", r.x + 6, r.y + 6, critical);
        }
        if (wanted) {
            Rectangle b = { r.x + r.width - 22, r.y + r.height - 22, 16, 16 };
            DrawRectangleRec(b, fg);
            ui_check(rect_center(b), 10, bg);
        }
        if (a->xray) {
            ui_text(TextFormat("#%d", heap_index), r.x + 8, r.y + r.height - 20, 11, fg, TXT_MONO_BOLD);
        }
        if (a->slot_flash[slot] > 0.0f) {
            ui_box(r, 4.0f, Fade(COL_INK, 0.25f * a->slot_flash[slot]), BLANK, 0.0f);
        }
    }
}

static void draw_fridge(const App *a) {
    const Game *g = &a->game;
    const Product *top = ph_peek(&g->fridge);
    int root_slot = top != NULL ? top->slot : -1;
    int slot;

    ui_panel(RECT_FRIDGE);
    ui_section("02", "FRIGO", 404, 110);
    ui_text(TextFormat("%02d/%d", ph_count(&g->fridge), FRIDGE_SLOTS), 476, 110, 12,
            ph_is_full(&g->fridge) ? COL_INK : COL_GRAY, TXT_MONO);
    ui_text_right("clique un produit demandé pour servir", 876, 109, 13, COL_GRAY, TXT_SANS);
    DrawLineEx((Vector2){ 404, 136 }, (Vector2){ 876, 136 }, 1.0f, COL_FAINT);

    for (slot = 0; slot < FRIDGE_SLOTS; slot++) {
        draw_cell(a, slot, root_slot);
    }
}

/* ---------------------------------------------------------------------------
 * Tapis de livraison
 * ------------------------------------------------------------------------- */

static void draw_belt(const App *a) {
    const Game *g = &a->game;
    Rectangle strip = BELT_STRIP;
    int count = rq_count(&g->belt);
    float offset = fmodf(a->clock * 36.0f, 28.0f);
    float x;
    int i;

    ui_panel(RECT_BELT);
    ui_section("03", "TAPIS DE LIVRAISON", 404, 603);
    if (rq_is_full(&g->belt)) {
        if (blink(a, 3)) tag("TAPIS PLEIN", 790, 603, false);
    } else {
        ui_text_right(TextFormat("%d/%d · espace ou clic pour ranger", count, BELT_CAPACITY), 876, 601, 12, COL_GRAY, TXT_SANS);
    }

    ui_box(strip, 4.0f, play_belt_hit(a->mouse) ? COL_FAINT : COL_PAPER, BLANK, 0.0f);
    for (x = strip.x + strip.width - 14.0f - offset; x > strip.x + 14.0f; x -= 28.0f) {
        float cy = strip.y + strip.height * 0.5f;
        DrawLineEx((Vector2){ x, cy - 6 }, (Vector2){ x - 5, cy }, 1.5f, COL_LIGHT);
        DrawLineEx((Vector2){ x - 5, cy }, (Vector2){ x, cy + 6 }, 1.5f, COL_LIGHT);
    }
    for (i = 0; i < count; i++) {
        const Product *p = rq_at(&g->belt, i);
        Rectangle r = belt_slot_rect(i);
        bool head = i == 0;                       /* tête de file : prochaine caisse rangée */
        ui_box(r, 3.0f, head ? COL_INK : COL_WHITE, COL_INK, 1.5f);
        DrawLineEx((Vector2){ r.x + 4, r.y + 12 }, (Vector2){ r.x + r.width - 4, r.y + 12 }, 1.0f,
                   head ? Fade(COL_WHITE, 0.3f) : COL_LIGHT);
        draw_ingredient(p->kind, (Vector2){ r.x + r.width * 0.5f, r.y + 35 }, 15);
    }
}

/* ---------------------------------------------------------------------------
 * Panneau latéral
 * ------------------------------------------------------------------------- */

static void stat_row(const char *label, int value, float y) {
    ui_text(label, 936, y, 14, COL_INK2, TXT_SANS);
    ui_text_right(TextFormat("%03d", value), 1236, y, 14, COL_INK, TXT_MONO_BOLD);
    DrawLineEx((Vector2){ 936, y + 24 }, (Vector2){ 1236, y + 24 }, 1.0f, COL_FAINT);
}

static void control_row(const char *key, const char *label, float y) {
    float w = ui_key(key, 936, y);
    ui_text(label, 936 + w + 12, y + 3, 14, COL_INK2, TXT_SANS);
}

static void draw_side_normal(const App *a) {
    const Game *g = &a->game;
    const Product *top = ph_peek(&g->fridge);
    Rectangle card = { 932, 136, 308, 100 };

    ui_section("04", "PROCHAIN À PÉRIMER", 936, 110);
    ui_box(card, 4.0f, COL_PAPER, BLANK, 0.0f);
    if (top != NULL) {
        float fresh = game_freshness(g, top);
        Vector2 ic = { 984, 186 };
        ring_gauge(ic, 30, 33, fresh, COL_INK, COL_LIGHT);
        draw_ingredient(top->kind, ic, 20);
        ui_text(ingredient_info(top->kind)->name, 1032, 150, 20, COL_INK, TXT_BOLD);
        ui_text(TextFormat("périme dans %.1f s", fmaxf(0.0f, top->expires_at - g->time)), 1032, 177, 13, COL_INK2, TXT_MONO);
        ui_text("racine du tas · lue en O(1)", 1032, 203, 12, COL_GRAY, TXT_SANS);
    } else {
        ui_text_centered("frigo vide", card.x + card.width * 0.5f, card.y + 40, 14, COL_GRAY, TXT_MONO);
    }

    ui_section("05", "STATISTIQUES", 936, 258);
    stat_row("Plats servis", g->served, 284);
    stat_row("Bonus anti-gaspi", g->anti_gaspi, 314);
    stat_row("Produits gaspillés", g->wasted, 344);
    stat_row("Clients partis", g->lost_customers, 374);
    stat_row("Meilleur combo", g->best_combo, 404);

    ui_section("06", "CONTRÔLES", 936, 448);
    control_row("CLIC", "Servir avec un produit", 474);
    control_row("ESPACE", "Ranger la livraison", 504);
    control_row("TAB", "Voir sous le capot", 534);
    control_row("P", "Pause", 564);
    control_row("M", "Couper le son", 594);
    ui_text_wrapped("Astuce : sers le produit le plus urgent de sa sorte pour le bonus anti-gaspi.",
                    936, 636, 300, 12, COL_GRAY);
}

static void draw_ring_queue(const App *a, const RingQueue *q, Vector2 c, float radius, const char *title, bool customers) {
    int occupant[LINE_CAPACITY > BELT_CAPACITY ? LINE_CAPACITY : BELT_CAPACITY];
    int s, i;

    for (s = 0; s < q->capacity; s++) occupant[s] = -1;
    for (i = 0; i < rq_count(q); i++) occupant[rq_slot_of(q, i)] = i;

    DrawRing(c, radius - 1, radius + 1, 0, 360, 48, COL_LIGHT);
    for (s = 0; s < q->capacity; s++) {
        float ang = (-90.0f + 360.0f * (float)s / (float)q->capacity) * DEG2RAD;
        Vector2 p = { c.x + cosf(ang) * radius, c.y + sinf(ang) * radius };
        Vector2 out = { c.x + cosf(ang) * (radius + 25), c.y + sinf(ang) * (radius + 25) };
        DrawCircleV(p, 15, COL_WHITE);
        DrawRing(p, 14, 15.5f, 0, 360, 24, occupant[s] >= 0 ? COL_INK : COL_LIGHT);
        if (occupant[s] >= 0) {
            if (customers) {
                const Customer *cu = rq_at(q, occupant[s]);
                draw_avatar(cu->avatar, p, 11, cu->patience / cu->patience_max, COL_INK, COL_WHITE);
            } else {
                const Product *pr = rq_at(q, occupant[s]);
                draw_ingredient(pr->kind, p, 8);
            }
        }
        /* repères : carré plein = tête (lecture), carré vide = queue (écriture) */
        if (s == q->head && !rq_is_empty(q)) {
            DrawRectangleRec((Rectangle){ out.x - 5, out.y - 5, 10, 10 }, COL_INK);
        } else if (s == q->tail && !rq_is_full(q)) {
            DrawRectangleLinesEx((Rectangle){ out.x - 5, out.y - 5, 10, 10 }, 1.5f,
                                 blink(a, 1.5f) ? COL_INK : COL_GRAY);
        } else {
            ui_text_centered(TextFormat("%d", s), out.x, out.y - 7, 10, COL_GRAY, TXT_MONO);
        }
    }
    ui_text_centered(title, c.x, c.y - 15, 11, COL_INK, TXT_MONO_BOLD);
    ui_text_centered(TextFormat("%d/%d", rq_count(q), q->capacity), c.x, c.y + 2, 11, COL_GRAY, TXT_MONO);
    ui_text_centered(TextFormat("tête %d · queue %d", q->head, q->tail), c.x, c.y + radius + 34, 11, COL_INK2, TXT_MONO);
}

static void draw_side_xray(const App *a) {
    const Game *g = &a->game;
    int n = ph_count(&g->fridge);
    int i;

    ui_section("04", "SOUS LE CAPOT", 936, 110);
    ui_text_right("tab pour fermer", 1236, 109, 12, COL_GRAY, TXT_SANS);
    ui_text("fig. 1 — le frigo est un tas binaire trié par péremption", 936, 134, 11, COL_GRAY, TXT_SANS);

    for (i = 1; i < n; i++) {
        bool on_path = false;
        int k = a->hover_node;
        while (k > 0) {
            if (k == i) { on_path = true; break; }
            k = ph_parent(k);
        }
        DrawLineEx(tree_pos(ph_parent(i)), tree_pos(i), on_path ? 3.0f : 1.0f, on_path ? COL_INK : COL_LIGHT);
    }
    for (i = 0; i < n; i++) {
        const Product *p = ph_at(&g->fridge, i);
        Vector2 pos = tree_pos(i);
        float rad = tree_radius(i);
        bool hovered = i == a->hover_node
                    || (a->hover_slot >= 0 && game_heap_index_of_slot(g, a->hover_slot) == i);
        bool root = i == 0;
        Color bg = root || hovered ? COL_INK : COL_WHITE;
        DrawCircleV(pos, rad + 2, bg);
        DrawRing(pos, rad + 1, rad + 2.5f, 0, 360, 24, COL_INK);
        draw_ingredient(p->kind, pos, rad * 0.6f);
        ui_text_centered(TextFormat("%d", i), pos.x, pos.y + rad + 4, 10, hovered ? COL_INK : COL_GRAY, TXT_MONO);
    }
    if (n > 0) {
        Vector2 root = tree_pos(0);
        ui_text("← racine", root.x + 26, root.y - 7, 11, COL_INK, TXT_MONO);
    } else {
        ui_text_centered("le tas est vide", TREE_X + TREE_W * 0.5f, TREE_Y + 60, 13, COL_GRAY, TXT_MONO);
    }
    ui_text_wrapped(TextFormat("%d/%d éléments. Lire la racine : O(1). Ranger ou retirer : O(log n).",
                               n, FRIDGE_SLOTS), 936, 410, 300, 12, COL_INK2);

    ui_text("fig. 2 — files circulaires (FIFO)", 936, 456, 11, COL_GRAY, TXT_SANS);
    draw_ring_queue(a, &g->belt, (Vector2){ 1006, 548 }, 50, "TAPIS", false);
    draw_ring_queue(a, &g->line, (Vector2){ 1168, 548 }, 50, "CLIENTS", true);

    DrawRectangleRec((Rectangle){ 940, 667, 10, 10 }, COL_INK);
    ui_text("tête : on défile", 958, 663, 12, COL_INK2, TXT_SANS);
    DrawRectangleLinesEx((Rectangle){ 1090, 667, 10, 10 }, 1.5f, COL_INK);
    ui_text("queue : on enfile", 1108, 663, 12, COL_INK2, TXT_SANS);
}

static void draw_level_banner(const App *a) {
    float k = a->level_banner / 2.0f;
    Vector2 c = rect_center(RECT_FRIDGE);
    Rectangle r = { c.x - 170, c.y - 60, 340, 116 };

    if (a->level_banner <= 0.0f || k < 0.08f) return;
    DrawRectangleRec(r, COL_INK);
    ui_text_centered(TextFormat("NIVEAU %02d", a->banner_level), c.x, c.y - 46, 46, COL_WHITE, TXT_MONO_BOLD);
    ui_text_centered("le rythme accélère", c.x, c.y + 18, 15, Fade(COL_WHITE, 0.7f), TXT_SANS);
}

void play_draw(App *a) {
    a->hover_slot = play_slot_at(a->mouse);
    if (a->hover_slot >= 0 && game_product_in_slot(&a->game, a->hover_slot) == NULL) {
        a->hover_slot = -1;
    }
    a->hover_node = a->xray ? tree_node_at(a, a->mouse) : -1;

    draw_topbar(a);
    draw_clients(a);
    draw_fridge(a);
    draw_belt(a);
    ui_panel(RECT_SIDE);
    if (a->xray) {
        draw_side_xray(a);
    } else {
        draw_side_normal(a);
    }
    draw_level_banner(a);
}
