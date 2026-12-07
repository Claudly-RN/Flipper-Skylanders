#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkySplashView SkySplashView;

typedef void (*SkySplashCallback)(void* context);

SkySplashView* sky_splash_alloc(void);
void sky_splash_free(SkySplashView* instance);
View* sky_splash_get_view(SkySplashView* instance);

void sky_splash_set_callback(SkySplashView* instance, SkySplashCallback callback, void* context);

void sky_splash_set_saved_count(SkySplashView* instance, uint32_t count);

void sky_splash_tick(SkySplashView* instance);

#ifdef __cplusplus
}
#endif
