#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_scan_callback(SkyScanResult result, void* context) {
    SkylandersApp* app = context;

    app->scan_result = result;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventScanFinished);
}

#define SCAN_TICK_MS (150)

// CHANGED: Merker, ob schon etwas erkannt wurde (fuer das kurze Zeichen beim ersten Erkennen)
static uint8_t last_phase = 0;

void skylanders_scene_scan_on_enter(void* context) {
    SkylandersApp* app = context;

    app->scan_result = SkyScanResultNone;
    last_phase = 0;

    uint8_t uid[4] = {0};
    sky_scan_update(app->scan_view, 0, uid);

    notification_message(app->notifications, &sequence_blink_start_cyan);
    sky_scanner_start(app->scanner, skylanders_scene_scan_callback, app);
    furi_timer_start(app->timer, furi_ms_to_ticks(SCAN_TICK_MS));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewScan);
}

bool skylanders_scene_scan_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == SkylandersCustomEventTick) {
        // Anzeige nachfuehren: sucht, erkannt, liest, unbekannt
        const uint8_t phase = sky_scanner_get_phase(app->scanner);
        uint8_t uid[4];
        sky_scanner_get_uid(app->scanner, uid);
        sky_scan_update(app->scan_view, phase, uid);
        if(phase != 0 && last_phase == 0) {
            // beim ersten Erkennen: kurzes Zeichen und gruene Leuchte
            notification_message(app->notifications, &sequence_blink_stop);
            notification_message(
                app->notifications,
                (phase == 3) ? &sequence_blink_start_red : &sequence_blink_start_green);
            notification_message(app->notifications, &sequence_single_vibro);
        } else if(phase == 0 && last_phase != 0) {
            notification_message(app->notifications, &sequence_blink_stop);
            notification_message(app->notifications, &sequence_blink_start_cyan);
        }
        last_phase = phase;
        return true;
    }

    if(event.event == SkylandersCustomEventScanFinished) {
        sky_scanner_stop(app->scanner);
        scene_manager_next_scene(app->scene_manager, SkylandersSceneScanResult);
        return true;
    }

    return false;
}

void skylanders_scene_scan_on_exit(void* context) {
    SkylandersApp* app = context;

    furi_timer_stop(app->timer);
    sky_scanner_stop(app->scanner);
    notification_message(app->notifications, &sequence_blink_stop);
}
