#include "core/ring_queue.h"

#include <stdlib.h>
#include <string.h>

static unsigned char *slot_ptr(const RingQueue *q, int slot) {
    return q->data + (size_t)slot * q->elem_size;
}

bool rq_init(RingQueue *q, int capacity, size_t elem_size) {
    memset(q, 0, sizeof(*q));
    if (capacity <= 0 || elem_size == 0) {
        return false;
    }
    q->data = calloc((size_t)capacity, elem_size);
    if (q->data == NULL) {
        return false;
    }
    q->elem_size = elem_size;
    q->capacity = capacity;
    return true;
}

void rq_free(RingQueue *q) {
    free(q->data);
    memset(q, 0, sizeof(*q));
}

void rq_clear(RingQueue *q) {
    q->head = 0;
    q->tail = 0;
    q->count = 0;
}

bool rq_is_empty(const RingQueue *q) { return q->count == 0; }
bool rq_is_full(const RingQueue *q)  { return q->count >= q->capacity; }
int  rq_count(const RingQueue *q)    { return q->count; }

bool rq_push(RingQueue *q, const void *elem) {
    if (q->data == NULL || rq_is_full(q)) {
        return false;
    }
    memcpy(slot_ptr(q, q->tail), elem, q->elem_size);
    q->tail = (q->tail + 1) % q->capacity;
    q->count++;
    return true;
}

bool rq_pop(RingQueue *q, void *out) {
    if (rq_is_empty(q)) {
        return false;
    }
    if (out != NULL) {
        memcpy(out, slot_ptr(q, q->head), q->elem_size);
    }
    q->head = (q->head + 1) % q->capacity;
    q->count--;
    return true;
}

void *rq_peek(const RingQueue *q) {
    return rq_at(q, 0);
}

int rq_slot_of(const RingQueue *q, int i) {
    if (i < 0 || i >= q->count) {
        return -1;
    }
    return (q->head + i) % q->capacity;
}

void *rq_at(const RingQueue *q, int i) {
    int slot = rq_slot_of(q, i);
    return slot < 0 ? NULL : slot_ptr(q, slot);
}

bool rq_grow(RingQueue *q, int new_capacity) {
    unsigned char *grown;
    int i;

    if (q->data == NULL || new_capacity <= q->capacity) {
        return false;
    }
    grown = malloc((size_t)new_capacity * q->elem_size);
    if (grown == NULL) {
        return false;
    }
    /* La file peut être "enroulée" : on la recopie dans l'ordre, depuis la case 0. */
    for (i = 0; i < q->count; i++) {
        memcpy(grown + (size_t)i * q->elem_size, rq_at(q, i), q->elem_size);
    }
    free(q->data);
    q->data = grown;
    q->capacity = new_capacity;
    q->head = 0;
    q->tail = q->count % new_capacity;
    return true;
}
