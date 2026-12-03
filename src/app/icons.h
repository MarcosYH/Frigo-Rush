#ifndef FR_ICONS_H
#define FR_ICONS_H

/* Pictogrammes vectoriels dessinés à la volée. Les aliments ont leurs propres
 * couleurs ; avatars et logo sont en deux tons (`ink` / `paper`). */

#include "raylib.h"

#include "game/food.h"

void draw_ingredient(Ingredient kind, Vector2 center, float radius);
/* mood : 1 = content, 0 = furieux */
void draw_avatar(int avatar, Vector2 center, float radius, float mood, Color ink, Color paper);
void draw_fridge_logo(Vector2 center, float size, Color ink, Color paper);

#endif
