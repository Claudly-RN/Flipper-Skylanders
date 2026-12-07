#include "sky_listener.h"

#include <furi_hal_random.h>
#include <furi_hal_nfc.h>
#include <nfc/helpers/iso14443_crc.h>
#include <nfc/helpers/crypto1.h>
#include <nfc/protocols/iso14443_3a/iso14443_3a.h>
#include <bit_lib/bit_lib.h>

#define TAG "SkyListener"

#define SKY_LISTENER_BUFFER_SIZE   (64)
#define SKY_LISTENER_FDT_LISTEN_FC (1172) // wie ISO14443_3A_FDT_LISTEN_FC in allen Firmwares

#define SKY_CMD_HALT_MSB (0x50)
#define SKY_CMD_HALT_LSB (0x00)
#define SKY_CMD_AUTH_A   (0x60)
#define SKY_CMD_AUTH_B   (0x61)
#define SKY_CMD_READ     (0x30)
#define SKY_CMD_WRITE    (0xA0)
#define SKY_ACK          (0x0A)
#define SKY_NACK         (0x00)
#define SKY_NACK_TRANSFER_INVALID \
    (0x04) // die Firmware sendet ohne gueltigen Transfer-Puffer immer 0x04

typedef enum {
    SkyResultProcessed, // Antwort ist schon gesendet
    SkyResultAck,
    SkyResultNack,
    SkyResultSleep, // Chip schlafen legen (HALT)
} SkyResult;

typedef enum {
    SkyStepIdle,
    SkyStepAuthSecond, // wartet auf {nr, ar}
    SkyStepWriteSecond, // wartet auf die 16 Bytes
} SkyStep;

struct SkyListener {
    Nfc* nfc;
    MfClassicData* data;
    SkyListenerCallback callback;
    void* context;

    Crypto1* crypto;
    BitBuffer* tx_plain;
    BitBuffer* tx_encrypted;
    BitBuffer* rx_plain;

    bool encrypted; // Verbindung ist verschluesselt
    bool auth_complete;
    SkyStep step;
    MfClassicKeyType key_type;
    uint8_t auth_block;
    uint8_t write_block;
    uint8_t nt[4];
    uint32_t cuid;
    uint8_t total_blocks;
    uint32_t halts;
    bool running;
};

static void sky_listener_reset_state(SkyListener* l) {
    crypto1_reset(l->crypto);
    l->encrypted = false;
    l->auth_complete = false;
    l->step = SkyStepIdle;
    l->write_block = 0;
}

// Der Chip geht in den echten HALT-Zustand: er antwortet nur noch auf WUPA, nicht mehr auf REQA. Das ist der Kern
// des Fixes. Aufruf aus dem Rueckruf (Worker-Thread der NFC-Bibliothek), der danach NfcCommandContinue liefert,
// damit die Bibliothek den Chip nicht wieder in den Ruhezustand schaltet.
static void sky_listener_halt_chip(SkyListener* l) {
    furi_hal_nfc_listener_sleep();
    l->halts++;
}

static void sky_listener_send_short(SkyListener* l, uint8_t value) {
    BitBuffer* tx = l->tx_plain;
    bit_buffer_set_size(l->tx_plain, 4); // kurzer Rahmen mit 4 Bit
    bit_buffer_set_byte(l->tx_plain, 0, value);
    if(l->encrypted) {
        crypto1_encrypt(l->crypto, NULL, l->tx_plain, l->tx_encrypted);
        tx = l->tx_encrypted;
    }
    nfc_iso14443a_listener_tx_custom_parity(l->nfc, tx);
}

static bool sky_listener_halt_received(BitBuffer* buf) {
    if(bit_buffer_get_size_bytes(buf) != 4) return false;
    if(!iso14443_crc_check(Iso14443CrcTypeA, buf)) return false;
    return bit_buffer_get_byte(buf, 0) == SKY_CMD_HALT_MSB &&
           bit_buffer_get_byte(buf, 1) == SKY_CMD_HALT_LSB;
}

