#include "skylanders_i.h"
#include "scenes/skylanders_scene.h"

#include <furi_hal_random.h>
#include <furi_hal_rtc.h>

const SkyCatalogGroup* skylanders_current_group(SkylandersApp* app) {
    return sky_catalog_group(app->category, app->group_index);
}

const SkyCatalogEntry* skylanders_current_entry(SkylandersApp* app) {
    return sky_catalog_entry_of(skylanders_current_group(app), app->variant_index);
}

const SkyCatalogEntry* skylanders_active_entry(SkylandersApp* app) {
    if(app->swap_mode) return skylanders_swap_entry(app, app->swap_active);
    return skylanders_current_entry(app);
}

static void format_entry_name(const SkyCatalogEntry* entry, char* out, size_t out_size) {
    if(!entry) {
        snprintf(out, out_size, "Unknown");
        return;
    }

    uint16_t index = (uint16_t)(entry - sky_catalog_entries);
    const SkyCatalogGroup* group = sky_catalog_group_of_entry(index);
    const char* label = sky_catalog_entry_label(entry);

    if(group && label[0]) {
        snprintf(out, out_size, "%s (%s)", sky_catalog_group_name(group), label);
    } else if(group) {
        snprintf(out, out_size, "%s", sky_catalog_group_name(group));
    } else {
        snprintf(out, out_size, "Unknown");
    }
}

void skylanders_format_name(SkylandersApp* app, char* out, size_t out_size) {
    format_entry_name(skylanders_active_entry(app), out, out_size);
}

void skylanders_swap_collect(SkylandersApp* app) {
    for(uint8_t row = 0; row < SKY_SWAP_ROW_COUNT; row++) {
        const bool top = (row == SKY_SWAP_ROW_TOP);
        app->swap_half_count[row] =
            sky_catalog_collect_swap_halves(top, app->swap_halves[row], SKY_SWAP_MAX_HALVES);

        if(app->swap_choice[row] >= app->swap_half_count[row]) {
            app->swap_choice[row] = 0;
        }
    }
}

const SkyCatalogEntry* skylanders_swap_entry(SkylandersApp* app, uint8_t row) {
    if(row >= SKY_SWAP_ROW_COUNT) return NULL;
    if(app->swap_half_count[row] == 0) return NULL;
    return sky_catalog_entry(app->swap_halves[row][app->swap_choice[row]]);
}

void skylanders_swap_row_name(SkylandersApp* app, uint8_t row, char* out, size_t out_size) {
    const SkyCatalogEntry* entry = skylanders_swap_entry(app, row);
    if(!entry) {
        snprintf(out, out_size, "-");
        return;
    }

    uint16_t index = (uint16_t)(entry - sky_catalog_entries);
    const SkyCatalogGroup* group = sky_catalog_group_of_entry(index);
    const char* name = group ? sky_catalog_group_name(group) : "?";

    const char* label = sky_catalog_entry_label(entry);
    const char* space = strrchr(label, ' ');

    if(space) {
        snprintf(out, out_size, "%s %.*s", name, (int)(space - label), label);
    } else {
        snprintf(out, out_size, "%s", name);
    }
}

static void swap_word(const char* full_name, bool top, char* out, size_t out_size) {
    const char* space = strchr(full_name, ' ');

    if(!space) {
        snprintf(out, out_size, "%s", full_name);
    } else if(top) {
        snprintf(out, out_size, "%.*s", (int)(space - full_name), full_name);
    } else {
        snprintf(out, out_size, "%s", space + 1);
    }
}

void skylanders_swap_update_combo(SkylandersApp* app) {
    char words[SKY_SWAP_ROW_COUNT][13] = {{0}, {0}};

    for(uint8_t row = 0; row < SKY_SWAP_ROW_COUNT; row++) {
        const SkyCatalogEntry* entry = skylanders_swap_entry(app, row);
        const SkyCatalogGroup* group =
            entry ? sky_catalog_group_of_entry((uint16_t)(entry - sky_catalog_entries)) : NULL;
        swap_word(
            group ? sky_catalog_group_name(group) : "?",
            row == SKY_SWAP_ROW_TOP,
            words[row],
            sizeof(words[row]));
    }

    snprintf(
        app->swap_combo,
        sizeof(app->swap_combo),
        "%s %s",
        words[SKY_SWAP_ROW_TOP],
        words[SKY_SWAP_ROW_BOTTOM]);
}

