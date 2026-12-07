#ifndef UI_H
#define UI_H

#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <stdbool.h>
#include "utils.h"
#include "library.h"

/* Stati della UI */
typedef enum {
    UI_SCREEN_BOOT,
    UI_SCREEN_HOME,
    UI_SCREEN_LAUNCHING,
    UI_SCREEN_SETTINGS,
    UI_SCREEN_STORE,
    UI_SCREEN_EMPTY
} UIScreen;

/* Struttura per i messaggi Toast */
typedef struct {
    char message[256];
    Uint32 expire_time;
    bool is_error;
} Toast;

/* Contesto grafico principale */
typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Joystick* joystick;    
    
    TTF_Font* font_title;
    TTF_Font* font_body;
    TTF_Font* font_small;
    
    SDL_Color col_bg;
    SDL_Color col_text;
    SDL_Color col_text_sec;
    SDL_Color col_accent;
    
    int logical_w;
    int logical_h;
    
    /* Animazione carousel */
    float carousel_offset;
    float carousel_target_offset;
    
    Toast toast;
} UIContext;

/**
 * @brief Inizializza SDL, finestra, renderer, font e controller.
 */
int ui_init(UIContext* ctx, const cJSON* theme_json);

/**
 * @brief Mostra un toast temporaneo.
 */
void ui_show_toast(UIContext* ctx, const char* msg, bool is_error, int duration_ms);

/**
 * @brief Rendering base (BOOT, LAUNCHING, placeholder).
 * @param param1 Titolo principale, param2 sottotitolo.
 */
void ui_render(UIContext* ctx, UIScreen screen, const char* param1, const char* param2);

/**
 * @brief Rendering della Home con libreria e carousel animato.
 */
void ui_render_home_with_library(UIContext* ctx, const Library* lib, int selected_index);

/**
 * @brief Libera tutte le risorse SDL.
 */
void ui_cleanup(UIContext* ctx);

/**
 * @brief Aggiorna lo stato del joystick e ritorna l'azione premuta.
 * @return 0 = nulla, 1 = sinistra, 2 = destra, 3 = su, 4 = giù,
 *         10 = conferma (B2), 11 = indietro (B1), 12 = menu (B9), 13 = esci (B8)
 */
int ui_poll_joystick(UIContext* ctx);

#endif /* UI_H */