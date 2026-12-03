#ifndef FR_UI_H
#define FR_UI_H

/* Petits outils d'interface : polices, textes, cadres, boutons, jauges. */

#include <stdbool.h>

#include "raylib.h"

typedef enum {
    TXT_SANS,       /* IBM Plex Sans Medium : textes courants */
    TXT_BOLD,       /* IBM Plex Sans Bold : titres */
    TXT_MONO,       /* IBM Plex Mono Medium : étiquettes */
    TXT_MONO_BOLD   /* IBM Plex Mono SemiBold : chiffres */
} TextStyle;

bool    ui_load_fonts(const char *assets_dir);
void    ui_unload_fonts(void);
/* Pixels réels par unité virtuelle (zoom de la caméra) : sert à choisir la
 * police générée à la bonne taille pour que le texte reste net. */
void    ui_set_pixel_scale(float scale);

void    ui_text(const char *text, float x, float y, float size, Color color, TextStyle style);
void    ui_text_centered(const char *text, float cx, float y, float size, Color color, TextStyle style);
void    ui_text_right(const char *text, float right, float y, float size, Color color, TextStyle style);
Vector2 ui_measure(const char *text, float size, TextStyle style);
/* Texte avec retour à la ligne automatique ; retourne la hauteur occupée. */
float   ui_text_wrapped(const char *text, float x, float y, float width, float size, Color color);
float   ui_wrapped_height(const char *text, float width, float size);

/* En-tête de section façon "01  CLIENTS" */
void    ui_section(const char *number, const char *title, float x, float y);
/* Panneau blanc cerné d'un filet noir */
void    ui_panel(Rectangle r);
void    ui_box(Rectangle r, float radius, Color fill, Color line, float thickness);
void    ui_bar(Rectangle r, float value, Color fill, Color track);
void    ui_check(Vector2 center, float size, Color color);
/* Touche de clavier dessinée ; retourne sa largeur */
float   ui_key(const char *label, float x, float y);
/* Bouton : dessiné et testé au clic dans la même fonction (UI immédiate). */
bool    ui_button(Rectangle r, const char *label, const char *key_hint, Vector2 mouse, bool primary);

#endif
