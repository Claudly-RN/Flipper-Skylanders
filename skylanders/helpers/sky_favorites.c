#include "sky_favorites.h"
#include "sky_storage.h"

#define SKY_FAV_PATH SKY_APP_FOLDER "/Favoriten.bin"

uint16_t sky_favorites_load(Storage* storage, uint32_t* keys, uint16_t max) {
    uint16_t count = 0;
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, SKY_FAV_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        const uint64_t size = storage_file_size(file);
        count = (uint16_t)(size / sizeof(uint32_t));
        if(count > max) count = max;
        const uint16_t read = storage_file_read(file, keys, (uint16_t)(count * sizeof(uint32_t)));
        count = (uint16_t)(read / sizeof(uint32_t));
    }
    storage_file_close(file);
    storage_file_free(file);
    return count;
}

bool sky_favorites_save(Storage* storage, const uint32_t* keys, uint16_t count) {
    bool ok = false;
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, SKY_FAV_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        const uint16_t bytes = (uint16_t)(count * sizeof(uint32_t));
        ok = (count == 0) || (storage_file_write(file, keys, bytes) == bytes);
    }
    storage_file_close(file);
    storage_file_free(file);
    return ok;
}

int32_t sky_favorites_find(const uint32_t* keys, uint16_t count, uint32_t key) {
    for(uint16_t i = 0; i < count; i++) {
        if(keys[i] == key) return i;
    }
    return -1;
}
