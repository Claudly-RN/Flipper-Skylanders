#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKY_FIGURE_SIZE  (1024U)
#define SKY_BLOCK_SIZE   (16U)
#define SKY_BLOCK_COUNT  (64U)
#define SKY_SECTOR_COUNT (16U)

#define SKY_XP_MAX          (33000U)
#define SKY_MONEY_MAX       (65000U)
#define SKY_HERO_POINTS_MAX (100U)

#define SKY_NICKNAME_CHARS (16U)

typedef struct {
    uint8_t data[SKY_FIGURE_SIZE];
} SkyFigure;

typedef struct {
    uint8_t minute;
    uint8_t hour;
    uint8_t day;
    uint8_t month;
    uint16_t year;
} SkyDate;

typedef struct {
    uint32_t xp;
    uint16_t money;
    uint32_t playtime;
    uint16_t hero_points;
    uint16_t hat;
    uint16_t skills;
    uint8_t platform;
    uint32_t heroic_challenges;
    uint8_t sequence;
    uint16_t nickname[SKY_NICKNAME_CHARS];
    SkyDate last_placed;
    SkyDate last_reset;
} SkyStats;

uint16_t sky_figure_get_id(const SkyFigure* fig);
uint16_t sky_figure_get_variant(const SkyFigure* fig);
void sky_figure_get_nuid(const SkyFigure* fig, uint8_t out[4]);

uint64_t sky_figure_get_trading_id(const SkyFigure* fig);

bool sky_figure_check_identity_crc(const SkyFigure* fig);

void sky_figure_create(SkyFigure* fig, uint16_t id, uint16_t variant, const uint8_t nuid[4]);

void sky_figure_rekey(SkyFigure* fig, const uint8_t nuid[4]);

void sky_figure_populate_keys(SkyFigure* fig);

void sky_figure_populate_sector_trailers(SkyFigure* fig);

void sky_figure_decrypt(const SkyFigure* fig, uint8_t out[SKY_FIGURE_SIZE]);
void sky_figure_encrypt(SkyFigure* fig, const uint8_t plain[SKY_FIGURE_SIZE]);

bool sky_figure_get_stats(const SkyFigure* fig, SkyStats* out);

void sky_figure_set_stats(SkyFigure* fig, const SkyStats* stats);

bool sky_figure_has_save_data(const SkyFigure* fig);

void sky_figure_nickname_to_ascii(
    const uint16_t nickname[SKY_NICKNAME_CHARS],
    char* out,
    size_t out_size);

void sky_figure_nickname_from_ascii(uint16_t nickname[SKY_NICKNAME_CHARS], const char* text);

#ifdef __cplusplus
}
#endif
