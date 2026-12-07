#include "sky_nfc.h"
#include "sky_crypto.h"
#include "sky_storage.h"

#include <nfc/protocols/iso14443_3a/iso14443_3a_poller_sync.h>
#include <nfc/protocols/mf_classic/mf_classic_poller_sync.h>

#define TAG "SkyNfc"

#define SKY_SCAN_IDLE_DELAY_MS (120)

void sky_nfc_derive_keys(const uint8_t nuid[4], MfClassicDeviceKeys* keys) {
    memset(keys, 0, sizeof(*keys));

    for(uint8_t sector = 0; sector < SKY_SECTOR_COUNT; sector++) {
        sky_key_a_bytes(sector, nuid, keys->key_a[sector].data);
        FURI_BIT_SET(keys->key_a_mask, sector);
    }
}

void sky_nfc_figure_to_mfc(const SkyFigure* fig, MfClassicData* data) {
    mf_classic_reset(data);
    data->type = MfClassicType1k;

    uint8_t uid[4];
    sky_figure_get_nuid(fig, uid);

    iso14443_3a_set_uid(data->iso14443_3a_data, uid, 4);
    const uint8_t atqa[2] = {SKY_ATQA_0, SKY_ATQA_1};
    iso14443_3a_set_atqa(data->iso14443_3a_data, atqa);
    iso14443_3a_set_sak(data->iso14443_3a_data, SKY_SAK);

    for(uint16_t i = 0; i < SKY_BLOCK_COUNT; i++) {
        memcpy(data->block[i].data, &fig->data[i * SKY_BLOCK_SIZE], SKY_BLOCK_SIZE);
        mf_classic_set_block_read(data, (uint8_t)i, &data->block[i]);
    }

    for(uint8_t sector = 0; sector < SKY_SECTOR_COUNT; sector++) {
        mf_classic_set_key_found(
            data, sector, MfClassicKeyTypeA, sky_calculate_key_a(sector, uid));

        // CHANGED: Experiment, Schlüssel B wie die normale NFC-App als gefunden eintragen
        // (steht in den letzten 6 Bytes des Trailers, in den Dumps 000000000000).
        const uint8_t* key_b = &fig->data[(sector * SKY_BLOCK_SIZE * 4U) + 48U + 10U];
        uint64_t key_b_value = 0;
        for(uint8_t i = 0; i < 6; i++)
            key_b_value = (key_b_value << 8) | key_b[i];
        mf_classic_set_key_found(data, sector, MfClassicKeyTypeB, key_b_value);
    }
}

void sky_nfc_mfc_to_figure(const MfClassicData* data, SkyFigure* fig) {
    for(uint16_t i = 0; i < SKY_BLOCK_COUNT; i++) {
        memcpy(&fig->data[i * SKY_BLOCK_SIZE], data->block[i].data, SKY_BLOCK_SIZE);
    }

    sky_figure_populate_sector_trailers(fig);
    sky_figure_populate_keys(fig);
}

bool sky_nfc_export(Storage* storage, const SkyFigure* fig, const char* name) {
    return sky_nfc_export_to(storage, fig, SKY_NFC_FOLDER, name, NULL);
}

void sky_nfc_export_path(const char* folder, const char* name, FuriString* out_path) {
    furi_string_set_str(out_path, folder);
    furi_string_cat_str(out_path, "/");
    for(const char* c = name; *c; c++) {
        char ch = *c;
        if(ch == '/' || ch == '\\' || ch == ':' || ch == '*' || ch == '?' || ch == '"' ||
           ch == '<' || ch == '>' || ch == '|') {
            ch = '_';
        }
        furi_string_push_back(out_path, ch);
    }
    furi_string_cat_str(out_path, ".nfc");
}

bool sky_nfc_export_to(
    Storage* storage,
    const SkyFigure* fig,
    const char* folder,
    const char* name,
    FuriString* out_path) {
    storage_common_mkdir(storage, folder);

    FuriString* path = furi_string_alloc();
    sky_nfc_export_path(folder, name, path);

    NfcDevice* device = nfc_device_alloc();
    MfClassicData* mfc = mf_classic_alloc();

    sky_nfc_figure_to_mfc(fig, mfc);
    nfc_device_set_data(device, NfcProtocolMfClassic, mfc);

    bool saved = nfc_device_save(device, furi_string_get_cstr(path));
    if(!saved) {
        FURI_LOG_E(TAG, "Export failed: %s", furi_string_get_cstr(path));
    }
    if(out_path) furi_string_set(out_path, path);

    mf_classic_free(mfc);
    nfc_device_free(device);
    furi_string_free(path);
    return saved;
}

struct SkyScanner {
    Nfc* nfc;
    FuriThread* thread;
    SkyScanCallback callback;
    void* context;

    volatile bool running;

