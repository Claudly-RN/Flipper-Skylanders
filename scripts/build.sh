#!/usr/bin/env bash
# Builds the Skylanders app with ufbt for the SDK that is currently active
# (switch it with `ufbt update`, see README). Result: dist/apps/NFC/skylanders.fap
set -euo pipefail
cd "$(dirname "$0")/.."

(cd skylanders && ufbt)

mkdir -p dist/apps/NFC
cp skylanders/dist/skylanders.fap dist/apps/NFC/skylanders.fap

echo
echo "Built:"
ls -l dist/apps/NFC/skylanders.fap
echo "Copy dist/apps/NFC/skylanders.fap to apps/NFC/ on your SD card."
