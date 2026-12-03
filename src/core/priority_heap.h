#ifndef FR_PRIORITY_HEAP_H
#define FR_PRIORITY_HEAP_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Tas binaire générique (file de priorité) rangé dans un tableau.
 *
 * Invariant : chaque parent est au moins aussi prioritaire que ses enfants,
 * donc la racine (indice 0) est toujours l'élément le plus prioritaire.
 * Le parent de i est (i - 1) / 2, ses enfants 2i + 1 et 2i + 2.
 *
 * Coûts : peek O(1) ; push, pop et remove_at O(log n).
 */

/* Retourne < 0 si a doit être plus près de la racine que b, 0 si égalité, > 0 sinon. */
typedef int (*HeapCompare)(const void *a, const void *b);

typedef struct {
    unsigned char *data;
    size_t elem_size;
    int capacity;
    int count;
    HeapCompare cmp;
} PriorityHeap;

bool ph_init(PriorityHeap *h, int capacity, size_t elem_size, HeapCompare cmp);
void ph_free(PriorityHeap *h);
void ph_clear(PriorityHeap *h);

bool ph_is_empty(const PriorityHeap *h);
bool ph_is_full(const PriorityHeap *h);
int  ph_count(const PriorityHeap *h);

/* Insère une copie de *elem (remontée vers la racine). false si le tas est plein. */
bool ph_push(PriorityHeap *h, const void *elem);
/* Retire la racine (copiée dans *out si out != NULL). */
bool ph_pop(PriorityHeap *h, void *out);
/* Retire l'élément d'indice i en conservant l'invariant. */
bool ph_remove_at(PriorityHeap *h, int i, void *out);

/* Élément le plus prioritaire, ou NULL. Ne pas modifier sa clé de priorité. */
const void *ph_peek(const PriorityHeap *h);
/* Élément d'indice i dans le tableau du tas, ou NULL. */
const void *ph_at(const PriorityHeap *h, int i);

/* Vérifie l'invariant de tas (utile pour les tests et le debug). */
bool ph_is_valid(const PriorityHeap *h);

static inline int ph_parent(int i) { return i > 0 ? (i - 1) / 2 : -1; }
static inline int ph_left(int i)   { return 2 * i + 1; }
static inline int ph_right(int i)  { return 2 * i + 2; }

#endif