    SkyFigure figure;
    SkyScanResult result;
    uint8_t sectors_read;
    volatile uint8_t phase; // CHANGED: siehe sky_scanner_get_phase
    uint8_t uid[4];
    volatile uint32_t found_tick; // CHANGED: Zeitpunkt der letzten Erkennung
};

static SkyScanResult sky_scanner_attempt(SkyScanner* scanner) {
    Iso14443_3aData* iso = iso14443_3a_alloc();
    SkyScanResult result = SkyScanResultNone;

    do {
        if(iso14443_3a_poller_sync_read(scanner->nfc, iso) != Iso14443_3aErrorNone) {
            // Nichts im Feld. Die Anzeige springt erst nach einer kurzen Pause zurueck (siehe get_phase).
            break;
        }

        size_t uid_len = 0;
        const uint8_t* uid = iso14443_3a_get_uid(iso, &uid_len);
        if(uid_len != 4) {
            result = SkyScanResultNotSkylander;
            break;
        }

        // CHANGED: Etwas ist erkannt, das zeigt die Anzeige sofort
        memcpy(scanner->uid, uid, 4);
        scanner->found_tick = furi_get_tick();
        scanner->phase = 1;

        MfClassicDeviceKeys keys;
        sky_nfc_derive_keys(uid, &keys);

        MfClassicData* mfc = mf_classic_alloc();
        scanner->phase = 2; // liest
        MfClassicError error = mf_classic_poller_sync_read(scanner->nfc, &keys, mfc);

        uint8_t sectors_read = 0;
        uint8_t keys_found = 0;
        mf_classic_get_read_sectors_and_keys(mfc, &sectors_read, &keys_found);
        scanner->sectors_read = sectors_read;

        if(error == MfClassicErrorNone) {
            sky_nfc_mfc_to_figure(mfc, &scanner->figure);
            result = sky_figure_check_identity_crc(&scanner->figure) ? SkyScanResultSuccess :
                                                                       SkyScanResultNotSkylander;
        } else if(sectors_read > 0) {
            sky_nfc_mfc_to_figure(mfc, &scanner->figure);
            result = SkyScanResultPartial;
        } else if(keys_found == 0 && sectors_read == 0) {
            result = SkyScanResultNone;
        }

        // Erkannt, aber kein Ergebnis: Karte passt nicht zu den Skylanders-Schluesseln
        if(result == SkyScanResultNone) scanner->phase = 3;

        mf_classic_free(mfc);
    } while(false);

    iso14443_3a_free(iso);
    return result;
}

static int32_t sky_scanner_worker(void* context) {
    SkyScanner* scanner = context;

    while(scanner->running) {
        SkyScanResult result = sky_scanner_attempt(scanner);

        if(result != SkyScanResultNone) {
            scanner->result = result;
            if(scanner->callback) {
                scanner->callback(result, scanner->context);
            }
            break;
        }

        if(!scanner->running) break;
        furi_delay_ms(SKY_SCAN_IDLE_DELAY_MS);
    }

    return 0;
}

SkyScanner* sky_scanner_alloc(Nfc* nfc) {
    SkyScanner* scanner = malloc(sizeof(SkyScanner));
    memset(scanner, 0, sizeof(SkyScanner));
    scanner->nfc = nfc;
    return scanner;
}

void sky_scanner_free(SkyScanner* scanner) {
    furi_assert(scanner);
    sky_scanner_stop(scanner);
    free(scanner);
}

void sky_scanner_start(SkyScanner* scanner, SkyScanCallback callback, void* context) {
    furi_assert(scanner);
    if(scanner->thread) return;

    scanner->callback = callback;
    scanner->context = context;
    scanner->result = SkyScanResultNone;
    scanner->sectors_read = 0;
    scanner->phase = 0;
    scanner->found_tick = 0;
    scanner->running = true;

    scanner->thread = furi_thread_alloc_ex("SkyScan", 2048, sky_scanner_worker, scanner);
    furi_thread_start(scanner->thread);
}

void sky_scanner_stop(SkyScanner* scanner) {
    furi_assert(scanner);
    if(!scanner->thread) return;

    scanner->running = false;
    furi_thread_join(scanner->thread);
    furi_thread_free(scanner->thread);
    scanner->thread = NULL;
}

const SkyFigure* sky_scanner_get_figure(const SkyScanner* scanner) {
    return &scanner->figure;
}

uint8_t sky_scanner_get_sectors_read(const SkyScanner* scanner) {
    return scanner->sectors_read;
}

uint8_t sky_scanner_get_phase(const SkyScanner* scanner) {
    // Nach dem letzten Erkennen bleibt der Zustand noch kurz stehen, damit die Anzeige nicht flackert
    if(scanner->phase != 0 && (furi_get_tick() - scanner->found_tick) > 900 &&
       scanner->phase != 2) {
        return 0;
    }
    return scanner->phase;
}

void sky_scanner_get_uid(const SkyScanner* scanner, uint8_t uid[4]) {
    memcpy(uid, scanner->uid, 4);
}
