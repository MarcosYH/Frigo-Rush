/*
 * Frigo Rush : point d'entrée, boucle principale et gestion des entrées.
 *
 * Options (utiles pour générer les captures d'écran du README) :
 *   --shot fichier.png   simule une partie puis enregistre une capture et quitte
 *   --scene menu|play|xray|help|over|settings   écran à capturer (défaut : play)
 *   --seconds N          durée simulée avant la capture (défaut : 26)
 *   --window LxH         taille de la fenêtre (ex. 1200x630 pour l'aperçu de partage)
 *   --record dossier     enregistre une démo jouée par un bot, image par image
 *   --frames N --fps F   longueur et cadence de l'enregistrement (défaut : 150 à 15 i/s)
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"
#include "rlgl.h"

#include "app/app.h"
#include "app/audio.h"
#include "app/fx.h"
#include "app/music.h"
#include "app/theme.h"
#include "app/tutorial.h"
#include "app/ui.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#endif

static App g_app;
static Camera2D g_camera;
static bool g_quit = false;   /* bureau : quitter ; web : capture terminée */
static float g_over_timer = 0.0f;

static const char *g_shot_file = NULL;
static const char *g_shot_scene = "play";
static float g_shot_seconds = 26.0f;
static int g_shot_frames = 0;
static int g_window_w = VIRTUAL_W;
static int g_window_h = VIRTUAL_H;

static const char *g_record_dir = NULL;
static int g_record_frames = 150;
static float g_record_fps = 15.0f;
static int g_record_index = -2;       /* deux images de chauffe avant d'enregistrer */

/* Curseur du bot pendant l'enregistrement de la démo. */
typedef enum { BOT_IDLE, BOT_STOCK, BOT_SERVE } BotAction;
typedef struct {
    Vector2 pos, from, to;
    float t, wait, click;
    BotAction action;
    int slot;
} BotCursor;
static BotCursor g_bot = { { 700, 420 }, { 700, 420 }, { 700, 420 }, 1.0f, 0.4f, 0.0f, BOT_IDLE, -1 };

/* Mode capture (captures d'écran ou démo) : son coupé, rien n'est sauvegardé. */
static bool capture_mode(void) {
    return g_shot_file != NULL || g_record_dir != NULL;
}

/* ---------------------------------------------------------------------------
 * Sauvegarde du meilleur score
 * ------------------------------------------------------------------------- */

#if defined(PLATFORM_WEB)
static int load_best(void) {
    return emscripten_run_script_int("parseInt(localStorage.getItem('frigo_rush_best') || '0', 10)");
}
static void save_best(int value) {
    emscripten_run_script(TextFormat("localStorage.setItem('frigo_rush_best', '%d')", value));
}
#else
static const char *save_path(void) {
    return TextFormat("%sfrigo_rush.sav", GetApplicationDirectory());
}
static int load_best(void) {
    char path[512];
    char *text;
    int value = 0;
    snprintf(path, sizeof(path), "%s", save_path());
    if (!FileExists(path)) return 0;
    text = LoadFileText(path);
    if (text != NULL) {
        value = atoi(text);
        UnloadFileText(text);
    }
    return value;
}
static void save_best(int value) {
    char path[512];
    snprintf(path, sizeof(path), "%s", save_path());
    SaveFileText(path, TextFormat("%d\n", value));
}
#endif

/* ---------------------------------------------------------------------------
 * Paramètres (musique, volumes, son coupé) : "piste volume_musique volume_effets muet"
 * ------------------------------------------------------------------------- */

