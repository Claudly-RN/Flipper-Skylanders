// CHANGED: Favoriten (new): angeheftete Figuren, gespeichert in apps_data/skylanders/Favoriten.bin
// (Liste aus 32-Bit-Werten ID << 16 | Variante, aelteste zuerst).
#pragma once

#include <furi.h>
#include <storage/storage.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKY_FAV_MAX (100)

// Liest die Favoriten, Rueckgabe: Anzahl
uint16_t sky_favorites_load(Storage* storage, uint32_t* keys, uint16_t max);
bool sky_favorites_save(Storage* storage, const uint32_t* keys, uint16_t count);

// Index des Schluessels in der Liste oder -1
int32_t sky_favorites_find(const uint32_t* keys, uint16_t count, uint32_t key);

#ifdef __cplusplus
}
#endif
