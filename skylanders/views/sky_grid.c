// CHANGED: Raster zum Auswaehlen (Element, Spiel) mit Beschriftungsleiste unten (new, not part of the original app).
#include "sky_grid.h"

#include <furi.h>
#include <gui/elements.h>

#define GRID_Y0    (2)
#define GRID_BAR_Y (50)

struct SkyGridView {
    View* view;
    SkyGridCallback callback;
    void* context;
};

typedef struct {
    const uint8_t* icon[SKY_GRID_MAX_ITEMS];
    const uint8_t* icon8[SKY_GRID_MAX_ITEMS]; // nur im benannten Modus
    char label[SKY_GRID_MAX_ITEMS][8];
    char name[SKY_GRID_MAX_ITEMS][24];
    uint16_t count[SKY_GRID_MAX_ITEMS];
    uint8_t cols;
    uint8_t rows;
    uint8_t tile_w;
    uint8_t tile_h;
    uint8_t focus;
    bool named; // benannte Kacheln ohne Leiste unten
} SkyGridModel;

static uint8_t grid_items(const SkyGridModel* m) {
    return (uint8_t)MIN((unsigned)m->cols * m->rows, (unsigned)SKY_GRID_MAX_ITEMS);
}

static void sky_grid_draw(Canvas* canvas, void* model) {
    SkyGridModel* m = model;

    canvas_clear(canvas);

    const uint8_t x0 = (uint8_t)((128 - m->cols * m->tile_w) / 2);
    const uint8_t n = grid_items(m);

    if(m->named) {
        // Benannte Kacheln: Rahmen, Symbol 8 x 8 links, Name, Zahl rechts
        canvas_set_font(canvas, FontSecondary);
        for(uint8_t i = 0; i < n; i++) {
            const uint8_t x = x0 + (i % m->cols) * m->tile_w;
            const uint8_t y = 2 + (i / m->cols) * m->tile_h;
            const bool selected = (m->focus == i);

            if(selected) {
                canvas_draw_rbox(canvas, x, y, m->tile_w - 2, m->tile_h - 1, 2);
                canvas_set_color(canvas, ColorWhite);
            } else {
                canvas_draw_rframe(canvas, x, y, m->tile_w - 2, m->tile_h - 1, 2);
            }

            if(m->icon8[i]) canvas_draw_xbm(canvas, x + 3, y + 1, 8, 8, m->icon8[i]);
            canvas_draw_str_aligned(
                canvas, x + 14, y + m->tile_h / 2, AlignLeft, AlignCenter, m->name[i]);
            char buf[8];
            snprintf(buf, sizeof(buf), "%u", m->count[i]);
            canvas_draw_str_aligned(
                canvas, x + m->tile_w - 6, y + m->tile_h / 2, AlignRight, AlignCenter, buf);
            canvas_set_color(canvas, ColorBlack);
        }
        return;
    }

    for(uint8_t i = 0; i < n; i++) {
        const uint8_t x = x0 + (i % m->cols) * m->tile_w;
        const uint8_t y = GRID_Y0 + (i / m->cols) * m->tile_h;
        const bool selected = (m->focus == i);
        const bool empty = (m->count[i] == 0);

        if(selected) {
            canvas_draw_rbox(canvas, x, y, m->tile_w - 1, m->tile_h - 1, 3);
            canvas_set_color(canvas, ColorWhite);
        }

        if(m->icon[i] && !empty) {
            canvas_draw_xbm(
                canvas,
                x + (m->tile_w - 1 - 16) / 2,
                y + (m->tile_h - 1 - 16) / 2,
                16,
                16,
                m->icon[i]);
        } else if(m->icon[i]) {
            canvas_draw_dot(
                canvas, x + (m->tile_w - 1) / 2, y + (m->tile_h - 1) / 2); // leer: nur ein Punkt
        } else {
            canvas_set_font(canvas, FontSecondary);
            canvas_draw_str_aligned(
                canvas,
                x + (m->tile_w - 1) / 2,
                y + (m->tile_h - 1) / 2,
                AlignCenter,
                AlignCenter,
                m->label[i]);
        }
        canvas_set_color(canvas, ColorBlack);
    }

    // Leiste unten: Name der gewaehlten Kachel links, Zahl rechts
    canvas_draw_line(canvas, 0, GRID_BAR_Y, 127, GRID_BAR_Y);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 4, 57, AlignLeft, AlignCenter, m->name[m->focus]);
    char buf[8];
    snprintf(buf, sizeof(buf), "%u", m->count[m->focus]);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 124, 57, AlignRight, AlignCenter, buf);
}

