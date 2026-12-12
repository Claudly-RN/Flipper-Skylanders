#include "sky_list.h"

#include "../helpers/sky_icons.h" // CHANGED: Element-Symbole

#include <furi.h>
#include <gui/elements.h>

#define LIST_HEADER_H (12)
#define LIST_ROW_H    (12)
#define LIST_ROWS     (4)
#define LIST_TOP      (LIST_HEADER_H + 1)
#define LIST_RIGHT    (123)
#define LIST_MARKS    (32)
#define HINT_DELAY_MS \
    (1000) // CHANGED: der Hinweis erscheint nach einer Sekunde auf derselben Zeile

struct SkyListView {
    View* view;
    SkyListSelectCallback select_callback;
    void* select_context;
    SkyListLongCallback long_callback; // CHANGED
    void* long_context; // CHANGED
    SkyListRightCallback right_callback; // CHANGED
    void* right_context; // CHANGED
    SkyListIconCallback icon_callback; // CHANGED
    void* icon_context; // CHANGED
    SkyListTagCallback tag_callback; // CHANGED
    void* tag_context; // CHANGED
    SkyListHintCallback hint_callback; // CHANGED
    void* hint_context; // CHANGED
    SkyListRowCallback row_callback;
    void* row_context;
};

typedef struct {
    char header[28];
    uint16_t count;
    uint16_t index;
    uint16_t window;
    uint8_t marks[LIST_MARKS];
    bool has_marks;
    SkyListRowCallback row_callback;
    void* row_context;
    SkyListIconCallback icon_callback; // CHANGED
    void* icon_context; // CHANGED
    SkyListTagCallback tag_callback; // CHANGED
    void* tag_context; // CHANGED
    SkyListHintCallback hint_callback; // CHANGED
    void* hint_context; // CHANGED
    SkyListStarCallback star_callback; // CHANGED: Stern fuer Favoriten
    void* star_context; // CHANGED
    uint32_t sel_tick; // CHANGED: Zeitpunkt, seit dem dieselbe Zeile gewaehlt ist
    bool button_style; // CHANGED: Zeilen als runde Knoepfe (Menues), sonst Liste
    char empty_1[28]; // CHANGED: Text, wenn die Liste leer ist (leer = "Nothing here")
    char empty_2[28];
    char empty_3[28];
} SkyListModel;

static bool row_marked(const SkyListModel* m, uint16_t index) {
    if(!m->has_marks) return false;
    if((index / 8U) >= LIST_MARKS) return false;
    return (m->marks[index / 8U] >> (index % 8U)) & 1U;
}

static void clamp_window(SkyListModel* m) {
    if(m->count == 0) {
        m->window = 0;
        m->index = 0;
        return;
    }
    if(m->index >= m->count) m->index = m->count - 1;

    if(m->index < m->window) {
        m->window = m->index;
    } else if(m->index >= m->window + LIST_ROWS) {
        m->window = (uint16_t)(m->index - LIST_ROWS + 1);
    }

    uint16_t max_window = (m->count > LIST_ROWS) ? (uint16_t)(m->count - LIST_ROWS) : 0;
    if(m->window > max_window) m->window = max_window;
}

