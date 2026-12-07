#include "skylanders_scene.h"

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
static void (*const skylanders_scene_on_enter_handlers[])(void*) = {
#include "skylanders_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
static bool (*const skylanders_scene_on_event_handlers[])(void*, SceneManagerEvent) = {
#include "skylanders_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
static void (*const skylanders_scene_on_exit_handlers[])(void*) = {
#include "skylanders_scene_config.h"
};
#undef ADD_SCENE

const SceneManagerHandlers skylanders_scene_handlers = {
    .on_enter_handlers = skylanders_scene_on_enter_handlers,
    .on_event_handlers = skylanders_scene_on_event_handlers,
    .on_exit_handlers = skylanders_scene_on_exit_handlers,
    .scene_num = SkylandersSceneNum,
};
