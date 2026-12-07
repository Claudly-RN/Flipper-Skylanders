#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKY_DETAIL_MAX_LINES (18)
#define SKY_DETAIL_LABEL_LEN (14)
#define SKY_DETAIL_VALUE_LEN (20)

typedef struct SkyDetailView SkyDetailView;

typedef enum {
    SkyDetailActionActivate, // NFC (bei viraya der einzige Knopf ACTIVATE)
    SkyDetailActionUsb, // CHANGED: USB-Portal, kommt mit Schritt S4
    SkyDetailActionMore,
} SkyDetailAction;

typedef void (*SkyDetailCallback)(SkyDetailAction action, void* context);

SkyDetailView* sky_detail_alloc(void);
void sky_detail_free(SkyDetailView* instance);
View* sky_detail_get_view(SkyDetailView* instance);

void sky_detail_set_callback(SkyDetailView* instance, SkyDetailCallback callback, void* context);

void sky_detail_set_title(SkyDetailView* instance, const char* title);

void sky_detail_set_lines(
    SkyDetailView* instance,
    const char (*labels)[SKY_DETAIL_LABEL_LEN],
    const char (*values)[SKY_DETAIL_VALUE_LEN],
    uint8_t count);

void sky_detail_reset_scroll(SkyDetailView* instance);
// CHANGED: Hinzufuegen-Modus (Figur zum USB-Portal hinzufuegen): NFC-Knopf entfaellt. Vor reset_scroll aufrufen.
void sky_detail_set_add_mode(SkyDetailView* instance, bool add_mode);

#ifdef __cplusplus
}
#endif
