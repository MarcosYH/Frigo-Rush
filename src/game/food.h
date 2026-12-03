#ifndef FR_FOOD_H
#define FR_FOOD_H

typedef enum {
    ING_MILK,
    ING_TOMATO,
    ING_CHEESE,
    ING_EGG,
    ING_SALAD,
    ING_FISH,
    ING_CARROT,
    ING_CHICKEN,
    ING_COUNT
} Ingredient;

typedef struct {
    const char *name;       /* nom affiché */
    float shelf_life;       /* durée de conservation de base, en secondes de jeu */
} IngredientInfo;

#define RECIPE_MAX_ING 3

typedef struct {
    const char *name;
    int count;                         /* nombre d'ingrédients (1 à RECIPE_MAX_ING) */
    Ingredient ing[RECIPE_MAX_ING];
    int min_level;                     /* niveau à partir duquel la recette peut sortir */
} Recipe;

const IngredientInfo *ingredient_info(Ingredient kind);

int recipe_count(void);
const Recipe *recipe_get(int index);

#endif
