#include "ui.h"
#include <time.h>
#include <math.h>

/* Interpolazione lineare per animazioni fluide */
static float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

/* Disegna testo centrato sulle coordinate x, y */
static void draw_centered_text(UIContext* ctx, TTF_Font* font, const char* text, 
                               SDL_Color color, int x, int y) {
    if (!font || !text || !ctx->renderer) return;
    
    SDL_Surface* surf = TTF_RenderText_Blended(font, text, color);
    if (!surf) return;
    
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ctx->renderer, surf);
    if (tex) {
        SDL_Rect dst = { x - surf->w / 2, y - surf->h / 2, surf->w, surf->h };
        SDL_RenderCopy(ctx->renderer, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

/* Disegna un toast in basso */
static void draw_toast(UIContext* ctx) {
    if (ctx->toast.expire_time == 0) return;
    if (SDL_GetTicks() > ctx->toast.expire_time) {
        ctx->toast.expire_time = 0;
        return;
    }
    
    int tw = ctx->logical_w;
    int th = ctx->logical_h;
    SDL_Rect rect = { 40, th - 100, tw - 80, 70 };
    
    SDL_Color bg = ctx->toast.is_error 
        ? (SDL_Color){180, 50, 50, 220} 
        : (SDL_Color){50, 150, 50, 220};
    
    SDL_SetRenderDrawColor(ctx->renderer, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderFillRect(ctx->renderer, &rect);
    
    SDL_SetRenderDrawColor(ctx->renderer, ctx->col_accent.r, ctx->col_accent.g, ctx->col_accent.b, 255);
    SDL_RenderDrawRect(ctx->renderer, &rect);
    
    draw_centered_text(ctx, ctx->font_small, ctx->toast.message, ctx->col_text, tw / 2, th - 65);
}

int ui_init(UIContext* ctx, const cJSON* theme_json) {
    if (!ctx) return -1;
    (void)theme_json; /* Per ora non usato, lo useremo quando implementiamo i temi */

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

    ctx->renderer = SDL_CreateRenderer(ctx->window, -1, 
                                       SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ctx->renderer) {
        LOG_ERROR("Renderer creation failed: %s", SDL_GetError());
        return -1;
    }

    /* Risoluzione logica: mantiene aspect ratio su qualsiasi schermo */
    ctx->logical_w = 1920;
    ctx->logical_h = 1080;
    SDL_RenderSetLogicalSize(ctx->renderer, ctx->logical_w, ctx->logical_h);

    /* Font con fallback */
    const char* fp_title = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";
    const char* fp_body  = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    
    ctx->font_title = TTF_OpenFont(fp_title, 64);
    ctx->font_body  = TTF_OpenFont(fp_body, 32);
    ctx->font_small = TTF_OpenFont(fp_body, 24);
    
    if (!ctx->font_title || !ctx->font_body) {
        LOG_WARN("Font di sistema non trovati, UI potrebbe essere vuota");
    }

    /* Colori default */
    ctx->col_bg       = (SDL_Color){26, 26, 46, 255};
    ctx->col_text     = (SDL_Color){255, 255, 255, 255};
    ctx->col_text_sec = (SDL_Color){160, 160, 160, 255};
    ctx->col_accent   = (SDL_Color){245, 166, 35, 255};

    ctx->carousel_offset = 0.0f;
    ctx->carousel_target_offset = 0.0f;
    ctx->toast.expire_time = 0;
    ctx->joystick = NULL;

    if (SDL_NumJoysticks() > 0) {
        ctx->joystick = SDL_JoystickOpen(0);
        if (ctx->joystick) {
            LOG_INFO("Joystick aperto: %s (assi: %d, bottoni: %d)",
                     SDL_JoystickName(0),
                     SDL_JoystickNumAxes(ctx->joystick),
                     SDL_JoystickNumButtons(ctx->joystick));
        } else {
            LOG_WARN("Impossibile aprire il joystick: %s", SDL_GetError());
        }
    } else {
        LOG_INFO("Nessun joystick rilevato");
    }

    return 0;
}

void ui_show_toast(UIContext* ctx, const char* msg, bool is_error, int duration_ms) {
    if (!ctx || !msg) return;
    strncpy(ctx->toast.message, msg, sizeof(ctx->toast.message) - 1);
    ctx->toast.message[sizeof(ctx->toast.message) - 1] = '\0';
    ctx->toast.is_error = is_error;
    ctx->toast.expire_time = SDL_GetTicks() + duration_ms;
}

void ui_render(UIContext* ctx, UIScreen screen, const char* param1, const char* param2) {
    if (!ctx || !ctx->renderer) return;

    SDL_SetRenderDrawColor(ctx->renderer, ctx->col_bg.r, ctx->col_bg.g, ctx->col_bg.b, ctx->col_bg.a);
    SDL_RenderClear(ctx->renderer);

    switch (screen) {
        case UI_SCREEN_BOOT:
            draw_centered_text(ctx, ctx->font_title, 
                               param1 ? param1 : "Loading...", ctx->col_text, 
                               ctx->logical_w / 2, ctx->logical_h / 2);
            break;

        case UI_SCREEN_LAUNCHING:
            draw_centered_text(ctx, ctx->font_title, "Launching...", ctx->col_text, 
                               ctx->logical_w / 2, ctx->logical_h / 2 - 40);
            if (param1) {
                draw_centered_text(ctx, ctx->font_body, param1, ctx->col_accent, 
                                   ctx->logical_w / 2, ctx->logical_h / 2 + 40);
            }
            break;

        case UI_SCREEN_HOME:
        case UI_SCREEN_SETTINGS:
        case UI_SCREEN_STORE:
        case UI_SCREEN_EMPTY:
            draw_centered_text(ctx, ctx->font_title, "Discadia", ctx->col_text, 
                               ctx->logical_w / 2, ctx->logical_h / 2 - 40);
            if (param2) {
                draw_centered_text(ctx, ctx->font_body, param2, ctx->col_text_sec, 
                                   ctx->logical_w / 2, ctx->logical_h / 2 + 40);
            }
            break;
    }

    draw_toast(ctx);
    SDL_RenderPresent(ctx->renderer);
}

void ui_render_home_with_library(UIContext* ctx, const Library* lib, int selected_index) {
    if (!ctx || !ctx->renderer || !lib) return;

    SDL_SetRenderDrawColor(ctx->renderer, ctx->col_bg.r, ctx->col_bg.g, ctx->col_bg.b, ctx->col_bg.a);
    SDL_RenderClear(ctx->renderer);

    /* Top Bar: Data e ora a destra, titolo a sinistra */
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%H:%M  |  %d/%m/%Y", t);
    draw_centered_text(ctx, ctx->font_small, time_str, ctx->col_text_sec, 
                       ctx->logical_w - 180, 50);
    draw_centered_text(ctx, ctx->font_small, "DISCADIA", ctx->col_accent, 150, 50);

    if (lib->count == 0) {
        draw_centered_text(ctx, ctx->font_title, "Nessun gioco disponibile", ctx->col_text, 
                           ctx->logical_w / 2, ctx->logical_h / 2);
        draw_toast(ctx);
        SDL_RenderPresent(ctx->renderer);
        return;
    }

    /* Carousel */
    int item_width  = 220;
    int item_height = 300;
    int spacing     = 60;
    int center_x    = ctx->logical_w / 2;
    int center_y    = ctx->logical_h / 2 - 20;

    /* Target offset: l'elemento selezionato deve finire al centro */
    ctx->carousel_target_offset = (float)selected_index * (item_width + spacing);
    ctx->carousel_offset = lerp(ctx->carousel_offset, ctx->carousel_target_offset, 0.18f);

    for (int i = 0; i < lib->count; i++) {
        float base_x = (float)(center_x - item_width / 2) 
                       - ctx->carousel_offset 
                       + (float)(i * (item_width + spacing));
        int y = center_y - item_height / 2;

        /* Culling: salta elementi fuori schermo */
        if (base_x + item_width < -50 || base_x > ctx->logical_w + 50) continue;

        /* Scala basata sulla distanza dal centro (effetto "cover flow" leggero) */
        float dist = fabsf(base_x + item_width / 2.0f - (float)center_x);
        float scale = 1.0f - (dist / 900.0f) * 0.35f;
        if (scale < 0.65f) scale = 0.65f;

        int sw = (int)(item_width * scale);
        int sh = (int)(item_height * scale);
        int sx = (int)(base_x + (item_width - sw) / 2);
        int sy = (int)(y + (item_height - sh) / 2);

        SDL_Rect rect = { sx, sy, sw, sh };

        /* Colore base: più scuro per gli elementi lontani, più chiaro per il selezionato */
        Uint8 brightness = (Uint8)(80 + 175 * scale);
        SDL_SetRenderDrawColor(ctx->renderer, brightness / 2, brightness / 3, brightness, 255);
        SDL_RenderFillRect(ctx->renderer, &rect);

        /* Bordo selezionato */
        if (i == selected_index) {
            SDL_SetRenderDrawColor(ctx->renderer, ctx->col_accent.r, ctx->col_accent.g, 
                                   ctx->col_accent.b, 255);
            SDL_Rect border = { sx - 4, sy - 4, sw + 8, sh + 8 };
            SDL_RenderDrawRect(ctx->renderer, &border);
        }

        /* Titolo sotto l'elemento (solo se abbastanza grande) */
        if (scale > 0.8f) {
            draw_centered_text(ctx, ctx->font_small, lib->entries[i].title, ctx->col_text, 
                               sx + sw / 2, sy + sh + 25);
        }
    }

    /* Metadata panel in basso */
    if (selected_index >= 0 && selected_index < lib->count) {
        const Entry* sel = &lib->entries[selected_index];
        
        draw_centered_text(ctx, ctx->font_title, sel->title, ctx->col_text, 
                           ctx->logical_w / 2, ctx->logical_h - 180);
        
        if (sel->description[0] != '\0') {
            draw_centered_text(ctx, ctx->font_body, sel->description, ctx->col_text_sec, 
                               ctx->logical_w / 2, ctx->logical_h - 110);
        }
        
        char meta[256];
        snprintf(meta, sizeof(meta), "%s%s%s%s%s", 
                 sel->platform, 
                 sel->year > 0 ? " • " : "",
                 sel->year > 0 ? "" : "",
                 sel->publisher[0] != '\0' ? " • " : "",
                 sel->publisher);
        /* Semplifichiamo: mostriamo platform e year se presenti */
        if (sel->year > 0 && sel->platform[0] != '\0') {
            snprintf(meta, sizeof(meta), "%s • %d", sel->platform, sel->year);
        } else if (sel->year > 0) {
            snprintf(meta, sizeof(meta), "%d", sel->year);
        } else if (sel->platform[0] != '\0') {
            snprintf(meta, sizeof(meta), "%s", sel->platform);
        } else {
            meta[0] = '\0';
        }
        
        if (meta[0] != '\0') {
            draw_centered_text(ctx, ctx->font_small, meta, ctx->col_text_sec, 
                               ctx->logical_w / 2, ctx->logical_h - 60);
        }
    }

    draw_toast(ctx);
    SDL_RenderPresent(ctx->renderer);
}

void ui_cleanup(UIContext* ctx) {
    if (!ctx) return;
    if (ctx->joystick) SDL_JoystickClose(ctx->joystick);
    if (ctx->font_title) TTF_CloseFont(ctx->font_title);
    if (ctx->font_body)  TTF_CloseFont(ctx->font_body);
    if (ctx->font_small) TTF_CloseFont(ctx->font_small);
    if (ctx->renderer)   SDL_DestroyRenderer(ctx->renderer);
    if (ctx->window)     SDL_DestroyWindow(ctx->window);
    TTF_Quit();
    SDL_Quit();
}

int ui_poll_joystick(UIContext* ctx) {
    if (!ctx || !ctx->joystick) return 0;
    
    /* Dead zone per assi economici (±8000 su range -32768..32767) */
    const int DEAD_ZONE = 8000;
    
    /* Controlla eventi pendenti del joystick */
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_JOYAXISMOTION) {
            if (e.jaxis.axis == 0) {  /* Axis0 = sinistra/destra */
                if (e.jaxis.value < -DEAD_ZONE) return 1;   /* sinistra */
                if (e.jaxis.value >  DEAD_ZONE) return 2;   /* destra */
            } else if (e.jaxis.axis == 1) {  /* Axis1 = su/giù */
                if (e.jaxis.value < -DEAD_ZONE) return 3;   /* su */
                if (e.jaxis.value >  DEAD_ZONE) return 4;   /* giù */
            }
        } else if (e.type == SDL_JOYBUTTONDOWN) {
            switch (e.jbutton.button) {
                case 1:  return 11;  /* B1 = X = indietro */
                case 2:  return 10;  /* B2 = A = conferma */
                case 8:  return 13;  /* B8 = Select = esci */
                case 9:  return 12;  /* B9 = Start = menu */
                default: break;
            }
        }
    }
    return 0;  /* Nessun input */
}