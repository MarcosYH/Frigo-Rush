#ifndef FR_GAME_H
#define FR_GAME_H

/*
 * Logique de Frigo Rush, indépendante de tout affichage (donc testable).
 *
 *  - Le tapis de livraison est une file circulaire (RingQueue) de caisses.
 *  - Le frigo est un tas binaire (PriorityHeap) trié par date de péremption :
 *    la racine est toujours le produit qui périme le plus tôt, ce qui permet
 *    de détecter les produits périmés en O(1) à chaque image.
 *  - Les clients font la queue dans une file circulaire : on sert toujours
 *    celui qui est au comptoir (le premier arrivé).
 *  - La logique communique avec l'affichage par une file d'événements.
 */

#include <stdbool.h>
#include <stdint.h>

#include "core/priority_heap.h"
#include "core/ring_queue.h"
#include "core/rng.h"
#include "game/food.h"

#define FRIDGE_SLOTS     16
#define BELT_CAPACITY    6
#define LINE_CAPACITY    5
#define EVENT_CAPACITY   64

#define LEVEL_DURATION   40.0f   /* secondes de jeu par niveau */
#define REPUTATION_MAX   100.0f
#define REP_SERVED       4.0f
#define REP_EXPIRED      7.0f
#define REP_CRATE_LOST   4.0f
#define REP_CUSTOMER_LOST 18.0f
#define ANTI_GASPI_BONUS 20

typedef struct {
    int id;
    Ingredient kind;
    float shelf_life;   /* durée de conservation totale */
    float expires_at;   /* instant de péremption (temps de jeu) */
    int slot;           /* case du frigo où le produit est affiché */
} Product;

typedef struct {
    int id;
    int recipe;
    bool filled[RECIPE_MAX_ING];
    float patience;
    float patience_max;
    int avatar;
} Customer;

typedef enum {
    EV_DELIVERY,          /* une caisse arrive sur le tapis */
    EV_CRATE_LOST,        /* tapis plein : la caisse est perdue */
    EV_STOCKED,           /* une caisse est rangée dans le frigo (slot) */
    EV_FRIDGE_FULL,
    EV_BELT_EMPTY,
    EV_EXPIRED,           /* un produit a périmé (slot) */
    EV_INGREDIENT_OK,     /* un ingrédient de la commande est fourni (slot) */
    EV_ANTI_GASPI,        /* le produit utilisé était le plus urgent de sa sorte */
    EV_WRONG_ITEM,        /* produit absent de la commande (slot) */
    EV_DISH_SERVED,       /* commande complète (value = points) */
    EV_CUSTOMER_ARRIVED,
    EV_CUSTOMER_LEFT,     /* le client du comptoir est parti, mécontent */
    EV_LEVEL_UP,          /* value = nouveau niveau */
    EV_GAME_OVER
} GameEventType;

typedef struct {
    GameEventType type;
    int slot;
    int value;
    Ingredient kind;
} GameEvent;

typedef struct {
    PriorityHeap fridge;              /* Product, racine = péremption la plus proche */
    bool slot_used[FRIDGE_SLOTS];
    RingQueue belt;                   /* Product en attente (pas encore datés) */
    RingQueue line;                   /* Customer, tête = client au comptoir */
    RingQueue events;                 /* GameEvent, vidée par l'affichage */
    Rng rng;

    float time;
    float next_delivery;
    float next_customer;
    int level;
    int next_id;

    int score;
    int combo;
    int best_combo;
    float reputation;
    int served;
    int wasted;
    int lost_customers;
    int anti_gaspi;
    bool over;
} Game;

bool  game_init(Game *g, uint32_t seed);
void  game_free(Game *g);
void  game_update(Game *g, float dt);

/* Action joueur : range la caisse de tête du tapis dans le frigo. */
bool  game_stock_next(Game *g);
/* Action joueur : utilise le produit de la case `slot` pour la commande du comptoir. */
bool  game_use_slot(Game *g, int slot);

bool  game_poll_event(Game *g, GameEvent *out);

/* Indice dans le tas du produit affiché dans `slot`, ou -1. */
int   game_heap_index_of_slot(const Game *g, int slot);
const Product *game_product_in_slot(const Game *g, int slot);
const Customer *game_counter_customer(const Game *g);
/* Fraîcheur restante d'un produit, de 1 (frais) à 0 (périmé). */
float game_freshness(const Game *g, const Product *p);
/* Le produit est-il demandé (et pas encore fourni) par le client du comptoir ? */
bool  game_is_wanted(const Game *g, Ingredient kind);
/* Le produit est-il celui qui périme le plus tôt parmi ceux de sa sorte ? */
bool  game_is_most_urgent_of_kind(const Game *g, const Product *p);
float game_combo_multiplier(const Game *g);
float game_level_progress(const Game *g);

int   product_compare(const void *a, const void *b);

#endif
