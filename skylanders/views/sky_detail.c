#include "sky_detail.h"

#include <furi.h>
#include <gui/elements.h>

#define DETAIL_HEADER_H (12)
#define DETAIL_BODY_TOP (14)
#define DETAIL_LINE_H   (9)
#define DETAIL_ROWS     (4)
#define DETAIL_BTN_Y    (51)
#define DETAIL_BTN_H    (12)
#define DETAIL_BTN_N    (3) // CHANGED: Knoepfe NFC, USB, More

struct SkyDetailView {
    View* view;
    SkyDetailCallback callback;
    void* context;
};

typedef struct {
    char title[40];
    const char (*labels)[SKY_DETAIL_LABEL_LEN];
    const char (*values)[SKY_DETAIL_VALUE_LEN];
    uint8_t count;
    uint8_t scroll;
    uint8_t focus; // CHANGED: 0 NFC, 1 USB, 2 More
    bool add_mode; // CHANGED: Figur zum laufenden USB-Portal hinzufuegen (nur USB und More)
} SkyDetailModel;

static void sky_detail_draw(Canvas* canvas, void* model) {
    SkyDetailModel* m = model;

    canvas_clear(canvas);

    canvas_draw_box(canvas, 0, 0, 128, DETAIL_HEADER_H);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontSecondary);
    {
        FuriString* title = furi_string_alloc_set_str(m->title);
        elements_string_fit_width(canvas, title, 122);
        canvas_draw_str_aligned(
            canvas, 64, DETAIL_HEADER_H / 2, AlignCenter, AlignCenter, furi_string_get_cstr(title));
        furi_string_free(title);
    }
    canvas_set_color(canvas, ColorBlack);

    canvas_set_font(canvas, FontSecondary);
    for(uint8_t i = 0; i < DETAIL_ROWS; i++) {
        uint8_t index = (uint8_t)(m->scroll + i);
        if(index >= m->count) break;

        const uint8_t y = DETAIL_BODY_TOP + i * DETAIL_LINE_H;
        const char* label = m->labels ? m->labels[index] : "";
        const char* value = m->values ? m->values[index] : "";

        if(label[0] == '\0') {
            canvas_draw_str_aligned(canvas, 3, y + 4, AlignLeft, AlignCenter, value);
        } else {
            canvas_draw_str_aligned(canvas, 3, y + 4, AlignLeft, AlignCenter, label);
            canvas_draw_str_aligned(canvas, 119, y + 4, AlignRight, AlignCenter, value);
        }
    }

    if(m->count > DETAIL_ROWS) {
        elements_scrollbar_pos(
            canvas,
            125,
            DETAIL_BODY_TOP - 1,
            DETAIL_BTN_Y - DETAIL_BODY_TOP,
            m->scroll,
            (uint16_t)(m->count - DETAIL_ROWS + 1));
    }

    // CHANGED: NFC, USB und More> sind runde Knoepfe; More> ist durch einen senkrechten Strich abgetrennt. Der gewaehlte Knopf ist gefuellt (weisse Schrift).
    static const uint8_t btn_x[DETAIL_BTN_N] = {2, 40, 82};
    static const uint8_t btn_w[DETAIL_BTN_N] = {36, 36, 42};
    static const char* const btn_label[DETAIL_BTN_N] = {"NFC", "USB", "More>"};
    static const char* const btn_label_add[DETAIL_BTN_N] = {"", "+ USB", "More>"};
    canvas_draw_line(canvas, 78, DETAIL_BTN_Y + 1, 78, DETAIL_BTN_Y + DETAIL_BTN_H - 2);
    for(uint8_t i = m->add_mode ? 1 : 0; i < DETAIL_BTN_N; i++) {
        const bool selected = (m->focus == i);
        if(selected) {
            canvas_draw_rbox(canvas, btn_x[i], DETAIL_BTN_Y, btn_w[i], DETAIL_BTN_H, 3);
            canvas_set_color(canvas, ColorWhite);
        } else {
            canvas_draw_rframe(canvas, btn_x[i], DETAIL_BTN_Y, btn_w[i], DETAIL_BTN_H, 3);
        }
        canvas_draw_str_aligned(
            canvas,
            btn_x[i] + btn_w[i] / 2,
            DETAIL_BTN_Y + DETAIL_BTN_H / 2,
            AlignCenter,
            AlignCenter,
            m->add_mode ? btn_label_add[i] : btn_label[i]);
        canvas_set_color(canvas, ColorBlack);
    }
}

