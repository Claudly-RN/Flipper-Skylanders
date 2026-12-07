// CHANGED: Import von .nfc-Dateien in die Sammlung (new, not part of the original app).
#include "sky_import.h"
#include "sky_check.h"
#include "sky_index.h"
#include "sky_nfc.h"
#include "sky_storage.h"

#include <nfc/protocols/mf_classic/mf_classic.h>

SkyImportResult sky_import_file(
    Storage* storage,
    NfcDevice* device,
    SkyFigure* fig,
    const char* path,
    bool replace,
    bool to_index) {
    if(!nfc_device_load(device, path)) return SkyImportReadError;
    if(nfc_device_get_protocol(device) != NfcProtocolMfClassic) return SkyImportNotMfc;

    const MfClassicData* data = nfc_device_get_data(device, NfcProtocolMfClassic);
    if(data->type != MfClassicType1k || !mf_classic_is_card_read(data)) {
        return SkyImportIncomplete;
    }

    sky_nfc_mfc_to_figure(data, fig);

    switch(sky_check_figure(fig)) {
    case SkyCheckBadCrc:
        return SkyImportBadCrc;
    case SkyCheckBadData:
        return SkyImportBadData;
    default:
        break;
    }

    const uint16_t id = sky_figure_get_id(fig);
    const uint16_t variant = sky_figure_get_variant(fig);

    if(to_index) {
        // Index: dieselbe Figur (gleiche UID) nur ersetzen, wenn gewuenscht; andere UID = weitere Kopie
        uint8_t nuid[4];
        sky_figure_get_nuid(fig, nuid);
        if(!replace && sky_index_exists(storage, id, variant, nuid)) return SkyImportExists;
        return sky_index_save(storage, fig) ? SkyImportStored : SkyImportSaveError;
    }

    if(!replace && sky_storage_exists(storage, id, variant)) return SkyImportExists;

    return sky_storage_save(storage, id, variant, fig) ? SkyImportStored : SkyImportSaveError;
}
