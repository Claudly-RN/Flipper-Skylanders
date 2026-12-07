#include "sky_figure.h"
#include "sky_crypto.h"

#include <string.h>

#define SKY_AREA_0  (0x080U)
#define SKY_AREA_1  (0x240U)
#define SKY_AREA2_0 (0x110U)
#define SKY_AREA2_1 (0x2D0U)

#define SKY_OFF_XP          0x00U
#define SKY_OFF_MONEY       0x03U
#define SKY_OFF_PLAYTIME    0x05U
#define SKY_OFF_SEQUENCE    0x09U
#define SKY_OFF_CRC3        0x0AU
#define SKY_OFF_CRC2        0x0CU
#define SKY_OFF_CRC1        0x0EU
#define SKY_OFF_SKILLS      0x10U
#define SKY_OFF_PLATFORM    0x13U
#define SKY_OFF_HAT         0x14U
#define SKY_OFF_NICK_LO     0x20U
#define SKY_OFF_NICK_HI     0x40U
#define SKY_OFF_LAST_PLACED 0x50U
#define SKY_OFF_HERO_POINTS 0x5AU
#define SKY_OFF_LAST_RESET  0x60U
#define SKY_OFF_HEROIC      0x8CU

static const uint8_t sky_hash_const[0x35] = {0x20, 0x43, 0x6F, 0x70, 0x79, 0x72, 0x69, 0x67, 0x68,
                                             0x74, 0x20, 0x28, 0x43, 0x29, 0x20, 0x32, 0x30, 0x31,
                                             0x30, 0x20, 0x41, 0x63, 0x74, 0x69, 0x76, 0x69, 0x73,
                                             0x69, 0x6F, 0x6E, 0x2E, 0x20, 0x41, 0x6C, 0x6C, 0x20,
                                             0x52, 0x69, 0x67, 0x68, 0x74, 0x73, 0x20, 0x52, 0x65,
                                             0x73, 0x65, 0x72, 0x76, 0x65, 0x64, 0x2E, 0x20};

static uint16_t sky_rd16(const uint8_t* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void sky_wr16(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
}

static uint32_t sky_rd24(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}

static void sky_wr24(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
}

static uint32_t sky_rd32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void sky_wr32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)((v >> 24) & 0xFF);
}

static void sky_checksum_type0(const uint8_t* data_start, uint8_t* out);

uint16_t sky_figure_get_id(const SkyFigure* fig) {
    return sky_rd16(&fig->data[0x10]);
}

uint16_t sky_figure_get_variant(const SkyFigure* fig) {
    return sky_rd16(&fig->data[0x1C]);
}

void sky_figure_get_nuid(const SkyFigure* fig, uint8_t out[4]) {
    memcpy(out, &fig->data[0], 4);
}

uint64_t sky_figure_get_trading_id(const SkyFigure* fig) {
    uint64_t v = 0;
    for(int i = 7; i >= 0; i--) {
        v = (v << 8) | fig->data[0x14 + i];
    }
    return v;
}

bool sky_figure_check_identity_crc(const SkyFigure* fig) {
    uint16_t expected = sky_crc16(fig->data, 0x1E);
    return sky_rd16(&fig->data[0x1E]) == expected;
}

void sky_figure_populate_sector_trailers(SkyFigure* fig) {
    static const uint8_t first_sector[4] = {0x0F, 0x0F, 0x0F, 0x69};
    static const uint8_t other_sector[4] = {0x7F, 0x0F, 0x08, 0x69};

    memcpy(&fig->data[0x36], first_sector, sizeof(first_sector));
    for(size_t sector = 1; sector < SKY_SECTOR_COUNT; sector++) {
        memcpy(&fig->data[(sector * 0x40U) + 0x36U], other_sector, sizeof(other_sector));
    }
}

void sky_figure_populate_keys(SkyFigure* fig) {
    uint8_t nuid[4];
    memcpy(nuid, &fig->data[0], 4);

    for(uint8_t sector = 0; sector < SKY_SECTOR_COUNT; sector++) {
        uint16_t key_offset = (uint16_t)((sector * 64U) + (3U * 16U));
        sky_key_a_bytes(sector, nuid, &fig->data[key_offset]);
    }
}

