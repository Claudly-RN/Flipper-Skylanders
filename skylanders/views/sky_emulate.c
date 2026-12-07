#include "sky_emulate.h"

#include <furi.h>
#include <gui/elements.h>

#define EMU_HEADER_H (12)
#define EMU_RIPPLE_X (20)
#define EMU_RIPPLE_Y (37)
#define EMU_TEXT_X   (38)

struct SkyEmulateView {
    View* view;
    SkyEmulateSwapCallback swap_callback;
    SkyEmulatePlusCallback plus_callback; // CHANGED
    void* context;
    void* plus_context; // CHANGED
};

typedef struct {
    char name[40];
    char half[10];
    char other[28];
    uint32_t auth_count;
    uint8_t phase;
    bool swap_mode;
    char notice[28]; // CHANGED: kurzer Hinweis statt der Statuszeile
    uint8_t notice_ticks;
} SkyEmulateModel;

static void sky_emulate_draw(Canvas* canvas, void* model) {
    SkyEmulateModel* m = model;

    canvas_clear(canvas);

    canvas_draw_box(canvas, 0, 0, 128, EMU_HEADER_H);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, 64, EMU_HEADER_H / 2, AlignCenter, AlignCenter, "NFC EMULATION");
    canvas_set_color(canvas, ColorBlack);

    canvas_set_font(canvas, FontSecondary);
    {
        FuriString* name = furi_string_alloc_set_str(m->name);
        elements_string_fit_width(canvas, name, 124);
        canvas_draw_str_aligned(
            canvas, 64, 20, AlignCenter, AlignBottom, furi_string_get_cstr(name));
        furi_string_free(name);
    }

    canvas_draw_disc(canvas, EMU_RIPPLE_X, EMU_RIPPLE_Y, 2);
    for(uint8_t ring = 0; ring < 3; ring++) {
        if(((m->phase + ring) % 4) != 0) {
            canvas_draw_circle(canvas, EMU_RIPPLE_X, EMU_RIPPLE_Y, (uint8_t)(5 + ring * 4));
        }
    }

    canvas_set_font(canvas, FontSecondary);
    char buf[32];
    snprintf(buf, sizeof(buf), "Reads: %lu", (unsigned long)m->auth_count);

    if(m->swap_mode) {
        canvas_draw_str(canvas, EMU_TEXT_X, 30, buf);

        snprintf(buf, sizeof(buf), "On air: %s", m->half);
        canvas_draw_str(canvas, EMU_TEXT_X, 40, buf);

        FuriString* other = furi_string_alloc_printf("Need: %s", m->other);
        elements_string_fit_width(canvas, other, 128 - EMU_TEXT_X - 2);
        canvas_draw_str(canvas, EMU_TEXT_X, 50, furi_string_get_cstr(other));
        furi_string_free(other);
    } else {
        canvas_draw_str(canvas, EMU_TEXT_X, 34, buf);
        canvas_draw_str(
            canvas,
            EMU_TEXT_X,
            46,
            m->notice_ticks ? m->notice : (m->auth_count ? "Portal linked" : "Waiting..."));
    }

    canvas_draw_line(canvas, 0, 51, 127, 51);
    if(m->swap_mode) {
        canvas_draw_str_aligned(
            canvas, 64, 58, AlignCenter, AlignCenter, "< > other half   Back: stop");
    } else {
        // CHANGED: Knopf + (OK): weitere Figur. Bei NFC nur eine Figur auf einmal, bei USB (Portal) mehrere.
        canvas_draw_str_aligned(canvas, 2, 58, AlignLeft, AlignCenter, "Back: stop");
        canvas_draw_rframe(canvas, 90, 53, 36, 11, 3);
        canvas_draw_str_aligned(canvas, 102, 58, AlignCenter, AlignCenter, "OK");
        canvas_draw_line(canvas, 112, 58, 118, 58);
        canvas_draw_line(canvas, 115, 55, 115, 61);
    }
}

static bool sky_emulate_input(InputEvent* event, void* context) {
    SkyEmulateView* instance = context;

    if(event->type != InputTypeShort) return false;

    bool swap_mode = false;
    with_view_model(instance->view, SkyEmulateModel * m, { swap_mode = m->swap_mode; }, false);

    if(swap_mode) {
        // Swapper: Links und Rechts wechseln die Haelfte
        if(event->key != InputKeyLeft && event->key != InputKeyRight) return false;
        if(instance->swap_callback) instance->swap_callback(instance->context);
        return true;
    }

    // CHANGED: Knopf "OK: add +" (auch mit Rechts und Unten): weitere Figur
    if(event->key == InputKeyOk || event->key == InputKeyRight || event->key == InputKeyDown) {
        if(instance->plus_callback) instance->plus_callback(instance->plus_context);
        return true;
    }
    return false;
}

SkyEmulateView* sky_emulate_alloc(void) {
    SkyEmulateView* instance = malloc(sizeof(SkyEmulateView));
    instance->swap_callback = NULL;
    instance->plus_callback = NULL;
    instance->context = NULL;
    instance->plus_context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyEmulateModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_emulate_draw);
    view_set_input_callback(instance->view, sky_emulate_input);

    return instance;
}

void sky_emulate_free(SkyEmulateView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_emulate_get_view(SkyEmulateView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_emulate_set_name(SkyEmulateView* instance, const char* name) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyEmulateModel * m,
        {
            strncpy(m->name, name, sizeof(m->name) - 1);
            m->name[sizeof(m->name) - 1] = '\0';
        },
        true);
}

void sky_emulate_set_auth_count(SkyEmulateView* instance, uint32_t count) {
    furi_assert(instance);
    with_view_model(instance->view, SkyEmulateModel * m, { m->auth_count = count; }, true);
}

void sky_emulate_tick(SkyEmulateView* instance) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyEmulateModel * m,
        {
            m->phase++;
            if(m->notice_ticks) m->notice_ticks--;
        },
        true);
}

void sky_emulate_set_swap(
    SkyEmulateView* instance,
    bool swap_mode,
    const char* half,
    const char* other) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyEmulateModel * m,
        {
            m->swap_mode = swap_mode;
            strncpy(m->half, half ? half : "", sizeof(m->half) - 1);
            m->half[sizeof(m->half) - 1] = '\0';
            strncpy(m->other, other ? other : "", sizeof(m->other) - 1);
            m->other[sizeof(m->other) - 1] = '\0';
        },
        true);
}

void sky_emulate_set_swap_callback(
    SkyEmulateView* instance,
    SkyEmulateSwapCallback callback,
    void* context) {
    furi_assert(instance);
    instance->swap_callback = callback;
    instance->context = context;
}

void sky_emulate_set_plus_callback(
    SkyEmulateView* instance,
    SkyEmulatePlusCallback callback,
    void* context) {
    furi_assert(instance);
    instance->plus_callback = callback;
    instance->plus_context = context;
}

void sky_emulate_show_notice(SkyEmulateView* instance, const char* text) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyEmulateModel * m,
        {
            strlcpy(m->notice, text, sizeof(m->notice));
            m->notice_ticks = 10;
        },
        true);
}