#if defined(PLATFORM_WEB)
static const char *load_settings_text(void) {
    return emscripten_run_script_string("localStorage.getItem('frigo_rush_settings') || ''");
}
static void save_settings_text(const char *text) {
    emscripten_run_script(TextFormat("localStorage.setItem('frigo_rush_settings', '%s')", text));
}
#else
static const char *settings_path(void) {
    return TextFormat("%sfrigo_rush.cfg", GetApplicationDirectory());
}
static const char *load_settings_text(void) {
    static char buffer[128];
    char path[512];
    char *text;
    buffer[0] = '\0';
    snprintf(path, sizeof(path), "%s", settings_path());
    if (FileExists(path) && (text = LoadFileText(path)) != NULL) {
        snprintf(buffer, sizeof(buffer), "%s", text);
        UnloadFileText(text);
    }
    return buffer;
}
static void save_settings_text(const char *text) {
    char path[512];
    snprintf(path, sizeof(path), "%s", settings_path());
    SaveFileText(path, text);
}
#endif

static void load_settings(void) {
    int track = 0, muted = 0, tutorial = 0;
    float music = 0.6f, sfx = 0.8f;
    int n = sscanf(load_settings_text(), "%d %f %f %d %d", &track, &music, &sfx, &muted, &tutorial);
    if (n >= 4) {
        music_set_track(track);
        music_set_volume(music);
        audio_set_sfx_volume(sfx);
        audio_set_muted(muted != 0);
    }
    g_app.tut_done = n == 5 && tutorial != 0;
}

static void save_settings(void) {
    if (capture_mode()) return;
    save_settings_text(TextFormat("%d %.2f %.2f %d %d", music_track(), music_volume(),
                                  audio_sfx_volume(), audio_is_muted() ? 1 : 0, g_app.tut_done ? 1 : 0));
    g_app.settings_dirty = false;
}

static void find_assets(char *out, size_t size) {
    const char *app_dir = GetApplicationDirectory();
    char candidates[3][512];
    int i;

    snprintf(candidates[0], sizeof(candidates[0]), "assets");
    snprintf(candidates[1], sizeof(candidates[1]), "%sassets", app_dir);
    snprintf(candidates[2], sizeof(candidates[2]), "%s../assets", app_dir);
    for (i = 0; i < 3; i++) {
        char probe[600];
        snprintf(probe, sizeof(probe), "%s/fonts/IBMPlexSans-Bold.ttf", candidates[i]);
        if (FileExists(probe)) {
            snprintf(out, size, "%s", candidates[i]);
            return;
        }
    }
    snprintf(out, size, "assets");
}

/* ---------------------------------------------------------------------------
 * Partie
 * ------------------------------------------------------------------------- */

static void start_game(uint32_t seed) {
    if (g_app.has_game) {
        game_free(&g_app.game);
    }
    g_app.has_game = game_init(&g_app.game, seed);
    if (!g_app.has_game) {
        g_app.screen = SCREEN_MENU;
        return;
    }
    memset(g_app.slot_flash, 0, sizeof(g_app.slot_flash));
    memset(g_app.slot_shake, 0, sizeof(g_app.slot_shake));
    g_app.counter_bump = 0.0f;
    g_app.level_banner = 0.0f;
    g_app.display_score = 0.0f;
    g_app.new_best = false;
    g_app.screen = SCREEN_PLAY;
    g_app.xray = false;
    fx_reset();
    tutorial_begin(&g_app);
}

static uint32_t fresh_seed(void) {
    return (uint32_t)(GetTime() * 1000003.0) ^ (uint32_t)GetRandomValue(1, 0x3fffffff);
}

static void end_game(void) {
    g_app.screen = SCREEN_OVER;
    g_over_timer = 0.0f;
    if (g_app.game.score > g_app.best_score) {
        g_app.best_score = g_app.game.score;
        g_app.new_best = true;
        save_best(g_app.best_score);
    }
}

