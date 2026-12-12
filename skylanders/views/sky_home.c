// CHANGED: Hauptmenue von Skylanders als Kachel-Raster 3 x 2 mit Beschriftungsleiste (new).
#include "sky_home.h"
#include "../helpers/sky_icons.h"

#include <furi.h>
#include <gui/elements.h>

#define HOME_COLS   (3)
#define HOME_ROWS   (2)
#define HOME_TILE_W (40)
#define HOME_TILE_H (23)
#define HOME_X0     (2)
#define HOME_Y0     (1)
#define HOME_STEP_X (42)
#define HOME_STEP_Y (24)
#define HOME_BAR_Y  (50)

struct SkyHomeView {
    View* view;
    SkyHomeCallback callback;
    void* context;
};

typedef struct {
    uint8_t focus;
    char subtitle[SkyHomeTileCount][12];
} SkyHomeModel;

static const char* const home_labels[SkyHomeTileCount] = {
    "Index",
    "Emulate",
    "Import/Export",
    "Tools",
    "Favorites",
    "Superchargers",
};

static const uint8_t* home_icon(SkyHomeTile tile) {
    switch(tile) {
    case SkyHomeTileIndex:
        return sky_icon_tile_index;
    case SkyHomeTileEmulate:
        return sky_icon_tile_emulate;
    case SkyHomeTileArchive:
        return sky_icon_tile_archive;
    case SkyHomeTileTools:
        return sky_icon_tile_tools;
    case SkyHomeTileFavorites:
        return sky_icon_tile_favorites;
    case SkyHomeTileSuperchargers:
        return sky_icon_tile_superchargers;
    default:
        return NULL;
    }
}

// CHANGED: Groesse des Symbols (Index 16 x 14, Emulate 18 x 14, die uebrigen 16 x 16)
static void home_icon_size(SkyHomeTile tile, uint8_t* w, uint8_t* h) {
    *w = 16;
    *h = 16;
    if(tile == SkyHomeTileIndex) {
        *h = 14;
    } else if(tile == SkyHomeTileEmulate) {
        *w = 18;
        *h = 14;
    }
}

// Gestrichelter Rahmen fuer die Platzhalter
static void draw_dashed_frame(Canvas* canvas, uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    for(uint8_t i = 2; i < w - 2; i += 3) {
        canvas_draw_dot(canvas, x + i, y);
        canvas_draw_dot(canvas, x + i, y + h - 1);
    }
    for(uint8_t i = 2; i < h - 2; i += 3) {
        canvas_draw_dot(canvas, x, y + i);
        canvas_draw_dot(canvas, x + w - 1, y + i);
    }
}

static void sky_home_draw(Canvas* canvas, void* model) {
    SkyHomeModel* m = model;

    canvas_clear(canvas);

    for(uint8_t i = 0; i < SkyHomeTileCount; i++) {
        const uint8_t col = i % HOME_COLS;
        const uint8_t row = i / HOME_COLS;
        const uint8_t x = HOME_X0 + col * HOME_STEP_X;
        const uint8_t y = HOME_Y0 + row * HOME_STEP_Y;
        const uint8_t* icon = home_icon(i);
        const bool selected = (m->focus == i);

        if(selected) {
            canvas_draw_rbox(canvas, x, y, HOME_TILE_W, HOME_TILE_H, 3);
            canvas_set_color(canvas, ColorWhite);
        } else if(!icon) {
            draw_dashed_frame(canvas, x, y, HOME_TILE_W, HOME_TILE_H);
        } else {
            canvas_draw_rframe(canvas, x, y, HOME_TILE_W, HOME_TILE_H, 3);
        }

        if(icon) {
            // mittig in der Kachel (waagrecht und senkrecht)
            uint8_t icon_w, icon_h;
            home_icon_size(i, &icon_w, &icon_h);
            canvas_draw_xbm(
                canvas,
                x + (HOME_TILE_W - icon_w) / 2,
                y + (HOME_TILE_H - icon_h) / 2,
                icon_w,
                icon_h,
                icon);
        }
        canvas_set_color(canvas, ColorBlack);
    }

    canvas_draw_line(canvas, 0, HOME_BAR_Y, 127, HOME_BAR_Y);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 4, 57, AlignLeft, AlignCenter, home_labels[m->focus]);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 124, 57, AlignRight, AlignCenter, m->subtitle[m->focus]);
}

static bool sky_home_input(InputEvent* event, void* context) {
    SkyHomeView* instance = context;

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    if(event->key == InputKeyOk) {
        uint8_t focus = 0;
        with_view_model(instance->view, SkyHomeModel * m, { focus = m->focus; }, false);
        if(instance->callback) instance->callback((SkyHomeTile)focus, instance->context);
        return true;
    }

    bool consumed = false;
    with_view_model(
        instance->view,
        SkyHomeModel * m,
        {
            uint8_t col = m->focus % HOME_COLS;
            uint8_t row = m->focus / HOME_COLS;
            switch(event->key) {
            case InputKeyLeft:
                col = (col == 0) ? HOME_COLS - 1 : col - 1;
                consumed = true;
                break;
            case InputKeyRight:
                col = (col + 1) % HOME_COLS;
                consumed = true;
                break;
            case InputKeyUp:
            case InputKeyDown:
                row = (row + 1) % HOME_ROWS;
                consumed = true;
                break;
            default:
                break;
            }
            m->focus = row * HOME_COLS + col;
        },
        consumed);

    return consumed;
}

SkyHomeView* sky_home_alloc(void) {
    SkyHomeView* instance = malloc(sizeof(SkyHomeView));
    instance->callback = NULL;
    instance->context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyHomeModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_home_draw);
    view_set_input_callback(instance->view, sky_home_input);

    with_view_model(instance->view, SkyHomeModel * m, { m->focus = SkyHomeTileIndex; }, false);

    return instance;
}

void sky_home_free(SkyHomeView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_home_get_view(SkyHomeView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_home_set_callback(SkyHomeView* instance, SkyHomeCallback callback, void* context) {
    furi_assert(instance);
    instance->callback = callback;
    instance->context = context;
}

void sky_home_set_selected(SkyHomeView* instance, uint8_t index) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyHomeModel * m,
        {
            if(index < SkyHomeTileCount) m->focus = index;
        },
        true);
}

uint8_t sky_home_get_selected(SkyHomeView* instance) {
    furi_assert(instance);
    uint8_t focus = 0;
    with_view_model(instance->view, SkyHomeModel * m, { focus = m->focus; }, false);
    return focus;
}

void sky_home_set_subtitle(SkyHomeView* instance, SkyHomeTile tile, const char* text) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyHomeModel * m,
        {
            if(tile < SkyHomeTileCount) {
                strncpy(m->subtitle[tile], text, sizeof(m->subtitle[tile]) - 1);
                m->subtitle[tile][sizeof(m->subtitle[tile]) - 1] = '\0';
            }
        },
        true);
}
