// CHANGED: Index = Archiv der echten Figuren (new). Jede Figur liegt einzeln mit ihrer UID,
// auch mehrere exakt gleiche Figuren (gleiche ID und Variante, verschiedene UID).
// Ordner: apps_data/skylanders/Index/Figuren/<Spiel>/<Name> ~<UID>.sky, Unbekannte in Index/Eingelesen.
#pragma once

#include "sky_figure.h"

#include <furi.h>
#include <storage/storage.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t id;
    uint16_t variant;
    uint8_t nuid[4];
} SkyIndexItem;

// Pfad der Datei fuer genau diese Figur
void sky_index_path(FuriString* out, uint16_t id, uint16_t variant, const uint8_t nuid[4]);

// UID als 8 Hex-Zeichen (out mit mindestens 9 Bytes)
void sky_index_uid_text(const uint8_t nuid[4], char* out);

// Speichert die Figur (ID, Variante und UID stehen in den Daten). Gleiche UID = dieselbe Figur, wird ersetzt.
bool sky_index_save(Storage* storage, const SkyFigure* fig);
bool sky_index_exists(Storage* storage, uint16_t id, uint16_t variant, const uint8_t nuid[4]);
bool sky_index_load(
    Storage* storage,
    uint16_t id,
    uint16_t variant,
    const uint8_t nuid[4],
    SkyFigure* fig);
bool sky_index_delete(Storage* storage, uint16_t id, uint16_t variant, const uint8_t nuid[4]);

// Liest alle Figuren des Index (nur Dateinamen, ohne Dateien zu oeffnen). Rueckgabe: Anzahl.
uint16_t sky_index_list(Storage* storage, SkyIndexItem* items, uint16_t max);

#ifdef __cplusplus
}
#endif
