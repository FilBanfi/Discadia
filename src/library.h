#ifndef LIBRARY_H
#define LIBRARY_H

#include <stdbool.h>
#include "utils.h"

/* Struttura dati per un gioco o app */
typedef struct {
    char id[128];
    char title[256];
    char description[1024];
    char thumbnail[512];
    
    /* Dati specifici per giochi */
    char engine_id[64];
    char game_file[512];
    char game_path[1024];
    
    /* Metadati opzionali */
    int year;
    char platform[64];
    char publisher[128];
    char developer[128];
    char genre[64];
    int players;
    
    /* Flag */
    bool is_from_disc; /* true se da USB/CD, false se installato */
} Entry;

/* Lista dinamica di entry */
typedef struct {
    Entry* entries;
    int count;
    int capacity;
} Library;

void library_init(Library* lib);
void library_load_from_path(Library* lib, const char* path, bool is_from_disc);
void library_sort(Library* lib);
void library_cleanup(Library* lib);

/**
 * @brief Aggiunge un'entry alla libreria (usata per app di sistema).
 */
void library_add_entry_public(Library* lib, const Entry* entry);

#endif