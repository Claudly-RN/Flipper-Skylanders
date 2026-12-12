#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyListView SkyListView;

typedef void (*SkyListSelectCallback)(uint16_t index, void* context);
// CHANGED: langes OK (Quick play in der Liste Figures)
typedef void (*SkyListLongCallback)(uint16_t index, void* context);
// CHANGED: Rechts-Taste (statt eine Seite weiterzublaettern), z. B. fuer die Varianten
typedef void (*SkyListRightCallback)(uint16_t index, void* context);
// CHANGED: liefert true, wenn in dieser Zeile ein kleiner Stern (Favorit) rechts neben der Zahl stehen soll
typedef bool (*SkyListStarCallback)(void* context, uint16_t index);
// CHANGED: liefert das Element (0 bis 11) einer Zeile fuer das Symbol vor dem Namen, -1 = kein Symbol
typedef int16_t (*SkyListIconCallback)(void* context, uint16_t index);
// CHANGED: Text fuer die Kopfzeile rechts zur gewaehlten Zeile (z. B. das Spiel, ausgeschrieben); leer = Position n/m
typedef void (*SkyListTagCallback)(void* context, uint16_t index, char* out, size_t out_size);
// CHANGED: kurzer Hinweis, der in der gewaehlten Zeile rechts erscheint, wenn man eine Weile dort bleibt; leer = keiner
typedef void (*SkyListHintCallback)(void* context, uint16_t index, char* out, size_t out_size);

typedef void (*SkyListRowCallback)(
    void* context,
    uint16_t index,
    char* name,
    size_t name_size,
    char* badge,
    size_t badge_size);

SkyListView* sky_list_alloc(void);
void sky_list_free(SkyListView* instance);
View* sky_list_get_view(SkyListView* instance);

void sky_list_set_hint_callback(SkyListView* instance, SkyListHintCallback callback, void* context);
// Neu zeichnen (fuer den Hinweis, der nach einer Sekunde erscheint), wird von einem Takt aufgerufen
void sky_list_tick(SkyListView* instance);
// CHANGED: Zeilen als runde Knoepfe (fuer Menues) statt als Liste
void sky_list_set_button_style(SkyListView* instance, bool button_style);
// CHANGED: Text fuer die leere Liste (drei Zeilen); NULL stellt "Nothing here" wieder her
void sky_list_set_empty_text(
    SkyListView* instance,
    const char* line_1,
    const char* line_2,
    const char* line_3);
void sky_list_set_tag_callback(SkyListView* instance, SkyListTagCallback callback, void* context);
void sky_list_set_icon_callback(SkyListView* instance, SkyListIconCallback callback, void* context);
void sky_list_set_star_callback(SkyListView* instance, SkyListStarCallback callback, void* context);
void sky_list_set_right_callback(
    SkyListView* instance,
    SkyListRightCallback callback,
    void* context);
void sky_list_set_long_callback(SkyListView* instance, SkyListLongCallback callback, void* context);
void sky_list_set_select_callback(
    SkyListView* instance,
    SkyListSelectCallback callback,
    void* context);
void sky_list_set_row_callback(SkyListView* instance, SkyListRowCallback callback, void* context);

void sky_list_set_header(SkyListView* instance, const char* header);
void sky_list_set_count(SkyListView* instance, uint16_t count);
void sky_list_set_index(SkyListView* instance, uint16_t index);
uint16_t sky_list_get_index(SkyListView* instance);

void sky_list_set_marks(SkyListView* instance, const uint8_t* marks, size_t size);

#ifdef __cplusplus
}
#endif
