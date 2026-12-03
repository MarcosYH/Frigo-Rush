#include <string.h>

#include "game/game.h"
#include "test.h"

/* Partie "calme" : aucune livraison ni client automatique, on contrôle tout. */
static void quiet_game(Game *g) {
    CHECK(game_init(g, 1234));
    g->next_delivery = 1e9f;
    g->next_customer = 1e9f;
}

static void put_crate(Game *g, Ingredient kind, float shelf_life) {
    Product p;
    memset(&p, 0, sizeof(p));
    p.id = g->next_id++;
    p.kind = kind;
    p.shelf_life = shelf_life;
    p.slot = -1;
    CHECK(rq_push(&g->belt, &p));
}

static void put_customer(Game *g, int recipe_index, float patience) {
    Customer c;
    memset(&c, 0, sizeof(c));
    c.id = g->next_id++;
    c.recipe = recipe_index;
    c.patience = c.patience_max = patience;
    CHECK(rq_push(&g->line, &c));
}

static int find_recipe(const char *name) {
    int i;
    for (i = 0; i < recipe_count(); i++) {
        if (strcmp(recipe_get(i)->name, name) == 0) return i;
    }
    return -1;
}

static int count_events(Game *g, GameEventType type) {
    GameEvent ev;
    int n = 0;
    while (game_poll_event(g, &ev)) {
        if (ev.type == type) n++;
    }
    return n;
}

static void test_initial_state(void) {
    Game g;
    CHECK(game_init(&g, 1));
    CHECK(g.level == 1 && g.score == 0 && !g.over);
    CHECK(g.reputation == REPUTATION_MAX);
    CHECK(ph_is_empty(&g.fridge) && rq_is_empty(&g.belt) && rq_is_empty(&g.line));
    game_free(&g);
}

static void test_deliveries_and_customers_arrive(void) {
    Game g;
    int i;
    CHECK(game_init(&g, 99));
    for (i = 0; i < 60; i++) game_update(&g, 0.1f);   /* 6 secondes */
    CHECK(rq_count(&g.belt) > 0);
    CHECK(rq_count(&g.line) > 0);
    game_free(&g);
}

static void test_stock_moves_crate_into_fridge(void) {
    Game g;
    const Product *p;
    quiet_game(&g);
    CHECK(!game_stock_next(&g));                        /* tapis vide */
    put_crate(&g, ING_MILK, 30.0f);
    CHECK(game_stock_next(&g));
    CHECK(rq_is_empty(&g.belt) && ph_count(&g.fridge) == 1);
    p = game_product_in_slot(&g, 0);
    CHECK(p != NULL && p->kind == ING_MILK && p->expires_at == 30.0f);
    CHECK(count_events(&g, EV_STOCKED) == 1);
    game_free(&g);
}

static void test_fridge_full(void) {
    Game g;
    int i;
    quiet_game(&g);
    for (i = 0; i < FRIDGE_SLOTS; i++) {
        put_crate(&g, ING_CARROT, 50.0f);
        CHECK(game_stock_next(&g));
    }
    put_crate(&g, ING_CARROT, 50.0f);
    CHECK(!game_stock_next(&g));
    CHECK(rq_count(&g.belt) == 1);
    game_free(&g);
}

static void test_heap_root_expires_first(void) {
    Game g;
    quiet_game(&g);
    put_crate(&g, ING_CHEESE, 40.0f);
    put_crate(&g, ING_FISH, 5.0f);
    put_crate(&g, ING_EGG, 20.0f);
    game_stock_next(&g); game_stock_next(&g); game_stock_next(&g);
    CHECK(((const Product *)ph_peek(&g.fridge))->kind == ING_FISH);
    game_update(&g, 6.0f);
    CHECK(ph_count(&g.fridge) == 2);
    CHECK(g.wasted == 1);
    CHECK(g.reputation == REPUTATION_MAX - REP_EXPIRED);
    CHECK(((const Product *)ph_peek(&g.fridge))->kind == ING_EGG);
    CHECK(!g.slot_used[1]);                             /* la case du poisson est libérée */
    game_free(&g);
}

static void test_wrong_item_is_refused(void) {
    Game g;
    quiet_game(&g);
    put_customer(&g, find_recipe("Verre de lait"), 30.0f);
    put_crate(&g, ING_FISH, 30.0f);
    game_stock_next(&g);
    CHECK(!game_use_slot(&g, 0));
    CHECK(ph_count(&g.fridge) == 1);
    CHECK(!game_use_slot(&g, 5));                       /* case vide */
    game_free(&g);
}