void sky_figure_create(SkyFigure* fig, uint16_t id, uint16_t variant, const uint8_t nuid[4]) {
    memset(fig->data, 0, SKY_FIGURE_SIZE);

    sky_figure_populate_sector_trailers(fig);

    memcpy(&fig->data[0], nuid, 4);
    fig->data[4] = (uint8_t)(fig->data[0] ^ fig->data[1] ^ fig->data[2] ^ fig->data[3]);

    fig->data[5] = 0x81;
    fig->data[6] = 0x01;
    fig->data[7] = 0x0F;

    sky_wr16(&fig->data[0x10], id);
    sky_wr16(&fig->data[0x1C], variant);

    sky_checksum_type0(fig->data, &fig->data[0x1E]);

    sky_figure_populate_keys(fig);
}

void sky_figure_rekey(SkyFigure* fig, const uint8_t nuid[4]) {
    uint8_t plain[SKY_FIGURE_SIZE];
    sky_figure_decrypt(fig, plain);

    memcpy(&plain[0], nuid, 4);
    plain[4] = (uint8_t)(nuid[0] ^ nuid[1] ^ nuid[2] ^ nuid[3]);
    sky_checksum_type0(plain, &plain[0x1E]);

    sky_figure_encrypt(fig, plain);

    sky_figure_populate_sector_trailers(fig);
    sky_figure_populate_keys(fig);
}

static void sky_figure_hash_in(const uint8_t* image, uint8_t hash_in[0x56]) {
    memset(hash_in, 0, 0x56);
    memcpy(hash_in, &image[0], SKY_BLOCK_SIZE);
    memcpy(hash_in + 0x10, &image[0x10], SKY_BLOCK_SIZE);
    memcpy(hash_in + 0x21, sky_hash_const, sizeof(sky_hash_const));
}

static bool sky_block_is_plain(uint8_t index) {
    return (((index + 1U) % 4U) == 0U) || (index < 8U);
}

void sky_figure_decrypt(const SkyFigure* fig, uint8_t out[SKY_FIGURE_SIZE]) {
    uint8_t hash_in[0x56];
    sky_figure_hash_in(fig->data, hash_in);

    memset(out, 0, SKY_FIGURE_SIZE);

    for(uint8_t i = 0; i < SKY_BLOCK_COUNT; i++) {
        const uint8_t* src = &fig->data[i * SKY_BLOCK_SIZE];
        uint8_t* dst = &out[i * SKY_BLOCK_SIZE];

        if(sky_block_is_plain(i)) {
            memcpy(dst, src, SKY_BLOCK_SIZE);
            continue;
        }

        uint16_t total = 0;
        for(size_t j = 0; j < SKY_BLOCK_SIZE; j++) {
            total = (uint16_t)(total + src[j]);
        }
        if(total == 0) continue;

        hash_in[0x20] = i;

        uint8_t key[SKY_MD5_DIGEST_SIZE];
        sky_md5(hash_in, sizeof(hash_in), key);

        SkyAes128 aes;
        sky_aes128_init(&aes, key);
        sky_aes128_decrypt_block(&aes, src, dst);
    }
}

void sky_figure_encrypt(SkyFigure* fig, const uint8_t plain[SKY_FIGURE_SIZE]) {
    uint8_t hash_in[0x56];
    sky_figure_hash_in(plain, hash_in);

    for(uint8_t i = 0; i < SKY_BLOCK_COUNT; i++) {
        const uint8_t* src = &plain[i * SKY_BLOCK_SIZE];
        uint8_t* dst = &fig->data[i * SKY_BLOCK_SIZE];

        if(sky_block_is_plain(i)) {
            memmove(dst, src, SKY_BLOCK_SIZE);
            continue;
        }

        hash_in[0x20] = i;

        uint8_t key[SKY_MD5_DIGEST_SIZE];
        sky_md5(hash_in, sizeof(hash_in), key);

        uint8_t cipher[SKY_BLOCK_SIZE];
        SkyAes128 aes;
        sky_aes128_init(&aes, key);
        sky_aes128_encrypt_block(&aes, src, cipher);
        memcpy(dst, cipher, SKY_BLOCK_SIZE);
    }
}

static void sky_checksum_type0(const uint8_t* data_start, uint8_t* out) {
    uint8_t input[0x1E];
    memcpy(input, data_start, sizeof(input));
    sky_wr16(out, sky_crc16(input, sizeof(input)));
}

