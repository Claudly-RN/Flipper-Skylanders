#pragma once

#include "helpers/sky_catalog.h"
#include "helpers/sky_crypto.h"
#include "helpers/sky_figure.h"
#include "helpers/sky_nfc.h"
#include "helpers/sky_index.h" // CHANGED
#include "helpers/sky_listener.h" // CHANGED: eigener Emulator ohne Firmware-Patch
#include "helpers/sky_favorites.h" // CHANGED
#include "helpers/sky_storage.h"

#include "views/sky_splash.h"
#include "views/sky_folders.h"
#include "views/sky_home.h" // CHANGED
#include "views/sky_grid.h" // CHANGED
#include "views/sky_list.h"
#include "views/sky_detail.h"
#include "views/sky_emulate.h"
#include "views/sky_scan.h" // CHANGED
#include "views/sky_scan_result.h" // CHANGED
#include "views/sky_swap.h"

#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/scene_manager.h>
#include <gui/modules/submenu.h>
#include <gui/modules/popup.h>
#include <gui/modules/widget.h>
#include <gui/modules/text_input.h>
#include <gui/modules/number_input.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>
#include <nfc/nfc.h>

#define SKY_TAG "Skylanders"

#define SKY_LIST_MARK_BYTES (32)

#define SKY_MAX_GROUPS (200) // CHANGED: groesste Kategorie hat 177 Gruppen
#define SKY_FILTER_ALL (0xFF) // CHANGED: kein Filter

#define SKY_MAX_STORED (800) // CHANGED: war 192, für importierte Sammlungen (782 Dumps)

// CHANGED: Eintrag eines Menues im Listen-Stil (siehe skylanders_menu_show)
typedef struct {
    uint32_t id; // wird als Ereignis gesendet
    const char* label;
} SkyMenuItem;

typedef enum {
    SkylandersViewSplash,
    SkylandersViewHome, // CHANGED
    SkylandersViewGrid, // CHANGED
    SkylandersViewFolders,
    SkylandersViewList,
    SkylandersViewDetail,
    SkylandersViewEmulate,
    SkylandersViewScan, // CHANGED
    SkylandersViewScanResult, // CHANGED
    SkylandersViewSwap,
    SkylandersViewSubmenu,
    SkylandersViewPopup,
    SkylandersViewWidget,
    SkylandersViewTextInput,
    SkylandersViewNumberInput,
} SkylandersViewId;

typedef enum {
    SkylandersCustomEventStart = 100,
    SkylandersCustomEventFolderOpen,
    SkylandersCustomEventScanOpen,
    SkylandersCustomEventSwapOpen,
    SkylandersCustomEventSwapConfirm,
    SkylandersCustomEventSwapToggle,
    SkylandersCustomEventListSelect,
    SkylandersCustomEventActivate,
    SkylandersCustomEventActions,
    SkylandersCustomEventScanFinished,
    SkylandersCustomEventTick,
    SkylandersCustomEventImportStep, // CHANGED
    SkylandersCustomEventExportStep, // CHANGED
    SkylandersCustomEventListPlay, // CHANGED: OK in der Skylanders-Liste = Detail-Ansicht der ersten Variante
    SkylandersCustomEventIndexOptions, // CHANGED: Rechts in der Index-Liste: Scan, Import, Export
    SkylandersCustomEventHomeBase = 300, // CHANGED: 300 + Kachel (SkyHomeTile)
    SkylandersCustomEventGridBase = 3000, // CHANGED: 3000 + Eintrag im Raster
    SkylandersCustomEventMyFigureOpen = 1000, // CHANGED: 1000 + Listenposition
    SkylandersCustomEventMyFigurePlay = 2000, // CHANGED: 2000 + Listenposition (langes OK)
    SkylandersCustomEventPopupBack,
} SkylandersCustomEvent;

