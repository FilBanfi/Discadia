#include <stdio.h>
#include <stdbool.h>
#include "utils.h"
#include "ui.h"
#include "library.h"

int main(int argc, char* argv[]) {
    LOG_INFO("=== Discadia Starting ===");

    /* 1. Carica la configurazione */
    cJSON* config = utils_load_json("/etc/discadia/config.json");
    if (config) {
        LOG_INFO("Configurazione caricata.");
        cJSON_Delete(config);
    }

    /* 2. Inizializza UI */
    UIContext ctx = {0};
    if (ui_init(&ctx, NULL) != 0) {
        LOG_ERROR("Impossibile inizializzare UI.");
        return 1;
    }

    /* 3. Carica la libreria */
    Library lib;
    library_init(&lib);
    
    /* Carica giochi dalla cartella examples */
    library_load_from_path(&lib, "./examples", false);
    
    /* Aggiungi app di sistema */
    library_add_system_app(&lib, "store", "Store");
    library_add_system_app(&lib, "settings", "Settings");
    
    /* Ordina la libreria */
    library_sort(&lib);
    
    LOG_INFO("Libreria caricata: %d entry", lib.count);

    /* 4. State Machine e Main Loop */
    UIScreen current_screen = UI_SCREEN_BOOT;
    int selected_index = 0;
    Uint32 boot_start_time = SDL_GetTicks();
    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = false;
        } else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_q) {
                running = false;
            } else if (current_screen == UI_SCREEN_HOME) {
                if (event.key.keysym.sym == SDLK_LEFT && selected_index > 0) {
                    selected_index--;
                } else if (event.key.keysym.sym == SDLK_RIGHT && selected_index < lib.count - 1) {
                    selected_index++;
                }
            }
        }
        } else if (event.type == SDL_CONTROLLERBUTTONDOWN) {
            if (current_screen == UI_SCREEN_HOME) {
                if (event.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_LEFT && selected_index > 0) {
                    selected_index--;
                } else if (event.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT && selected_index < lib.count - 1) {
                    selected_index++;
                }
            }
        }
    }
}

        /* Transizione Boot -> Home */
        if (current_screen == UI_SCREEN_BOOT && SDL_GetTicks() - boot_start_time > 800) {
            current_screen = UI_SCREEN_HOME;
        }

        /* Rendering */
        if (current_screen == UI_SCREEN_HOME) {
            ui_render_home_with_library(&ctx, &lib, selected_index);
        } else {
            ui_render(&ctx, current_screen, "Discadia", NULL);
        }

        SDL_Delay(16);
    }

    /* 5. Cleanup */
    library_cleanup(&lib);
    ui_cleanup(&ctx);
    LOG_INFO("=== Discadia Terminato ===");
    
    return 0;
}