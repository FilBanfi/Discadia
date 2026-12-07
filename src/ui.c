#include "ui.h"
#include <time.h>

/* Helper interno per disegnare testo centrato */
static void draw_centered_text(UIContext* ctx, TTF_Font* font, const char* text, SDL_Color color, int y_offset) {
    if (!font || !text) return;
    
    SDL_Surface* surf = TTF_RenderText_Blended(font, text, color);
    if (!surf) return;
    
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ctx->renderer, surf);
    if (tex) {
        int w, h;
        SDL_GetRendererOutputSize(ctx->renderer, &w, &h);
        SDL_Rect dst = { (w - surf->w) / 2, (h - surf->h) / 2 + y_offset, surf->w, surf->h };
        SDL_RenderCopy(ctx->renderer, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

int ui_init(UIContext* ctx, const cJSON* theme_json) {
    if (!ctx) return -1;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0) {
        LOG_ERROR("SDL_Init failed: %s", SDL_GetError());
        return -1;
    }
    if (TTF_Init() < 0) {
        LOG_ERROR("TTF_Init failed: %s", TTF_GetError());
        return -1;
    }

    /* Finestra borderless fullscreen per immersione totale */
    ctx->window = SDL_CreateWindow("Discadia", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                                   0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_BORDERLESS);
    if (!ctx->window) {
        LOG_ERROR("Window creation failed: %s", SDL_GetError());
        return -1;
    }

    /* Renderer accelerato con VSYNC (fondamentale per 30/60fps stabili e CPU bassa) */
    ctx->renderer = SDL_CreateRenderer(ctx->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ctx->renderer) {
        LOG_ERROR("Renderer creation failed: %s", SDL_GetError());
        return -1;
    }

    /* RISOLUZIONE LOGICA: Il cuore dell'aspect ratio preservation.
       Impostiamo 1920x1080 come base. SDL scalerà automaticamente con bande nere 
       se lo schermo fisico è 4:3 o 4K, mantenendo le proporzioni perfette. */
    ctx->logical_w = 1920;
    ctx->logical_h = 1080;
    SDL_RenderSetLogicalSize(ctx->renderer, ctx->logical_w, ctx->logical_h);

    /* Caricamento Font con Fallback Robusto */
    const char* font_path_title = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";
    const char* font_path_body  = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    
    /* (Qui in futuro leggerai i percorsi da theme_json, per ora usiamo i fallback sicuri) */
    ctx->font_title = TTF_OpenFont(font_path_title, 64);
    ctx->font_body  = TTF_OpenFont(font_path_body, 32);
    ctx->font_small = TTF_OpenFont(font_path_body, 24);

    if (!ctx->font_title || !ctx->font_body) {
        LOG_WARN("Impossibile caricare i font di sistema. L'interfaccia potrebbe essere vuota.");
        ui_show_toast(ctx, "Warning: Font fallback attivo", true, 5000);
    }

    /* Colori di default (verranno sovrascritti dal tema) */
    ctx->col_bg = (SDL_Color){26, 26, 46, 255};
    ctx->col_text = (SDL_Color){255, 255, 255, 255};
    ctx->col_text_sec = (SDL_Color){160, 160, 160, 255};
    ctx->col_accent = (SDL_Color){245, 166, 35, 255};

    ctx->toast.expire_time = 0;

    return 0;
}

void ui_show_toast(UIContext* ctx, const char* msg, bool is_error, int duration_ms) {
    if (!ctx || !msg) return;
    strncpy(ctx->toast.message, msg, sizeof(ctx->toast.message) - 1);
    ctx->toast.is_error = is_error;
    ctx->toast.expire_time = SDL_GetTicks() + duration_ms;
}

void ui_render(UIContext* ctx, UIScreen screen, const char* param1, const char* param2) {
    if (!ctx || !ctx->renderer) return;

    /* 1. Pulisci lo schermo con il colore di sfondo */
    SDL_SetRenderDrawColor(ctx->renderer, ctx->col_bg.r, ctx->col_bg.g, ctx->col_bg.b, ctx->col_bg.a);
    SDL_RenderClear(ctx->renderer);

    /* 2. Rendering specifico per stato */
    switch (screen) {
        case UI_SCREEN_BOOT:
            draw_centered_text(ctx, ctx->font_title, param1 ? param1 : "Loading...", ctx->col_text, 0);
            break;

        case UI_SCREEN_LAUNCHING:
            draw_centered_text(ctx, ctx->font_title, "Launching...", ctx->col_text, -40);
            if (param1) {
                draw_centered_text(ctx, ctx->font_body, param1, ctx->col_accent, 40);
            }
            break;

        case UI_SCREEN_HOME:
        case UI_SCREEN_SETTINGS:
        case UI_SCREEN_STORE:
        case UI_SCREEN_EMPTY:
            /* Placeholder per ora. Nel prossimo step disegneremo Top Bar e Carousel */
            draw_centered_text(ctx, ctx->font_title, "Discadia", ctx->col_text, -40);
            draw_centered_text(ctx, ctx->font_body, "UI Rendering Active (Home/Store/Settings placeholder)", ctx->col_text_sec, 40);
            
            /* Disegna la Top Bar (Data e Ora) */
            time_t now = time(NULL);
            struct tm* t = localtime(&now);
            char time_str[64];
            strftime(time_str, sizeof(time_str), "%H:%M  |  %d/%m/%Y", t);
            draw_centered_text(ctx, ctx->font_small, time_str, ctx->col_text_sec, - (ctx->logical_h / 2) + 40);
            break;
    }

    /* 3. Rendering Toast (se attivo) */
    if (ctx->toast.expire_time > 0) {
        if (SDL_GetTicks() > ctx->toast.expire_time) {
            ctx->toast.expire_time = 0; /* Scaduto */
        } else {
            /* Disegna un rettangolo semi-trasparente in basso */
            int tw, th;
            SDL_GetRendererOutputSize(ctx->renderer, &tw, &th);
            SDL_Rect toast_rect = { 20, th - 80, tw - 40, 60 };
            
            SDL_Color toast_bg = ctx->toast.is_error ? 
                (SDL_Color){180, 50, 50, 200} : (SDL_Color){50, 180, 50, 200};
            
            SDL_SetRenderDrawColor(ctx->renderer, toast_bg.r, toast_bg.g, toast_bg.b, toast_bg.a);
            SDL_RenderFillRect(ctx->renderer, &toast_rect);
            
            /* Bordo */
            SDL_SetRenderDrawColor(ctx->renderer, ctx->col_accent.r, ctx->col_accent.g, ctx->col_accent.b, 255);
            SDL_RenderDrawRect(ctx->renderer, &toast_rect);

            /* Testo del toast (semplificato, centrato nel rettangolo) */
            // Nota: per una implementazione perfetta servirebbe TTF_RenderText con wrapping, 
            // ma per i toast brevi questo basta per ora.
            SDL_Surface* surf = TTF_RenderText_Blended(ctx->font_small, ctx->toast.message, ctx->col_text);
            if (surf) {
                SDL_Texture* tex = SDL_CreateTextureFromSurface(ctx->renderer, surf);
                if (tex) {
                    SDL_Rect dst = { (tw - surf->w) / 2, (th - 60) + (60 - surf->h) / 2, surf->w, surf->h };
                    SDL_RenderCopy(ctx->renderer, tex, NULL, &dst);
                    SDL_DestroyTexture(tex);
                }
                SDL_FreeSurface(surf);
            }
        }
    }

    /* 4. Presenta il frame */
    SDL_RenderPresent(ctx->renderer);
}

void ui_render_home_with_library(UIContext* ctx, const Library* lib, int selected_index) {
    if (!ctx || !ctx->renderer || !lib) return;

    /* 1. Pulisci lo schermo */
    SDL_SetRenderDrawColor(ctx->renderer, ctx->col_bg.r, ctx->col_bg.g, ctx->col_bg.b, ctx->col_bg.a);
    SDL_RenderClear(ctx->renderer);

    /* 2. Top Bar (Data/Ora) */
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%H:%M  |  %d/%m/%Y", t);
    draw_centered_text(ctx, ctx->font_small, time_str, ctx->col_text_sec, -(ctx->logical_h / 2) + 40);

    /* 3. Carousel (per ora rettangoli colorati con titoli) */
    if (lib->count > 0) {
        int item_width = 200;
        int item_height = 280;
        int spacing = 40;
        int start_x = (ctx->logical_w - item_width) / 2 - (selected_index * (item_width + spacing));
        int y = (ctx->logical_h - item_height) / 2;

        for (int i = 0; i < lib->count; i++) {
            int x = start_x + (i * (item_width + spacing));
            
            /* Salta se fuori dallo schermo */
            if (x + item_width < 0 || x > ctx->logical_w) continue;

            SDL_Rect rect = {x, y, item_width, item_height};
            
            /* Colore diverso per giochi e app di sistema */
            if (lib->entries[i].type == ENTRY_GAME) {
                SDL_SetRenderDrawColor(ctx->renderer, 50, 100, 150, 255);
            } else {
                SDL_SetRenderDrawColor(ctx->renderer, 100, 50, 150, 255);
            }
            SDL_RenderFillRect(ctx->renderer, &rect);

            /* Bordo per l'elemento selezionato */
            if (i == selected_index) {
                SDL_SetRenderDrawColor(ctx->renderer, ctx->col_accent.r, ctx->col_accent.g, ctx->col_accent.b, 255);
                SDL_RenderDrawRect(ctx->renderer, &rect);
                
                /* Ingrandisci leggermente l'elemento selezionato */
                int scale = 20;
                SDL_Rect scaled_rect = {x - scale, y - scale, item_width + scale * 2, item_height + scale * 2};
                SDL_RenderDrawRect(ctx->renderer, &scaled_rect);
            }

            /* Titolo (centrato nel rettangolo) */
            draw_centered_text(ctx, ctx->font_small, lib->entries[i].title, ctx->col_text, y + item_height / 2 - 200 + (i * 0));
        }

        /* 4. Metadata Panel (sotto il carousel) */
        if (selected_index >= 0 && selected_index < lib->count) {
            const Entry* selected = &lib->entries[selected_index];
            
            /* Titolo del gioco selezionato */
            draw_centered_text(ctx, ctx->font_title, selected->title, ctx->col_text, 100);
            
            /* Descrizione */
            draw_centered_text(ctx, ctx->font_body, selected->description, ctx->col_text_sec, 180);
            
            /* Metadati (piattaforma, anno, ecc.) */
            char meta[256];
            snprintf(meta, sizeof(meta), "%s • %d • %s", 
                     selected->platform, selected->year, selected->publisher);
            draw_centered_text(ctx, ctx->font_small, meta, ctx->col_text_sec, 240);
        }
    } else {
        draw_centered_text(ctx, ctx->font_title, "Nessun gioco disponibile", ctx->col_text, 0);
    }

    /* 5. Toast (se attivo) */
    /* ... (stesso codice di ui_render) ... */

    SDL_RenderPresent(ctx->renderer);
}

void ui_cleanup(UIContext* ctx) {
    if (!ctx) return;
    if (ctx->font_title) TTF_CloseFont(ctx->font_title);
    if (ctx->font_body) TTF_CloseFont(ctx->font_body);
    if (ctx->font_small) TTF_CloseFont(ctx->font_small);
    if (ctx->renderer) SDL_DestroyRenderer(ctx->renderer);
    if (ctx->window) SDL_DestroyWindow(ctx->window);
    TTF_Quit();
    SDL_Quit();
}