static void sky_list_draw(Canvas* canvas, void* model) {
    SkyListModel* m = model;

    canvas_clear(canvas);

    canvas_draw_box(canvas, 0, 0, 128, LIST_HEADER_H);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontSecondary);

    // CHANGED: rechts steht der Text zur gewaehlten Zeile (z. B. das Spiel, ausgeschrieben), sonst die Position n/m;
    // links der Titel, so gekuerzt, dass beide Platz haben
    char right[32] = {0};
    if(m->count > 0) {
        if(m->tag_callback) m->tag_callback(m->tag_context, m->index, right, sizeof(right));
        if(!right[0]) snprintf(right, sizeof(right), "%u/%u", m->index + 1, m->count);
    }
    const uint8_t right_w = right[0] ? (uint8_t)(canvas_string_width(canvas, right) + 6) : 0;
    FuriString* title = furi_string_alloc_set_str(m->header);
    elements_string_fit_width(canvas, title, (uint8_t)(122 - right_w));
    canvas_draw_str(canvas, 3, LIST_HEADER_H - 3, furi_string_get_cstr(title));
    furi_string_free(title);
    if(right[0]) {
        canvas_draw_str_aligned(canvas, 125, LIST_HEADER_H - 3, AlignRight, AlignBottom, right);
    }
    canvas_set_color(canvas, ColorBlack);

    if(m->count == 0) {
        canvas_set_font(canvas, FontSecondary);
        if(m->empty_1[0]) {
            canvas_draw_str_aligned(canvas, 64, 25, AlignCenter, AlignCenter, m->empty_1);
            canvas_draw_str_aligned(canvas, 64, 38, AlignCenter, AlignCenter, m->empty_2);
            canvas_draw_str_aligned(canvas, 64, 50, AlignCenter, AlignCenter, m->empty_3);
        } else {
            canvas_draw_str_aligned(canvas, 64, 36, AlignCenter, AlignCenter, "Nothing here");
        }
        return;
    }

    for(uint8_t i = 0; i < LIST_ROWS; i++) {
        uint16_t index = (uint16_t)(m->window + i);
        if(index >= m->count) break;

        const uint8_t y = LIST_TOP + i * LIST_ROW_H;
        const bool selected = (index == m->index);

        char name[40] = {0};
        char badge[12] = {0};
        if(m->row_callback) {
            m->row_callback(m->row_context, index, name, sizeof(name), badge, sizeof(badge));
        }

        if(m->button_style) {
            // CHANGED: Menue-Zeilen als runde Knoepfe wie NFC und More; der gewaehlte ist gefuellt
            if(selected) {
                canvas_draw_rbox(canvas, 2, y, LIST_RIGHT - 3, LIST_ROW_H - 1, 3);
                canvas_set_color(canvas, ColorWhite);
            } else {
                canvas_draw_rframe(canvas, 2, y, LIST_RIGHT - 3, LIST_ROW_H - 1, 3);
            }
            canvas_set_font(canvas, FontSecondary);
            FuriString* button = furi_string_alloc_set_str(name);
            elements_string_fit_width(canvas, button, LIST_RIGHT - 14);
            canvas_draw_str_aligned(
                canvas,
                (LIST_RIGHT + 2) / 2,
                y + (LIST_ROW_H - 1) / 2,
                AlignCenter,
                AlignCenter,
                furi_string_get_cstr(button));
            furi_string_free(button);
            if(selected) canvas_set_color(canvas, ColorBlack);
            continue;
        }

        if(selected) {
            canvas_draw_box(canvas, 0, y, LIST_RIGHT, LIST_ROW_H);
            canvas_set_color(canvas, ColorWhite);
        }

        uint8_t text_x = 4;

        if(row_marked(m, index)) {
            canvas_draw_disc(canvas, 6, y + (LIST_ROW_H / 2), 2);
            text_x = 12;
        }

        // CHANGED: Element-Symbol 8 x 8 vor dem Namen (weiss in der gewaehlten Zeile, weil dort die Farbe weiss ist)
        if(m->icon_callback) {
            const int16_t element = m->icon_callback(m->icon_context, index);
            if(element >= 0 && element < SKY_ELEMENT_ICON_COUNT) {
                canvas_draw_xbm(canvas, text_x, y + 2, 8, 8, sky_icon_element[element]);
                text_x += 10;
            }
        }

        canvas_set_font(canvas, FontSecondary);

        // CHANGED: In der gewaehlten Zeile steht die Zahl nicht (sie steht in der Kopfzeile), dort erscheint nach einer Sekunde ein Hinweis
        if(selected && m->tag_callback) badge[0] = '\0';

        // CHANGED: Zahl (Badge) rechts am Rand der Zeile
        uint8_t badge_w = 0;
        uint8_t badge_right = LIST_RIGHT - 3;
        // CHANGED: Stern fuer Favoriten ganz rechts, die Zahl und der Hinweis rutschen nach links
        if(m->star_callback && m->star_callback(m->star_context, index)) {
            static const uint8_t star7[7] = {0x08, 0x1C, 0x7F, 0x3E, 0x1C, 0x36, 0x22};
            canvas_draw_xbm(canvas, badge_right - 6, y + (LIST_ROW_H - 7) / 2, 7, 7, star7);
            badge_right = (uint8_t)(badge_right - 9);
            badge_w = 9;
        }
        if(badge[0]) {
            badge_w = (uint8_t)(badge_w + canvas_string_width(canvas, badge) + 4);
            canvas_draw_str_aligned(
                canvas, badge_right, y + (LIST_ROW_H / 2), AlignRight, AlignCenter, badge);
        }

        if(selected && m->hint_callback && (furi_get_tick() - m->sel_tick) >= HINT_DELAY_MS) {
            char hint[16] = {0};
            m->hint_callback(m->hint_context, index, hint, sizeof(hint));
            if(hint[0]) {
                canvas_draw_str_aligned(
                    canvas, badge_right, y + (LIST_ROW_H / 2), AlignRight, AlignCenter, hint);
                badge_w = (uint8_t)(badge_w + canvas_string_width(canvas, hint) + 4);
            }
        }

        FuriString* label = furi_string_alloc_set_str(name);
        elements_string_fit_width(canvas, label, (uint8_t)(LIST_RIGHT - text_x - badge_w - 2));
        canvas_draw_str_aligned(
            canvas,
            text_x,
            y + (LIST_ROW_H / 2),
            AlignLeft,
            AlignCenter,
            furi_string_get_cstr(label));
        furi_string_free(label);

        if(selected) canvas_set_color(canvas, ColorBlack);
    }

    elements_scrollbar_pos(canvas, 126, LIST_TOP, 64 - LIST_TOP, m->index, m->count);
}