/* Traduit les événements de la logique en effets visuels et sonores. */
static void handle_events(void) {
    GameEvent ev;
    while (g_app.has_game && game_poll_event(&g_app.game, &ev)) {
        Vector2 at = ev.slot >= 0 ? play_slot_center(ev.slot) : play_fridge_header();
        tutorial_on_event(&g_app, ev.type);
        switch (ev.type) {
            case EV_STOCKED:
                fx_burst(at, 12, 140);
                g_app.slot_flash[ev.slot] = 1.0f;
                audio_play(SFX_STOCK);
                break;
            case EV_FRIDGE_FULL:
                fx_text(play_fridge_header(), "FRIGO PLEIN", 16, true);
                fx_shake(4);
                audio_play(SFX_WRONG);
                break;
            case EV_BELT_EMPTY:
                fx_text((Vector2){ 640, 640 }, "RIEN À RANGER", 14, false);
                audio_play(SFX_WRONG);
                break;
            case EV_CRATE_LOST:
                fx_text((Vector2){ 800, 640 }, "LIVRAISON PERDUE", 14, true);
                fx_shake(3);
                audio_play(SFX_EXPIRED);
                break;
            case EV_EXPIRED:
                fx_burst(at, 20, 120);
                fx_text(at, "PÉRIMÉ", 16, true);
                fx_shake(6);
                fx_alert(0.6f);
                audio_play(SFX_EXPIRED);
                break;
            case EV_INGREDIENT_OK:
                fx_burst(at, 18, 200);
                audio_play(SFX_OK);
                break;
            case EV_ANTI_GASPI:
                fx_text((Vector2){ at.x, at.y - 34 }, TextFormat("ANTI-GASPI +%d", ev.value), 13, false);
                break;
            case EV_WRONG_ITEM:
                g_app.slot_shake[ev.slot] = 0.35f;
                fx_text(at, "PAS COMMANDÉ", 13, false);
                audio_play(SFX_WRONG);
                break;
            case EV_DISH_SERVED:
                fx_text((Vector2){ play_counter_center().x, play_counter_center().y - 40 },
                        TextFormat("+%d", ev.value), 30, false);
                fx_confetti(play_counter_center(), 46);
                g_app.counter_bump = 1.0f;
                audio_play(SFX_SERVED);
                break;
            case EV_CUSTOMER_LEFT:
                fx_text(play_counter_center(), "CLIENT PARTI", 18, true);
                fx_shake(9);
                fx_alert(0.9f);
                audio_play(SFX_EXPIRED);
                break;
            case EV_LEVEL_UP:
                g_app.level_banner = 2.0f;
                g_app.banner_level = ev.value;
                audio_play(SFX_LEVEL_UP);
                break;
            case EV_GAME_OVER:
                audio_play(SFX_GAME_OVER);
                break;
            case EV_DELIVERY:
            case EV_CUSTOMER_ARRIVED:
            default:
                break;
        }
    }
    if (g_app.screen == SCREEN_PLAY && g_app.has_game && g_app.game.over) {
        end_game();
    }
}

/* Joueur automatique, utilisé seulement pour générer les captures d'écran. */
static void bot_step(Game *g) {
    int slot, best = -1;
    if (rq_count(&g->belt) > 0 && ph_count(&g->fridge) < FRIDGE_SLOTS - 3) {
        game_stock_next(g);
    }
    for (slot = 0; slot < FRIDGE_SLOTS; slot++) {
        const Product *p = game_product_in_slot(g, slot);
        if (p != NULL && game_is_wanted(g, p->kind) && game_is_most_urgent_of_kind(g, p)) {
            best = slot;
            break;
        }
    }
    if (best >= 0) {
        game_use_slot(g, best);
    }
}

/* ---------------------------------------------------------------------------
 * Boucle principale
 * ------------------------------------------------------------------------- */

/* Sur un écran Retina, on dessine dans le framebuffer en vrais pixels
 * (2x la taille de la fenêtre) : la caméra se base donc sur GetRenderWidth,
 * pas sur GetScreenWidth, sinon tout est agrandi après coup et devient flou. */
