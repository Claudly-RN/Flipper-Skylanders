#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_detail_callback(SkyDetailAction action, void* context) {
    SkylandersApp* app = context;

    uint32_t event = SkylandersCustomEventActions;
    if(action == SkyDetailActionActivate) event = SkylandersCustomEventActivate;
    if(action == SkyDetailActionUsb) event = SkylandersCustomEventActivateUsb; // CHANGED
    view_dispatcher_send_custom_event(app->view_dispatcher, event);
}

void skylanders_scene_detail_on_enter(void* context) {
    SkylandersApp* app = context;

    skylanders_load_figure(app);
    skylanders_build_detail_lines(app);
    skylanders_format_name(app, app->name_buf, sizeof(app->name_buf));

    sky_detail_set_title(app->detail, app->name_buf);
    sky_detail_set_lines(
        app->detail, app->detail_label, app->detail_value, app->detail_line_count);
    sky_detail_set_callback(app->detail, skylanders_scene_detail_callback, app);
    sky_detail_set_add_mode(app->detail, !furi_string_empty(app->portal_paths));
    sky_detail_reset_scroll(app->detail);

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewDetail);
}

bool skylanders_scene_detail_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == SkylandersCustomEventActivate) {
            if(!furi_string_empty(app->portal_paths)) return true; // Hinzufuegen-Modus: nur USB
            scene_manager_next_scene(app->scene_manager, SkylandersSceneEmulate);
            return true;
        }
        if(event.event == SkylandersCustomEventActivateUsb) {
            // CHANGED: Figur ans USB-Portal uebergeben und beenden; fehlt die Portal-App, kommt ein Hinweis
            if(!skylanders_usb_start(app)) {
                scene_manager_next_scene(app->scene_manager, SkylandersSceneSoon);
            }
            return true;
        }
        if(event.event == SkylandersCustomEventActions) {
            scene_manager_next_scene(app->scene_manager, SkylandersSceneActions);
            return true;
        }
    }

    return false;
}

void skylanders_scene_detail_on_exit(void* context) {
    UNUSED(context);
}
