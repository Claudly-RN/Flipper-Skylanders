// CHANGED: Emulate-Menue von Skylanders: 4 Kacheln (Skylanders, Swap Force, Items, Packs). Bei viraya:
// 3 Ordner und zwei Knoepfe unten (Scan, Swap). Die Zahl steht rechts oben, das Symbol links, der Name unten.
#include "sky_folders.h"
#include "../helpers/sky_icons.h"

#include <furi.h>
#include <gui/elements.h>

#define TILE_COUNT  (4)
#define TILE_COLS   (2)
#define TILE_W      (62)
#define TILE_H      (29)
#define TILE_X0     (2)
#define TILE_Y0     (2)
#define TILE_STEP_X (64)
#define TILE_STEP_Y (31)

// Reihenfolge der Kacheln: oben links Skylanders, oben rechts Swap Force, unten links Items, unten rechts Packs
#define TILE_SKYLANDERS (0)
#define TILE_SWAP       (1)
#define TILE_ITEMS      (2)
#define TILE_PACKS      (3)

struct SkyFoldersView {
    View* view;
    SkyFoldersCallback callback;
    void* context;
};

typedef struct {
    uint16_t count[TILE_COUNT];
    uint8_t focus;
} SkyFoldersModel;

static const char* const tile_labels[TILE_COUNT] = {"Skylanders", "Swap Force", "Items", "Packs"};

static const uint8_t* tile_icon(uint8_t tile) {
    switch(tile) {
    case TILE_SKYLANDERS:
        return sky_icon_tile_skylanders;
    case TILE_SWAP:
        return sky_icon_tile_swap;
    case TILE_ITEMS:
        return sky_icon_tile_items;
    default:
        return sky_icon_tile_packs;
    }
}

static void sky_folders_draw(Canvas* canvas, void* model) {
    SkyFoldersModel* m = model;

    canvas_clear(canvas);

    for(uint8_t i = 0; i < TILE_COUNT; i++) {
        const uint8_t x = TILE_X0 + (i % TILE_COLS) * TILE_STEP_X;
        const uint8_t y = TILE_Y0 + (i / TILE_COLS) * TILE_STEP_Y;

        if(m->focus == i) {
            canvas_draw_rbox(canvas, x, y, TILE_W, TILE_H, 3);
            canvas_set_color(canvas, ColorWhite);
        } else {
            canvas_draw_rframe(canvas, x, y, TILE_W, TILE_H, 3);
        }

        // Symbol links oben, Zahl rechts oben (rechtsbuendig, kann das Symbol nicht erreichen)
        canvas_draw_xbm(canvas, x + 5, y + 3, 16, 16, tile_icon(i));

        char buf[8];
        snprintf(buf, sizeof(buf), "%u", m->count[i]);
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, x + TILE_W - 5, y + 10, AlignRight, AlignCenter, buf);

        // Name unten
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str_aligned(canvas, x + 5, y + 23, AlignLeft, AlignCenter, tile_labels[i]);

        canvas_set_color(canvas, ColorBlack);
    }
}

static bool sky_folders_input(InputEvent* event, void* context) {
    SkyFoldersView* instance = context;

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;

    if(event->key == InputKeyOk) {
        uint8_t focus = 0;
        with_view_model(instance->view, SkyFoldersModel * m, { focus = m->focus; }, false);

        if(instance->callback) {
            int32_t result = 0;
            if(focus == TILE_SWAP) {
                result = SKY_FOLDERS_ACTION_SWAP;
            } else if(focus == TILE_ITEMS) {
                result = 1;
            } else if(focus == TILE_PACKS) {
                result = 2;
            }
            instance->callback(result, instance->context);
        }
        return true;
    }

    bool consumed = false;
    with_view_model(
        instance->view,
        SkyFoldersModel * m,
        {
            uint8_t col = m->focus % TILE_COLS;
            uint8_t row = m->focus / TILE_COLS;
            switch(event->key) {
            case InputKeyLeft:
            case InputKeyRight:
                col = (col + 1) % TILE_COLS;
                consumed = true;
                break;
            case InputKeyUp:
            case InputKeyDown:
                row = (row + 1) % 2;
                consumed = true;
                break;
            default:
                break;
            }
            m->focus = row * TILE_COLS + col;
        },
        consumed);

    return consumed;
}

SkyFoldersView* sky_folders_alloc(void) {
    SkyFoldersView* instance = malloc(sizeof(SkyFoldersView));
    instance->callback = NULL;
    instance->context = NULL;

    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyFoldersModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_folders_draw);
    view_set_input_callback(instance->view, sky_folders_input);

    return instance;
}

void sky_folders_free(SkyFoldersView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_folders_get_view(SkyFoldersView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_folders_set_callback(SkyFoldersView* instance, SkyFoldersCallback callback, void* context) {
    furi_assert(instance);
    instance->callback = callback;
    instance->context = context;
}

void sky_folders_set_folder(
    SkyFoldersView* instance,
    uint8_t index,
    const char* name,
    const char* short_name,
    uint16_t count) {
    furi_assert(instance);
    UNUSED(name);
    UNUSED(short_name);
    // Kategorie 0 -> Kachel Skylanders, 1 -> Items, 2 -> Packs
    static const uint8_t tile_of_category[3] = {TILE_SKYLANDERS, TILE_ITEMS, TILE_PACKS};
    if(index >= 3) return;
    with_view_model(
        instance->view, SkyFoldersModel * m, { m->count[tile_of_category[index]] = count; }, true);
}

void sky_folders_set_swap_count(SkyFoldersView* instance, uint16_t count) {
    furi_assert(instance);
    with_view_model(instance->view, SkyFoldersModel * m, { m->count[TILE_SWAP] = count; }, true);
}

void sky_folders_set_selected(SkyFoldersView* instance, uint8_t index) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyFoldersModel * m,
        {
            if(index < TILE_COUNT) m->focus = index;
        },
        true);
}

uint8_t sky_folders_get_selected(SkyFoldersView* instance) {
    furi_assert(instance);
    uint8_t focus = 0;
    with_view_model(instance->view, SkyFoldersModel * m, { focus = m->focus; }, false);
    return focus;
}
