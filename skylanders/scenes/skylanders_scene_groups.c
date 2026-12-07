#include "../skylanders_i.h"
#include "skylanders_scene.h"

// CHANGED: Die Liste folgt jetzt app->group_map (Filter und Sortierung nach Element, dann Name), bei viraya
// stand sie in der Reihenfolge des Katalogs. Vor dem Namen steht das Element-Symbol.

static void skylanders_scene_groups_row(
    void* context,
    uint16_t index,
    char* name,
    size_t name_size,
    char* badge,
    size_t badge_size) {
    SkylandersApp* app = context;
    if(index >= app->group_map_count) return;

    const SkyCatalogGroup* group = sky_catalog_group(app->category, app->group_map[index]);
    if(!group) return;

    snprintf(name, name_size, "%s", sky_catalog_group_name(group));
    // CHANGED: nur die Zahl der Varianten (wenn es mehr als eine gibt); das Spiel steht ausgeschrieben in der Kopfzeile
    if(group->entry_count > 1) {
        snprintf(badge, badge_size, "%u", group->entry_count);
    }
}

// CHANGED: Kopfzeile rechts: Spiel der gewaehlten Figur, ausgeschrieben, dahinter die Zahl der Varianten in Klammern
static void
    skylanders_scene_groups_tag(void* context, uint16_t index, char* out, size_t out_size) {
    SkylandersApp* app = context;
    if(index >= app->group_map_count) return;
    const SkyCatalogGroup* group = sky_catalog_group(app->category, app->group_map[index]);
    const SkyCatalogEntry* first = group ? sky_catalog_entry_of(group, 0) : NULL;
    if(!first) return;
    if(group->entry_count > 1) {
        snprintf(
            out, out_size, "%s (%u)", sky_game_name((SkyGame)first->game), group->entry_count);
    } else {
        snprintf(out, out_size, "%s", sky_game_name((SkyGame)first->game));
    }
}

// CHANGED: kurzer Hinweis in der gewaehlten Zeile (kommt nach einer Sekunde): Rechts zeigt die Varianten
static void
    skylanders_scene_groups_hint(void* context, uint16_t index, char* out, size_t out_size) {
    SkylandersApp* app = context;
    if(index >= app->group_map_count) return;
    const SkyCatalogGroup* group = sky_catalog_group(app->category, app->group_map[index]);
    // Nur Figuren mit mehreren Varianten bekommen einen Hinweis; bei einer Variante ist OK schon die Detail-Ansicht
    if(group && group->entry_count > 1) snprintf(out, out_size, "> Variants");
}

static void skylanders_scene_groups_select(uint16_t index, void* context) {
    SkylandersApp* app = context;
    if(index >= app->group_map_count) return;
    app->group_index = app->group_map[index];
    // CHANGED: OK oeffnet in allen Listen (Skylanders, Items, Packs) die Detail-Ansicht der ersten Variante
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventListPlay);
}

// CHANGED: Rechts oder langes OK: Varianten-Liste, bei nur einer Variante die Detail-Ansicht (wie OK)
static void skylanders_scene_groups_details(uint16_t index, void* context) {
    SkylandersApp* app = context;
    if(index >= app->group_map_count) return;
    app->group_index = app->group_map[index];
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventListSelect);
}

