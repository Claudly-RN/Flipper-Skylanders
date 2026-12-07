// CHANGED: kurzer Hinweis fuer den USB-Knopf, wenn die Portal-App fehlt (new, not part of the original app).
#include "../skylanders_i.h"
#include "skylanders_scene.h"

#define SOON_TIMEOUT_MS (2500)

static void skylanders_scene_soon_done(void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventPopupBack);
}

void skylanders_scene_soon_on_enter(void* context) {
    SkylandersApp* app = context;

    popup_reset(app->popup);
    popup_set_header(app->popup, "No USB portal", 64, 16, AlignCenter, AlignCenter);
    popup_set_text(
        app->popup, "Install Skylanders Portal\nin Apps > USB.", 64, 38, AlignCenter, AlignCenter);
    popup_set_timeout(app->popup, SOON_TIMEOUT_MS);
    popup_enable_timeout(app->popup);
    popup_set_callback(app->popup, skylanders_scene_soon_done);
    popup_set_context(app->popup, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewPopup);
}

bool skylanders_scene_soon_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom &&
       event.event == SkylandersCustomEventPopupBack) {
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }
    return false;
}

void skylanders_scene_soon_on_exit(void* context) {
    SkylandersApp* app = context;
    popup_reset(app->popup);
}
