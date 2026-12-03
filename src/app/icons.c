#include "app/icons.h"

#include <math.h>

static Vector2 at(Vector2 c, float r, float dx, float dy) {
    return (Vector2){ c.x + dx * r, c.y + dy * r };
}

static Rectangle box(Vector2 c, float r, float x, float y, float w, float h) {
    return (Rectangle){ c.x + x * r, c.y + y * r, w * r, h * r };
}

/* raylib n'affiche un triangle que dans un sens de parcours précis :
 * on remet les sommets dans le bon ordre quel que soit l'ordre fourni. */
static void tri(Vector2 a, Vector2 b, Vector2 c, Color color) {
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > 0.0f) {
        DrawTriangle(a, c, b, color);
    } else {
        DrawTriangle(a, b, c, color);
    }
}

/* Les aliments sont la seule touche de couleur du jeu : l'interface reste en
 * noir et blanc, les produits gardent leurs vraies couleurs pour se reconnaître
 * d'un coup d'oeil. Chaque dessin utilise une teinte principale, une teinte
 * sombre pour les détails et une claire pour les reflets. */
#define RGB(r, g, b) ((Color){ r, g, b, 255 })

static void draw_milk(Vector2 c, float r) {
    Color body = RGB(66, 133, 214), dark = RGB(36, 86, 160), label = RGB(250, 250, 247);
    DrawRectangleRounded(box(c, r, -0.34f, -1.0f, 0.68f, 0.22f), 0.3f, 4, dark);
    DrawRectangleRec(box(c, r, -0.24f, -0.82f, 0.48f, 0.42f), body);
    DrawRectangleRounded(box(c, r, -0.5f, -0.48f, 1.0f, 1.4f), 0.3f, 6, body);
    DrawRectangleRec(box(c, r, -0.5f, 0.0f, 1.0f, 0.42f), label);
    DrawRectangleRec(box(c, r, -0.5f, 0.08f, 1.0f, 0.07f), dark);
    DrawRectangleRec(box(c, r, -0.5f, 0.27f, 1.0f, 0.07f), dark);
}

static void draw_tomato(Vector2 c, float r) {
    Color red = RGB(226, 61, 45), leaf = RGB(58, 150, 68);
    int i;
    DrawCircleV(at(c, r, 0, 0.12f), 0.84f * r, red);
    for (i = 0; i < 5; i++) {
        float ang = -PI / 2 + (float)i * 2.0f * PI / 5.0f;
        tri(at(c, r, -0.09f, -0.5f), at(c, r, 0.09f, -0.5f),
            at(c, r, cosf(ang) * 0.4f, -0.5f + sinf(ang) * 0.24f), leaf);
    }
    DrawRectangleRec(box(c, r, -0.05f, -0.98f, 0.1f, 0.3f), leaf);
    DrawRing(at(c, r, 0, 0.12f), 0.52f * r, 0.6f * r, 200, 250, 8, Fade(WHITE, 0.7f));
}

static void draw_cheese(Vector2 c, float r) {
    Color yellow = RGB(247, 192, 48), hole = RGB(214, 148, 24);
    tri(at(c, r, -0.95f, 0.58f), at(c, r, 0.9f, 0.58f), at(c, r, 0.9f, -0.62f), yellow);
    DrawCircleV(at(c, r, 0.5f, -0.05f), 0.14f * r, hole);
    DrawCircleV(at(c, r, 0.12f, 0.3f), 0.11f * r, hole);
    DrawCircleV(at(c, r, 0.62f, 0.36f), 0.08f * r, hole);
}

static void draw_egg(Vector2 c, float r) {
    Color shell = RGB(236, 204, 156), edge = RGB(196, 152, 96);
    DrawEllipse((int)c.x, (int)(c.y + 0.04f * r), 0.66f * r, 0.88f * r, edge);
    DrawEllipse((int)c.x, (int)(c.y + 0.04f * r), 0.6f * r, 0.82f * r, shell);
    DrawEllipse((int)(c.x - 0.2f * r), (int)(c.y - 0.28f * r), 0.09f * r, 0.17f * r, Fade(WHITE, 0.85f));
}

