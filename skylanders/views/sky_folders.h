// CHANGED: Emulate-Menue von Skylanders: 4 Kacheln (Skylanders, Swap Force, Items, Packs). Bei viraya:
// 3 Ordner und zwei Knoepfe unten (Scan, Swap).
#pragma once

#include <gui/view.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkyFoldersView SkyFoldersView;

#define SKY_FOLDERS_ACTION_SWAP (-2)

// Kategorie (0 Skylanders, 1 Items, 2 Packs) oder SKY_FOLDERS_ACTION_SWAP
typedef void (*SkyFoldersCallback)(int32_t folder, void* context);

SkyFoldersView* sky_folders_alloc(void);
void sky_folders_free(SkyFoldersView* instance);
View* sky_folders_get_view(SkyFoldersView* instance);
void sky_folders_set_callback(SkyFoldersView* instance, SkyFoldersCallback callback, void* context);

// Zahl einer Kategorie-Kachel (index 0 bis 2)
void sky_folders_set_folder(
    SkyFoldersView* instance,
    uint8_t index,
    const char* name,
    const char* short_name,
    uint16_t count);
// Zahl der Swap-Kachel
void sky_folders_set_swap_count(SkyFoldersView* instance, uint16_t count);

void sky_folders_set_selected(SkyFoldersView* instance, uint8_t index);
uint8_t sky_folders_get_selected(SkyFoldersView* instance);

#ifdef __cplusplus
}
#endif
