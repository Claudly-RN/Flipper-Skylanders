# How it works

## The tag

A Skylanders figure is a **MIFARE Classic 1K** tag. The data is encrypted per figure, the keys come from the tag's UID. The app keeps a catalog of all known figures and stores a figure as a plain 1 KB `.sky` file. To emulate it, the 64 blocks are put into an emulated MIFARE Classic tag.

## The portal and the flicker

The Portal of Power keeps a list of the tags on it. Its idle loop is nothing but *select* and *HALT*: known figures are polled with **WUPA**, new ones are searched with **REQA**, around 54 selects per second. A genuine tag in the ISO 14443-3 **HALT** state ignores REQA, so it is registered once and then stays quiet.

Every current Flipper firmware reacts to a HALT by putting the NFC chip (ST25R3916) back into its *idle* state. The emulated tag therefore answers the next REQA and is registered again, on every poll. The game sees the figure being placed and removed around 26 times per second.

The chip has a real halt state (`GOTO_SLEEP`), and the HAL exposes it as `furi_hal_nfc_listener_sleep()`, but nothing in the stock listener calls it.

## The fix inside the app

The NFC worker of the firmware calls a callback for every event and acts on the command that callback returns. `NfcCommandContinue` means: do nothing. The app uses that:

1. `sky_listener.c` starts the NFC chip with `nfc_start()` and **its own callback** instead of the stock MIFARE Classic listener.
2. The callback implements what the portal needs: authentication (Crypto1), read, write and the replies.
3. When the portal sends HALT (plain, or encrypted inside a session), the callback calls `furi_hal_nfc_listener_sleep()` itself and returns `NfcCommandContinue`. The chip is now in the real halt state and only answers WUPA.

Everything it uses is exported by the official, Unleashed and Momentum firmware: `nfc_start`, `nfc_config`, `nfc_iso14443a_listener_set_col_res_data`, `nfc_iso14443a_listener_tx_custom_parity`, `crypto1_*`, `bit_buffer_*`, `furi_hal_nfc_listener_sleep`. That is why one source builds everywhere.

## Limits

- Value block commands (increment, decrement, restore, transfer) are not implemented; Skylanders do not use them.
- There is no fallback that wakes a halted tag for readers that never send WUPA (for example phones). This emulator is meant for the Skylanders portal.

## The USB portal

`skylanders_portal` makes the Flipper a HID device that speaks the portal protocol (LED colors, tag queries, writes, audio). The main app writes the chosen figures as `.nfc` files to `apps_data/skylanders/Portal/` and starts the portal with their paths. When you leave the portal, the changed figures are written back to those files and the main app takes them over into your collection.
