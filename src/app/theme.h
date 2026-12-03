#ifndef FR_THEME_H
#define FR_THEME_H

/* Charte graphique : noir et blanc, filets fins, typographie IBM Plex.
 * Tout est dessiné dans un espace virtuel de 1280 x 720, mis à l'échelle
 * de la fenêtre par une caméra 2D. */

#include "raylib.h"

#define VIRTUAL_W 1280
#define VIRTUAL_H 720

#define COL_PAPER   CLITERAL(Color){ 242, 241, 236, 255 }   /* fond */
#define COL_WHITE   CLITERAL(Color){ 255, 255, 255, 255 }   /* panneaux */
#define COL_INK     CLITERAL(Color){  17,  17,  17, 255 }   /* encre */
#define COL_INK2    CLITERAL(Color){  64,  64,  60, 255 }   /* texte secondaire */
#define COL_GRAY    CLITERAL(Color){ 128, 127, 120, 255 }   /* légendes */
#define COL_LIGHT   CLITERAL(Color){ 208, 206, 199, 255 }   /* filets, pistes de jauge */
#define COL_FAINT   CLITERAL(Color){ 234, 233, 227, 255 }   /* cases vides */

/* En dessous de ce ratio de fraîcheur, un produit est affiché "en négatif". */
#define CRITICAL_RATIO 0.25f

/* Grandes zones de l'écran de jeu */
#define RECT_TOPBAR   CLITERAL(Rectangle){  24,  16, 1232,  64 }
#define RECT_CLIENTS  CLITERAL(Rectangle){  24,  96,  340, 600 }
#define RECT_FRIDGE   CLITERAL(Rectangle){ 384,  96,  512, 484 }
#define RECT_BELT     CLITERAL(Rectangle){ 384, 596,  512, 100 }
#define RECT_SIDE     CLITERAL(Rectangle){ 916,  96,  340, 600 }

#define FRIDGE_COLS   4
#define CELL_W        112.0f
#define CELL_H        96.0f
#define CELL_GAP      8.0f

static inline Rectangle fridge_cell_rect(int slot) {
    int col = slot % FRIDGE_COLS;
    int row = slot / FRIDGE_COLS;
    return (Rectangle){ 404.0f + (float)col * (CELL_W + CELL_GAP),
                        152.0f + (float)row * (CELL_H + CELL_GAP),
                        CELL_W, CELL_H };
}

static inline Rectangle belt_slot_rect(int i) {
    return (Rectangle){ 404.0f + (float)i * 80.0f, 628.0f, 72.0f, 58.0f };
}

static inline Rectangle counter_card_rect(void) {
    return (Rectangle){ 40, 140, 308, 236 };
}

static inline Rectangle queue_card_rect(int i) {
    return (Rectangle){ 40, 420.0f + (float)i * 68.0f, 308, 60 };
}

static inline Vector2 rect_center(Rectangle r) {
    return (Vector2){ r.x + r.width * 0.5f, r.y + r.height * 0.5f };
}

/* raylib exprime l'arrondi en proportion du plus petit côté :
 * on convertit un rayon en pixels. */
static inline float roundness_px(Rectangle r, float radius) {
    float m = r.width < r.height ? r.width : r.height;
    return m > 0.0f ? (2.0f * radius) / m : 0.0f;
}

#endif