void skylanders_scene_groups_on_enter(void* context) {
    SkylandersApp* app = context;

    skylanders_scan_stored(app);
    skylanders_build_group_map(app);

    // Markierung "gespeichert" pro Listenposition
    memset(app->list_marks, 0, sizeof(app->list_marks));
    for(uint16_t i = 0; i < app->group_map_count && (i / 8U) < sizeof(app->list_marks); i++) {
        const SkyCatalogGroup* group = sky_catalog_group(app->category, app->group_map[i]);
        if(!group) continue;
        for(uint8_t v = 0; v < group->entry_count; v++) {
            const SkyCatalogEntry* entry = sky_catalog_entry_of(group, v);
            if(entry && skylanders_is_stored(app, entry->id, entry->variant)) {
                app->list_marks[i / 8] |= (uint8_t)(1U << (i % 8));
                break;
            }
        }
    }

    // Kopfzeile: Element und Spiel, falls gefiltert
    char header[28];
    if(app->category == SkyCategorySkylanders) {
        const char* element = (app->filter_element == SKY_FILTER_ALL) ?
                                  "All" :
                                  sky_element_name((SkyElement)app->filter_element);
        if(app->filter_game == SKY_FILTER_ALL) {
            snprintf(header, sizeof(header), "%s", element);
        } else {
            snprintf(
                header,
                sizeof(header),
                "%s / %s",
                element,
                sky_game_short_name((SkyGame)app->filter_game));
        }
    } else {
        snprintf(header, sizeof(header), "%s", sky_category_name(app->category));
    }
    sky_list_set_header(app->list, header);

    sky_list_set_row_callback(app->list, skylanders_scene_groups_row, app);
    // CHANGED: kein Element-Symbol neben den Namen (Wunsch des Nutzers), das Symbol steht nur bei den Elementen
    sky_list_set_select_callback(app->list, skylanders_scene_groups_select, app);
    sky_list_set_right_callback(app->list, skylanders_scene_groups_details, app);
    sky_list_set_long_callback(app->list, skylanders_scene_groups_details, app);
    sky_list_set_tag_callback(app->list, skylanders_scene_groups_tag, app);
    sky_list_set_hint_callback(app->list, skylanders_scene_groups_hint, app);
    furi_timer_start(
        app->timer, furi_ms_to_ticks(300)); // Takt, damit der Hinweis nach einer Sekunde erscheint
    sky_list_set_count(app->list, app->group_map_count);
    sky_list_set_marks(app->list, app->list_marks, sizeof(app->list_marks));
    sky_list_set_index(
        app->list,
        (uint16_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneGroups));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewList);
}

bool skylanders_scene_groups_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    // CHANGED: Takt: Liste neu zeichnen, damit der Hinweis erscheint
    if(event.type == SceneManagerEventTypeCustom && event.event == SkylandersCustomEventTick) {
        sky_list_tick(app->list);
        return true;
    }

    // CHANGED: OK in der Skylanders-Liste oeffnet die Detail-Ansicht der ersten Variante (ACTIVATE und More), ohne Varianten-Liste
    if(event.type == SceneManagerEventTypeCustom && event.event == SkylandersCustomEventListPlay) {
        scene_manager_set_scene_state(
            app->scene_manager, SkylandersSceneGroups, sky_list_get_index(app->list));
        if(!skylanders_current_group(app)) return true;
        app->swap_mode = false;
        app->variant_index = 0;
        scene_manager_next_scene(app->scene_manager, SkylandersSceneDetail);
        return true;
    }

    if(event.type == SceneManagerEventTypeCustom &&
       event.event == SkylandersCustomEventListSelect) {
        scene_manager_set_scene_state(
            app->scene_manager, SkylandersSceneGroups, sky_list_get_index(app->list));

        const SkyCatalogGroup* group = skylanders_current_group(app);
        if(!group) return true;

        if(group->entry_count == 1) {
            app->variant_index = 0;
            scene_manager_next_scene(app->scene_manager, SkylandersSceneDetail);
        } else {
            scene_manager_set_scene_state(app->scene_manager, SkylandersSceneVariants, 0);
            scene_manager_next_scene(app->scene_manager, SkylandersSceneVariants);
        }
        return true;
    }

    return false;
}

void skylanders_scene_groups_on_exit(void* context) {
    SkylandersApp* app = context;
    scene_manager_set_scene_state(
        app->scene_manager, SkylandersSceneGroups, sky_list_get_index(app->list));
    // die Liste wird auch von anderen Szenen benutzt: Rueckrufe wieder loesen
    sky_list_set_icon_callback(app->list, NULL, NULL);
    sky_list_set_tag_callback(app->list, NULL, NULL);
    sky_list_set_hint_callback(app->list, NULL, NULL);
    furi_timer_stop(app->timer);
    sky_list_set_right_callback(app->list, NULL, NULL);
    sky_list_set_long_callback(app->list, NULL, NULL);
}