static bool sky_list_input(InputEvent* event, void* context) {
    SkyListView* instance = context;
    bool consumed = false;

    // CHANGED: langes OK
    if(event->type == InputTypeLong && event->key == InputKeyOk) {
        uint16_t index = 0;
        uint16_t count = 0;
        with_view_model(
            instance->view,
            SkyListModel * m,
            {
                index = m->index;
                count = m->count;
            },
            false);
        if(count > 0 && instance->long_callback) {
            instance->long_callback(index, instance->long_context);
            return true;
        }
        return false;
    }

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    // CHANGED: Rechts-Taste mit eigenem Rueckruf (z. B. Varianten zeigen)
    if(event->key == InputKeyRight && event->type == InputTypeShort && instance->right_callback) {
        uint16_t index = 0;
        uint16_t count = 0;
        with_view_model(
            instance->view,
            SkyListModel * m,
            {
                index = m->index;
                count = m->count;
            },
            false);
        UNUSED(count);
        instance->right_callback(index, instance->right_context); // CHANGED: auch bei leerer Liste
        return true;
    }

    if(event->key == InputKeyOk) {
        uint16_t index = 0;
        uint16_t count = 0;
        with_view_model(
            instance->view,
            SkyListModel * m,
            {
                index = m->index;
                count = m->count;
            },
            false);
        if(count > 0 && instance->select_callback) {
            instance->select_callback(index, instance->select_context);
        }
        return true;
    }

    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            if(m->count > 0) {
                switch(event->key) {
                case InputKeyUp:
                    m->index = (m->index == 0) ? (uint16_t)(m->count - 1) :
                                                 (uint16_t)(m->index - 1);
                    consumed = true;
                    break;
                case InputKeyDown:
                    m->index = (uint16_t)((m->index + 1) % m->count);
                    consumed = true;
                    break;
                case InputKeyLeft:
                    m->index = (m->index > LIST_ROWS) ? (uint16_t)(m->index - LIST_ROWS) : 0;
                    consumed = true;
                    break;
                case InputKeyRight:
                    m->index = (uint16_t)(m->index + LIST_ROWS);
                    if(m->index >= m->count) m->index = (uint16_t)(m->count - 1);
                    consumed = true;
                    break;
                default:
                    break;
                }

                clamp_window(m);
            }
            if(consumed) m->sel_tick = furi_get_tick(); // CHANGED
        },
        consumed);

    return consumed;
}

SkyListView* sky_list_alloc(void) {
    SkyListView* instance = malloc(sizeof(SkyListView));
    instance->select_callback = NULL;
    instance->select_context = NULL;
    instance->long_callback = NULL;
    instance->long_context = NULL;
    instance->right_callback = NULL;
    instance->right_context = NULL;
    instance->icon_callback = NULL;
    instance->icon_context = NULL;
    instance->tag_callback = NULL;
    instance->tag_context = NULL;
    instance->hint_callback = NULL;
    instance->hint_context = NULL;
    instance->row_callback = NULL;
    instance->row_context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyListModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_list_draw);
    view_set_input_callback(instance->view, sky_list_input);

    return instance;
}

