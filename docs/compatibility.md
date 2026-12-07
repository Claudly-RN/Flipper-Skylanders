# Compatibility

## The rule

A Flipper app (`.fap`) is built against one firmware **API**. The loader accepts it only if the **major** version is the same (the number before the dot). Minor versions do not matter.

| Firmware | API | Build in the release |
|---|---|---|
| Official 1.4.x | 87.1 | `skylanders-official-1.4.3-api87.1.zip` |
| Momentum mntm-012 and `dev` | 87.1 | `skylanders-momentum-mntm-012-api87.1.zip` |
| Official 1.5.x | 88.2 | `skylanders-official-1.5.1-api88.2.zip` |
| Unleashed (current) | 88.30 | `skylanders-unleashed-dev-api88.30.zip` |

Firmwares built on one of these (for example RogueMaster on Unleashed) normally keep its API major version and should run the matching zip. If a firmware changes its API, build the apps for it (below).

## What was checked

- The app and the portal were built against the SDK of each firmware above with `ufbt`.
- All functions the apps import exist in the API tables of these firmwares.
- The NFC emulation was tested at a real portal on the **official 1.5.1** firmware.

## What was not checked

- Running on a device with the other firmwares (they are built and linked, not tried).
- All Skylanders games. The emulator follows the firmware's MIFARE Classic behavior; the original project this is based on reports tests with the Wii and PS5 versions of the games.

## Building for another firmware

```bash
ufbt update --index-url=<index of that firmware> --channel=<dev|rc|release>
./scripts/build.sh
```

Please report problems with a firmware name, version and the message the Flipper shows.
