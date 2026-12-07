#pragma once

#include <gui/scene_manager.h>

#define ADD_SCENE(prefix, name, id) SkylandersScene##id,
typedef enum {
#include "skylanders_scene_config.h"
    SkylandersSceneNum,
} SkylandersScene;
#undef ADD_SCENE

extern const SceneManagerHandlers skylanders_scene_handlers;

#define ADD_SCENE(prefix, name, id)                                                \
    void prefix##_scene_##name##_on_enter(void* context);                          \
    bool prefix##_scene_##name##_on_event(void* context, SceneManagerEvent event); \
    void prefix##_scene_##name##_on_exit(void* context);
#include "skylanders_scene_config.h"
#undef ADD_SCENE
