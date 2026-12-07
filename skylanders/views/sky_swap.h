#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKY_SWAP_ROW_TOP    (0)
#define SKY_SWAP_ROW_BOTTOM (1)
#define SKY_SWAP_ROW_COUNT  (2)

typedef struct SkySwapView SkySwapView;

typedef enum {
    SkySwapEventPrev,
    SkySwapEventNext,
    SkySwapEventConfirm,
} SkySwapEvent;

typedef void (*SkySwapCallback)(SkySwapEvent event, uint8_t row, void* context);

SkySwapView* sky_swap_alloc(void);
void sky_swap_free(SkySwapView* instance);
View* sky_swap_get_view(SkySwapView* instance);

void sky_swap_set_callback(SkySwapView* instance, SkySwapCallback callback, void* context);

void sky_swap_set_row(SkySwapView* instance, uint8_t row, const char* name, const char* element);

void sky_swap_set_combo(SkySwapView* instance, const char* combo);

void sky_swap_set_stored(SkySwapView* instance, uint8_t row, bool stored);

void sky_swap_set_focus(SkySwapView* instance, uint8_t row);
uint8_t sky_swap_get_focus(SkySwapView* instance);

#ifdef __cplusplus
}
#endif