const char* skylanders_group_badge(SkylandersApp* app, const SkyCatalogGroup* group) {
    if(!group) return "";

    switch(app->category) {
    case SkyCategorySkylanders:
        return sky_element_name((SkyElement)group->element);
    case SkyCategoryItems:
        return sky_type_name((SkyType)group->type);
    default: {
        const SkyCatalogEntry* first = sky_catalog_entry_of(group, 0);
        return first ? sky_game_short_name((SkyGame)first->game) : "";
    }
    }
}

void skylanders_scan_stored(SkylandersApp* app) {
    // CHANGED: Figuren liegen jetzt in Figuren/<Spiel>/ und Eingelesen/ (bei viraya: figures/<ID>_<VARIANTE>.sky)
    app->stored_count = sky_storage_list_keys(app->storage, app->stored_keys, SKY_MAX_STORED);
}

// CHANGED: Einstellung der App (nur "Game filter first"), Datei apps_data/skylanders/skylanders.settings, 1 Byte
#define SKY_A_SETTINGS_PATH SKY_APP_FOLDER "/skylanders.settings"

static void skylanders_settings_load(SkylandersApp* app) {
    app->game_first = false;
    File* file = storage_file_alloc(app->storage);
    if(storage_file_open(file, SKY_A_SETTINGS_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        uint8_t value = 0;
        if(storage_file_read(file, &value, 1) == 1) app->game_first = (value == 1);
    }
    storage_file_close(file);
    storage_file_free(file);
}

void skylanders_settings_save(SkylandersApp* app) {
    File* file = storage_file_alloc(app->storage);
    if(storage_file_open(file, SKY_A_SETTINGS_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        const uint8_t value = app->game_first ? 1 : 0;
        storage_file_write(file, &value, 1);
    }
    storage_file_close(file);
    storage_file_free(file);
}

bool skylanders_group_has_game(const SkyCatalogGroup* group, uint8_t game) {
    for(uint8_t i = 0; i < group->entry_count; i++) {
        const SkyCatalogEntry* entry = sky_catalog_entry_of(group, i);
        if(entry && entry->game == game) return true;
    }
    return false;
}

// CHANGED: Kachel Superchargers: nur die Fahrzeuge selbst (keine Pokale, keine Schurken-Fahrer).
// Die Schurken-Fahrer (IDs 3440 bis 3469) sind im Katalog als Fahrzeug eingetragen, sind aber Figuren.
#define SKY_SC_DRIVER_ID_MIN (3440U)
#define SKY_SC_DRIVER_ID_MAX (3469U)

bool skylanders_group_is_supercharger_vehicle(const SkyCatalogGroup* group) {
    if(group->type != SkyTypeVehicle || !skylanders_group_has_game(group, SkyGameSuperchargers)) {
        return false;
    }
    const SkyCatalogEntry* first = sky_catalog_entry_of(group, 0);
    return first && !(first->id >= SKY_SC_DRIVER_ID_MIN && first->id <= SKY_SC_DRIVER_ID_MAX);
}

static int group_compare(const SkyCatalogGroup* a, const SkyCatalogGroup* b) {
    if(a->element != b->element) return (int)a->element - (int)b->element;
    return strcmp(sky_catalog_group_name(a), sky_catalog_group_name(b));
}

void skylanders_build_group_map(SkylandersApp* app) {
    app->group_map_count = 0;
    const uint16_t total = sky_catalog_category_groups(app->category);
    const bool skylanders = (app->category == SkyCategorySkylanders);
    const bool superchargers = (app->category == SkyCategoryItems) && app->filter_superchargers;

    for(uint16_t g = 0; g < total && app->group_map_count < SKY_MAX_GROUPS; g++) {
        const SkyCatalogGroup* group = sky_catalog_group(app->category, g);
        if(!group) continue;
        if(skylanders) {
            if(app->filter_element != SKY_FILTER_ALL && group->element != app->filter_element) {
                continue;
            }
            if(app->filter_game != SKY_FILTER_ALL &&
               !skylanders_group_has_game(group, app->filter_game)) {
                continue;
            }
        }
        if(superchargers && !skylanders_group_is_supercharger_vehicle(group)) continue;
        app->group_map[app->group_map_count++] = g;
    }

    if(!skylanders) return; // Items und Packs bleiben in der Reihenfolge des Katalogs

    // Sortierung durch Einfuegen: nach Element, dann Name (qsort gibt es fuer Apps nicht)
    for(uint16_t i = 1; i < app->group_map_count; i++) {
        const uint16_t current = app->group_map[i];
        const SkyCatalogGroup* cg = sky_catalog_group(app->category, current);
        int32_t j = (int32_t)i - 1;
        while(j >= 0 &&
              group_compare(sky_catalog_group(app->category, app->group_map[j]), cg) > 0) {
            app->group_map[j + 1] = app->group_map[j];
            j--;
        }
        app->group_map[j + 1] = current;
    }
}

// CHANGED: Hauptmenue (Home) liegt immer im Stapel, der Katalog (Folders) nur, wenn man ueber ihn kam.
void skylanders_back_to_menu(SkylandersApp* app) {
    if(scene_manager_has_previous_scene(app->scene_manager, SkylandersSceneMyFigures)) {
        // CHANGED: Einlesen, Importieren und Exportieren starten ueber Rechts in der Index-Liste und kehren dorthin zurueck
        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, SkylandersSceneMyFigures);
    } else if(scene_manager_has_previous_scene(app->scene_manager, SkylandersSceneSource)) {
        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, SkylandersSceneSource);
    } else {
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, SkylandersSceneHome);
    }
}

