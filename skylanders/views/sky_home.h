// CHANGED: Hauptmenue von Skylanders als Kachel-Raster 3 x 2 mit Beschriftungsleiste (new).
#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyHomeView SkyHomeView;

typedef enum {
    SkyHomeTileIndex,
    SkyHomeTileEmulate,
    SkyHomeTileArchive, // Import/Export
    SkyHomeTileTools,
    SkyHomeTileFavorites, // Favoriten
    SkyHomeTileSuperchargers, // Superchargers: Fahrzeuge und Pokale (Liste im Items-Ordner)
    SkyHomeTileCount,
} SkyHomeTile;

typedef void (*SkyHomeCallback)(SkyHomeTile tile, void* context);

SkyHomeView* sky_home_alloc(void);
void sky_home_free(SkyHomeView* instance);
View* sky_home_get_view(SkyHomeView* instance);
void sky_home_set_callback(SkyHomeView* instance, SkyHomeCallback callback, void* context);
void sky_home_set_selected(SkyHomeView* instance, uint8_t index);
uint8_t sky_home_get_selected(SkyHomeView* instance);

// Kurzer Text rechts in der Leiste unten (z. B. eine Zahl, hoechstens 7 Zeichen)
void sky_home_set_subtitle(SkyHomeView* instance, SkyHomeTile tile, const char* text);

#ifdef __cplusplus
}
#endif
