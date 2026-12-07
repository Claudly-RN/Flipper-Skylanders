#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SkyGameSpyrosAdv,
    SkyGameGiants,
    SkyGameSwapForce,
    SkyGameTrapTeam,
    SkyGameSuperchargers,
    SkyGameImaginators,
    SkyGameCount,
} SkyGame;

typedef enum {
    SkyElementMagic,
    SkyElementFire,
    SkyElementAir,
    SkyElementLife,
    SkyElementUndead,
    SkyElementEarth,
    SkyElementWater,
    SkyElementTech,
    SkyElementDark,
    SkyElementLight,
    SkyElementOther,
    SkyElementKaos,
    SkyElementCount,
} SkyElement;

typedef enum {
    SkyTypeSkylander,
    SkyTypeGiant,
    SkyTypeSwapper,
    SkyTypeTrapMaster,
    SkyTypeMini,
    SkyTypeItem,
    SkyTypeTrophy,
    SkyTypeVehicle,
    SkyTypeTrap,
    SkyTypeSensei,
    SkyTypeCreationCrystal,
    SkyTypeUnknown,
    SkyTypeCount,
} SkyType;

typedef enum {
    SkyCategorySkylanders,
    SkyCategoryItems,
    SkyCategoryExpansions,
    SkyCategoryCount,
} SkyCategory;

typedef struct {
    uint16_t id;
    uint16_t variant;
    uint16_t label_offset;
    uint8_t game;
    uint8_t element;
    uint8_t type;
    uint8_t category;
} SkyCatalogEntry;

typedef struct {
    uint16_t name_offset;
    uint16_t first_entry;
    uint8_t entry_count;
    uint8_t category;
    uint8_t element;
    uint8_t type;
} SkyCatalogGroup;

extern const char sky_name_pool[];
extern const SkyCatalogEntry sky_catalog_entries[];
extern const SkyCatalogGroup sky_catalog_groups[];
extern const uint16_t sky_catalog_entry_total;
extern const uint16_t sky_catalog_group_total;
extern const uint16_t sky_category_group_start[SkyCategoryCount];
extern const uint16_t sky_category_group_count[SkyCategoryCount];
extern const uint16_t sky_category_entry_count[SkyCategoryCount];

const SkyCatalogGroup* sky_catalog_group(SkyCategory category, uint16_t index);

uint16_t sky_catalog_category_groups(SkyCategory category);

uint16_t sky_catalog_category_entries(SkyCategory category);

const SkyCatalogEntry* sky_catalog_entry_of(const SkyCatalogGroup* group, uint16_t variant_index);

const SkyCatalogEntry* sky_catalog_entry(uint16_t index);

const char* sky_catalog_group_name(const SkyCatalogGroup* group);

const char* sky_catalog_entry_label(const SkyCatalogEntry* entry);

const SkyCatalogEntry* sky_catalog_find(uint16_t id, uint16_t variant);

const SkyCatalogGroup* sky_catalog_group_of_entry(uint16_t entry_index);

#define SKY_SWAP_BOTTOM_ID_MIN (1000U)
#define SKY_SWAP_BOTTOM_ID_MAX (1015U)
#define SKY_SWAP_TOP_ID_MIN    (2000U)
#define SKY_SWAP_TOP_ID_MAX    (2015U)

#define SKY_SWAP_MAX_HALVES (40U)

bool sky_catalog_is_swap_top(const SkyCatalogEntry* entry);
bool sky_catalog_is_swap_bottom(const SkyCatalogEntry* entry);

uint16_t sky_catalog_collect_swap_halves(bool top, uint16_t* out, uint16_t max);

bool sky_catalog_locate(
    uint16_t id,
    uint16_t variant,
    SkyCategory* out_category,
    uint16_t* out_group_index,
    uint16_t* out_variant_index);

const char* sky_category_name(SkyCategory category);

const char* sky_category_short_name(SkyCategory category);
const char* sky_game_name(SkyGame game);
const char* sky_game_short_name(SkyGame game);
const char* sky_element_name(SkyElement element);
const char* sky_type_name(SkyType type);

#ifdef __cplusplus
}
#endif