static void update_camera(void) {
    float sw = (float)GetRenderWidth();
    float sh = (float)GetRenderHeight();
    float scale = fminf(sw / VIRTUAL_W, sh / VIRTUAL_H);
    Vector2 shake = fx_shake_offset();
    g_camera.zoom = scale;
    g_camera.offset = (Vector2){ (sw - VIRTUAL_W * scale) * 0.5f, (sh - VIRTUAL_H * scale) * 0.5f };
    g_camera.target = shake;
    g_camera.rotation = 0.0f;
}

/* La souris est donnée en coordonnées de fenêtre : on la ramène en pixels du framebuffer. */
static Vector2 mouse_in_pixels(void) {
    Vector2 m = GetMousePosition();
    float sx = (float)GetRenderWidth() / (float)GetScreenWidth();
    float sy = (float)GetRenderHeight() / (float)GetScreenHeight();
    return (Vector2){ m.x * sx, m.y * sy };
}

static void open_settings(Screen from) {
    g_app.settings_return = from;
    g_app.screen = SCREEN_SETTINGS;
    audio_play(SFX_CLICK);
}

static void close_settings(void) {
    g_app.screen = g_app.settings_return;
    if (g_app.settings_dirty) save_settings();
}

/* Passe au morceau suivant / précédent ("Aucune" compris). */
static void cycle_track(int dir) {
    int n = music_track_count() + 1;
    int index = music_track() + 1;               /* MUSIC_NONE (-1) devient 0 */
    index = (index + dir + n) % n;
    music_set_track(index - 1);
    audio_play(SFX_CLICK);
    g_app.settings_dirty = true;
}

static void open_help(Screen from) {
    g_app.help_return = from;
    g_app.screen = SCREEN_HELP;
    audio_play(SFX_CLICK);
}

static void handle_keys(void) {
    if (IsKeyPressed(KEY_M)) {
        audio_set_muted(!audio_is_muted());
        save_settings();
    }
    switch (g_app.screen) {
        case SCREEN_MENU:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) start_game(fresh_seed());
            else if (IsKeyPressed(KEY_H)) open_help(SCREEN_MENU);
            else if (IsKeyPressed(KEY_S)) open_settings(SCREEN_MENU);
#if !defined(PLATFORM_WEB)
            else if (IsKeyPressed(KEY_ESCAPE)) g_quit = true;
#endif
            break;
        case SCREEN_HELP:
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_H)) {
                g_app.screen = g_app.help_return;
            }
            break;
        case SCREEN_PLAY:
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
                g_app.screen = SCREEN_PAUSE;
                audio_play(SFX_CLICK);
                break;
            }
            if (IsKeyPressed(KEY_TAB)) {
                g_app.xray = !g_app.xray;
                audio_play(SFX_CLICK);
                if (g_app.xray) tutorial_on_xray(&g_app);
            }
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                tutorial_next(&g_app);
            }
            if (IsKeyPressed(KEY_SPACE)) {
                game_stock_next(&g_app.game);
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !tutorial_hit(&g_app, g_app.mouse)) {
                int slot = play_slot_at(g_app.mouse);
                if (slot >= 0 && game_product_in_slot(&g_app.game, slot) != NULL) {
                    game_use_slot(&g_app.game, slot);
                } else if (play_belt_hit(g_app.mouse)) {
                    game_stock_next(&g_app.game);
                }
            }
            break;
        case SCREEN_PAUSE:
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) g_app.screen = SCREEN_PLAY;
            else if (IsKeyPressed(KEY_H)) open_help(SCREEN_PAUSE);
            else if (IsKeyPressed(KEY_S)) open_settings(SCREEN_PAUSE);
            else if (IsKeyPressed(KEY_Q)) g_app.screen = SCREEN_MENU;
            break;
        case SCREEN_SETTINGS:
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_S)) {
                close_settings();
            } else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN)) {
                cycle_track(1);
            } else if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP)) {
                cycle_track(-1);
            }
            break;
        case SCREEN_OVER:
            if (g_over_timer > 0.8f) {
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) start_game(fresh_seed());
                else if (IsKeyPressed(KEY_ESCAPE)) g_app.screen = SCREEN_MENU;
            }
            break;
    }
}