bool skylanders_is_stored(SkylandersApp* app, uint16_t id, uint16_t variant) {
    const uint32_t key = ((uint32_t)id << 16) | variant;
    for(uint16_t i = 0; i < app->stored_count; i++) {
        if(app->stored_keys[i] == key) return true;
    }
    return false;
}

void skylanders_refresh_marks(SkylandersApp* app, bool variants) {
    memset(app->list_marks, 0, sizeof(app->list_marks));

    if(variants) {
        const SkyCatalogGroup* group = skylanders_current_group(app);
        if(!group) return;

        for(uint8_t i = 0; i < group->entry_count; i++) {
            const SkyCatalogEntry* entry = sky_catalog_entry_of(group, i);
            if(entry && skylanders_is_stored(app, entry->id, entry->variant)) {
                app->list_marks[i / 8] |= (uint8_t)(1U << (i % 8));
            }
        }
        return;
    }

    const uint16_t count = sky_catalog_category_groups(app->category);
    for(uint16_t g = 0; g < count && (g / 8U) < sizeof(app->list_marks); g++) {
        const SkyCatalogGroup* group = sky_catalog_group(app->category, g);
        if(!group) continue;

        for(uint8_t v = 0; v < group->entry_count; v++) {
            const SkyCatalogEntry* entry = sky_catalog_entry_of(group, v);
            if(entry && skylanders_is_stored(app, entry->id, entry->variant)) {
                app->list_marks[g / 8] |= (uint8_t)(1U << (g % 8));
                break;
            }
        }
    }
}

static void skylanders_menu_row(
    void* context,
    uint16_t index,
    char* name,
    size_t name_size,
    char* badge,
    size_t badge_size) {
    SkylandersApp* app = context;
    UNUSED(badge);
    UNUSED(badge_size);
    if(index < app->menu_count) snprintf(name, name_size, "%s", app->menu_items[index].label);
}

static void skylanders_menu_select(uint16_t index, void* context) {
    SkylandersApp* app = context;
    if(index < app->menu_count) {
        view_dispatcher_send_custom_event(app->view_dispatcher, app->menu_items[index].id);
    }
}

// CHANGED: zeigt ein Menue mit demselben Aussehen wie die Figurenlisten (Kopfleiste, Zeilen, Position rechts)
void skylanders_menu_show(
    SkylandersApp* app,
    const char* header,
    const SkyMenuItem* items,
    uint8_t count,
    uint32_t selected_id) {
    app->menu_items = items;
    app->menu_count = count;
    uint16_t selected = 0;
    for(uint8_t i = 0; i < count; i++) {
        if(items[i].id == selected_id) selected = i;
    }
    sky_list_set_header(app->list, header);
    sky_list_set_button_style(app->list, true);
    sky_list_set_row_callback(app->list, skylanders_menu_row, app);
    sky_list_set_select_callback(app->list, skylanders_menu_select, app);
    sky_list_set_count(app->list, count);
    sky_list_set_marks(app->list, NULL, 0);
    sky_list_set_index(app->list, selected);
    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewList);
}

