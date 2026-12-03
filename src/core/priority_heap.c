#include "core/priority_heap.h"

#include <stdlib.h>
#include <string.h>

static unsigned char *elem_ptr(const PriorityHeap *h, int i) {
    return h->data + (size_t)i * h->elem_size;
}

/* a est strictement plus prioritaire que b */
static bool has_priority(const PriorityHeap *h, int a, int b) {
    return h->cmp(elem_ptr(h, a), elem_ptr(h, b)) < 0;
}

static void swap_elems(PriorityHeap *h, int a, int b) {
    unsigned char *pa = elem_ptr(h, a);
    unsigned char *pb = elem_ptr(h, b);
    size_t k;
    for (k = 0; k < h->elem_size; k++) {
        unsigned char tmp = pa[k];
        pa[k] = pb[k];
        pb[k] = tmp;
    }
}

/* Remonte l'élément i tant qu'il est plus prioritaire que son parent. */
static int sift_up(PriorityHeap *h, int i) {
    while (i > 0 && has_priority(h, i, ph_parent(i))) {
        swap_elems(h, i, ph_parent(i));
        i = ph_parent(i);
    }
    return i;
}

/* Fait descendre l'élément i tant qu'un de ses enfants est plus prioritaire
 * (c'est le "maxHeapify" classique, appliqué à n'importe quel noeud). */
static void sift_down(PriorityHeap *h, int i) {
    for (;;) {
        int left = ph_left(i);
        int right = ph_right(i);
        int best = i;
        if (left < h->count && has_priority(h, left, best)) {
            best = left;
        }
        if (right < h->count && has_priority(h, right, best)) {
            best = right;
        }
        if (best == i) {
            return;
        }
        swap_elems(h, i, best);
        i = best;
    }
}

bool ph_init(PriorityHeap *h, int capacity, size_t elem_size, HeapCompare cmp) {
    memset(h, 0, sizeof(*h));
    if (capacity <= 0 || elem_size == 0 || cmp == NULL) {
        return false;
    }
    h->data = calloc((size_t)capacity, elem_size);
    if (h->data == NULL) {
        return false;
    }
    h->elem_size = elem_size;
    h->capacity = capacity;
    h->cmp = cmp;
    return true;
}

void ph_free(PriorityHeap *h) {
    free(h->data);
    memset(h, 0, sizeof(*h));
}

void ph_clear(PriorityHeap *h) { h->count = 0; }

bool ph_is_empty(const PriorityHeap *h) { return h->count == 0; }
bool ph_is_full(const PriorityHeap *h)  { return h->count >= h->capacity; }
int  ph_count(const PriorityHeap *h)    { return h->count; }

bool ph_push(PriorityHeap *h, const void *elem) {
    if (h->data == NULL || ph_is_full(h)) {
        return false;
    }
    memcpy(elem_ptr(h, h->count), elem, h->elem_size);
    h->count++;
    sift_up(h, h->count - 1);
    return true;
}

bool ph_remove_at(PriorityHeap *h, int i, void *out) {
    int last;

    if (i < 0 || i >= h->count) {
        return false;
    }
    if (out != NULL) {
        memcpy(out, elem_ptr(h, i), h->elem_size);
    }
    last = h->count - 1;
    if (i != last) {
        /* On bouche le trou avec le dernier élément, puis on le replace :
         * il peut devoir remonter ou descendre selon sa priorité. */
        memcpy(elem_ptr(h, i), elem_ptr(h, last), h->elem_size);
        h->count--;
        if (sift_up(h, i) == i) {
            sift_down(h, i);
        }
    } else {
        h->count--;
    }
    return true;
}

bool ph_pop(PriorityHeap *h, void *out) {
    return ph_remove_at(h, 0, out);
}

const void *ph_peek(const PriorityHeap *h) {
    return ph_at(h, 0);
}

const void *ph_at(const PriorityHeap *h, int i) {
    if (h->data == NULL || i < 0 || i >= h->count) {
        return NULL;
    }
    return elem_ptr(h, i);
}

bool ph_is_valid(const PriorityHeap *h) {
    int i;
    for (i = 1; i < h->count; i++) {
        if (has_priority(h, i, ph_parent(i))) {
            return false;
        }
    }
    return true;
}
