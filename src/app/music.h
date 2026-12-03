#ifndef FR_MUSIC_H
#define FR_MUSIC_H

/* Musique de fond générée par le code : chaque morceau est une boucle composée
 * à partir d'une grille d'accords et de motifs rythmiques, synthétisée une fois
 * puis diffusée en continu. Aucun fichier audio. */

#include <stdbool.h>

#define MUSIC_NONE (-1)

void music_init(void);
void music_close(void);
void music_update(void);            /* à appeler à chaque image */

int         music_track_count(void);
const char *music_track_name(int track);
const char *music_track_info(int track);

void  music_set_track(int track);   /* MUSIC_NONE pour couper */
int   music_track(void);
void  music_set_volume(float volume);
float music_volume(void);

#endif
