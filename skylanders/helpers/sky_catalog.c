#include "sky_catalog.h"

#include <stddef.h>

uint16_t sky_catalog_category_groups(SkyCategory category) {
    if(category >= SkyCategoryCount) return 0;
    return sky_category_group_count[category];
}

uint16_t sky_catalog_category_entries(SkyCategory category) {
    if(category >= SkyCategoryCount) return 0;
    return sky_category_entry_count[category];
}

const SkyCatalogGroup* sky_catalog_group(SkyCategory category, uint16_t index) {
    if(category >= SkyCategoryCount) return NULL;
    if(index >= sky_category_group_count[category]) return NULL;
    return &sky_catalog_groups[sky_category_group_start[category] + index];
}

const SkyCatalogEntry* sky_catalog_entry_of(const SkyCatalogGroup* group, uint16_t variant_index) {
    if(!group || variant_index >= group->entry_count) return NULL;
    return &sky_catalog_entries[group->first_entry + variant_index];
}

const SkyCatalogEntry* sky_catalog_entry(uint16_t index) {
    if(index >= sky_catalog_entry_total) return NULL;
    return &sky_catalog_entries[index];
}

const char* sky_catalog_group_name(const SkyCatalogGroup* group) {
    if(!group) return "";
    return &sky_name_pool[group->name_offset];
}

const char* sky_catalog_entry_label(const SkyCatalogEntry* entry) {
    if(!entry) return "";
    return &sky_name_pool[entry->label_offset];
}

const SkyCatalogEntry* sky_catalog_find(uint16_t id, uint16_t variant) {
    for(uint16_t i = 0; i < sky_catalog_entry_total; i++) {
        if(sky_catalog_entries[i].id == id && sky_catalog_entries[i].variant == variant) {
            return &sky_catalog_entries[i];
        }
    }
    return NULL;
}

const SkyCatalogGroup* sky_catalog_group_of_entry(uint16_t entry_index) {
    for(uint16_t g = 0; g < sky_catalog_group_total; g++) {
        const SkyCatalogGroup* group = &sky_catalog_groups[g];
        if(entry_index >= group->first_entry &&
           entry_index < (uint16_t)(group->first_entry + group->entry_count)) {
            return group;
        }
    }
    return NULL;
}

bool sky_catalog_is_swap_top(const SkyCatalogEntry* entry) {
    return entry && entry->type == SkyTypeSwapper && entry->id >= SKY_SWAP_TOP_ID_MIN &&
           entry->id <= SKY_SWAP_TOP_ID_MAX;
}

bool sky_catalog_is_swap_bottom(const SkyCatalogEntry* entry) {
    return entry && entry->type == SkyTypeSwapper && entry->id >= SKY_SWAP_BOTTOM_ID_MIN &&
           entry->id <= SKY_SWAP_BOTTOM_ID_MAX;
}

uint16_t sky_catalog_collect_swap_halves(bool top, uint16_t* out, uint16_t max) {
    uint16_t count = 0;

    for(uint16_t i = 0; i < sky_catalog_entry_total && count < max; i++) {
        const SkyCatalogEntry* entry = &sky_catalog_entries[i];
        bool match = top ? sky_catalog_is_swap_top(entry) : sky_catalog_is_swap_bottom(entry);
        if(match) out[count++] = i;
    }

    return count;
}

bool sky_catalog_locate(
    uint16_t id,
    uint16_t variant,
    SkyCategory* out_category,
    uint16_t* out_group_index,
    uint16_t* out_variant_index) {
    for(uint16_t g = 0; g < sky_catalog_group_total; g++) {
        const SkyCatalogGroup* group = &sky_catalog_groups[g];
        for(uint8_t v = 0; v < group->entry_count; v++) {
            const SkyCatalogEntry* entry = &sky_catalog_entries[group->first_entry + v];
            if(entry->id != id || entry->variant != variant) continue;

            SkyCategory category = (SkyCategory)group->category;
            if(out_category) *out_category = category;
            if(out_group_index) {
                *out_group_index = (uint16_t)(g - sky_category_group_start[category]);
            }
            if(out_variant_index) *out_variant_index = v;
            return true;
        }
    }
    return false;
}

const char* sky_category_name(SkyCategory category) {
    switch(category) {
    case SkyCategorySkylanders:
        return "Skylanders";
    case SkyCategoryItems:
        return "Items";
    case SkyCategoryExpansions:
        return "Packs"; // CHANGED: war "Expansions"
    default:
        return "?";
    }
}

const char* sky_category_short_name(SkyCategory category) {
    switch(category) {
    case SkyCategorySkylanders:
        return "Figures";
    case SkyCategoryItems:
        return "Items";
    case SkyCategoryExpansions:
        return "Packs";
    default:
        return "?";
    }
}

const char* sky_game_name(SkyGame game) {
    switch(game) {
    case SkyGameSpyrosAdv:
        return "Spyro's Adventure";
    case SkyGameGiants:
        return "Giants";
    case SkyGameSwapForce:
        return "Swap Force";
    case SkyGameTrapTeam:
        return "Trap Team";
    case SkyGameSuperchargers:
        return "Superchargers";
    case SkyGameImaginators:
        return "Imaginators";
    default:
        return "Unknown";
    }
}

const char* sky_game_short_name(SkyGame game) {
    switch(game) {
    case SkyGameSpyrosAdv:
        return "SSA";
    case SkyGameGiants:
        return "Giants";
    case SkyGameSwapForce:
        return "Swap";
    case SkyGameTrapTeam:
        return "Trap";
    case SkyGameSuperchargers:
        return "SC";
    case SkyGameImaginators:
        return "Imag";
    default:
        return "?";
    }
}

const char* sky_element_name(SkyElement element) {
    switch(element) {
    case SkyElementMagic:
        return "Magic";
    case SkyElementFire:
        return "Fire";
    case SkyElementAir:
        return "Air";
    case SkyElementLife:
        return "Life";
    case SkyElementUndead:
        return "Undead";
    case SkyElementEarth:
        return "Earth";
    case SkyElementWater:
        return "Water";
    case SkyElementTech:
        return "Tech";
    case SkyElementDark:
        return "Dark";
    case SkyElementLight:
        return "Light";
    case SkyElementKaos:
        return "Kaos";
    default:
        return "Other";
    }
}

const char* sky_type_name(SkyType type) {
    switch(type) {
    case SkyTypeSkylander:
        return "Skylander";
    case SkyTypeGiant:
        return "Giant";
    case SkyTypeSwapper:
        return "Swapper";
    case SkyTypeTrapMaster:
        return "Trap Master";
    case SkyTypeMini:
        return "Mini";
    case SkyTypeItem:
        return "Magic Item";
    case SkyTypeTrophy:
        return "Trophy";
    case SkyTypeVehicle:
        return "Vehicle";
    case SkyTypeTrap:
        return "Trap";
    case SkyTypeSensei:
        return "Sensei";
    case SkyTypeCreationCrystal:
        return "Crystal";
    default:
        return "Unknown";
    }
}
