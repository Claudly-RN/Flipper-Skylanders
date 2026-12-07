#include "sky_swap.h"

#include <furi.h>
#include <gui/elements.h>

#define SWAP_HEADER_H (12)
#define SWAP_ROW_Y    (14)
#define SWAP_ROW_H    (14)
#define SWAP_TAG_W    (24)
#define SWAP_COMBO_Y  (46)
#define SWAP_HINT_Y   (58)

struct SkySwapView {
    View* view;
    SkySwapCallback callback;
    void* context;
};

typedef struct {
    char name[SKY_SWAP_ROW_COUNT][28];
    char element[SKY_SWAP_ROW_COUNT][10];
    bool stored[SKY_SWAP_ROW_COUNT];
    char combo[28];
    uint8_t focus;
} SkySwapModel;

static void draw_row(Canvas* canvas, uint8_t row, const SkySwapModel* m) {
    const uint8_t y = SWAP_ROW_Y + row * SWAP_ROW_H;
    const bool selected = (m->focus == row);
    const char* tag = (row == SKY_SWAP_ROW_TOP) ? "TOP" : "BTM";

    if(selected) {
        canvas_draw_rbox(canvas, 0, y, 128, SWAP_ROW_H - 1, 2);
        canvas_set_color(canvas, ColorWhite);
    }

    const uint8_t mid = y + (SWAP_ROW_H - 1) / 2;

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 2, mid, AlignLeft, AlignCenter, tag);

    if(selected) {
        canvas_draw_str_aligned(canvas, SWAP_TAG_W, mid, AlignLeft, AlignCenter, "<");
        canvas_draw_str_aligned(canvas, 126, mid, AlignRight, AlignCenter, ">");
    }

    uint8_t name_x = SWAP_TAG_W + 8;
    if(m->stored[row]) {
        canvas_draw_disc(canvas, name_x + 1, mid, 2);
        name_x += 6;
    }

    const uint8_t element_right = selected ? 119 : 126;
    const uint8_t element_w = (uint8_t)(canvas_string_width(canvas, m->element[row]) + 3);

    FuriString* label = furi_string_alloc_set_str(m->name[row]);
    elements_string_fit_width(canvas, label, (uint8_t)(element_right - element_w - name_x));
    canvas_draw_str_aligned(
        canvas, name_x, mid, AlignLeft, AlignCenter, furi_string_get_cstr(label));
    furi_string_free(label);

    canvas_draw_str_aligned(canvas, element_right, mid, AlignRight, AlignCenter, m->element[row]);

    if(selected) canvas_set_color(canvas, ColorBlack);
}

static void sky_swap_draw(Canvas* canvas, void* model) {
    SkySwapModel* m = model;

    canvas_clear(canvas);

    canvas_draw_box(canvas, 0, 0, 128, SWAP_HEADER_H);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, SWAP_HEADER_H / 2, AlignCenter, AlignCenter, "SWAP FORCE");
    canvas_set_color(canvas, ColorBlack);

    for(uint8_t row = 0; row < SKY_SWAP_ROW_COUNT; row++) {
        draw_row(canvas, row, m);
    }

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, SWAP_COMBO_Y, AlignCenter, AlignCenter, m->combo);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, 64, SWAP_HINT_Y, AlignCenter, AlignCenter, "OK: build both halves");
}

static bool sky_swap_input(InputEvent* event, void* context) {
    SkySwapView* instance = context;
    bool consumed = false;

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    uint8_t focus = 0;
    with_view_model(instance->view, SkySwapModel * m, { focus = m->focus; }, false);

    switch(event->key) {
    case InputKeyUp:
    case InputKeyDown:
        with_view_model(
            instance->view,
            SkySwapModel * m,
            { m->focus = (uint8_t)((m->focus + 1) % SKY_SWAP_ROW_COUNT); },
            true);
        consumed = true;
        break;

    case InputKeyLeft:
        if(instance->callback) instance->callback(SkySwapEventPrev, focus, instance->context);
        consumed = true;
        break;

    case InputKeyRight:
        if(instance->callback) instance->callback(SkySwapEventNext, focus, instance->context);
        consumed = true;
        break;

    case InputKeyOk:
        if(instance->callback) instance->callback(SkySwapEventConfirm, focus, instance->context);
        consumed = true;
        break;

    default:
        break;
    }

    return consumed;
}

SkySwapView* sky_swap_alloc(void) {
    SkySwapView* instance = malloc(sizeof(SkySwapView));
    instance->callback = NULL;
    instance->context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkySwapModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_swap_draw);
    view_set_input_callback(instance->view, sky_swap_input);

    return instance;
}

void sky_swap_free(SkySwapView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_swap_get_view(SkySwapView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_swap_set_callback(SkySwapView* instance, SkySwapCallback callback, void* context) {
    furi_assert(instance);
    instance->callback = callback;
    instance->context = context;
}

void sky_swap_set_row(SkySwapView* instance, uint8_t row, const char* name, const char* element) {
    furi_assert(instance);
    if(row >= SKY_SWAP_ROW_COUNT) return;

    with_view_model(
        instance->view,
        SkySwapModel * m,
        {
            strncpy(m->name[row], name, sizeof(m->name[row]) - 1);
            m->name[row][sizeof(m->name[row]) - 1] = '\0';
            strncpy(m->element[row], element, sizeof(m->element[row]) - 1);
            m->element[row][sizeof(m->element[row]) - 1] = '\0';
        },
        true);
}

void sky_swap_set_combo(SkySwapView* instance, const char* combo) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkySwapModel * m,
        {
            strncpy(m->combo, combo, sizeof(m->combo) - 1);
            m->combo[sizeof(m->combo) - 1] = '\0';
        },
        true);
}

void sky_swap_set_stored(SkySwapView* instance, uint8_t row, bool stored) {
    furi_assert(instance);
    if(row >= SKY_SWAP_ROW_COUNT) return;

    with_view_model(instance->view, SkySwapModel * m, { m->stored[row] = stored; }, true);
}

void sky_swap_set_focus(SkySwapView* instance, uint8_t row) {
    furi_assert(instance);
    with_view_model(
        instance->view, SkySwapModel * m, { m->focus = row % SKY_SWAP_ROW_COUNT; }, true);
}

uint8_t sky_swap_get_focus(SkySwapView* instance) {
    furi_assert(instance);
    uint8_t focus = 0;
    with_view_model(instance->view, SkySwapModel * m, { focus = m->focus; }, false);
    return focus;
}
