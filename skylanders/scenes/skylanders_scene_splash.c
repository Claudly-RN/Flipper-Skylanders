#include "../skylanders_i.h"
#include "skylanders_scene.h"

#define SPLASH_PULSE_MS (550)

static void skylanders_scene_splash_start(void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventStart);
}

void skylanders_scene_splash_on_enter(void* context) {
    SkylandersApp* app = context;

    sky_splash_set_callback(app->splash, skylanders_scene_splash_start, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewSplash);
    furi_timer_start(app->timer, furi_ms_to_ticks(SPLASH_PULSE_MS));
}

bool skylanders_scene_splash_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == SkylandersCustomEventStart) {
            scene_manager_next_scene(
                app->scene_manager, SkylandersSceneHome); // CHANGED: war Folders
            return true;
        }
        if(event.event == SkylandersCustomEventTick) {
            sky_splash_tick(app->splash);
            return true;
        }
    }

    return false;
}

void skylanders_scene_splash_on_exit(void* context) {
    SkylandersApp* app = context;
    furi_timer_stop(app->timer);
}
