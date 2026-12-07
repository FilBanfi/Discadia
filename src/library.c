#include "library.h"
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

void library_init(Library* lib) {
    if (!lib) return;
    lib->entries = NULL;
    lib->count = 0;
    lib->capacity = 0;
}

static void library_add_entry(Library* lib, const Entry* entry) {
    if (!lib || !entry) return;
    
    if (lib->count >= lib->capacity) {
        int new_capacity = lib->capacity == 0 ? 10 : lib->capacity * 2;
        Entry* new_entries = realloc(lib->entries, new_capacity * sizeof(Entry));
        if (!new_entries) {
            LOG_ERROR("library_add_entry: fallimento allocazione memoria");
            return;
        }
        lib->entries = new_entries;
        lib->capacity = new_capacity;
    }
    
    lib->entries[lib->count++] = *entry;
}

void library_load_from_path(Library* lib, const char* path, bool is_from_disc) {
    if (!lib || !path) return;
    
    DIR* dir = opendir(path);
    if (!dir) {
        LOG_WARN("library_load_from_path: impossibile aprire '%s'", path);
        return;
    }
    
    struct dirent* ent;
    while ((ent = readdir(dir)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        
        char full_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, ent->d_name);
        
        struct stat st;
        if (stat(full_path, &st) == 0 && S_ISDIR(st.st_mode)) {
            char metadata_path[1024];
            snprintf(metadata_path, sizeof(metadata_path), "%s/metadata.json", full_path);
            
            cJSON* json = utils_load_json(metadata_path);
            if (json) {
                Entry entry = {0};
                entry.is_from_disc = is_from_disc;
                
                cJSON* item;
                if ((item = cJSON_GetObjectItem(json, "id")) && cJSON_IsString(item))
                    strncpy(entry.id, item->valuestring, sizeof(entry.id) - 1);
                if ((item = cJSON_GetObjectItem(json, "title")) && cJSON_IsString(item))
                    strncpy(entry.title, item->valuestring, sizeof(entry.title) - 1);
                if ((item = cJSON_GetObjectItem(json, "description")) && cJSON_IsString(item))
                    strncpy(entry.description, item->valuestring, sizeof(entry.description) - 1);
                if ((item = cJSON_GetObjectItem(json, "engine")) && cJSON_IsString(item))
                    strncpy(entry.engine_id, item->valuestring, sizeof(entry.engine_id) - 1);
                if ((item = cJSON_GetObjectItem(json, "game_file")) && cJSON_IsString(item)) {
                    strncpy(entry.game_file, item->valuestring, sizeof(entry.game_file) - 1);
                    snprintf(entry.game_path, sizeof(entry.game_path), "%s/%s", full_path, entry.game_file);
                }
                if ((item = cJSON_GetObjectItem(json, "year")) && cJSON_IsNumber(item))
                    entry.year = item->valueint;
                if ((item = cJSON_GetObjectItem(json, "platform")) && cJSON_IsString(item))
                    strncpy(entry.platform, item->valuestring, sizeof(entry.platform) - 1);
                if ((item = cJSON_GetObjectItem(json, "publisher")) && cJSON_IsString(item))
                    strncpy(entry.publisher, item->valuestring, sizeof(entry.publisher) - 1);
                
                library_add_entry(lib, &entry);
                LOG_INFO("Entry caricata: %s (%s)", entry.title, entry.id);
                
                cJSON_Delete(json);
            }
        }
    }
    
    closedir(dir);
}

/* Ordinamento: prima i dischi (alfabetico), poi installati (alfabetico) */
static int compare_entries(const void* a, const void* b) {
    const Entry* ea = (const Entry*)a;
    const Entry* eb = (const Entry*)b;
    
    /* Prima i dischi, poi gli installati */
    if (ea->is_from_disc != eb->is_from_disc) {
        return ea->is_from_disc ? -1 : 1;
    }
    
    /* All'interno dello stesso gruppo, ordine alfabetico */
    return strcmp(ea->title, eb->title);
}

void library_add_entry_public(Library* lib, const Entry* entry) {
    if (!lib || !entry) return;
    
    if (lib->count >= lib->capacity) {
        int new_capacity = lib->capacity == 0 ? 10 : lib->capacity * 2;
        Entry* new_entries = realloc(lib->entries, new_capacity * sizeof(Entry));
        if (!new_entries) {
            LOG_ERROR("library_add_entry_public: fallimento allocazione");
            return;
        }
        lib->entries = new_entries;
        lib->capacity = new_capacity;
    }
    
    lib->entries[lib->count++] = *entry;
}

void library_sort(Library* lib) {
    if (!lib || !lib->entries || lib->count == 0) return;
    qsort(lib->entries, lib->count, sizeof(Entry), compare_entries);
}

void library_cleanup(Library* lib) {
    if (!lib) return;
    if (lib->entries) {
        free(lib->entries);
        lib->entries = NULL;
    }
    lib->count = 0;
    lib->capacity = 0;
}