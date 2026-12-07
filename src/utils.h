#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <cjson/cJSON.h>

/* 
 * Macro di logging. 
 * Usano ##__VA_ARGS__ per gestire correttamente le chiamate senza argomenti variabili in C99/C11.
 */
#define LOG_INFO(fmt, ...)  printf("[INFO] " fmt "\n", ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  fprintf(stderr, "[WARN] " fmt "\n", ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) fprintf(stderr, "[ERROR] " fmt "\n", ##__VA_ARGS__)

#ifdef DISCADIA_DEBUG
    #define LOG_DEBUG(fmt, ...) printf("[DEBUG] " fmt "\n", ##__VA_ARGS__)
#else
    #define LOG_DEBUG(fmt, ...) do {} while(0)
#endif

/**
 * @brief Legge l'intero contenuto di un file in una stringa allocata dinamicamente.
 * @param path Percorso del file.
 * @return Puntatore alla stringa (da liberare con free) o NULL in caso di errore.
 */
char* utils_read_file(const char* path);

/**
 * @brief Legge un file e lo parsifica come oggetto JSON.
 * @param path Percorso del file JSON.
 * @return Puntatore all'oggetto cJSON (da liberare con cJSON_Delete) o NULL in caso di errore.
 */
cJSON* utils_load_json(const char* path);

#endif /* UTILS_H */