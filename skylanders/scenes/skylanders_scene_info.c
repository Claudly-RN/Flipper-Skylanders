// CHANGED: Info-Bildschirm (new, not part of the original app): Zahl der gespeicherten Figuren pro Spiel.
#include "../skylanders_i.h"
#include "skylanders_scene.h"

void skylanders_scene_info_on_enter(void* context) {
    SkylandersApp* app = context;

    skylanders_scan_stored(app);

    uint16_t per_game[SkyGameCount] = {0};
    uint16_t other = 0;
    for(uint16_t i = 0; i < app->stored_count; i++) {
        const uint32_t key = app->stored_keys[i];
        const SkyCatalogEntry* entry = sky_catalog_find((uint16_t)(key >> 16), key & 0xFFFF);
        if(entry && entry->game < SkyGameCount) {
            per_game[entry->game]++;
        } else {
            other++;
        }
    }

    char text[280];
    snprintf(
        text,
        sizeof(text),
        "Stored: %u of %u\nSSA %u  Giants %u  Swap %u\nTrap %u  SC %u  Imag %u\nOther %u\napps_data/skylanders",
        app->stored_count,
        sky_catalog_entry_total,
        per_game[SkyGameSpyrosAdv],
        per_game[SkyGameGiants],
        per_game[SkyGameSwapForce],
        per_game[SkyGameTrapTeam],
        per_game[SkyGameSuperchargers],
        per_game[SkyGameImaginators],
        other);

    widget_reset(app->widget);
    widget_add_string_element(app->widget, 64, 6, AlignCenter, AlignCenter, FontPrimary, "Info");
    widget_add_text_box_element(app->widget, 0, 13, 128, 51, AlignLeft, AlignTop, text, false);

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewWidget);
}

bool skylanders_scene_info_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void skylanders_scene_info_on_exit(void* context) {
    SkylandersApp* app = context;
    widget_reset(app->widget);
}
