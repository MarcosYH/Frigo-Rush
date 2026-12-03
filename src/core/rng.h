#ifndef FR_RNG_H
#define FR_RNG_H

#include <stdint.h>

/* Petit générateur pseudo-aléatoire (xorshift32) : rapide, et surtout
 * déterministe à graine égale, ce qui rend la logique du jeu testable. */
typedef struct {
    uint32_t state;
} Rng;

static inline void rng_seed(Rng *r, uint32_t seed) {
    r->state = seed != 0 ? seed : 0x9E3779B9u;
}

static inline uint32_t rng_next(Rng *r) {
    uint32_t x = r->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    r->state = x;
    return x;
}

/* Flottant dans [0, 1) */
static inline float rng_float(Rng *r) {
    return (float)(rng_next(r) >> 8) / 16777216.0f;
}

/* Entier dans [min, max] (bornes incluses) */
static inline int rng_range(Rng *r, int min, int max) {
    if (max <= min) {
        return min;
    }
    return min + (int)(rng_next(r) % (uint32_t)(max - min + 1));
}

#endif
