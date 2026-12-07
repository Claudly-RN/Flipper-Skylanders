// CHANGED: Index = Archiv der echten Figuren (new, not part of the original app).
// Eine Zeile pro Figur (gleiche ID und Variante), bei mehreren exakt gleichen Kopien steht die Zahl rechts und
// OK oeffnet die Liste der Kopien. Ganz unten steht "+ Scan new figure". Rechts zeigt die Aktionen
// (Scan, Import, Export). Emuliert wird hier nichts (siehe Emulate).
#include "../skylanders_i.h"
#include "skylanders_scene.h"

typedef struct {
    uint32_t key; // ID << 16 | Variante
    const char* group; // Figurname, NULL = Katalog kennt die Figur nicht
    const char* label; // Variante
    uint8_t game;
    uint8_t element;
    uint16_t copies; // Anzahl exakt gleicher Figuren (verschiedene UID)
    uint8_t nuid[4]; // UID der ersten Kopie
} MyFigureRow;

static MyFigureRow* rows = NULL;
static uint16_t row_count = 0;

static int my_figures_compare(const MyFigureRow* x, const MyFigureRow* y) {
    if(!x->group && !y->group) return (x->key > y->key) - (x->key < y->key);
    if(!x->group) return 1; // Unbekannte ans Ende
    if(!y->group) return -1;
    // Ordnung: nach Spiel (Erscheinungsreihenfolge), dann Element, dann Name
    if(x->game != y->game) return (x->game > y->game) - (x->game < y->game);
    if(x->element != y->element) return (x->element > y->element) - (x->element < y->element);
    int c = strcmp(x->group, y->group);
    if(c) return c;
    c = strcmp(x->label, y->label);
    if(c) return c;
    return (x->key > y->key) - (x->key < y->key); // gleiche Figuren liegen nebeneinander
}

static void my_figures_build(SkylandersApp* app) {
    free(rows);
    rows = NULL;
    row_count = 0;

    SkyIndexItem* items = malloc(sizeof(SkyIndexItem) * SKY_MAX_STORED);
    const uint16_t total = sky_index_list(app->storage, items, SKY_MAX_STORED);
    if(total == 0) {
        free(items);
        return;
    }

    MyFigureRow* all = malloc(sizeof(MyFigureRow) * total);
    for(uint16_t i = 0; i < total; i++) {
        MyFigureRow* r = &all[i];
        r->key = ((uint32_t)items[i].id << 16) | items[i].variant;
        r->copies = 1;
        memcpy(r->nuid, items[i].nuid, 4);
        const SkyCatalogEntry* entry = sky_catalog_find(items[i].id, items[i].variant);
        if(entry) {
            const SkyCatalogGroup* group =
                sky_catalog_group_of_entry((uint16_t)(entry - sky_catalog_entries));
            r->group = group ? sky_catalog_group_name(group) : NULL;
            r->label = sky_catalog_entry_label(entry);
            r->game = entry->game;
            r->element = (uint8_t)entry->element;
        } else {
            r->group = NULL;
            r->label = "";
            r->game = 0xFF;
            r->element = 0xFF;
        }
    }
    free(items);

    // Einfache Sortierung durch Einfuegen (qsort gehoert nicht zur API fuer Apps, hoechstens 800 Eintraege)
    for(uint16_t i = 1; i < total; i++) {
        MyFigureRow current = all[i];
        int32_t j = (int32_t)i - 1;
        while(j >= 0 && my_figures_compare(&all[j], &current) > 0) {
            all[j + 1] = all[j];
            j--;
        }
        all[j + 1] = current;
    }

    // Gleiche Figuren (gleiche ID und Variante) zu einer Zeile zusammenfassen
    for(uint16_t i = 0; i < total; i++) {
        if(row_count > 0 && all[i].key == all[row_count - 1].key) {
            all[row_count - 1].copies++;
        } else {
            all[row_count++] = all[i];
        }
    }
    rows = all;
}

static void my_figures_row(
    void* context,
    uint16_t index,
    char* name,
    size_t name_size,
    char* badge,
    size_t badge_size) {
    UNUSED(context);

    if(index == row_count) {
        snprintf(name, name_size, "+ Scan new figure"); // ganz unten: neue Figur einlesen
        return;
    }
    if(index > row_count) return;
    const MyFigureRow* r = &rows[index];

    if(!r->group) {
        snprintf(
            name,
            name_size,
            "Unknown %04X-%04X",
            (unsigned)(r->key >> 16),
            (unsigned)(r->key & 0xFFFF));
    } else if(r->label[0]) {
        snprintf(name, name_size, "%s (%s)", r->group, r->label);
    } else {
        snprintf(name, name_size, "%s", r->group);
    }
    if(r->copies > 1) snprintf(badge, badge_size, "%u", r->copies);
}

