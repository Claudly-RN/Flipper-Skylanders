// CHANGED: Import von .nfc-Dateien in die Sammlung (new, not part of the original app).
#pragma once

#include "sky_figure.h"

#include <furi.h>
#include <storage/storage.h>
#include <nfc/nfc_device.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SkyImportStored,
    SkyImportExists, // schon in der Sammlung und nicht ersetzt
    SkyImportNotMfc, // keine MIFARE-Classic-Datei
    SkyImportIncomplete, // nicht alle Blöcke oder Schlüssel in der Datei
    SkyImportBadCrc, // Identitäts-Prüfsumme falsch
    SkyImportBadData, // Spielstand nicht lesbar (z. B. unverschlüsselt)
    SkyImportReadError, // Datei nicht lesbar
    SkyImportSaveError, // Speichern fehlgeschlagen
    SkyImportResultCount,
} SkyImportResult;

// Liest eine .nfc-Datei, prüft sie und legt sie in der Sammlung ab (Figuren/<Spiel>/…).
// `fig` ist ein Zwischenspeicher des Aufrufers (1 KB), `device` ein angelegtes NfcDevice.
SkyImportResult sky_import_file(
    Storage* storage,
    NfcDevice* device,
    SkyFigure* fig,
    const char* path,
    bool replace,
    bool to_index); // CHANGED: true = in den Index (jede UID einzeln), false = Emulate-Speicher

#ifdef __cplusplus
}
#endif
