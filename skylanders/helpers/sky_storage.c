#include "sky_storage.h"
#include "sky_names.h" // CHANGED

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SKY_MIGRATE_MAX (512) // CHANGED: so viele alte Dateien zieht der Umzug auf einmal um

#define TAG "SkyStorage"

// CHANGED: Dateipfad aus dem Katalog: Figuren/<Spiel>/<Name>.sky, sonst Eingelesen/Unbekannt - <ID>-<VARIANTE>.sky
void sky_storage_path(FuriString* out, uint16_t id, uint16_t variant) {
    const SkyCatalogEntry* entry = sky_catalog_find(id, variant);
    char name[SKY_NAMES_FILE_MAX];

    if(entry) {
        char folder[SKY_NAMES_FOLDER_MAX];
        sky_names_game_folder(entry->game, folder, sizeof(folder));
        sky_names_entry_name(entry, name, sizeof(name));
        furi_string_printf(out, SKY_FIGURES_FOLDER "/%s/%s" SKY_FILE_EXT, folder, name);
    } else {
        sky_names_unknown_name(id, variant, name, sizeof(name));
        furi_string_printf(out, SKY_SCANNED_FOLDER "/%s" SKY_FILE_EXT, name);
    }
}

static void sky_storage_make_parent(Storage* storage, const FuriString* path) {
    size_t slash = furi_string_search_rchar(path, '/');
    if(slash == FURI_STRING_FAILURE) return;
    FuriString* dir = furi_string_alloc_set(path);
    furi_string_left(dir, slash);
    storage_common_mkdir(storage, furi_string_get_cstr(dir));
    furi_string_free(dir);
}

// CHANGED: Dateien aus dem alten Ordner "figures" in die neue Ordnung verschieben.
static void sky_storage_migrate_legacy(Storage* storage) {
    uint32_t* keys = malloc(SKY_MIGRATE_MAX * sizeof(uint32_t));
    uint16_t count = 0;

    File* dir = storage_file_alloc(storage);
    if(storage_dir_open(dir, SKY_LEGACY_FOLDER)) {
        FileInfo info;
        char name[SKY_NAMES_FILE_MAX];
        while(storage_dir_read(dir, &info, name, sizeof(name))) {
            if(info.flags & FSF_DIRECTORY) continue;
            unsigned int id = 0;
            unsigned int variant = 0;
            if(sscanf(name, "%04X_%04X", &id, &variant) == 2 && count < SKY_MIGRATE_MAX) {
                keys[count++] = ((uint32_t)id << 16) | (uint32_t)(variant & 0xFFFF);
            }
        }
    }
    storage_dir_close(dir);
    storage_file_free(dir);

    FuriString* old_path = furi_string_alloc();
    FuriString* new_path = furi_string_alloc();
    for(uint16_t i = 0; i < count; i++) {
        uint16_t id = keys[i] >> 16;
        uint16_t variant = keys[i] & 0xFFFF;
        furi_string_printf(old_path, SKY_LEGACY_FOLDER "/%04X_%04X" SKY_FILE_EXT, id, variant);
        sky_storage_path(new_path, id, variant);
        if(storage_file_exists(storage, furi_string_get_cstr(new_path))) continue;
        sky_storage_make_parent(storage, new_path);
        storage_common_rename(
            storage, furi_string_get_cstr(old_path), furi_string_get_cstr(new_path));
    }
    furi_string_free(old_path);
    furi_string_free(new_path);
    free(keys);

    // Bleibt nur stehen, wenn noch etwas darin liegt (dann nichts löschen).
    storage_common_remove(storage, SKY_LEGACY_FOLDER);
}

void sky_storage_init(Storage* storage) {
    storage_common_mkdir(storage, SKY_APP_FOLDER);
    storage_common_mkdir(storage, SKY_FIGURES_FOLDER);
    storage_common_mkdir(storage, SKY_SCANNED_FOLDER);
    storage_common_mkdir(storage, SKY_EXPORT_FOLDER);
    storage_common_mkdir(storage, SKY_IMPORT_FOLDER);
    storage_common_mkdir(storage, SKY_INDEX_FOLDER);
    storage_common_mkdir(storage, SKY_INDEX_FOLDER "/Figuren");
    storage_common_mkdir(storage, SKY_INDEX_FOLDER "/Eingelesen");
    sky_storage_migrate_legacy(storage);
}

bool sky_storage_exists(Storage* storage, uint16_t id, uint16_t variant) {
    FuriString* path = furi_string_alloc();
    sky_storage_path(path, id, variant);
    bool exists = storage_file_exists(storage, furi_string_get_cstr(path));
    furi_string_free(path);
    return exists;
}

bool sky_storage_load(Storage* storage, uint16_t id, uint16_t variant, SkyFigure* fig) {
    FuriString* path = furi_string_alloc();
    sky_storage_path(path, id, variant);

    bool loaded = false;
    File* file = storage_file_alloc(storage);

    if(storage_file_open(file, furi_string_get_cstr(path), FSAM_READ, FSOM_OPEN_EXISTING)) {
        uint16_t read = storage_file_read(file, fig->data, SKY_FIGURE_SIZE);
        loaded = (read == SKY_FIGURE_SIZE);
        if(!loaded) {
            FURI_LOG_W(TAG, "Short read on %s (%u bytes)", furi_string_get_cstr(path), read);
        }
    }

    storage_file_close(file);
    storage_file_free(file);
    furi_string_free(path);

    if(loaded) {
        sky_figure_populate_sector_trailers(fig);
        sky_figure_populate_keys(fig);
    }

    return loaded;
}

