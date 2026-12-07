// CHANGED: einziger Bildschirm des USB-Portals; Zurueck beendet es, speichert die Staende und startet Skylanders.
#include "../portal_of_flipper_i.h"
#include "../pof_token.h"
#include <loader/loader.h>

static void pof_scene_main_refresh(PoFApp* pof) {
    VirtualPortal* vp = pof->virtual_portal;
    uint8_t count = 0;
    const char* first = NULL;
    for(int i = 0; i < POF_TOKEN_LIMIT; i++) {
        if(vp->tokens[i]->loaded) {
            if(!first) first = vp->tokens[i]->dev_name;
            count++;
        }
    }
    const uint8_t mode = !pof->from_skylanders ? 0 : (pof->pof_usb ? 2 : 1);
    pof_status_update(pof->status, mode, first, count, vp->active);
}

static void pof_scene_main_plus(void* context) {
    PoFApp* pof = context;
    if(pof->from_skylanders) {
        view_dispatcher_send_custom_event(pof->view_dispatcher, PoFCustomEventAdd);
    }
}

// Speichert die Staende in die .nfc-Dateien und startet danach Skylanders (mit `args`, NULL = normal)
static void pof_scene_main_finish(PoFApp* pof, bool add) {
    VirtualPortal* vp = pof->virtual_portal;
    FuriString* args = furi_string_alloc();
    if(add) furi_string_set_str(args, "add");

    for(int i = 0; i < POF_TOKEN_LIMIT; i++) {
        PoFToken* token = vp->tokens[i];
        if(!token->loaded) continue;
        if(add) furi_string_cat_printf(args, "|%s", furi_string_get_cstr(token->load_path));
        pof_token_clear(token, true); // schreibt den Stand in die .nfc zurueck
    }

    Loader* loader = furi_record_open(RECORD_LOADER);
    loader_enqueue_launch(
        loader,
        "/ext/apps/NFC/skylanders.fap", // CHANGED: App heisst nicht mehr Skylanders
        add ? furi_string_get_cstr(args) : NULL,
        LoaderDeferredLaunchFlagGui);
    furi_record_close(RECORD_LOADER);
    furi_string_free(args);

    scene_manager_stop(pof->scene_manager);
    view_dispatcher_stop(pof->view_dispatcher);
}

void pof_scene_main_on_enter(void* context) {
    PoFApp* pof = context;
    pof_status_set_plus_callback(pof->status, pof_scene_main_plus, pof);
    pof_scene_main_refresh(pof);
    view_dispatcher_switch_to_view(pof->view_dispatcher, PoFViewStatus);
}

bool pof_scene_main_on_event(void* context, SceneManagerEvent event) {
    PoFApp* pof = context;
    if(event.type == SceneManagerEventTypeTick) {
        pof_scene_main_refresh(pof);
        return true;
    }

    if(event.type == SceneManagerEventTypeCustom && event.event == PoFCustomEventAdd) {
        pof_scene_main_finish(pof, true);
        return true;
    }

    if(event.type == SceneManagerEventTypeBack) {
        if(pof->from_skylanders) {
            pof_scene_main_finish(pof, false);
        } else {
            scene_manager_stop(pof->scene_manager);
            view_dispatcher_stop(pof->view_dispatcher);
        }
        return true;
    }

    return false;
}

void pof_scene_main_on_exit(void* context) {
    UNUSED(context);
}
