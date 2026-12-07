<p align="center">
  <img src="docs/images/splash.png" alt="Skylanders for Flipper Zero" width="560">
</p>

<h1 align="center">Flipper-Skylanders</h1>

<p align="center">
  <b>Skylanders for the Flipper Zero.</b><br>
  Emulate figures over NFC or as a USB portal, scan your own figures and keep them in a collection.<br>
  Works on the <b>official</b>, <b>Unleashed</b> and <b>Momentum</b> firmware, <b>no firmware patch needed</b>.
</p>

<p align="center">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-blue"></a>
  <img alt="Flipper Zero" src="https://img.shields.io/badge/device-Flipper%20Zero-orange">
  <img alt="Firmware" src="https://img.shields.io/badge/firmware-official%20%7C%20Unleashed%20%7C%20Momentum-informational">
  <a href="https://github.com/Claudly-RN/Flipper-Skylanders/actions/workflows/build.yml"><img alt="Build" src="https://github.com/Claudly-RN/Flipper-Skylanders/actions/workflows/build.yml/badge.svg"></a>
</p>

---

## What it does

| | |
|---|---|
| **Emulate over NFC** | Pick any of the **687 known figures** (Skylanders, Giants, SWAP Force, Trap Team, SuperChargers, Imaginators, items and packs) and hold the Flipper on a real Portal of Power. The game reads and writes it like the real toy, progress is saved on the SD card. |
| **USB portal** | The Flipper plays the *portal itself* on a console or PC (HID mode). Add more figures with the **+** button, up to 16 at once. |
| **Index** | Scan your real figures into an index sorted by game and element. Several identical figures (same ID and variant, different UID) are kept as separate **copies**. |
| **Import / Export** | Read `.nfc` dumps from the SD card (a single file or a whole folder) and write them back out. |
| **Edit** | Nickname, experience, gold, hero points, *max out*, randomise the UID, reset save data. |
| **SWAP Force** | Emulate both halves, switch between them with one button. |

<p align="center">
  <img src="docs/images/menu.png" alt="Main menu" width="560">
</p>

## Install

1. Download the zip for **your firmware** from the [latest release](https://github.com/Claudly-RN/Flipper-Skylanders/releases/latest).
2. Unzip it and copy the two files to the SD card of your Flipper, keeping the folders:

   ```
   SD card/apps/NFC/skylanders.fap
   SD card/apps/USB/skylanders_portal.fap
   ```

3. Start **Apps → NFC → Skylanders**.

> Both files belong together: the app starts the USB portal when you choose *USB* on a figure, and the portal starts the app again when you leave it.

| Your firmware | Use this zip | API |
|---|---|---|
| Official 1.5.x | `skylanders-official-1.5.1-api88.2.zip` | 88.x |
| Official 1.4.x | `skylanders-official-1.4.3-api87.1.zip` | 87.x |
| Unleashed | `skylanders-unleashed-dev-api88.30.zip` | 88.x |
| Momentum | `skylanders-momentum-mntm-012-api87.1.zip` | 87.x |

A `.fap` only runs on the **API major version** it was built for (the number before the dot). If the app refuses to start with an *API mismatch*, take the zip with the other major version or [build it yourself](#build-it-yourself) for your exact firmware.

## How to use it

1. **Emulate:** *Emulate → Skylanders → pick an element → pick a figure → NFC*, then hold the back of the Flipper on the portal. *Reads* counts every time the portal authenticates.
2. **USB portal:** open a figure, choose **USB**, plug the Flipper into the console. Press **OK** on the portal screen to add another figure, **Back** to stop and save the progress.
3. **Scan a figure:** *Index → + Scan new figure*, hold the real figure on the back of the Flipper. The result screen shows name, game, UID and save data.
4. **Index actions:** press **Right** in the index for *Scan*, *Import* and *Export all*. **OK** on a figure offers *Export* and *Delete*.

Your data lives in `SD card/apps_data/skylanders/` (`Figuren` for emulated figures, `Index` for the collection, `Export`, `Import`, `Portal`).

## Why no firmware patch?

Every current Flipper firmware answers the portal's *HALT* command by putting the emulated tag back into its idle state. The tag then answers the portal's next poll again and is registered as a *new* figure, about 26 times a second: the game sees the figure placed and removed in a loop. The earlier solution was a small firmware patch.

This project avoids it. The app contains its own MIFARE Classic emulator that puts the NFC chip into the real **halt state** on HALT, using only functions that every firmware exports. Details in [docs/how-it-works.md](docs/how-it-works.md).

## Compatibility

| Firmware | API | Builds | Tested on a device |
|---|---|:---:|---|
| Official 1.5.1 | 88.2 | ✅ | NFC emulation at a real portal: **works, no flicker** |
| Official 1.4.3 | 87.1 | ✅ | not yet |
| Unleashed (dev) | 88.30 | ✅ | not yet |
| Momentum (mntm-012) | 87.1 | ✅ | not yet |

The USB portal was tried with a PS5 on a Momentum-based firmware (the console recognises the portal). It is the same code on all firmwares, but it has not been tried on the stock builds yet. Reports are welcome, please open an issue.

## Build it yourself

You need [ufbt](https://github.com/flipperdevices/flipperzero-ufbt) (`pip install ufbt`).

```bash
ufbt update --channel=release          # SDK of the official firmware; or use --index-url for Unleashed / Momentum
./scripts/build.sh                     # builds both apps into dist/apps/
```

For another firmware, switch the SDK first, for example:

```bash
ufbt update --index-url=https://up.unleashedflip.com/directory.json --channel=dev
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json --channel=release
```

The GitHub workflow in `.github/workflows/build.yml` does exactly this for the three firmwares.

## Project layout

```
skylanders/          the app (scenes, views, catalog of 687 figures, MIFARE emulator)
skylanders_portal/   the USB portal (based on Portal of Flipper)
docs/                how it works, compatibility
scripts/build.sh     build both apps with ufbt
```

## Credits and license

Built on the work of others, see [CREDITS.md](CREDITS.md): the original **flipper-skylanders-emulator** by Niels Peeren (figure catalog, data format, first app), **Portal of Flipper** by sanjay900 and bettse (USB portal), and the Flipper firmware (MIFARE Classic logic).

Licensed under the **GNU GPL v3**, see [LICENSE](LICENSE).

## Disclaimer

Skylanders is a trademark of Activision. This project is not affiliated with or endorsed by Activision or Flipper Devices Inc. It contains **no figure dumps and no game data**, use it with figures you own. The author takes no responsibility for lost or damaged save data, make a backup of your SD card first.
