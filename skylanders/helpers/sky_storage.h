#pragma once

#include "sky_figure.h"

#include <furi.h>
#include <storage/storage.h>

#ifdef __cplusplus
extern "C" {
#endif

// CHANGED: eigener Ordner mit lesbaren Namen (bei viraya: "figures/<ID>_<VARIANTE>.sky" und Export nach nfc/Skylanders)
#define SKY_APP_FOLDER     EXT_PATH("apps_data/skylanders")
#define SKY_FIGURES_FOLDER SKY_APP_FOLDER "/Figuren" // darin ein Ordner pro Spiel
#define SKY_SCANNED_FOLDER SKY_APP_FOLDER "/Eingelesen" // Figuren, die der Katalog nicht kennt
#define SKY_EXPORT_FOLDER  SKY_APP_FOLDER "/Export" // .nfc-Dateien
#define SKY_IMPORT_FOLDER  SKY_APP_FOLDER "/Import" // .nfc-Dateien zum Einlesen (kommt später)
#define SKY_PORTAL_FOLDER \
    SKY_APP_FOLDER "/Portal" // CHANGED: Figuren fuers USB-Portal (.nfc), werden zurueckgeholt
#define SKY_INDEX_FOLDER \
    SKY_APP_FOLDER       \
    "/Index" // CHANGED: Archiv der echten Figuren (Import, Scan), getrennt von den Emulations-Figuren
#define SKY_LEGACY_FOLDER SKY_APP_FOLDER "/figures" // alter Ordner von viraya, wird umgezogen
#define SKY_NFC_FOLDER    SKY_EXPORT_FOLDER
#define SKY_FILE_EXT      ".sky"

void sky_storage_init(Storage* storage);

void sky_storage_path(FuriString* out, uint16_t id, uint16_t variant);

bool sky_storage_exists(Storage* storage, uint16_t id, uint16_t variant);
bool sky_storage_load(Storage* storage, uint16_t id, uint16_t variant, SkyFigure* fig);
bool sky_storage_save(Storage* storage, uint16_t id, uint16_t variant, const SkyFigure* fig);
bool sky_storage_delete(Storage* storage, uint16_t id, uint16_t variant);

uint32_t sky_storage_count(Storage* storage);

// CHANGED: liest die Ordner und liefert (ID << 16 | Variante) aller gespeicherten Figuren.
uint16_t sky_storage_list_keys(Storage* storage, uint32_t* keys, uint16_t max);

#ifdef __cplusplus
}
#endif