static void apply_action(UiAction action) {
    switch (action) {
        case ACTION_PLAY:          start_game(fresh_seed()); break;
        case ACTION_HELP:          open_help(g_app.screen); break;
        case ACTION_BACK:
            if (g_app.screen == SCREEN_SETTINGS) close_settings();
            else g_app.screen = g_app.help_return;
            break;
        case ACTION_SETTINGS:      open_settings(g_app.screen); break;
        case ACTION_RESUME:        g_app.screen = SCREEN_PLAY; break;
        case ACTION_MENU:          g_app.screen = SCREEN_MENU; break;
        case ACTION_TOGGLE_SOUND:  audio_set_muted(!audio_is_muted()); save_settings(); break;
        case ACTION_NONE:
        default:                   break;
    }
}

static void update_animations(float dt) {
    int i;
    for (i = 0; i < FRIDGE_SLOTS; i++) {
        g_app.slot_flash[i] = fmaxf(0.0f, g_app.slot_flash[i] - dt * 3.0f);
        g_app.slot_shake[i] = fmaxf(0.0f, g_app.slot_shake[i] - dt);
    }
    g_app.counter_bump = fmaxf(0.0f, g_app.counter_bump - dt * 1.5f);
    g_app.level_banner = fmaxf(0.0f, g_app.level_banner - dt);
    if (g_app.has_game) {
        float target = (float)g_app.game.score;
        g_app.display_score += (target - g_app.display_score) * fminf(1.0f, dt * 8.0f);
        if (fabsf(target - g_app.display_score) < 0.5f) g_app.display_score = target;
    }
}

/* ---------------------------------------------------------------------------
 * Démo enregistrée : un bot joue en déplaçant un vrai curseur à l'écran
 * ------------------------------------------------------------------------- */

static void bot_pick_action(void) {
    const Game *g = &g_app.game;
    bool can_stock = !rq_is_empty(&g->belt) && ph_count(&g->fridge) < FRIDGE_SLOTS;
    int slot, serve = -1;
    g_bot.action = BOT_IDLE;
    for (slot = 0; slot < FRIDGE_SLOTS; slot++) {
        const Product *p = game_product_in_slot(g, slot);
        if (p != NULL && game_is_wanted(g, p->kind) && game_is_most_urgent_of_kind(g, p)) {
            serve = slot;
            break;
        }
    }
    /* on garde un frigo bien rempli (plus parlant à l'écran), sauf si le client s'impatiente */
    if (can_stock && (serve < 0 || ph_count(&g->fridge) < 7)) {
        g_bot.action = BOT_STOCK;
        g_bot.to = play_belt_center();
    } else if (serve >= 0) {
        g_bot.action = BOT_SERVE;
        g_bot.slot = serve;
        g_bot.to = play_slot_center(serve);
    }
    if (g_bot.action == BOT_IDLE) {
        g_bot.to = (Vector2){ 640 + 60 * sinf(g_app.clock), 330 };
    }
    g_bot.from = g_bot.pos;
    g_bot.t = 0.0f;
}

