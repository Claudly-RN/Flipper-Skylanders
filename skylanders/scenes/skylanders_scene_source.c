// CHANGED: Auswahl "Figur einlesen oder Dateien importieren" (new, not part of the original app).
#include "../skylanders_i.h"
#include "skylanders_scene.h"

enum {
    SourceIndexScan,
    SourceIndexImport,
    SourceIndexExport,
};

void skylanders_scene_source_on_enter(void* context) {
    SkylandersApp* app = context;

    static const SkyMenuItem items[] = {
        {SourceIndexScan, "Scan a real figure"},
        {SourceIndexImport, "Import .nfc files"},
        {SourceIndexExport, "Export all .nfc"},
    };
    skylanders_menu_show(
        app,
        "Import / Export",
        items,
        3,
        scene_manager_get_scene_state(app->scene_manager, SkylandersSceneSource));
}

bool skylanders_scene_source_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneSource, event.event);

    if(event.event == SourceIndexScan) {
        scene_manager_next_scene(app->scene_manager, SkylandersSceneScan);
    } else if(event.event == SourceIndexImport) {
        scene_manager_next_scene(app->scene_manager, SkylandersSceneImport);
    } else if(event.event == SourceIndexExport) {
        scene_manager_next_scene(app->scene_manager, SkylandersSceneExportAll);
    }
    return true;
}

void skylanders_scene_source_on_exit(void* context) {
    SkylandersApp* app = context;
    skylanders_menu_leave(app);
}
