#include "../skylanders_i.h"
#include "skylanders_scene.h"

typedef enum {
    ScanResultEventSave = 1,
    ScanResultEventRetry,
} ScanResultEvent;

// CHANGED: Knoepfe der Ergebnis-Ansicht: Retry (links) und Save (rechts)
static void skylanders_scene_scan_result_action(SkyScanResultAction action, void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(
        app->view_dispatcher,
        (action == SkyScanResultActionSave) ? ScanResultEventSave : ScanResultEventRetry);
}

void skylanders_scene_scan_result_on_enter(void* context) {
    SkylandersApp* app = context;

    sky_scan_result_set_callback(app->scan_result_view, skylanders_scene_scan_result_action, app);

    if(app->scan_result != SkyScanResultSuccess && app->scan_result != SkyScanResultPartial) {
        notification_message(app->notifications, &sequence_error);
        sky_scan_result_set(
            app->scan_result_view,
            SkyScanResultModeFailed,
            "NOT A SKYLANDER",
            "That tag did not",
            "answer with",
            "Skylanders keys.",
            "",
            -1);
        view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewScanResult);
        return;
    }

    const SkyFigure* scanned = sky_scanner_get_figure(app->scanner);
    app->scan_id = sky_figure_get_id(scanned);
    app->scan_variant = sky_figure_get_variant(scanned);

    const SkyCatalogEntry* entry = sky_catalog_find(app->scan_id, app->scan_variant);

    static char name[48];
    static char game[32];
    static char uid_line[20];
    static char save_line[32];
    static char header[28];
    int16_t element = -1;

    if(entry) {
        SkyCategory category;
        uint16_t group_index;
        uint16_t variant_index;
        sky_catalog_locate(
            app->scan_id, app->scan_variant, &category, &group_index, &variant_index);
        const SkyCatalogGroup* group = sky_catalog_group(category, group_index);
        const char* label = sky_catalog_entry_label(entry);
        if(label[0]) {
            snprintf(name, sizeof(name), "%s (%s)", sky_catalog_group_name(group), label);
        } else {
            snprintf(name, sizeof(name), "%s", sky_catalog_group_name(group));
        }
        snprintf(game, sizeof(game), "%s", sky_game_name((SkyGame)entry->game));
        element = (int16_t)entry->element;
    } else {
        snprintf(name, sizeof(name), "Unknown figure");
        snprintf(game, sizeof(game), "ID %u / %04X", app->scan_id, app->scan_variant);
    }

    uint8_t nuid[4];
    sky_figure_get_nuid(scanned, nuid);
    char uid[9];
    sky_index_uid_text(nuid, uid);
    snprintf(uid_line, sizeof(uid_line), "UID %s", uid);

    if(app->scan_result == SkyScanResultPartial) {
        snprintf(
            save_line,
            sizeof(save_line),
            "Only %u/16 read",
            sky_scanner_get_sectors_read(app->scanner));
        notification_message(app->notifications, &sequence_error);
        sky_scan_result_set(
            app->scan_result_view,
            SkyScanResultModePartial,
            "PARTIAL READ",
            name,
            save_line,
            "Hold it still",
            "and retry.",
            element);
        view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewScanResult);
        return;
    }

    // Spielstand der Figur
    SkyStats stats;
    if(sky_figure_get_stats(scanned, &stats)) {
        snprintf(save_line, sizeof(save_line), "XP%lu G%u", (unsigned long)stats.xp, stats.money);
    } else {
        snprintf(save_line, sizeof(save_line), "No save data");
    }

    // Kopfzeile: neu, schon da (gleiche UID) oder weitere Kopie
    SkyIndexItem* items = malloc(sizeof(SkyIndexItem) * SKY_MAX_STORED);
    const uint16_t total = sky_index_list(app->storage, items, SKY_MAX_STORED);
    uint16_t same = 0;
    for(uint16_t i = 0; i < total; i++) {
        if(items[i].id == app->scan_id && items[i].variant == app->scan_variant) same++;
    }
    free(items);
    if(sky_index_exists(app->storage, app->scan_id, app->scan_variant, nuid)) {
        snprintf(header, sizeof(header), "ALREADY IN INDEX");
    } else if(same > 0) {
        snprintf(header, sizeof(header), "COPY #%u", same + 1);
    } else {
        snprintf(header, sizeof(header), "NEW FIGURE");
    }

    notification_message(app->notifications, &sequence_success);
    sky_scan_result_set(
        app->scan_result_view,
        SkyScanResultModeOk,
        header,
        name,
        game,
        uid_line,
        save_line,
        element);
    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewScanResult);
}

bool skylanders_scene_scan_result_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeBack) {
        skylanders_back_to_menu(app); // CHANGED: zurueck in den Index
        return true;
    }

    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == ScanResultEventRetry) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }

    if(event.event == ScanResultEventSave) {
        const SkyFigure* scanned = sky_scanner_get_figure(app->scanner);

        if(!sky_index_save(app->storage, scanned)) { // CHANGED: in den Index, jede UID einzeln
            notification_message(app->notifications, &sequence_error);
            return true;
        }

        // CHANGED: Die Figur liegt jetzt im Index (Archiv), nicht bei den Emulations-Figuren
        notification_message(app->notifications, &sequence_success);
        skylanders_back_to_menu(app);
        return true;
    }

    return false;
}

void skylanders_scene_scan_result_on_exit(void* context) {
    SkylandersApp* app = context;
    sky_scan_result_set_callback(app->scan_result_view, NULL, NULL);
}
