#include "game/game.h"

#include <math.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * Difficulté : tout s'accélère un peu à chaque niveau, avec des plafonds.
 * ------------------------------------------------------------------------- */

static float delivery_interval(int level) { return fmaxf(1.5f, 3.6f - 0.28f * (float)(level - 1)); }
static float customer_interval(int level) { return fmaxf(3.4f, 8.0f - 0.55f * (float)(level - 1)); }
static float shelf_multiplier(int level)  { return fmaxf(0.55f, 1.0f - 0.05f * (float)(level - 1)); }
static float patience_multiplier(int level) { return fmaxf(0.60f, 1.0f - 0.05f * (float)(level - 1)); }

/* Les clients qui ne sont pas encore au comptoir s'impatientent moins vite
 * et ne partent jamais : seul le client servi en premier peut s'en aller (FIFO). */
#define WAITING_PATIENCE_RATE  0.35f
#define WAITING_PATIENCE_FLOOR 0.30f

int product_compare(const void *a, const void *b) {
    const Product *pa = a;
    const Product *pb = b;
    if (pa->expires_at < pb->expires_at) return -1;
    if (pa->expires_at > pb->expires_at) return 1;
    return (pa->id > pb->id) - (pa->id < pb->id);   /* départage stable */
}

static void emit(Game *g, GameEventType type, int slot, int value, Ingredient kind) {
    GameEvent ev;
    ev.type = type;
    ev.slot = slot;
    ev.value = value;
    ev.kind = kind;
    if (rq_is_full(&g->events)) {
        rq_pop(&g->events, NULL);   /* on garde les événements les plus récents */
    }
    rq_push(&g->events, &ev);
}

static void lose_reputation(Game *g, float amount) {
    g->reputation -= amount;
    if (g->reputation <= 0.0f && !g->over) {
        g->reputation = 0.0f;
        g->over = true;
        emit(g, EV_GAME_OVER, -1, g->score, ING_MILK);
    }
}

static void gain_reputation(Game *g, float amount) {
    g->reputation = fminf(REPUTATION_MAX, g->reputation + amount);
}

/* ---------------------------------------------------------------------------
 * Apparition des livraisons et des clients
 * ------------------------------------------------------------------------- */

/* Choisit l'ingrédient livré : le plus souvent un ingrédient demandé par la
 * file de clients et qui manque en stock, sinon un ingrédient au hasard. */
static Ingredient pick_delivery(Game *g) {
    int needed[ING_COUNT] = { 0 };
    Ingredient missing[ING_COUNT];
    int missing_count = 0;
    int i, j, k;

    for (i = 0; i < rq_count(&g->line); i++) {
        const Customer *c = rq_at(&g->line, i);
        const Recipe *r = recipe_get(c->recipe);
        for (j = 0; j < r->count; j++) {
            if (!c->filled[j]) {
                needed[r->ing[j]]++;
            }
        }
    }
    for (i = 0; i < ph_count(&g->fridge); i++) {
        const Product *p = ph_at(&g->fridge, i);
        needed[p->kind]--;
    }
    for (i = 0; i < rq_count(&g->belt); i++) {
        const Product *p = rq_at(&g->belt, i);
        needed[p->kind]--;
    }
    for (k = 0; k < ING_COUNT; k++) {
        if (needed[k] > 0) {
            missing[missing_count++] = (Ingredient)k;
        }
    }
    if (missing_count > 0 && rng_float(&g->rng) < 0.7f) {
        return missing[rng_range(&g->rng, 0, missing_count - 1)];
    }
    return (Ingredient)rng_range(&g->rng, 0, ING_COUNT - 1);
}

static void spawn_delivery(Game *g) {
    Product crate;
    memset(&crate, 0, sizeof(crate));
    crate.id = g->next_id++;
    crate.kind = pick_delivery(g);
    crate.shelf_life = ingredient_info(crate.kind)->shelf_life
                     * shelf_multiplier(g->level)
                     * (0.85f + 0.3f * rng_float(&g->rng));
    crate.slot = -1;

    if (!rq_push(&g->belt, &crate)) {
        g->wasted++;
        emit(g, EV_CRATE_LOST, -1, 0, crate.kind);
        lose_reputation(g, REP_CRATE_LOST);
        return;
    }
    emit(g, EV_DELIVERY, -1, 0, crate.kind);
}

static void spawn_customer(Game *g) {
    Customer c;
    int candidates[32];
    int n = 0;
    int i;

    if (rq_is_full(&g->line)) {
        return;
    }
    for (i = 0; i < recipe_count() && n < 32; i++) {
        if (recipe_get(i)->min_level <= g->level) {
            candidates[n++] = i;
        }
    }
    memset(&c, 0, sizeof(c));
    c.id = g->next_id++;
    c.recipe = candidates[rng_range(&g->rng, 0, n - 1)];
    c.patience_max = (13.0f + 7.0f * (float)recipe_get(c.recipe)->count) * patience_multiplier(g->level);
    c.patience = c.patience_max;
    c.avatar = rng_range(&g->rng, 0, 5);
    rq_push(&g->line, &c);
    emit(g, EV_CUSTOMER_ARRIVED, -1, c.id, ING_MILK);
}

