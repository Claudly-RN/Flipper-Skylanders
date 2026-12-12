#include "../skylanders_i.h"
#include "skylanders_scene.h"

#include <furi_hal_random.h>
#include <furi_hal_rtc.h>

typedef enum {
    SkyActionFavorite,
    SkyActionEditNickname,
    SkyActionSetXp,
    SkyActionSetMoney,
    SkyActionSetHeroPoints,
    SkyActionMaxOut,
    SkyActionRandomUid,
    SkyActionExportNfc,
    SkyActionResetSave,
    SkyActionDelete,
} SkyAction;

void skylanders_scene_actions_on_enter(void* context) {
    SkylandersApp* app = context;

    static SkyMenuItem items[10];
    uint8_t n = 0;
    // CHANGED: Favorit setzen oder entfernen (steht ganz oben)
    const SkyCatalogEntry* fav_entry = skylanders_current_entry(app);
    const bool is_fav =
        fav_entry &&
        skylanders_is_favorite(app, ((uint32_t)fav_entry->id << 16) | fav_entry->variant);
    items[n++] = (SkyMenuItem){SkyActionFavorite, is_fav ? "Remove favorite" : "Add to favorites"};
    items[n++] = (SkyMenuItem){SkyActionEditNickname, "Nickname"};
    items[n++] = (SkyMenuItem){SkyActionSetXp, "Experience"};
    items[n++] = (SkyMenuItem){SkyActionSetMoney, "Gold"};
    items[n++] = (SkyMenuItem){SkyActionSetHeroPoints, "Hero points"};
    items[n++] = (SkyMenuItem){SkyActionMaxOut, "Max out stats"};
    items[n++] = (SkyMenuItem){SkyActionRandomUid, "Randomise UID"};
    items[n++] = (SkyMenuItem){SkyActionExportNfc, "Export as .nfc"};
    if(app->figure_stored) {
        items[n++] = (SkyMenuItem){SkyActionResetSave, "Reset save data"};
        items[n++] = (SkyMenuItem){SkyActionDelete, "Delete stored copy"};
    }
    skylanders_menu_show(
        app,
        "Edit figure",
        items,
        n,
        scene_manager_get_scene_state(app->scene_manager, SkylandersSceneActions));
}

bool skylanders_scene_actions_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneActions, event.event);

    const SkyCatalogEntry* entry = skylanders_current_entry(app);
    if(!entry) return true;

    switch(event.event) {
    case SkyActionFavorite: {
        const uint32_t key = ((uint32_t)entry->id << 16) | entry->variant;
        const bool was_favorite = skylanders_is_favorite(app, key);
        skylanders_toggle_favorite(app, key);
        // Fehler, wenn sich nichts geaendert hat (Liste voll)
        const bool changed = (was_favorite != skylanders_is_favorite(app, key));
        notification_message(app->notifications, changed ? &sequence_success : &sequence_error);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }

    case SkyActionEditNickname:
        sky_figure_nickname_to_ascii(app->stats.nickname, app->text_buf, sizeof(app->text_buf));
        scene_manager_next_scene(app->scene_manager, SkylandersSceneEditNickname);
        return true;

    case SkyActionSetXp:
        app->edit_field = SkyEditFieldXp;
        app->edit_value = (int32_t)app->stats.xp;
        scene_manager_next_scene(app->scene_manager, SkylandersSceneEditValue);
        return true;

    case SkyActionSetMoney:
        app->edit_field = SkyEditFieldMoney;
        app->edit_value = (int32_t)app->stats.money;
        scene_manager_next_scene(app->scene_manager, SkylandersSceneEditValue);
        return true;

    case SkyActionSetHeroPoints:
        app->edit_field = SkyEditFieldHeroPoints;
        app->edit_value = (int32_t)app->stats.hero_points;
        scene_manager_next_scene(app->scene_manager, SkylandersSceneEditValue);
        return true;

    case SkyActionMaxOut:
        app->stats.xp = SKY_XP_MAX;
        app->stats.money = SKY_MONEY_MAX;
        app->stats.hero_points = SKY_HERO_POINTS_MAX;
        app->stats.heroic_challenges = 0xFFFFFFFF;
        skylanders_commit_stats(app);
        notification_message(app->notifications, &sequence_success);
        scene_manager_previous_scene(app->scene_manager);
        return true;

    case SkyActionRandomUid: {
        uint8_t nuid[4];
        furi_hal_random_fill_buf(nuid, sizeof(nuid));
        sky_figure_rekey(&app->figure, nuid);
        app->figure_stored = skylanders_save_figure(app);
        app->figure_has_save = sky_figure_get_stats(&app->figure, &app->stats);
        skylanders_build_detail_lines(app);
        notification_message(app->notifications, &sequence_success);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }

    case SkyActionExportNfc: {
        skylanders_format_name(app, app->name_buf, sizeof(app->name_buf));
        bool ok = sky_nfc_export(app->storage, &app->figure, app->name_buf);
        notification_message(app->notifications, ok ? &sequence_success : &sequence_error);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }

    case SkyActionResetSave: {
        uint8_t nuid[4];
        sky_figure_get_nuid(&app->figure, nuid);
        sky_figure_create(&app->figure, entry->id, entry->variant, nuid);
        app->figure_stored = skylanders_save_figure(app);
        app->figure_has_save = sky_figure_get_stats(&app->figure, &app->stats);
        skylanders_build_detail_lines(app);
        notification_message(app->notifications, &sequence_success);
        scene_manager_previous_scene(app->scene_manager);
        return true;
    }

    case SkyActionDelete:
        sky_storage_delete(app->storage, entry->id, entry->variant);
        skylanders_load_figure(app);
        skylanders_build_detail_lines(app);
        notification_message(app->notifications, &sequence_success);
        scene_manager_previous_scene(app->scene_manager);
        return true;

    default:
        break;
    }

    return false;
}

void skylanders_scene_actions_on_exit(void* context) {
    SkylandersApp* app = context;
    skylanders_menu_leave(app);
}
