#ifndef LIBRARY_H
#define LIBRARY_H

#include <stdbool.h>
#include "utils.h"

/* Tipi di entry */
typedef enum {
    ENTRY_GAME,        // Gioco da emulatore
    ENTRY_SYSTEM_APP   // App di sistema (Store, Settings)
} EntryType;

/* Struttura dati per un gioco o app */
typedef struct {
    char id[128];
    char title[256];
    char description[1024];
    char thumbnail[512];
    EntryType type;
    
    /* Dati specifici per giochi */
    char engine_id[64];
    char game_file[512];
    char game_path[1024]; /* Percorso assoluto al file di gioco */
    
    /* Metadati opzionali */
    int year;
    char platform[64];
    char publisher[128];
    char developer[128];
    char genre[64];
    int players;
    
    /* Flag */
    bool is_from_disc; /* true se da USB/CD */
} Entry;

/* Lista dinamica di entry */
typedef struct {
    Entry* entries;
    int count;
    int capacity;
} Library;

/**
 * @brief Inizializza una libreria vuota.
 */
void library_init(Library* lib);

/**
 * @brief Carica i giochi da una cartella (cerca metadata.json ricorsivamente).
 * @param lib Libreria da popolare.
 * @param path Percorso della cartella da scansionare.
 * @param is_from_disc true se la cartella è un supporto rimovibile (USB/CD).
 */
void library_load_from_path(Library* lib, const char* path, bool is_from_disc);

/**
 * @brief Aggiunge un'app di sistema alla libreria.
 */
void library_add_system_app(Library* lib, const char* id, const char* title);

/**
 * @brief Ordina la libreria: prima i giochi (alfabetico), poi le app (alfabetico).
 */
void library_sort(Library* lib);

/**
 * @brief Libera tutte le risorse della libreria.
 */
void library_cleanup(Library* lib);

#endif /* LIBRARY_H */