/* ---------------------------------------------------------------------------
 * Cycle de vie
 * ------------------------------------------------------------------------- */

bool game_init(Game *g, uint32_t seed) {
    memset(g, 0, sizeof(*g));
    if (!ph_init(&g->fridge, FRIDGE_SLOTS, sizeof(Product), product_compare)
        || !rq_init(&g->belt, BELT_CAPACITY, sizeof(Product))
        || !rq_init(&g->line, LINE_CAPACITY, sizeof(Customer))
        || !rq_init(&g->events, EVENT_CAPACITY, sizeof(GameEvent))) {
        game_free(g);
        return false;
    }
    rng_seed(&g->rng, seed);
    g->level = 1;
    g->next_id = 1;
    g->reputation = REPUTATION_MAX;
    g->next_delivery = 0.6f;
    g->next_customer = 1.2f;
    return true;
}

void game_free(Game *g) {
    ph_free(&g->fridge);
    rq_free(&g->belt);
    rq_free(&g->line);
    rq_free(&g->events);
}

static void update_level(Game *g) {
    int level = 1 + (int)(g->time / LEVEL_DURATION);
    if (level > g->level) {
        g->level = level;
        emit(g, EV_LEVEL_UP, -1, level, ING_MILK);
    }
}

/* Grâce au tas, le produit qui périme le plus tôt est toujours à la racine :
 * on ne regarde que lui, au lieu de parcourir tout le frigo. */
static void remove_expired(Game *g) {
    const Product *top;
    while (!g->over && (top = ph_peek(&g->fridge)) != NULL && top->expires_at <= g->time) {
        Product gone;
        ph_pop(&g->fridge, &gone);
        g->slot_used[gone.slot] = false;
        g->wasted++;
        g->combo = 0;
        emit(g, EV_EXPIRED, gone.slot, 0, gone.kind);
        lose_reputation(g, REP_EXPIRED);
    }
}

static void update_customers(Game *g, float dt) {
    int i;
    for (i = 0; i < rq_count(&g->line); i++) {
        Customer *c = rq_at(&g->line, i);
        if (i == 0) {
            c->patience -= dt;
        } else {
            float floor_value = WAITING_PATIENCE_FLOOR * c->patience_max;
            c->patience = fmaxf(floor_value, c->patience - WAITING_PATIENCE_RATE * dt);
        }
    }
    {
        Customer *front = rq_peek(&g->line);
        if (front != NULL && front->patience <= 0.0f) {
            int id = front->id;
            rq_pop(&g->line, NULL);
            g->lost_customers++;
            g->combo = 0;
            emit(g, EV_CUSTOMER_LEFT, -1, id, ING_MILK);
            lose_reputation(g, REP_CUSTOMER_LOST);
        }
    }
}

void game_update(Game *g, float dt) {
    if (g->over || dt <= 0.0f) {
        return;
    }
    g->time += dt;
    update_level(g);

    while (!g->over && g->time >= g->next_delivery) {
        spawn_delivery(g);
        g->next_delivery += delivery_interval(g->level) * (0.8f + 0.4f * rng_float(&g->rng));
    }
    while (!g->over && g->time >= g->next_customer) {
        spawn_customer(g);
        g->next_customer += customer_interval(g->level) * (0.8f + 0.4f * rng_float(&g->rng));
    }
    remove_expired(g);
    if (!g->over) {
        update_customers(g, dt);
    }
}

/* ---------------------------------------------------------------------------
 * Actions du joueur
 * ------------------------------------------------------------------------- */

static int free_slot(const Game *g) {
    int s;
    for (s = 0; s < FRIDGE_SLOTS; s++) {
        if (!g->slot_used[s]) {
            return s;
        }
    }
    return -1;
}

bool game_stock_next(Game *g) {
    Product p;
    int slot;

    if (g->over) {
        return false;
    }
    if (rq_is_empty(&g->belt)) {
        emit(g, EV_BELT_EMPTY, -1, 0, ING_MILK);
        return false;
    }
    slot = free_slot(g);
    if (slot < 0 || ph_is_full(&g->fridge)) {
        emit(g, EV_FRIDGE_FULL, -1, 0, ING_MILK);
        return false;
    }
    rq_pop(&g->belt, &p);
    p.slot = slot;
    p.expires_at = g->time + p.shelf_life;
    ph_push(&g->fridge, &p);
    g->slot_used[slot] = true;
    emit(g, EV_STOCKED, slot, 0, p.kind);
    return true;
}

