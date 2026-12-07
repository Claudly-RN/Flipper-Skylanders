// CHANGED: Import von .nfc-Dateien oder ganzen Ordnern (new, not part of the original app).
#include "../skylanders_i.h"
#include "skylanders_scene.h"
#include <toolbox/path.h>
#include "../helpers/sky_import.h"

#include <dialogs/dialogs.h>

#define IMPORT_PATH_MAX     (200)
#define IMPORT_NAME_MAX     (128)
#define IMPORT_UPDATE_EVERY (3)

typedef struct {
    File* dir; // nur beim Import eines Ordners
    NfcDevice* device;
    SkyFigure* fig;
    char base[IMPORT_PATH_MAX];
    bool is_dir;
    bool replace;
    bool finished;
    uint16_t seen; // verarbeitete .nfc-Dateien
    uint16_t result[SkyImportResultCount];
} SkyImportState;

static void skylanders_scene_import_progress(SkylandersApp* app, SkyImportState* st) {
    char text[40];
    snprintf(text, sizeof(text), "%u files, %u imported", st->seen, st->result[SkyImportStored]);

    widget_reset(app->widget);
    widget_add_string_element(
        app->widget, 64, 14, AlignCenter, AlignCenter, FontPrimary, "Importing...");
    widget_add_string_element(app->widget, 64, 34, AlignCenter, AlignCenter, FontSecondary, text);
    widget_add_string_element(
        app->widget, 64, 52, AlignCenter, AlignCenter, FontSecondary, "Back to stop");
}

static void skylanders_scene_import_show_result(SkylandersApp* app, SkyImportState* st) {
    char text[160];
    int len = snprintf(text, sizeof(text), "Imported: %u\n", st->result[SkyImportStored]);
    if(st->result[SkyImportExists]) {
        len += snprintf(
            text + len, sizeof(text) - len, "Already there: %u\n", st->result[SkyImportExists]);
    }
    if(st->result[SkyImportBadCrc]) {
        len += snprintf(
            text + len, sizeof(text) - len, "Bad checksum: %u\n", st->result[SkyImportBadCrc]);
    }
    if(st->result[SkyImportBadData]) {
        len += snprintf(
            text + len, sizeof(text) - len, "Data unreadable: %u\n", st->result[SkyImportBadData]);
    }
    const uint16_t other = st->result[SkyImportNotMfc] + st->result[SkyImportIncomplete] +
                           st->result[SkyImportReadError] + st->result[SkyImportSaveError];
    if(other) snprintf(text + len, sizeof(text) - len, "Other errors: %u\n", other);

    widget_reset(app->widget);
    widget_add_string_element(
        app->widget,
        64,
        6,
        AlignCenter,
        AlignCenter,
        FontPrimary,
        st->seen ? "Import finished" : "No .nfc files");
    widget_add_text_box_element(app->widget, 0, 14, 128, 50, AlignCenter, AlignTop, text, false);

    notification_message(
        app->notifications, st->result[SkyImportStored] ? &sequence_success : &sequence_error);
}

// Dateiauswahl und Rückfrage. Gibt false zurück, wenn der Nutzer abbricht.
static bool skylanders_scene_import_choose(SkylandersApp* app, SkyImportState* st) {
    DialogsApp* dialogs = furi_record_open(RECORD_DIALOGS);
    FuriString* start = furi_string_alloc_set_str(EXT_PATH("nfc/Skylanders/All Skylanders"));
    FuriString* chosen = furi_string_alloc();
    bool ok = false;

    if(!storage_dir_exists(app->storage, furi_string_get_cstr(start))) {
        furi_string_set_str(start, EXT_PATH("nfc"));
    }

    DialogsFileBrowserOptions options;
    dialog_file_browser_set_basic_options(&options, ".nfc", NULL);
    options.base_path = EXT_PATH("");
    options.skip_assets = true;
    options.hide_dot_files = true;

    do {
        if(!dialog_file_browser_show(dialogs, chosen, start, &options)) break;

        // Die Dateiauswahl der Firmwares kann keinen ganzen Ordner waehlen (nur Momentum kennt eine Erweiterung),
        // deshalb wird nach der Datei gefragt, ob nur sie oder der ganze Ordner eingelesen werden soll.
        if(!storage_dir_exists(app->storage, furi_string_get_cstr(chosen))) {
            DialogMessage* which = dialog_message_alloc();
            dialog_message_set_header(which, "Import", 64, 4, AlignCenter, AlignTop);
            dialog_message_set_text(
                which,
                "Only this file or all\n.nfc files in its folder?",
                64,
                30,
                AlignCenter,
                AlignCenter);
            dialog_message_set_buttons(which, "File", NULL, "Folder");
            DialogMessageButton pick = dialog_message_show(dialogs, which);
            dialog_message_free(which);
            if(pick == DialogMessageButtonBack) break;
            if(pick == DialogMessageButtonRight) {
                FuriString* folder = furi_string_alloc();
                path_extract_dirname(furi_string_get_cstr(chosen), folder);
                furi_string_set(chosen, folder);
                furi_string_free(folder);
            }
        }

        snprintf(st->base, sizeof(st->base), "%s", furi_string_get_cstr(chosen));
        st->is_dir = storage_dir_exists(app->storage, st->base);

        DialogMessage* message = dialog_message_alloc();
        dialog_message_set_header(message, "Replace figures?", 64, 4, AlignCenter, AlignTop);
        dialog_message_set_text(
            message,
            "Figures that are already\nin the collection:",
            64,
            30,
            AlignCenter,
            AlignCenter);
        dialog_message_set_buttons(message, "Keep", NULL, "Replace");
        DialogMessageButton button = dialog_message_show(dialogs, message);
        dialog_message_free(message);

        if(button == DialogMessageButtonBack) break;
        st->replace = (button == DialogMessageButtonRight);
        ok = true;
    } while(false);

    furi_string_free(chosen);
    furi_string_free(start);
    furi_record_close(RECORD_DIALOGS);
    return ok;
}