static void bot_update(float dt) {
    float k;
    if (g_app.screen != SCREEN_PLAY || !g_app.has_game) return;
    g_bot.click = fmaxf(0.0f, g_bot.click - dt * 3.0f);
    if (g_bot.wait > 0.0f) {
        g_bot.wait -= dt;
    } else if (g_bot.t >= 1.0f) {
        bot_pick_action();
    } else {
        g_bot.t = fminf(1.0f, g_bot.t + dt / 0.45f);
        k = g_bot.t * g_bot.t * (3.0f - 2.0f * g_bot.t);          /* départ et arrivée en douceur */
        g_bot.pos = (Vector2){ g_bot.from.x + (g_bot.to.x - g_bot.from.x) * k,
                               g_bot.from.y + (g_bot.to.y - g_bot.from.y) * k };
        if (g_bot.t >= 1.0f) {
            if (g_bot.action == BOT_SERVE) game_use_slot(&g_app.game, g_bot.slot);
            if (g_bot.action == BOT_STOCK) game_stock_next(&g_app.game);
            if (g_bot.action != BOT_IDLE) g_bot.click = 1.0f;
            g_bot.wait = g_bot.action == BOT_IDLE ? 0.1f : 0.3f;
        }
    }
    g_app.mouse = g_bot.pos;
    /* au milieu de la démo, on ouvre la vue "sous le capot" */
    if (g_record_index == g_record_frames * 11 / 20 && !g_app.xray) {
        g_app.xray = true;
        fx_text((Vector2){ 1086, 56 }, "TAB", 18, true);
    }
}

static void draw_bot_cursor(void) {
    Vector2 p = g_bot.pos;
    Vector2 tip[7] = {
        { 0, 0 }, { 0, 21 }, { 5, 16 }, { 9, 25 }, { 12, 24 }, { 8, 15 }, { 15, 15 }
    };
    int i;
    if (g_app.screen != SCREEN_PLAY) return;
    if (g_bot.click > 0.0f) {
        float r = 10.0f + 18.0f * (1.0f - g_bot.click);
        DrawRing(p, r, r + 2.5f, 0, 360, 32, Fade(COL_INK, g_bot.click));
    }
    for (i = 0; i < 7; i++) tip[i] = (Vector2){ p.x + tip[i].x, p.y + tip[i].y };
    /* flèche noire cernée de blanc */
    for (i = 0; i < 7; i++) {
        DrawLineEx(tip[i], tip[(i + 1) % 7], 4.0f, COL_WHITE);
    }
    DrawTriangle(tip[0], tip[1], tip[6], COL_INK);
    DrawTriangle(tip[2], tip[3], tip[5], COL_INK);
    DrawTriangle(tip[3], tip[4], tip[5], COL_INK);
}

static void draw_frame(void) {
    UiAction action = ACTION_NONE;
    bool game_behind = g_app.has_game
        && (g_app.screen == SCREEN_PLAY || g_app.screen == SCREEN_PAUSE || g_app.screen == SCREEN_OVER
            || (g_app.screen == SCREEN_HELP && g_app.help_return == SCREEN_PAUSE)
            || (g_app.screen == SCREEN_SETTINGS && g_app.settings_return == SCREEN_PAUSE));

    BeginDrawing();
    ClearBackground(COL_PAPER);
    /* Mélange des couleurs classique, mais l'opacité de l'image reste à 1.
     * Sinon, dans le navigateur, les pixels à moitié couverts (bords du texte)
     * laissent voir la page derrière le canvas et le petit texte devient blanc. */
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                              RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    BeginMode2D(g_camera);
    draw_background(&g_app);
    if (game_behind) {
        play_draw(&g_app);
        fx_draw();
        if (g_app.screen == SCREEN_PLAY) tutorial_draw(&g_app);
    }
    switch (g_app.screen) {
        case SCREEN_MENU:  action = screen_menu(&g_app); break;
        case SCREEN_HELP:  action = screen_help(&g_app); break;
        case SCREEN_PAUSE: action = screen_pause(&g_app); break;
        case SCREEN_OVER:  action = screen_over(&g_app); break;
        case SCREEN_SETTINGS: action = screen_settings(&g_app); break;
        case SCREEN_PLAY:
        default:           break;
    }
    fx_draw_alert();
    if (g_record_dir != NULL) draw_bot_cursor();
    EndMode2D();
    EndBlendMode();
    if (g_shot_file != NULL && ++g_shot_frames == 4) {
        TakeScreenshot(g_shot_file);
        g_quit = true;
    }
    if (g_record_dir != NULL && ++g_record_index >= 0) {
        TakeScreenshot(TextFormat("%s/frame_%04d.png", g_record_dir, g_record_index));
        if (g_record_index + 1 >= g_record_frames) g_quit = true;
    }
    EndDrawing();
    apply_action(action);
}

