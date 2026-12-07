#include <furi.h>
#include "portal_of_flipper_i.h"

static bool pof_app_custom_event_callback(void* context, uint32_t event) {
    furi_assert(context);
    PoFApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool pof_app_back_event_callback(void* context) {
    furi_assert(context);
    PoFApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

static void pof_app_tick_event_callback(void* context) {
    furi_assert(context);
    PoFApp* app = context;
    scene_manager_handle_tick_event(app->scene_manager);
}

PoFApp* pof_app_alloc(const char* paths) {
    PoFApp* app = malloc(sizeof(PoFApp));
    memset(app, 0, sizeof(PoFApp)); // CHANGED: pof_usb und from_skylanders muessen am Anfang leer sein

    // GUI
    app->gui = furi_record_open(RECORD_GUI);

    // View Dispatcher
    app->view_dispatcher = view_dispatcher_alloc();
    app->scene_manager = scene_manager_alloc(&pof_scene_handlers, app);

    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(app->view_dispatcher, pof_app_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, pof_app_back_event_callback);
    view_dispatcher_set_tick_event_callback(
        app->view_dispatcher, pof_app_tick_event_callback, 100);

    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    // Open Notification record
    app->notifications = furi_record_open(RECORD_NOTIFICATION);

    // Statusbildschirm
    app->status = pof_status_alloc();
    view_dispatcher_add_view(app->view_dispatcher, PoFViewStatus, pof_status_get_view(app->status));

    app->virtual_portal = virtual_portal_alloc(app->notifications);

    if(paths && paths[0]) {
        // CHANGED: Start aus Skylanders: gleich als HID-Portal starten und die Figuren laden
        app->from_skylanders = true;
        virtual_portal_set_type(app->virtual_portal, PoFHid);
        pof_start(app);
        pof_load_paths(app, paths);
    }
    scene_manager_next_scene(app->scene_manager, PoFSceneMain);
    return app;
}

void pof_app_free(PoFApp* app) {
    furi_assert(app);

    // PoF emulation Stop
    pof_stop(app);

    // Clean up peripherals like LEDs 
    virtual_portal_cleanup(app->virtual_portal);

    // Statusbildschirm
    view_dispatcher_remove_view(app->view_dispatcher, PoFViewStatus);
    pof_status_free(app->status);

    // View dispatcher
    view_dispatcher_free(app->view_dispatcher);
    scene_manager_free(app->scene_manager);

    // Notifications
    furi_record_close(RECORD_NOTIFICATION);
    app->notifications = NULL;

    // Close records
    furi_record_close(RECORD_GUI);

    virtual_portal_free(app->virtual_portal);
    app->virtual_portal = NULL;

    free(app);
}

int32_t skylanders_portal_app(void* p) {
    PoFApp* pof_app = pof_app_alloc((const char*)p); // CHANGED: Pfade der Figuren aus Skylanders

    view_dispatcher_run(pof_app->view_dispatcher);

    pof_app_free(pof_app);

    return 0;
}
