// CHANGED: Favoriten (new, not part of the original app): angeheftete Figuren, die zuletzt angeheftete zuerst.
// OK oeffnet die Detail-Ansicht (dort unter More> wieder entfernen).
#include "../skylanders_i.h"
#include "skylanders_scene.h"

static uint32_t favorites_key_at(SkylandersApp* app, uint16_t index) {
    return app->fav_keys[app->fav_count - 1 - index]; // neueste zuerst
}

static const SkyCatalogEntry* favorites_entry(SkylandersApp* app, uint16_t index) {
    const uint32_t key = favorites_key_at(app, index);
    return sky_catalog_find((uint16_t)(key >> 16), key & 0xFFFF);
}

static void favorites_row(
    void* context,
    uint16_t index,
    char* name,
    size_t name_size,
    char* badge,
    size_t badge_size) {
    SkylandersApp* app = context;
    UNUSED(badge);
    UNUSED(badge_size);
    if(index >= app->fav_count) return;

    const SkyCatalogEntry* entry = favorites_entry(app, index);
    if(!entry) {
        const uint32_t key = favorites_key_at(app, index);
        snprintf(
            name, name_size, "Unknown %04X-%04X", (unsigned)(key >> 16), (unsigned)(key & 0xFFFF));
        return;
    }
    const SkyCatalogGroup* group =
        sky_catalog_group_of_entry((uint16_t)(entry - sky_catalog_entries));
    const char* label = sky_catalog_entry_label(entry);
    const char* group_name = group ? sky_catalog_group_name(group) : "Unknown";
    if(label[0]) {
        snprintf(name, name_size, "%s (%s)", group_name, label);
    } else {
        snprintf(name, name_size, "%s", group_name);
    }
}

// Kopfzeile rechts: Spiel der gewaehlten Figur, ausgeschrieben
static void favorites_tag(void* context, uint16_t index, char* out, size_t out_size) {
    SkylandersApp* app = context;
    if(index >= app->fav_count) return;
    const SkyCatalogEntry* entry = favorites_entry(app, index);
    if(entry) snprintf(out, out_size, "%s", sky_game_name((SkyGame)entry->game));
}

// CHANGED: Rechts tut in den Figurenlisten nichts (verbraucht nur die Taste, damit die Liste nicht blaettert)
static void favorites_right(uint16_t index, void* context) {
    UNUSED(index);
    UNUSED(context);
}

static void favorites_select(uint16_t index, void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(
        app->view_dispatcher, SkylandersCustomEventMyFigureOpen + index);
}

void skylanders_scene_favorites_on_enter(void* context) {
    SkylandersApp* app = context;

    static char header[24];
    snprintf(header, sizeof(header), "Favorites %u", app->fav_count);
    sky_list_set_header(app->list, header);
    sky_list_set_empty_text(
        app->list, "No favorites yet.", "Open a figure and", "use More> to add it.");
    sky_list_set_row_callback(app->list, favorites_row, app);
    sky_list_set_select_callback(app->list, favorites_select, app);
    sky_list_set_tag_callback(app->list, favorites_tag, app);
    sky_list_set_right_callback(app->list, favorites_right, app);
    sky_list_set_count(app->list, app->fav_count);
    sky_list_set_marks(app->list, NULL, 0);
    sky_list_set_index(
        app->list,
        (uint16_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneFavorites));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewList);
}

bool skylanders_scene_favorites_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event < SkylandersCustomEventMyFigureOpen ||
       event.event >= SkylandersCustomEventMyFigureOpen + SKY_FAV_MAX) {
        return false;
    }

    const uint16_t index = (uint16_t)(event.event - SkylandersCustomEventMyFigureOpen);
    if(index >= app->fav_count) return true;
    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneFavorites, index);

    const uint32_t key = favorites_key_at(app, index);
    SkyCategory category;
    uint16_t group_index;
    uint16_t variant_index;
    if(!sky_catalog_locate(
           (uint16_t)(key >> 16), key & 0xFFFF, &category, &group_index, &variant_index)) {
        notification_message(app->notifications, &sequence_error);
        return true;
    }
    app->category = category;
    app->group_index = group_index;
    app->variant_index = variant_index;
    app->swap_mode = false;
    scene_manager_next_scene(app->scene_manager, SkylandersSceneDetail);
    return true;
}

void skylanders_scene_favorites_on_exit(void* context) {
    SkylandersApp* app = context;
    scene_manager_set_scene_state(
        app->scene_manager, SkylandersSceneFavorites, sky_list_get_index(app->list));
    sky_list_set_tag_callback(app->list, NULL, NULL);
    sky_list_set_right_callback(app->list, NULL, NULL);
    sky_list_set_empty_text(app->list, NULL, NULL, NULL);
}
