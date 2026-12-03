#include "core/ring_queue.h"
#include "test.h"

static void test_init_rejects_invalid_sizes(void) {
    RingQueue q;
    CHECK(!rq_init(&q, 0, sizeof(int)));
    CHECK(q.data == NULL && q.capacity == 0);
    CHECK(!rq_init(&q, -3, sizeof(int)));
    CHECK(!rq_init(&q, 4, 0));
}

static void test_fifo_order(void) {
    RingQueue q;
    int v, i;
    CHECK(rq_init(&q, 4, sizeof(int)));
    CHECK(rq_is_empty(&q));
    for (i = 1; i <= 3; i++) {
        CHECK(rq_push(&q, &i));
    }
    CHECK(rq_count(&q) == 3);
    CHECK(*(int *)rq_peek(&q) == 1);
    for (i = 1; i <= 3; i++) {
        CHECK(rq_pop(&q, &v) && v == i);
    }
    CHECK(rq_is_empty(&q));
    CHECK(!rq_pop(&q, &v));
    CHECK(rq_peek(&q) == NULL);
    rq_free(&q);
}

static void test_full_queue_refuses_and_keeps_content(void) {
    RingQueue q;
    int i, extra = 99;
    CHECK(rq_init(&q, 3, sizeof(int)));
    for (i = 0; i < 3; i++) {
        CHECK(rq_push(&q, &i));
    }
    CHECK(rq_is_full(&q));
    CHECK(q.head == q.tail);            /* pleine : head == tail, mais count le distingue */
    CHECK(!rq_push(&q, &extra));
    CHECK(rq_count(&q) == 3 && *(int *)rq_peek(&q) == 0);
    rq_free(&q);
}

static void test_indexes_wrap_around(void) {
    RingQueue q;
    int v, i;
    CHECK(rq_init(&q, 3, sizeof(int)));
    for (i = 0; i < 3; i++) rq_push(&q, &i);
    rq_pop(&q, NULL);
    rq_pop(&q, NULL);
    v = 3; CHECK(rq_push(&q, &v));
    v = 4; CHECK(rq_push(&q, &v));
    CHECK(q.tail == 2 && q.head == 2);
    CHECK(rq_slot_of(&q, 0) == 2 && rq_slot_of(&q, 1) == 0 && rq_slot_of(&q, 2) == 1);
    for (i = 2; i <= 4; i++) {
        CHECK(*(int *)rq_at(&q, i - 2) == i);
    }
    CHECK(rq_at(&q, 3) == NULL && rq_at(&q, -1) == NULL);
    rq_free(&q);
}

static void test_grow_unwraps_elements(void) {
    RingQueue q;
    int v, i;
    CHECK(rq_init(&q, 4, sizeof(int)));
    for (i = 0; i < 4; i++) rq_push(&q, &i);
    rq_pop(&q, NULL);
    rq_pop(&q, NULL);
    v = 4; rq_push(&q, &v);              /* file enroulée : 2 3 4 */
    CHECK(rq_grow(&q, 8));
    CHECK(q.capacity == 8 && q.head == 0 && q.tail == 3 && rq_count(&q) == 3);
    for (i = 0; i < 3; i++) {
        CHECK(*(int *)rq_at(&q, i) == i + 2);
    }
    CHECK(!rq_grow(&q, 8));              /* il faut une taille strictement plus grande */
    CHECK(!rq_grow(&q, 2));
    for (v = 5; v < 10; v++) CHECK(rq_push(&q, &v));
    CHECK(rq_is_full(&q));
    rq_free(&q);
}

static void test_stores_structs_by_value(void) {
    typedef struct { char name[8]; double weight; } Item;
    RingQueue q;
    Item a = { "lait", 1.5 }, out;
    CHECK(rq_init(&q, 2, sizeof(Item)));
    rq_push(&q, &a);
    a.weight = 9.0;                      /* la file possède sa propre copie */
    CHECK(rq_pop(&q, &out));
    CHECK(out.weight == 1.5 && out.name[0] == 'l');
    rq_free(&q);
}

int main(void) {
    printf("RingQueue\n");
    RUN(test_init_rejects_invalid_sizes);
    RUN(test_fifo_order);
    RUN(test_full_queue_refuses_and_keeps_content);
    RUN(test_indexes_wrap_around);
    RUN(test_grow_unwraps_elements);
    RUN(test_stores_structs_by_value);
    return TEST_SUMMARY("RingQueue");
}
