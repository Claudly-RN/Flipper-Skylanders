// CHANGED: Ergebnis nach dem Einlesen (new): Element-Symbol, Name, Spiel, UID, Spielstand und zwei runde
// Knoepfe Retry und Save. Ersetzt die einfache Textansicht.
#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyScanResultView SkyScanResultView;

typedef enum {
    SkyScanResultActionRetry,
    SkyScanResultActionSave,
} SkyScanResultAction;

typedef void (*SkyScanResultCallback)(SkyScanResultAction action, void* context);

typedef enum {
    SkyScanResultModeOk, // Figur gelesen
    SkyScanResultModePartial, // nur ein Teil gelesen
    SkyScanResultModeFailed, // keine Skylanders-Karte
} SkyScanResultMode;

SkyScanResultView* sky_scan_result_alloc(void);
void sky_scan_result_free(SkyScanResultView* instance);
View* sky_scan_result_get_view(SkyScanResultView* instance);

void sky_scan_result_set_callback(
    SkyScanResultView* instance,
    SkyScanResultCallback callback,
    void* context);

// header: Text in der Kopfleiste, line1 bis line4: Textzeilen rechts (leer = keine), element: Symbol (-1 = keines)
void sky_scan_result_set(
    SkyScanResultView* instance,
    SkyScanResultMode mode,
    const char* header,
    const char* line1,
    const char* line2,
    const char* line3,
    const char* line4,
    int16_t element);

#ifdef __cplusplus
}
#endif
