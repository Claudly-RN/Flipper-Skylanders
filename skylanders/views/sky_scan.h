// CHANGED: Bildschirm zum Einlesen einer Figur (new): Symbol mit Wellen, zeigt Suchen, Erkannt,
// Lesen und Unbekannt. Ersetzt das einfache Popup.
#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyScanView SkyScanView;

SkyScanView* sky_scan_alloc(void);
void sky_scan_free(SkyScanView* instance);
View* sky_scan_get_view(SkyScanView* instance);

// phase: 0 sucht, 1 etwas erkannt, 2 liest, 3 unbekannte Karte; uid nur ab Phase 1
void sky_scan_update(SkyScanView* instance, uint8_t phase, const uint8_t uid[4]);

#ifdef __cplusplus
}
#endif
