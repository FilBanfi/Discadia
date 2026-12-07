#include "ui.h"
#include "library.h"
#include <time.h>
#include <math.h>

/* Helper per interpolazione lineare */
static float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

/* Helper per disegnare testo centrato */
static void draw_centered_text(UIContext* ctx, TTF_Font* font, const char* text, SDL_Color color, int x, int y) {
    if (!font || !text) return;
    
    SDL_Surface* surf = TTF_RenderText_Blended(font, text, color);
    if (!surf) return;
    
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ctx->renderer, surf);
    if (tex) {
        SDL_Rect dst = {x - surf->w / 2, y - surf->h / 2, surf->w, surf->h};
        SDL_RenderCopy(ctx->renderer, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

int ui_init(UIContext* ctx, const cJSON* theme_json) {
    if (!ctx) return -1;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) < 0) {
        LOG_ERROR("SDL_Init failed: %s", SDL_GetError());
        return -1;
    }
    if (TTF_Init() < 0) {
        LOG_ERROR("TTF_Init failed: %s", TTF_GetError());
        return -1;
    }

    ctx->window = SDL_CreateWindow("Discadia", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                                   0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_BORDERLESS);
    if (!ctx->window) {
        LOG_ERROR("Window creation failed: %s", SDL_GetError());
        return -1;
    }

    ctx->renderer = SDL_CreateRenderer(ctx->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ctx->renderer) {
        LOG_ERROR("Renderer creation failed: %s", SDL_GetError());
        return -1;
    }

    ctx->logical_w = 1920;
    ctx->logical_h = 1080;
    SDL_RenderSetLogicalSize(ctx->renderer, ctx->logical_w, ctx->logical_h);

    const char* font_path_title = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";
    const char* font_path_body  = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    
    ctx->font_title = TTF_OpenFont(font_path_title, 64);
    ctx->font_body  = TTF_OpenFont(font_path_body, 32);
    ctx->font_small = TTF_OpenFont(font_path_body, 24);

    ctx->col_bg = (SDL_Color){26, 26, 46, 255};
    ctx->col_text = (SDL_Color){255, 255, 255, 255};
    ctx->col_text_sec = (SDL_Color){160, 160, 160, 255};
    ctx->col_accent = (SDL_Color){245, 166, 35, 255};

    /* Inizializza variabili carousel */
    ctx->carousel_offset = 0.0f;
    ctx->carousel_target_offset = 0.0f;

    ctx->toast.expire_time = 0;

    /* Apri il primo controller disponibile */
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            ctx->controller = SDL_GameControllerOpen(i);
            if (ctx->controller) {
                LOG_INFO("Controller connesso: %s", SDL_GameControllerName(ctx->controller));
                break;
            }
        }
    }

    return 0;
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
    draw_centered_text(ctx, ctx->font_small, time_str, ctx->col_text_sec, ctx->logical_w - 150, 40);

    /* 3. Carousel con animazioni fluide */
    if (lib->count > 0) {
        int item_width = 200;
        int item_height = 280;
        int spacing = 60;
        int center_x = ctx->logical_w / 2;
        int center_y = ctx->logical_h / 2 - 50;

        /* Aggiorna l'offset target in base alla selezione */
        ctx->carousel_target_offset = (float)selected_index * (item_width + spacing);

        /* Interpola l'offset attuale verso il target (animazione fluida) */
        ctx->carousel_offset = lerp(ctx->carousel_offset, ctx->carousel_target_offset, 0.15f);

        for (int i = 0; i < lib->count; i++) {
            float x = center_x - ctx->carousel_offset + (i * (item_width + spacing)) - item_width / 2;
            int y = center_y - item_height / 2;

            /* Salta se fuori dallo schermo */
            if (x + item_width < -100 || x > ctx->logical_w + 100) continue;

            /* Calcola la distanza dal centro per effetti di scala */
            float distance_from_center = fabsf(x + item_width / 2 - center_x);
            float scale = 1.0f - (distance_from_center / 800.0f) * 0.3f;
            if (scale < 0.7f) scale = 0.7f;

            int scaled_width = (int)(item_width * scale);
            int scaled_height = (int)(item_height * scale);
            int scaled_x = (int)(x + (item_width - scaled_width) / 2);
            int scaled_y = (int)(y + (item_height - scaled_height) / 2);

            SDL_Rect rect = {scaled_x, scaled_y, scaled_width, scaled_height};
            
            /* Colore con gradiente basato sulla distanza */
            Uint8 r = 50 + (Uint8)(150 * (1.0f - scale));
            Uint8 g = 100 + (Uint8)(100 * (1.0f - scale));
            Uint8 b = 150 + (Uint8)(100 * (1.0f - scale));
            SDL_SetRenderDrawColor(ctx->renderer, r, g, b, 255);
            SDL_RenderFillRect(ctx->renderer, &rect);

            /* Bordo per l'elemento selezionato */
            if (i == selected_index) {
                SDL_SetRenderDrawColor(ctx->renderer, ctx->col_accent.r, ctx->col_accent.g, ctx->col_accent.b, 255);
                SDL_Rect border = {scaled_x - 5, scaled_y - 5, scaled_width + 10, scaled_height + 10};
                SDL_RenderDrawRect(ctx->renderer, &border);
                SDL_RenderDrawRect(ctx->renderer, &border); /* Doppio bordo */
            }

            /* Titolo (solo se visibile) */
            if (scale > 0.85f) {
                draw_centered_text(ctx, ctx->font_small, lib->entries[i].title, ctx->col_text, 
                                   scaled_x + scaled_width / 2, scaled_y + scaled_height + 30);
            }
        }

        /* 4. Metadata Panel (sotto il carousel) */
        if (selected_index >= 0 && selected_index < lib->count) {
            const Entry* selected = &lib->entries[selected_index];
            
            draw_centered_text(ctx, ctx->font_title, selected->title, ctx->col_text, 
                               ctx->logical_w / 2, ctx->logical_h - 200);
            
            draw_centered_text(ctx, ctx->font_body, selected->description, ctx->col_text_sec, 
                               ctx->logical_w / 2, ctx->logical_h - 130);
            
            char meta[256];
            snprintf(meta, sizeof(meta), "%s • %d • %s", 
                     selected->platform, selected->year, selected->publisher);
            draw_centered_text(ctx, ctx->font_small, meta, ctx->col_text_sec, 
                               ctx->logical_w / 2, ctx->logical_h - 80);
        }
    } else {
        draw_centered_text(ctx, ctx->font_title, "Nessun gioco disponibile", ctx->col_text, 
                           ctx->logical_w / 2, ctx->logical_h / 2);
    }

    SDL_RenderPresent(ctx->renderer);
}