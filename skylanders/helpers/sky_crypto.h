#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKY_MD5_DIGEST_SIZE (16U)
#define SKY_AES_BLOCK_SIZE  (16U)
#define SKY_AES_KEY_SIZE    (16U)
#define SKY_KEY_SIZE        (6U)

typedef struct {
    uint32_t state[4];
    uint64_t count;
    uint8_t buffer[64];
} SkyMd5Ctx;

void sky_md5_init(SkyMd5Ctx* ctx);
void sky_md5_update(SkyMd5Ctx* ctx, const uint8_t* data, size_t len);
void sky_md5_final(SkyMd5Ctx* ctx, uint8_t digest[SKY_MD5_DIGEST_SIZE]);

void sky_md5(const uint8_t* data, size_t len, uint8_t digest[SKY_MD5_DIGEST_SIZE]);

typedef struct {
    uint8_t round_key[176];
} SkyAes128;

void sky_aes128_init(SkyAes128* ctx, const uint8_t key[SKY_AES_KEY_SIZE]);
void sky_aes128_encrypt_block(
    const SkyAes128* ctx,
    const uint8_t in[SKY_AES_BLOCK_SIZE],
    uint8_t out[SKY_AES_BLOCK_SIZE]);
void sky_aes128_decrypt_block(
    const SkyAes128* ctx,
    const uint8_t in[SKY_AES_BLOCK_SIZE],
    uint8_t out[SKY_AES_BLOCK_SIZE]);

uint16_t sky_crc16(const uint8_t* data, size_t len);

uint64_t sky_crc48(const uint8_t* data, size_t len);

uint64_t sky_calculate_key_a(uint8_t sector, const uint8_t nuid[4]);

void sky_key_a_bytes(uint8_t sector, const uint8_t nuid[4], uint8_t out[SKY_KEY_SIZE]);

void sky_compute_toy_code(uint64_t code, char out[12]);

#ifdef __cplusplus
}
#endif