#if defined(PLATFORM_WEB)
/* Dans le navigateur, le canvas est étiré par le CSS de la page. Pour rester net
 * sur un écran Retina, on lui donne autant de pixels que l'écran en affiche
 * réellement (taille CSS x devicePixelRatio, plafonné à 2 pour les perfs). */
static void web_fit_canvas(void) {
    double css_w = 0.0, css_h = 0.0;
    double ratio = fmin(emscripten_get_device_pixel_ratio(), 2.0);
    int w, h;
    if (emscripten_get_element_css_size("#canvas", &css_w, &css_h) != EMSCRIPTEN_RESULT_SUCCESS) return;
    w = (int)(css_w * ratio + 0.5);
    h = (int)(css_h * ratio + 0.5);
    if (w > 0 && h > 0 && (w != GetScreenWidth() || h != GetScreenHeight())) {
        SetWindowSize(w, h);
    }
}
#endif

static void frame(void) {
    float dt = g_record_dir != NULL ? 1.0f / g_record_fps : fminf(GetFrameTime(), 0.1f);
#if defined(PLATFORM_WEB)
    web_fit_canvas();
#endif
    g_app.clock += dt;
    g_over_timer += dt;
    update_camera();
    ui_set_pixel_scale(g_camera.zoom);
    g_app.mouse = GetScreenToWorld2D(mouse_in_pixels(), g_camera);

    if (g_record_dir != NULL) {
        bot_update(dt);
    } else {
        handle_keys();
    }
    if (g_app.screen == SCREEN_PLAY && g_app.has_game) {
        game_update(&g_app.game, dt * tutorial_time_scale(&g_app));
    }
    handle_events();
    if (g_app.settings_dirty && g_app.screen != SCREEN_SETTINGS) {
        save_settings();
    }
    music_update();
    fx_update(dt);
    update_animations(dt);
    draw_frame();
#if defined(PLATFORM_WEB)
    if (g_quit) {
        emscripten_cancel_main_loop();
    }
#endif
}

/* Prépare l'état demandé par --shot avant la première image. */
static void prepare_shot(void) {
    float t;
    if (strncmp(g_shot_scene, "tutorial", 8) == 0) {        /* tutorial1 .. tutorial4 */
        int step = atoi(g_shot_scene + 8);
        g_app.tut_done = false;
        start_game(2026);
        for (t = 0.0f; t < 2.0f + (step >= 2 ? 6.0f : 0.0f); t += 1.0f / 60.0f) {
            game_update(&g_app.game, 1.0f / 60.0f * tutorial_time_scale(&g_app));
            if (step >= 2 && fmodf(t, 0.8f) < 1.0f / 60.0f) game_stock_next(&g_app.game);
        }
        while (game_poll_event(&g_app.game, &(GameEvent){ 0 })) {
        }
        g_app.tut_step = step >= 1 && step <= 4 ? step : 1;
        g_app.mouse = (Vector2){ -100, -100 };
        return;
    }
    start_game(2026);
    for (t = 0.0f; t < g_shot_seconds; t += 1.0f / 60.0f) {
        game_update(&g_app.game, 1.0f / 60.0f);
        if (fmodf(t, 1.1f) < 1.0f / 60.0f) bot_step(&g_app.game);
        if (g_app.game.over) break;
    }
    /* On attend un moment "animé" : des clients en file et un frigo bien rempli. */
    for (t = 0.0f; t < 30.0f && !g_app.game.over; t += 1.0f / 60.0f) {
        if (rq_count(&g_app.game.line) >= 3 && ph_count(&g_app.game.fridge) >= 7
            && rq_count(&g_app.game.belt) >= 2) {
            break;
        }
        game_update(&g_app.game, 1.0f / 60.0f);
        if (fmodf(t, 0.5f) < 1.0f / 60.0f && ph_count(&g_app.game.fridge) < 7) {
            game_stock_next(&g_app.game);
        }
    }
    while (game_poll_event(&g_app.game, &(GameEvent){ 0 })) {
    }
    g_app.display_score = (float)g_app.game.score;
    g_app.mouse = (Vector2){ -100, -100 };
    if (strcmp(g_shot_scene, "menu") == 0) {
        g_app.screen = SCREEN_MENU;
    } else if (strcmp(g_shot_scene, "help") == 0) {
        g_app.screen = SCREEN_HELP;
        g_app.help_return = SCREEN_MENU;
    } else if (strcmp(g_shot_scene, "settings") == 0) {
        g_app.screen = SCREEN_SETTINGS;
        g_app.settings_return = SCREEN_MENU;
    } else if (strcmp(g_shot_scene, "over") == 0) {
        g_app.screen = SCREEN_OVER;
        g_app.new_best = true;
    } else {
        g_app.xray = strcmp(g_shot_scene, "xray") == 0;
    }
}

