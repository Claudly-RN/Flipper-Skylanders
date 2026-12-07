#include "sky_portal.h"
#include "sky_import.h"
#include "sky_nfc.h"
#include "sky_storage.h"

#include <loader/loader.h>
#include <toolbox/path.h>

#define TAG "SkyPortal"

uint8_t sky_portal_sync(Storage* storage) {
    uint8_t count = 0;
    if(!storage_dir_exists(storage, SKY_PORTAL_FOLDER)) return 0;

    // Dateinamen zuerst sammeln, danach einlesen (das Verzeichnis bleibt nicht waehrend des Importierens offen)
    FuriString* names = furi_string_alloc();
    File* dir = storage_file_alloc(storage);
    if(storage_dir_open(dir, SKY_PORTAL_FOLDER)) {
        FileInfo info;
        char name[96];
        while(storage_dir_read(dir, &info, name, sizeof(name))) {
            if(file_info_is_dir(&info)) continue;
            furi_string_cat_printf(names, "%s\n", name);
        }
    }
    storage_dir_close(dir);
    storage_file_free(dir);

    NfcDevice* device = nfc_device_alloc();
    SkyFigure* fig = malloc(sizeof(SkyFigure));
    FuriString* path = furi_string_alloc();
    FuriString* line = furi_string_alloc();
    size_t pos = 0;
    while(pos < furi_string_size(names)) {
        size_t end = furi_string_search_char(names, '\n', pos);
        if(end == FURI_STRING_FAILURE) break;
        furi_string_set_n(line, names, pos, end - pos);
        pos = end + 1;

        furi_string_printf(path, SKY_PORTAL_FOLDER "/%s", furi_string_get_cstr(line));
        if(furi_string_end_with(line, ".nfc")) {
            // Das Portal hat den Spielstand in die Datei zurueckgeschrieben: die Sammlung ersetzen.
            SkyImportResult res =
                sky_import_file(storage, device, fig, furi_string_get_cstr(path), true, false);
            if(res == SkyImportStored) {
                count++;
            } else {
                FURI_LOG_W(TAG, "Sync failed (%d): %s", (int)res, furi_string_get_cstr(path));
            }
        }
        storage_simply_remove(storage, furi_string_get_cstr(path));
    }

    furi_string_free(line);
    furi_string_free(path);
    free(fig);
    nfc_device_free(device);
    furi_string_free(names);
    return count;
}

void sky_portal_open(const char* paths) {
    Loader* loader = furi_record_open(RECORD_LOADER);
    loader_enqueue_launch(loader, SKY_PORTAL_APP_PATH, paths, LoaderDeferredLaunchFlagGui);
    furi_record_close(RECORD_LOADER);
}

bool sky_portal_launch(
    Storage* storage,
    const SkyFigure* fig,
    const char* name,
    const char* existing) {
    if(!storage_file_exists(storage, SKY_PORTAL_APP_PATH)) return false;

    const bool first = !existing || !existing[0];
    if(first) sky_portal_sync(storage); // alte, noch nicht zurueckgeholte Staende zuerst sichern
    storage_common_mkdir(storage, SKY_PORTAL_FOLDER);

    FuriString* path = furi_string_alloc();
    sky_nfc_export_path(SKY_PORTAL_FOLDER, name, path);

    bool ok = true;
    // Eine Figur, die schon im Portal ist, wird nicht ueberschrieben (die Datei hat den neueren Stand).
    const bool already = !first && strstr(existing, furi_string_get_cstr(path));
    if(!already) ok = sky_nfc_export_to(storage, fig, SKY_PORTAL_FOLDER, name, NULL);

    if(ok) {
        FuriString* args = furi_string_alloc();
        if(first || already) {
            furi_string_set(args, first ? furi_string_get_cstr(path) : existing);
        } else {
            furi_string_printf(args, "%s|%s", existing, furi_string_get_cstr(path));
        }
        sky_portal_open(furi_string_get_cstr(args));
        furi_string_free(args);
    }
    furi_string_free(path);
    return ok;
}
