// CHANGED: Uebergabe an das USB-Portal (Skylanders Portal) und Rueckholen des Spielstands (new).
#pragma once

#include "sky_figure.h"

#include <furi.h>
#include <storage/storage.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKY_PORTAL_APP_PATH "/ext/apps/USB/skylanders_portal.fap"

// Holt die Spielstaende aus dem Ordner Portal in die Sammlung (ersetzt die gespeicherte Figur) und
// leert den Ordner. Rueckgabe: Anzahl uebernommener Figuren.
uint8_t sky_portal_sync(Storage* storage);

// Schreibt die Figur als .nfc in den Ordner Portal und startet das Portal. `existing`: Pfade der Figuren, die
// schon im Portal sind (getrennt durch '|'), NULL oder leer = erste Figur (alte Reste werden vorher per
// sky_portal_sync zurueckgeholt). Rueckgabe false: Portal-App fehlt oder Schreiben schlug fehl.
bool sky_portal_launch(
    Storage* storage,
    const SkyFigure* fig,
    const char* name,
    const char* existing);

// Startet das Portal nur mit den Pfaden (z. B. wenn das Hinzufuegen abgebrochen wurde).
void sky_portal_open(const char* paths);

#ifdef __cplusplus
}
#endif
