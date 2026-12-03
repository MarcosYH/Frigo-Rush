#include <stdlib.h>

#include "core/priority_heap.h"
#include "core/rng.h"
#include "test.h"

static int int_ascending(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static void test_init_and_empty(void) {
    PriorityHeap h;
    CHECK(!ph_init(&h, 0, sizeof(int), int_ascending));
    CHECK(!ph_init(&h, 4, sizeof(int), NULL));
    CHECK(ph_init(&h, 4, sizeof(int), int_ascending));
    CHECK(ph_is_empty(&h) && ph_peek(&h) == NULL);
    CHECK(!ph_pop(&h, NULL));
    ph_free(&h);
}

static void test_index_helpers(void) {
    CHECK(ph_parent(0) == -1);
    CHECK(ph_parent(1) == 0 && ph_parent(2) == 0);
    CHECK(ph_parent(9) == 4 && ph_parent(10) == 4);
    CHECK(ph_left(3) == 7 && ph_right(3) == 8);
}

static void test_pop_returns_sorted_order(void) {
    PriorityHeap h;
    Rng rng;
    int i, v, prev = -1;
    rng_seed(&rng, 42);
    CHECK(ph_init(&h, 200, sizeof(int), int_ascending));
    for (i = 0; i < 200; i++) {
        v = rng_range(&rng, 0, 999);
        CHECK(ph_push(&h, &v));
        if (!ph_is_valid(&h)) { CHECK(ph_is_valid(&h)); break; }
    }
    CHECK(ph_is_full(&h));
    CHECK(!ph_push(&h, &v));
    for (i = 0; i < 200; i++) {
        CHECK(ph_pop(&h, &v));
        CHECK(v >= prev);
        prev = v;
    }
    CHECK(ph_is_empty(&h));
    ph_free(&h);
}

static void test_root_is_most_prioritary(void) {
    PriorityHeap h;
    int values[] = { 28, 2, 3, 5, 6, 7, 8 }, i;
    CHECK(ph_init(&h, 8, sizeof(int), int_ascending));
    for (i = 0; i < 7; i++) ph_push(&h, &values[i]);
    CHECK(*(const int *)ph_peek(&h) == 2);
    ph_free(&h);
}

static void test_remove_at_keeps_invariant(void) {
    PriorityHeap h;
    Rng rng;
    int round, i, v;
    rng_seed(&rng, 7);
    for (round = 0; round < 300; round++) {
        int n = rng_range(&rng, 1, 31);
        int target, removed, before;
        CHECK(ph_init(&h, 32, sizeof(int), int_ascending));
        for (i = 0; i < n; i++) {
            v = rng_range(&rng, 0, 50);
            ph_push(&h, &v);
        }
        target = rng_range(&rng, 0, n - 1);
        before = *(const int *)ph_at(&h, target);
        CHECK(ph_remove_at(&h, target, &removed));
        CHECK(removed == before);
        CHECK(ph_count(&h) == n - 1);
        CHECK(ph_is_valid(&h));
        ph_free(&h);
    }
}

static void test_remove_at_rejects_bad_index(void) {
    PriorityHeap h;
    int v = 1;
    CHECK(ph_init(&h, 4, sizeof(int), int_ascending));
    ph_push(&h, &v);
    CHECK(!ph_remove_at(&h, 1, NULL));
    CHECK(!ph_remove_at(&h, -1, NULL));
    CHECK(ph_at(&h, 1) == NULL);
    ph_free(&h);
}

static void test_equal_keys_are_not_swapped(void) {
    typedef struct { int key; char tag; } Tagged;
    PriorityHeap h;
    Tagged a = { 5, 'R' }, b = { 5, 'G' }, c = { 9, 'D' };
    CHECK(ph_init(&h, 4, sizeof(Tagged), int_ascending));
    ph_push(&h, &a);
    ph_push(&h, &b);
    ph_push(&h, &c);
    CHECK(((const Tagged *)ph_at(&h, 0))->tag == 'R');
    CHECK(((const Tagged *)ph_at(&h, 1))->tag == 'G');
    ph_free(&h);
}

int main(void) {
    printf("PriorityHeap\n");
    RUN(test_init_and_empty);
    RUN(test_index_helpers);
    RUN(test_pop_returns_sorted_order);
    RUN(test_root_is_most_prioritary);
    RUN(test_remove_at_keeps_invariant);
    RUN(test_remove_at_rejects_bad_index);
    RUN(test_equal_keys_are_not_swapped);
    return TEST_SUMMARY("PriorityHeap");
}