typedef enum {
    SkyEditFieldXp,
    SkyEditFieldMoney,
    SkyEditFieldHeroPoints,
    SkyEditFieldHat,
} SkyEditField;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    Storage* storage;
    NotificationApp* notifications;

    SkySplashView* splash;
    SkyFoldersView* folders;
    SkyHomeView* home; // CHANGED
    SkyGridView* grid; // CHANGED: Raster fuer Element- und Spiel-Auswahl
    SkyListView* list;
    SkyDetailView* detail;
    SkyEmulateView* emulate;
    SkyScanView* scan_view; // CHANGED: Bildschirm zum Einlesen
    SkyScanResultView* scan_result_view; // CHANGED: Ergebnis nach dem Einlesen
    SkySwapView* swap;
    Submenu* submenu;
    Popup* popup;
    Widget* widget;
    TextInput* text_input;
    NumberInput* number_input;

    Nfc* nfc;
    SkyListener* sky_listener; // CHANGED: eigener Emulator (siehe helpers/sky_listener.h)
    void* import_state; // CHANGED: Zustand des Imports (skylanders_scene_import.c)
    uint8_t filter_game; // CHANGED: SKY_FILTER_ALL oder SkyGame
    uint8_t filter_element; // CHANGED: SKY_FILTER_ALL oder SkyElement
    bool filter_superchargers; // CHANGED: Items-Liste nur mit den Fahrzeugen aus Skylanders Superchargers
    bool game_first; // CHANGED: Einstellung: erst Spiel waehlen, dann Element
    uint16_t group_map
        [SKY_MAX_GROUPS]; // CHANGED: Liste der Gruppen in Anzeigereihenfolge (Position -> Gruppe)
    uint16_t group_map_count;
    MfClassicData* mfc_data;
    SkyScanner* scanner;
    FuriTimer* timer;
    uint32_t index_key; // CHANGED: gewaehlte Figur im Index (ID << 16 | Variante)
    uint8_t index_nuid[4]; // CHANGED: UID der gewaehlten Kopie im Index
    uint32_t fav_keys[SKY_FAV_MAX]; // CHANGED: Favoriten (ID << 16 | Variante), aelteste zuerst
    uint16_t fav_count;
    const SkyMenuItem* menu_items; // CHANGED: aktuelles Menue (siehe skylanders_menu_show)
    uint8_t menu_count;

    SkyCategory category;
    uint16_t group_index;
    uint16_t variant_index;
    uint8_t list_marks[SKY_LIST_MARK_BYTES];

    uint32_t stored_keys[SKY_MAX_STORED];
    uint16_t stored_count;

    uint16_t swap_halves[SKY_SWAP_ROW_COUNT][SKY_SWAP_MAX_HALVES];
    uint16_t swap_half_count[SKY_SWAP_ROW_COUNT];
    uint16_t swap_choice[SKY_SWAP_ROW_COUNT];
    bool swap_mode;
    uint8_t swap_active;
    char swap_combo[28];

    SkyFigure figure;
    SkyStats stats;
    bool figure_stored;
    bool figure_has_save;

    char detail_label[SKY_DETAIL_MAX_LINES][SKY_DETAIL_LABEL_LEN];
    char detail_value[SKY_DETAIL_MAX_LINES][SKY_DETAIL_VALUE_LEN];
    uint8_t detail_line_count;

    volatile uint32_t auth_count;

    char text_buf[SKY_NICKNAME_CHARS + 1];
    char name_buf[48];
    int32_t edit_value;
    SkyEditField edit_field;
    SkyScanResult scan_result;
    uint16_t scan_id;
    uint16_t scan_variant;
} SkylandersApp;

const SkyCatalogGroup* skylanders_current_group(SkylandersApp* app);

const SkyCatalogEntry* skylanders_current_entry(SkylandersApp* app);

const SkyCatalogEntry* skylanders_active_entry(SkylandersApp* app);

void skylanders_swap_collect(SkylandersApp* app);

const SkyCatalogEntry* skylanders_swap_entry(SkylandersApp* app, uint8_t row);

void skylanders_swap_row_name(SkylandersApp* app, uint8_t row, char* out, size_t out_size);

void skylanders_swap_update_combo(SkylandersApp* app);

void skylanders_format_name(SkylandersApp* app, char* out, size_t out_size);

void skylanders_load_figure(SkylandersApp* app);
// CHANGED: Menues (Tools, Edit figure, Import/Export) im Stil der Listen statt des Standard-Untermenues
void skylanders_menu_show(
    SkylandersApp* app,
    const char* header,
    const SkyMenuItem* items,
    uint8_t count,
    uint32_t selected_id);
void skylanders_menu_leave(SkylandersApp* app);

uint16_t skylanders_index_count(SkylandersApp* app); // CHANGED
bool skylanders_is_favorite(SkylandersApp* app, uint32_t key); // CHANGED
bool skylanders_toggle_favorite(SkylandersApp* app, uint32_t key); // CHANGED: true = jetzt Favorit

bool skylanders_save_figure(SkylandersApp* app);

void skylanders_commit_stats(SkylandersApp* app);

void skylanders_build_detail_lines(SkylandersApp* app);

void skylanders_scan_stored(SkylandersApp* app);

// CHANGED: Liste der Gruppen der gewaehlten Kategorie nach Filter (Spiel, Element) und Sortierung (Element, Name)
void skylanders_build_group_map(SkylandersApp* app);
bool skylanders_group_has_game(const SkyCatalogGroup* group, uint8_t game);
bool skylanders_group_is_supercharger_vehicle(const SkyCatalogGroup* group);
void skylanders_settings_save(SkylandersApp* app);

// CHANGED: zurueck zum Katalog-Bildschirm, wenn er im Stapel liegt, sonst zum Hauptmenue
void skylanders_back_to_menu(SkylandersApp* app);

bool skylanders_is_stored(SkylandersApp* app, uint16_t id, uint16_t variant);

void skylanders_refresh_marks(SkylandersApp* app, bool variants);

const char* skylanders_group_badge(SkylandersApp* app, const SkyCatalogGroup* group);