static int wanted_index(const Customer *c, Ingredient kind) {
    const Recipe *r = recipe_get(c->recipe);
    int j;
    for (j = 0; j < r->count; j++) {
        if (!c->filled[j] && r->ing[j] == kind) {
            return j;
        }
    }
    return -1;
}

static int count_of_kind(const Game *g, Ingredient kind) {
    int i, n = 0;
    for (i = 0; i < ph_count(&g->fridge); i++) {
        if (((const Product *)ph_at(&g->fridge, i))->kind == kind) {
            n++;
        }
    }
    return n;
}

bool game_use_slot(Game *g, int slot) {
    Customer *front;
    Product used;
    int index, want;
    bool urgent;
    float multiplier;
    const Recipe *r;
    int j;
    bool complete = true;

    if (g->over) {
        return false;
    }
    index = game_heap_index_of_slot(g, slot);
    if (index < 0) {
        return false;
    }
    front = rq_peek(&g->line);
    want = front != NULL ? wanted_index(front, ((const Product *)ph_at(&g->fridge, index))->kind) : -1;
    if (want < 0) {
        emit(g, EV_WRONG_ITEM, slot, 0, ((const Product *)ph_at(&g->fridge, index))->kind);
        return false;
    }

    /* Bonus anti-gaspi : il y avait plusieurs produits de cette sorte et le
     * joueur a choisi celui qui périme le plus tôt. */
    urgent = count_of_kind(g, ((const Product *)ph_at(&g->fridge, index))->kind) >= 2
          && game_is_most_urgent_of_kind(g, ph_at(&g->fridge, index));
    ph_remove_at(&g->fridge, index, &used);
    g->slot_used[slot] = false;
    front->filled[want] = true;
    multiplier = game_combo_multiplier(g);
    emit(g, EV_INGREDIENT_OK, slot, 0, used.kind);

    if (urgent) {
        int bonus = (int)((float)ANTI_GASPI_BONUS * multiplier);
        g->anti_gaspi++;
        g->score += bonus;
        emit(g, EV_ANTI_GASPI, slot, bonus, used.kind);
    }

    r = recipe_get(front->recipe);
    for (j = 0; j < r->count; j++) {
        complete = complete && front->filled[j];
    }
    if (complete) {
        float ratio = front->patience / front->patience_max;
        int points = (int)((float)(50 * r->count + (int)(50.0f * ratio)) * multiplier);
        g->score += points;
        g->served++;
        g->combo++;
        if (g->combo > g->best_combo) {
            g->best_combo = g->combo;
        }
        gain_reputation(g, REP_SERVED);
        rq_pop(&g->line, NULL);
        emit(g, EV_DISH_SERVED, slot, points, used.kind);
    }
    return true;
}

/* ---------------------------------------------------------------------------
 * Requêtes pour l'affichage
 * ------------------------------------------------------------------------- */

bool game_poll_event(Game *g, GameEvent *out) {
    return rq_pop(&g->events, out);
}

int game_heap_index_of_slot(const Game *g, int slot) {
    int i;
    if (slot < 0 || slot >= FRIDGE_SLOTS || !g->slot_used[slot]) {
        return -1;
    }
    for (i = 0; i < ph_count(&g->fridge); i++) {
        const Product *p = ph_at(&g->fridge, i);
        if (p->slot == slot) {
            return i;
        }
    }
    return -1;
}

const Product *game_product_in_slot(const Game *g, int slot) {
    return ph_at(&g->fridge, game_heap_index_of_slot(g, slot));
}

const Customer *game_counter_customer(const Game *g) {
    return rq_peek(&g->line);
}

float game_freshness(const Game *g, const Product *p) {
    float left = p->expires_at - g->time;
    if (p->shelf_life <= 0.0f) {
        return 0.0f;
    }
    return fmaxf(0.0f, fminf(1.0f, left / p->shelf_life));
}

bool game_is_wanted(const Game *g, Ingredient kind) {
    const Customer *front = rq_peek(&g->line);
    return front != NULL && wanted_index(front, kind) >= 0;
}

bool game_is_most_urgent_of_kind(const Game *g, const Product *p) {
    int i;
    for (i = 0; i < ph_count(&g->fridge); i++) {
        const Product *other = ph_at(&g->fridge, i);
        if (other != p && other->kind == p->kind && product_compare(other, p) < 0) {
            return false;
        }
    }
    return true;
}

float game_combo_multiplier(const Game *g) {
    int c = g->combo < 20 ? g->combo : 20;
    return 1.0f + 0.1f * (float)c;
}

float game_level_progress(const Game *g) {
    float t = fmodf(g->time, LEVEL_DURATION) / LEVEL_DURATION;
    return fmaxf(0.0f, fminf(1.0f, t));
}
