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

/* Struttura per i messaggi Toast (avvisi temporanei) */
typedef struct {
    char message[256];
    Uint32 expire_time; /* 0 se inattivo */
    bool is_error;
} Toast;

/* Contesto grafico principale */
typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    
    /* Font (con fallback automatico) */
    TTF_Font* font_title;
    TTF_Font* font_body;
    TTF_Font* font_small;
    
    /* Colori dal tema */
    SDL_Color col_bg;
    SDL_Color col_text;
    SDL_Color col_text_sec;
    SDL_Color col_accent;
    
    /* Risoluzione logica (mantiene l'aspect ratio su qualsiasi schermo) */
    int logical_w;
    int logical_h;
    
    /* Sistema Toast */
    Toast toast;
} UIContext;

/**
 * @brief Inizializza SDL, finestra, renderer e carica i font.
 * @param ctx Contesto da inizializzare.
 * @param theme_json Configurazione del tema (può essere NULL per default).
 * @return 0 in caso di successo, -1 in caso di errore critico.
 */
int ui_init(UIContext* ctx, const cJSON* theme_json);

/**
 * @brief Mostra un messaggio toast temporaneo.
 */
void ui_show_toast(UIContext* ctx, const char* msg, bool is_error, int duration_ms);

/**
 * @brief Funzione di rendering principale. Delega in base allo stato.
 */
void ui_render(UIContext* ctx, UIScreen screen, const char* param1, const char* param2);

/**
 * @brief Renderizza la schermata Home con il carousel.
 * @param lib Libreria dei giochi/app.
 * @param selected_index Indice dell'entry selezionata.
 */
void ui_render_home_with_library(UIContext* ctx, const Library* lib, int selected_index);

/**
 * @brief Libera tutte le risorse SDL.
 */
void ui_cleanup(UIContext* ctx);

#endif /* UI_H */