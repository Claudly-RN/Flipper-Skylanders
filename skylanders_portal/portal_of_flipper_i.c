#include "portal_of_flipper_i.h"

#include <furi.h>
#include "pof_token.h"

#define TAG "PoF"

void pof_start(PoFApp* app) {
    furi_assert(app);
    // CHANGED: nur HID (PS3, PS4, PS5); der Xbox-360-Teil wurde entfernt
    app->pof_usb = pof_usb_start(app->virtual_portal);
}

// CHANGED: Pfade getrennt durch '|' laden, jede Datei in eine eigene Figur
uint8_t pof_load_paths(PoFApp* app, const char* paths) {
    furi_assert(app);
    uint8_t loaded = 0;
    FuriString* list = furi_string_alloc_set(paths);
    FuriString* item = furi_string_alloc();
    size_t start = 0;
    while(start <= furi_string_size(list)) {
        size_t end = furi_string_search_char(list, '|', start);
        if(end == FURI_STRING_FAILURE) end = furi_string_size(list);
        furi_string_set_n(item, list, start, end - start);
        start = end + 1;
        if(furi_string_empty(item)) continue;
        PoFToken* token = pof_token_alloc();
        if(pof_token_load_path(token, furi_string_get_cstr(item))) {
            virtual_portal_load_token(app->virtual_portal, token);
            loaded++;
        }
        pof_token_free(token);
    }
    furi_string_free(item);
    furi_string_free(list);
    return loaded;
}

void pof_stop(PoFApp* app) {
    furi_assert(app);
    if(!app->pof_usb) return; // CHANGED: nie gestartet oder USB war belegt
    pof_usb_stop(app->pof_usb);
}
