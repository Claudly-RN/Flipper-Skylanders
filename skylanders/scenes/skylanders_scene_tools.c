// CHANGED: Menue Tools (new, not part of the original app). Jetzt: Info. Weitere Werkzeuge kommen spaeter.
#include "../skylanders_i.h"
#include "skylanders_scene.h"

enum {
    ToolsIndexInfo,
    ToolsIndexGameFilter,
};

static void skylanders_scene_tools_build(SkylandersApp* app, uint32_t selected) {
    static SkyMenuItem items[2];
    items[0] = (SkyMenuItem){ToolsIndexInfo, "Info"};
    items[1] = (SkyMenuItem){
        ToolsIndexGameFilter,
        app->game_first ? "Game filter first: ON" : "Game filter first: OFF"};
    skylanders_menu_show(app, "Tools", items, 2, selected);
}

void skylanders_scene_tools_on_enter(void* context) {
    SkylandersApp* app = context;

    skylanders_scene_tools_build(
        app, scene_manager_get_scene_state(app->scene_manager, SkylandersSceneTools));
}

bool skylanders_scene_tools_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneTools, event.event);
    if(event.event == ToolsIndexInfo) {
        scene_manager_next_scene(app->scene_manager, SkylandersSceneInfo);
    } else if(event.event == ToolsIndexGameFilter) {
        // Spiel zuerst waehlen an/aus, wird gespeichert
        app->game_first = !app->game_first;
        skylanders_settings_save(app);
        skylanders_scene_tools_build(app, ToolsIndexGameFilter);
    }
    return true;
}

void skylanders_scene_tools_on_exit(void* context) {
    SkylandersApp* app = context;
    skylanders_menu_leave(app);
}
