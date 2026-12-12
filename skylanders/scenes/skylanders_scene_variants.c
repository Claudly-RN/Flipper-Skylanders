#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_variants_row(
    void* context,
    uint16_t index,
    char* name,
    size_t name_size,
    char* badge,
    size_t badge_size) {
    SkylandersApp* app = context;

    const SkyCatalogGroup* group = skylanders_current_group(app);
    const SkyCatalogEntry* entry = sky_catalog_entry_of(group, index);
    if(!entry) return;

    const char* label = sky_catalog_entry_label(entry);
    snprintf(name, name_size, "%s", label[0] ? label : sky_catalog_group_name(group));
    UNUSED(badge);
    UNUSED(badge_size);
}

// CHANGED: Kopfzeile rechts: Spiel der gewaehlten Variante, ausgeschrieben (wie in der Figurenliste)
static void
    skylanders_scene_variants_tag(void* context, uint16_t index, char* out, size_t out_size) {
    SkylandersApp* app = context;
    const SkyCatalogEntry* entry = sky_catalog_entry_of(skylanders_current_group(app), index);
    if(entry) snprintf(out, out_size, "%s", sky_game_name((SkyGame)entry->game));
}

// CHANGED: Stern, wenn diese Variante ein Favorit ist
static bool skylanders_scene_variants_star(void* context, uint16_t index) {
    SkylandersApp* app = context;
    const SkyCatalogEntry* entry = sky_catalog_entry_of(skylanders_current_group(app), index);
    return entry && skylanders_is_favorite(app, ((uint32_t)entry->id << 16) | entry->variant);
}

// CHANGED: Rechts tut in den Figurenlisten nichts (verbraucht nur die Taste, damit die Liste nicht blaettert)
static void skylanders_scene_variants_right(uint16_t index, void* context) {
    UNUSED(index);
    UNUSED(context);
}

static void skylanders_scene_variants_select(uint16_t index, void* context) {
    SkylandersApp* app = context;
    app->variant_index = index;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventListSelect);
}

void skylanders_scene_variants_on_enter(void* context) {
    SkylandersApp* app = context;

    const SkyCatalogGroup* group = skylanders_current_group(app);
    if(!group) {
        sky_list_set_header(app->list, "Variants");
        sky_list_set_count(app->list, 0);
        view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewList);
        return;
    }

    skylanders_scan_stored(app);
    skylanders_refresh_marks(app, true);

    sky_list_set_header(app->list, sky_catalog_group_name(group));
    sky_list_set_row_callback(app->list, skylanders_scene_variants_row, app);
    sky_list_set_select_callback(app->list, skylanders_scene_variants_select, app);
    sky_list_set_tag_callback(app->list, skylanders_scene_variants_tag, app);
    sky_list_set_star_callback(app->list, skylanders_scene_variants_star, app);
    sky_list_set_right_callback(app->list, skylanders_scene_variants_right, app);
    sky_list_set_count(app->list, group->entry_count);
    sky_list_set_marks(app->list, app->list_marks, sizeof(app->list_marks));
    sky_list_set_index(
        app->list,
        (uint16_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneVariants));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewList);
}

bool skylanders_scene_variants_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom &&
       event.event == SkylandersCustomEventListSelect) {
        scene_manager_set_scene_state(
            app->scene_manager, SkylandersSceneVariants, app->variant_index);
        scene_manager_next_scene(app->scene_manager, SkylandersSceneDetail);
        return true;
    }

    return false;
}

void skylanders_scene_variants_on_exit(void* context) {
    SkylandersApp* app = context;
    scene_manager_set_scene_state(
        app->scene_manager, SkylandersSceneVariants, sky_list_get_index(app->list));
    sky_list_set_tag_callback(app->list, NULL, NULL);
    sky_list_set_star_callback(app->list, NULL, NULL);
    sky_list_set_right_callback(app->list, NULL, NULL);
}
