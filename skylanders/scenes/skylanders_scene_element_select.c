// CHANGED: Auswahl des Elements als Raster aus Symbolen (alle Skylanders-Figuren oder nach Spiel gefiltert). New, not part of the original app.
#include "../skylanders_i.h"
#include "skylanders_scene.h"
#include "../helpers/sky_icons.h"

static uint16_t groups_for_element(SkylandersApp* app, uint8_t element) {
    uint16_t n = 0;
    const uint16_t total = sky_catalog_category_groups(SkyCategorySkylanders);
    for(uint16_t g = 0; g < total; g++) {
        const SkyCatalogGroup* group = sky_catalog_group(SkyCategorySkylanders, g);
        if(!group) continue;
        if(element != SKY_FILTER_ALL && group->element != element) continue;
        if(app->filter_game != SKY_FILTER_ALL &&
           !skylanders_group_has_game(group, app->filter_game)) {
            continue;
        }
        n++;
    }
    return n;
}

static void element_select_callback(uint8_t index, void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventGridBase + index);
}

void skylanders_scene_element_select_on_enter(void* context) {
    SkylandersApp* app = context;

    app->category = SkyCategorySkylanders;

    // CHANGED: benannte Kacheln, je Element alle Skylanders aus allen Spielen (oder nur dem gewaehlten Spiel)
    sky_grid_setup_named(app->grid, 2, 6);
    for(uint8_t element = 0; element < SKY_ELEMENT_ICON_COUNT; element++) {
        sky_grid_set_named_item(
            app->grid,
            element,
            sky_icon_element[element],
            sky_element_name((SkyElement)element),
            groups_for_element(app, element));
    }
    sky_grid_set_callback(app->grid, element_select_callback, app);
    sky_grid_set_selected(
        app->grid,
        (uint8_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneElementSelect));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewGrid);
}

bool skylanders_scene_element_select_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;
    if(event.event < SkylandersCustomEventGridBase ||
       event.event >= SkylandersCustomEventGridBase + SKY_ELEMENT_ICON_COUNT) {
        return false;
    }

    const uint8_t index = (uint8_t)(event.event - SkylandersCustomEventGridBase);
    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneElementSelect, index);
    app->filter_element = index; // Kachel = Element
    app->category = SkyCategorySkylanders;
    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneGroups, 0);
    scene_manager_next_scene(app->scene_manager, SkylandersSceneGroups);
    return true;
}

void skylanders_scene_element_select_on_exit(void* context) {
    UNUSED(context);
}
