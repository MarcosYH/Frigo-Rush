#ifndef FR_AUDIO_H
#define FR_AUDIO_H

/* Effets sonores synthétisés au démarrage (aucun fichier audio). */

#include <stdbool.h>

typedef enum {
    SFX_CLICK,
    SFX_STOCK,
    SFX_OK,
    SFX_SERVED,
    SFX_WRONG,
    SFX_EXPIRED,
    SFX_LEVEL_UP,
    SFX_GAME_OVER,
    SFX_COUNT
} Sfx;

void audio_init(void);
void audio_close(void);
void audio_play(Sfx sfx);
void audio_set_muted(bool muted);
bool audio_is_muted(void);
void  audio_set_sfx_volume(float volume);
float audio_sfx_volume(void);

#endif
