// CHANGED: Auswahl des Spiels vor der Element-Auswahl (nur wenn "Game filter" in Tools an ist). New, not part of the original app.
#include "../skylanders_i.h"
#include "skylanders_scene.h"

static uint16_t groups_for_game(SkylandersApp* app, uint8_t game) {
    uint16_t n = 0;
    const uint16_t total = sky_catalog_category_groups(SkyCategorySkylanders);
    for(uint16_t g = 0; g < total; g++) {
        const SkyCatalogGroup* group = sky_catalog_group(SkyCategorySkylanders, g);
        if(group && (game == SKY_FILTER_ALL || skylanders_group_has_game(group, game))) n++;
    }
    UNUSED(app);
    return n;
}

static void game_select_callback(uint8_t index, void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventGridBase + index);
}

void skylanders_scene_game_select_on_enter(void* context) {
    SkylandersApp* app = context;

    sky_grid_setup(app->grid, 4, 2, 31, 23);
    sky_grid_set_item(
        app->grid, 0, NULL, "All", "All games", groups_for_game(app, SKY_FILTER_ALL));
    for(uint8_t game = 0; game < SkyGameCount; game++) {
        sky_grid_set_item(
            app->grid,
            game + 1,
            NULL,
            sky_game_short_name((SkyGame)game),
            sky_game_name((SkyGame)game),
            groups_for_game(app, game));
    }
    sky_grid_set_callback(app->grid, game_select_callback, app);
    sky_grid_set_selected(
        app->grid,
        (uint8_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneGameSelect));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewGrid);
}

bool skylanders_scene_game_select_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;
    if(event.event < SkylandersCustomEventGridBase ||
       event.event >= SkylandersCustomEventGridBase + 16) {
        return false;
    }

    const uint8_t index = (uint8_t)(event.event - SkylandersCustomEventGridBase);
    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneGameSelect, index);
    app->filter_game = (index == 0) ? SKY_FILTER_ALL : (uint8_t)(index - 1);
    scene_manager_next_scene(app->scene_manager, SkylandersSceneElementSelect);
    return true;
}

void skylanders_scene_game_select_on_exit(void* context) {
    UNUSED(context);
}
