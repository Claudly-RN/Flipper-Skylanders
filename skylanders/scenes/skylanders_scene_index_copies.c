// CHANGED: Alle exakt gleichen Figuren im Index (gleiche ID und Variante, verschiedene UID), Varianten zaehlen nicht.
#include "../skylanders_i.h"
#include "skylanders_scene.h"
#include "../helpers/sky_names.h"

static SkyIndexItem* copies = NULL;
static uint16_t copy_count = 0;

static void index_copies_row(
    void* context,
    uint16_t index,
    char* name,
    size_t name_size,
    char* badge,
    size_t badge_size) {
    UNUSED(context);
    UNUSED(badge);
    UNUSED(badge_size);
    if(index >= copy_count) return;
    char uid[9];
    sky_index_uid_text(copies[index].nuid, uid);
    snprintf(name, name_size, "Copy %u  UID %s", index + 1, uid);
}

static void index_copies_select(uint16_t index, void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(
        app->view_dispatcher, SkylandersCustomEventMyFigureOpen + index);
}

void skylanders_scene_index_copies_on_enter(void* context) {
    SkylandersApp* app = context;

    free(copies);
    copies = NULL;
    copy_count = 0;

    // Alle Eintraege des Index lesen und die mit gleicher ID und Variante behalten
    SkyIndexItem* items = malloc(sizeof(SkyIndexItem) * SKY_MAX_STORED);
    const uint16_t total = sky_index_list(app->storage, items, SKY_MAX_STORED);
    copies = malloc(sizeof(SkyIndexItem) * (total ? total : 1));
    for(uint16_t i = 0; i < total; i++) {
        if((((uint32_t)items[i].id << 16) | items[i].variant) == app->index_key) {
            copies[copy_count++] = items[i];
        }
    }
    free(items);

    if(copy_count == 0) {
        // nichts mehr da (z. B. alles geloescht): zurueck zur Liste
        scene_manager_previous_scene(app->scene_manager);
        return;
    }

    static char header[SKY_NAMES_FILE_MAX];
    const SkyCatalogEntry* entry =
        sky_catalog_find((uint16_t)(app->index_key >> 16), app->index_key & 0xFFFF);
    if(entry) {
        sky_names_entry_name(entry, header, sizeof(header));
    } else {
        snprintf(header, sizeof(header), "Unknown");
    }
    sky_list_set_header(app->list, header);
    sky_list_set_row_callback(app->list, index_copies_row, app);
    sky_list_set_select_callback(app->list, index_copies_select, app);
    sky_list_set_count(app->list, copy_count);
    sky_list_set_marks(app->list, NULL, 0);
    sky_list_set_index(
        app->list,
        (uint16_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneIndexCopies));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewList);
}

bool skylanders_scene_index_copies_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;
    if(event.event < SkylandersCustomEventMyFigureOpen ||
       event.event >= SkylandersCustomEventMyFigureOpen + SKY_MAX_STORED) {
        return false;
    }

    const uint16_t index = (uint16_t)(event.event - SkylandersCustomEventMyFigureOpen);
    if(index >= copy_count) return true;
    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneIndexCopies, index);
    memcpy(app->index_nuid, copies[index].nuid, 4);
    scene_manager_next_scene(app->scene_manager, SkylandersSceneIndexFigure);
    return true;
}

void skylanders_scene_index_copies_on_exit(void* context) {
    SkylandersApp* app = context;
    if(copy_count > 0) {
        scene_manager_set_scene_state(
            app->scene_manager, SkylandersSceneIndexCopies, sky_list_get_index(app->list));
    }
    free(copies);
    copies = NULL;
    copy_count = 0;
}
