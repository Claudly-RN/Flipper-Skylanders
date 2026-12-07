#include "sky_crypto.h"

#include <string.h>

static uint32_t sky_md5_ru32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void sky_md5_wu32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)((v >> 24) & 0xFF);
}

static const uint32_t md5_k[64] = {
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613,
    0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193,
    0xa679438e, 0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d,
    0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
    0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a, 0xfffa3942, 0x8771f681, 0x6d9d6122,
    0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70, 0x289b7ec6, 0xeaa127fa,
    0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244,
    0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb,
    0xeb86d391};

static const uint8_t md5_s[64] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                                  5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
                                  4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                                  6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};

static uint32_t sky_rotl32(uint32_t x, uint8_t n) {
    return (x << n) | (x >> (32 - n));
}

static void sky_md5_block(uint32_t state[4], const uint8_t block[64]) {
    uint32_t m[16];
    for(int i = 0; i < 16; i++) {
        m[i] = sky_md5_ru32(block + (i * 4));
    }

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];

    for(int i = 0; i < 64; i++) {
        uint32_t f;
        int g;
        if(i < 16) {
            f = (b & c) | (~b & d);
            g = i;
        } else if(i < 32) {
            f = (d & b) | (~d & c);
            g = (5 * i + 1) & 15;
        } else if(i < 48) {
            f = b ^ c ^ d;
            g = (3 * i + 5) & 15;
        } else {
            f = c ^ (b | ~d);
            g = (7 * i) & 15;
        }

        uint32_t tmp = d;
        d = c;
        c = b;
        b = b + sky_rotl32(a + f + md5_k[i] + m[g], md5_s[i]);
        a = tmp;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

void sky_md5_init(SkyMd5Ctx* ctx) {
    ctx->state[0] = 0x67452301;
    ctx->state[1] = 0xefcdab89;
    ctx->state[2] = 0x98badcfe;
    ctx->state[3] = 0x10325476;
    ctx->count = 0;
    memset(ctx->buffer, 0, sizeof(ctx->buffer));
}

void sky_md5_update(SkyMd5Ctx* ctx, const uint8_t* data, size_t len) {
    size_t have = (size_t)(ctx->count & 63U);
    ctx->count += len;

    if(have) {
        size_t need = 64U - have;
        if(len < need) {
            memcpy(ctx->buffer + have, data, len);
            return;
        }
        memcpy(ctx->buffer + have, data, need);
        sky_md5_block(ctx->state, ctx->buffer);
        data += need;
        len -= need;
    }

    while(len >= 64U) {
        sky_md5_block(ctx->state, data);
        data += 64U;
        len -= 64U;
    }

    if(len) {
        memcpy(ctx->buffer, data, len);
    }
}

void sky_md5_final(SkyMd5Ctx* ctx, uint8_t digest[SKY_MD5_DIGEST_SIZE]) {
    uint64_t bit_len = ctx->count * 8U;
    size_t have = (size_t)(ctx->count & 63U);

    uint8_t pad[72];
    size_t pad_len = (have < 56U) ? (56U - have) : (120U - have);
    memset(pad, 0, pad_len);
    pad[0] = 0x80;

    uint8_t len_le[8];
    for(int i = 0; i < 8; i++) {
        len_le[i] = (uint8_t)((bit_len >> (8 * i)) & 0xFF);
    }

    uint64_t saved = ctx->count;
    sky_md5_update(ctx, pad, pad_len);
    sky_md5_update(ctx, len_le, 8);
    ctx->count = saved;

    for(int i = 0; i < 4; i++) {
        sky_md5_wu32(digest + (i * 4), ctx->state[i]);
    }
}

void sky_md5(const uint8_t* data, size_t len, uint8_t digest[SKY_MD5_DIGEST_SIZE]) {
    SkyMd5Ctx ctx;
    sky_md5_init(&ctx);
    sky_md5_update(&ctx, data, len);
    sky_md5_final(&ctx, digest);
}

static const uint8_t aes_sbox[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab,
    0x76, 0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4,
    0x72, 0xc0, 0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71,
    0xd8, 0x31, 0x15, 0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2,
    0xeb, 0x27, 0xb2, 0x75, 0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6,
    0xb3, 0x29, 0xe3, 0x2f, 0x84, 0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb,
    0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf, 0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45,
    0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8, 0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5,
    0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2, 0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44,
    0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73, 0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a,
    0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb, 0xe0, 0x32, 0x3a, 0x0a, 0x49,
    0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79, 0xe7, 0xc8, 0x37, 0x6d,
    0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08, 0xba, 0x78, 0x25,
    0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a, 0x70, 0x3e,
    0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e, 0xe1,
    0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb,
    0x16};

static const uint8_t aes_rsbox[256] = {
    0x52, 0x09, 0x6a, 0xd5, 0x30, 0x36, 0xa5, 0x38, 0xbf, 0x40, 0xa3, 0x9e, 0x81, 0xf3, 0xd7,
    0xfb, 0x7c, 0xe3, 0x39, 0x82, 0x9b, 0x2f, 0xff, 0x87, 0x34, 0x8e, 0x43, 0x44, 0xc4, 0xde,
    0xe9, 0xcb, 0x54, 0x7b, 0x94, 0x32, 0xa6, 0xc2, 0x23, 0x3d, 0xee, 0x4c, 0x95, 0x0b, 0x42,
    0xfa, 0xc3, 0x4e, 0x08, 0x2e, 0xa1, 0x66, 0x28, 0xd9, 0x24, 0xb2, 0x76, 0x5b, 0xa2, 0x49,
    0x6d, 0x8b, 0xd1, 0x25, 0x72, 0xf8, 0xf6, 0x64, 0x86, 0x68, 0x98, 0x16, 0xd4, 0xa4, 0x5c,
    0xcc, 0x5d, 0x65, 0xb6, 0x92, 0x6c, 0x70, 0x48, 0x50, 0xfd, 0xed, 0xb9, 0xda, 0x5e, 0x15,
    0x46, 0x57, 0xa7, 0x8d, 0x9d, 0x84, 0x90, 0xd8, 0xab, 0x00, 0x8c, 0xbc, 0xd3, 0x0a, 0xf7,
    0xe4, 0x58, 0x05, 0xb8, 0xb3, 0x45, 0x06, 0xd0, 0x2c, 0x1e, 0x8f, 0xca, 0x3f, 0x0f, 0x02,
    0xc1, 0xaf, 0xbd, 0x03, 0x01, 0x13, 0x8a, 0x6b, 0x3a, 0x91, 0x11, 0x41, 0x4f, 0x67, 0xdc,
    0xea, 0x97, 0xf2, 0xcf, 0xce, 0xf0, 0xb4, 0xe6, 0x73, 0x96, 0xac, 0x74, 0x22, 0xe7, 0xad,
    0x35, 0x85, 0xe2, 0xf9, 0x37, 0xe8, 0x1c, 0x75, 0xdf, 0x6e, 0x47, 0xf1, 0x1a, 0x71, 0x1d,
    0x29, 0xc5, 0x89, 0x6f, 0xb7, 0x62, 0x0e, 0xaa, 0x18, 0xbe, 0x1b, 0xfc, 0x56, 0x3e, 0x4b,
    0xc6, 0xd2, 0x79, 0x20, 0x9a, 0xdb, 0xc0, 0xfe, 0x78, 0xcd, 0x5a, 0xf4, 0x1f, 0xdd, 0xa8,
    0x33, 0x88, 0x07, 0xc7, 0x31, 0xb1, 0x12, 0x10, 0x59, 0x27, 0x80, 0xec, 0x5f, 0x60, 0x51,
    0x7f, 0xa9, 0x19, 0xb5, 0x4a, 0x0d, 0x2d, 0xe5, 0x7a, 0x9f, 0x93, 0xc9, 0x9c, 0xef, 0xa0,
    0xe0, 0x3b, 0x4d, 0xae, 0x2a, 0xf5, 0xb0, 0xc8, 0xeb, 0xbb, 0x3c, 0x83, 0x53, 0x99, 0x61,
    0x17, 0x2b, 0x04, 0x7e, 0xba, 0x77, 0xd6, 0x26, 0xe1, 0x69, 0x14, 0x63, 0x55, 0x21, 0x0c,
    0x7d};

static const uint8_t aes_rcon[11] =
    {0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36};

static uint8_t aes_xtime(uint8_t x) {
    return (uint8_t)((x << 1) ^ (((x >> 7) & 1) * 0x1b));
}

static uint8_t aes_mul(uint8_t x, uint8_t y) {
    uint8_t result = 0;
    while(y) {
        if(y & 1) result ^= x;
        x = aes_xtime(x);
        y >>= 1;
    }
    return result;
}

void sky_aes128_init(SkyAes128* ctx, const uint8_t key[SKY_AES_KEY_SIZE]) {
    memcpy(ctx->round_key, key, 16);

    for(int i = 4; i < 44; i++) {
        uint8_t t[4];
        int prev = (i - 1) * 4;
        t[0] = ctx->round_key[prev + 0];
        t[1] = ctx->round_key[prev + 1];
        t[2] = ctx->round_key[prev + 2];
        t[3] = ctx->round_key[prev + 3];

        if((i & 3) == 0) {
            uint8_t tmp = t[0];
            t[0] = aes_sbox[t[1]];
            t[1] = aes_sbox[t[2]];
            t[2] = aes_sbox[t[3]];
            t[3] = aes_sbox[tmp];
            t[0] ^= aes_rcon[i / 4];
        }

        int cur = i * 4;
        int back = (i - 4) * 4;
        ctx->round_key[cur + 0] = ctx->round_key[back + 0] ^ t[0];
        ctx->round_key[cur + 1] = ctx->round_key[back + 1] ^ t[1];
        ctx->round_key[cur + 2] = ctx->round_key[back + 2] ^ t[2];
        ctx->round_key[cur + 3] = ctx->round_key[back + 3] ^ t[3];
    }
}

static void aes_add_round_key(uint8_t state[16], const uint8_t* rk, int round) {
    for(int i = 0; i < 16; i++) {
        state[i] ^= rk[(round * 16) + i];
    }
}

static void aes_sub_bytes(uint8_t state[16]) {
    for(int i = 0; i < 16; i++) {
        state[i] = aes_sbox[state[i]];
    }
}

static void aes_inv_sub_bytes(uint8_t state[16]) {
    for(int i = 0; i < 16; i++) {
        state[i] = aes_rsbox[state[i]];
    }
}

static void aes_shift_rows(uint8_t s[16]) {
    uint8_t t;

    t = s[1];
    s[1] = s[5];
    s[5] = s[9];
    s[9] = s[13];
    s[13] = t;

    t = s[2];
    s[2] = s[10];
    s[10] = t;
    t = s[6];
    s[6] = s[14];
    s[14] = t;

    t = s[15];
    s[15] = s[11];
    s[11] = s[7];
    s[7] = s[3];
    s[3] = t;
}

static void aes_inv_shift_rows(uint8_t s[16]) {
    uint8_t t;

    t = s[13];
    s[13] = s[9];
    s[9] = s[5];
    s[5] = s[1];
    s[1] = t;

    t = s[2];
    s[2] = s[10];
    s[10] = t;
    t = s[6];
    s[6] = s[14];
    s[14] = t;

    t = s[3];
    s[3] = s[7];
    s[7] = s[11];
    s[11] = s[15];
    s[15] = t;
}

static void aes_mix_columns(uint8_t s[16]) {
    for(int c = 0; c < 4; c++) {
        uint8_t* p = s + (c * 4);
        uint8_t a0 = p[0], a1 = p[1], a2 = p[2], a3 = p[3];
        uint8_t all = (uint8_t)(a0 ^ a1 ^ a2 ^ a3);
        p[0] = (uint8_t)(a0 ^ all ^ aes_xtime((uint8_t)(a0 ^ a1)));
        p[1] = (uint8_t)(a1 ^ all ^ aes_xtime((uint8_t)(a1 ^ a2)));
        p[2] = (uint8_t)(a2 ^ all ^ aes_xtime((uint8_t)(a2 ^ a3)));
        p[3] = (uint8_t)(a3 ^ all ^ aes_xtime((uint8_t)(a3 ^ a0)));
    }
}

static void aes_inv_mix_columns(uint8_t s[16]) {
    for(int c = 0; c < 4; c++) {
        uint8_t* p = s + (c * 4);
        uint8_t a0 = p[0], a1 = p[1], a2 = p[2], a3 = p[3];
        p[0] = (uint8_t)(aes_mul(a0, 0x0e) ^ aes_mul(a1, 0x0b) ^ aes_mul(a2, 0x0d) ^
                         aes_mul(a3, 0x09));
        p[1] = (uint8_t)(aes_mul(a0, 0x09) ^ aes_mul(a1, 0x0e) ^ aes_mul(a2, 0x0b) ^
                         aes_mul(a3, 0x0d));
        p[2] = (uint8_t)(aes_mul(a0, 0x0d) ^ aes_mul(a1, 0x09) ^ aes_mul(a2, 0x0e) ^
                         aes_mul(a3, 0x0b));
        p[3] = (uint8_t)(aes_mul(a0, 0x0b) ^ aes_mul(a1, 0x0d) ^ aes_mul(a2, 0x09) ^
                         aes_mul(a3, 0x0e));
    }
}

void sky_aes128_encrypt_block(
    const SkyAes128* ctx,
    const uint8_t in[SKY_AES_BLOCK_SIZE],
    uint8_t out[SKY_AES_BLOCK_SIZE]) {
    uint8_t state[16];
    memcpy(state, in, 16);

    aes_add_round_key(state, ctx->round_key, 0);
    for(int round = 1; round < 10; round++) {
        aes_sub_bytes(state);
        aes_shift_rows(state);
        aes_mix_columns(state);
        aes_add_round_key(state, ctx->round_key, round);
    }
    aes_sub_bytes(state);
    aes_shift_rows(state);
    aes_add_round_key(state, ctx->round_key, 10);

    memcpy(out, state, 16);
}

void sky_aes128_decrypt_block(
    const SkyAes128* ctx,
    const uint8_t in[SKY_AES_BLOCK_SIZE],
    uint8_t out[SKY_AES_BLOCK_SIZE]) {
    uint8_t state[16];
    memcpy(state, in, 16);

    aes_add_round_key(state, ctx->round_key, 10);
    for(int round = 9; round > 0; round--) {
        aes_inv_shift_rows(state);
        aes_inv_sub_bytes(state);
        aes_add_round_key(state, ctx->round_key, round);
        aes_inv_mix_columns(state);
    }
    aes_inv_shift_rows(state);
    aes_inv_sub_bytes(state);
    aes_add_round_key(state, ctx->round_key, 0);

    memcpy(out, state, 16);
}

uint16_t sky_crc16(const uint8_t* data, size_t len) {
    const uint16_t polynomial = 0x1021;
    uint16_t crc = 0xFFFF;

    for(size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for(int j = 0; j < 8; j++) {
            if(crc & 0x8000) {
                crc = (uint16_t)((uint16_t)(crc << 1) ^ polynomial);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }

    return crc;
}

uint64_t sky_crc48(const uint8_t* data, size_t len) {
    const uint64_t polynomial = 0x42f0e1eba9ea3693ULL;
    uint64_t crc = 2ULL * 2ULL * 3ULL * 1103ULL * 12868356821ULL;

    for(size_t i = 0; i < len; i++) {
        crc ^= ((uint64_t)data[i] << 40);
        for(int j = 0; j < 8; j++) {
            if((crc >> 47) & 1ULL) {
                crc = (crc << 1) ^ polynomial;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc & 0x0000FFFFFFFFFFFFULL;
}

static uint64_t sky_swap64(uint64_t v) {
    return ((v & 0x00000000000000FFULL) << 56) | ((v & 0x000000000000FF00ULL) << 40) |
           ((v & 0x0000000000FF0000ULL) << 24) | ((v & 0x00000000FF000000ULL) << 8) |
           ((v & 0x000000FF00000000ULL) >> 8) | ((v & 0x0000FF0000000000ULL) >> 24) |
           ((v & 0x00FF000000000000ULL) >> 40) | ((v & 0xFF00000000000000ULL) >> 56);
}

uint64_t sky_calculate_key_a(uint8_t sector, const uint8_t nuid[4]) {
    if(sector == 0) {
        return 73ULL * 2017ULL * 560381651ULL;
    }

    const uint8_t data[5] = {nuid[0], nuid[1], nuid[2], nuid[3], sector};

    uint64_t big_endian_crc = sky_crc48(data, sizeof(data));
    uint64_t little_endian_crc = sky_swap64(big_endian_crc) >> 16;

    return little_endian_crc;
}

void sky_key_a_bytes(uint8_t sector, const uint8_t nuid[4], uint8_t out[SKY_KEY_SIZE]) {
    uint64_t key = sky_calculate_key_a(sector, nuid);
    for(uint32_t j = 0; j < SKY_KEY_SIZE; j++) {
        out[SKY_KEY_SIZE - 1 - j] = (uint8_t)((key >> (j * 8)) & 0xFF);
    }
}

void sky_compute_toy_code(uint64_t code, char out[12]) {
    static const char lookup_table[] = "23456789BCDFGHJKLMNPQRSTVWXYZ";

    if(code == 0) {
        memcpy(out, "N/A", 4);
        return;
    }

    uint8_t code_bytes[10];
    for(size_t i = 0; i < 10; i++) {
        code_bytes[i] = (uint8_t)(code % 29U);
        code /= 29U;
    }

    char chars[10];
    for(size_t i = 0; i < 10; i++) {
        chars[i] = lookup_table[code_bytes[9 - i]];
    }

    memcpy(&out[0], &chars[0], 5);
    out[5] = '-';
    memcpy(&out[6], &chars[5], 5);
    out[11] = '\0';
}
