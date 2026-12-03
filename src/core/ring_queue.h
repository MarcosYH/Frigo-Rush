#ifndef FR_RING_QUEUE_H
#define FR_RING_QUEUE_H

#include <stdbool.h>
#include <stddef.h>

/*
 * File FIFO circulaire générique (tampon circulaire).
 *
 * Le tableau est vu comme un anneau : `head` (lecture) et `tail` (écriture)
 * avancent avec (index + 1) % capacity. Comme head == tail aussi bien quand
 * la file est vide que pleine, c'est `count` qui distingue les deux cas.
 *
 * Les éléments sont copiés par valeur (elem_size octets) : la file possède
 * ses données. Enfiler et défiler sont en O(1).
 */
typedef struct {
    unsigned char *data;
    size_t elem_size;
    int capacity;
    int head;   /* case du prochain élément à défiler */
    int tail;   /* case où sera écrit le prochain élément */
    int count;
} RingQueue;

bool  rq_init(RingQueue *q, int capacity, size_t elem_size);
void  rq_free(RingQueue *q);
void  rq_clear(RingQueue *q);

bool  rq_is_empty(const RingQueue *q);
bool  rq_is_full(const RingQueue *q);
int   rq_count(const RingQueue *q);

/* Enfile une copie de *elem. Retourne false si la file est pleine. */
bool  rq_push(RingQueue *q, const void *elem);
/* Défile l'élément de tête (copié dans *out si out != NULL). */
bool  rq_pop(RingQueue *q, void *out);

/* Pointeur sur l'élément de tête, ou NULL si la file est vide. */
void *rq_peek(const RingQueue *q);
/* Pointeur sur le i-ème élément depuis la tête (0 = tête), ou NULL. */
void *rq_at(const RingQueue *q, int i);
/* Case physique du tableau occupée par le i-ème élément (pour la visualisation). */
int   rq_slot_of(const RingQueue *q, int i);

/* Agrandit la file : les éléments sont remis dans l'ordre à partir de la case 0. */
bool  rq_grow(RingQueue *q, int new_capacity);

#endif