static void parse_args(int argc, char **argv) {
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) g_shot_file = argv[++i];
        else if (strcmp(argv[i], "--scene") == 0 && i + 1 < argc) g_shot_scene = argv[++i];
        else if (strcmp(argv[i], "--seconds") == 0 && i + 1 < argc) g_shot_seconds = (float)atof(argv[++i]);
        else if (strcmp(argv[i], "--record") == 0 && i + 1 < argc) g_record_dir = argv[++i];
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) g_record_frames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--fps") == 0 && i + 1 < argc) g_record_fps = (float)atof(argv[++i]);
        else if (strcmp(argv[i], "--window") == 0 && i + 1 < argc) {
            if (sscanf(argv[++i], "%dx%d", &g_window_w, &g_window_h) != 2 || g_window_w < 320 || g_window_h < 180) {
                g_window_w = VIRTUAL_W;
                g_window_h = VIRTUAL_H;
            }
        }
    }
}

int main(int argc, char **argv) {
    char assets[512];
    unsigned int flags = FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT;

    parse_args(argc, argv);
#if !defined(PLATFORM_WEB)
    flags |= FLAG_WINDOW_RESIZABLE;
    /* Pas de HighDPI pour les captures : TakeScreenshot de raylib appliquerait
     * l'échelle deux fois et l'image ferait 4x la taille. */
    if (!capture_mode()) flags |= FLAG_WINDOW_HIGHDPI;
#endif
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(flags);
    InitWindow(g_window_w, g_window_h, "Frigo Rush");
    SetWindowMinSize(640, 360);
    SetExitKey(KEY_NULL);

    find_assets(assets, sizeof(assets));
    if (!ui_load_fonts(assets)) {
        TraceLog(LOG_WARNING, "Polices introuvables dans '%s' : police par défaut utilisée", assets);
    }
    audio_init();
    load_settings();
    if (capture_mode()) {
        audio_set_muted(true);
        g_app.tut_done = true;
    }
    music_init();
    g_app.screen = SCREEN_MENU;
    g_app.best_score = load_best();
    g_app.hover_slot = -1;
    g_app.hover_node = -1;
    if (capture_mode()) {
        prepare_shot();
    }

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(frame, 0, 1);
#else
    SetTargetFPS(60);
    while (!g_quit && !WindowShouldClose()) {
        frame();
    }
#endif

    if (g_app.has_game) {
        game_free(&g_app.game);
    }
    music_close();
    audio_close();
    ui_unload_fonts();
    CloseWindow();
    return 0;
}
