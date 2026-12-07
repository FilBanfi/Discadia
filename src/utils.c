#include "utils.h"

char* utils_read_file(const char* path) {
    if (!path) {
        LOG_ERROR("utils_read_file: percorso nullo");
        return NULL;
    }

    FILE* f = fopen(path, "rb"); /* "rb" per lettura binaria, evita problemi di newline tra OS */
    if (!f) {
        LOG_WARN("utils_read_file: impossibile aprire il file '%s'", path);
        return NULL;
    }
    
    /* Ottieni la dimensione del file */
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    if (len < 0) {
        LOG_ERROR("utils_read_file: impossibile determinare la dimensione di '%s'", path);
        fclose(f);
        return NULL;
    }

    /* Alloca memoria per il contenuto + 1 per il terminatore nullo */
    char* buffer = (char*)malloc(len + 1);
    if (!buffer) {
        LOG_ERROR("utils_read_file: fallimento allocazione memoria per '%s'", path);
        fclose(f);
        return NULL;
    }
    
    /* Leggi il contenuto */
    size_t read_bytes = fread(buffer, 1, len, f);
    fclose(f);
    
    /* Garanzia di null-termination, anche se il file non termina con \0 */
    buffer[read_bytes] = '\0';
    
    return buffer;
}

cJSON* utils_load_json(const char* path) {
    if (!path) {
        LOG_ERROR("utils_load_json: percorso nullo");
        return NULL;
    }

    char* json_str = utils_read_file(path);
    if (!json_str) {
        /* utils_read_file ha già loggato il warning/errore */
        return NULL;
    }
    
    /* cJSON_Parse crea una sua copia interna della stringa */
    cJSON* json = cJSON_Parse(json_str);
    
    /* Liberiamo immediatamente la stringa grezza per evitare memory leak */
    free(json_str);
    
    if (!json) {
        LOG_ERROR("utils_load_json: parsing JSON fallito per '%s'", path);
        return NULL;
    }
    
    return json;
}