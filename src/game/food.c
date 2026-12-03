#include "game/food.h"

static const IngredientInfo INGREDIENTS[ING_COUNT] = {
    [ING_MILK]    = { "Lait",    30.0f },
    [ING_TOMATO]  = { "Tomate",  34.0f },
    [ING_CHEESE]  = { "Fromage", 46.0f },
    [ING_EGG]     = { "Œuf",     40.0f },
    [ING_SALAD]   = { "Salade",  24.0f },
    [ING_FISH]    = { "Poisson", 20.0f },
    [ING_CARROT]  = { "Carotte", 52.0f },
    [ING_CHICKEN] = { "Poulet",  26.0f },
};

static const Recipe RECIPES[] = {
    { "Verre de lait",   1, { ING_MILK },                           1 },
    { "Carottes râpées", 1, { ING_CARROT },                         1 },
    { "Tomate mozza",    2, { ING_TOMATO, ING_CHEESE },             1 },
    { "Salade verte",    2, { ING_SALAD, ING_TOMATO },              1 },
    { "Omelette",        2, { ING_EGG, ING_CHEESE },                1 },
    { "Poisson grillé",  2, { ING_FISH, ING_SALAD },                2 },
    { "Poulet carottes", 2, { ING_CHICKEN, ING_CARROT },            2 },
    { "Quiche",          3, { ING_EGG, ING_MILK, ING_CHEESE },      3 },
    { "Burger maison",   3, { ING_CHICKEN, ING_TOMATO, ING_SALAD }, 3 },
    { "Gratin",          3, { ING_MILK, ING_CHEESE, ING_CARROT },   4 },
    { "Bento",           3, { ING_FISH, ING_EGG, ING_CARROT },      4 },
};

const IngredientInfo *ingredient_info(Ingredient kind) {
    if ((int)kind < 0 || kind >= ING_COUNT) {
        return &INGREDIENTS[0];
    }
    return &INGREDIENTS[kind];
}

int recipe_count(void) {
    return (int)(sizeof(RECIPES) / sizeof(RECIPES[0]));
}

const Recipe *recipe_get(int index) {
    if (index < 0 || index >= recipe_count()) {
        return &RECIPES[0];
    }
    return &RECIPES[index];
}
