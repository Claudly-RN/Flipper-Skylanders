// CHANGED: Prüfung importierter Figuren (new, not part of the original app).
#include "sky_check.h"
#include "sky_crypto.h"

#include <string.h>

// Gleiche Lage wie in sky_figure.c (dort nicht öffentlich)
#define CHECK_AREA_0       (0x080U)
#define CHECK_AREA_1       (0x240U)
#define CHECK_OFF_SEQUENCE (0x09U)
#define CHECK_OFF_CRC1     (0x0EU)

static bool check_area_crc(const uint8_t* area) {
    // Prüfsumme "Typ 1" wie in sky_figure.c: erste 16 Bytes, die letzten zwei durch 05 00 ersetzt
    uint8_t input[0x10];
    memcpy(input, area, sizeof(input));
    input[0x0E] = 0x05;
    input[0x0F] = 0x00;
    uint16_t expected = sky_crc16(input, sizeof(input));
    uint16_t stored = (uint16_t)(area[CHECK_OFF_CRC1] | (area[CHECK_OFF_CRC1 + 1] << 8));
    return expected == stored;
}

SkyCheckResult sky_check_figure(const SkyFigure* fig) {
    if(!sky_figure_check_identity_crc(fig)) return SkyCheckBadCrc;

    uint8_t plain[SKY_FIGURE_SIZE];
    sky_figure_decrypt(fig, plain);

    const uint8_t seq0 = plain[CHECK_AREA_0 + CHECK_OFF_SEQUENCE];
    const uint8_t seq1 = plain[CHECK_AREA_1 + CHECK_OFF_SEQUENCE];
    if(seq0 == 0 && seq1 == 0) return SkyCheckOk; // noch kein Spielstand, nichts zu prüfen

    // Mindestens ein Spielstand-Bereich muss die richtige Prüfsumme haben. Unverschlüsselte oder
    // anders verschlüsselte Dumps ergeben beim Entschlüsseln Unsinn und fallen hier durch.
    if(check_area_crc(&plain[CHECK_AREA_0]) || check_area_crc(&plain[CHECK_AREA_1])) {
        return SkyCheckOk;
    }
    return SkyCheckBadData;
}