static void draw_salad(Vector2 c, float r) {
    Color leaf = RGB(104, 178, 72), dark = RGB(62, 132, 48), vein = RGB(206, 232, 168);
    DrawCircleV(at(c, r, -0.42f, 0.2f), 0.44f * r, dark);
    DrawCircleV(at(c, r, 0.42f, 0.2f), 0.44f * r, dark);
    DrawCircleV(at(c, r, 0.0f, -0.28f), 0.48f * r, leaf);
    DrawCircleV(at(c, r, 0.0f, 0.3f), 0.5f * r, leaf);
    DrawLineEx(at(c, r, 0.0f, 0.7f), at(c, r, 0.0f, -0.5f), 0.08f * r, vein);
    DrawLineEx(at(c, r, 0.0f, 0.25f), at(c, r, -0.38f, -0.05f), 0.07f * r, vein);
    DrawLineEx(at(c, r, 0.0f, 0.05f), at(c, r, 0.36f, -0.22f), 0.07f * r, vein);
}

static void draw_fish(Vector2 c, float r) {
    Color body = RGB(84, 152, 196), fin = RGB(52, 108, 152), light = RGB(232, 242, 248);
    tri(at(c, r, 0.34f, 0.0f), at(c, r, 0.95f, -0.46f), at(c, r, 0.95f, 0.46f), fin);
    DrawEllipse((int)(c.x - 0.12f * r), (int)c.y, 0.62f * r, 0.4f * r, body);
    DrawCircleV(at(c, r, -0.44f, -0.1f), 0.11f * r, light);
    DrawCircleV(at(c, r, -0.44f, -0.1f), 0.05f * r, RGB(17, 17, 17));
    DrawRing(at(c, r, -0.45f, 0.0f), 0.24f * r, 0.3f * r, -40, 40, 8, fin);
}

static void draw_carrot(Vector2 c, float r) {
    Color orange = RGB(242, 132, 38), line = RGB(204, 92, 20), leaf = RGB(72, 160, 64);
    tri(at(c, r, -0.1f, -0.52f), at(c, r, -0.42f, -0.98f), at(c, r, 0.04f, -0.6f), leaf);
    tri(at(c, r, -0.04f, -0.52f), at(c, r, 0.0f, -1.02f), at(c, r, 0.12f, -0.56f), leaf);
    tri(at(c, r, 0.1f, -0.52f), at(c, r, 0.44f, -0.94f), at(c, r, -0.04f, -0.6f), leaf);
    tri(at(c, r, -0.42f, -0.5f), at(c, r, 0.42f, -0.5f), at(c, r, 0.0f, 0.98f), orange);
    DrawLineEx(at(c, r, -0.28f, -0.18f), at(c, r, -0.02f, -0.18f), 0.07f * r, line);
    DrawLineEx(at(c, r, 0.04f, 0.16f), at(c, r, 0.2f, 0.16f), 0.07f * r, line);
    DrawLineEx(at(c, r, -0.14f, 0.46f), at(c, r, 0.02f, 0.46f), 0.07f * r, line);
}

static void draw_chicken(Vector2 c, float r) {
    Color meat = RGB(196, 112, 52), crisp = RGB(150, 78, 34), bone = RGB(246, 238, 220);
    Color edge = RGB(196, 178, 146);
    DrawLineEx(at(c, r, 0.0f, 0.0f), at(c, r, 0.6f, 0.6f), 0.3f * r, edge);
    DrawCircleV(at(c, r, 0.74f, 0.56f), 0.2f * r, edge);
    DrawCircleV(at(c, r, 0.56f, 0.74f), 0.2f * r, edge);
    DrawLineEx(at(c, r, 0.0f, 0.0f), at(c, r, 0.6f, 0.6f), 0.2f * r, bone);
    DrawCircleV(at(c, r, 0.74f, 0.56f), 0.15f * r, bone);
    DrawCircleV(at(c, r, 0.56f, 0.74f), 0.15f * r, bone);
    DrawCircleV(at(c, r, -0.2f, -0.2f), 0.62f * r, meat);
    DrawRing(at(c, r, -0.2f, -0.2f), 0.5f * r, 0.62f * r, 20, 120, 12, crisp);
    DrawRing(at(c, r, -0.2f, -0.2f), 0.38f * r, 0.46f * r, 190, 250, 8, Fade(WHITE, 0.55f));
}

