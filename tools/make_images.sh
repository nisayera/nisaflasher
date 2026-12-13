#!/usr/bin/env bash
# Builds all boards and writes, per board, into the output dir (default ./dist):
#   nisaflasher-<env>-merged.bin    complete image for a first install (flash at 0x0 with erase)
#   nisaflasher-<env>-firmware.bin  app only, for the update over the web UI
set -euo pipefail
cd "$(dirname "$0")/.."
OUT="${1:-dist}"; mkdir -p "$OUT"
BOOT_APP0="$HOME/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
pio run -e esp32dev -e esp32-s3 -e esp32-c3
for spec in "esp32dev:esp32:0x1000" "esp32-s3:esp32s3:0x0" "esp32-c3:esp32c3:0x0"; do
  IFS=: read -r env chip boot <<<"$spec"
  b=".pio/build/$env"
  python3 -m esptool --chip "$chip" merge-bin --flash-mode dio --flash-size keep -o "$OUT/nisaflasher-$env-merged.bin" \
    "$boot" "$b/bootloader.bin" 0x8000 "$b/partitions.bin" 0xe000 "$BOOT_APP0" 0x10000 "$b/firmware.bin"
  cp "$b/firmware.bin" "$OUT/nisaflasher-$env-firmware.bin"
done
ls -l "$OUT"