void skylanders_menu_leave(SkylandersApp* app) {
    sky_list_set_button_style(app->list, false);
    app->menu_items = NULL;
    app->menu_count = 0;
}

// CHANGED: Favoriten
bool skylanders_is_favorite(SkylandersApp* app, uint32_t key) {
    return sky_favorites_find(app->fav_keys, app->fav_count, key) >= 0;
}

bool skylanders_toggle_favorite(SkylandersApp* app, uint32_t key) {
    const int32_t at = sky_favorites_find(app->fav_keys, app->fav_count, key);
    bool now_favorite;
    if(at >= 0) {
        for(uint16_t i = (uint16_t)at; i + 1 < app->fav_count; i++) {
            app->fav_keys[i] = app->fav_keys[i + 1];
        }
        app->fav_count--;
        now_favorite = false;
    } else if(app->fav_count < SKY_FAV_MAX) {
        app->fav_keys[app->fav_count++] = key;
        now_favorite = true;
    } else {
        return false; // Liste voll
    }
    sky_favorites_save(app->storage, app->fav_keys, app->fav_count);
    return now_favorite;
}

// CHANGED: Zahl der verschiedenen Figuren im Index (gleiche ID und Variante zaehlen einmal, egal wie viele Kopien)
uint16_t skylanders_index_count(SkylandersApp* app) {
    SkyIndexItem* items = malloc(sizeof(SkyIndexItem) * SKY_MAX_STORED);
    const uint16_t total = sky_index_list(app->storage, items, SKY_MAX_STORED);
    uint16_t unique = 0;
    for(uint16_t i = 0; i < total; i++) {
        bool seen = false;
        for(uint16_t j = 0; j < i && !seen; j++) {
            seen = items[j].id == items[i].id && items[j].variant == items[i].variant;
        }
        if(!seen) unique++;
    }
    free(items);
    return unique;
}

void skylanders_load_figure(SkylandersApp* app) {
    const SkyCatalogEntry* entry = skylanders_active_entry(app);
    if(!entry) return;

    app->figure_stored = sky_storage_load(app->storage, entry->id, entry->variant, &app->figure);

    if(!app->figure_stored) {
        uint8_t nuid[4];
        furi_hal_random_fill_buf(nuid, sizeof(nuid));
        sky_figure_create(&app->figure, entry->id, entry->variant, nuid);
    }

    app->figure_has_save = sky_figure_get_stats(&app->figure, &app->stats);
}

bool skylanders_save_figure(SkylandersApp* app) {
    const SkyCatalogEntry* entry = skylanders_active_entry(app);
    if(!entry) return false;
    return sky_storage_save(app->storage, entry->id, entry->variant, &app->figure);
}

void skylanders_commit_stats(SkylandersApp* app) {
    DateTime now;
    furi_hal_rtc_get_datetime(&now);

    app->stats.last_placed.minute = now.minute;
    app->stats.last_placed.hour = now.hour;
    app->stats.last_placed.day = now.day;
    app->stats.last_placed.month = now.month;
    app->stats.last_placed.year = now.year;

    sky_figure_set_stats(&app->figure, &app->stats);
    app->figure_stored = skylanders_save_figure(app);
    app->figure_has_save = sky_figure_get_stats(&app->figure, &app->stats);
    skylanders_build_detail_lines(app);
}

static void detail_add(SkylandersApp* app, const char* label, const char* fmt, ...) {
    if(app->detail_line_count >= SKY_DETAIL_MAX_LINES) return;

    const uint8_t i = app->detail_line_count++;
    snprintf(app->detail_label[i], SKY_DETAIL_LABEL_LEN, "%s", label);

    va_list args;
    va_start(args, fmt);
    vsnprintf(app->detail_value[i], SKY_DETAIL_VALUE_LEN, fmt, args);
    va_end(args);
}

static void format_playtime(char* out, size_t size, uint32_t seconds) {
    const uint32_t hours = seconds / 3600U;
    const uint32_t minutes = (seconds % 3600U) / 60U;

    if(hours > 0) {
        snprintf(out, size, "%luh %02lum", (unsigned long)hours, (unsigned long)minutes);
    } else {
        snprintf(out, size, "%lum %02lus", (unsigned long)minutes, (unsigned long)(seconds % 60U));
    }
}

