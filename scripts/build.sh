#!/usr/bin/env bash
# Builds the Skylanders app and the USB portal with ufbt for the SDK that is currently active
# (switch it with `ufbt update`, see README). Result: dist/apps/NFC/skylanders.fap and dist/apps/USB/skylanders_portal.fap
set -euo pipefail
cd "$(dirname "$0")/.."

(cd skylanders && ufbt)
(cd skylanders_portal && ufbt)

mkdir -p dist/apps/NFC dist/apps/USB
cp skylanders/dist/skylanders.fap dist/apps/NFC/skylanders.fap
cp skylanders_portal/dist/skylanders_portal.fap dist/apps/USB/skylanders_portal.fap

echo
echo "Built:"
ls -l dist/apps/NFC/skylanders.fap dist/apps/USB/skylanders_portal.fap
echo "Copy the folders in dist/apps/ to the apps/ folder on your SD card."