bool sky_storage_save(Storage* storage, uint16_t id, uint16_t variant, const SkyFigure* fig) {
    FuriString* path = furi_string_alloc();
    sky_storage_path(path, id, variant);
    sky_storage_make_parent(storage, path); // CHANGED: Spielordner bei Bedarf anlegen

    bool saved = false;
    File* file = storage_file_alloc(storage);

    if(storage_file_open(file, furi_string_get_cstr(path), FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        uint16_t written = storage_file_write(file, fig->data, SKY_FIGURE_SIZE);
        saved = (written == SKY_FIGURE_SIZE);
    }

    if(!saved) {
        FURI_LOG_E(TAG, "Failed to save %s", furi_string_get_cstr(path));
    }

    storage_file_close(file);
    storage_file_free(file);
    furi_string_free(path);
    return saved;
}

bool sky_storage_delete(Storage* storage, uint16_t id, uint16_t variant) {
    FuriString* path = furi_string_alloc();
    sky_storage_path(path, id, variant);
    bool ok = storage_simply_remove(storage, furi_string_get_cstr(path));
    furi_string_free(path);
    return ok;
}

// CHANGED: geht durch Figuren/<Spiel>/ und Eingelesen/ und ruft für jede .sky-Datei die Funktion auf.
typedef void (*SkyStorageVisit)(uint8_t game, const char* name, void* context);

static bool sky_storage_has_ext(const char* name, char* base, size_t base_size) {
    size_t len = strlen(name);
    size_t ext = strlen(SKY_FILE_EXT);
    if(len <= ext || strcmp(name + len - ext, SKY_FILE_EXT) != 0) return false;
    if(len - ext >= base_size) return false;
    memcpy(base, name, len - ext);
    base[len - ext] = '\0';
    return true;
}

static void sky_storage_walk(Storage* storage, SkyStorageVisit visit, void* context) {
    File* dir = storage_file_alloc(storage);
    FileInfo info;
    char name[SKY_NAMES_FILE_MAX];
    char base[SKY_NAMES_FILE_MAX];

    // Spielordner "N Name": N - 1 ist die Nummer des Spiels im Katalog.
    if(storage_dir_open(dir, SKY_FIGURES_FOLDER)) {
        while(storage_dir_read(dir, &info, name, sizeof(name))) {
            unsigned int number = 0;
            if(!(info.flags & FSF_DIRECTORY) || sscanf(name, "%u", &number) != 1 || number == 0) {
                continue;
            }
            FuriString* sub_path = furi_string_alloc_printf(SKY_FIGURES_FOLDER "/%s", name);
            File* sub = storage_file_alloc(storage);
            if(storage_dir_open(sub, furi_string_get_cstr(sub_path))) {
                while(storage_dir_read(sub, &info, name, sizeof(name))) {
                    if(info.flags & FSF_DIRECTORY) continue;
                    if(sky_storage_has_ext(name, base, sizeof(base))) {
                        visit((uint8_t)(number - 1), base, context);
                    }
                }
            }
            storage_dir_close(sub);
            storage_file_free(sub);
            furi_string_free(sub_path);
        }
    }
    storage_dir_close(dir);

    if(storage_dir_open(dir, SKY_SCANNED_FOLDER)) {
        while(storage_dir_read(dir, &info, name, sizeof(name))) {
            if(info.flags & FSF_DIRECTORY) continue;
            if(sky_storage_has_ext(name, base, sizeof(base))) {
                visit(0xFF, base, context);
            }
        }
    }
    storage_dir_close(dir);
    storage_file_free(dir);
}

typedef struct {
    uint32_t* keys;
    uint16_t count;
    uint16_t max;
} SkyKeyList;

static void sky_storage_visit_key(uint8_t game, const char* name, void* context) {
    SkyKeyList* list = context;
    uint16_t id = 0;
    uint16_t variant = 0;
    bool known = (game == 0xFF) ? sky_names_parse_unknown(name, &id, &variant) :
                                  sky_names_find_entry(game, name, &id, &variant);
    if(known && list->count < list->max) {
        list->keys[list->count++] = ((uint32_t)id << 16) | variant;
    }
}

static void sky_storage_visit_count(uint8_t game, const char* name, void* context) {
    UNUSED(game);
    UNUSED(name);
    (*(uint32_t*)context)++;
}

uint32_t sky_storage_count(Storage* storage) {
    uint32_t count = 0;
    sky_storage_walk(storage, sky_storage_visit_count, &count);
    return count;
}

uint16_t sky_storage_list_keys(Storage* storage, uint32_t* keys, uint16_t max) {
    SkyKeyList list = {.keys = keys, .count = 0, .max = max};
    sky_storage_walk(storage, sky_storage_visit_key, &list);
    return list.count;
}