void draw_ingredient(Ingredient kind, Vector2 center, float radius) {
    switch (kind) {
        case ING_MILK:    draw_milk(center, radius); break;
        case ING_TOMATO:  draw_tomato(center, radius); break;
        case ING_CHEESE:  draw_cheese(center, radius); break;
        case ING_EGG:     draw_egg(center, radius); break;
        case ING_SALAD:   draw_salad(center, radius); break;
        case ING_FISH:    draw_fish(center, radius); break;
        case ING_CARROT:  draw_carrot(center, radius); break;
        case ING_CHICKEN: draw_chicken(center, radius); break;
        default: break;
    }
}

/* Six coiffures pour distinguer les clients sans couleur. */
static void draw_hair(int style, Vector2 c, float r, Color ink) {
    Vector2 head = at(c, r, 0, -0.08f);
    switch (style) {
        case 0:   /* courte */
            DrawCircleSector(head, 0.6f * r, 180, 360, 20, ink);
            break;
        case 1:   /* raie sur le côté */
            DrawCircleSector(head, 0.6f * r, 180, 360, 20, ink);
            DrawCircleSector(at(c, r, -0.3f, -0.12f), 0.34f * r, 90, 200, 12, ink);
            break;
        case 2:   /* chignon */
            DrawCircleSector(head, 0.6f * r, 180, 360, 20, ink);
            DrawCircleV(at(c, r, 0.0f, -0.78f), 0.22f * r, ink);
            break;
        case 3:   /* longs */
            DrawCircleSector(head, 0.62f * r, 180, 360, 20, ink);
            DrawRectangleRec(box(c, r, -0.62f, -0.1f, 0.18f, 0.62f), ink);
            DrawRectangleRec(box(c, r, 0.44f, -0.1f, 0.18f, 0.62f), ink);
            break;
        case 4:   /* casquette */
            DrawCircleSector(head, 0.6f * r, 180, 360, 20, ink);
            DrawRectangleRec(box(c, r, -0.62f, -0.14f, 0.98f, 0.1f), ink);
            break;
        default:  /* crâne rasé : juste un trait */
            DrawRing(head, 0.52f * r, 0.6f * r, 200, 340, 16, ink);
            break;
    }
}

void draw_avatar(int avatar, Vector2 c, float r, float mood, Color ink, Color paper) {
    int style = ((avatar % 6) + 6) % 6;
    Vector2 head = at(c, r, 0, -0.08f);

    DrawCircleSector(at(c, r, 0, 1.02f), 0.78f * r, 180, 360, 24, ink);
    DrawCircleV(head, 0.6f * r, paper);
    DrawRing(head, 0.54f * r, 0.62f * r, 0, 360, 32, ink);
    draw_hair(style, c, r, ink);

    DrawCircleV(at(c, r, -0.2f, 0.0f), 0.07f * r, ink);
    DrawCircleV(at(c, r, 0.2f, 0.0f), 0.07f * r, ink);
    if (mood > 0.5f) {
        DrawRing(at(c, r, 0, 0.12f), 0.16f * r, 0.22f * r, 20, 160, 12, ink);
    } else if (mood > 0.25f) {
        DrawLineEx(at(c, r, -0.14f, 0.3f), at(c, r, 0.14f, 0.3f), 0.06f * r, ink);
    } else {
        DrawRing(at(c, r, 0, 0.44f), 0.14f * r, 0.2f * r, 200, 340, 12, ink);
        DrawLineEx(at(c, r, -0.32f, -0.16f), at(c, r, -0.1f, -0.1f), 0.07f * r, ink);
        DrawLineEx(at(c, r, 0.32f, -0.16f), at(c, r, 0.1f, -0.1f), 0.07f * r, ink);
    }
}

void draw_fridge_logo(Vector2 c, float s, Color ink, Color paper) {
    Rectangle body = { c.x - s * 0.34f, c.y - s * 0.5f, s * 0.68f, s };
    DrawRectangleRec(body, ink);
    DrawRectangleRec((Rectangle){ body.x, c.y - s * 0.12f, body.width, s * 0.06f }, paper);
    DrawRectangleRec((Rectangle){ c.x + s * 0.16f, c.y - s * 0.4f, s * 0.07f, s * 0.2f }, paper);
    DrawRectangleRec((Rectangle){ c.x + s * 0.16f, c.y + s * 0.02f, s * 0.07f, s * 0.26f }, paper);
}