static void sky_checksum_type1(const uint8_t* data_start, uint8_t* out) {
    uint8_t input[0x10];
    memcpy(input, data_start, sizeof(input));
    input[0x0E] = 0x05;
    input[0x0F] = 0x00;
    sky_wr16(out, sky_crc16(input, sizeof(input)));
}

static void sky_checksum_type2(const uint8_t* data_start, uint8_t* out) {
    uint8_t input[0x30];
    memset(input, 0, sizeof(input));
    memcpy(input, data_start, 0x20);
    memcpy(input + 0x20, data_start + 0x30, 0x10);
    sky_wr16(out, sky_crc16(input, sizeof(input)));
}

static void sky_checksum_type3(const uint8_t* data_start, uint8_t* out) {
    uint8_t input[0x110];
    memset(input, 0, sizeof(input));
    memcpy(input, data_start, 0x20);
    memcpy(input + 0x20, data_start + 0x30, 0x10);
    sky_wr16(out, sky_crc16(input, sizeof(input)));
}

static void sky_checksum_type6(const uint8_t* data_start, uint8_t* out) {
    uint8_t input[0x40];
    memset(input, 0, sizeof(input));
    memcpy(input, data_start, 0x20);
    memcpy(input + 0x20, data_start + 0x30, 0x20);
    input[0x00] = 0x06;
    input[0x01] = 0x01;
    sky_wr16(out, sky_crc16(input, sizeof(input)));
}

static uint16_t sky_live_area(const uint8_t* plain) {
    return (((uint32_t)plain[SKY_AREA_0 + SKY_OFF_SEQUENCE] + 1U) !=
            (uint32_t)plain[SKY_AREA_1 + SKY_OFF_SEQUENCE]) ?
               SKY_AREA_0 :
               SKY_AREA_1;
}

static uint16_t sky_stale_area(const uint8_t* plain) {
    return ((uint32_t)plain[SKY_AREA_0 + SKY_OFF_SEQUENCE] !=
            ((uint32_t)plain[SKY_AREA_1 + SKY_OFF_SEQUENCE] + 1U)) ?
               SKY_AREA_0 :
               SKY_AREA_1;
}

static void sky_read_date(const uint8_t* p, SkyDate* out) {
    out->minute = p[0];
    out->hour = p[1];
    out->day = p[2];
    out->month = p[3];
    out->year = sky_rd16(p + 4);
}

static void sky_write_date(uint8_t* p, const SkyDate* in) {
    p[0] = in->minute;
    p[1] = in->hour;
    p[2] = in->day;
    p[3] = in->month;
    sky_wr16(p + 4, in->year);
}

bool sky_figure_has_save_data(const SkyFigure* fig) {
    uint8_t plain[SKY_FIGURE_SIZE];
    sky_figure_decrypt(fig, plain);
    return (plain[SKY_AREA_0 + SKY_OFF_SEQUENCE] != 0) ||
           (plain[SKY_AREA_1 + SKY_OFF_SEQUENCE] != 0);
}

bool sky_figure_get_stats(const SkyFigure* fig, SkyStats* out) {
    uint8_t plain[SKY_FIGURE_SIZE];
    sky_figure_decrypt(fig, plain);

    uint16_t area = sky_live_area(plain);
    const uint8_t* a = &plain[area];

    memset(out, 0, sizeof(*out));
    out->xp = sky_rd24(a + SKY_OFF_XP);
    out->money = sky_rd16(a + SKY_OFF_MONEY);
    out->playtime = sky_rd32(a + SKY_OFF_PLAYTIME);
    out->sequence = a[SKY_OFF_SEQUENCE];
    out->skills = sky_rd16(a + SKY_OFF_SKILLS);
    out->platform = a[SKY_OFF_PLATFORM];
    out->hat = sky_rd16(a + SKY_OFF_HAT);
    out->hero_points = sky_rd16(a + SKY_OFF_HERO_POINTS);
    out->heroic_challenges = sky_rd32(a + SKY_OFF_HEROIC);

    for(size_t i = 0; i < 8; i++) {
        out->nickname[i] = sky_rd16(a + SKY_OFF_NICK_LO + (i * 2));
        out->nickname[i + 8] = sky_rd16(a + SKY_OFF_NICK_HI + (i * 2));
    }

    sky_read_date(a + SKY_OFF_LAST_PLACED, &out->last_placed);
    sky_read_date(a + SKY_OFF_LAST_RESET, &out->last_reset);

    return (plain[SKY_AREA_0 + SKY_OFF_SEQUENCE] != 0) ||
           (plain[SKY_AREA_1 + SKY_OFF_SEQUENCE] != 0);
}

