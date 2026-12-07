#include "../skylanders_i.h"
#include "skylanders_scene.h"

static void skylanders_scene_edit_value_callback(void* context, int32_t number) {
    SkylandersApp* app = context;
    app->edit_value = number;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventStart);
}

void skylanders_scene_edit_value_on_enter(void* context) {
    SkylandersApp* app = context;

    const char* header = "Value";
    int32_t max = 0;

    switch(app->edit_field) {
    case SkyEditFieldXp:
        header = "Experience (max 33000)";
        max = SKY_XP_MAX;
        break;
    case SkyEditFieldMoney:
        header = "Gold (max 65000)";
        max = SKY_MONEY_MAX;
        break;
    case SkyEditFieldHeroPoints:
        header = "Hero points (max 100)";
        max = SKY_HERO_POINTS_MAX;
        break;
    case SkyEditFieldHat:
        header = "Hat id";
        max = 0xFFFF;
        break;
    }

    if(app->edit_value > max) app->edit_value = max;
    if(app->edit_value < 0) app->edit_value = 0;

    number_input_set_header_text(app->number_input, header);
    number_input_set_result_callback(
        app->number_input, skylanders_scene_edit_value_callback, app, app->edit_value, 0, max);

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewNumberInput);
}

bool skylanders_scene_edit_value_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type == SceneManagerEventTypeCustom && event.event == SkylandersCustomEventStart) {
        switch(app->edit_field) {
        case SkyEditFieldXp:
            app->stats.xp = (uint32_t)app->edit_value;
            break;
        case SkyEditFieldMoney:
            app->stats.money = (uint16_t)app->edit_value;
            break;
        case SkyEditFieldHeroPoints:
            app->stats.hero_points = (uint16_t)app->edit_value;
            break;
        case SkyEditFieldHat:
            app->stats.hat = (uint16_t)app->edit_value;
            break;
        }

        skylanders_commit_stats(app);
        notification_message(app->notifications, &sequence_success);
        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, SkylandersSceneDetail);
        return true;
    }

    return false;
}

void skylanders_scene_edit_value_on_exit(void* context) {
    UNUSED(context);
}
