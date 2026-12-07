#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_edit_nickname_callback(void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventStart);
}

void skylanders_scene_edit_nickname_on_enter(void* context) {
    SkylandersApp* app = context;

    text_input_reset(app->text_input);
    text_input_set_header_text(app->text_input, "Nickname");
    text_input_set_result_callback(
        app->text_input,
        skylanders_scene_edit_nickname_callback,
        app,
        app->text_buf,
        sizeof(app->text_buf),
        true);

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewTextInput);
}

bool skylanders_scene_edit_nickname_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom && event.event == SkylandersCustomEventStart) {
        sky_figure_nickname_from_ascii(app->stats.nickname, app->text_buf);
        skylanders_commit_stats(app);
        notification_message(app->notifications, &sequence_success);

        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, SkylandersSceneDetail);
        return true;
    }

    return false;
}

void skylanders_scene_edit_nickname_on_exit(void* context) {
    SkylandersApp* app = context;
    text_input_reset(app->text_input);
}
