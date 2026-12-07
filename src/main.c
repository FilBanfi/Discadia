#include <stdio.h>
#include <stdbool.h>
#include <SDL.h>
#include "utils.h"
#include "ui.h"
#include "library.h"

int main(int argc, char* argv[]) {
    /* Evita warning su argc/argv non usati (potrebbero servire in futuro) */
    (void)argc;
    (void)argv;

    LOG_INFO("=== Discadia Starting ===");

    /* 1. Carica la configurazione (graceful fallback) */
    cJSON* config = utils_load_json("/etc/discadia/config.json");
    if (config) {
        LOG_INFO("Configurazione caricata.");
        cJSON_Delete(config);
    } else {
        LOG_WARN("Nessun config.json trovato, uso i default.");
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

    /* Scansione cartelle giochi */
    library_load_from_path(&lib, "./examples", false);
    library_load_from_path(&lib, "/media/usb", true);

    /* App di sistema (aggiunte come entry normali) */
    Entry store_entry = {0};
    strncpy(store_entry.id, "store", sizeof(store_entry.id) - 1);
    strncpy(store_entry.title, "Store", sizeof(store_entry.title) - 1);
    strncpy(store_entry.description, "Scarica temi, lingue e app", sizeof(store_entry.description) - 1);
    library_add_entry_public(&lib, &store_entry);

    Entry settings_entry = {0};
    strncpy(settings_entry.id, "settings", sizeof(settings_entry.id) - 1);
    strncpy(settings_entry.title, "Settings", sizeof(settings_entry.title) - 1);
    strncpy(settings_entry.description, "Configura tema, lingua e sistema", sizeof(settings_entry.description) - 1);
    library_add_entry_public(&lib, &settings_entry);

    library_sort(&lib);
    LOG_INFO("Libreria caricata: %d entry", lib.count);

    /* 4. State machine e main loop */
    UIScreen current_screen = UI_SCREEN_BOOT;
    int selected_index = 0;
    Uint32 boot_start_time = SDL_GetTicks();
    Uint32 last_nav_time = 0;  /* Anti-scroll-veloce */
    bool running = true;
    SDL_Event event;

    LOG_INFO("Main loop avviato. ESC/Q per uscire, frecce/D-Pad per navigare.");

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_q) {
                    running = false;
                } else if (current_screen == UI_SCREEN_HOME) {
                    Uint32 now = SDL_GetTicks();
                    if (now - last_nav_time < 150) break;  /* Debounce 150ms */
                    if (event.key.keysym.sym == SDLK_LEFT && selected_index > 0) {
                        selected_index--;
                        last_nav_time = now;
                    } else if (event.key.keysym.sym == SDLK_RIGHT && selected_index < lib.count - 1) {
                        selected_index++;
                        last_nav_time = now;
                    }
                }
            } else if (event.type == SDL_CONTROLLERBUTTONDOWN) {
                if (current_screen == UI_SCREEN_HOME) {
                    Uint32 now = SDL_GetTicks();
                    if (now - last_nav_time < 200) break;  /* Debounce 200ms per controller */
                    if (event.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_LEFT && selected_index > 0) {
                        selected_index--;
                        last_nav_time = now;
                    } else if (event.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_RIGHT && selected_index < lib.count - 1) {
                        selected_index++;
                        last_nav_time = now;
                    }
                }
            }
        }

        /* Transizione Boot -> Home (aspetta che la libreria sia pronta) */
        if (current_screen == UI_SCREEN_BOOT && SDL_GetTicks() - boot_start_time > 800) {
            current_screen = UI_SCREEN_HOME;
            LOG_INFO("Transizione a HOME");
        }

        /* Rendering */
        if (current_screen == UI_SCREEN_HOME) {
            ui_render_home_with_library(&ctx, &lib, selected_index);
        } else {
            ui_render(&ctx, current_screen, "Discadia", NULL);
        }

        SDL_Delay(16);  /* ~60fps cap */
    }

    /* 5. Cleanup */
    LOG_INFO("Chiusura in corso...");
    library_cleanup(&lib);
    ui_cleanup(&ctx);
    LOG_INFO("=== Discadia Terminato ===");

    return 0;
}