static SkyResult
    sky_listener_auth_first(SkyListener* l, MfClassicKeyType key_type, uint8_t block) {
    if(block >= l->total_blocks) return SkyResultNack;

    const uint8_t sector = mf_classic_get_sector_by_block(block);
    MfClassicSectorTrailer* trailer = mf_classic_get_sector_trailer_by_sector(l->data, sector);
    MfClassicKey* key = (key_type == MfClassicKeyTypeA) ? &trailer->key_a : &trailer->key_b;
    const uint64_t key_num = bit_lib_bytes_to_num_be(key->data, sizeof(MfClassicKey));

    l->key_type = key_type;
    l->auth_block = block;

    furi_hal_random_fill_buf(l->nt, sizeof(l->nt));
    const uint32_t nt_num = bit_lib_bytes_to_num_be(l->nt, sizeof(l->nt));

    crypto1_init(l->crypto, key_num);
    if(!l->encrypted) {
        crypto1_word(l->crypto, nt_num ^ l->cuid, 0);
        bit_buffer_copy_bytes(l->tx_encrypted, l->nt, sizeof(l->nt));
        nfc_listener_tx(l->nfc, l->tx_encrypted);
    } else {
        uint8_t key_stream[4] = {};
        bit_lib_num_to_bytes_be(nt_num ^ l->cuid, sizeof(uint32_t), key_stream);
        bit_buffer_copy_bytes(l->tx_plain, l->nt, sizeof(l->nt));
        crypto1_encrypt(l->crypto, key_stream, l->tx_plain, l->tx_encrypted);
        nfc_iso14443a_listener_tx_custom_parity(l->nfc, l->tx_encrypted);
    }
    l->step = SkyStepAuthSecond;
    return SkyResultProcessed;
}

static SkyResult sky_listener_auth_second(SkyListener* l, BitBuffer* buff) {
    l->step = SkyStepIdle;

    if(bit_buffer_get_size_bytes(buff) != 8) return SkyResultSleep;

    uint8_t nr[4];
    uint8_t ar[4];
    bit_buffer_write_bytes_mid(buff, nr, 0, sizeof(nr));
    bit_buffer_write_bytes_mid(buff, ar, sizeof(nr), sizeof(ar));

    const uint32_t nr_num = bit_lib_bytes_to_num_be(nr, sizeof(nr));
    const uint32_t ar_num = bit_lib_bytes_to_num_be(ar, sizeof(ar));
    const uint32_t nt_num = bit_lib_bytes_to_num_be(l->nt, sizeof(l->nt));

    crypto1_word(l->crypto, nr_num, 1);
    const uint32_t secret_poller = ar_num ^ crypto1_word(l->crypto, 0, 0);
    if(secret_poller != crypto1_prng_successor(nt_num, 64)) {
        return SkyResultSleep; // falscher Schluessel des Lesers
    }

    const uint32_t at_num = crypto1_prng_successor(nt_num, 96);
    uint8_t at[4];
    bit_lib_num_to_bytes_be(at_num, sizeof(at), at);
    bit_buffer_copy_bytes(l->tx_plain, at, sizeof(at));
    crypto1_encrypt(l->crypto, NULL, l->tx_plain, l->tx_encrypted);
    nfc_iso14443a_listener_tx_custom_parity(l->nfc, l->tx_encrypted);

    l->auth_complete = true;
    l->encrypted = true;
    if(l->callback) l->callback(SkyListenerEventAuth, l->context);
    return SkyResultProcessed;
}

static SkyResult sky_listener_read(SkyListener* l, uint8_t block) {
    if(!l->auth_complete) return SkyResultNack;
    if(block >= l->total_blocks) return SkyResultNack;
    if(mf_classic_get_sector_by_block(block) != mf_classic_get_sector_by_block(l->auth_block)) {
        return SkyResultNack;
    }

    MfClassicBlock access_block = l->data->block[block];

    if(mf_classic_is_sector_trailer(block)) {
        MfClassicSectorTrailer* trailer = (MfClassicSectorTrailer*)&access_block;
        if(!mf_classic_is_allowed_access(l->data, block, l->key_type, MfClassicActionKeyARead)) {
            memset(trailer->key_a.data, 0, sizeof(MfClassicKey));
        }
        if(!mf_classic_is_allowed_access(l->data, block, l->key_type, MfClassicActionKeyBRead)) {
            memset(trailer->key_b.data, 0, sizeof(MfClassicKey));
        }
        if(!mf_classic_is_allowed_access(l->data, block, l->key_type, MfClassicActionACRead)) {
            memset(trailer->access_bits.data, 0, sizeof(MfClassicAccessBits));
        }
    } else if(!mf_classic_is_allowed_access(l->data, block, l->key_type, MfClassicActionDataRead)) {
        return SkyResultNack;
    }

    bit_buffer_copy_bytes(l->tx_plain, access_block.data, sizeof(MfClassicBlock));
    iso14443_crc_append(Iso14443CrcTypeA, l->tx_plain);
    crypto1_encrypt(l->crypto, NULL, l->tx_plain, l->tx_encrypted);
    nfc_iso14443a_listener_tx_custom_parity(l->nfc, l->tx_encrypted);
    return SkyResultProcessed;
}

