#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyEmulateView SkyEmulateView;

typedef void (*SkyEmulateSwapCallback)(void* context);
typedef void (*SkyEmulatePlusCallback)(void* context); // CHANGED: OK = Knopf +

SkyEmulateView* sky_emulate_alloc(void);
void sky_emulate_free(SkyEmulateView* instance);
View* sky_emulate_get_view(SkyEmulateView* instance);

void sky_emulate_set_name(SkyEmulateView* instance, const char* name);

void sky_emulate_set_auth_count(SkyEmulateView* instance, uint32_t count);

void sky_emulate_tick(SkyEmulateView* instance);

void sky_emulate_set_swap(
    SkyEmulateView* instance,
    bool swap_mode,
    const char* half,
    const char* other);

void sky_emulate_set_plus_callback(
    SkyEmulateView* instance,
    SkyEmulatePlusCallback callback,
    void* context);
// kurzer Text (ca. 2 s) statt der Statuszeile, z. B. wenn + bei NFC nicht geht
void sky_emulate_show_notice(SkyEmulateView* instance, const char* text);

void sky_emulate_set_swap_callback(
    SkyEmulateView* instance,
    SkyEmulateSwapCallback callback,
    void* context);

#ifdef __cplusplus
}
#endif
