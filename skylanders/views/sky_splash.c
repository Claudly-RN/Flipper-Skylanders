#include "sky_splash.h"

#include <furi.h>
#include <gui/elements.h>
#include <skylanders_icons.h> // CHANGED: Kopie Skylanders, Icons heissen nach der appid

#define SPLASH_BUTTON_W \
    (63) // CHANGED: war 62, jetzt Mitte genau 64,0 wie das Logo (Pixel 3 bis 125)
#define SPLASH_BUTTON_H (13)
#define SPLASH_BUTTON_Y \
    (47) // CHANGED: war 50; weiter nach oben stoesst der Rand an das Logo (endet bei y = 44)

struct SkySplashView {
    View* view;
    SkySplashCallback callback;
    void* context;
};

typedef struct {
    uint32_t saved_count;
    uint8_t pulse;
} SkySplashModel;

static void sky_splash_draw(Canvas* canvas, void* model) {
    SkySplashModel* m = model;

    canvas_clear(canvas);

    canvas_draw_icon(canvas, 0, 0, &I_skylanders_splash);

    const uint8_t x = (128 - SPLASH_BUTTON_W + 1) /
                      2; // CHANGED: aufrunden, bei 63 Punkten Breite x = 33, Mitte 64,0
    const bool wide = (m->pulse & 1) != 0;

    if(wide) {
        canvas_draw_rframe(
            canvas, x - 2, SPLASH_BUTTON_Y - 2, SPLASH_BUTTON_W + 4, SPLASH_BUTTON_H + 4, 4);
    }

    canvas_draw_rbox(canvas, x, SPLASH_BUTTON_Y, SPLASH_BUTTON_W, SPLASH_BUTTON_H, 3);

    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, 64, SPLASH_BUTTON_Y + (SPLASH_BUTTON_H / 2), AlignCenter, AlignCenter, "START");
    canvas_set_color(canvas, ColorBlack);

    // CHANGED: Zaehler "N saved" neben dem START-Knopf entfernt (Wunsch des Nutzers), die Zahl steht im Hauptmenue
}

static bool sky_splash_input(InputEvent* event, void* context) {
    SkySplashView* instance = context;

    if(event->type == InputTypeShort && event->key == InputKeyOk) {
        if(instance->callback) instance->callback(instance->context);
        return true;
    }

    return false;
}

SkySplashView* sky_splash_alloc(void) {
    SkySplashView* instance = malloc(sizeof(SkySplashView));
    instance->callback = NULL;
    instance->context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkySplashModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_splash_draw);
    view_set_input_callback(instance->view, sky_splash_input);

    return instance;
}

void sky_splash_free(SkySplashView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_splash_get_view(SkySplashView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_splash_set_callback(SkySplashView* instance, SkySplashCallback callback, void* context) {
    furi_assert(instance);
    instance->callback = callback;
    instance->context = context;
}

void sky_splash_set_saved_count(SkySplashView* instance, uint32_t count) {
    furi_assert(instance);
    with_view_model(instance->view, SkySplashModel * m, { m->saved_count = count; }, true);
}

void sky_splash_tick(SkySplashView* instance) {
    furi_assert(instance);
    with_view_model(instance->view, SkySplashModel * m, { m->pulse++; }, true);
}
