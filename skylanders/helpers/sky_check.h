// CHANGED: Prüfung importierter Figuren (new, not part of the original app).
#pragma once

#include "sky_figure.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SkyCheckOk,
    SkyCheckBadCrc, // Identitäts-Prüfsumme stimmt nicht
    SkyCheckBadData, // Spielstand lässt sich nicht lesen (z. B. nicht oder anders verschlüsselt)
} SkyCheckResult;

SkyCheckResult sky_check_figure(const SkyFigure* fig);

#ifdef __cplusplus
}
#endif