static uint8_t popcount32(uint32_t v) {
    uint8_t n = 0;
    while(v) {
        n = (uint8_t)(n + (v & 1U));
        v >>= 1;
    }
    return n;
}

void skylanders_build_detail_lines(SkylandersApp* app) {
    app->detail_line_count = 0;

    const SkyCatalogEntry* entry = skylanders_active_entry(app);
    if(!entry) return;

    detail_add(app, "Element", "%s", sky_element_name((SkyElement)entry->element));
    detail_add(app, "Type", "%s", sky_type_name((SkyType)entry->type));
    detail_add(app, "Game", "%s", sky_game_name((SkyGame)entry->game));
    detail_add(app, "Toy ID", "%u", entry->id);
    detail_add(app, "Variant", "0x%04X", entry->variant);

    uint8_t nuid[4];
    sky_figure_get_nuid(&app->figure, nuid);
    detail_add(app, "UID", "%02X%02X%02X%02X", nuid[0], nuid[1], nuid[2], nuid[3]);

    char toy_code[12];
    sky_compute_toy_code(sky_figure_get_trading_id(&app->figure), toy_code);
    detail_add(app, "Toy code", "%s", toy_code);

    detail_add(app, "Stored", "%s", app->figure_stored ? "Yes" : "Not yet");

    if(!app->figure_has_save) {
        detail_add(app, "", "Factory fresh");
        detail_add(app, "", "Activate to begin");
        return;
    }

    detail_add(app, "Experience", "%lu", (unsigned long)app->stats.xp);
    detail_add(app, "Gold", "%u", app->stats.money);
    detail_add(app, "Hero points", "%u", app->stats.hero_points);

    char playtime[SKY_DETAIL_VALUE_LEN];
    format_playtime(playtime, sizeof(playtime), app->stats.playtime);
    detail_add(app, "Playtime", "%s", playtime);

    char nickname[SKY_NICKNAME_CHARS + 1];
    sky_figure_nickname_to_ascii(app->stats.nickname, nickname, sizeof(nickname));
    detail_add(app, "Nickname", "%s", nickname[0] ? nickname : "-");

    if(app->stats.hat) {
        detail_add(app, "Hat", "#%u", app->stats.hat);
    }
    if(app->stats.skills) {
        detail_add(app, "Upgrades", "%s path", (app->stats.skills & 0x2) ? "Right" : "Left");
    }
    if(app->stats.platform) {
        char platforms[SKY_DETAIL_VALUE_LEN] = {0};
        size_t used = 0;
        if(app->stats.platform & 0x1)
            used += snprintf(platforms + used, sizeof(platforms) - used, "Wii ");
        if(app->stats.platform & 0x2)
            used += snprintf(platforms + used, sizeof(platforms) - used, "X360 ");
        if(app->stats.platform & 0x4) snprintf(platforms + used, sizeof(platforms) - used, "PS3");
        detail_add(app, "Played on", "%s", platforms);
    }
    if(app->stats.heroic_challenges) {
        detail_add(app, "Challenges", "%u done", popcount32(app->stats.heroic_challenges));
    }

    if(app->stats.last_placed.year) {
        detail_add(
            app,
            "Last used",
            "%04u-%02u-%02u",
            app->stats.last_placed.year,
            app->stats.last_placed.month,
            app->stats.last_placed.day);
    }
}