static SkyResult sky_listener_write_first(SkyListener* l, uint8_t block) {
    if(!l->auth_complete) return SkyResultNack;
    if(block >= l->total_blocks || block == 0) return SkyResultNack;
    if(mf_classic_get_sector_by_block(block) != mf_classic_get_sector_by_block(l->auth_block)) {
        return SkyResultNack;
    }
    l->write_block = block;
    l->step = SkyStepWriteSecond;
    return SkyResultAck;
}

static SkyResult sky_listener_write_second(SkyListener* l, BitBuffer* buff) {
    l->step = SkyStepIdle;
    if(bit_buffer_get_size_bytes(buff) != sizeof(MfClassicBlock)) return SkyResultNack;

    const uint8_t block_num = l->write_block;
    MfClassicBlock block = l->data->block[block_num];

    if(mf_classic_is_sector_trailer(block_num)) {
        MfClassicSectorTrailer* trailer = (MfClassicSectorTrailer*)&block;
        const bool key_a = mf_classic_is_allowed_access(
            l->data, block_num, l->key_type, MfClassicActionKeyAWrite);
        const bool key_b = mf_classic_is_allowed_access(
            l->data, block_num, l->key_type, MfClassicActionKeyBWrite);
        const bool ac =
            mf_classic_is_allowed_access(l->data, block_num, l->key_type, MfClassicActionACWrite);
        if(!key_a && !key_b && !ac) return SkyResultNack;
        if(key_a) bit_buffer_write_bytes_mid(buff, trailer->key_a.data, 0, sizeof(MfClassicKey));
        if(key_b) bit_buffer_write_bytes_mid(buff, trailer->key_b.data, 10, sizeof(MfClassicKey));
        if(ac) {
            bit_buffer_write_bytes_mid(
                buff, trailer->access_bits.data, 6, sizeof(MfClassicAccessBits));
        }
    } else {
        if(!mf_classic_is_allowed_access(
               l->data, block_num, l->key_type, MfClassicActionDataWrite)) {
            return SkyResultNack;
        }
        bit_buffer_write_bytes_mid(buff, block.data, 0, sizeof(MfClassicBlock));
    }

    l->data->block[block_num] = block;
    return SkyResultAck;
}

// Verarbeitet einen empfangenen Rahmen und liefert, was die NFC-Bibliothek danach tun soll
static NfcCommand sky_listener_rx(SkyListener* l, BitBuffer* buf) {
    // ISO14443-3A: ein einfaches HALT legt den Chip schlafen (das ist der Fix) und wird nicht weitergereicht
    if(sky_listener_halt_received(buf)) {
        sky_listener_reset_state(l);
        sky_listener_halt_chip(l);
        return NfcCommandContinue;
    }
    if(iso14443_crc_check(Iso14443CrcTypeA, buf)) iso14443_crc_trim(buf);

    BitBuffer* plain = buf;
    if(l->encrypted && l->auth_complete) {
        crypto1_decrypt(l->crypto, buf, l->rx_plain);
        plain = l->rx_plain;
        if(iso14443_crc_check(Iso14443CrcTypeA, plain)) iso14443_crc_trim(plain);
    }

    SkyResult result = SkyResultNack;
    if(l->step == SkyStepAuthSecond) {
        result = sky_listener_auth_second(l, plain);
    } else if(l->step == SkyStepWriteSecond) {
        result = sky_listener_write_second(l, plain);
    } else if(bit_buffer_get_size(plain) == 16) {
        const uint8_t cmd = bit_buffer_get_byte(plain, 0);
        const uint8_t arg = bit_buffer_get_byte(plain, 1);
        switch(cmd) {
        case SKY_CMD_HALT_MSB:
            // verschluesseltes HALT innerhalb einer Anmeldung
            result = (arg == SKY_CMD_HALT_LSB) ? SkyResultSleep : SkyResultNack;
            break;
        case SKY_CMD_AUTH_A:
            result = sky_listener_auth_first(l, MfClassicKeyTypeA, arg);
            break;
        case SKY_CMD_AUTH_B:
            result = sky_listener_auth_first(l, MfClassicKeyTypeB, arg);
            break;
        case SKY_CMD_READ:
            result = sky_listener_read(l, arg);
            break;
        case SKY_CMD_WRITE:
            result = sky_listener_write_first(l, arg);
            break;
        default:
            result = SkyResultNack;
            break;
        }
    }

    NfcCommand command = NfcCommandContinue;
    switch(result) {
    case SkyResultAck:
        sky_listener_send_short(l, SKY_ACK);
        break;
    case SkyResultNack:
        sky_listener_send_short(l, SKY_NACK + SKY_NACK_TRANSFER_INVALID);
        sky_listener_reset_state(l);
        command = NfcCommandSleep; // wie die Firmware: nach einem NACK in den Ruhezustand
        break;
    case SkyResultSleep:
        sky_listener_reset_state(l);
        sky_listener_halt_chip(l);
        break;
    case SkyResultProcessed:
    default:
        break;
    }
    return command;
}

