// CHANGED: eigener Bildschirm des USB-Portals (ersetzt die Menues von Portal of Flipper).
#pragma once

#include <gui/view.h>

typedef struct PoFStatusView PoFStatusView;
typedef void (*PoFStatusPlusCallback)(void* context); // OK = Knopf +

PoFStatusView* pof_status_alloc(void);
void pof_status_free(PoFStatusView* instance);
View* pof_status_get_view(PoFStatusView* instance);

// mode: 0 = ohne Figur gestartet, 1 = USB war belegt (z. B. qFlipper), 2 = Portal laeuft. figure: Name der ersten Figur, count: Anzahl geladener Figuren,
// linked: Konsole hat das Portal aktiviert.
void pof_status_set_plus_callback(
    PoFStatusView* instance,
    PoFStatusPlusCallback callback,
    void* context);

void pof_status_update(
    PoFStatusView* instance,
    uint8_t mode,
    const char* figure,
    uint8_t count,
    bool linked);
