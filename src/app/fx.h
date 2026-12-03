#ifndef FR_FX_H
#define FR_FX_H

/* Effets visuels : particules, étiquettes flottantes, tremblement et cadre d'alerte. */

#include <stdbool.h>

#include "raylib.h"

void    fx_reset(void);
void    fx_burst(Vector2 pos, int count, float speed);
void    fx_confetti(Vector2 pos, int count);
/* inverted : étiquette noire à texte blanc (pour les alertes) */
void    fx_text(Vector2 pos, const char *text, float size, bool inverted);
void    fx_shake(float amount);
void    fx_alert(float strength);
void    fx_update(float dt);
void    fx_draw(void);
void    fx_draw_alert(void);
Vector2 fx_shake_offset(void);

#endif
