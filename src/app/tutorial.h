#ifndef FR_TUTORIAL_H
#define FR_TUTORIAL_H

/* Tutoriel de la première partie : quelques bulles qui montrent quoi faire,
 * pendant que le jeu tourne au ralenti. Il avance tout seul quand le joueur
 * fait l'action demandée. */

#include <stdbool.h>

#include "app/app.h"

void  tutorial_begin(App *app);
bool  tutorial_active(const App *app);
float tutorial_time_scale(const App *app);
void  tutorial_on_event(App *app, GameEventType type);
void  tutorial_on_xray(App *app);
void  tutorial_next(App *app);                  /* touche Entrée */
bool  tutorial_hit(const App *app, Vector2 p);  /* le clic tombe sur la bulle ? */
void  tutorial_draw(App *app);

#endif
