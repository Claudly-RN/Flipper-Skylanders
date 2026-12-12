// CHANGED: Hauptmenue von Skylanders (new, not part of the original app).
#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_home_callback(SkyHomeTile tile, void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(
        app->view_dispatcher, SkylandersCustomEventHomeBase + (uint32_t)tile);
}

void skylanders_scene_home_on_enter(void* context) {
    SkylandersApp* app = context;

    sky_home_set_callback(app->home, skylanders_scene_home_callback, app);

    char text[16];
    snprintf(
        text,
        sizeof(text),
        "%u/%u",
        skylanders_index_count(app),
        (unsigned)sky_catalog_entry_total);
    sky_home_set_subtitle(app->home, SkyHomeTileIndex, text);
    snprintf(text, sizeof(text), "%u", sky_catalog_entry_total);
    sky_home_set_subtitle(app->home, SkyHomeTileEmulate, text);
    snprintf(text, sizeof(text), "%u", app->fav_count);
    sky_home_set_subtitle(app->home, SkyHomeTileFavorites, text);
    // CHANGED: Zahl der Fahrzeuge und Pokale aus Superchargers (Spiel-Filter wie in der Liste)
    uint16_t sc_count = 0;
    for(uint16_t g = 0; g < sky_catalog_category_groups(SkyCategoryItems); g++) {
        const SkyCatalogGroup* group = sky_catalog_group(SkyCategoryItems, g);
        if(group && skylanders_group_has_game(group, SkyGameSuperchargers)) sc_count += group->entry_count;
    }
    snprintf(text, sizeof(text), "%u", sc_count);
    sky_home_set_subtitle(app->home, SkyHomeTileSuperchargers, text);

    sky_home_set_selected(
        app->home,
        (uint8_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneHome));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewHome);
}

bool skylanders_scene_home_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    // CHANGED: Zurueck im Hauptmenue beendet die App direkt (statt zurueck zum Start-Bild)
    if(event.type == SceneManagerEventTypeBack) {
        view_dispatcher_stop(app->view_dispatcher);
        return true;
    }

    if(event.type != SceneManagerEventTypeCustom) return false;
    if(event.event < SkylandersCustomEventHomeBase ||
       event.event >= SkylandersCustomEventHomeBase + SkyHomeTileCount) {
        return false;
    }

    const SkyHomeTile tile = (SkyHomeTile)(event.event - SkylandersCustomEventHomeBase);
    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneHome, tile);

    switch(tile) {
    case SkyHomeTileIndex:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneMyFigures);
        break;
    case SkyHomeTileEmulate:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneFolders);
        break;
    case SkyHomeTileArchive:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneSource);
        break;
    case SkyHomeTileTools:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneTools);
        break;
    case SkyHomeTileFavorites:
        scene_manager_next_scene(app->scene_manager, SkylandersSceneFavorites);
        break;
    case SkyHomeTileSuperchargers:
        // CHANGED: wie der Items-Ordner, nur mit Inhalten aus Superchargers
        app->category = SkyCategoryItems;
        app->filter_superchargers = true;
        app->filter_game = SKY_FILTER_ALL;
        app->filter_element = SKY_FILTER_ALL;
        scene_manager_set_scene_state(app->scene_manager, SkylandersSceneGroups, 0);
        scene_manager_next_scene(app->scene_manager, SkylandersSceneGroups);
        break;
    default:
        break;
    }
    return true;
}

void skylanders_scene_home_on_exit(void* context) {
    UNUSED(context);
}
