#include "app/tutorial.h"

#include <math.h>

#include "app/audio.h"
#include "app/fx.h"
#include "app/theme.h"
#include "app/ui.h"

typedef enum {
    TUT_OFF,
    TUT_STOCK,
    TUT_SERVE,
    TUT_FRESH,
    TUT_XRAY,
    TUT_LAST = TUT_XRAY
} TutStep;

#define BUBBLE_W    340.0f
#define PAD         18.0f
#define BODY_SIZE   14.0f
#define SLOW_MOTION 0.5f

typedef struct {
    Rectangle target;
    const char *title;
    const char *body;
    bool has_next;        /* étape validée par un bouton plutôt que par une action */
} StepInfo;

static const Rectangle FRIDGE_PANEL = { 384, 96, 512, 484 };
static const Rectangle NEXT_CARD = { 932, 136, 308, 100 };

static int wanted_slot(const Game *g) {
    int slot;
    for (slot = 0; slot < FRIDGE_SLOTS; slot++) {
        const Product *p = game_product_in_slot(g, slot);
        if (p != NULL && game_is_wanted(g, p->kind)) return slot;
    }
    return -1;
}

static StepInfo step_info(const App *a) {
    const Game *g = &a->game;
    StepInfo s = { FRIDGE_PANEL, "", "", false };

    switch (a->tut_step) {
        case TUT_STOCK:
            s.title = "Ranger les livraisons";
            if (rq_is_empty(&g->belt)) {
                s.target = RECT_BELT;
                s.body = "Les caisses arrivent sur ce tapis. La première est en route...";
            } else {
                s.target = belt_slot_rect(0);
                s.body = "Appuie sur ESPACE (ou clique sur le tapis) pour ranger la caisse en tête dans le frigo.";
            }
            break;
        case TUT_SERVE: {
            int slot = wanted_slot(g);
            if (game_counter_customer(g) == NULL) {
                s.target = counter_card_rect();
                s.title = "Le comptoir";
                s.body = "Un client va arriver ici avec sa commande. Continue de ranger les caisses en attendant.";
            } else if (slot < 0) {
                s.target = counter_card_rect();
                s.title = "Le client attend";
                s.body = rq_is_empty(&g->belt)
                    ? "Il lui faut les produits affichés ici. Attends qu'ils arrivent sur le tapis, puis range-les (ESPACE)."
                    : "Il lui faut les produits affichés ici. Range des caisses (ESPACE) jusqu'à en avoir un dans le frigo.";
            } else {
                s.target = fridge_cell_rect(slot);
                s.title = "Servir le client";
                s.body = "Ce produit est commandé (case encadrée). Clique dessus pour le donner au client.";
            }
            break;
        }
        case TUT_FRESH: {
            const Product *top = ph_peek(&g->fridge);
            if (top != NULL) s.target = fridge_cell_rect(top->slot);
            s.title = "Attention aux dates";
            s.body = "L'anneau se vide avec le temps. Le produit marqué URGENT périme le premier : "
                     "sers-le en priorité, sinon il part à la poubelle.";
            s.has_next = true;
            break;
        }
        case TUT_XRAY:
        default:
            s.target = NEXT_CARD;
            s.title = "Sous le capot";
            s.body = "Appuie sur TAB pour voir le frigo comme un tas binaire et le tapis comme une file "
                     "circulaire, en direct.";
            s.has_next = true;
            break;
    }
    return s;
}

/* Place la bulle sous la cible, sinon au-dessus, sinon par-dessus. */
static Rectangle bubble_rect(const StepInfo *s, bool *below) {
    float h = PAD + 14 + 8 + 22 + 6 + ui_wrapped_height(s->body, BUBBLE_W - 2 * PAD, BODY_SIZE) + 12 + 30 + PAD;
    float cx = s->target.x + s->target.width * 0.5f;
    float x = fminf(fmaxf(cx - BUBBLE_W * 0.5f, 16.0f), VIRTUAL_W - 16.0f - BUBBLE_W);
    float y;

    *below = true;
    if (s->target.y + s->target.height + 16 + h < VIRTUAL_H - 12) {
        y = s->target.y + s->target.height + 16;
    } else if (s->target.y - 16 - h > 12) {
        y = s->target.y - 16 - h;
        *below = false;
    } else {
        y = s->target.y + 24;
    }
    return (Rectangle){ x, y, BUBBLE_W, h };
}

static Rectangle skip_rect(Rectangle b) {
    return (Rectangle){ b.x + PAD, b.y + b.height - PAD - 30, 150, 30 };
}

