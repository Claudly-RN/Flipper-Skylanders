// CHANGED: Raster zum Auswaehlen (Element, Spiel) mit Beschriftungsleiste unten (new, not part of the original app).
#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyGridView SkyGridView;

#define SKY_GRID_MAX_ITEMS (16)

typedef void (*SkyGridCallback)(uint8_t index, void* context);

SkyGridView* sky_grid_alloc(void);
void sky_grid_free(SkyGridView* instance);
View* sky_grid_get_view(SkyGridView* instance);
void sky_grid_set_callback(SkyGridView* instance, SkyGridCallback callback, void* context);

// Raster einrichten: Spalten, Reihen, Breite und Hoehe einer Kachel. Loescht alle Eintraege.
void sky_grid_setup(
    SkyGridView* instance,
    uint8_t cols,
    uint8_t rows,
    uint8_t tile_w,
    uint8_t tile_h);

// Benannte Kacheln (Element-Auswahl): cols x rows Kacheln, je Kachel kleines Symbol 8 x 8 links, Name, Zahl rechts.
// Keine Leiste unten.
void sky_grid_setup_named(SkyGridView* instance, uint8_t cols, uint8_t rows);
void sky_grid_set_named_item(
    SkyGridView* instance,
    uint8_t index,
    const uint8_t* icon8,
    const char* name,
    uint16_t count);

// Eintrag: Symbol 16 x 16 (oder NULL, dann steht `label` in der Kachel), Name und Zahl in der Leiste unten
void sky_grid_set_item(
    SkyGridView* instance,
    uint8_t index,
    const uint8_t* icon16,
    const char* label,
    const char* name,
    uint16_t count);
void sky_grid_set_selected(SkyGridView* instance, uint8_t index);
uint8_t sky_grid_get_selected(SkyGridView* instance);

#ifdef __cplusplus
}
#endif