void sky_figure_set_stats(SkyFigure* fig, const SkyStats* stats) {
    uint8_t plain[SKY_FIGURE_SIZE];
    sky_figure_decrypt(fig, plain);

    uint16_t area = sky_stale_area(plain);
    uint16_t other = (area == SKY_AREA_0) ? SKY_AREA_1 : SKY_AREA_0;
    uint8_t* a = &plain[area];

    uint32_t xp = (stats->xp > SKY_XP_MAX) ? SKY_XP_MAX : stats->xp;
    uint16_t money = (stats->money > SKY_MONEY_MAX) ? SKY_MONEY_MAX : stats->money;
    uint16_t hero = (stats->hero_points > SKY_HERO_POINTS_MAX) ? SKY_HERO_POINTS_MAX :
                                                                 stats->hero_points;

    sky_wr24(a + SKY_OFF_XP, xp);
    sky_wr16(a + SKY_OFF_MONEY, money);
    sky_wr32(a + SKY_OFF_PLAYTIME, stats->playtime);
    sky_wr16(a + SKY_OFF_SKILLS, stats->skills);
    a[SKY_OFF_PLATFORM] = stats->platform;
    sky_wr16(a + SKY_OFF_HAT, stats->hat);
    sky_wr16(a + SKY_OFF_HERO_POINTS, hero);
    sky_wr32(a + SKY_OFF_HEROIC, stats->heroic_challenges);

    for(size_t i = 0; i < 8; i++) {
        sky_wr16(a + SKY_OFF_NICK_LO + (i * 2), stats->nickname[i]);
        sky_wr16(a + SKY_OFF_NICK_HI + (i * 2), stats->nickname[i + 8]);
    }

    sky_write_date(a + SKY_OFF_LAST_PLACED, &stats->last_placed);
    sky_write_date(a + SKY_OFF_LAST_RESET, &stats->last_reset);

    sky_checksum_type3(a + SKY_OFF_LAST_PLACED, a + SKY_OFF_CRC3);
    sky_checksum_type2(a + SKY_OFF_SKILLS, a + SKY_OFF_CRC2);
    a[SKY_OFF_SEQUENCE] = (uint8_t)(plain[other + SKY_OFF_SEQUENCE] + 1U);
    sky_checksum_type1(a, a + SKY_OFF_CRC1);

    uint16_t area2 =
        (((uint32_t)plain[SKY_AREA2_0 + 2U] != ((uint32_t)plain[SKY_AREA2_1 + 2U] + 1U)) ?
             SKY_AREA2_0 :
             SKY_AREA2_1);
    uint16_t other2 = (area2 == SKY_AREA2_0) ? SKY_AREA2_1 : SKY_AREA2_0;

    plain[area2 + 2U] = (uint8_t)(plain[other2 + 2U] + 1U);
    sky_checksum_type6(&plain[area2], &plain[area2]);

    sky_figure_encrypt(fig, plain);
}

void sky_figure_nickname_to_ascii(
    const uint16_t nickname[SKY_NICKNAME_CHARS],
    char* out,
    size_t out_size) {
    if(out_size == 0) return;

    size_t w = 0;
    for(size_t i = 0; i < SKY_NICKNAME_CHARS && w + 1 < out_size; i++) {
        uint16_t c = nickname[i];
        if(c == 0) break;
        out[w++] = (c >= 0x20 && c < 0x7F) ? (char)c : '?';
    }
    out[w] = '\0';
}

void sky_figure_nickname_from_ascii(uint16_t nickname[SKY_NICKNAME_CHARS], const char* text) {
    memset(nickname, 0, sizeof(uint16_t) * SKY_NICKNAME_CHARS);
    if(!text) return;

    for(size_t i = 0; i < SKY_NICKNAME_CHARS - 1 && text[i]; i++) {
        nickname[i] = (uint16_t)(uint8_t)text[i];
    }
}