static void skylanders_scene_import_free(SkylandersApp* app) {
    SkyImportState* st = app->import_state;
    if(!st) return;
    if(st->dir) {
        storage_dir_close(st->dir);
        storage_file_free(st->dir);
    }
    nfc_device_free(st->device);
    free(st->fig);
    free(st);
    app->import_state = NULL;
}

void skylanders_scene_import_on_enter(void* context) {
    SkylandersApp* app = context;

    SkyImportState* st = malloc(sizeof(SkyImportState));
    memset(st, 0, sizeof(SkyImportState));
    app->import_state = st;

    if(!skylanders_scene_import_choose(app, st)) {
        skylanders_scene_import_free(app);
        scene_manager_previous_scene(app->scene_manager);
        return;
    }

    st->device = nfc_device_alloc();
    st->fig = malloc(sizeof(SkyFigure));

    if(st->is_dir) {
        st->dir = storage_file_alloc(app->storage);
        if(!storage_dir_open(st->dir, st->base)) st->finished = true;
    }

    skylanders_scene_import_progress(app, st);
    view_dispatcher_switch_to_view(app->view_dispatcher, SkylandersViewWidget);
    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventImportStep);
}

static void skylanders_scene_import_finish(SkylandersApp* app, SkyImportState* st) {
    st->finished = true;
    if(st->dir) {
        storage_dir_close(st->dir);
        storage_file_free(st->dir);
        st->dir = NULL;
    }
    skylanders_scene_import_show_result(app, st);
}

static bool skylanders_name_is_nfc(const char* name) {
    const size_t len = strlen(name);
    return len > 4 && strcasecmp(name + len - 4, ".nfc") == 0;
}

static void skylanders_scene_import_step(SkylandersApp* app, SkyImportState* st) {
    if(st->finished) return;

    char path[IMPORT_PATH_MAX + IMPORT_NAME_MAX + 2];

    if(!st->is_dir) {
        SkyImportResult r =
            sky_import_file(app->storage, st->device, st->fig, st->base, st->replace, true);
        st->seen++;
        st->result[r]++;
        skylanders_scene_import_finish(app, st);
        return;
    }

    FileInfo info;
    char name[IMPORT_NAME_MAX];
    if(!st->dir || !storage_dir_read(st->dir, &info, name, sizeof(name))) {
        skylanders_scene_import_finish(app, st);
        return;
    }

    if(!(info.flags & FSF_DIRECTORY) && skylanders_name_is_nfc(name)) {
        snprintf(path, sizeof(path), "%s/%s", st->base, name);
        SkyImportResult r =
            sky_import_file(app->storage, st->device, st->fig, path, st->replace, true);
        st->seen++;
        st->result[r]++;
        if(st->seen % IMPORT_UPDATE_EVERY == 0) skylanders_scene_import_progress(app, st);
    }

    view_dispatcher_send_custom_event(app->view_dispatcher, SkylandersCustomEventImportStep);
}

bool skylanders_scene_import_on_event(void* context, SceneManagerEvent event) {
    SkylandersApp* app = context;
    SkyImportState* st = app->import_state;
    if(!st) return false;

    if(event.type == SceneManagerEventTypeCustom &&
       event.event == SkylandersCustomEventImportStep) {
        skylanders_scene_import_step(app, st);
        return true;
    }

    if(event.type == SceneManagerEventTypeBack) {
        if(!st->finished) {
            skylanders_scene_import_finish(app, st); // Abbruch: bisherige Ergebnisse zeigen
        } else {
            skylanders_back_to_menu(app); // CHANGED: Folders oder Home
        }
        return true;
    }

    return false;
}

void skylanders_scene_import_on_exit(void* context) {
    SkylandersApp* app = context;
    skylanders_scene_import_free(app);
    widget_reset(app->widget);
}
