// CHANGED: alle gespeicherten Figuren als .nfc in Export/ schreiben (new, not part of the original app).
#include "../skylanders_i.h"
#include "skylanders_scene.h"
#include "../helpers/sky_names.h"

typedef struct {
    SkyFigure* fig;
    SkyIndexItem* items; // CHANGED: alle Figuren des Index (jede UID einzeln)
    uint16_t index;
    uint16_t total;
    uint16_t ok;
    uint16_t failed;
    bool finished;
} SkyExportState;

static SkyExportState* export_state = NULL;

static void export_show_progress(SkylandersApp* app) {
    char text[40];
    snprintf(text, sizeof(text), "%u of %u", export_state->index, export_state->total);

    widget_reset(app->widget);
    widget_add_string_element(
        app->widget, 64, 14, AlignCenter, AlignCenter, FontPrimary, "Exporting...");
    widget_add_string_element(app->widget, 64, 34, AlignCenter, AlignCenter, FontSecondary, text);
    widget_add_string_element(
        app->widget, 64, 52, AlignCenter, AlignCenter, FontSecondary, "Back to stop");
}

static void export_show_result(SkylandersApp* app) {
    char text[100];
    snprintf(
        text,
        sizeof(text),
        "Exported: %u\n%sTo: apps_data/skylanders/Export",
        export_state->ok,
        export_state->failed ? "Failed: some\n" : "");

    widget_reset(app->widget);
    widget_add_string_element(
        app->widget,
        64,
        6,
        AlignCenter,
        AlignCenter,
        FontPrimary,
        export_state->total ? "Export finished" : "Nothing to export");
    widget_add_text_box_element(app->widget, 0, 14, 128, 50, AlignCenter, AlignTop, text, false);
    notification_message(
        app->notifications, export_state->ok ? &sequence_success : &sequence_error);
}

static void export_step(SkylandersApp* app) {
    SkyExportState* st = export_state;
    if(!st || st->finished) return;

    if(st->index >= st->total) {
        st->finished = true;
        export_show_result(app);
        return;
    }

    const SkyIndexItem* item = &st->items[st->index++];
    const uint16_t id = item->id;
    const uint16_t variant = item->variant;

    char name[SKY_NAMES_FILE_MAX];
    const SkyCatalogEntry* entry = sky_catalog_find(id, variant);
    if(entry) {
        sky_names_entry_name(entry, name, sizeof(name));
    } else {
        snprintf(name, sizeof(name), "Unknown_%04X_%04X", id, variant);
    }

    // UID anhaengen, damit exakt gleiche Figuren nicht ueberschrieben werden
    char uid[9];
    sky_index_uid_text(item->nuid, uid);
    const size_t name_len = strlen(name);
    if(name_len + 12 < sizeof(name))
        snprintf(name + name_len, sizeof(name) - name_len, " [%s]", uid);

    if(sky_index_load(app->storage, id, variant, item->nuid, st->fig) &&
       sky_nfc_export(app->storage, st->fig, name)) {
        st->ok++;
    } else {
        st->failed++;
    }

    if(st->index % 3 == 0) export_show_progress(app);
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventExportStep);
}

void skylanders_scene_export_all_on_enter(void* context) {
    SkylandersApp* app = context;

    export_state = malloc(sizeof(SkyExportState));
    memset(export_state, 0, sizeof(SkyExportState));
    export_state->fig = malloc(sizeof(SkyFigure));
    export_state->items = malloc(sizeof(SkyIndexItem) * SKY_MAX_STORED);
    export_state->total = sky_index_list(app->storage, export_state->items, SKY_MAX_STORED);

    export_show_progress(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewWidget);
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventExportStep);
}

bool skylanders_scene_export_all_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom &&
       event.event == SkylandersCustomEventExportStep) {
        export_step(app);
        return true;
    }

    if(event.type == SceneManagerEventTypeBack && export_state) {
        if(!export_state->finished) {
            export_state->finished = true; // Abbruch: bisherige Ergebnisse zeigen
            export_show_result(app);
        } else {
            scene_manager_previous_scene(app->scene_manager);
        }
        return true;
    }

    return false;
}

void skylanders_scene_export_all_on_exit(void* context) {
    SkylandersApp* app = context;
    if(export_state) {
        free(export_state->fig);
        free(export_state->items);
        free(export_state);
        export_state = NULL;
    }
    widget_reset(app->widget);
}
