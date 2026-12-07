#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_swap_refresh(SkylandersApp* app) {
    skylanders_swap_update_combo(app);

    for(uint8_t row = 0; row < SKY_SWAP_ROW_COUNT; row++) {
        char name[28];
        skylanders_swap_row_name(app, row, name, sizeof(name));

        const SkyCatalogEntry* entry = skylanders_swap_entry(app, row);
        sky_swap_set_row(
            app->swap, row, name, entry ? sky_element_name((SkyElement)entry->element) : "");
        sky_swap_set_stored(
            app->swap, row, entry ? skylanders_is_stored(app, entry->id, entry->variant) : false);
    }

    sky_swap_set_combo(app->swap, app->swap_combo);
}

static void skylanders_scene_swap_callback(SkySwapEvent event, uint8_t row, void* context) {
    SkylandersApp* app = context;

    if(event == SkySwapEventConfirm) {
        app->swap_active = row;
        view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventSwapConfirm);
        return;
    }

    const uint16_t count = app->swap_half_count[row];
    if(count == 0) return;

    if(event == SkySwapEventNext) {
        app->swap_choice[row] = (uint16_t)((app->swap_choice[row] + 1) % count);
    } else {
        app->swap_choice[row] = (app->swap_choice[row] == 0) ?
                                    (uint16_t)(count - 1) :
                                    (uint16_t)(app->swap_choice[row] - 1);
    }

    skylanders_scene_swap_refresh(app);
}

void skylanders_scene_swap_on_enter(void* context) {
    SkylandersApp* app = context;

    app->swap_mode = false;

    skylanders_swap_collect(app);
    skylanders_scan_stored(app);
    skylanders_scene_swap_refresh(app);

    sky_swap_set_callback(app->swap, skylanders_scene_swap_callback, app);
    sky_swap_set_focus(app->swap, SKY_SWAP_ROW_BOTTOM);

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewSwap);
}

bool skylanders_scene_swap_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom &&
       event.event == SkylandersCustomEventSwapConfirm) {
        app->swap_mode = true;
        const uint8_t chosen = app->swap_active;

        for(uint8_t row = 0; row < SKY_SWAP_ROW_COUNT; row++) {
            app->swap_active = row;
            skylanders_load_figure(app);
            if(!app->figure_stored) skylanders_save_figure(app);
        }

        app->swap_active = chosen;
        skylanders_load_figure(app);
        scene_manager_next_scene(app->scene_manager, SkylandersSceneEmulate);
        return true;
    }

    return false;
}

void skylanders_scene_swap_on_exit(void* context) {
    UNUSED(context);
}