static NfcCommand sky_listener_nfc_callback(NfcEvent event, void* context) {
    SkyListener* l = context;
    NfcCommand command = NfcCommandContinue;

    switch(event.type) {
    case NfcEventTypeFieldOff:
        sky_listener_reset_state(l);
        command = NfcCommandSleep;
        break;
    case NfcEventTypeListenerActivated:
        sky_listener_reset_state(l);
        break;
    case NfcEventTypeRxEnd:
        command = sky_listener_rx(l, event.data.buffer);
        break;
    default:
        break;
    }
    return command;
}

SkyListener*
    sky_listener_alloc(Nfc* nfc, MfClassicData* data, SkyListenerCallback callback, void* context) {
    furi_assert(nfc);
    furi_assert(data);

    SkyListener* l = malloc(sizeof(SkyListener));
    memset(l, 0, sizeof(SkyListener));
    l->nfc = nfc;
    l->data = data;
    l->callback = callback;
    l->context = context;
    l->crypto = crypto1_alloc();
    l->tx_plain = bit_buffer_alloc(SKY_LISTENER_BUFFER_SIZE);
    l->tx_encrypted = bit_buffer_alloc(SKY_LISTENER_BUFFER_SIZE);
    l->rx_plain = bit_buffer_alloc(SKY_LISTENER_BUFFER_SIZE);
    l->total_blocks = mf_classic_get_total_block_num(data->type);
    l->cuid = iso14443_3a_get_cuid(data->iso14443_3a_data);
    return l;
}

void sky_listener_free(SkyListener* l) {
    furi_assert(l);
    sky_listener_stop(l);
    crypto1_free(l->crypto);
    bit_buffer_free(l->tx_plain);
    bit_buffer_free(l->tx_encrypted);
    bit_buffer_free(l->rx_plain);
    free(l);
}

void sky_listener_start(SkyListener* l) {
    furi_assert(l);
    if(l->running) return;

    sky_listener_reset_state(l);
    // wie iso14443_3a_listener_alloc der Firmware: Zeit, Betriebsart und Daten fuer die Anmeldung am Chip
    nfc_set_fdt_listen_fc(l->nfc, SKY_LISTENER_FDT_LISTEN_FC);
    nfc_config(l->nfc, NfcModeListener, NfcTechIso14443a);
    Iso14443_3aData* iso = l->data->iso14443_3a_data;
    nfc_iso14443a_listener_set_col_res_data(l->nfc, iso->uid, iso->uid_len, iso->atqa, iso->sak);
    nfc_start(l->nfc, sky_listener_nfc_callback, l);
    l->running = true;
}

void sky_listener_stop(SkyListener* l) {
    furi_assert(l);
    if(!l->running) return;
    nfc_stop(l->nfc);
    l->running = false;
}

uint32_t sky_listener_get_halts(const SkyListener* l) {
    furi_assert(l);
    return l->halts;
}