// Kopfzeile rechts: Spiel der gewaehlten Figur, ausgeschrieben, bei Kopien mit der Zahl in Klammern
static void my_figures_tag(void* context, uint16_t index, char* out, size_t out_size) {
    UNUSED(context);
    if(index >= row_count) return;
    const MyFigureRow* r = &rows[index];
    const char* game = r->group ? sky_game_name((SkyGame)r->game) : "Unknown";
    if(r->copies > 1) {
        snprintf(out, out_size, "%s (%u)", game, r->copies);
    } else {
        snprintf(out, out_size, "%s", game);
    }
}

// Hinweis nach einer Sekunde in der gewaehlten Zeile: Rechts zeigt die Aktionen (Scan, Import, Export)
static void my_figures_hint(void* context, uint16_t index, char* out, size_t out_size) {
    UNUSED(context);
    if(index <= row_count) snprintf(out, out_size, "> Actions"); // auch bei der Scan-Zeile
}

static void my_figures_right(uint16_t index, void* context) {
    UNUSED(index);
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventIndexOptions);
}

static void my_figures_select(uint16_t index, void* context) {
    SkylandersApp* app = context;
    view_dispatcher_send_custom_event(
        app->view_dispatcher, SkylandersCustomEventMyFigureOpen + index);
}

void skylanders_scene_my_figures_on_enter(void* context) {
    SkylandersApp* app = context;

    my_figures_build(app);

    static char header[24];
    snprintf(header, sizeof(header), "Index %u/%u", row_count, (unsigned)sky_catalog_entry_total);
    sky_list_set_header(app->list, header);
    sky_list_set_row_callback(app->list, my_figures_row, app);
    sky_list_set_select_callback(app->list, my_figures_select, app);
    sky_list_set_tag_callback(app->list, my_figures_tag, app);
    sky_list_set_hint_callback(app->list, my_figures_hint, app);
    sky_list_set_right_callback(app->list, my_figures_right, app);
    furi_timer_start(app->timer, furi_ms_to_ticks(300)); // Takt fuer den Hinweis
    sky_list_set_count(app->list, (uint16_t)(row_count + 1)); // + die Zeile zum Einlesen
    sky_list_set_marks(app->list, NULL, 0);
    sky_list_set_index(
        app->list,
        (uint16_t)scene_manager_get_scene_state(app->scene_manager, SkylandersSceneMyFigures));

    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewList);
}

bool skylanders_scene_my_figures_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;

    if(event.type != SceneManagerEventTypeCustom) return false;

    if(event.event == SkylandersCustomEventTick) {
        sky_list_tick(app->list);
        return true;
    }
    if(event.event == SkylandersCustomEventIndexOptions) {
        scene_manager_set_scene_state(
            app->scene_manager, SkylandersSceneMyFigures, sky_list_get_index(app->list));
        scene_manager_next_scene(app->scene_manager, SkylandersSceneIndexMenu);
        return true;
    }
    if(event.event < SkylandersCustomEventMyFigureOpen ||
       event.event >= SkylandersCustomEventMyFigureOpen + SKY_MAX_STORED + 1) {
        return false;
    }

    const uint16_t index = (uint16_t)(event.event - SkylandersCustomEventMyFigureOpen);
    scene_manager_set_scene_state(app->scene_manager, SkylandersSceneMyFigures, index);

    if(index == row_count) {
        // unterste Zeile: bereit fuer das Einlesen einer neuen Figur
        scene_manager_next_scene(app->scene_manager, SkylandersSceneScan);
        return true;
    }
    if(index > row_count) return true;

    app->index_key = rows[index].key;
    memcpy(app->index_nuid, rows[index].nuid, 4);
    if(rows[index].copies > 1) {
        // mehrere exakt gleiche Figuren: Liste der Kopien
        scene_manager_set_scene_state(app->scene_manager, SkylandersSceneIndexCopies, 0);
        scene_manager_next_scene(app->scene_manager, SkylandersSceneIndexCopies);
    } else {
        scene_manager_next_scene(app->scene_manager, SkylandersSceneIndexFigure);
    }
    return true;
}

void skylanders_scene_my_figures_on_exit(void* context) {
    SkylandersApp* app = context;
    scene_manager_set_scene_state(
        app->scene_manager, SkylandersSceneMyFigures, sky_list_get_index(app->list));
    // die Liste wird auch von anderen Szenen benutzt: Rueckrufe wieder loesen
    sky_list_set_icon_callback(app->list, NULL, NULL);
    sky_list_set_tag_callback(app->list, NULL, NULL);
    sky_list_set_hint_callback(app->list, NULL, NULL);
    sky_list_set_right_callback(app->list, NULL, NULL);
    furi_timer_stop(app->timer);
    sky_list_set_empty_text(app->list, NULL, NULL, NULL);
    free(rows);
    rows = NULL;
    row_count = 0;
}