static void test_serving_a_full_dish(void) {
    Game g;
    int omelette = find_recipe("Omelette");
    CHECK(omelette >= 0);
    quiet_game(&g);
    put_customer(&g, omelette, 30.0f);
    put_crate(&g, ING_EGG, 30.0f);
    put_crate(&g, ING_CHEESE, 30.0f);
    game_stock_next(&g);
    game_stock_next(&g);
    CHECK(game_use_slot(&g, 0));
    CHECK(g.served == 0 && rq_count(&g.line) == 1);
    CHECK(game_use_slot(&g, 1));
    CHECK(g.served == 1 && rq_is_empty(&g.line));
    CHECK(g.score > 0 && g.combo == 1);
    CHECK(ph_is_empty(&g.fridge));
    CHECK(count_events(&g, EV_DISH_SERVED) == 1);
    game_free(&g);
}

static void test_anti_gaspi_bonus(void) {
    Game g;
    int lait = find_recipe("Verre de lait");
    quiet_game(&g);
    put_customer(&g, lait, 30.0f);
    put_customer(&g, lait, 30.0f);
    put_crate(&g, ING_MILK, 30.0f);   /* case 0, périme à 30 */
    put_crate(&g, ING_MILK, 10.0f);   /* case 1, périme à 10 : la plus urgente */
    game_stock_next(&g);
    game_stock_next(&g);
    CHECK(game_is_most_urgent_of_kind(&g, game_product_in_slot(&g, 1)));
    CHECK(!game_is_most_urgent_of_kind(&g, game_product_in_slot(&g, 0)));
    CHECK(game_use_slot(&g, 0));                        /* mauvais choix : pas de bonus */
    CHECK(g.anti_gaspi == 0);
    put_crate(&g, ING_MILK, 40.0f);
    game_stock_next(&g);
    CHECK(game_use_slot(&g, 1));                        /* le plus urgent : bonus */
    CHECK(g.anti_gaspi == 1);
    game_free(&g);
}

static void test_counter_customer_leaves(void) {
    Game g;
    quiet_game(&g);
    put_customer(&g, 0, 2.0f);
    put_customer(&g, 0, 2.0f);
    game_update(&g, 2.5f);
    CHECK(rq_count(&g.line) == 1);                      /* seul le client du comptoir part */
    CHECK(g.lost_customers == 1);
    CHECK(g.reputation == REPUTATION_MAX - REP_CUSTOMER_LOST);
    CHECK(((const Customer *)rq_peek(&g.line))->patience > 0.0f);
    game_free(&g);
}

static void test_game_over(void) {
    Game g;
    int i;
    quiet_game(&g);
    for (i = 0; i < 6; i++) {
        put_customer(&g, 0, 1.0f);
        game_update(&g, 1.5f);
    }
    CHECK(g.over);
    CHECK(g.reputation == 0.0f);
    CHECK(count_events(&g, EV_GAME_OVER) == 1);
    CHECK(!game_stock_next(&g));
    game_free(&g);
}

static void test_level_up(void) {
    Game g;
    quiet_game(&g);
    game_update(&g, LEVEL_DURATION + 0.1f);
    CHECK(g.level == 2);
    CHECK(count_events(&g, EV_LEVEL_UP) == 1);
    game_free(&g);
}

static void test_same_seed_same_game(void) {
    Game a, b;
    int i;
    CHECK(game_init(&a, 2024));
    CHECK(game_init(&b, 2024));
    for (i = 0; i < 300; i++) {
        game_update(&a, 1.0f / 30.0f);
        game_update(&b, 1.0f / 30.0f);
        if (i % 20 == 0) { game_stock_next(&a); game_stock_next(&b); }
    }
    CHECK(ph_count(&a.fridge) == ph_count(&b.fridge));
    CHECK(rq_count(&a.line) == rq_count(&b.line));
    CHECK(a.next_id == b.next_id);
    game_free(&a);
    game_free(&b);
}

int main(void) {
    printf("Game\n");
    RUN(test_initial_state);
    RUN(test_deliveries_and_customers_arrive);
    RUN(test_stock_moves_crate_into_fridge);
    RUN(test_fridge_full);
    RUN(test_heap_root_expires_first);
    RUN(test_wrong_item_is_refused);
    RUN(test_serving_a_full_dish);
    RUN(test_anti_gaspi_bonus);
    RUN(test_counter_customer_leaves);
    RUN(test_game_over);
    RUN(test_level_up);
    RUN(test_same_seed_same_game);
    return TEST_SUMMARY("Game");
}
