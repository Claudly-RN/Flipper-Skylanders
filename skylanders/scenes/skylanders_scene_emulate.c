#include "../skylanders_i.h"
#include "skylanders_scene.h"

#define EMULATE_TICK_MS (220)

// Zaehlt die erfolgreichen Anmeldungen des Portals ("Reads")
static void skylanders_scene_emulate_own_event(SkyListenerEvent event, void* context) {
    SkylandersApp* app = context;
    if(event == SkyListenerEventAuth) app->auth_count++;
}

static void skylanders_emulate_start(SkylandersApp* app) {
    app->auth_count = 0;
    sky_emulate_set_auth_count(app->emulate, 0);

    sky_nfc_figure_to_mfc(&app->figure, app->mfc_data);

    // Eigener Emulator: legt den Chip bei HALT schlafen, braucht keinen Firmware-Patch (siehe sky_listener.h)
    app->sky_listener =
        sky_listener_alloc(app->nfc, app->mfc_data, skylanders_scene_emulate_own_event, app);
    sky_listener_start(app->sky_listener);
}

static void skylanders_emulate_stop(SkylandersApp* app) {
    if(!app->sky_listener) return;

    sky_listener_stop(app->sky_listener);
    sky_nfc_mfc_to_figure(app->mfc_data, &app->figure);
    skylanders_save_figure(app);
    app->figure_has_save = sky_figure_get_stats(&app->figure, &app->stats);

    sky_listener_free(app->sky_listener);
    app->sky_listener = NULL;
}

static void skylanders_emulate_labels(SkylandersApp* app) {
    if(app->swap_mode) {
        const uint8_t other_row = (app->swap_active == SKY_SWAP_ROW_TOP) ? SKY_SWAP_ROW_BOTTOM :
                                                                           SKY_SWAP_ROW_TOP;
        char other[28];
        skylanders_swap_row_name(app, other_row, other, sizeof(other));

        sky_emulate_set_name(app->emulate, app->swap_combo);
        sky_emulate_set_swap(
            app->emulate, true, (app->swap_active == SKY_SWAP_ROW_TOP) ? "TOP" : "BOTTOM", other);
    } else {
        skylanders_format_name(app, app->name_buf, sizeof(app->name_buf));
        sky_emulate_set_name(app->emulate, app->name_buf);
        sky_emulate_set_swap(app->emulate, false, "", "");
    }
}

// CHANGED: Knopf + bei NFC: das Flipper-NFC emuliert nur eine Karte auf einmal (Swap-Haelften gehen ueber < >)
static void skylanders_emulate_plus_pressed(void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventEmulatePlus);
}

static void skylanders_emulate_swap_pressed(void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventSwapToggle);
}

void skylanders_scene_emulate_on_enter(void* context) {
    SkylandersApp* app = context;

    if(app->swap_mode) skylanders_load_figure(app);

    if(!app->figure_stored) {
        app->figure_stored = skylanders_save_figure(app);
    }

    skylanders_emulate_labels(app);
    sky_emulate_set_swap_callback(app->emulate, skylanders_emulate_swap_pressed, app);
    sky_emulate_set_plus_callback(app->emulate, skylanders_emulate_plus_pressed, app);

    skylanders_emulate_start(app);

    notification_message(app->notifications, &sequence_set_only_blue_255);
    furi_timer_start(app->timer, furi_ms_to_ticks(EMULATE_TICK_MS));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewEmulate);
}

bool skylanders_scene_emulate_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == SkylandersCustomEventTick) {
        sky_emulate_tick(app->emulate);
        sky_emulate_set_auth_count(app->emulate, app->auth_count);
        return true;
    }

    if(event.event == SkylandersCustomEventEmulatePlus) {
        sky_emulate_show_notice(app->emulate, "Only 1 via NFC");
        notification_message(app->notifications, &sequence_error);
        return true;
    }

    if(event.event == SkylandersCustomEventSwapToggle && app->swap_mode) {
        skylanders_emulate_stop(app);

        app->swap_active = (app->swap_active == SKY_SWAP_ROW_TOP) ? SKY_SWAP_ROW_BOTTOM :
                                                                    SKY_SWAP_ROW_TOP;
        skylanders_load_figure(app);
        if(!app->figure_stored) app->figure_stored = skylanders_save_figure(app);

        skylanders_emulate_labels(app);
        skylanders_emulate_start(app);
        return true;
    }

    return false;
}

void skylanders_scene_emulate_on_exit(void* context) {
    SkylandersApp* app = context;

    furi_timer_stop(app->timer);
    notification_message(app->notifications, &sequence_reset_rgb);

    skylanders_emulate_stop(app);
    app->swap_mode = false;
}
