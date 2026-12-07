#include "sky_scan_result.h"
#include "../helpers/sky_icons.h"

#include <furi.h>
#include <gui/elements.h>

#define RESULT_HEADER_H (12)
#define RESULT_CX       (20)
#define RESULT_CY       (31)
#define RESULT_TEXT_X   (40)
#define RESULT_BTN_Y    (53)
#define RESULT_BTN_H    (11)

struct SkyScanResultView {
    View* view;
    SkyScanResultCallback callback;
    void* context;
};

typedef struct {
    SkyScanResultMode mode;
    char header[28];
    char line[4][32];
    int16_t element;
    uint8_t focus; // 0 Retry, 1 Save
} SkyScanResultModel;

static void result_button(Canvas* canvas, uint8_t x, uint8_t w, const char* label, bool selected) {
    if(selected) {
        canvas_draw_rbox(canvas, x, RESULT_BTN_Y, w, RESULT_BTN_H, 3);
        canvas_set_color(canvas, ColorWhite);
    } else {
        canvas_draw_rframe(canvas, x, RESULT_BTN_Y, w, RESULT_BTN_H, 3);
    }
    canvas_draw_str_aligned(
        canvas, x + w / 2, RESULT_BTN_Y + RESULT_BTN_H / 2, AlignCenter, AlignCenter, label);
    canvas_set_color(canvas, ColorBlack);
}

static void sky_scan_result_draw(Canvas* canvas, void* model) {
    SkyScanResultModel* m = model;

    canvas_clear(canvas);

    // Kopfleiste (gefuellt, wie beim Scan)
    canvas_draw_box(canvas, 0, 0, 128, RESULT_HEADER_H);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, RESULT_HEADER_H / 2, AlignCenter, AlignCenter, m->header);
    canvas_set_color(canvas, ColorBlack);

    // Symbol links: Element der Figur im Ring (gelungen: doppelter Ring, teilweise: einfach, Fehler: Kreuz)
    if(m->mode == SkyScanResultModeFailed) {
        canvas_draw_circle(canvas, RESULT_CX, RESULT_CY, 14);
        canvas_draw_line(canvas, RESULT_CX - 6, RESULT_CY - 6, RESULT_CX + 6, RESULT_CY + 6);
        canvas_draw_line(canvas, RESULT_CX - 6, RESULT_CY + 6, RESULT_CX + 6, RESULT_CY - 6);
        canvas_draw_line(canvas, RESULT_CX - 5, RESULT_CY - 6, RESULT_CX + 7, RESULT_CY + 6);
        canvas_draw_line(canvas, RESULT_CX - 5, RESULT_CY + 6, RESULT_CX + 7, RESULT_CY - 6);
    } else {
        canvas_draw_circle(canvas, RESULT_CX, RESULT_CY, 14);
        if(m->mode == SkyScanResultModeOk) canvas_draw_circle(canvas, RESULT_CX, RESULT_CY, 15);
        if(m->element >= 0 && m->element < SKY_ELEMENT_ICON_COUNT) {
            canvas_draw_xbm(
                canvas, RESULT_CX - 8, RESULT_CY - 8, 16, 16, sky_icon_element16[m->element]);
        } else {
            canvas_draw_xbm(
                canvas, RESULT_CX - 8, RESULT_CY - 8, 16, 16, sky_icon_tile_skylanders);
        }
    }

    // Textzeilen rechts
    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < 4; i++) {
        if(!m->line[i][0]) continue;
        FuriString* text = furi_string_alloc_set_str(m->line[i]);
        elements_string_fit_width(canvas, text, 128 - RESULT_TEXT_X - 2);
        canvas_draw_str(canvas, RESULT_TEXT_X, (uint8_t)(22 + i * 9), furi_string_get_cstr(text));
        furi_string_free(text);
    }

    // Runde Knoepfe unten: Retry und Save (bei Fehler nur Retry)
    canvas_set_font(canvas, FontSecondary);
    if(m->mode == SkyScanResultModeFailed) {
        result_button(canvas, 34, 60, "Retry", true);
    } else {
        result_button(canvas, 2, 60, "Retry", m->focus == 0);
        result_button(canvas, 66, 60, "Save", m->focus == 1);
    }
}

static bool sky_scan_result_input(InputEvent* event, void* context) {
    SkyScanResultView* instance = context;
    if(event->type != InputTypeShort) return false;

    uint8_t focus = 0;
    SkyScanResultMode mode = SkyScanResultModeOk;
    with_view_model(
        instance->view,
        SkyScanResultModel * m,
        {
            focus = m->focus;
            mode = m->mode;
        },
        false);

    if(event->key == InputKeyLeft || event->key == InputKeyRight) {
        if(mode == SkyScanResultModeFailed) return true;
        with_view_model(
            instance->view,
            SkyScanResultModel * m,
            { m->focus = (event->key == InputKeyRight) ? 1 : 0; },
            true);
        return true;
    }

    if(event->key == InputKeyOk) {
        if(instance->callback) {
            instance->callback(
                (mode != SkyScanResultModeFailed && focus == 1) ? SkyScanResultActionSave :
                                                                  SkyScanResultActionRetry,
                instance->context);
        }
        return true;
    }
    return false;
}

SkyScanResultView* sky_scan_result_alloc(void) {
    SkyScanResultView* instance = malloc(sizeof(SkyScanResultView));
    instance->callback = NULL;
    instance->context = NULL;
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyScanResultModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_scan_result_draw);
    view_set_input_callback(instance->view, sky_scan_result_input);
    return instance;
}

void sky_scan_result_free(SkyScanResultView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_scan_result_get_view(SkyScanResultView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_scan_result_set_callback(
    SkyScanResultView* instance,
    SkyScanResultCallback callback,
    void* context) {
    furi_assert(instance);
    instance->callback = callback;
    instance->context = context;
}

void sky_scan_result_set(
    SkyScanResultView* instance,
    SkyScanResultMode mode,
    const char* header,
    const char* line1,
    const char* line2,
    const char* line3,
    const char* line4,
    int16_t element) {
    furi_assert(instance);
    const char* lines[4] = {line1, line2, line3, line4}; // vor dem Makro (Kommas)
    with_view_model(
        instance->view,
        SkyScanResultModel * m,
        {
            m->mode = mode;
            m->element = element;
            m->focus = (mode == SkyScanResultModeOk) ?
                           1 :
                           0; // bei einer guten Figur ist Save vorgewaehlt
            strlcpy(m->header, header ? header : "", sizeof(m->header));
            for(uint8_t i = 0; i < 4; i++) {
                strlcpy(m->line[i], lines[i] ? lines[i] : "", sizeof(m->line[i]));
            }
        },
        true);
}
