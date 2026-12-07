// CHANGED: Eigener MIFARE-Classic-Emulator fuer Skylanders-Figuren, laeuft in der App und braucht keinen Firmware-Patch.
//
// Warum: Alle aktuellen Firmwares (offiziell, Unleashed, Momentum) legen den emulierten Chip nach einem HALT des
// Portals nicht schlafen, sondern zurueck in den Ruhezustand. Das Portal sieht die Figur dadurch etwa 26 mal pro
// Sekunde aufgelegt und entfernt ("Flackern"). Die Firmware-Schleife ist in der Bibliothek fest verdrahtet, deshalb
// benutzt diese Datei nur die oeffentlichen Funktionen (nfc_start mit eigenem Rueckruf, Crypto1, Bit-Puffer,
// furi_hal_nfc_listener_sleep) und setzt den Chip bei HALT selbst in den Schlafzustand.
// Die Logik der Befehle (Anmelden, Lesen, Schreiben) ist aus lib/nfc/protocols/mf_classic/mf_classic_listener.c
// der Flipper-Firmware uebernommen (GPL-3.0), ohne Wertbloecke (Skylanders nutzen sie nicht).
#pragma once

#include <furi.h>
#include <nfc/nfc.h>
#include <nfc/protocols/mf_classic/mf_classic.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyListener SkyListener;

typedef enum {
    SkyListenerEventAuth, // eine Anmeldung des Portals war erfolgreich
} SkyListenerEvent;

typedef void (*SkyListenerCallback)(SkyListenerEvent event, void* context);

// `data` ist der Inhalt der Figur (wird bei Schreibzugriffen des Spiels direkt veraendert).
SkyListener*
    sky_listener_alloc(Nfc* nfc, MfClassicData* data, SkyListenerCallback callback, void* context);
void sky_listener_free(SkyListener* instance);

void sky_listener_start(SkyListener* instance);
void sky_listener_stop(SkyListener* instance);

// Wie oft der Chip bei HALT schlafen gelegt wurde (zur Diagnose)
uint32_t sky_listener_get_halts(const SkyListener* instance);

#ifdef __cplusplus
}
#endif
