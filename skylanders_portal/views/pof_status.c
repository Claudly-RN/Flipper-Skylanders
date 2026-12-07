#include "pof_status.h"

#include <furi.h>
#include <gui/elements.h>

#define STATUS_HEADER_H (12)
#define STATUS_RIPPLE_X (20)
#define STATUS_RIPPLE_Y (37)
#define STATUS_TEXT_X   (42)

struct PoFStatusView {
    View* view;
    PoFStatusPlusCallback plus_callback;
    void* plus_context;
};

typedef struct {
    char figure[40];
    uint8_t count;
    uint8_t phase;
    uint8_t mode;
    bool linked;
} PoFStatusModel;

static bool pof_status_input(InputEvent* event, void* context) {
    PoFStatusView* instance = context;
    if(event->type == InputTypeShort &&
       (event->key == InputKeyOk || event->key == InputKeyRight || event->key == InputKeyDown)) {
        if(instance->plus_callback) instance->plus_callback(instance->plus_context);
        return true;
    }
    return false;
}

static void pof_status_draw(Canvas* canvas, void* model) {
    PoFStatusModel* m = model;

    canvas_clear(canvas);

    // USB sieht anders aus als NFC: Kopfleiste nur als Rahmen (bei NFC gefuellt), Stecker statt Wellen
    canvas_draw_rframe(canvas, 0, 0, 128, STATUS_HEADER_H, 2);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, 64, STATUS_HEADER_H / 2, AlignCenter, AlignCenter, "USB PORTAL");

    canvas_set_font(canvas, FontSecondary);

    if(m->mode == 1) {
        canvas_draw_str_aligned(canvas, 64, 24, AlignCenter, AlignCenter, "USB is busy.");
        canvas_draw_str_aligned(canvas, 64, 35, AlignCenter, AlignCenter, "Close qFlipper and");
        canvas_draw_str_aligned(canvas, 64, 46, AlignCenter, AlignCenter, "start it again.");
        canvas_draw_line(canvas, 0, 51, 127, 51);
        canvas_draw_str_aligned(canvas, 64, 58, AlignCenter, AlignCenter, "Back: exit");
        return;
    }

    if(m->mode == 0) {
        canvas_draw_str_aligned(
            canvas, 64, 24, AlignCenter, AlignCenter, "Start from Skylanders:");
        canvas_draw_str_aligned(canvas, 64, 35, AlignCenter, AlignCenter, "open a figure and");
        canvas_draw_str_aligned(canvas, 64, 46, AlignCenter, AlignCenter, "choose USB.");
        canvas_draw_line(canvas, 0, 51, 127, 51);
        canvas_draw_str_aligned(canvas, 64, 58, AlignCenter, AlignCenter, "Back: exit");
        return;
    }

    {
        // Name der ersten Figur, bei mehreren dahinter "+n"
        char more[8] = {0};
        if(m->count > 1) snprintf(more, sizeof(more), " +%u", m->count - 1);
        FuriString* name = furi_string_alloc_set_str(m->figure);
        elements_string_fit_width(
            canvas, name, (uint8_t)(124 - canvas_string_width(canvas, more)));
        furi_string_cat_str(name, more);
        canvas_draw_str_aligned(
            canvas, 64, 20, AlignCenter, AlignBottom, furi_string_get_cstr(name));
        furi_string_free(name);
    }

    // USB-Stecker links, daneben laufen drei Punkte zur Konsole
    canvas_draw_rframe(canvas, 4, 31, 14, 12, 2);
    canvas_draw_frame(canvas, 18, 34, 6, 6);
    canvas_draw_box(canvas, 7, 34, 3, 2);
    canvas_draw_box(canvas, 12, 34, 3, 2);
    for(uint8_t dot = 0; dot < 3; dot++) {
        const uint8_t x = (uint8_t)(28 + dot * 4);
        if((m->phase % 3) == dot) {
            canvas_draw_disc(canvas, x, 37, 1);
        } else {
            canvas_draw_dot(canvas, x, 37);
        }
    }

    char buf[24];
    snprintf(buf, sizeof(buf), "Figures: %u", m->count);
    canvas_draw_str(canvas, STATUS_TEXT_X, 34, buf);
    canvas_draw_str(canvas, STATUS_TEXT_X, 46, m->linked ? "Console linked" : "Waiting...");

    canvas_draw_line(canvas, 0, 51, 127, 51);
    canvas_draw_str_aligned(canvas, 2, 58, AlignLeft, AlignCenter, "Back: stop");
    // Knopf + (OK): weitere Figur hinzufuegen (Skylanders oeffnet sich, danach startet das Portal neu)
    canvas_draw_rframe(canvas, 90, 53, 36, 11, 3);
    canvas_draw_str_aligned(canvas, 102, 58, AlignCenter, AlignCenter, "OK");
    canvas_draw_line(canvas, 112, 58, 118, 58);
    canvas_draw_line(canvas, 115, 55, 115, 61);
}

PoFStatusView* pof_status_alloc(void) {
    PoFStatusView* instance = malloc(sizeof(PoFStatusView));
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(PoFStatusModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, pof_status_draw);
    view_set_input_callback(instance->view, pof_status_input);
    instance->plus_callback = NULL;
    instance->plus_context = NULL;
    return instance;
}

void pof_status_free(PoFStatusView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* pof_status_get_view(PoFStatusView* instance) {
    furi_assert(instance);
    return instance->view;
}

void pof_status_update(
    PoFStatusView* instance,
    uint8_t mode,
    const char* figure,
    uint8_t count,
    bool linked) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        PoFStatusModel * m,
        {
            m->mode = mode;
            m->count = count;
            m->linked = linked;
            strlcpy(m->figure, figure ? figure : "", sizeof(m->figure));
            m->phase++;
        },
        true);
}

void pof_status_set_plus_callback(
    PoFStatusView* instance,
    PoFStatusPlusCallback callback,
    void* context) {
    furi_assert(instance);
    instance->plus_callback = callback;
    instance->plus_context = context;
}