static Rectangle next_rect(Rectangle b) {
    return (Rectangle){ b.x + b.width - PAD - 150, b.y + b.height - PAD - 30, 150, 30 };
}

static void finish(App *a, bool skipped) {
    a->tut_step = TUT_OFF;
    a->tut_done = true;
    a->settings_dirty = true;
    if (!skipped) {
        fx_text((Vector2){ VIRTUAL_W * 0.5f, 300 }, "À TOI DE JOUER", 22, true);
        audio_play(SFX_LEVEL_UP);
    }
}

static void advance(App *a) {
    if (a->tut_step >= TUT_LAST) {
        finish(a, false);
    } else {
        a->tut_step++;
        audio_play(SFX_CLICK);
    }
}

void tutorial_begin(App *a) {
    a->tut_step = a->tut_done ? TUT_OFF : TUT_STOCK;
}

bool tutorial_active(const App *a) {
    return a->tut_step != TUT_OFF;
}

float tutorial_time_scale(const App *a) {
    return tutorial_active(a) ? SLOW_MOTION : 1.0f;
}

void tutorial_on_event(App *a, GameEventType type) {
    if ((a->tut_step == TUT_STOCK && type == EV_STOCKED)
        || (a->tut_step == TUT_SERVE && (type == EV_INGREDIENT_OK || type == EV_DISH_SERVED))) {
        advance(a);
    }
}

void tutorial_on_xray(App *a) {
    if (a->tut_step == TUT_XRAY) finish(a, false);
}

void tutorial_next(App *a) {
    if (tutorial_active(a) && step_info(a).has_next) advance(a);
}

bool tutorial_hit(const App *a, Vector2 p) {
    StepInfo s;
    bool below;
    if (!tutorial_active(a)) return false;
    s = step_info(a);
    return CheckCollisionPointRec(p, bubble_rect(&s, &below));
}

void tutorial_draw(App *a) {
    StepInfo s;
    Rectangle b, t, skip;
    bool below, hover_skip;
    float pulse, px, y;

    if (!tutorial_active(a)) return;
    s = step_info(a);
    b = bubble_rect(&s, &below);

    /* cadre qui pulse autour de la cible */
    pulse = 0.5f + 0.5f * sinf(a->clock * 5.0f);
    t = (Rectangle){ s.target.x - 6, s.target.y - 6, s.target.width + 12, s.target.height + 12 };
    ui_box(t, 8.0f, BLANK, Fade(COL_INK, 0.45f + 0.55f * pulse), 3.0f);

    /* bulle en négatif, avec une petite pointe vers la cible */
    px = fminf(fmaxf(s.target.x + s.target.width * 0.5f, b.x + 24), b.x + b.width - 24);
    if (below && b.y > s.target.y) {
        DrawTriangle((Vector2){ px, b.y - 10 }, (Vector2){ px - 10, b.y + 1 }, (Vector2){ px + 10, b.y + 1 }, COL_INK);
    } else if (!below) {
        DrawTriangle((Vector2){ px - 10, b.y + b.height - 1 }, (Vector2){ px, b.y + b.height + 10 },
                     (Vector2){ px + 10, b.y + b.height - 1 }, COL_INK);
    }
    ui_box(b, 6.0f, COL_INK, BLANK, 0.0f);

    y = b.y + PAD;
    ui_text(TextFormat("TUTORIEL · %d/%d", a->tut_step, (int)TUT_LAST), b.x + PAD, y, 11, Fade(COL_WHITE, 0.6f), TXT_MONO);
    y += 14 + 8;
    ui_text(s.title, b.x + PAD, y, 19, COL_WHITE, TXT_BOLD);
    y += 22 + 6;
    ui_text_wrapped(s.body, b.x + PAD, y, b.width - 2 * PAD, BODY_SIZE, Fade(COL_WHITE, 0.85f));

    skip = skip_rect(b);
    hover_skip = CheckCollisionPointRec(a->mouse, skip);
    ui_text("passer le tutoriel", skip.x, skip.y + 8, 12, Fade(COL_WHITE, hover_skip ? 1.0f : 0.55f), TXT_MONO);
    if (hover_skip) {
        DrawLineEx((Vector2){ skip.x, skip.y + 24 }, (Vector2){ skip.x + ui_measure("passer le tutoriel", 12, TXT_MONO).x, skip.y + 24 },
                   1.0f, COL_WHITE);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            finish(a, true);
            return;
        }
    }
    if (s.has_next && ui_button(next_rect(b), a->tut_step == TUT_LAST ? "Terminer" : "Suivant", "ENTRÉE", a->mouse, false)) {
        advance(a);
    }
}
