#include "sky_scan.h"
#include "../helpers/sky_icons.h"

#include <furi.h>
#include <gui/elements.h>

#define SCAN_HEADER_H (12)
#define SCAN_CX       (24)
#define SCAN_CY       (32)
#define SCAN_TEXT_X   (48)

struct SkyScanView {
    View* view;
};

typedef struct {
    uint8_t phase;
    uint8_t anim;
    uint8_t uid[4];
} SkyScanModel;

static void sky_scan_draw(Canvas* canvas, void* model) {
    SkyScanModel* m = model;

    canvas_clear(canvas);

    // Kopfleiste wie bei der NFC-Emulation (gefuellt)
    canvas_draw_box(canvas, 0, 0, 128, SCAN_HEADER_H);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, SCAN_HEADER_H / 2, AlignCenter, AlignCenter, "NFC SCAN");
    canvas_set_color(canvas, ColorBlack);

    // Symbol: kleine Statue in der Mitte, darum Wellen (suchen: laufen nach aussen; erkannt: fester Ring)
    canvas_draw_xbm(canvas, SCAN_CX - 8, SCAN_CY - 8, 16, 16, sky_icon_tile_skylanders);
    if(m->phase == 0) {
        for(uint8_t ring = 0; ring < 3; ring++) {
            if(((m->anim + ring) % 4) != 0) {
                canvas_draw_circle(canvas, SCAN_CX, SCAN_CY, (uint8_t)(12 + ring * 3));
            }
        }
    } else if(m->phase == 3) {
        canvas_draw_circle(canvas, SCAN_CX, SCAN_CY, 13);
        // Kreuz: keine Skylanders-Karte
        canvas_draw_line(canvas, SCAN_CX - 18, SCAN_CY - 18, SCAN_CX - 12, SCAN_CY - 12);
        canvas_draw_line(canvas, SCAN_CX - 18, SCAN_CY - 12, SCAN_CX - 12, SCAN_CY - 18);
    } else {
        // erkannt oder lesend: doppelter, fester Ring und Haken
        canvas_draw_circle(canvas, SCAN_CX, SCAN_CY, 13);
        canvas_draw_circle(canvas, SCAN_CX, SCAN_CY, 14);
        canvas_draw_line(canvas, SCAN_CX - 20, SCAN_CY - 14, SCAN_CX - 17, SCAN_CY - 11);
        canvas_draw_line(canvas, SCAN_CX - 17, SCAN_CY - 11, SCAN_CX - 12, SCAN_CY - 18);
    }

    canvas_set_font(canvas, FontSecondary);
    char buf[24];
    switch(m->phase) {
    case 0:
        canvas_draw_str(canvas, SCAN_TEXT_X, 28, "Searching...");
        canvas_draw_str(canvas, SCAN_TEXT_X, 40, "Hold figure");
        canvas_draw_str(canvas, SCAN_TEXT_X, 50, "on the back");
        break;
    case 1:
    case 2:
        canvas_draw_str(canvas, SCAN_TEXT_X, 26, (m->phase == 1) ? "Found!" : "Reading...");
        snprintf(
            buf, sizeof(buf), "UID %02X%02X%02X%02X", m->uid[0], m->uid[1], m->uid[2], m->uid[3]);
        canvas_draw_str(canvas, SCAN_TEXT_X, 37, buf);
        // Fortschrittsbalken: laeuft, solange gelesen wird
        canvas_draw_frame(canvas, SCAN_TEXT_X, 42, 74, 6);
        {
            const uint8_t width = (uint8_t)(6 + (m->anim % 10) * 6);
            canvas_draw_box(canvas, SCAN_TEXT_X + 1, 43, (width > 72) ? 72 : width, 4);
        }
        break;
    default:
        canvas_draw_str(canvas, SCAN_TEXT_X, 28, "Unknown tag");
        canvas_draw_str(canvas, SCAN_TEXT_X, 40, "Not a figure");
        canvas_draw_str(canvas, SCAN_TEXT_X, 50, "Keep trying");
        break;
    }

    canvas_draw_line(canvas, 0, 51, 127, 51);
    canvas_draw_str_aligned(canvas, 64, 58, AlignCenter, AlignCenter, "Back: cancel");
}

SkyScanView* sky_scan_alloc(void) {
    SkyScanView* instance = malloc(sizeof(SkyScanView));
    instance->view = view_alloc();
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(SkyScanModel));
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, sky_scan_draw);
    return instance;
}

void sky_scan_free(SkyScanView* instance) {
    furi_assert(instance);
    view_free(instance->view);
    free(instance);
}

View* sky_scan_get_view(SkyScanView* instance) {
    furi_assert(instance);
    return instance->view;
}

void sky_scan_update(SkyScanView* instance, uint8_t phase, const uint8_t uid[4]) {
    furi_assert(instance);
    with_view_model(
        instance->view,
        SkyScanModel * m,
        {
            m->phase = phase;
            m->anim++;
            if(uid) memcpy(m->uid, uid, 4);
        },
        true);
}
