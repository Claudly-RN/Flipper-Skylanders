// CHANGED: Dateinamen der Skylanders-App (lesbar, FAT-tauglich). New, not part of the original app.
#pragma once

#include "sky_catalog.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKY_NAMES_FILE_MAX       (96)
#define SKY_NAMES_FOLDER_MAX     (32)
#define SKY_NAMES_UNKNOWN_PREFIX "Unbekannt - "

// Dateiname ohne Endung, z. B. "Air Strike" oder "Air Strike - Legendary".
void sky_names_entry_name(const SkyCatalogEntry* entry, char* out, size_t out_size);

// Unterordner pro Spiel, z. B. "6 Imaginators".
void sky_names_game_folder(uint8_t game, char* out, size_t out_size);

// Name (ohne Endung) in einem Spielordner wieder dem Katalogeintrag zuordnen.
bool sky_names_find_entry(uint8_t game, const char* name, uint16_t* out_id, uint16_t* out_variant);

// Name einer Figur, die der Katalog nicht kennt: "Unbekannt - 0123-0000".
void sky_names_unknown_name(uint16_t id, uint16_t variant, char* out, size_t out_size);
bool sky_names_parse_unknown(const char* name, uint16_t* out_id, uint16_t* out_variant);

#ifdef __cplusplus
}
#endif