static bool sky_grid_input(InputEvent* event, void* context) {
    SkyGridView* instance = context;

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    if(event->key == InputKeyOk) {
        uint8_t focus = 0;
        uint16_t count = 0;
        with_view_model(
            instance->view,
            SkyGridModel * m,
            {
                focus = m->focus;
                count = m->count[focus];
            },
            false);
        if(count > 0 && instance->callback) instance->callback(focus, instance->context);
        return true;
    }

    bool consumed = false;
    with_view_model(
        instance->view,
        SkyGridModel * m,
        {
            const uint8_t n = grid_items(m);
            uint8_t col = m->focus % m->cols;
            uint8_t row = m->focus / m->cols;
            switch(event->key) {
            case InputKeyLeft:
                col = (col == 0) ? m->cols - 1 : col - 1;
                consumed = true;
                break;
            case InputKeyRight:
                col = (col + 1) % m->cols;
                consumed = true;
                break;
            case InputKeyUp:
                row = (row == 0) ? m->rows - 1 : row - 1;
                consumed = true;
                break;
            case InputKeyDown:
                row = (row + 1) % m->rows;
                consumed = true;
                break;
            default:
                break;
            }
            if(consumed && (row * m->cols + col) < n) m->focus = row * m->cols + col;
        },
        consumed);

    return consumed;
}

SkyGridView* sky_grid_alloc(void) {
    SkyGridView* instance = malloc(sizeof(SkyGridView));
    instance->callback = NULL;
    instance->context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyGridModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_grid_draw);
    view_set_input_callback(instance->view, sky_grid_input);

    return instance;
}

void sky_grid_free(SkyGridView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_grid_get_view(SkyGridView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_grid_set_callback(SkyGridView* instance, SkyGridCallback callback, void* context) {
    furi_assert(instance);
    instance->callback = callback;
    instance->context = context;
}

void sky_grid_setup(
    SkyGridView* instance,
    uint8_t cols,
    uint8_t rows,
    uint8_t tile_w,
    uint8_t tile_h) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyGridModel * m,
        {
            memset(m, 0, sizeof(SkyGridModel));
            m->cols = cols;
            m->rows = rows;
            m->tile_w = tile_w;
            m->tile_h = tile_h;
        },
        true);
}

void sky_grid_setup_named(SkyGridView* instance, uint8_t cols, uint8_t rows) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyGridModel * m,
        {
            memset(m, 0, sizeof(SkyGridModel));
            m->cols = cols;
            m->rows = rows;
            m->tile_w = (uint8_t)(128 / cols);
            m->tile_h = (uint8_t)(60 / rows);
            m->named = true;
        },
        true);
}

void sky_grid_set_named_item(
    SkyGridView* instance,
    uint8_t index,
    const uint8_t* icon8,
    const char* name,
    uint16_t count) {
    furi_assert(instance);
    if(index >= SKY_GRID_MAX_ITEMS) return;
    with_view_model(
        instance->view,
        SkyGridModel * m,
        {
            m->icon8[index] = icon8;
            strncpy(m->name[index], name, sizeof(m->name[index]) - 1);
            m->name[index][sizeof(m->name[index]) - 1] = '\0';
            m->count[index] = count;
        },
        true);
}

void sky_grid_set_item(
    SkyGridView* instance,
    uint8_t index,
    const uint8_t* icon16,
    const char* label,
    const char* name,
    uint16_t count) {
    furi_assert(instance);
    if(index >= SKY_GRID_MAX_ITEMS) return;
    with_view_model(
        instance->view,
        SkyGridModel * m,
        {
            m->icon[index] = icon16;
            strncpy(m->label[index], label, sizeof(m->label[index]) - 1);
            m->label[index][sizeof(m->label[index]) - 1] = '\0';
            strncpy(m->name[index], name, sizeof(m->name[index]) - 1);
            m->name[index][sizeof(m->name[index]) - 1] = '\0';
            m->count[index] = count;
        },
        true);
}

void sky_grid_set_selected(SkyGridView* instance, uint8_t index) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyGridModel * m,
        {
            if(index < grid_items(m)) m->focus = index;
        },
        true);
}

uint8_t sky_grid_get_selected(SkyGridView* instance) {
    furi_assert(instance);
    uint8_t focus = 0;
    with_view_model(instance->view, SkyGridModel * m, { focus = m->focus; }, false);
    return focus;
}
