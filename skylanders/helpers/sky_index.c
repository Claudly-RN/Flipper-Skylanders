#include "sky_index.h"
#include "sky_names.h"
#include "sky_storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "SkyIndex"

#define SKY_INDEX_FIGURES SKY_INDEX_FOLDER "/Figuren"
#define SKY_INDEX_SCANNED SKY_INDEX_FOLDER "/Eingelesen"

void sky_index_uid_text(const uint8_t nuid[4], char* out) {
    snprintf(out, 9, "%02X%02X%02X%02X", nuid[0], nuid[1], nuid[2], nuid[3]);
}

void sky_index_path(FuriString* out, uint16_t id, uint16_t variant, const uint8_t nuid[4]) {
    const SkyCatalogEntry* entry = sky_catalog_find(id, variant);
    char name[SKY_NAMES_FILE_MAX];
    char uid[9];
    sky_index_uid_text(nuid, uid);

    if(entry) {
        char folder[SKY_NAMES_FOLDER_MAX];
        sky_names_game_folder(entry->game, folder, sizeof(folder));
        sky_names_entry_name(entry, name, sizeof(name));
        furi_string_printf(out, SKY_INDEX_FIGURES "/%s/%s ~%s" SKY_FILE_EXT, folder, name, uid);
    } else {
        sky_names_unknown_name(id, variant, name, sizeof(name));
        furi_string_printf(out, SKY_INDEX_SCANNED "/%s ~%s" SKY_FILE_EXT, name, uid);
    }
}

static void sky_index_make_parent(Storage* storage, const FuriString* path) {
    size_t slash = furi_string_search_rchar(path, '/');
    if(slash == FURI_STRING_FAILURE) return;
    FuriString* dir = furi_string_alloc_set(path);
    furi_string_left(dir, slash);
    storage_common_mkdir(storage, furi_string_get_cstr(dir));
    furi_string_free(dir);
}

static void sky_index_ids(const SkyFigure* fig, uint16_t* id, uint16_t* variant, uint8_t nuid[4]) {
    *id = sky_figure_get_id(fig);
    *variant = sky_figure_get_variant(fig);
    sky_figure_get_nuid(fig, nuid);
}

bool sky_index_save(Storage* storage, const SkyFigure* fig) {
    uint16_t id, variant;
    uint8_t nuid[4];
    sky_index_ids(fig, &id, &variant, nuid);

    FuriString* path = furi_string_alloc();
    sky_index_path(path, id, variant, nuid);
    sky_index_make_parent(storage, path);

    bool saved = false;
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, furi_string_get_cstr(path), FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        saved = storage_file_write(file, fig->data, SKY_FIGURE_SIZE) == SKY_FIGURE_SIZE;
    }
    if(!saved) FURI_LOG_E(TAG, "Failed to save %s", furi_string_get_cstr(path));
    storage_file_close(file);
    storage_file_free(file);
    furi_string_free(path);
    return saved;
}

bool sky_index_exists(Storage* storage, uint16_t id, uint16_t variant, const uint8_t nuid[4]) {
    FuriString* path = furi_string_alloc();
    sky_index_path(path, id, variant, nuid);
    const bool exists = storage_file_exists(storage, furi_string_get_cstr(path));
    furi_string_free(path);
    return exists;
}

bool sky_index_load(
    Storage* storage,
    uint16_t id,
    uint16_t variant,
    const uint8_t nuid[4],
    SkyFigure* fig) {
    FuriString* path = furi_string_alloc();
    sky_index_path(path, id, variant, nuid);

    bool loaded = false;
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, furi_string_get_cstr(path), FSAM_READ, FSOM_OPEN_EXISTING)) {
        loaded = storage_file_read(file, fig->data, SKY_FIGURE_SIZE) == SKY_FIGURE_SIZE;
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

bool sky_index_delete(Storage* storage, uint16_t id, uint16_t variant, const uint8_t nuid[4]) {
    FuriString* path = furi_string_alloc();
    sky_index_path(path, id, variant, nuid);
    const bool ok = storage_simply_remove(storage, furi_string_get_cstr(path));
    furi_string_free(path);
    return ok;
}

// "<Name> ~<UID>.sky" zerlegen: Name (ohne UID und Endung) und UID. false, wenn der Aufbau nicht passt.
static bool sky_index_split(const char* file, char* base, size_t base_size, uint8_t nuid[4]) {
    const size_t len = strlen(file);
    const size_t ext = strlen(SKY_FILE_EXT);
    if(len <= ext + 10 || strcmp(file + len - ext, SKY_FILE_EXT) != 0) return false;
    // " ~" + 8 Hex-Zeichen + ".sky"
    const char* tilde = file + len - ext - 9;
    if(tilde[-1] != ' ' || tilde[0] != '~') return false;
    for(uint8_t i = 0; i < 4; i++) {
        unsigned int value = 0;
        char pair[3] = {tilde[1 + i * 2], tilde[2 + i * 2], 0};
        if(sscanf(pair, "%2x", &value) != 1) return false;
        nuid[i] = (uint8_t)value;
    }
    const size_t base_len = (size_t)(tilde - 1 - file);
    if(base_len == 0 || base_len >= base_size) return false;
    memcpy(base, file, base_len);
    base[base_len] = '\0';
    return true;
}

uint16_t sky_index_list(Storage* storage, SkyIndexItem* items, uint16_t max) {
    uint16_t count = 0;
    File* dir = storage_file_alloc(storage);
    File* sub = storage_file_alloc(storage);
    FileInfo info;
    char name[SKY_NAMES_FILE_MAX + 16];
    char base[SKY_NAMES_FILE_MAX];

    // Spielordner "N Name": N - 1 ist die Nummer des Spiels im Katalog
    if(storage_dir_open(dir, SKY_INDEX_FIGURES)) {
        while(count < max && storage_dir_read(dir, &info, name, sizeof(name))) {
            unsigned int number = 0;
            if(!(info.flags & FSF_DIRECTORY) || sscanf(name, "%u", &number) != 1 || number == 0) {
                continue;
            }
            FuriString* sub_path = furi_string_alloc_printf(SKY_INDEX_FIGURES "/%s", name);
            if(storage_dir_open(sub, furi_string_get_cstr(sub_path))) {
                while(count < max && storage_dir_read(sub, &info, name, sizeof(name))) {
                    uint8_t nuid[4];
                    uint16_t id = 0, variant = 0;
                    if(info.flags & FSF_DIRECTORY) continue;
                    if(!sky_index_split(name, base, sizeof(base), nuid)) continue;
                    if(!sky_names_find_entry((uint8_t)(number - 1), base, &id, &variant)) continue;
                    items[count].id = id;
                    items[count].variant = variant;
                    memcpy(items[count].nuid, nuid, 4);
                    count++;
                }
            }
            storage_dir_close(sub);
            furi_string_free(sub_path);
        }
    }
    storage_dir_close(dir);

    // Figuren, die der Katalog nicht kennt
    if(storage_dir_open(dir, SKY_INDEX_SCANNED)) {
        while(count < max && storage_dir_read(dir, &info, name, sizeof(name))) {
            uint8_t nuid[4];
            uint16_t id = 0, variant = 0;
            if(info.flags & FSF_DIRECTORY) continue;
            if(!sky_index_split(name, base, sizeof(base), nuid)) continue;
            if(!sky_names_parse_unknown(base, &id, &variant)) continue;
            items[count].id = id;
            items[count].variant = variant;
            memcpy(items[count].nuid, nuid, 4);
            count++;
        }
    }
    storage_dir_close(dir);

    storage_file_free(sub);
    storage_file_free(dir);
    return count;
}
