// CHANGED: Optionen des Index (Archiv der echten Figuren): Einlesen, Importieren und Exportieren als runde
// Knoepfe. Man erreicht sie mit Rechts in der Index-Liste.
#include "../skylanders_i.h"
#include "skylanders_scene.h"

enum {
    IndexMenuScan,
    IndexMenuImport,
    IndexMenuExport,
};

void skylanders_scene_index_menu_on_enter(void* context) {
    SkylandersApp* app = context;

    static const SkyMenuItem items[] = {
        {IndexMenuScan, "Scan a real figure"},
        {IndexMenuImport, "Import .nfc files"},
        {IndexMenuExport, "Export all .nfc"},
    };
    skylanders_menu_show(
        app,
        "Index actions",
        items,
        3,
        scene_manager_get_scene_state(app->scene_manager, SkylandersSceneIndexMenu));
}

bool skylanders_scene_index_menu_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneIndexMenu, event.event);
    switch(event.event) {
    case IndexMenuScan:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneScan);
        return true;
    case IndexMenuImport:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneImport);
        return true;
    case IndexMenuExport:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneExportAll);
        return true;
    default:
        return false;
    }
}

void skylanders_scene_index_menu_on_exit(void* context) {
    SkylandersApp* app = context;
    skylanders_menu_leave(app);
}
