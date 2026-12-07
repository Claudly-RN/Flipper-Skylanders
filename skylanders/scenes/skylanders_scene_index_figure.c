// CHANGED: Eine Figur (eine bestimmte UID) im Index: nur Exportieren oder Loeschen, nicht emulieren.
#include "../skylanders_i.h"
#include "skylanders_scene.h"
#include "../helpers/sky_names.h"

enum {
    IndexFigureExport,
    IndexFigureDelete,
};

static void index_figure_title(SkylandersApp* app, char* out, size_t out_size) {
    const uint16_t id = (uint16_t)(app->index_key >> 16);
    const uint16_t variant = (uint16_t)(app->index_key & 0xFFFF);
    const SkyCatalogEntry* entry = sky_catalog_find(id, variant);
    if(entry) {
        sky_names_entry_name(entry, out, out_size);
    } else {
        snprintf(out, out_size, "Unknown %04X-%04X", id, variant);
    }
    // UID anhaengen, damit mehrere exakt gleiche Figuren unterscheidbar bleiben
    char uid[9];
    sky_index_uid_text(app->index_nuid, uid);
    const size_t len = strlen(out);
    if(len + 12 < out_size) snprintf(out + len, out_size - len, " [%s]", uid);
}

void skylanders_scene_index_figure_on_enter(void* context) {
    SkylandersApp* app = context;

    static const SkyMenuItem items[] = {
        {IndexFigureExport, "Export as .nfc"},
        {IndexFigureDelete, "Delete from Index"},
    };
    static char title[SKY_NAMES_FILE_MAX];
    index_figure_title(app, title, sizeof(title));
    skylanders_menu_show(app, title, items, 2, IndexFigureExport);
}

bool skylanders_scene_index_figure_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    const uint16_t id = (uint16_t)(app->index_key >> 16);
    const uint16_t variant = (uint16_t)(app->index_key & 0xFFFF);

    if(event.event == IndexFigureExport) {
        SkyFigure* fig = malloc(sizeof(SkyFigure));
        char name[SKY_NAMES_FILE_MAX];
        index_figure_title(app, name, sizeof(name));
        const bool ok = sky_index_load(app->storage, id, variant, app->index_nuid, fig) &&
                        sky_nfc_export(app->storage, fig, name);
        free(fig);
        notification_message(app->notifications, ok ? &sequence_success : &sequence_error);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }

    if(event.event == IndexFigureDelete) {
        const bool ok = sky_index_delete(app->storage, id, variant, app->index_nuid);
        notification_message(app->notifications, ok ? &sequence_success : &sequence_error);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }

    return false;
}

void skylanders_scene_index_figure_on_exit(void* context) {
    SkylandersApp* app = context;
    skylanders_menu_leave(app);
}
