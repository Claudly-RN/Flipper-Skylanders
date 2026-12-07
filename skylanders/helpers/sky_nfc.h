#pragma once

#include "sky_figure.h"

#include <furi.h>
#include <storage/storage.h>
#include <nfc/nfc.h>
#include <nfc/nfc_device.h>
#include <nfc/protocols/mf_classic/mf_classic.h>

#ifdef __cplusplus
extern "C" {
#endif

// CHANGED: Experiment, wie die normale NFC-App für Dumps (ATQA 00 04, SAK 08). Bei viraya: 01 0F / 01.
#define SKY_ATQA_0 (0x00)
#define SKY_ATQA_1 (0x04)
#define SKY_SAK    (0x08)

void sky_nfc_figure_to_mfc(const SkyFigure* fig, MfClassicData* data);

void sky_nfc_mfc_to_figure(const MfClassicData* data, SkyFigure* fig);

void sky_nfc_derive_keys(const uint8_t nuid[4], MfClassicDeviceKeys* keys);

bool sky_nfc_export(Storage* storage, const SkyFigure* fig, const char* name);

// CHANGED: wie sky_nfc_export, aber in einen frei waehlbaren Ordner; `out_path` (optional) bekommt den Pfad
// CHANGED: Pfad der .nfc-Datei fuer `name` in `folder` (Zeichen wie / : * ? usw. werden zu _)
void sky_nfc_export_path(const char* folder, const char* name, FuriString* out_path);

bool sky_nfc_export_to(
    Storage* storage,
    const SkyFigure* fig,
    const char* folder,
    const char* name,
    FuriString* out_path);

typedef enum {
    SkyScanResultNone,
    SkyScanResultSuccess,
    SkyScanResultNotSkylander,
    SkyScanResultPartial,
} SkyScanResult;

typedef struct SkyScanner SkyScanner;

typedef void (*SkyScanCallback)(SkyScanResult result, void* context);

SkyScanner* sky_scanner_alloc(Nfc* nfc);
void sky_scanner_free(SkyScanner* scanner);

void sky_scanner_start(SkyScanner* scanner, SkyScanCallback callback, void* context);

void sky_scanner_stop(SkyScanner* scanner);

// CHANGED: Zustand des Einlesens fuer die Anzeige: 0 sucht, 1 etwas erkannt, 2 liest, 3 unbekannte Karte
uint8_t sky_scanner_get_phase(const SkyScanner* scanner);
void sky_scanner_get_uid(const SkyScanner* scanner, uint8_t uid[4]);

const SkyFigure* sky_scanner_get_figure(const SkyScanner* scanner);

uint8_t sky_scanner_get_sectors_read(const SkyScanner* scanner);

#ifdef __cplusplus
}
#endif
