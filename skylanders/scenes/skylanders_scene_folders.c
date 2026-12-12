#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_folders_callback(int32_t folder, void* context) {
    SkylandersApp* app = context;

    if(folder == SKY_FOLDERS_ACTION_SWAP) {
        view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventSwapOpen);
        return;
    }

    app->category = (SkyCategory)folder;
    app->filter_superchargers = false; // CHANGED: normale Ordner zeigen alles
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventFolderOpen);
}

void skylanders_scene_folders_on_enter(void* context) {
    SkylandersApp* app = context;

    for(uint8_t i = 0; i < SkyCategoryCount; i++) {
        sky_folders_set_folder(
            app->folders,
            i,
            sky_category_name((SkyCategory)i),
            sky_category_short_name((SkyCategory)i),
            sky_catalog_category_entries((SkyCategory)i));
    }

    // CHANGED: Zahl der Swap-Haelften (oben + unten) fuer die Kachel Swap Force
    uint16_t halves[SKY_SWAP_MAX_HALVES];
    sky_folders_set_swap_count(
        app->folders,
        (uint16_t)(sky_catalog_collect_swap_halves(true, halves, SKY_SWAP_MAX_HALVES) +
                   sky_catalog_collect_swap_halves(false, halves, SKY_SWAP_MAX_HALVES)));

    sky_folders_set_callback(app->folders, skylanders_scene_folders_callback, app);
    sky_folders_set_selected(
        app->folders,
        (uint8_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneFolders));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewFolders);
}

bool skylanders_scene_folders_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(
            app->scene_manager, SkylandersSceneFolders, sky_folders_get_selected(app->folders));

        if(event.event == SkylandersCustomEventFolderOpen) {
            if(app->category == SkyCategorySkylanders) {
                // CHANGED: Skylanders ueber Raster waehlen: erst Spiel (wenn in Tools an), dann Element
                app->filter_game = SKY_FILTER_ALL;
                app->filter_element = SKY_FILTER_ALL;
                scene_manager_next_scene(
                    app->scene_manager,
                    app->game_first ? SkylandersSceneGameSelect : SkylandersSceneElementSelect);
                return true;
            }
            app->filter_game = SKY_FILTER_ALL;
            app->filter_element = SKY_FILTER_ALL;
            scene_manager_set_scene_state(app->scene_manager, SkylandersSceneGroups, 0);
            scene_manager_next_scene(app->scene_manager, SkylandersSceneGroups);
            return true;
        }
        if(event.event == SkylandersCustomEventSwapOpen) {
            scene_manager_next_scene(app->scene_manager, SkylandersSceneSwap);
            return true;
        }
    }

    return false;
}

void skylanders_scene_folders_on_exit(void* context) {
    UNUSED(context);
}
