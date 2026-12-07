#include <stdio.h>
#include <stdbool.h>
#include "utils.h"
#include "ui.h"

int main(int argc, char* argv[]) {
    LOG_INFO("=== Discadia Starting ===");

    /* 1. Carica la configurazione (Graceful Fallback) */
    cJSON* config = utils_load_json("/etc/discadia/config.json");
    if (config) {
        LOG_INFO("Configurazione caricata con successo.");
        // Qui in futuro leggeremo tema e lingua
        cJSON_Delete(config);
    } else {
        LOG_WARN("Nessun file di configurazione trovato. Uso i default.");
    }

    /* 2. Inizializza il contesto UI */
    UIContext ctx = {0};
    if (ui_init(&ctx, NULL) != 0) { // NULL per ora, useremo il tema default
        LOG_ERROR("Impossibile inizializzare l'interfaccia grafica. Uscita.");
        return 1;
    }

    /* 3. State Machine e Main Loop */
    UIScreen current_screen = UI_SCREEN_BOOT;
    Uint32 boot_start_time = SDL_GetTicks();
    bool running = true;
    SDL_Event event;

    LOG_INFO("Main loop avviato. Premi ESC o Q per uscire.");

    while (running) {
        /* Gestione Eventi */
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_q) {
                    running = false;
                }
            }
        }

        /* Logica di Stato (State Machine) */
        if (current_screen == UI_SCREEN_BOOT) {
            // Transizione alla Home dopo 800ms (abbastanza per vedere il logo, abbastanza veloce da non sembrare un caricamento)
            if (SDL_GetTicks() - boot_start_time > 800) {
                current_screen = UI_SCREEN_HOME;
                LOG_INFO("Transizione a UI_SCREEN_HOME");
            }
        }

        /* Rendering */
        /* param1 = Titolo principale, param2 = Sottotitolo o info aggiuntive */
        ui_render(&ctx, current_screen, "Discadia", "FilBanfi Edition");

        /* Yield per mantenere il loop stabile e la CPU bassa (il VSYNC fa già il grosso del lavoro) */
        SDL_Delay(16); 
    }

    /* 4. Cleanup Ordinato */
    LOG_INFO("Chiusura in corso...");
    ui_cleanup(&ctx);
    LOG_INFO("=== Discadia Terminato ===");
    
    return 0;
}