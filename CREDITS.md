# Credits

This project stands on the work of others. Thank you.

## flipper-skylanders-emulator
Source: https://github.com/viraya/flipper-skylanders-emulator (commit `0e4be54`, 2026-09-09)
Author: **Niels Peeren**, license GPL-3.0-or-later.

The Skylanders app here is derived from it: the catalog of all 687 figures, the figure data format (`.sky`), the encryption and key handling, name and variant logic, and the original screens. Changes and additions are marked with `CHANGED:` comments in the code. The research behind the Skylanders tag format and the portal protocol is theirs.

## Portal of Flipper
Source: https://github.com/sanjay900/portal_of_flipper (version 1.3, commit `cfc775e`), originally by **bettse**. License GPL-3.0.

`skylanders_portal/` is derived from it: the USB device, the portal commands and the token handling. Removed: the menus, the Xbox 360 mode and the file picker. Added: a single screen, start with figures passed by the main app, saving the progress back.

## Flipper firmware
Source: https://github.com/flipperdevices/flipperzero-firmware, **Flipper Devices Inc.**, license GPL-3.0.

`skylanders/helpers/sky_listener.c` follows the command logic of `lib/nfc/protocols/mf_classic/mf_classic_listener.c` and `lib/nfc/protocols/iso14443_3a/iso14443_3a_listener.c` (authentication, read, write). Value blocks are left out because Skylanders do not use them. The halt handling is new.

## Analysis of the halt problem
The measurements and the idea of the halt state come from the `firmware/` notes of the flipper-skylanders-emulator project; this repository applies the same idea inside the app instead of the firmware.