static bool sky_detail_input(InputEvent* event, void* context) {
    SkyDetailView* instance = context;
    bool consumed = false;

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    if(event->key == InputKeyOk) {
        uint8_t focus = 0;
        with_view_model(instance->view, SkyDetailModel * m, { focus = m->focus; }, false);
        if(instance->callback) {
            instance->callback(
                (focus == 0) ? SkyDetailActionActivate :
                (focus == 1) ? SkyDetailActionUsb :
                               SkyDetailActionMore,
                instance->context);
        }
        return true;
    }

    // CHANGED: Links und Rechts wechseln den Knopf (NFC, USB, More>)
    if(event->key == InputKeyLeft || event->key == InputKeyRight) {
        with_view_model(
            instance->view,
            SkyDetailModel * m,
            {
                if(event->key == InputKeyRight && m->focus < DETAIL_BTN_N - 1) m->focus++;
                if(event->key == InputKeyLeft && m->focus > (m->add_mode ? 1 : 0)) m->focus--;
            },
            true);
        return true;
    }

    with_view_model(
        instance->view,
        SkyDetailModel * m,
        {
            const uint8_t max_scroll =
                (m->count > DETAIL_ROWS) ? (uint8_t)(m->count - DETAIL_ROWS) : 0;
            if(event->key == InputKeyUp && m->scroll > 0) {
                m->scroll--;
                consumed = true;
            } else if(event->key == InputKeyDown && m->scroll < max_scroll) {
                m->scroll++;
                consumed = true;
            }
        },
        consumed);

    return consumed;
}

SkyDetailView* sky_detail_alloc(void) {
    SkyDetailView* instance = malloc(sizeof(SkyDetailView));
    instance->callback = NULL;
    instance->context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyDetailModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_detail_draw);
    view_set_input_callback(instance->view, sky_detail_input);

    return instance;
}

void sky_detail_free(SkyDetailView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_detail_get_view(SkyDetailView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_detail_set_callback(SkyDetailView* instance, SkyDetailCallback callback, void* context) {
    furi_assert(instance);
    instance->callback = callback;
    instance->context = context;
}

void sky_detail_set_title(SkyDetailView* instance, const char* title) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyDetailModel * m,
        {
            strncpy(m->title, title, sizeof(m->title) - 1);
            m->title[sizeof(m->title) - 1] = '\0';
        },
        true);
}

void sky_detail_set_lines(
    SkyDetailView* instance,
    const char (*labels)[SKY_DETAIL_LABEL_LEN],
    const char (*values)[SKY_DETAIL_VALUE_LEN],
    uint8_t count) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyDetailModel * m,
        {
            m->labels = labels;
            m->values = values;
            m->count = MIN(count, (uint8_t)SKY_DETAIL_MAX_LINES);
            if(m->scroll > m->count) m->scroll = 0;
        },
        true);
}

void sky_detail_reset_scroll(SkyDetailView* instance) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyDetailModel * m,
        {
            m->scroll = 0;
            m->focus = m->add_mode ?
                           1 :
                           0; // CHANGED: beim Oeffnen ist NFC gewaehlt (im Hinzufuegen-Modus USB)
        },
        true);
}

void sky_detail_set_add_mode(SkyDetailView* instance, bool add_mode) {
    furi_assert(instance);
    with_view_model(instance->view, SkyDetailModel * m, { m->add_mode = add_mode; }, true);
}