static bool skylanders_custom_event_callback(void* context, uint32_t event) {
    SkylandersApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool skylanders_back_event_callback(void* context) {
    SkylandersApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

static void skylanders_timer_callback(void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventTick);
}

static SkylandersApp* skylanders_app_alloc(void) {
    SkylandersApp* app = malloc(sizeof(SkylandersApp));
    memset(app, 0, sizeof(SkylandersApp));

    app->gui = furi_record_open(RECORD_GUI);
    app->storage = furi_record_open(RECORD_STORAGE);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);

    sky_storage_init(app->storage);
    app->fav_count = sky_favorites_load(app->storage, app->fav_keys, SKY_FAV_MAX); // CHANGED

    app->view_dispatcher = view_dispatcher_alloc();
    app->scene_manager = scene_manager_alloc(&skylanders_scene_handlers, app);

    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(
        app->view_dispatcher, skylanders_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, skylanders_back_event_callback);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    app->splash = sky_splash_alloc();
    app->folders = sky_folders_alloc();
    app->home = sky_home_alloc(); // CHANGED
    app->grid = sky_grid_alloc(); // CHANGED
    app->filter_game = SKY_FILTER_ALL;
    app->filter_element = SKY_FILTER_ALL;
    app->filter_superchargers = false;
    skylanders_settings_load(app);
    app->list = sky_list_alloc();
    app->detail = sky_detail_alloc();
    app->emulate = sky_emulate_alloc();
    app->scan_view = sky_scan_alloc(); // CHANGED
    app->scan_result_view = sky_scan_result_alloc(); // CHANGED
    app->swap = sky_swap_alloc();
    app->submenu = submenu_alloc();
    app->popup = popup_alloc();
    app->widget = widget_alloc();
    app->text_input = text_input_alloc();
    app->number_input = number_input_alloc();

    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewSplash, sky_splash_get_view(app->splash));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewFolders, sky_folders_get_view(app->folders));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewHome, sky_home_get_view(app->home)); // CHANGED
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewGrid, sky_grid_get_view(app->grid)); // CHANGED
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewList, sky_list_get_view(app->list));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewDetail, sky_detail_get_view(app->detail));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewEmulate, sky_emulate_get_view(app->emulate));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewScan, sky_scan_get_view(app->scan_view)); // CHANGED
    view_dispatcher_add_view(
        app->view_dispatcher,
        SkylandersViewScanResult,
        sky_scan_result_get_view(app->scan_result_view)); // CHANGED
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewSwap, sky_swap_get_view(app->swap));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewSubmenu, submenu_get_view(app->submenu));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewPopup, popup_get_view(app->popup));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewWidget, widget_get_view(app->widget));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewTextInput, text_input_get_view(app->text_input));
    view_dispatcher_add_view(
        app->view_dispatcher, SkylandersViewNumberInput, number_input_get_view(app->number_input));

    app->nfc = nfc_alloc();
    app->mfc_data = mf_classic_alloc();
    app->scanner = sky_scanner_alloc(app->nfc);
    app->timer = furi_timer_alloc(skylanders_timer_callback, FuriTimerTypePeriodic, app);

    return app;
}

static void skylanders_app_free(SkylandersApp* app) {
    furi_assert(app);

    furi_timer_stop(app->timer);
    furi_timer_free(app->timer);

    if(app->sky_listener) { // CHANGED: eigener Emulator
        sky_listener_free(app->sky_listener);
        app->sky_listener = NULL;
    }
    sky_scanner_free(app->scanner);
    mf_classic_free(app->mfc_data);
    nfc_free(app->nfc);

    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewSplash);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewFolders);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewHome); // CHANGED
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewGrid); // CHANGED
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewList);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewDetail);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewEmulate);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewScan); // CHANGED
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewScanResult); // CHANGED
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewSwap);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewSubmenu);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewPopup);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewWidget);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewTextInput);
    view_dispatcher_remove_view(app->view_dispatcher, SkylandersViewNumberInput);

    sky_splash_free(app->splash);
    sky_folders_free(app->folders);
    sky_home_free(app->home); // CHANGED
    sky_grid_free(app->grid); // CHANGED
    sky_list_free(app->list);
    sky_detail_free(app->detail);
    sky_emulate_free(app->emulate);
    sky_scan_free(app->scan_view); // CHANGED
    sky_scan_result_free(app->scan_result_view); // CHANGED
    sky_swap_free(app->swap);
    submenu_free(app->submenu);
    popup_free(app->popup);
    widget_free(app->widget);
    text_input_free(app->text_input);
    number_input_free(app->number_input);

    scene_manager_free(app->scene_manager);
    view_dispatcher_free(app->view_dispatcher);

    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_GUI);

    free(app);
}

int32_t skylanders_app(void* p) {
    UNUSED(p);

    SkylandersApp* app = skylanders_app_alloc();

    scene_manager_next_scene(app->scene_manager, SkylandersSceneSplash);
    view_dispatcher_run(app->view_dispatcher);

    skylanders_app_free(app);
    return 0;
}