void sky_list_free(SkyListView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_list_get_view(SkyListView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_list_set_hint_callback(SkyListView* instance, SkyListHintCallback callback, void* context) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            m->hint_callback = callback;
            m->hint_context = context;
            m->sel_tick = furi_get_tick();
        },
        true);
}

void sky_list_tick(SkyListView* instance) {
    furi_assert(instance);
    with_view_model(instance->view, SkyListModel * m, { UNUSED(m); }, true);
}

void sky_list_set_tag_callback(SkyListView* instance, SkyListTagCallback callback, void* context) {
    furi_assert(instance);
    instance->tag_callback = callback;
    instance->tag_context = context;
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            m->tag_callback = callback;
            m->tag_context = context;
        },
        true);
}

void sky_list_set_icon_callback(SkyListView* instance, SkyListIconCallback callback, void* context) {
    furi_assert(instance);
    instance->icon_callback = callback;
    instance->icon_context = context;
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            m->icon_callback = callback;
            m->icon_context = context;
        },
        true);
}

void sky_list_set_right_callback(
    SkyListView* instance,
    SkyListRightCallback callback,
    void* context) {
    furi_assert(instance);
    instance->right_callback = callback;
    instance->right_context = context;
}

void sky_list_set_long_callback(SkyListView* instance, SkyListLongCallback callback, void* context) {
    furi_assert(instance);
    instance->long_callback = callback;
    instance->long_context = context;
}

void sky_list_set_select_callback(
    SkyListView* instance,
    SkyListSelectCallback callback,
    void* context) {
    furi_assert(instance);
    instance->select_callback = callback;
    instance->select_context = context;
}

void sky_list_set_row_callback(SkyListView* instance, SkyListRowCallback callback, void* context) {
    furi_assert(instance);
    instance->row_callback = callback;
    instance->row_context = context;
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            m->row_callback = callback;
            m->row_context = context;
        },
        true);
}

void sky_list_set_header(SkyListView* instance, const char* header) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            strncpy(m->header, header, sizeof(m->header) - 1);
            m->header[sizeof(m->header) - 1] = '\0';
        },
        true);
}

void sky_list_set_count(SkyListView* instance, uint16_t count) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            m->count = count;
            clamp_window(m);
        },
        true);
}

void sky_list_set_index(SkyListView* instance, uint16_t index) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            m->index = index;
            clamp_window(m);
            m->sel_tick = furi_get_tick(); // CHANGED
        },
        true);
}

uint16_t sky_list_get_index(SkyListView* instance) {
    furi_assert(instance);
    uint16_t index = 0;
    with_view_model(instance->view, SkyListModel * m, { index = m->index; }, false);
    return index;
}

void sky_list_set_marks(SkyListView* instance, const uint8_t* marks, size_t size) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            if(marks && size) {
                memset(m->marks, 0, sizeof(m->marks));
                memcpy(m->marks, marks, MIN(size, sizeof(m->marks)));
                m->has_marks = true;
            } else {
                m->has_marks = false;
            }
        },
        true);
}

void sky_list_set_empty_text(
    SkyListView* instance,
    const char* line_1,
    const char* line_2,
    const char* line_3) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            strlcpy(m->empty_1, line_1 ? line_1 : "", sizeof(m->empty_1));
            strlcpy(m->empty_2, line_2 ? line_2 : "", sizeof(m->empty_2));
            strlcpy(m->empty_3, line_3 ? line_3 : "", sizeof(m->empty_3));
        },
        true);
}

void sky_list_set_button_style(SkyListView* instance, bool button_style) {
    furi_assert(instance);
    with_view_model(instance->view, SkyListModel * m, { m->button_style = button_style; }, true);
}

void sky_list_set_star_callback(SkyListView* instance, SkyListStarCallback callback, void* context) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyListModel * m,
        {
            m->star_callback = callback;
            m->star_context = context;
        },
        true);
}
