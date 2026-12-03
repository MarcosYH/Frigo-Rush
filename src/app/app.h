#ifndef FR_APP_H
#define FR_APP_H

/* État de l'application (écrans, animations) autour de la logique du jeu. */

#include <stdbool.h>

#include "raylib.h"

#include "game/game.h"

typedef enum {
    SCREEN_MENU,
    SCREEN_HELP,
    SCREEN_PLAY,
    SCREEN_PAUSE,
    SCREEN_OVER,
    SCREEN_SETTINGS
} Screen;

typedef enum {
    ACTION_NONE,
    ACTION_PLAY,
    ACTION_HELP,
    ACTION_BACK,
    ACTION_RESUME,
    ACTION_MENU,
    ACTION_SETTINGS,
    ACTION_TOGGLE_SOUND
} UiAction;

typedef struct {
    Screen screen;
    Screen help_return;      /* écran auquel revenir en quittant l'aide */
    Screen settings_return;  /* idem pour les paramètres */
    bool settings_dirty;     /* paramètres modifiés, à sauvegarder */
    int tut_step;            /* étape du tutoriel en cours, 0 = aucun */
    bool tut_done;           /* tutoriel déjà vu (sauvegardé) */
    Game game;
    bool has_game;
    bool xray;               /* mode "sous le capot" */

    float clock;             /* temps réel pour les animations */
    Vector2 mouse;           /* souris dans l'espace virtuel 1280x720 */
    int hover_slot;          /* case du frigo survolée, ou -1 */
    int hover_node;          /* noeud du tas survolé (mode sous le capot), ou -1 */

    float slot_flash[FRIDGE_SLOTS];
    float slot_shake[FRIDGE_SLOTS];
    float counter_bump;
    float level_banner;
    int banner_level;
    float display_score;     /* score affiché, qui rattrape le vrai score */

    int best_score;
    bool new_best;
} App;

/* Écran de jeu (play.c) */
void    play_draw(App *app);
int     play_slot_at(Vector2 p);
bool    play_belt_hit(Vector2 p);
Vector2 play_slot_center(int slot);
Vector2 play_counter_center(void);
Vector2 play_belt_center(void);
Vector2 play_fridge_header(void);

/* Autres écrans (screens.c) : dessinent et retournent l'action cliquée. */
void     draw_background(const App *app);
UiAction screen_menu(App *app);
UiAction screen_help(App *app);
UiAction screen_pause(App *app);
UiAction screen_over(App *app);
UiAction screen_settings(App *app);

#endif
